#pragma once

#include <intrin.h>
#include <Windows.h>
#include <include/reshade.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <mutex>
#include <shared_mutex>

#include "./hook_transaction.hpp"
#include "./sound_prefix.hpp"

namespace mw2_sound_cache {

static float setting = 1.f;
static std::atomic<bool> enabled{true};
static uintptr_t exe_base = 0;
using SeekFn = int (*)(uint64_t, int, int);
using ReadFn = int (*)(void*, int, uint64_t);
static SeekFn original_seek = nullptr;
static ReadFn original_read = nullptr;

// Live-verified IW4 x64 layout. The inherited MW3 record stride was 0x138.
struct NativeStream {
  const uint8_t* next_in;
  uint32_t avail_in, total_in;
  uint8_t* next_out;
  uint32_t avail_out, total_out;
  void* message;
  void* state;
  void* allocate;
  void* release;
  void* opaque;
  uint32_t data_type, adler;
};
struct NativeZipRead {
  void* buffer;
  NativeStream stream;
  uint32_t compressed_position, initialized;
  uint32_t extra_offset, extra_size, extra_position;
  uint32_t compressed_remaining, uncompressed_remaining, padding;
  const uint8_t* file;
  uint32_t method, archive_prefix;
};
static_assert(sizeof(NativeStream) == 0x50);
static_assert(sizeof(NativeZipRead) == 0x88);
static_assert(offsetof(NativeZipRead, file) == 0x78);
static_assert(offsetof(NativeZipRead, compressed_remaining) == 0x6C);

struct Metadata {
  uintptr_t unz_identity = 0;
  HANDLE file = INVALID_HANDLE_VALUE;
  uint64_t archive_size = 0;
  uint64_t file_index = 0;
  uint64_t write_time = 0;
  DWORD volume = 0;
  uint32_t data_offset = 0, compressed_size = 0, size = 0;
  std::array<char, 256> name{};

  bool Matches(const Metadata& other) const {
    return unz_identity == other.unz_identity && file_index == other.file_index
           && volume == other.volume && write_time == other.write_time
           && archive_size == other.archive_size && data_offset == other.data_offset
           && compressed_size == other.compressed_size && size == other.size
           && name == other.name;
  }
};

static bool IsReadable(const void* address, size_t size) {
  if (address == nullptr || size == 0) return false;
  MEMORY_BASIC_INFORMATION memory{};
  const auto start = reinterpret_cast<uintptr_t>(address);
  return VirtualQuery(address, &memory, sizeof(memory)) != 0
         && memory.State == MEM_COMMIT
         && (memory.Protect & (PAGE_GUARD | PAGE_NOACCESS)) == 0
         && start + size >= start
         && start + size <= reinterpret_cast<uintptr_t>(memory.BaseAddress) + memory.RegionSize;
}

static bool GetMetadata(uint64_t handle, Metadata* result) {
  if (exe_base == 0 || handle >= 64) return false;
  const auto* record = reinterpret_cast<const uint8_t*>(exe_base + 0x01A8A650u + handle * 0x130u);
  if (!IsReadable(record, 0x130) || *reinterpret_cast<const uint64_t*>(record + 0x20) == 0
      || _strnicmp(reinterpret_cast<const char*>(record + 0x2C), "sound/", 6) != 0) return false;
  const auto unz = *reinterpret_cast<const uintptr_t*>(record);
  if (!IsReadable(reinterpret_cast<const void*>(unz), 0x88)) return false;
  const auto* current = *reinterpret_cast<const NativeZipRead* const*>(unz + 0x80);
  if (!IsReadable(current, sizeof(*current)) || current->method != 8
      || !IsReadable(current->file, 0x1C)) return false;
  const int fd = *reinterpret_cast<const int*>(current->file + 0x18);
  if (fd < 0 || fd >= *reinterpret_cast<const int*>(exe_base + 0x04071A70u)) return false;
  const auto* block = reinterpret_cast<const uintptr_t*>(exe_base + 0x04071670u);
  if (!IsReadable(block + (fd >> 6), sizeof(uintptr_t))) return false;
  const uintptr_t descriptor = block[fd >> 6] + (fd & 63) * 72u;
  if (!IsReadable(reinterpret_cast<const void*>(descriptor), 72)
      || (*reinterpret_cast<const uint8_t*>(descriptor + 0x38) & 1u) == 0) return false;
  const auto file = *reinterpret_cast<const HANDLE*>(descriptor + 0x28);
  BY_HANDLE_FILE_INFORMATION info{};
  if (file == INVALID_HANDLE_VALUE || file == nullptr || GetFileType(file) != FILE_TYPE_DISK
      || !GetFileInformationByHandle(file, &info)) return false;
  const uint64_t loaded = static_cast<uint64_t>(current->stream.total_in) + current->stream.avail_in;
  if (loaded > current->compressed_position) return false;
  const uint64_t data_offset = current->compressed_position - loaded + current->archive_prefix;
  const uint64_t compressed_size = loaded + current->compressed_remaining;
  const uint64_t size = static_cast<uint64_t>(current->stream.total_out) + current->uncompressed_remaining;
  const uint64_t archive_size = (static_cast<uint64_t>(info.nFileSizeHigh) << 32) | info.nFileSizeLow;
  if (size == 0 || size > 32u * 1024u * 1024u || compressed_size == 0
      || compressed_size > UINT32_MAX || data_offset > UINT32_MAX
      || data_offset + compressed_size > archive_size) return false;
  Metadata meta{
      .unz_identity = unz,
      .file = file,
      .archive_size = archive_size,
      .file_index = (static_cast<uint64_t>(info.nFileIndexHigh) << 32) | info.nFileIndexLow,
      .write_time = (static_cast<uint64_t>(info.ftLastWriteTime.dwHighDateTime) << 32) | info.ftLastWriteTime.dwLowDateTime,
      .volume = info.dwVolumeSerialNumber,
      .data_offset = static_cast<uint32_t>(data_offset),
      .compressed_size = static_cast<uint32_t>(compressed_size),
      .size = static_cast<uint32_t>(size),
  };
  std::memcpy(meta.name.data(), record + 0x2C, meta.name.size());
  auto* terminator = static_cast<char*>(std::memchr(meta.name.data(), 0, meta.name.size()));
  if (terminator == nullptr || _strnicmp(meta.name.data(), "sound/", 6) != 0) return false;
  std::fill(terminator, meta.name.data() + meta.name.size(), '\0');
  *result = meta;
  return true;
}

struct Entry {
  Metadata metadata;
  HANDLE mapping = nullptr;
  const uint8_t* view = nullptr;
  DecodedPrefix prefix;
  bool pending = false;
  uint32_t cursor = 0;

  void Clear() {
    prefix.Reset();
    if (view != nullptr) {
      UnmapViewOfFile(view);
    }
    if (mapping != nullptr) {
      CloseHandle(mapping);
    }
    metadata = {};
    mapping = nullptr;
    view = nullptr;
    pending = false;
    cursor = 0;
  }
  ~Entry() { Clear(); }
};
struct CacheState {
  std::shared_mutex mutex;
  std::array<Entry, 64> entries;
  size_t reserved = 0;
  bool logged_active = false;
};
static CacheState cache;

static int HookSeek(uint64_t handle, int offset, int origin) {
  const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
  Metadata meta;
  if (!GetMetadata(handle, &meta)) return original_seek(handle, offset, origin);
  int restore = -1;
  bool cached = false;
  {
    std::unique_lock lock(cache.mutex);
    auto& entry = cache.entries[handle];
    if (!entry.metadata.Matches(meta)) {
      cache.reserved -= entry.metadata.size;
      entry.Clear();
    } else if (entry.pending) {
      restore = static_cast<int>(entry.cursor);
    }
    entry.pending = false;
    if (enabled.load(std::memory_order_relaxed) && caller == exe_base + 0x002AF012u
        && origin == 2 && offset >= 0 && static_cast<uint32_t>(offset) <= meta.size) {
      if (entry.view == nullptr && cache.reserved + meta.size <= 256u * 1024u * 1024u) {
        wchar_t path[1024]{};
        const DWORD length = GetFinalPathNameByHandleW(meta.file, path, 1024, FILE_NAME_NORMALIZED);
        if (length >= 4 && length < 1024 && _wcsicmp(path + length - 4, L".iwd") == 0) {
          entry.mapping = CreateFileMappingW(meta.file, nullptr, PAGE_READONLY, 0, 0, nullptr);
          if (entry.mapping != nullptr) {
            entry.view = static_cast<const uint8_t*>(MapViewOfFile(entry.mapping, FILE_MAP_READ, 0, 0, 0));
          }
          if (entry.view != nullptr && entry.prefix.Initialize({entry.view + meta.data_offset, meta.compressed_size}, meta.size)) {
            entry.metadata = meta;
            cache.reserved += meta.size;
          } else {
            entry.Clear();
          }
        }
      }
      if (entry.view != nullptr) {
        entry.pending = true;
        entry.cursor = static_cast<uint32_t>(offset);
        cached = true;
      }
    }
  }
  if (cached) return 0;
  // An absolute native seek establishes its own position. Relative/passthrough
  // operations must first synchronize any cursor previously served by the cache.
  if (restore >= 0 && origin != 2 && original_seek(handle, restore, 2) != 0) return -1;
  return original_seek(handle, offset, origin);
}

static int HookRead(void* buffer, int count, uint64_t handle) {
  const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());
  Metadata meta;
  if (!GetMetadata(handle, &meta)) return original_read(buffer, count, handle);
  int restore = -1;
  int actual = -1;
  bool announce = false;
  {
    std::unique_lock lock(cache.mutex);
    auto& entry = cache.entries[handle];
    if (entry.pending && entry.metadata.Matches(meta)) {
      restore = static_cast<int>(entry.cursor);
      if (enabled.load(std::memory_order_relaxed) && caller == exe_base + 0x002AF023u
          && buffer != nullptr && count >= 0) {
        size_t copied = 0;
        if (entry.prefix.Read(entry.cursor, {static_cast<uint8_t*>(buffer), static_cast<size_t>(count)}, &copied)) {
          entry.cursor += static_cast<uint32_t>(copied);
          actual = static_cast<int>(copied);
          announce = !cache.logged_active;
          cache.logged_active = true;
        }
      }
      if (actual < 0) {
        entry.pending = false;
      }
    }
  }
  if (announce) {
    reshade::log::message(reshade::log::level::info,
                          "[MW2 Audio Cache] streamed-sound prefix reuse active; each requested byte is decompressed once per cached entry.");
  }
  if (actual >= 0) return actual;
  // The native ZIP state was never modified. If decoding, scope, or the toggle
  // rejects a read, restore the requested native position before passing through.
  if (restore >= 0 && original_seek(handle, restore, 2) != 0) return -1;
  return original_read(buffer, count, handle);
}

static void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain*,
                      const reshade::api::rect*, const reshade::api::rect*, uint32_t,
                      const reshade::api::rect*) {
  if (queue == nullptr || queue->get_device()->get_api() != reshade::api::device_api::d3d9) return;
  static bool installed = false;
  static bool refused = false;
  static uint64_t retry_after = 0;
  if (installed || refused || GetTickCount64() < retry_after) return;
  retry_after = GetTickCount64() + 1000;
  const auto* module = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
  if (!IsReadable(module, sizeof(IMAGE_DOS_HEADER))) return;
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return;
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS64*>(module + dos->e_lfanew);
  constexpr std::array<uint8_t, 24> SEEK_SIGNATURE = {
      0x48, 0x89, 0x5C, 0x24, 0x10, 0x48, 0x89, 0x6C, 0x24, 0x18, 0x48, 0x89,
      0x7C, 0x24, 0x20, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x20, 0x4C, 0x69, 0xF1};
  constexpr std::array<uint8_t, 24> READ_SIGNATURE = {
      0x40, 0x55, 0x56, 0x41, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x4D, 0x8B, 0xF8,
      0x8B, 0xEA, 0x48, 0x8B, 0xF1, 0x4D, 0x85, 0xC0, 0x75, 0x0B, 0x33, 0xC0};
  constexpr std::array<uint8_t, 22> SOUND_CALLS = {
      0xE8, 0x2E, 0x2A, 0xFB, 0xFF, 0x4C, 0x8B, 0x43, 0x60, 0xBA, 0x00,
      0x00, 0x04, 0x00, 0x49, 0x8B, 0xCC, 0xE8, 0x7D, 0x24, 0xFB, 0xFF};
  constexpr std::array<uint8_t, 14> RECORD_TABLE = {
      0x4C, 0x69, 0xF1, 0x30, 0x01, 0x00, 0x00, 0x48, 0x8D, 0x2D, 0xED, 0x8B, 0x82, 0x01};
  constexpr std::array<uint8_t, 7> FD_TABLE = {0x48, 0x8D, 0x3D, 0x76, 0x4B, 0xD6, 0x03};
  constexpr std::array<uint8_t, 3> FILE_DESCRIPTOR = {0x8B, 0x41, 0x18};
  // Check the verified call instructions separately; their arguments are left native.
  if (!IsReadable(nt, sizeof(*nt)) || nt->Signature != IMAGE_NT_SIGNATURE
      || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64
      || nt->FileHeader.TimeDateStamp != 0x6AAAA257u || nt->OptionalHeader.SizeOfImage != 0x04942000u
      || std::memcmp(module + 0x261A40u, SEEK_SIGNATURE.data(), SEEK_SIGNATURE.size()) != 0
      || std::memcmp(module + 0x2614A0u, READ_SIGNATURE.data(), READ_SIGNATURE.size()) != 0
      || std::memcmp(module + 0x2AF00Du, SOUND_CALLS.data(), SOUND_CALLS.size()) != 0
      || std::memcmp(module + 0x261A55u, RECORD_TABLE.data(), RECORD_TABLE.size()) != 0
      || std::memcmp(module + 0x30CAF3u, FD_TABLE.data(), FD_TABLE.size()) != 0
      || std::memcmp(module + 0x309312u, FILE_DESCRIPTOR.data(), FILE_DESCRIPTOR.size()) != 0) {
    refused = true;
    reshade::log::message(reshade::log::level::warning,
                          "[MW2 Audio Cache] executable/signature mismatch; sound cache disabled.");
    return;
  }
  exe_base = reinterpret_cast<uintptr_t>(module);
  original_seek = reinterpret_cast<SeekFn>(exe_base + 0x261A40u);
  original_read = reinterpret_cast<ReadFn>(exe_base + 0x2614A0u);
  LONG status = hook_transaction::Begin();
  if (status == NO_ERROR) {
    status = hook_transaction::Attach(reinterpret_cast<PVOID*>(&original_seek), reinterpret_cast<PVOID>(&HookSeek));
    if (status == NO_ERROR) {
      status = hook_transaction::Attach(reinterpret_cast<PVOID*>(&original_read), reinterpret_cast<PVOID>(&HookRead));
    }
    if (status == NO_ERROR) {
      status = hook_transaction::Commit();
    } else {
      hook_transaction::Abort();
    }
  }
  installed = status == NO_ERROR;
  if (installed) {
    reshade::log::message(reshade::log::level::info,
                          "[MW2 Audio Cache] verified IW4 sound seek/read hooks installed; native ZIP state retained for fallback.");
  }
}

}  // namespace mw2_sound_cache

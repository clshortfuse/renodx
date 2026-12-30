#pragma once

#include <Windows.h>
#include <include/reshade.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <sstream>
#include <string>

// ============================================================================
// Call of Duty: World at War Checkpoint Vision-Set & HDR Tonemap Pass Fix
// ============================================================================
//
// Stock Steam CoDWaW.exe (v1.7, TimeDateStamp 0x4AEA1F46, SizeOfImage 0x4B11000)
// has a checkpoint save/restore bug in its vision-set handling:
//
//   1. When a checkpoint saves while CS_VISIONSET_NAKED (0x588) has no entry
//      for the player, PlayerCmd_GetVisionSetNaked() returns "" (empty string).
//   2. On checkpoint reload, Callback_SaveRestored() calls:
//          player VisionSetNaked( player.savedVisionSet, 0.1 );
//      with savedVisionSet == "".
//   3. PlayerCmd_VisionSetNaked() formats "\"%s\" %i" -> "\"\" 100", then
//      Info_SetValueForKey() strips '"' (0x22), leaving " 100".
//   4. CG_VisionSetConfigString_Naked() parses "100" as the vision-set name
//      and duration 0, fails to open vision/100.vision, and falls back to
//      vision/default.vision (r_filmEnable = 0) into Current[0] while leaving
//      the real pre-reload vision intact in To[0].
//   5. When r_filmEnable == 0, RB_UsingColorManipulation() returns false and
//      RB_ProcessPostEffects() skips postfx_color (0x31031D0A) completely —
//      losing both the level's color grade and RenoDX's entire HDR tonemapper.
//
// This module installs five signature-verified hooks on the exact retail EXE:
//   - PlayerCmd_VisionSetNaked (RVA 0x127802) & GScr_VisionSetNaked (RVA 0x127653):
//       ignore empty or all-numeric corrupted vision names instead of writing
//       "\"\" 100" into CS_VISIONSET_NAKED.
//   - PlayerCmd_GetVisionSetNaked (RVA 0x12799C):
//       if CS_VISIONSET_NAKED yields an empty/numeric name, fall back to
//       cg->visionNameNaked (or mapname) so subsequent checkpoints save the
//       real active vision set.
//   - CG_VisionSetApplyToRefdef (RVA 0x063B70):
//       auto-heal already-corrupted checkpoints (where cg->visionNameNaked is
//       all ASCII digits like "100") by restoring To[0] (if valid) or loading
//       vision/<mapname>.vision via CG_VisionSet_LoadCached.
//   - RB_UsingColorManipulation (RVA 0x333920):
//       when RenoDX HDR tonemapping is active (non-Vanilla), return true even
//       on legitimate r_filmEnable == 0 vision files so 0x31031D0A still runs
//       with WaW's identity film constants (4095.0 / 1/4096) and tonemaps FP16
//       highlights cleanly before HUD rendering.

namespace codwaw_vision_fix {

constexpr DWORD kTargetTimestamp = 0x4AEA1F46u;
constexpr DWORD kTargetSizeOfImage = 0x04B11000u;

constexpr uintptr_t kDvarFindMalleableRva = 0x001EDE30u;
constexpr uintptr_t kVisionLoadCachedRva = 0x00062E80u;

// Client cg_t vision-set arrays (6 slots * 0xBC bytes each, slot 0 = naked).
constexpr uintptr_t kCgVisionFrom0Rva = 0x031CD864u;     // VA 0x035CD864
constexpr uintptr_t kCgVisionTo0Rva = 0x031CDCCCu;       // VA 0x035CDCCC
constexpr uintptr_t kCgVisionCurrent0Rva = 0x031CE134u;  // VA 0x035CE134
constexpr uintptr_t kCgVisionLerp0Rva = 0x031CE59Cu;     // VA 0x035CE59C
constexpr uintptr_t kCgVisionNameNakedRva = 0x031CE5E4u; // VA 0x035CE5E4
constexpr size_t kVisionVarsSize = 0xBCu;
constexpr size_t kVisionFilmEnableOffset = 0x2Cu;
constexpr size_t kVisionNameSize = 64u;

constexpr int8_t kDvarTypeString = 7;

// Hook 1: PlayerCmd_VisionSetNaked (before va("\"%s\" %i", eax, esi))
constexpr uintptr_t kPlayerVisionSetHookRva = 0x00127802u;
constexpr uintptr_t kPlayerVisionSetResumeRva = 0x00127809u;
constexpr uintptr_t kPlayerVisionSetSkipRva = 0x0012784Au;
constexpr std::array<uint8_t, 7> kPlayerVisionSetOrig = {
    0x56u, 0x50u, 0x68u, 0x3Cu, 0x49u, 0x86u, 0x00u};

// Hook 2: GScr_VisionSetNaked (before va("\"%s\" %i", edi, ebp))
constexpr uintptr_t kGlobalVisionSetHookRva = 0x00127653u;
constexpr uintptr_t kGlobalVisionSetResumeRva = 0x0012765Au;
constexpr uintptr_t kGlobalVisionSetSkipRva = 0x001276A6u;
constexpr std::array<uint8_t, 7> kGlobalVisionSetOrig = {
    0x55u, 0x57u, 0x68u, 0x3Cu, 0x49u, 0x86u, 0x00u};

// Hook 3: PlayerCmd_GetVisionSetNaked (before Scr_AddString(buf) on empty/truncated path)
constexpr uintptr_t kGetVisionSetHookRva = 0x0012799Cu;
constexpr uintptr_t kGetVisionSetResumeRva = 0x001279A2u;
constexpr std::array<uint8_t, 6> kGetVisionSetOrig = {
    0x8Du, 0x04u, 0x24u, 0x50u, 0x33u, 0xC0u};

// Hook 4: CG_VisionSetApplyToRefdef entry
constexpr uintptr_t kApplyRefdefHookRva = 0x00063B70u;
constexpr uintptr_t kApplyRefdefResumeRva = 0x00063B75u;
constexpr std::array<uint8_t, 5> kApplyRefdefOrig = {
    0x83u, 0xECu, 0x24u, 0x33u, 0xC9u};

// Hook 5: RB_UsingColorManipulation entry
constexpr uintptr_t kUsingColorManipHookRva = 0x00333920u;
constexpr uintptr_t kUsingColorManipResumeRva = 0x00333927u;
constexpr std::array<uint8_t, 7> kUsingColorManipOrig = {
    0x80u, 0xB9u, 0x7Du, 0x56u, 0x00u, 0x00u, 0x00u};

// Signature check for CG_VisionSet_LoadCached entry
constexpr std::array<uint8_t, 12> kVisionLoadCachedSig = {
    0x53u, 0x55u, 0x8Bu, 0x6Cu, 0x24u, 0x0Cu, 0x80u, 0x7Du, 0x00u, 0x00u, 0x56u, 0x57u};

struct DvarMinimal {
  const char* name;         // +0x00
  const char* description;  // +0x04
  uint16_t flags;           // +0x08
  int8_t type;              // +0x0A
  char modified;            // +0x0B
  char padding[4];          // +0x0C
  const char* current_str;  // +0x10
};

using FindDvarFn = DvarMinimal*(__cdecl*)(const char* name);
using LoadVisionCachedThunkFn = int(__cdecl*)(void* dst, const char* name);

inline std::atomic<bool> g_installed{false};
inline std::atomic<bool> g_install_attempted{false};
inline volatile uint32_t g_force_hdr_color_grade_pass = 0u;

inline void* g_stub_player_vision = nullptr;
inline void* g_stub_global_vision = nullptr;
inline void* g_stub_get_vision = nullptr;
inline void* g_stub_apply_refdef = nullptr;
inline void* g_stub_using_color_manip = nullptr;
inline void* g_thunk_load_vision_cached = nullptr;

inline std::array<uint8_t, kPlayerVisionSetOrig.size()> g_saved_player_vision = {};
inline std::array<uint8_t, kGlobalVisionSetOrig.size()> g_saved_global_vision = {};
inline std::array<uint8_t, kGetVisionSetOrig.size()> g_saved_get_vision = {};
inline std::array<uint8_t, kApplyRefdefOrig.size()> g_saved_apply_refdef = {};
inline std::array<uint8_t, kUsingColorManipOrig.size()> g_saved_using_color_manip = {};

inline void LogInfo(const std::string& message) {
  reshade::log::message(reshade::log::level::info, message.c_str());
}

inline void LogWarning(const std::string& message) {
  reshade::log::message(reshade::log::level::warning, message.c_str());
}

inline uintptr_t ExeBase() {
  return reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
}

inline bool IsReadableProtection(DWORD protect) {
  if ((protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u) return false;
  switch (protect & 0xFFu) {
    case PAGE_READONLY:
    case PAGE_READWRITE:
    case PAGE_WRITECOPY:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
      return true;
    default:
      return false;
  }
}

inline bool IsExecutableProtection(DWORD protect) {
  if ((protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0u) return false;
  switch (protect & 0xFFu) {
    case PAGE_EXECUTE:
    case PAGE_EXECUTE_READ:
    case PAGE_EXECUTE_READWRITE:
    case PAGE_EXECUTE_WRITECOPY:
      return true;
    default:
      return false;
  }
}

inline bool IsReadableRange(const void* address, size_t size) {
  if (address == nullptr || size == 0u) return false;
  const uintptr_t begin = reinterpret_cast<uintptr_t>(address);
  const uintptr_t end = begin + size;
  if (end < begin) return false;
  uintptr_t cursor = begin;
  while (cursor < end) {
    MEMORY_BASIC_INFORMATION mbi = {};
    if (VirtualQuery(reinterpret_cast<const void*>(cursor), &mbi, sizeof(mbi)) == 0u)
      return false;
    if (mbi.State != MEM_COMMIT || !IsReadableProtection(mbi.Protect))
      return false;
    const uintptr_t region_end =
        reinterpret_cast<uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
    if (region_end <= cursor) return false;
    cursor = std::min(end, region_end);
  }
  return true;
}

inline bool TargetBuildMatches() {
  const uintptr_t base = ExeBase();
  if (base == 0u) return false;
  if (!IsReadableRange(reinterpret_cast<const void*>(base), sizeof(IMAGE_DOS_HEADER)))
    return false;
  const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
  const uintptr_t nt_addr = base + static_cast<uintptr_t>(dos->e_lfanew);
  if (!IsReadableRange(reinterpret_cast<const void*>(nt_addr), sizeof(IMAGE_NT_HEADERS)))
    return false;
  const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(nt_addr);
  return nt->Signature == IMAGE_NT_SIGNATURE
      && nt->FileHeader.Machine == IMAGE_FILE_MACHINE_I386
      && nt->FileHeader.TimeDateStamp == kTargetTimestamp
      && nt->OptionalHeader.SizeOfImage == kTargetSizeOfImage;
}

inline bool WriteExecBytes(void* destination, const void* source, size_t size) {
  if (destination == nullptr || source == nullptr || size == 0u) return false;
  DWORD old_protect = 0u;
  if (!VirtualProtect(destination, size, PAGE_EXECUTE_READWRITE, &old_protect))
    return false;
  std::memcpy(destination, source, size);
  FlushInstructionCache(GetCurrentProcess(), destination, size);
  DWORD ignored = 0u;
  VirtualProtect(destination, size, old_protect, &ignored);
  return true;
}

inline bool IsAsciiDigit(char c) {
  return c >= '0' && c <= '9';
}

inline bool IsValidVisionChar(char c) {
  return (c >= 'a' && c <= 'z')
      || (c >= 'A' && c <= 'Z')
      || (c >= '0' && c <= '9')
      || c == '_' || c == '-';
}

inline bool IsAllAsciiDigits(const char* text, size_t max_len = kVisionNameSize) {
  if (text == nullptr || text[0] == '\0') return false;
  for (size_t i = 0u; i < max_len; ++i) {
    const char c = text[i];
    if (c == '\0') return i > 0u;
    if (!IsAsciiDigit(c)) return false;
  }
  return true;
}

inline bool IsSafeVisionName(const char* text, size_t max_len = kVisionNameSize) {
  if (text == nullptr || text[0] == '\0') return false;
  bool all_digits = true;
  for (size_t i = 0u; i < max_len; ++i) {
    const char c = text[i];
    if (c == '\0') return i > 0u && !all_digits;
    if (!IsValidVisionChar(c)) return false;
    if (!IsAsciiDigit(c)) all_digits = false;
  }
  return !all_digits;
}

inline bool EqualsInsensitiveAscii(const char* a, const char* b) {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    char ca = *a++;
    char cb = *b++;
    if (ca >= 'A' && ca <= 'Z') ca = static_cast<char>(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = static_cast<char>(cb - 'A' + 'a');
    if (ca != cb) return false;
  }
  return *a == '\0' && *b == '\0';
}

inline const char* ResolveMapName() {
  const uintptr_t base = ExeBase();
  if (base == 0u) return nullptr;
  const uintptr_t find_addr = base + kDvarFindMalleableRva;
  MEMORY_BASIC_INFORMATION mbi = {};
  if (VirtualQuery(reinterpret_cast<const void*>(find_addr), &mbi, sizeof(mbi)) == 0u
      || mbi.State != MEM_COMMIT
      || !IsExecutableProtection(mbi.Protect)) {
    return nullptr;
  }
  const auto find_dvar = reinterpret_cast<FindDvarFn>(find_addr);
  DvarMinimal* dvar = find_dvar("mapname");
  if (dvar == nullptr || !IsReadableRange(dvar, sizeof(DvarMinimal))) return nullptr;
  if (dvar->type != kDvarTypeString || dvar->current_str == nullptr) return nullptr;
  if (!IsReadableRange(dvar->current_str, 1u)) return nullptr;
  if (!IsSafeVisionName(dvar->current_str)) return nullptr;
  return dvar->current_str;
}

inline void CopyStringBounded(char* dst, size_t dst_size, const char* src) {
  if (dst == nullptr || dst_size == 0u || src == nullptr) return;
  size_t i = 0u;
  for (; i + 1u < dst_size && src[i] != '\0'; ++i) {
    dst[i] = src[i];
  }
  dst[i] = '\0';
}

// Called from Hook 1 & Hook 2 before formatting "\"%s\" %i".
// Rejects empty strings (from Callback_SaveRestored when savedVisionSet == "")
// and all-digit strings (like "100") so CS_VISIONSET_NAKED is never corrupted.
inline uint8_t __cdecl ShouldAllowVisionSetName(const char* name) {
  if (name == nullptr || !IsReadableRange(name, 1u)) return 0u;
  if (name[0] == '\0' || IsAllAsciiDigits(name)) {
    return 0u;
  }
  return 1u;
}

// Called from Hook 3 right before Scr_AddString(buf) when GetVisionSetNaked()
// produced an empty or truncated buffer (e.g. CS_VISIONSET_NAKED cleared across
// a checkpoint load). Supplies cg->visionNameNaked or mapname so future
// checkpoints store the true active vision set in player.savedVisionSet.
inline void __cdecl ResolveFallbackVisionNameIntoBuffer(char* buf) {
  if (buf == nullptr) return;
  if (buf[0] != '\0' && !IsAllAsciiDigits(buf)) return;

  const uintptr_t base = ExeBase();
  if (base == 0u) return;

  const auto* naked_name = reinterpret_cast<const char*>(base + kCgVisionNameNakedRva);
  if (IsReadableRange(naked_name, kVisionNameSize)
      && IsSafeVisionName(naked_name)
      && !EqualsInsensitiveAscii(naked_name, "default")) {
    CopyStringBounded(buf, kVisionNameSize, naked_name);
    return;
  }

  const char* map_name = ResolveMapName();
  if (map_name != nullptr) {
    CopyStringBounded(buf, kVisionNameSize, map_name);
  }
}

// Called from Hook 4 on the client thread right before CG_VisionSetApplyToRefdef
// copies Current[0] to refdef. Automatically repairs already-corrupted saves
// (such as see2-1.svg) whose cg->visionNameNaked was saved as "100".
inline void __cdecl HealCorruptedClientVisionSet() {
  const uintptr_t base = ExeBase();
  if (base == 0u) return;

  auto* naked_name = reinterpret_cast<char*>(base + kCgVisionNameNakedRva);
  // Ultra-fast common path: first character is almost never a digit.
  if (!IsAsciiDigit(naked_name[0])) return;
  if (!IsAllAsciiDigits(naked_name)) return;

  char corrupted_copy[kVisionNameSize] = {};
  CopyStringBounded(corrupted_copy, sizeof(corrupted_copy), naked_name);

  auto* from0 = reinterpret_cast<uint8_t*>(base + kCgVisionFrom0Rva);
  auto* to0 = reinterpret_cast<uint8_t*>(base + kCgVisionTo0Rva);
  auto* current0 = reinterpret_cast<uint8_t*>(base + kCgVisionCurrent0Rva);
  auto* lerp0 = reinterpret_cast<uint32_t*>(base + kCgVisionLerp0Rva);

  const char* map_name = ResolveMapName();

  // Case 1: CG_VisionSetStartLerp_To with duration 0 only overwrote Current[0]
  // with default.vision while leaving the exact pre-corruption visionSetVars_t
  // (including sub-area visions like see1_fire or ber2_subway) intact in To[0].
  if (to0[kVisionFilmEnableOffset] != 0u) {
    std::memcpy(current0, to0, kVisionVarsSize);
    std::memcpy(from0, to0, kVisionVarsSize);
    lerp0[2] = 1u;  // VISIONSETLERP_NONE (active, settled)
    const char* restored_name = (map_name != nullptr) ? map_name : "recovered";
    CopyStringBounded(naked_name, kVisionNameSize, restored_name);

    std::stringstream s;
    s << "[CoDWaW Vision Fix] Recovered corrupted checkpoint vision set '"
      << corrupted_copy << "' -> '" << restored_name
      << "' (restored intact pre-reload vision from To[0], r_filmEnable=1).";
    LogInfo(s.str());
    return;
  }

  // Case 2: To[0] also lost r_filmEnable; reload vision/<mapname>.vision via
  // WaW's own CG_VisionSet_LoadCached.
  if (map_name != nullptr && g_thunk_load_vision_cached != nullptr) {
    const auto load_cached =
        reinterpret_cast<LoadVisionCachedThunkFn>(g_thunk_load_vision_cached);
    if (load_cached(current0, map_name) != 0) {
      std::memcpy(to0, current0, kVisionVarsSize);
      std::memcpy(from0, current0, kVisionVarsSize);
      lerp0[2] = 1u;
      CopyStringBounded(naked_name, kVisionNameSize, map_name);

      std::stringstream s;
      s << "[CoDWaW Vision Fix] Recovered corrupted checkpoint vision set '"
        << corrupted_copy << "' -> '" << map_name
        << "' (reloaded via CG_VisionSet_LoadCached, r_filmEnable="
        << static_cast<int>(current0[kVisionFilmEnableOffset]) << ").";
      LogInfo(s.str());
      return;
    }
  }

  // Prevent repeated recovery attempts if mapname was unavailable.
  CopyStringBounded(naked_name, kVisionNameSize, "default");
  std::stringstream s;
  s << "[CoDWaW Vision Fix] Cleared corrupted numeric vision set '"
    << corrupted_copy << "' (no map vision available to restore).";
  LogWarning(s.str());
}

inline void SetForceHdrColorGradePass(bool enabled) {
  InterlockedExchange(
      reinterpret_cast<volatile LONG*>(&g_force_hdr_color_grade_pass),
      enabled ? 1L : 0L);
}

inline void* BuildLoadVisionCachedThunk(uintptr_t base) {
  auto* thunk = reinterpret_cast<uint8_t*>(VirtualAlloc(
      nullptr, 64u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (thunk == nullptr) return nullptr;

  size_t o = 0u;
  auto b = [&](uint8_t v) { thunk[o++] = v; };
  auto d = [&](uint32_t v) {
    std::memcpy(thunk + o, &v, sizeof(v));
    o += sizeof(v);
  };

  // int __cdecl thunk(void* dst [esp+4], const char* name [esp+8])
  //   mov eax, [esp + 4]
  //   mov ecx, [esp + 8]
  //   push ecx
  //   mov edx, base + kVisionLoadCachedRva
  //   call edx
  //   add esp, 4
  //   movzx eax, al
  //   ret
  b(0x8Bu); b(0x44u); b(0x24u); b(0x04u);
  b(0x8Bu); b(0x4Cu); b(0x24u); b(0x08u);
  b(0x51u);
  b(0xBAu); d(static_cast<uint32_t>(base + kVisionLoadCachedRva));
  b(0xFFu); b(0xD2u);
  b(0x83u); b(0xC4u); b(0x04u);
  b(0x0Fu); b(0xB6u); b(0xC0u);
  b(0xC3u);

  FlushInstructionCache(GetCurrentProcess(), thunk, o);
  return thunk;
}

template <size_t N>
inline bool InstallJmpPatch(
    uintptr_t target_addr,
    void* stub_addr,
    std::array<uint8_t, N>& saved_out) {
  static_assert(N >= 5u);
  auto* target = reinterpret_cast<uint8_t*>(target_addr);
  std::memcpy(saved_out.data(), target, N);

  std::array<uint8_t, N> patch = {};
  patch.fill(0x90u);
  patch[0] = 0xE9u;
  const intptr_t delta =
      reinterpret_cast<intptr_t>(stub_addr) - reinterpret_cast<intptr_t>(target + 5u);
  if (delta < std::numeric_limits<int32_t>::min()
      || delta > std::numeric_limits<int32_t>::max()) {
    return false;
  }
  const int32_t rel32 = static_cast<int32_t>(delta);
  std::memcpy(patch.data() + 1u, &rel32, sizeof(rel32));
  return WriteExecBytes(target, patch.data(), patch.size());
}

template <size_t N>
inline void* BuildVisionSetFilterStub(
    uint8_t push_name_reg_opcode,
    const std::array<uint8_t, N>& orig,
    uintptr_t resume_addr,
    uintptr_t skip_addr) {
  auto* stub = reinterpret_cast<uint8_t*>(VirtualAlloc(
      nullptr, 128u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (stub == nullptr) return nullptr;

  size_t o = 0u;
  auto b = [&](uint8_t v) { stub[o++] = v; };
  auto d = [&](uint32_t v) {
    std::memcpy(stub + o, &v, sizeof(v));
    o += sizeof(v);
  };
  auto abs_jmp = [&](uintptr_t addr) {
    b(0x68u); d(static_cast<uint32_t>(addr)); b(0xC3u);
  };

  b(0x60u);                      // pushad
  b(0x9Cu);                      // pushfd
  b(push_name_reg_opcode);       // push eax (or push edi)
  b(0xB8u); d(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&ShouldAllowVisionSetName)));
  b(0xFFu); b(0xD0u);            // call eax
  b(0x83u); b(0xC4u); b(0x04u);  // add esp, 4
  b(0x84u); b(0xC0u);            // test al, al
  b(0x74u);
  const size_t jz_skip = o++;

  // Allow path
  b(0x9Du);                      // popfd
  b(0x61u);                      // popad
  for (uint8_t value : orig) b(value);
  abs_jmp(resume_addr);

  // Skip path
  const size_t skip_label = o;
  b(0x9Du);                      // popfd
  b(0x61u);                      // popad
  abs_jmp(skip_addr);

  const intptr_t rel = static_cast<intptr_t>(skip_label) - static_cast<intptr_t>(jz_skip + 1u);
  if (rel < -128 || rel > 127) {
    VirtualFree(stub, 0u, MEM_RELEASE);
    return nullptr;
  }
  stub[jz_skip] = static_cast<uint8_t>(static_cast<int8_t>(rel));
  FlushInstructionCache(GetCurrentProcess(), stub, o);
  return stub;
}

inline void* BuildGetVisionSetStub(uintptr_t resume_addr) {
  auto* stub = reinterpret_cast<uint8_t*>(VirtualAlloc(
      nullptr, 128u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (stub == nullptr) return nullptr;

  size_t o = 0u;
  auto b = [&](uint8_t v) { stub[o++] = v; };
  auto d = [&](uint32_t v) {
    std::memcpy(stub + o, &v, sizeof(v));
    o += sizeof(v);
  };

  b(0x60u);                                    // pushad (32 bytes)
  b(0x9Cu);                                    // pushfd (4 bytes -> total 0x24)
  b(0x8Du); b(0x44u); b(0x24u); b(0x24u);      // lea eax, [esp + 0x24]
  b(0x50u);                                    // push eax
  b(0xB8u); d(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&ResolveFallbackVisionNameIntoBuffer)));
  b(0xFFu); b(0xD0u);                          // call eax
  b(0x83u); b(0xC4u); b(0x04u);                // add esp, 4
  b(0x9Du);                                    // popfd
  b(0x61u);                                    // popad
  for (uint8_t value : kGetVisionSetOrig) b(value);
  b(0x68u); d(static_cast<uint32_t>(resume_addr));
  b(0xC3u);

  FlushInstructionCache(GetCurrentProcess(), stub, o);
  return stub;
}

inline void* BuildApplyRefdefStub(uintptr_t resume_addr) {
  auto* stub = reinterpret_cast<uint8_t*>(VirtualAlloc(
      nullptr, 128u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (stub == nullptr) return nullptr;

  size_t o = 0u;
  auto b = [&](uint8_t v) { stub[o++] = v; };
  auto d = [&](uint32_t v) {
    std::memcpy(stub + o, &v, sizeof(v));
    o += sizeof(v);
  };

  b(0x60u);                                    // pushad
  b(0x9Cu);                                    // pushfd
  b(0xB8u); d(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&HealCorruptedClientVisionSet)));
  b(0xFFu); b(0xD0u);                          // call eax
  b(0x9Du);                                    // popfd
  b(0x61u);                                    // popad
  for (uint8_t value : kApplyRefdefOrig) b(value);
  b(0x68u); d(static_cast<uint32_t>(resume_addr));
  b(0xC3u);

  FlushInstructionCache(GetCurrentProcess(), stub, o);
  return stub;
}

inline void* BuildUsingColorManipStub(uintptr_t resume_addr) {
  auto* stub = reinterpret_cast<uint8_t*>(VirtualAlloc(
      nullptr, 64u, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE));
  if (stub == nullptr) return nullptr;

  size_t o = 0u;
  auto b = [&](uint8_t v) { stub[o++] = v; };
  auto d = [&](uint32_t v) {
    std::memcpy(stub + o, &v, sizeof(v));
    o += sizeof(v);
  };

  // cmp dword ptr [&g_force_hdr_color_grade_pass], 0
  b(0x83u); b(0x3Du);
  d(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&g_force_hdr_color_grade_pass)));
  b(0x00u);
  b(0x74u);
  const size_t je_orig = o++;

  // Forced HDR path: return true (al = 1)
  b(0xB0u); b(0x01u);  // mov al, 1
  b(0xC3u);            // ret

  // Vanilla path: replay original cmp byte ptr [ecx + 0x567d], 0 and resume
  const size_t orig_label = o;
  for (uint8_t value : kUsingColorManipOrig) b(value);
  b(0x68u); d(static_cast<uint32_t>(resume_addr));
  b(0xC3u);

  stub[je_orig] = static_cast<uint8_t>(static_cast<int8_t>(
      static_cast<intptr_t>(orig_label) - static_cast<intptr_t>(je_orig + 1u)));
  FlushInstructionCache(GetCurrentProcess(), stub, o);
  return stub;
}

inline void FreeAllStubs() {
  auto free_stub = [](void*& ptr) {
    if (ptr != nullptr) {
      VirtualFree(ptr, 0u, MEM_RELEASE);
      ptr = nullptr;
    }
  };
  free_stub(g_stub_player_vision);
  free_stub(g_stub_global_vision);
  free_stub(g_stub_get_vision);
  free_stub(g_stub_apply_refdef);
  free_stub(g_stub_using_color_manip);
  free_stub(g_thunk_load_vision_cached);
}

inline bool Install() {
  if (g_installed.load(std::memory_order_acquire)) return true;
  if (g_install_attempted.exchange(true, std::memory_order_acq_rel)) return false;
  if (!TargetBuildMatches()) return false;

  const uintptr_t base = ExeBase();
  if (base == 0u) return false;

  const bool sig_ok =
      std::memcmp(reinterpret_cast<const void*>(base + kPlayerVisionSetHookRva),
                  kPlayerVisionSetOrig.data(), kPlayerVisionSetOrig.size()) == 0
      && std::memcmp(reinterpret_cast<const void*>(base + kGlobalVisionSetHookRva),
                     kGlobalVisionSetOrig.data(), kGlobalVisionSetOrig.size()) == 0
      && std::memcmp(reinterpret_cast<const void*>(base + kGetVisionSetHookRva),
                     kGetVisionSetOrig.data(), kGetVisionSetOrig.size()) == 0
      && std::memcmp(reinterpret_cast<const void*>(base + kApplyRefdefHookRva),
                     kApplyRefdefOrig.data(), kApplyRefdefOrig.size()) == 0
      && std::memcmp(reinterpret_cast<const void*>(base + kUsingColorManipHookRva),
                     kUsingColorManipOrig.data(), kUsingColorManipOrig.size()) == 0
      && std::memcmp(reinterpret_cast<const void*>(base + kVisionLoadCachedRva),
                     kVisionLoadCachedSig.data(), kVisionLoadCachedSig.size()) == 0;

  if (!sig_ok) {
    LogWarning(
        "[CoDWaW Vision Fix] Signature verification failed; checkpoint vision & HDR postfx hooks not installed.");
    return false;
  }

  g_thunk_load_vision_cached = BuildLoadVisionCachedThunk(base);
  g_stub_player_vision = BuildVisionSetFilterStub(
      0x50u, kPlayerVisionSetOrig, base + kPlayerVisionSetResumeRva, base + kPlayerVisionSetSkipRva);
  g_stub_global_vision = BuildVisionSetFilterStub(
      0x57u, kGlobalVisionSetOrig, base + kGlobalVisionSetResumeRva, base + kGlobalVisionSetSkipRva);
  g_stub_get_vision = BuildGetVisionSetStub(base + kGetVisionSetResumeRva);
  g_stub_apply_refdef = BuildApplyRefdefStub(base + kApplyRefdefResumeRva);
  g_stub_using_color_manip = BuildUsingColorManipStub(base + kUsingColorManipResumeRva);

  if (g_thunk_load_vision_cached == nullptr
      || g_stub_player_vision == nullptr
      || g_stub_global_vision == nullptr
      || g_stub_get_vision == nullptr
      || g_stub_apply_refdef == nullptr
      || g_stub_using_color_manip == nullptr) {
    FreeAllStubs();
    LogWarning("[CoDWaW Vision Fix] Failed to allocate executable stubs.");
    return false;
  }

  bool p1 = false, p2 = false, p3 = false, p4 = false, p5 = false;
  p1 = InstallJmpPatch(base + kPlayerVisionSetHookRva, g_stub_player_vision, g_saved_player_vision);
  if (p1) p2 = InstallJmpPatch(base + kGlobalVisionSetHookRva, g_stub_global_vision, g_saved_global_vision);
  if (p2) p3 = InstallJmpPatch(base + kGetVisionSetHookRva, g_stub_get_vision, g_saved_get_vision);
  if (p3) p4 = InstallJmpPatch(base + kApplyRefdefHookRva, g_stub_apply_refdef, g_saved_apply_refdef);
  if (p4) p5 = InstallJmpPatch(base + kUsingColorManipHookRva, g_stub_using_color_manip, g_saved_using_color_manip);

  if (!p1 || !p2 || !p3 || !p4 || !p5) {
    if (p5) WriteExecBytes(reinterpret_cast<void*>(base + kUsingColorManipHookRva), g_saved_using_color_manip.data(), g_saved_using_color_manip.size());
    if (p4) WriteExecBytes(reinterpret_cast<void*>(base + kApplyRefdefHookRva), g_saved_apply_refdef.data(), g_saved_apply_refdef.size());
    if (p3) WriteExecBytes(reinterpret_cast<void*>(base + kGetVisionSetHookRva), g_saved_get_vision.data(), g_saved_get_vision.size());
    if (p2) WriteExecBytes(reinterpret_cast<void*>(base + kGlobalVisionSetHookRva), g_saved_global_vision.data(), g_saved_global_vision.size());
    if (p1) WriteExecBytes(reinterpret_cast<void*>(base + kPlayerVisionSetHookRva), g_saved_player_vision.data(), g_saved_player_vision.size());
    FreeAllStubs();
    LogWarning("[CoDWaW Vision Fix] Failed to patch one or more hooks; all patches rolled back.");
    return false;
  }

  g_installed.store(true, std::memory_order_release);
  LogInfo(
      "[CoDWaW Vision Fix] Installed checkpoint vision-set guard/recovery (RVAs 0x127802, 0x127653, 0x12799C, 0x63B70) and HDR postfx_color guarantee (RVA 0x333920).");
  return true;
}

inline void Shutdown() {
  if (!g_installed.exchange(false, std::memory_order_acq_rel)) return;
  SetForceHdrColorGradePass(false);

  const uintptr_t base = ExeBase();
  if (base != 0u) {
    WriteExecBytes(reinterpret_cast<void*>(base + kUsingColorManipHookRva), g_saved_using_color_manip.data(), g_saved_using_color_manip.size());
    WriteExecBytes(reinterpret_cast<void*>(base + kApplyRefdefHookRva), g_saved_apply_refdef.data(), g_saved_apply_refdef.size());
    WriteExecBytes(reinterpret_cast<void*>(base + kGetVisionSetHookRva), g_saved_get_vision.data(), g_saved_get_vision.size());
    WriteExecBytes(reinterpret_cast<void*>(base + kGlobalVisionSetHookRva), g_saved_global_vision.data(), g_saved_global_vision.size());
    WriteExecBytes(reinterpret_cast<void*>(base + kPlayerVisionSetHookRva), g_saved_player_vision.data(), g_saved_player_vision.size());
  }
  FreeAllStubs();
}

}  // namespace codwaw_vision_fix

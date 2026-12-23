/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace renodx::utils::process_probe {

constexpr uint32_t MAGIC = 0x42525052u;  // RPRB
constexpr uint32_t VERSION = 1u;
constexpr size_t PAYLOAD_CAPACITY = 16u * 1024u;

struct Storage {
  uint32_t magic = 0u;
  uint32_t version = VERSION;
  std::atomic<uint32_t> sequence = 0u;
  uint32_t payload_size = 0u;
  std::array<char, PAYLOAD_CAPACITY> payload = {};
};

[[nodiscard]] inline bool IsValidName(std::string_view name) {
  if (name.empty() || name.size() > 64u) return false;
  return std::all_of(name.begin(), name.end(), [](const char character) {
    const auto value = static_cast<unsigned char>(character);
    return std::isalnum(value) != 0 || character == '-' || character == '_' || character == '.';
  });
}

[[nodiscard]] inline std::wstring BuildMappingName(std::string_view name) {
  if (!IsValidName(name)) return {};
  std::wstring wide_name(name.begin(), name.end());
  return L"Local\\RenoDX.ProcessProbe." + std::to_wstring(::GetCurrentProcessId()) + L"." + wide_name;
}

class Publisher {
 public:
  Publisher() = default;
  Publisher(const Publisher&) = delete;
  Publisher& operator=(const Publisher&) = delete;

  ~Publisher() { Close(); }

  [[nodiscard]] bool Open(std::string_view name) {
    Close();
    const auto mapping_name = BuildMappingName(name);
    if (mapping_name.empty()) return false;

    mapping_handle = ::CreateFileMappingW(
        INVALID_HANDLE_VALUE,
        nullptr,
        PAGE_READWRITE,
        0u,
        sizeof(Storage),
        mapping_name.c_str());
    if (mapping_handle == nullptr) return false;

    const bool initialize = ::GetLastError() != ERROR_ALREADY_EXISTS;
    storage = static_cast<Storage*>(::MapViewOfFile(mapping_handle, FILE_MAP_ALL_ACCESS, 0u, 0u, sizeof(Storage)));
    if (storage == nullptr) {
      Close();
      return false;
    }
    if (initialize) {
      std::construct_at(storage);
      std::atomic_thread_fence(std::memory_order_release);
      storage->magic = MAGIC;
    }
    if (storage->magic != MAGIC || storage->version != VERSION) {
      Close();
      return false;
    }
    return true;
  }

  [[nodiscard]] bool Publish(std::string_view payload) const {
    if (storage == nullptr || payload.size() >= PAYLOAD_CAPACITY) return false;

    storage->sequence.fetch_add(1u, std::memory_order_acq_rel);
    std::atomic_thread_fence(std::memory_order_release);
    std::memcpy(storage->payload.data(), payload.data(), payload.size());
    storage->payload[payload.size()] = '\0';
    storage->payload_size = static_cast<uint32_t>(payload.size());
    storage->sequence.fetch_add(1u, std::memory_order_release);
    return true;
  }

  void Close() {
    if (storage != nullptr) {
      ::UnmapViewOfFile(storage);
      storage = nullptr;
    }
    if (mapping_handle != nullptr) {
      ::CloseHandle(mapping_handle);
      mapping_handle = nullptr;
    }
  }

 private:
  HANDLE mapping_handle = nullptr;
  Storage* storage = nullptr;
};

[[nodiscard]] inline std::optional<std::string> Read(std::string_view name) {
  const auto mapping_name = BuildMappingName(name);
  if (mapping_name.empty()) return std::nullopt;

  auto* const mapping = ::OpenFileMappingW(FILE_MAP_READ, FALSE, mapping_name.c_str());
  if (mapping == nullptr) return std::nullopt;
  const auto* storage = static_cast<const Storage*>(::MapViewOfFile(mapping, FILE_MAP_READ, 0u, 0u, sizeof(Storage)));
  if (storage == nullptr) {
    ::CloseHandle(mapping);
    return std::nullopt;
  }

  std::optional<std::string> result;
  if (storage->magic == MAGIC) {
    std::atomic_thread_fence(std::memory_order_acquire);
    if (storage->version == VERSION) {
      for (uint32_t attempt = 0u; attempt < 4u; ++attempt) {
        const auto before = storage->sequence.load(std::memory_order_acquire);
        if ((before & 1u) != 0u) continue;
        const auto size = storage->payload_size;
        if (size >= PAYLOAD_CAPACITY) break;
        std::string copy(storage->payload.data(), size);
        std::atomic_thread_fence(std::memory_order_acquire);
        const auto after = storage->sequence.load(std::memory_order_acquire);
        if (before == after && (after & 1u) == 0u) {
          result = std::move(copy);
          break;
        }
      }
    }
  }

  ::UnmapViewOfFile(storage);
  ::CloseHandle(mapping);
  return result;
}

}  // namespace renodx::utils::process_probe

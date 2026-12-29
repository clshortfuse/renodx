/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <mutex>
#include <optional>

#include <include/reshade.hpp>

#include "../../../utils/detour.hpp"
#include "../../../utils/hash.hpp"
#include "../../../utils/log.hpp"
#include "../../../utils/path.hpp"


namespace hatintime::projection_jitter {

enum class SetupStatus : uint8_t {
  NOT_CHECKED,
  UNSUPPORTED_EXECUTABLE,
  FAILED,
  ATTACHED,
  DETACHED,
};

inline std::atomic<SetupStatus> setup_status = SetupStatus::NOT_CHECKED;

inline bool IsAvailable() {
  return setup_status.load(std::memory_order_acquire) == SetupStatus::ATTACHED;
}

struct ExecutablePatch {
  uint32_t executable_crc32;
  uintptr_t projection_constructor_rva;
  size_t projection_matrix_offset;
  size_t viewport_width_offset;
  size_t viewport_height_offset;
  std::array<uint8_t, 16u> projection_constructor_prologue;
};

inline constexpr std::array<uint8_t, 16u> PROJECTION_CONSTRUCTOR_PROLOGUE = {
    0x48u,
    0x8Bu,
    0xC4u,
    0x48u,
    0x89u,
    0x58u,
    0x10u,
    0x48u,
    0x89u,
    0x70u,
    0x18u,
    0x48u,
    0x89u,
    0x78u,
    0x20u,
    0x55u,
};

// Adding support for a new executable should require one descriptor after the
// GPU-upload-seeded backward trace proves the constructor and view layout.
inline constexpr std::array EXECUTABLE_PATCHES = {
    ExecutablePatch{
        .executable_crc32 = 0xE52F2D1Au,
        .projection_constructor_rva = 0x80A020u,
        .projection_matrix_offset = 0x250u,
        .viewport_width_offset = 0x78u,
        .viewport_height_offset = 0x7Cu,
        .projection_constructor_prologue = PROJECTION_CONSTRUCTOR_PROLOGUE,
    },
    ExecutablePatch{
        .executable_crc32 = 0x92168BFCu,
        .projection_constructor_rva = 0x80A180u,
        .projection_matrix_offset = 0x250u,
        .viewport_width_offset = 0x78u,
        .viewport_height_offset = 0x7Cu,
        .projection_constructor_prologue = PROJECTION_CONSTRUCTOR_PROLOGUE,
    },
    ExecutablePatch{
        .executable_crc32 = 0x43BF0BB3u,
        .projection_constructor_rva = 0x80A190u,
        .projection_matrix_offset = 0x250u,
        .viewport_width_offset = 0x78u,
        .viewport_height_offset = 0x7Cu,
        .projection_constructor_prologue = PROJECTION_CONSTRUCTOR_PROLOGUE,
    },
    ExecutablePatch{
        .executable_crc32 = 0xF1534F6Eu,
        .projection_constructor_rva = 0x809FA0u,
        .projection_matrix_offset = 0x250u,
        .viewport_width_offset = 0x78u,
        .viewport_height_offset = 0x7Cu,
        .projection_constructor_prologue = PROJECTION_CONSTRUCTOR_PROLOGUE,
    },
    ExecutablePatch{
        .executable_crc32 = 0xB8152FE3u,
        .projection_constructor_rva = 0x808C50u,
        .projection_matrix_offset = 0x250u,
        .viewport_width_offset = 0x78u,
        .viewport_height_offset = 0x7Cu,
        .projection_constructor_prologue = PROJECTION_CONSTRUCTOR_PROLOGUE,
    },
};

struct Config {
  bool (*is_temporal_processing_enabled)() = nullptr;
  bool (*is_jitter_enabled)() = nullptr;
  float (*get_jitter_scale)() = nullptr;
};

struct FrameState {
  std::array<float, 16u> unjittered_projection = {};
  uint64_t generation = 0u;
  uint32_t width = 0, height = 0;
  float jitter_pixels_x = 0.f;
  float jitter_pixels_y = 0.f;
};

namespace detail {

using ProjectionConstructor = void(__fastcall*)(std::byte*, uint32_t);

inline Config config = {};
inline const ExecutablePatch* active_patch = nullptr;
inline std::once_flag select_patch_once;
inline ProjectionConstructor real_projection_constructor = nullptr;
inline std::atomic<uint32_t> render_width{0u};
inline std::atomic<uint32_t> render_height{0u};
inline std::atomic<uint64_t> frame_generation{0u};
inline std::mutex published_frame_mutex;
inline std::array<FrameState, 2> published_frames{};

inline std::optional<uint32_t> ComputeExecutableCRC32() {
  std::array<wchar_t, 32768u> executable_path = {};
  SetLastError(ERROR_SUCCESS);
  const DWORD path_length = GetModuleFileNameW(
      nullptr, executable_path.data(), static_cast<DWORD>(executable_path.size()));
  if (path_length == 0u || path_length >= executable_path.size()) return std::nullopt;
  executable_path[path_length] = L'\0';
  const auto executable = renodx::utils::path::ReadBinaryFile(executable_path.data());
  if (executable.empty()) return std::nullopt;
  return renodx::utils::hash::ComputeCRC32(executable.data(), executable.size());
}

inline void SelectExecutablePatch() {
  setup_status.store(SetupStatus::FAILED, std::memory_order_release);
  const auto executable_crc32 = ComputeExecutableCRC32();
  if (!executable_crc32.has_value()) {
    renodx::utils::log::e(
        "Hat DLSS: failed to hash HatinTimeGame.exe; projection jitter disabled.");
    return;
  }

  for (const auto& patch : EXECUTABLE_PATCHES) {
    if (patch.executable_crc32 == executable_crc32.value()) {
      active_patch = &patch;
      renodx::utils::log::i(
          "Hat DLSS: selected projection-jitter patch at RVA ",
          renodx::utils::log::AsPtr(patch.projection_constructor_rva), ".");
      return;
    }
  }

  setup_status.store(SetupStatus::UNSUPPORTED_EXECUTABLE, std::memory_order_release);
  renodx::utils::log::w(
      "Hat DLSS: unsupported HatinTimeGame.exe CRC32 ",
      renodx::utils::log::AsHex(executable_crc32.value()),
      "; projection jitter disabled.");
}

inline bool IsTemporalProcessingEnabled() {
  return config.is_temporal_processing_enabled != nullptr
         && config.is_temporal_processing_enabled();
}

inline bool IsJitterEnabled() {
  return config.is_jitter_enabled != nullptr && config.is_jitter_enabled();
}

inline float GetJitterScale() {
  if (config.get_jitter_scale == nullptr) return 1.f;
  const float scale = config.get_jitter_scale();
  return std::isfinite(scale) && scale > 0.f ? scale : 1.f;
}

inline void __fastcall HookedProjectionConstructor(std::byte* view, uint32_t mode) {
  real_projection_constructor(view, mode);
  const auto* patch = active_patch;
  const uint32_t width = render_width;
  const uint32_t height = render_height;
  if (patch == nullptr || view == nullptr || width == 0u || height == 0u
      || !IsTemporalProcessingEnabled()) {
    return;
  }

  uint32_t view_width = 0u;
  uint32_t view_height = 0u;
  std::memcpy(&view_width, view + patch->viewport_width_offset, sizeof(view_width));
  std::memcpy(&view_height, view + patch->viewport_height_offset, sizeof(view_height));
  if (view_width != width || view_height != height) return;

  std::array<float, 16u> projection = {};
  std::memcpy(
      projection.data(), view + patch->projection_matrix_offset, sizeof(projection));
  float forward_length_squared = projection[3u] * projection[3u];
  forward_length_squared += projection[7u] * projection[7u];
  forward_length_squared += projection[11u] * projection[11u];
  if (!std::isfinite(forward_length_squared) || forward_length_squared < 0.25f
      || !std::isfinite(projection[15u]) || std::abs(projection[15u]) > 0.01f) {
    return;
  }

  const uint64_t generation = frame_generation + 1u;
  float jitter_pixels_x = 0.f;
  float jitter_pixels_y = 0.f;
  if (IsJitterEnabled()) {
    const auto halton = [](uint64_t index, uint32_t base) {
      float value = 0.f;
      float fraction = 1.f;
      while (index != 0u) {
        fraction /= static_cast<float>(base);
        value += fraction * static_cast<float>(index % base);
        index /= base;
      }
      return value;
    };
    const uint64_t phase = ((generation - 1u) % 8u) + 1u;
    const float jitter_scale = GetJitterScale();
    jitter_pixels_x = (halton(phase, 2u) - 0.5f) * jitter_scale;
    jitter_pixels_y = (halton(phase, 3u) - 0.5f) * jitter_scale;
    const float jitter_x = jitter_pixels_x * 2.f / static_cast<float>(width);
    const float jitter_y = jitter_pixels_y * -2.f / static_cast<float>(height);
    auto jittered_projection = projection;
    for (uint32_t row = 0u; row < 4u; ++row) {
      jittered_projection[row * 4u] +=
          jitter_x * jittered_projection[(row * 4u) + 3u];
      jittered_projection[(row * 4u) + 1u] +=
          jitter_y * jittered_projection[(row * 4u) + 3u];
    }
    std::memcpy(
        view + patch->projection_matrix_offset,
        jittered_projection.data(),
        sizeof(jittered_projection));
  }

  {
    const std::scoped_lock lock(published_frame_mutex);
    published_frames[generation % 2] = {
        .unjittered_projection = projection,
        .generation = generation,
        .width = width, .height = height,
        .jitter_pixels_x = jitter_pixels_x,
        .jitter_pixels_y = jitter_pixels_y,
    };
  }
}

}  // namespace detail

inline bool TryAttach() {
  std::call_once(detail::select_patch_once, &detail::SelectExecutablePatch);
  if (detail::active_patch == nullptr) return false;
  if (detail::real_projection_constructor != nullptr) return true;

  setup_status.store(SetupStatus::FAILED, std::memory_order_release);
  const auto game_module = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  if (game_module == 0u) return false;
  const auto* dos_header = std::bit_cast<const IMAGE_DOS_HEADER*>(game_module);
  if (dos_header->e_magic != IMAGE_DOS_SIGNATURE || dos_header->e_lfanew <= 0) {
    renodx::utils::log::e(
        "Hat DLSS: invalid executable image; projection jitter disabled.");
    return false;
  }
  const auto* nt_headers = std::bit_cast<const IMAGE_NT_HEADERS64*>(
      game_module + static_cast<uintptr_t>(dos_header->e_lfanew));
  const auto& patch = *detail::active_patch;
  size_t image_size = 0u;
  if (nt_headers->Signature == IMAGE_NT_SIGNATURE) {
    image_size = nt_headers->OptionalHeader.SizeOfImage;
  }
  const auto& prologue = patch.projection_constructor_prologue;
  if (patch.projection_constructor_rva >= image_size
      || prologue.size() > image_size - patch.projection_constructor_rva) {
    renodx::utils::log::e(
        "Hat DLSS: projection-jitter patch RVA is outside the executable image.");
    return false;
  }

  auto* target = std::bit_cast<void*>(game_module + patch.projection_constructor_rva);
  if (std::memcmp(target, prologue.data(), prologue.size()) != 0) {
    renodx::utils::log::e(
        "Hat DLSS: projection constructor signature mismatch for the matched executable; "
        "jitter disabled.");
    return false;
  }

  detail::real_projection_constructor =
      reinterpret_cast<detail::ProjectionConstructor>(target);
  try {
    renodx::utils::detour::Install(std::array{
        renodx::utils::detour::Function(
            &detail::real_projection_constructor,
            &detail::HookedProjectionConstructor),
    });
  } catch (const std::exception&) {
    detail::real_projection_constructor = nullptr;
    renodx::utils::log::e(
        "Hat DLSS: failed to attach the projection constructor hook.");
    return false;
  }
  setup_status.store(SetupStatus::ATTACHED, std::memory_order_release);
  return true;
}

inline void Detach() {
  if (detail::real_projection_constructor == nullptr) return;
  try {
    renodx::utils::detour::Uninstall(std::array{
        renodx::utils::detour::Function(
            &detail::real_projection_constructor,
            &detail::HookedProjectionConstructor),
    });
  } catch (const std::exception&) {
    return;
  }
  detail::real_projection_constructor = nullptr;
  setup_status.store(SetupStatus::DETACHED, std::memory_order_release);
}

inline void SetRenderSize(uint32_t width, uint32_t height) {
  detail::render_width = width;
  detail::render_height = height;
}

inline void SetFrameGeneration(uint64_t generation) {
  detail::frame_generation = generation;
}

inline std::array<FrameState, 2> CopyFrameHistory() {
  const std::scoped_lock lock(detail::published_frame_mutex);
  return detail::published_frames;
}

inline void Use(DWORD reason, LPVOID reserved, const Config& config = {}) {
  if (reason == DLL_PROCESS_ATTACH) {
    detail::config = config;
  } else if (reason == DLL_PROCESS_DETACH) {
    if (reserved == nullptr) Detach();
    detail::config = {};
    SetRenderSize(0u, 0u);
    SetFrameGeneration(0u);
    const std::scoped_lock lock(detail::published_frame_mutex);
    detail::published_frames = {};
  }
}

}  // namespace hatintime::projection_jitter

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <DirectXMath.h>
#include <intrin.h>
#include <Windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cassert>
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

namespace batmanak::projection_jitter {

struct ExecutablePatch {
  uint32_t executable_crc32;
  uintptr_t view_wrapper_rva;
  uintptr_t primary_wrapper_return_rva;
  std::array<uintptr_t, 14u> classified_wrapper_return_rvas;
  uintptr_t matrix_producer_rva;
  uintptr_t matrix_staging_rva;
  size_t render_owner_offset;
  size_t matrix_block_offset;
  size_t matrix_state_size;
  size_t matrix_staging_bytes_offset;
  size_t camera_view_to_world_offset;
  size_t clip_to_world_offset;
  size_t view_history_offset;
  size_t view_pretranslation_offset;
  size_t history_previous_pretranslation_offset;
  size_t render_mode_offset;
  size_t primary_rect_offset;
  size_t alternate_rect_offset;
  size_t render_width_offset;
  size_t render_height_offset;
  size_t view_kind_offset;
  std::array<uint8_t, 16u> view_wrapper_prologue;
  std::array<uint8_t, 16u> matrix_producer_prologue;
  std::array<uint8_t, 16u> matrix_staging_prologue;
};

// This descriptor is tied to the runtime/GPU-upload-seeded backward trace in
// .dev/dlss. A new executable requires an independently reproduced trace.
inline constexpr std::array EXECUTABLE_PATCHES = {
    ExecutablePatch{
        .executable_crc32 = 0xDCA8BA1Bu,
        .view_wrapper_rva = 0x69E0u,
        .primary_wrapper_return_rva = 0xEA5D30u,
        .classified_wrapper_return_rvas = {
            0x8170E6u,
            0x81A601u,
            0x7E4452u,
            0x81A004u,
            0x772156u,
            0x7F7610u,
            0x80FCCCu,
            0xEA5D30u,
            0xEA6007u,
            0x806639u,
            0x7E9DD4u,
            0x7E9941u,
            0xCAB1F1u,
            0xCABA64u,
        },
        .matrix_producer_rva = 0xEEB7D0u,
        .matrix_staging_rva = 0x10651E0u,
        .render_owner_offset = 0x20u,
        .matrix_block_offset = 0x1B20u,
        .matrix_state_size = 0x260u,
        .matrix_staging_bytes_offset = 0x68u,
        .camera_view_to_world_offset = 0xF0u,
        .clip_to_world_offset = 0x1A0u,
        .view_history_offset = 0x10u,
        .view_pretranslation_offset = 0x440u,
        .history_previous_pretranslation_offset = 0x39Cu,
        .render_mode_offset = 0x1920u,
        .primary_rect_offset = 0x80u,
        .alternate_rect_offset = 0xA0u,
        .render_width_offset = 0x538u,
        .render_height_offset = 0x53Cu,
        .view_kind_offset = 0x888u,
        .view_wrapper_prologue = {
            0x48u,
            0x89u,
            0x5Cu,
            0x24u,
            0x08u,
            0x48u,
            0x89u,
            0x74u,
            0x24u,
            0x10u,
            0x57u,
            0x48u,
            0x81u,
            0xECu,
            0xC0u,
            0x00u,
        },
        .matrix_producer_prologue = {
            0x48u,
            0x8Bu,
            0xC4u,
            0x48u,
            0x89u,
            0x58u,
            0x08u,
            0x48u,
            0x89u,
            0x70u,
            0x10u,
            0x48u,
            0x89u,
            0x78u,
            0x18u,
            0x55u,
        },
        .matrix_staging_prologue = {
            0x48u,
            0x89u,
            0x5Cu,
            0x24u,
            0x08u,
            0x48u,
            0x89u,
            0x74u,
            0x24u,
            0x10u,
            0x57u,
            0x48u,
            0x83u,
            0xECu,
            0x20u,
            0x41u,
        },
    },
};

struct Config {
  bool (*is_temporal_processing_enabled)() = nullptr;
  bool (*is_jitter_enabled)() = nullptr;
};

enum class FrameSource : uint8_t {
  NONE = 0u,
  PRODUCER = 1u,
  CACHED = 2u,
};

enum class MatrixRejection : uint8_t {
  NONFINITE = 1u,
  SHAPE = 2u,
};

struct FrameState {
  std::array<float, 16u> unjittered_world_to_clip = {};
  std::array<float, 16u> applied_world_to_clip = {};
  std::array<float, 16u> camera_view_to_clip = {};
  std::array<float, 16u> clip_to_camera_view = {};
  std::array<float, 16u> clip_to_prev_clip = {};
  std::array<float, 16u> prev_clip_to_clip = {};
  std::array<float, 3u> camera_right = {};
  std::array<float, 3u> camera_up = {};
  std::array<float, 3u> camera_forward = {};
  std::array<float, 3u> camera_position = {};
  uint64_t generation = 0u;
  uint32_t width = 0u;
  uint32_t height = 0u;
  float jitter_pixels_x = 0.f;
  float jitter_pixels_y = 0.f;
  float camera_fov = 0.f;
  float camera_aspect_ratio = 0.f;
  float camera_near = 0.f;
  float camera_far = 0.f;
  bool camera_matrices_valid = false;
  bool camera_basis_valid = false;
  bool projection_valid = false;
  bool camera_far_infinite = false;
  FrameSource source = FrameSource::NONE;
};

namespace detail {

using ViewWrapper = void(__fastcall*)(void*, std::byte*, std::byte*);
using MatrixProducer = void(__fastcall*)(
    float*,
    std::byte*,
    const float*,
    const float*,
    const void*,
    const float*,
    const float*,
    const void*,
    const void*);
using MatrixStaging = void(__fastcall*)(
    std::byte*,
    const std::byte*,
    uint16_t,
    uint16_t);

struct ProducerScope {
  float* output = nullptr;
  std::byte* view = nullptr;
  uint64_t generation = 0u;
  uint32_t width = 0u;
  uint32_t height = 0u;
};

struct PublishedFrame {
  FrameState state = {};
  const float* durable_projection = nullptr;
};

inline Config config = {};
inline const ExecutablePatch* active_patch = nullptr;
inline std::once_flag select_patch_once;
inline ViewWrapper real_view_wrapper = nullptr;
inline MatrixProducer real_matrix_producer = nullptr;
inline MatrixStaging real_matrix_staging = nullptr;
inline uintptr_t game_module = 0u;
inline std::atomic<uint32_t> render_width{0u};
inline std::atomic<uint32_t> render_height{0u};
inline std::atomic<uint64_t> frame_generation{0u};
inline std::mutex published_frame_mutex;
inline PublishedFrame published_frame = {};
inline bool control_state_initialized = false;
inline bool temporal_processing_enabled = false;
inline bool jitter_enabled = false;
inline thread_local ProducerScope producer_scope = {};
inline std::atomic<uint64_t> nonfinite_matrix_rejection_count{0u};
inline std::atomic<uint64_t> shape_matrix_rejection_count{0u};
#if !defined(NDEBUG)
inline std::array<std::atomic<uintptr_t>, 16u> unclassified_return_addresses = {};
#endif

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
  const auto executable_crc32 = ComputeExecutableCRC32();
  if (!executable_crc32.has_value()) {
    renodx::utils::log::e(
        "Batman DLSS: failed to hash BatmanAK.exe; projection jitter disabled.");
    return;
  }

  for (const auto& patch : EXECUTABLE_PATCHES) {
    if (patch.executable_crc32 == executable_crc32.value()) {
      active_patch = &patch;
      renodx::utils::log::i(
          "Batman DLSS: selected projection-jitter patch at wrapper RVA ",
          renodx::utils::log::AsPtr(patch.view_wrapper_rva), ".");
      return;
    }
  }

  renodx::utils::log::w(
      "Batman DLSS: unsupported BatmanAK.exe CRC32 ",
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

inline void RecordMatrixRejection(
    MatrixRejection reason,
    const std::array<float, 16u>& projection) {
  auto* reason_count = reason == MatrixRejection::NONFINITE
                           ? &nonfinite_matrix_rejection_count
                           : &shape_matrix_rejection_count;
  if (reason_count->fetch_add(1u, std::memory_order_relaxed) != 0u) return;
  renodx::utils::log::w(
      "Batman DLSS: rejected scoped projection matrix (reason ",
      static_cast<uint32_t>(reason), "): [",
      projection[0u], ", ", projection[1u], ", ", projection[2u], ", ", projection[3u],
      "; ", projection[4u], ", ", projection[5u], ", ", projection[6u], ", ", projection[7u],
      "; ", projection[8u], ", ", projection[9u], ", ", projection[10u], ", ", projection[11u],
      "; ", projection[12u], ", ", projection[13u], ", ", projection[14u], ", ", projection[15u],
      "].");
}

inline void __fastcall HookedMatrixProducer(
    float* output,
    std::byte* view,
    const float* world_to_camera_view,
    const float* camera_view_to_clip,
    const void* previous_world_to_clip,
    const float* camera_world_position,
    const float* negated_camera_world_position,
    const void* rect_transform,
    const void* inverse_dimensions) {
  real_matrix_producer(
      output,
      view,
      world_to_camera_view,
      camera_view_to_clip,
      previous_world_to_clip,
      camera_world_position,
      negated_camera_world_position,
      rect_transform,
      inverse_dimensions);
  const auto* patch = active_patch;
  if (patch == nullptr || output == nullptr || output != producer_scope.output
      || view != producer_scope.view || world_to_camera_view == nullptr
      || camera_view_to_clip == nullptr || previous_world_to_clip == nullptr
      || camera_world_position == nullptr) {
    return;
  }

  std::array<float, 16u> world_to_clip = {};
  std::memcpy(world_to_clip.data(), output, sizeof(world_to_clip));
  for (float value : world_to_clip) {
    if (!std::isfinite(value)) {
      RecordMatrixRejection(MatrixRejection::NONFINITE, world_to_clip);
      return;
    }
  }
  float forward_length_squared = world_to_clip[3u] * world_to_clip[3u];
  forward_length_squared += world_to_clip[7u] * world_to_clip[7u];
  forward_length_squared += world_to_clip[11u] * world_to_clip[11u];
  if (!std::isfinite(forward_length_squared) || forward_length_squared < 0.25f) {
    RecordMatrixRejection(MatrixRejection::SHAPE, world_to_clip);
    return;
  }

  FrameState frame = {};
  frame.unjittered_world_to_clip = world_to_clip;
  std::memcpy(
      frame.camera_view_to_clip.data(),
      camera_view_to_clip,
      sizeof(frame.camera_view_to_clip));
  DirectX::XMFLOAT4X4 camera_view_to_clip_dx = {};
  DirectX::XMFLOAT4X4 clip_to_camera_view_dx = {};
  DirectX::XMFLOAT4X4 clip_to_prev_clip_dx = {};
  DirectX::XMFLOAT4X4 prev_clip_to_clip_dx = {};
  DirectX::XMFLOAT4X4 translated_world_to_clip_dx = {};
  DirectX::XMFLOAT4X4 previous_world_to_clip_dx = {};
  std::memcpy(
      &camera_view_to_clip_dx,
      camera_view_to_clip,
      sizeof(camera_view_to_clip_dx));
  std::memcpy(
      &translated_world_to_clip_dx,
      world_to_clip.data(),
      sizeof(translated_world_to_clip_dx));
  std::memcpy(
      &previous_world_to_clip_dx,
      previous_world_to_clip,
      sizeof(previous_world_to_clip_dx));
  const auto camera_view_to_clip_matrix =
      DirectX::XMLoadFloat4x4(&camera_view_to_clip_dx);
  const std::byte* history = nullptr;
  std::memcpy(&history, view + patch->view_history_offset, sizeof(history));
  std::array<float, 3u> current_pretranslation = {};
  std::memcpy(current_pretranslation.data(),
              view + patch->view_pretranslation_offset,
              sizeof(current_pretranslation));
  auto previous_pretranslation = current_pretranslation;
  if (history != nullptr) {
    // The wrapper's virtual getter returns history +0x190, paired with +0x39C.
    // Reset seeds both from the current view; no-history uses the current matrix.
    std::memcpy(previous_pretranslation.data(),
                history + patch->history_previous_pretranslation_offset,
                sizeof(previous_pretranslation));
  }
  DirectX::XMVECTOR current_determinant_vector;
  const auto clip_to_translated_world_matrix = DirectX::XMMatrixInverse(
      &current_determinant_vector,
      DirectX::XMLoadFloat4x4(&translated_world_to_clip_dx));
  const float current_determinant = DirectX::XMVectorGetX(current_determinant_vector);
  // Work in translated coordinates to avoid cancellation at large world positions.
  // The previous matrix retains its previous origin, so camera displacement matters.
  const auto clip_to_previous_translated_world_matrix = DirectX::XMMatrixMultiply(
      clip_to_translated_world_matrix,
      DirectX::XMMatrixTranslation(
          previous_pretranslation[0u] - current_pretranslation[0u],
          previous_pretranslation[1u] - current_pretranslation[1u],
          previous_pretranslation[2u] - current_pretranslation[2u]));
  const auto clip_to_prev_clip_matrix = DirectX::XMMatrixMultiply(
      clip_to_previous_translated_world_matrix,
      DirectX::XMLoadFloat4x4(&previous_world_to_clip_dx));
  const float projection_determinant = DirectX::XMVectorGetX(
      DirectX::XMMatrixDeterminant(camera_view_to_clip_matrix));
  const float temporal_determinant = DirectX::XMVectorGetX(
      DirectX::XMMatrixDeterminant(clip_to_prev_clip_matrix));
  if (std::isfinite(projection_determinant)
      && std::abs(projection_determinant) > 0.000001f
      && std::isfinite(current_determinant)
      && std::abs(current_determinant) > 0.000001f
      && std::isfinite(temporal_determinant)
      && std::abs(temporal_determinant) > 0.000001f) {
    DirectX::XMStoreFloat4x4(
        &clip_to_camera_view_dx,
        DirectX::XMMatrixInverse(nullptr, camera_view_to_clip_matrix));
    DirectX::XMStoreFloat4x4(
        &clip_to_prev_clip_dx,
        clip_to_prev_clip_matrix);
    DirectX::XMStoreFloat4x4(
        &prev_clip_to_clip_dx,
        DirectX::XMMatrixInverse(nullptr, clip_to_prev_clip_matrix));
    std::memcpy(
        frame.clip_to_camera_view.data(),
        &clip_to_camera_view_dx,
        sizeof(clip_to_camera_view_dx));
    std::memcpy(
        frame.clip_to_prev_clip.data(),
        &clip_to_prev_clip_dx,
        sizeof(clip_to_prev_clip_dx));
    std::memcpy(
        frame.prev_clip_to_clip.data(),
        &prev_clip_to_clip_dx,
        sizeof(prev_clip_to_clip_dx));
    frame.camera_matrices_valid = true;
  } else {
    renodx::utils::log::e(
        "Batman DLSS: invalid scoped camera determinants: projection=",
        projection_determinant, ", current=", current_determinant,
        ", temporal=", temporal_determinant,
        ", generation=", producer_scope.generation);
    assert(std::isfinite(projection_determinant)
           && std::abs(projection_determinant) > 0.000001f
           && "Batman scoped projection matrix is not invertible; inspect producer inputs");
    assert(std::isfinite(current_determinant)
           && std::abs(current_determinant) > 0.000001f
           && "Batman current translated matrix is not invertible; inspect producer output");
    assert(std::isfinite(temporal_determinant)
           && std::abs(temporal_determinant) > 0.000001f
           && "Batman temporal matrix is not invertible; inspect current inverse and previous matrix");
  }

  std::array<float, 16u> camera_view_to_world = {};
  std::memcpy(
      camera_view_to_world.data(),
      std::bit_cast<const std::byte*>(output)
          + patch->camera_view_to_world_offset,
      sizeof(camera_view_to_world));
  frame.camera_right = {
      camera_view_to_world[0u],
      camera_view_to_world[1u],
      camera_view_to_world[2u],
  };
  frame.camera_up = {
      camera_view_to_world[4u],
      camera_view_to_world[5u],
      camera_view_to_world[6u],
  };
  frame.camera_forward = {
      camera_view_to_world[8u],
      camera_view_to_world[9u],
      camera_view_to_world[10u],
  };
  frame.camera_position = {
      camera_world_position[0u],
      camera_world_position[1u],
      camera_world_position[2u],
  };
  const auto dot = [](const auto& lhs, const auto& rhs) {
    return (lhs[0u] * rhs[0u]) + (lhs[1u] * rhs[1u])
           + (lhs[2u] * rhs[2u]);
  };
  frame.camera_basis_valid =
      std::ranges::all_of(
          camera_view_to_world,
          [](float value) { return std::isfinite(value); })
      && std::ranges::all_of(
          frame.camera_position,
          [](float value) { return std::isfinite(value); })
      && std::abs(dot(frame.camera_right, frame.camera_right) - 1.f) < 0.001f
      && std::abs(dot(frame.camera_up, frame.camera_up) - 1.f) < 0.001f
      && std::abs(dot(frame.camera_forward, frame.camera_forward) - 1.f) < 0.001f
      && std::abs(dot(frame.camera_right, frame.camera_up)) < 0.001f
      && std::abs(dot(frame.camera_right, frame.camera_forward)) < 0.001f
      && std::abs(dot(frame.camera_up, frame.camera_forward)) < 0.001f
      && std::abs(frame.camera_position[0u] - camera_view_to_world[12u]) < 0.001f
      && std::abs(frame.camera_position[1u] - camera_view_to_world[13u]) < 0.001f
      && std::abs(frame.camera_position[2u] - camera_view_to_world[14u]) < 0.001f;

  const float projection_x = frame.camera_view_to_clip[0u];
  const float projection_y = frame.camera_view_to_clip[5u];
  const float projection_z = frame.camera_view_to_clip[10u];
  const float projection_w = frame.camera_view_to_clip[11u];
  const float projection_depth = frame.camera_view_to_clip[14u];
  frame.camera_fov = 2.f * std::atan(1.f / projection_y);
  frame.camera_aspect_ratio = projection_y / projection_x;
  frame.camera_near = -projection_depth / projection_z;
  frame.camera_far_infinite = std::abs(projection_z - 1.f) < 0.000001f;
  // Batman uses an infinite-far perspective matrix. Streamline reserves
  // FLT_MAX as INVALID_FLOAT, so approximate infinity at a 1,000,000:1
  // far-to-near ratio instead of colliding with that sentinel.
  frame.camera_far = frame.camera_far_infinite
                         ? frame.camera_near * 1'000'000.f
                         : -projection_depth / (projection_z - 1.f);
  frame.projection_valid = frame.camera_matrices_valid
                           && std::ranges::all_of(
                               frame.camera_view_to_clip,
                               [](float value) { return std::isfinite(value); })
                           && std::isfinite(frame.camera_fov) && frame.camera_fov > 0.f
                           && std::isfinite(frame.camera_aspect_ratio)
                           && frame.camera_aspect_ratio > 0.f
                           && std::isfinite(frame.camera_near) && frame.camera_near > 0.f
                           && std::isfinite(frame.camera_far)
                           && frame.camera_far > frame.camera_near
                           && std::abs(projection_w - 1.f) < 0.000001f
                           && std::abs(frame.camera_view_to_clip[15u]) < 0.000001f;

  const uint64_t generation = producer_scope.generation;
  auto applied_world_to_clip = world_to_clip;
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
    const auto phase = static_cast<uint32_t>(((generation - 1u) % 8u) + 1u);
    jitter_pixels_x = halton(phase, 2u) - 0.5f;
    jitter_pixels_y = halton(phase, 3u) - 0.5f;
    const float jitter_x = jitter_pixels_x * 2.f / static_cast<float>(producer_scope.width);
    const float jitter_y = jitter_pixels_y * -2.f / static_cast<float>(producer_scope.height);
    for (uint32_t row = 0u; row < 4u; ++row) {
      applied_world_to_clip[row * 4u] +=
          jitter_x * applied_world_to_clip[(row * 4u) + 3u];
      applied_world_to_clip[(row * 4u) + 1u] +=
          jitter_y * applied_world_to_clip[(row * 4u) + 3u];
    }
    std::memcpy(output, applied_world_to_clip.data(), sizeof(applied_world_to_clip));
  }

  frame.applied_world_to_clip = applied_world_to_clip;
  frame.generation = generation;
  frame.width = producer_scope.width;
  frame.height = producer_scope.height;
  frame.jitter_pixels_x = jitter_pixels_x;
  frame.jitter_pixels_y = jitter_pixels_y;
  frame.source = FrameSource::PRODUCER;
  const std::scoped_lock lock(published_frame_mutex);
  published_frame = {
      .state = frame,
      .durable_projection = output,
  };
}

inline void __fastcall HookedMatrixStaging(
    std::byte* staging,
    const std::byte* source,
    uint16_t first,
    uint16_t count) {
  real_matrix_staging(staging, source, first, count);
  const auto* patch = active_patch;
  if (patch == nullptr || staging == nullptr
      || source != std::bit_cast<const std::byte*>(producer_scope.output)
      || first != 0u || count != patch->matrix_state_size) {
    return;
  }

  std::array<float, 16u> applied_projection = {};
  {
    const std::scoped_lock lock(published_frame_mutex);
    if (published_frame.state.generation != producer_scope.generation
        || published_frame.state.source != FrameSource::PRODUCER) {
      return;
    }
    applied_projection = published_frame.state.applied_world_to_clip;
  }

  std::byte* staging_bytes = nullptr;
  std::memcpy(
      &staging_bytes,
      staging + patch->matrix_staging_bytes_offset,
      sizeof(staging_bytes));
  if (staging_bytes == nullptr) return;
  std::memcpy(
      staging_bytes,
      applied_projection.data(),
      sizeof(applied_projection));
}

inline void __fastcall HookedViewWrapper(void* manager, std::byte* render_context, std::byte* view) {
  const auto previous_scope = producer_scope;
  producer_scope = {};
  const auto* patch = active_patch;
  const uint32_t width = render_width;
  const uint32_t height = render_height;
  const uintptr_t return_address = std::bit_cast<uintptr_t>(_ReturnAddress());
  if (patch != nullptr
      && return_address == game_module + patch->primary_wrapper_return_rva) {
  }
  if (patch != nullptr && render_context != nullptr && view != nullptr
      && IsTemporalProcessingEnabled()) {
    std::byte* owner = nullptr;
    uint32_t render_mode = 0u;
    uint32_t view_kind = 0u;
    uint32_t view_width = 0u;
    uint32_t view_height = 0u;
    std::memcpy(&owner, render_context + patch->render_owner_offset, sizeof(owner));
    if (owner != nullptr) {
      std::memcpy(&render_mode, owner + patch->render_mode_offset, sizeof(render_mode));
      std::memcpy(&view_kind, view + patch->view_kind_offset, sizeof(view_kind));
      std::memcpy(&view_width, view + patch->render_width_offset, sizeof(view_width));
      std::memcpy(&view_height, view + patch->render_height_offset, sizeof(view_height));
      const uint32_t expected_width = width == 0u ? view_width : width;
      const uint32_t expected_height = height == 0u ? view_height : height;
      const size_t rect_offset = render_mode == 0u
                                     ? patch->alternate_rect_offset
                                     : patch->primary_rect_offset;
      std::array<int32_t, 4u> rect = {};
      std::memcpy(rect.data(), view + rect_offset, sizeof(rect));
      if (expected_width != 0u && expected_height != 0u
          && view_kind == 3u
          && view_width == expected_width && view_height == expected_height
          && rect[0u] == 0 && rect[1u] == 0
          && rect[2u] == static_cast<int32_t>(expected_width)
          && rect[3u] == static_cast<int32_t>(expected_height)) {
        bool classified = false;
        for (uintptr_t return_rva : patch->classified_wrapper_return_rvas) {
          if (return_address == game_module + return_rva) {
            classified = true;
            break;
          }
        }
        if (!classified) {
#if !defined(NDEBUG)
          for (auto& recorded_address : unclassified_return_addresses) {
            uintptr_t observed_address = recorded_address.load(std::memory_order_relaxed);
            if (observed_address == return_address) break;
            if (observed_address != 0u) continue;
            if (recorded_address.compare_exchange_strong(
                    observed_address,
                    return_address,
                    std::memory_order_relaxed)) {
              renodx::utils::log::w(
                  "Batman DLSS: rejected unclassified projection-wrapper caller RVA ",
                  renodx::utils::log::AsPtr(return_address - game_module), ".");
              break;
            }
            if (observed_address == return_address) break;
          }
#endif
        } else {
          producer_scope = {
              .output = std::bit_cast<float*>(owner + patch->matrix_block_offset),
              .view = view,
              .generation = frame_generation + 1u,
              .width = expected_width,
              .height = expected_height,
          };
        }
      }
    }
  }

  real_view_wrapper(manager, render_context, view);
  producer_scope = previous_scope;
}

}  // namespace detail

inline void ResetFrameState() {
  const std::scoped_lock lock(detail::published_frame_mutex);
  detail::published_frame = {};
}

inline bool IsAttached() {
  return detail::active_patch != nullptr
         && detail::real_view_wrapper != nullptr
         && detail::real_matrix_producer != nullptr
         && detail::real_matrix_staging != nullptr;
}

inline bool TryAttach() {
  std::call_once(detail::select_patch_once, &detail::SelectExecutablePatch);
  if (detail::active_patch == nullptr) return false;
  if (detail::real_view_wrapper != nullptr
      && detail::real_matrix_producer != nullptr
      && detail::real_matrix_staging != nullptr) {
    return true;
  }

  detail::game_module = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  if (detail::game_module == 0u) return false;
  const auto* dos_header = std::bit_cast<const IMAGE_DOS_HEADER*>(detail::game_module);
  if (dos_header->e_magic != IMAGE_DOS_SIGNATURE || dos_header->e_lfanew <= 0) {
    renodx::utils::log::e(
        "Batman DLSS: invalid executable image; projection jitter disabled.");
    return false;
  }
  const auto* nt_headers = std::bit_cast<const IMAGE_NT_HEADERS64*>(
      detail::game_module + static_cast<uintptr_t>(dos_header->e_lfanew));
  if (nt_headers->Signature != IMAGE_NT_SIGNATURE) return false;

  const auto& patch = *detail::active_patch;
  const size_t image_size = nt_headers->OptionalHeader.SizeOfImage;
  const auto is_range_valid = [image_size](uintptr_t rva, size_t size) {
    return rva < image_size && size <= image_size - rva;
  };
  if (!is_range_valid(patch.view_wrapper_rva, patch.view_wrapper_prologue.size())
      || !is_range_valid(patch.matrix_producer_rva, patch.matrix_producer_prologue.size())
      || !is_range_valid(patch.matrix_staging_rva, patch.matrix_staging_prologue.size())) {
    renodx::utils::log::e(
        "Batman DLSS: projection-jitter patch RVA is outside the executable image.");
    return false;
  }

  for (uintptr_t return_rva : patch.classified_wrapper_return_rvas) {
    constexpr size_t call_size = 5u;
    if (return_rva < call_size
        || !is_range_valid(return_rva - call_size, call_size)) {
      renodx::utils::log::e(
          "Batman DLSS: classified projection-wrapper call is outside the executable image.");
      return false;
    }
    const auto* call = std::bit_cast<const uint8_t*>(
        detail::game_module + return_rva - call_size);
    int32_t relative_target = 0;
    std::memcpy(&relative_target, call + 1u, sizeof(relative_target));
    if (call[0u] != 0xE8u
        || static_cast<int64_t>(return_rva) + relative_target
               != static_cast<int64_t>(patch.view_wrapper_rva)) {
      renodx::utils::log::e(
          "Batman DLSS: classified projection-wrapper call signature mismatch; "
          "jitter disabled.");
      return false;
    }
  }

  auto* wrapper_target = std::bit_cast<void*>(detail::game_module + patch.view_wrapper_rva);
  auto* producer_target = std::bit_cast<void*>(detail::game_module + patch.matrix_producer_rva);
  auto* staging_target = std::bit_cast<void*>(detail::game_module + patch.matrix_staging_rva);
  const auto signature_matches = [](const void* target, const auto& signature) {
    return std::memcmp(target, signature.data(), signature.size()) == 0;
  };
  if (!signature_matches(wrapper_target, patch.view_wrapper_prologue)
      || !signature_matches(producer_target, patch.matrix_producer_prologue)
      || !signature_matches(staging_target, patch.matrix_staging_prologue)) {
    renodx::utils::log::e(
        "Batman DLSS: projection-jitter signature mismatch for the matched executable; "
        "jitter disabled.");
    return false;
  }

  detail::real_view_wrapper = reinterpret_cast<detail::ViewWrapper>(wrapper_target);
  detail::real_matrix_producer = reinterpret_cast<detail::MatrixProducer>(producer_target);
  detail::real_matrix_staging = reinterpret_cast<detail::MatrixStaging>(staging_target);
  try {
    renodx::utils::detour::Install(std::array{
        renodx::utils::detour::Function(
            &detail::real_view_wrapper,
            &detail::HookedViewWrapper),
        renodx::utils::detour::Function(
            &detail::real_matrix_producer,
            &detail::HookedMatrixProducer),
        renodx::utils::detour::Function(
            &detail::real_matrix_staging,
            &detail::HookedMatrixStaging),
    });
  } catch (const std::exception& error) {
    detail::real_view_wrapper = nullptr;
    detail::real_matrix_producer = nullptr;
    detail::real_matrix_staging = nullptr;
    renodx::utils::log::e(
        "Batman DLSS: failed to attach the projection-jitter hooks: ", error.what());
    return false;
  }
  renodx::utils::log::i(
      "Batman DLSS: attached projection-jitter wrapper, producer, and staging hooks.");
  return true;
}

inline void Detach() {
  ResetFrameState();
  if (detail::real_view_wrapper == nullptr
      || detail::real_matrix_producer == nullptr
      || detail::real_matrix_staging == nullptr) {
    return;
  }
  try {
    renodx::utils::detour::Uninstall(std::array{
        renodx::utils::detour::Function(
            &detail::real_view_wrapper,
            &detail::HookedViewWrapper),
        renodx::utils::detour::Function(
            &detail::real_matrix_producer,
            &detail::HookedMatrixProducer),
        renodx::utils::detour::Function(
            &detail::real_matrix_staging,
            &detail::HookedMatrixStaging),
    });
  } catch (const std::exception& error) {
    renodx::utils::log::e("Batman DLSS: failed to detach the projection-jitter hooks: ", error.what());
    return;
  }
  detail::real_view_wrapper = nullptr;
  detail::real_matrix_producer = nullptr;
  detail::real_matrix_staging = nullptr;
  ResetFrameState();
}

inline void SetRenderSize(uint32_t width, uint32_t height) {
  const uint32_t previous_width = detail::render_width;
  const uint32_t previous_height = detail::render_height;
  detail::render_width = width;
  detail::render_height = height;
  if (width == previous_width && height == previous_height) return;
  {
    const std::scoped_lock lock(detail::published_frame_mutex);
    if (width != 0u && height != 0u
        && detail::published_frame.state.width == width
        && detail::published_frame.state.height == height) {
      return;
    }
  }
  ResetFrameState();
}

inline void SetFrameGeneration(uint64_t generation) {
  detail::frame_generation = generation;
  const bool temporal_processing_enabled = detail::IsTemporalProcessingEnabled();
  const bool jitter_enabled = detail::IsJitterEnabled();
  const std::scoped_lock lock(detail::published_frame_mutex);
  const bool control_state_changed =
      !detail::control_state_initialized
      || detail::temporal_processing_enabled != temporal_processing_enabled
      || detail::jitter_enabled != jitter_enabled;
  detail::control_state_initialized = true;
  detail::temporal_processing_enabled = temporal_processing_enabled;
  detail::jitter_enabled = jitter_enabled;
  if (generation == 0u || !temporal_processing_enabled || control_state_changed) {
    detail::published_frame = {};
    return;
  }

  auto& published_frame = detail::published_frame;
  if (published_frame.state.generation == 0u
      || published_frame.state.generation > generation) {
    return;
  }

  std::array<float, 16u> durable_projection = {};
  SIZE_T bytes_read = 0u;
  const bool durable_projection_read = published_frame.durable_projection != nullptr
                                       && ReadProcessMemory(
                                              GetCurrentProcess(),
                                              published_frame.durable_projection,
                                              durable_projection.data(),
                                              sizeof(durable_projection),
                                              &bytes_read)
                                              != FALSE
                                       && bytes_read == sizeof(durable_projection);
  if (!durable_projection_read) {
    published_frame = {};
    return;
  }
  if (std::memcmp(
          durable_projection.data(),
          published_frame.state.applied_world_to_clip.data(),
          sizeof(durable_projection))
      != 0) {
    published_frame = {};
    return;
  }

  // Batman can render a cached primary view without rebuilding the matrix.
  // Reuse its jitter only while the durable matrix still exactly matches the
  // applied projection associated with the published temporal state.
  published_frame.state.generation = generation + 1u;
  published_frame.state.clip_to_prev_clip = {
      1.f,
      0.f,
      0.f,
      0.f,
      0.f,
      1.f,
      0.f,
      0.f,
      0.f,
      0.f,
      1.f,
      0.f,
      0.f,
      0.f,
      0.f,
      1.f,
  };
  published_frame.state.prev_clip_to_clip =
      published_frame.state.clip_to_prev_clip;
  published_frame.state.source = FrameSource::CACHED;
}

inline bool CopyFrameState(uint64_t expected_generation, FrameState* state) {
  if (state == nullptr) return false;
  const std::scoped_lock lock(detail::published_frame_mutex);
  if (detail::published_frame.state.generation != expected_generation) return false;
  *state = detail::published_frame.state;
  return true;
}

inline void Use(DWORD reason, LPVOID reserved, const Config& config = {}) {
  if (reason == DLL_PROCESS_ATTACH) {
    detail::config = config;
  } else if (reason == DLL_PROCESS_DETACH) {
    if (reserved == nullptr) Detach();
    detail::config = {};
    SetRenderSize(0u, 0u);
    SetFrameGeneration(0u);
    ResetFrameState();
  }
}

}  // namespace batmanak::projection_jitter
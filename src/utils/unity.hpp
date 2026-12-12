/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <stdexcept>
#include <type_traits>

#include "./detour.hpp"

namespace renodx::utils::unity {

enum class CameraControlState : uint8_t {
  WAITING_FOR_CAMERA,
  INSTALLED,
};

// Unity matrices are column-major. Projection is the unjittered CPU matrix,
// not a GPU-adjusted D3D projection; consumers must establish that conversion.
struct MainCameraState {
  uint64_t render_count = 0;
  int frame_count = 0;
  int width = 0;
  int height = 0;
  std::array<float, 16> world_to_camera = {};
  std::array<float, 16> camera_to_world = {};
  std::array<float, 16> projection = {};
  float near_plane = 0.f;
  float far_plane = 0.f;
  float field_of_view_degrees = 0.f;
  bool orthographic = false;
  std::array<float, 2> builtin_jitter_ndc = {};
};

namespace internal {

// Every owner pins its module before installation. Independent addon hooks can
// chain through Detours; no callback or trampoline targets an unloadable module.
static void* (*get_main_camera)() = nullptr;
static int (*get_depth_texture_mode)(void*) = nullptr;
static void (*set_depth_texture_mode)(void*, int) = nullptr;
static void (*original_fire_on_pre_cull)(void*, const void*) = nullptr;
static void (*original_fire_on_post_render)(void*, const void*) = nullptr;
static void (*get_projection_matrix)(void*, float*) = nullptr;
static void (*set_projection_matrix)(void*, const float*) = nullptr;
static int (*get_projection_matrix_mode)(void*) = nullptr;
static void (*reset_projection_matrix)(void*) = nullptr;
static void (*set_non_jittered_projection_matrix)(void*, const float*) = nullptr;
static int (*get_pixel_width)(void*) = nullptr;
static int (*get_pixel_height)(void*) = nullptr;
static int (*get_frame_count)() = nullptr;
static void (*get_world_to_camera_matrix)(void*, float*) = nullptr;
static void (*get_camera_to_world_matrix)(void*, float*) = nullptr;
static float (*get_near_clip_plane)(void*) = nullptr;
static float (*get_far_clip_plane)(void*) = nullptr;
static float (*get_field_of_view)(void*) = nullptr;
static bool (*get_orthographic)(void*) = nullptr;
static std::shared_mutex camera_state_mutex;
static std::array<MainCameraState, 16> camera_history;
static size_t camera_history_count = 0;
static uint64_t latest_camera_render_count = 0;
static std::atomic_bool jitter_enabled = false;
static std::array<float, 16> original_projection = {};
static int original_projection_mode = 0;
static void* jittered_camera = nullptr;
static bool (*is_capture_requested)() = nullptr;

static void OnPreCull(void* camera, const void* method) {
  original_fire_on_pre_cull(camera, method);
  if (!is_capture_requested() || camera != get_main_camera()) return;

  // Preserve flags established by the engine or another consumer.
  if (const int mode = get_depth_texture_mode(camera); (mode & 5) != 5) {
    set_depth_texture_mode(camera, mode | 5);
  }
  // Setting nonJitteredProjectionMatrix leaves an explicit camera value.
  // Keep it current even while reconstruction/jitter is off; otherwise a
  // changed camera projection cannot pass the consumer's readiness checks.
  get_projection_matrix(camera, original_projection.data());
  set_non_jittered_projection_matrix(camera, original_projection.data());
  MainCameraState snapshot = {
      .frame_count = get_frame_count(),
      .width = get_pixel_width(camera),
      .height = get_pixel_height(camera),
      .projection = original_projection,
      .near_plane = get_near_clip_plane(camera),
      .far_plane = get_far_clip_plane(camera),
      .field_of_view_degrees = get_field_of_view(camera),
      .orthographic = get_orthographic(camera),
  };
  get_world_to_camera_matrix(camera, snapshot.world_to_camera.data());
  get_camera_to_world_matrix(camera, snapshot.camera_to_world.data());
  const bool apply_jitter = jitter_enabled.load(std::memory_order_relaxed)
      && snapshot.width > 0 && snapshot.height > 0;
  if (apply_jitter) {
    const uint32_t sample = (static_cast<uint32_t>(snapshot.frame_count) % 16u) + 1u;
    const auto halton = [sample](uint32_t base) {
      float result = 0.f;
      float fraction = 1.f;
      for (uint32_t index = sample; index != 0; index /= base) {
        fraction /= static_cast<float>(base);
        result += fraction * static_cast<float>(index % base);
      }
      return result - 0.5f;
    };
    snapshot.builtin_jitter_ndc = {
        2.f * halton(2u) / static_cast<float>(snapshot.width),
        2.f * halton(3u) / static_cast<float>(snapshot.height),
    };
  }
  {
    const std::unique_lock lock(camera_state_mutex);
    snapshot.render_count = ++latest_camera_render_count;
    camera_history[(snapshot.render_count - 1) % camera_history.size()] = snapshot;
    if (camera_history_count < camera_history.size()) {
      ++camera_history_count;
    }
  }
  if (!apply_jitter) return;

  original_projection_mode = get_projection_matrix_mode(camera);
  auto projection = original_projection;
  const auto [offset_x, offset_y] = snapshot.builtin_jitter_ndc;
  // Unity Matrix4x4 storage is column-major. Add an NDC translation times
  // homogeneous w; this works for both orthographic and perspective matrices.
  for (size_t column = 0; column < 4; ++column) {
    projection[column * 4] += offset_x * original_projection[(column * 4) + 3];
    projection[(column * 4) + 1] += offset_y * original_projection[(column * 4) + 3];
  }
  jittered_camera = camera;
  set_projection_matrix(camera, projection.data());
}

static void OnPostRender(void* camera, const void* method) {
  original_fire_on_post_render(camera, method);
  if (jittered_camera == camera) {
    if (original_projection_mode == 0) {
      set_projection_matrix(camera, original_projection.data());
    } else {
      reset_projection_matrix(camera);
    }
    jittered_camera = nullptr;
  }
}

}  // namespace internal

/// Call on the Unity main thread outside loader lock, after the window exists.
/// WAITING_FOR_CAMERA permits a later call; exceptions reject this runtime.
/// Successful installation pins the caller's addon until process termination.
[[nodiscard]] inline CameraControlState InstallMainCameraMotionControl(bool (&is_capture_requested)()) {
  if (internal::original_fire_on_pre_cull != nullptr) {
    return CameraControlState::INSTALLED;
  }
  auto* const assembly = GetModuleHandleW(L"GameAssembly.dll");
  if (assembly == nullptr) return CameraControlState::WAITING_FOR_CAMERA;

  const auto domain_get = reinterpret_cast<void* (*)()>(GetProcAddress(assembly, "il2cpp_domain_get"));
  const auto resolve_icall = reinterpret_cast<void* (*)(const char*)>(GetProcAddress(assembly, "il2cpp_resolve_icall"));
  const auto object_get_class = reinterpret_cast<void* (*)(void*)>(GetProcAddress(assembly, "il2cpp_object_get_class"));
  const auto class_get_method = reinterpret_cast<const void* (*)(void*, const char*, int)>(
      GetProcAddress(assembly, "il2cpp_class_get_method_from_name"));
  if (domain_get == nullptr || resolve_icall == nullptr || object_get_class == nullptr || class_get_method == nullptr) {
    throw std::runtime_error("Unity camera control: required IL2CPP metadata export is unavailable.");
  }
  if (domain_get() == nullptr) return CameraControlState::WAITING_FOR_CAMERA;

  internal::get_main_camera = reinterpret_cast<void* (*)()>(resolve_icall("UnityEngine.Camera::get_main"));
  if (internal::get_main_camera == nullptr) {
    throw std::runtime_error("Unity camera control: Camera::get_main icall is unavailable.");
  }
  auto* camera = internal::get_main_camera();
  if (camera == nullptr) return CameraControlState::WAITING_FOR_CAMERA;

  internal::get_depth_texture_mode = reinterpret_cast<int (*)(void*)>(resolve_icall("UnityEngine.Camera::get_depthTextureMode"));
  internal::set_depth_texture_mode = reinterpret_cast<void (*)(void*, int)>(resolve_icall("UnityEngine.Camera::set_depthTextureMode"));
  if (internal::get_depth_texture_mode == nullptr || internal::set_depth_texture_mode == nullptr) {
    throw std::runtime_error("Unity camera control: depthTextureMode icalls are unavailable.");
  }
  const auto* method = class_get_method(object_get_class(camera), "FireOnPreCull", 1);
  if (method == nullptr) {
    throw std::runtime_error("Unity camera control: Camera.FireOnPreCull metadata is unavailable.");
  }
  const auto* post_render_method = class_get_method(object_get_class(camera), "FireOnPostRender", 1);
  internal::get_projection_matrix = reinterpret_cast<void (*)(void*, float*)>(resolve_icall("UnityEngine.Camera::get_projectionMatrix_Injected"));
  internal::set_projection_matrix = reinterpret_cast<void (*)(void*, const float*)>(resolve_icall("UnityEngine.Camera::set_projectionMatrix_Injected"));
  internal::get_projection_matrix_mode = reinterpret_cast<int (*)(void*)>(resolve_icall("UnityEngine.Camera::get_projectionMatrixMode"));
  internal::reset_projection_matrix = reinterpret_cast<void (*)(void*)>(resolve_icall("UnityEngine.Camera::ResetProjectionMatrix"));
  internal::set_non_jittered_projection_matrix = reinterpret_cast<void (*)(void*, const float*)>(resolve_icall("UnityEngine.Camera::set_nonJitteredProjectionMatrix_Injected"));
  internal::get_pixel_width = reinterpret_cast<int (*)(void*)>(resolve_icall("UnityEngine.Camera::get_pixelWidth"));
  internal::get_pixel_height = reinterpret_cast<int (*)(void*)>(resolve_icall("UnityEngine.Camera::get_pixelHeight"));
  internal::get_frame_count = reinterpret_cast<int (*)()>(resolve_icall("UnityEngine.Time::get_frameCount"));
  internal::get_world_to_camera_matrix = reinterpret_cast<void (*)(void*, float*)>(resolve_icall("UnityEngine.Camera::get_worldToCameraMatrix_Injected"));
  internal::get_camera_to_world_matrix = reinterpret_cast<void (*)(void*, float*)>(resolve_icall("UnityEngine.Camera::get_cameraToWorldMatrix_Injected"));
  internal::get_near_clip_plane = reinterpret_cast<float (*)(void*)>(resolve_icall("UnityEngine.Camera::get_nearClipPlane"));
  internal::get_far_clip_plane = reinterpret_cast<float (*)(void*)>(resolve_icall("UnityEngine.Camera::get_farClipPlane"));
  internal::get_field_of_view = reinterpret_cast<float (*)(void*)>(resolve_icall("UnityEngine.Camera::get_fieldOfView"));
  internal::get_orthographic = reinterpret_cast<bool (*)(void*)>(resolve_icall("UnityEngine.Camera::get_orthographic"));
  if (post_render_method == nullptr || internal::get_projection_matrix == nullptr
      || internal::set_projection_matrix == nullptr || internal::set_non_jittered_projection_matrix == nullptr
      || internal::get_projection_matrix_mode == nullptr || internal::reset_projection_matrix == nullptr
      || internal::get_pixel_width == nullptr || internal::get_pixel_height == nullptr || internal::get_frame_count == nullptr
      || internal::get_world_to_camera_matrix == nullptr || internal::get_camera_to_world_matrix == nullptr
      || internal::get_near_clip_plane == nullptr || internal::get_far_clip_plane == nullptr
      || internal::get_field_of_view == nullptr || internal::get_orthographic == nullptr) {
    throw std::runtime_error("Unity camera control: paired projection-jitter callbacks/icalls are unavailable.");
  }

  // IL2CPP MethodInfo begins with methodPointer in the verified metadata-v27
  // runtime. Copy representation without aliasing a runtime-owned structure.
  std::memcpy(&internal::original_fire_on_pre_cull, method, sizeof(internal::original_fire_on_pre_cull));
  std::memcpy(&internal::original_fire_on_post_render, post_render_method, sizeof(internal::original_fire_on_post_render));
  if (internal::original_fire_on_pre_cull == nullptr || internal::original_fire_on_post_render == nullptr) {
    internal::original_fire_on_pre_cull = nullptr;
    throw std::runtime_error("Unity camera control: paired camera callbacks have no native entry point.");
  }
  HMODULE pinned_module = nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                         reinterpret_cast<LPCWSTR>(&internal::OnPreCull), &pinned_module) == FALSE) {
    internal::original_fire_on_pre_cull = nullptr;
    throw std::runtime_error("Unity camera control: could not pin the callback owner.");
  }
  internal::is_capture_requested = is_capture_requested;
  try {
    detour::Install(std::array{
        detour::Function(&internal::original_fire_on_pre_cull, &internal::OnPreCull),
      detour::Function(&internal::original_fire_on_post_render, &internal::OnPostRender),
    });
  } catch (...) {
    internal::original_fire_on_pre_cull = nullptr;
    internal::original_fire_on_post_render = nullptr;
    throw;
  }
  return CameraControlState::INSTALLED;
}

/// Enable only for a ready reconstruction consumer or explicit input validation. A pending
/// projection is still restored by post-render after this is disabled.
inline void SetMainCameraJitterEnabled(bool enabled) {
  internal::jitter_enabled.store(enabled, std::memory_order_relaxed);
}

namespace internal {

template <bool orthographic_only>
[[nodiscard]] inline std::optional<MainCameraState> MatchCameraViewProjection(
    const std::array<float, 16>& view_projection, uint32_t width, uint32_t height) {
  const std::shared_lock lock(camera_state_mutex);
  for (size_t age = 0; age < camera_history_count; ++age) {
    const auto& camera = camera_history[
        (latest_camera_render_count - 1 - age) % camera_history.size()];
    if ((orthographic_only && !camera.orthographic) || camera.width != static_cast<int>(width)
        || camera.height != static_cast<int>(height)) continue;
    auto projection = camera.projection;
    // Raw Unity column-major arrays are row-vector matrices when consumed by
    // DirectXMath. Reflect clip Y and map OpenGL [-w,w] Z to reversed [w,0].
    for (size_t row = 0; row < 4; ++row) {
      projection[(row * 4) + 1] = -projection[(row * 4) + 1];
      projection[(row * 4) + 2] = 0.5f * (projection[(row * 4) + 3] - projection[(row * 4) + 2]);
    }
    bool matches = true;
    for (size_t row = 0; matches && row < 4; ++row) {
      for (size_t column = 0; column < 4; ++column) {
        using Accumulator = std::conditional_t<orthographic_only, float, double>;
        Accumulator expected = 0;
        double magnitude = 0.;
        for (size_t index = 0; index < 4; ++index) {
          const auto term = static_cast<Accumulator>(camera.world_to_camera[(row * 4) + index])
                            * projection[(index * 4) + column];
          expected += term;
          if constexpr (!orthographic_only) {
            magnitude += std::abs(term);
          }
        }
        const float observed = view_projection[(row * 4) + column];
        // Keep the original orthographic API's float comparison. For general cameras,
        // bound float dot-product rounding even when large translation terms cancel.
        const double tolerance = (orthographic_only ? 0.00001f : (0.00001 + 4. * std::numeric_limits<float>::epsilon() * magnitude));
        if (!std::isfinite(expected) || !std::isfinite(observed)
            || std::abs(expected - observed) > tolerance) {
          matches = false;
          break;
        }
      }
    }
    if (matches) return camera;
  }
  return std::nullopt;
}

}  // namespace internal

/// Match an unjittered D3D11 render-texture VP (reflected Y, reversed depth)
/// against the bounded history of perspective and orthographic cameras.
[[nodiscard]] inline std::optional<MainCameraState> CopyMainCameraStateForD3D11ViewProjection(
    const std::array<float, 16>& view_projection, uint32_t width, uint32_t height) {
  return internal::MatchCameraViewProjection<false>(view_projection, width, height);
}

/// Select a pre-cull snapshot by the complete unjittered GPU VP, not CPU frame
/// timing. Requires D3D11 render-texture Y orientation and reversed depth.
/// Returns no value when the rendered camera is absent from the bounded history.
[[nodiscard]] inline std::optional<MainCameraState> CopyMainCameraStateForD3D11OrthographicViewProjection(
    const std::array<float, 16>& view_projection, uint32_t width, uint32_t height) {
  return internal::MatchCameraViewProjection<true>(view_projection, width, height);
}

}  // namespace renodx::utils::unity

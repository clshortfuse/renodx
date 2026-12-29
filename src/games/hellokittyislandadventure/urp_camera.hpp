/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <DirectXMath.h>
#include <string_view>
#include "../../utils/unity.hpp"

namespace hellokitty::urp {
using renodx::utils::unity::CameraControlState;
using renodx::utils::unity::MainCameraState;
namespace detour = renodx::utils::detour;
namespace internal {
using renodx::utils::unity::internal::camera_history;
using renodx::utils::unity::internal::camera_history_count;
using renodx::utils::unity::internal::camera_state_mutex;
using renodx::utils::unity::internal::jitter_enabled;
using renodx::utils::unity::internal::latest_camera_render_count;
// Verified URP six-Boolean/two-event return layout, with a hidden x64 result pointer.
struct UrpRenderPassInputs {
  bool requires_depth_texture = false;
  bool requires_depth_prepass = false;
  bool requires_normals_texture = false;
  bool requires_color_texture = false;
  bool requires_color_texture_created = false;
  bool requires_motion_vectors = false;
  int depth_normal_event = 0;
  int depth_texture_event = 0;
};
static_assert(sizeof(UrpRenderPassInputs) == 16);
static void (*original_urp_render_camera)(uintptr_t, void*, const void*) = nullptr;
static UrpRenderPassInputs (*original_urp_get_inputs)(void*, bool, bool, bool, const void*) = nullptr;
static ptrdiff_t urp_camera_type_field_offset = 0;
static ptrdiff_t urp_render_type_field_offset = 0;
static ptrdiff_t urp_target_texture_field_offset = 0;
static ptrdiff_t urp_default_viewport_field_offset = 0;
static thread_local bool urp_main_camera_scope = false;

static int (*urp_get_frame_count)(const void*) = nullptr;
static const void* urp_frame_count_method = nullptr;
static ptrdiff_t urp_jitter_field_offset = 0;
static ptrdiff_t urp_width_field_offset = 0;
static ptrdiff_t urp_height_field_offset = 0;
static ptrdiff_t urp_render_scale_field_offset = 0;
static ptrdiff_t urp_view_field_offset = 0;
static ptrdiff_t urp_projection_field_offset = 0;

static float Halton(uint32_t index, uint32_t base) {
  float result = 0.f;
  float fraction = 1.f;
  while (index != 0) {
    fraction /= static_cast<float>(base);
    result += fraction * static_cast<float>(index % base);
    index /= base;
  }
  return result - 0.5f;
}

static void OnUrpRenderCamera(uintptr_t context, void* camera_data, const void* method) {
  int camera_type = 0;
  int render_type = 0;
  void* target_texture = nullptr;
  bool default_viewport = false;
  const auto* camera_bytes = static_cast<const std::byte*>(camera_data);
  std::memcpy(&camera_type, camera_bytes + urp_camera_type_field_offset, sizeof(camera_type));
  std::memcpy(&render_type, camera_bytes + urp_render_type_field_offset, sizeof(render_type));
  std::memcpy(&target_texture, camera_bytes + urp_target_texture_field_offset, sizeof(target_texture));
  std::memcpy(&default_viewport, camera_bytes + urp_default_viewport_field_offset, sizeof(default_viewport));
  const bool previous_scope = urp_main_camera_scope;
  // Camera.main tagging is not required for an actual scene-output camera.
  // Game=1 and Base=0 are Unity's enum contracts, not movement heuristics.
  urp_main_camera_scope = camera_type == 1 && render_type == 0 && target_texture == nullptr && default_viewport;
  MainCameraState snapshot = {};
  if (urp_main_camera_scope) {
    snapshot.frame_count = urp_get_frame_count(urp_frame_count_method);
    float render_scale = 1.f;
    std::memcpy(&snapshot.width, camera_bytes + urp_width_field_offset, sizeof(snapshot.width));
    std::memcpy(&snapshot.height, camera_bytes + urp_height_field_offset, sizeof(snapshot.height));
    std::memcpy(&render_scale, camera_bytes + urp_render_scale_field_offset, sizeof(render_scale));
    snapshot.width = static_cast<int>(static_cast<float>(snapshot.width) * render_scale);
    snapshot.height = static_cast<int>(static_cast<float>(snapshot.height) * render_scale);
    std::memcpy(snapshot.world_to_camera.data(), camera_bytes + urp_view_field_offset, sizeof(snapshot.world_to_camera));
    std::memcpy(snapshot.projection.data(), camera_bytes + urp_projection_field_offset, sizeof(snapshot.projection));
    DirectX::XMFLOAT4X4 view;
    std::memcpy(&view, snapshot.world_to_camera.data(), sizeof(view));
    DirectX::XMFLOAT4X4 inverse_view;
    DirectX::XMStoreFloat4x4(&inverse_view, DirectX::XMMatrixInverse(nullptr, DirectX::XMLoadFloat4x4(&view)));
    std::memcpy(snapshot.camera_to_world.data(), &inverse_view, sizeof(inverse_view));
    snapshot.orthographic = snapshot.projection[15] == 1.f;
    if (snapshot.orthographic) {
      snapshot.near_plane = (snapshot.projection[14] + 1.f) / snapshot.projection[10];
      snapshot.far_plane = (snapshot.projection[14] - 1.f) / snapshot.projection[10];
    } else {
      snapshot.near_plane = snapshot.projection[14] / (snapshot.projection[10] - 1.f);
      snapshot.far_plane = snapshot.projection[14] / (snapshot.projection[10] + 1.f);
      snapshot.field_of_view_degrees = 2.f * std::atan(1.f / std::abs(snapshot.projection[5]))
                                       * (180.f / 3.14159265358979323846f);
    }
    const std::unique_lock lock(camera_state_mutex);
    snapshot.render_count = ++latest_camera_render_count;
    camera_history[(snapshot.render_count - 1) % camera_history.size()] = snapshot;

    if (camera_history_count < camera_history.size()) {
      ++camera_history_count;
    }
  }
  std::array<float, 16> saved_jitter = {};
  bool applied_jitter = false;
  if (urp_main_camera_scope && jitter_enabled.load(std::memory_order_relaxed)) {
    auto* bytes = static_cast<std::byte*>(camera_data);
    const int width = snapshot.width;
    const int height = snapshot.height;
    if (width > 0 && height > 0) {
      std::memcpy(saved_jitter.data(), bytes + urp_jitter_field_offset, sizeof(saved_jitter));
      auto jitter = saved_jitter;
      const uint32_t sample = (static_cast<uint32_t>(snapshot.frame_count) % 16u) + 1u;
      const float offset_x = 2.f * Halton(sample, 2u) / static_cast<float>(width);
      const float offset_y = 2.f * Halton(sample, 3u) / static_cast<float>(height);
      for (size_t column = 0; column < 4; ++column) {
        jitter[column * 4] += offset_x * saved_jitter[(column * 4) + 3];
        jitter[(column * 4) + 1] += offset_y * saved_jitter[(column * 4) + 3];
      }
      std::memcpy(bytes + urp_jitter_field_offset, jitter.data(), sizeof(jitter));
      applied_jitter = true;
    }
  }
  original_urp_render_camera(context, camera_data, method);
  if (applied_jitter) {
    std::memcpy(static_cast<std::byte*>(camera_data) + urp_jitter_field_offset, saved_jitter.data(), sizeof(saved_jitter));
  }
  urp_main_camera_scope = previous_scope;
}

static UrpRenderPassInputs OnUrpGetInputs(
    void* renderer, bool temporal_aa, bool post_processing, bool scene_view, const void* method) {
  // This argument is local to input aggregation: its only effect is requesting
  // motion plus the engine's dependent depth copy/event. Camera AA is untouched.
  return original_urp_get_inputs(renderer, temporal_aa || urp_main_camera_scope, post_processing, scene_view, method);
}

}  // namespace internal

/// Unity 6 IL2CPP URP only. Call on the Unity main thread outside loader lock.
/// Requests native full-viewport scene-output base-camera motion, including
/// untagged boot cameras, independently of reconstruction/jitter.
/// Installation pins this addon for process lifetime; unsupported metadata throws.
[[nodiscard]] inline CameraControlState InstallUrpMainCameraMotionControl() {
  auto* const assembly = GetModuleHandleW(L"GameAssembly.dll");
  if (assembly == nullptr) return CameraControlState::WAITING_FOR_CAMERA;
  const auto domain_get = reinterpret_cast<void* (*)()>(GetProcAddress(assembly, "il2cpp_domain_get"));
  const auto get_assemblies = reinterpret_cast<const void** (*)(void*, size_t*)>(GetProcAddress(assembly, "il2cpp_domain_get_assemblies"));
  const auto get_image = reinterpret_cast<const void* (*)(const void*)>(GetProcAddress(assembly, "il2cpp_assembly_get_image"));
  const auto get_image_name = reinterpret_cast<const char* (*)(const void*)>(GetProcAddress(assembly, "il2cpp_image_get_name"));
  const auto get_class = reinterpret_cast<void* (*)(const void*, const char*, const char*)>(GetProcAddress(assembly, "il2cpp_class_from_name"));
  const auto get_method = reinterpret_cast<const void* (*)(void*, const char*, int)>(GetProcAddress(assembly, "il2cpp_class_get_method_from_name"));
  const auto get_methods = reinterpret_cast<const void* (*)(void*, void**)>(GetProcAddress(assembly, "il2cpp_class_get_methods"));
  const auto get_method_name = reinterpret_cast<const char* (*)(const void*)>(GetProcAddress(assembly, "il2cpp_method_get_name"));
  const auto get_parameter_count = reinterpret_cast<uint32_t (*)(const void*)>(GetProcAddress(assembly, "il2cpp_method_get_param_count"));
  const auto get_parameter = reinterpret_cast<const void* (*)(const void*, uint32_t)>(GetProcAddress(assembly, "il2cpp_method_get_param"));
  const auto get_type_class = reinterpret_cast<void* (*)(const void*)>(GetProcAddress(assembly, "il2cpp_class_from_type"));
  const auto get_field = reinterpret_cast<const void* (*)(void*, const char*)>(GetProcAddress(assembly, "il2cpp_class_get_field_from_name"));
  const auto get_field_offset = reinterpret_cast<size_t (*)(const void*)>(GetProcAddress(assembly, "il2cpp_field_get_offset"));
  if (domain_get == nullptr || get_assemblies == nullptr || get_image == nullptr || get_image_name == nullptr
      || get_class == nullptr || get_method == nullptr || get_methods == nullptr || get_method_name == nullptr
      || get_parameter_count == nullptr || get_parameter == nullptr || get_type_class == nullptr
      || get_field == nullptr || get_field_offset == nullptr) {
    throw std::runtime_error("Unity URP motion: required IL2CPP metadata exports are unavailable.");
  }
  auto* domain = domain_get();
  if (domain == nullptr) return CameraControlState::WAITING_FOR_CAMERA;
  size_t assembly_count = 0;
  const auto* assemblies = get_assemblies(domain, &assembly_count);
  const void* urp_image = nullptr;
  const void* core_image = nullptr;
  for (size_t index = 0; index < assembly_count; ++index) {
    const auto* image = get_image(assemblies[index]);
    if (std::string_view(get_image_name(image)) == "Unity.RenderPipelines.Universal.Runtime.dll") {
      urp_image = image;
    } else if (std::string_view(get_image_name(image)) == "UnityEngine.CoreModule.dll") {
      core_image = image;
    }
  }
  if (urp_image == nullptr || core_image == nullptr) {
    throw std::runtime_error("Unity URP motion: Universal runtime assembly is unavailable.");
  }
  auto* pipeline = get_class(urp_image, "UnityEngine.Rendering.Universal", "UniversalRenderPipeline");
  auto* renderer = get_class(urp_image, "UnityEngine.Rendering.Universal", "UniversalRenderer");
  auto* camera_data = get_class(urp_image, "UnityEngine.Rendering.Universal", "UniversalCameraData");
  auto* time_class = get_class(core_image, "UnityEngine", "Time");
  if (pipeline == nullptr || renderer == nullptr || camera_data == nullptr || time_class == nullptr) {
    throw std::runtime_error("Unity URP motion: required Unity 6 renderer classes are unavailable.");
  }
  const auto* camera_type_field = get_field(camera_data, "cameraType");
  const auto* render_type_field = get_field(camera_data, "renderType");
  const auto* target_texture_field = get_field(camera_data, "targetTexture");
  const auto* default_viewport_field = get_field(camera_data, "isDefaultViewport");
  if (camera_type_field == nullptr || render_type_field == nullptr
      || target_texture_field == nullptr || default_viewport_field == nullptr) {
    throw std::runtime_error("Unity URP motion: scene-output camera metadata is unavailable.");
  }
  internal::urp_camera_type_field_offset = static_cast<ptrdiff_t>(get_field_offset(camera_type_field));
  internal::urp_render_type_field_offset = static_cast<ptrdiff_t>(get_field_offset(render_type_field));
  internal::urp_target_texture_field_offset = static_cast<ptrdiff_t>(get_field_offset(target_texture_field));
  internal::urp_default_viewport_field_offset = static_cast<ptrdiff_t>(get_field_offset(default_viewport_field));
  const auto* jitter_field = get_field(camera_data, "m_JitterMatrix");
  const auto* width_field = get_field(camera_data, "pixelWidth");
  const auto* height_field = get_field(camera_data, "pixelHeight");
  const auto* scale_field = get_field(camera_data, "renderScale");
  const auto* view_field = get_field(camera_data, "m_ViewMatrix");
  const auto* projection_field = get_field(camera_data, "m_ProjectionMatrix");
  internal::urp_frame_count_method = get_method(time_class, "get_frameCount", 0);
  if (jitter_field == nullptr || width_field == nullptr || height_field == nullptr
      || scale_field == nullptr || view_field == nullptr || projection_field == nullptr
      || internal::urp_frame_count_method == nullptr) {
    throw std::runtime_error("Unity URP motion: jitter matrix, dimensions or frame-count metadata is unavailable.");
  }
  internal::urp_jitter_field_offset = static_cast<ptrdiff_t>(get_field_offset(jitter_field));
  internal::urp_width_field_offset = static_cast<ptrdiff_t>(get_field_offset(width_field));
  internal::urp_height_field_offset = static_cast<ptrdiff_t>(get_field_offset(height_field));
  internal::urp_render_scale_field_offset = static_cast<ptrdiff_t>(get_field_offset(scale_field));
  internal::urp_view_field_offset = static_cast<ptrdiff_t>(get_field_offset(view_field));
  internal::urp_projection_field_offset = static_cast<ptrdiff_t>(get_field_offset(projection_field));
  std::memcpy(&internal::urp_get_frame_count, internal::urp_frame_count_method, sizeof(internal::urp_get_frame_count));
  if (internal::urp_get_frame_count == nullptr) {
    throw std::runtime_error("Unity URP motion: frame-count getter has no native implementation.");
  }
  const auto* input_method = get_method(renderer, "GetRenderPassInputs", 3);
  const void* render_method = nullptr;
  void* iterator = nullptr;
  while (const auto* method = get_methods(pipeline, &iterator)) {
    if (std::string_view(get_method_name(method)) == "RenderSingleCamera"
        && get_parameter_count(method) == 2
        && get_type_class(get_parameter(method, 1)) == camera_data) {
      render_method = method;
      break;
    }
  }
  if (input_method == nullptr || render_method == nullptr) {
    throw std::runtime_error("Unity URP motion: primary-camera rendering contract is unsupported.");
  }
  // The native entry-pointer prefix was verified against runtime metadata and
  // Ghidra for Unity 6; no discovery RVAs or class-layout offsets are retained.
  std::memcpy(&internal::original_urp_render_camera, render_method, sizeof(internal::original_urp_render_camera));
  std::memcpy(&internal::original_urp_get_inputs, input_method, sizeof(internal::original_urp_get_inputs));
  if (internal::original_urp_render_camera == nullptr || internal::original_urp_get_inputs == nullptr) {
    throw std::runtime_error("Unity URP motion: required methods have no native implementation.");
  }
  HMODULE pinned_module = nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                         reinterpret_cast<LPCWSTR>(&internal::OnUrpRenderCamera), &pinned_module)
      == FALSE) {
    throw std::runtime_error("Unity URP motion: could not pin the callback owner.");
  }
  detour::Install(std::array{
      detour::Function(&internal::original_urp_render_camera, &internal::OnUrpRenderCamera),
      detour::Function(&internal::original_urp_get_inputs, &internal::OnUrpGetInputs),
  });
  return CameraControlState::INSTALLED;
}

}  // namespace hellokitty::urp

#pragma once

#include <array>
#include <atomic>
#include <cstring>
#include <stdexcept>
#include <string_view>

#include <include/reshade.hpp>

#include "../../utils/detour.hpp"
#include "../../utils/unity.hpp"

namespace totallyreliabledeliveryservice::mono_camera {
using renodx::utils::unity::MainCameraState;
namespace camera_history = renodx::utils::unity::internal;

namespace internal {
struct Method;
struct Class;
struct Object;

using RuntimeInvoke = Object* (*)(Method*, Object*, void**, Object**);
static RuntimeInvoke original_invoke = nullptr;
static const char* (*get_method_name)(Method*) = nullptr;
static Class* (*get_method_class)(Method*) = nullptr;
static const char* (*get_class_name)(Class*) = nullptr;
static const char* (*get_class_namespace)(Class*) = nullptr;
static Class* (*get_parent)(Class*) = nullptr;
static Method* (*get_method)(Class*, const char*, int) = nullptr;
static const char16_t* (*get_string_chars)(Object*) = nullptr;
static int (*get_string_length)(Object*) = nullptr;
static void* (*unbox)(Object*) = nullptr;
static std::atomic_bool request_motion = false;
static std::atomic_bool request_jitter = false;
static std::atomic_bool reported_failure = false;
static Object* jittered_camera = nullptr;
static int projection_mode = 0;
static std::array<float, 16> original_projection;

static Object* OnInvoke(Method* method, Object* instance, void** args, Object** exception) {
  auto* result = original_invoke(method, instance, args, exception);
  if (instance != nullptr || args == nullptr || (exception != nullptr && *exception != nullptr)) {
    return result;
  }
  const std::string_view name(get_method_name(method));
  const bool pre_cull = name == "FireOnPreCull" && request_motion.load(std::memory_order_relaxed);
  const bool post_render = name == "FireOnPostRender" && jittered_camera != nullptr && args[0] == jittered_camera;
  if (!pre_cull && !post_render) return result;
  auto* klass = get_method_class(method);
  if (std::strcmp(get_class_name(klass), "Camera") != 0 || std::strcmp(get_class_namespace(klass), "UnityEngine") != 0) {
    return result;
  }
  const auto update_camera = [&]() {
    Object* error = nullptr;
    const auto invoke = [&](const char* member, Object* camera, void* argument = nullptr) -> Object* {
      Method* target = nullptr;
      for (auto* type = klass; type != nullptr && target == nullptr; type = get_parent(type)) {
        target = get_method(type, member, argument != nullptr ? 1 : 0);
      }
      if (target == nullptr) throw std::runtime_error(member);
      auto* value = original_invoke(target, camera, argument != nullptr ? &argument : nullptr, &error);
      if (error != nullptr) throw std::runtime_error(member);
      return value;
    };
    const auto get_value = [&]<typename T>(const char* member, Object* camera, T* value) {
      auto* boxed = invoke(member, camera);
      if (boxed == nullptr) throw std::runtime_error(member);
      std::memcpy(value, unbox(boxed), sizeof(*value));
    };
    if (post_render) {
      if (projection_mode == 0) {
        invoke("set_projectionMatrix_Injected", jittered_camera, original_projection.data());
      } else {
        invoke("ResetProjectionMatrix", jittered_camera);
      }
      jittered_camera = nullptr;
      return;
    }

    auto* camera = static_cast<Object*>(args[0]);
    if (camera == nullptr) return;
    // The gameplay and UI cameras both carry Unity's MainCamera tag.
    auto* name = invoke("get_name", camera);
    if (name == nullptr || std::u16string_view(get_string_chars(name), get_string_length(name)) != u"Main Camera") return;
    int mode;
    get_value("get_depthTextureMode", camera, &mode);
    constexpr int DEPTH_AND_MOTION_VECTORS = 5;
    if ((mode & DEPTH_AND_MOTION_VECTORS) != DEPTH_AND_MOTION_VECTORS) {
      mode |= DEPTH_AND_MOTION_VECTORS;
      invoke("set_depthTextureMode", camera, &mode);
    }

    MainCameraState next{};
    get_value("get_pixelWidth", camera, &next.width);
    get_value("get_pixelHeight", camera, &next.height);
    get_value("get_nearClipPlane", camera, &next.near_plane);
    get_value("get_farClipPlane", camera, &next.far_plane);
    get_value("get_fieldOfView", camera, &next.field_of_view_degrees);
    get_value("get_orthographic", camera, &next.orthographic);
    invoke("get_projectionMatrix_Injected", camera, next.projection.data());
    invoke("get_worldToCameraMatrix_Injected", camera, next.world_to_camera.data());
    invoke("get_cameraToWorldMatrix_Injected", camera, next.camera_to_world.data());
    invoke("set_nonJitteredProjectionMatrix_Injected", camera, next.projection.data());
    const bool jitter = request_jitter.load(std::memory_order_relaxed) && next.width > 0 && next.height > 0;
    if (jitter) get_value("get_projectionMatrixMode", camera, &projection_mode);
    const std::unique_lock lock(camera_history::camera_state_mutex);
    next.render_count = camera_history::latest_camera_render_count + 1u;
    if (jitter) {
      const auto sample = static_cast<uint32_t>(((next.render_count - 1u) % 16u) + 1u);
      const auto halton = [sample](uint32_t base) {
        float result = 0.f;
        float fraction = 1.f;
        for (uint32_t index = sample; index != 0; index /= base) {
          fraction /= static_cast<float>(base);
          result += fraction * static_cast<float>(index % base);
        }
        return result - 0.5f;
      };
      next.builtin_jitter_ndc = {
          2.f * halton(2u) / static_cast<float>(next.width),
          2.f * halton(3u) / static_cast<float>(next.height),
      };
      auto projection = next.projection;
      for (size_t column = 0; column < 4; ++column) {
        projection[4 * column] += next.builtin_jitter_ndc[0] * next.projection[(4 * column) + 3];
        projection[(4 * column) + 1] += next.builtin_jitter_ndc[1] * next.projection[(4 * column) + 3];
      }
      invoke("set_projectionMatrix_Injected", camera, projection.data());
      original_projection = next.projection;
      jittered_camera = camera;
    }
    camera_history::camera_history[(next.render_count - 1u) % camera_history::camera_history.size()] = next;
    camera_history::latest_camera_render_count = next.render_count;
    if (camera_history::camera_history_count < camera_history::camera_history.size()) ++camera_history::camera_history_count;
  };
  try {
    update_camera();
  } catch (const std::runtime_error& error) {
    if (!reported_failure.exchange(true, std::memory_order_relaxed)) {
      renodx::utils::log::e("RenoDX: Unity Mono camera call failed: ", error.what());
    }
  }
  return result;
}
}  // namespace internal

inline void Install(HMODULE mono) {
  using namespace internal;
  const auto load = [mono]<typename T>(T* proc, const char* name) {
    *proc = reinterpret_cast<T>(GetProcAddress(mono, name));
    if (*proc == nullptr) throw std::runtime_error(name);
  };
  load(&original_invoke, "mono_runtime_invoke");
  load(&get_method_name, "mono_method_get_name");
  load(&get_method_class, "mono_method_get_class");
  load(&get_class_name, "mono_class_get_name");
  load(&get_class_namespace, "mono_class_get_namespace");
  load(&get_parent, "mono_class_get_parent");
  load(&get_method, "mono_class_get_method_from_name");
  load(&get_string_chars, "mono_string_chars");
  load(&get_string_length, "mono_string_length");
  load(&unbox, "mono_object_unbox");
  HMODULE pinned_module = nullptr;
  if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                          reinterpret_cast<LPCWSTR>(&OnInvoke), &pinned_module)) {
    throw std::runtime_error("RenoDX: Could not pin the Unity Mono camera callback owner.");
  }
  renodx::utils::detour::Install(std::array{renodx::utils::detour::Function(&original_invoke, &OnInvoke)});
}

inline void RequestMotion(bool enabled) {
  internal::request_motion.store(enabled, std::memory_order_relaxed);
}

inline void RequestJitter(bool enabled) {
  internal::request_jitter.store(enabled, std::memory_order_relaxed);
}

}  // namespace totallyreliabledeliveryservice::mono_camera

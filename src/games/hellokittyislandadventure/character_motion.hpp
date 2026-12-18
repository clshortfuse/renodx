/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>
#include <include/reshade.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <initializer_list>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "../../utils/detour.hpp"

namespace hellokitty::character_motion {

static std::atomic_bool requested = false;
static std::atomic_bool ready = false;
static std::atomic_bool failed = false;
static std::atomic_bool character_draw_seen = false;

namespace internal {

static void (*original_execute)(void*, void*, const void*, const void*) = nullptr;
static void* (*invoke)(const void*, void*, void**, void**) = nullptr;
static void* (*unbox)(void*) = nullptr;
static void* (*new_string)(const char*) = nullptr;
static void* (*new_object)(void*) = nullptr;
static void* (*object_class)(void*) = nullptr;
static const void* (*class_type)(void*) = nullptr;
static void* (*type_object)(const void*) = nullptr;
static const void* (*methods)(void*, void**) = nullptr;
static const char* (*method_name)(const void*) = nullptr;
static uint32_t (*parameter_count)(const void*) = nullptr;
static const void* (*parameter_type)(const void*, uint32_t) = nullptr;
static void* (*class_from_type)(const void*) = nullptr;
static const char* (*class_name)(void*) = nullptr;
static uintptr_t (*array_length)(void*) = nullptr;
static uint32_t (*array_header_size)() = nullptr;
static void (*write_barrier)(void*, void**, void*) = nullptr;
// Verified pointer-sized GC-handle ABI in this specific Unity player.
static void* (*new_handle)(void*, bool) = nullptr;
static void (*free_handle)(void*) = nullptr;
static void* (*handle_target)(void*) = nullptr;

static void* renderer_class = nullptr;
static void* mesh_class = nullptr;
static void* skinned_class = nullptr;
static void* material_class = nullptr;
static void* shader_class = nullptr;
static void* property_block_class = nullptr;
static const void* find_renderers = nullptr;
static const void* object_alive = nullptr;
static const void* object_name = nullptr;
static const void* destroy_object = nullptr;
static const void* shared_materials = nullptr;
static const void* set_shared_materials = nullptr;
static const void* get_property_block = nullptr;
static const void* property_block_ctor = nullptr;
static const void* property_block_empty = nullptr;
static const void* renderer_motion = nullptr;
static const void* skinned_motion = nullptr;
static const void* material_shader = nullptr;
static const void* set_material_shader = nullptr;
static const void* material_float = nullptr;
static const void* material_queue = nullptr;
static const void* set_material_queue = nullptr;
static const void* material_ctor = nullptr;
static const void* material_keywords = nullptr;
static const void* set_material_keywords = nullptr;
static const void* find_pass = nullptr;
static const void* bundle_load = nullptr;
static const void* bundle_result = nullptr;
static const void* asset_load = nullptr;
static const void* asset_result = nullptr;
static const void* async_done = nullptr;
static const void* field_camera = nullptr;
static const void* camera_type = nullptr;
static const void* target_texture = nullptr;
static const void* (*field)(void*, const char*) = nullptr;
static void (*field_value)(void*, const void*, void*) = nullptr;
static void (*format_exception)(void*, char*, int) = nullptr;

// Asset roots belong to the pinned addon for reuse; private material roots
// below are released on expiry. Loading is async, never a main-thread wait.
static void* bundle_request_handle = nullptr;
static void* bundle_handle = nullptr;
static void* asset_request_handle = nullptr;
static void* shader_handle = nullptr;

static uint32_t callbacks_until_refresh = 0;

static bool installed = false;

struct Slot {
  uintptr_t index;
  void* original_handle;
  void* private_handle;
};
struct RendererSlots {
  void* renderer_handle;
  std::vector<Slot> slots;
};
static std::vector<RendererSlots> owned_renderers;

static const void* Method(void* klass, std::string_view name, std::initializer_list<std::string_view> parameters) {
  void* iterator = nullptr;
  while (const auto* candidate = methods(klass, &iterator)) {
    if (method_name(candidate) != name || parameter_count(candidate) != parameters.size()) continue;
    bool matches = true;
    uint32_t index = 0;
    for (const auto expected : parameters) {
      if (class_name(class_from_type(parameter_type(candidate, index++))) != expected) matches = false;
    }
    if (matches) return candidate;
  }
  throw std::runtime_error("Hello Kitty character motion: required managed method is unavailable.");
}

static void OnExecute(void* commands, void* pass_data, const void* renderer_list, const void* method) {
  original_execute(commands, pass_data, renderer_list, method);
  const auto call = [](const void* target, void* object, std::initializer_list<void*> arguments = {}) {
    std::array<void*, 4> parameters = {};
    size_t index = 0;
    for (auto* argument : arguments) parameters[index++] = argument;
    void* exception = nullptr;
    auto* result = invoke(target, object, parameters.data(), &exception);
    if (exception != nullptr) {
      std::array<char, 512> description = {};
      if (format_exception != nullptr) {
        format_exception(exception, description.data(), static_cast<int>(description.size() - 1));
      }
      throw std::runtime_error(std::string("Hello Kitty character motion: ") + method_name(target)
                               + " failed: " + description.data());
    }
    return result;
  };
  const auto element = [](void* array, uintptr_t index) {
    return reinterpret_cast<void**>(static_cast<std::byte*>(array) + array_header_size()) + index;
  };
  const auto root = [](void* object) {
    if (object == nullptr) throw std::runtime_error("Hello Kitty character motion: required managed object is null.");
    auto* handle = new_handle(object, false);
    if (handle == nullptr) throw std::runtime_error("Hello Kitty character motion: GC root allocation failed.");
    return handle;
  };
  void* temporary_handle = nullptr;
  void* materials_handle = nullptr;
  void* block_handle = nullptr;
  try {
    const bool persistent = requested.load() && character_draw_seen.load() && !failed.load();
    if (persistent && callbacks_until_refresh > 0) --callbacks_until_refresh;
    const bool refresh = persistent && callbacks_until_refresh == 0;
    const bool restore_all = !persistent;
    if (restore_all) {
      ready.store(false);
      callbacks_until_refresh = 0;
    }
    if (!refresh && owned_renderers.empty()) return;

    void* block = nullptr;
    if (refresh && !owned_renderers.empty()) {
      block = new_object(property_block_class);
      block_handle = root(block);
      call(property_block_ctor, block);
    }
    const auto renderer_eligible = [&](void* renderer) {
      if ((object_class(renderer) != mesh_class && object_class(renderer) != skinned_class)
          || *static_cast<int*>(unbox(call(renderer_motion, renderer))) != 1) return false;
      if (object_class(renderer) == skinned_class && !*static_cast<bool*>(unbox(call(skinned_motion, renderer)))) return false;
      call(get_property_block, renderer, {block});
      return *static_cast<bool*>(unbox(call(property_block_empty, block)));
    };
    const auto material_eligible = [&](void* material) {
      return *static_cast<int*>(unbox(call(material_queue, material))) <= 2500
             && *static_cast<float*>(unbox(call(material_float, material, {new_string("_Emotion_Type")}))) == 0.f
             && *static_cast<float*>(unbox(call(material_float, material, {new_string("_Cull")}))) == 2.f;
    };

    if (restore_all || refresh) {
      for (auto iterator = owned_renderers.begin(); iterator != owned_renderers.end();) {
        auto& owner = *iterator;
        if (owner.renderer_handle == nullptr) {
          iterator = owned_renderers.erase(iterator);
          continue;
        }
        auto* renderer = handle_target(owner.renderer_handle);
        const bool alive = *static_cast<bool*>(unbox(call(object_alive, nullptr, {renderer})));
        if (alive) {
          const bool keep_renderer = !restore_all && renderer_eligible(renderer);
          auto* current = call(shared_materials, renderer);
          materials_handle = root(current);
          bool changed = false;
          for (auto& slot : owner.slots) {
            if (slot.private_handle == nullptr || slot.original_handle == nullptr) continue;
            auto* material = handle_target(slot.private_handle);
            const bool keep_slot = keep_renderer && call(material_shader, material) == handle_target(shader_handle)
                                   && material_eligible(material);
            if (keep_slot && slot.index < array_length(current) && *element(current, slot.index) == material) continue;
            for (uintptr_t index = 0; index < array_length(current); ++index) {
              if (*element(current, index) != material) continue;
              if (keep_slot) {
                slot.index = index;
                break;
              }
              write_barrier(current, element(current, index), handle_target(slot.original_handle));
              changed = true;
            }
          }
          if (changed) call(set_shared_materials, renderer, {current});
          if (!restore_all) {
            for (auto& slot : owner.slots) {
              if (slot.private_handle == nullptr || (slot.index < array_length(current) && *element(current, slot.index) == handle_target(slot.private_handle))) continue;
              call(destroy_object, nullptr, {handle_target(slot.private_handle)});
              free_handle(slot.private_handle);
              slot.private_handle = nullptr;
              if (slot.original_handle != nullptr) {
                free_handle(slot.original_handle);
                slot.original_handle = nullptr;
              }
            }
          }
          free_handle(materials_handle);
          materials_handle = nullptr;
        }
        if (!restore_all && alive) {
          std::erase_if(owner.slots, [](const Slot& slot) { return slot.private_handle == nullptr; });
          if (!owner.slots.empty()) {
            ++iterator;
            continue;
          }
        }
        // Native Object.Destroy is deferred; never destroy an original material.
        for (auto& slot : owner.slots) {
          if (slot.private_handle != nullptr) {
            call(destroy_object, nullptr, {handle_target(slot.private_handle)});
            free_handle(slot.private_handle);
            slot.private_handle = nullptr;
          }
          if (slot.original_handle != nullptr) {
            free_handle(slot.original_handle);
            slot.original_handle = nullptr;
          }
        }
        if (owner.renderer_handle != nullptr) {
          free_handle(owner.renderer_handle);
          owner.renderer_handle = nullptr;
        }
        iterator = owned_renderers.erase(iterator);
      }
    }

    if (block_handle != nullptr) {
      free_handle(block_handle);
      block_handle = nullptr;
      block = nullptr;
    }

    if (!refresh) return;

    if (field_camera == nullptr) field_camera = field(object_class(pass_data), "camera");
    if (field_camera == nullptr) throw std::runtime_error("Hello Kitty character motion: camera field unavailable.");
    void* camera = nullptr;
    field_value(pass_data, field_camera, &camera);
    if (*static_cast<int*>(unbox(call(camera_type, camera))) != 1 || call(target_texture, camera) != nullptr) return;

    if (bundle_handle == nullptr) {
      if (bundle_request_handle == nullptr) {
        std::array<wchar_t, 32768> path = {};
        const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
        if (length == 0 || length >= path.size()) throw std::runtime_error("Hello Kitty character motion: executable path unavailable.");
        const auto bundle = std::filesystem::path(path.data()).parent_path() / "renodx-character-motion-marked.bundle";
        if (!std::filesystem::is_regular_file(bundle)) throw std::runtime_error("Hello Kitty: local character motion bundle missing. DLAA and frame generation unavailable.");
        const auto bundle_path = bundle.u8string();
        uint32_t crc = 0;
        uint64_t offset = 0;
        auto* request = call(bundle_load, nullptr, {new_string(reinterpret_cast<const char*>(bundle_path.c_str())), &crc, &offset});
        if (request == nullptr) throw std::runtime_error("Hello Kitty character motion: bundle request failed.");
        bundle_request_handle = root(request);
      }
      auto* request = handle_target(bundle_request_handle);
      if (!*static_cast<bool*>(unbox(call(async_done, request)))) return;
      auto* bundle = call(bundle_result, request);
      if (bundle == nullptr) throw std::runtime_error("Hello Kitty character motion: bundle load failed.");
      bundle_handle = root(bundle);
      free_handle(bundle_request_handle);
      bundle_request_handle = nullptr;
    }
    if (shader_handle == nullptr) {
      if (asset_request_handle == nullptr) {
        auto* request = call(asset_load, handle_target(bundle_handle),
                             {new_string("1daf30252524ac44d94bc2f3e33d1569"), type_object(class_type(shader_class))});
        if (request == nullptr) throw std::runtime_error("Hello Kitty character motion: shader request failed.");
        asset_request_handle = root(request);
      }
      auto* request = handle_target(asset_request_handle);
      if (!*static_cast<bool*>(unbox(call(async_done, request)))) return;
      auto* shader = call(asset_result, request);
      if (shader == nullptr) throw std::runtime_error("Hello Kitty character motion: shader asset load failed.");
      shader_handle = root(shader);
      free_handle(asset_request_handle);
      asset_request_handle = nullptr;
    }

    block = new_object(property_block_class);
    block_handle = root(block);
    call(property_block_ctor, block);
    int sorting = 0;
    auto* renderers = call(find_renderers, nullptr, {type_object(class_type(renderer_class)), &sorting});
    temporary_handle = root(renderers);
    owned_renderers.reserve(owned_renderers.size() + array_length(renderers));
    for (uintptr_t index = 0; index < array_length(renderers); ++index) {
      auto* renderer = *element(renderers, index);
      if (!*static_cast<bool*>(unbox(call(object_alive, nullptr, {renderer}))) || !renderer_eligible(renderer)) continue;
      auto* materials = call(shared_materials, renderer);
      materials_handle = root(materials);
      auto stored = std::find_if(owned_renderers.begin(), owned_renderers.end(), [&](const RendererSlots& owner) {
        return handle_target(owner.renderer_handle) == renderer;
      });
      bool changed = false;
      for (uintptr_t slot = 0; slot < array_length(materials); ++slot) {
        auto* original = *element(materials, slot);
        if (!*static_cast<bool*>(unbox(call(object_alive, nullptr, {original})))) continue;
        auto* name = call(object_name, call(material_shader, original));
        if (!*static_cast<bool*>(unbox(call(Method(object_class(name), "Equals", {"String"}), name,
                                            {new_string("Sunblink/Lynx/CustomLitCharacter")})))) continue;
        if (!material_eligible(original)) continue;
        if (stored == owned_renderers.end()) {
          owned_renderers.push_back({.renderer_handle = nullptr, .slots = {}});
          stored = std::prev(owned_renderers.end());
          stored->renderer_handle = root(renderer);
          stored->slots.reserve(array_length(materials));
        }
        stored->slots.push_back({.index = slot, .original_handle = nullptr, .private_handle = nullptr});
        auto& saved = stored->slots.back();
        saved.original_handle = root(original);
        auto* material = new_object(material_class);
        saved.private_handle = root(material);
        call(material_ctor, material, {original});
        call(set_material_shader, material, {handle_target(shader_handle)});
        call(set_material_keywords, material, {call(material_keywords, original)});
        int queue = *static_cast<int*>(unbox(call(material_queue, original)));
        call(set_material_queue, material, {&queue});
        if (*static_cast<int*>(unbox(call(find_pass, material, {new_string("MotionVectors")}))) < 0) {
          throw std::runtime_error("Hello Kitty character motion: cloned shader has no native motion pass.");
        }
        write_barrier(materials, element(materials, slot), material);
        changed = true;
      }
      if (changed) call(set_shared_materials, renderer, {materials});
      free_handle(materials_handle);
      materials_handle = nullptr;
    }
    free_handle(temporary_handle);
    temporary_handle = nullptr;
    free_handle(block_handle);
    block_handle = nullptr;
    ready.store(!owned_renderers.empty());
    callbacks_until_refresh = 120;
  } catch (const std::exception& error) {
    if (materials_handle != nullptr) free_handle(materials_handle);
    if (temporary_handle != nullptr) free_handle(temporary_handle);
    if (block_handle != nullptr) free_handle(block_handle);
    ready.store(false);
    failed.store(true, std::memory_order_relaxed);
    reshade::log::message(reshade::log::level::error, error.what());
  }
}

}  // namespace internal

inline void Install() {
  if (internal::installed) return;
  auto* module = GetModuleHandleW(L"GameAssembly.dll");
  const auto load = [module]<typename T>(T* target, const char* name) {
    *target = reinterpret_cast<T>(GetProcAddress(module, name));
    if (*target == nullptr) throw std::runtime_error("Hello Kitty character motion: required IL2CPP export unavailable.");
  };
  void* (*domain_get)();
  const void** (*assemblies)(void*, size_t*);
  const void* (*image)(const void*);
  const char* (*image_name)(const void*);
  void* (*klass)(const void*, const char*, const char*);
  load(&domain_get, "il2cpp_domain_get");
  load(&assemblies, "il2cpp_domain_get_assemblies");
  load(&image, "il2cpp_assembly_get_image");
  load(&image_name, "il2cpp_image_get_name");
  load(&klass, "il2cpp_class_from_name");
  load(&internal::invoke, "il2cpp_runtime_invoke");
  load(&internal::unbox, "il2cpp_object_unbox");
  load(&internal::new_string, "il2cpp_string_new");
  load(&internal::new_object, "il2cpp_object_new");
  load(&internal::object_class, "il2cpp_object_get_class");
  load(&internal::class_type, "il2cpp_class_get_type");
  load(&internal::type_object, "il2cpp_type_get_object");
  load(&internal::methods, "il2cpp_class_get_methods");
  load(&internal::method_name, "il2cpp_method_get_name");
  load(&internal::parameter_count, "il2cpp_method_get_param_count");
  load(&internal::parameter_type, "il2cpp_method_get_param");
  load(&internal::class_from_type, "il2cpp_class_from_type");
  load(&internal::class_name, "il2cpp_class_get_name");
  load(&internal::array_length, "il2cpp_array_length");
  load(&internal::array_header_size, "il2cpp_array_object_header_size");
  load(&internal::write_barrier, "il2cpp_gc_wbarrier_set_field");
  load(&internal::new_handle, "il2cpp_gchandle_new");
  load(&internal::free_handle, "il2cpp_gchandle_free");
  load(&internal::handle_target, "il2cpp_gchandle_get_target");
  load(&internal::field, "il2cpp_class_get_field_from_name");
  load(&internal::field_value, "il2cpp_field_get_value");
  internal::format_exception = reinterpret_cast<decltype(internal::format_exception)>(
      GetProcAddress(module, "il2cpp_format_exception"));
  size_t count = 0;
  const auto* loaded = assemblies(domain_get(), &count);
  const void* core = nullptr;
  const void* urp = nullptr;
  const void* asset_module = nullptr;
  for (size_t i = 0; i < count; ++i) {
    const auto* candidate = image(loaded[i]);
    const std::string_view name(image_name(candidate));
    if (name == "UnityEngine.CoreModule.dll") core = candidate;
    if (name == "Unity.RenderPipelines.Universal.Runtime.dll") urp = candidate;
    if (name == "UnityEngine.AssetBundleModule.dll") asset_module = candidate;
  }
  if (core == nullptr || urp == nullptr || asset_module == nullptr) {
    throw std::runtime_error("Hello Kitty character motion: required assembly unavailable.");
  }
  const auto resolve = [klass](const void* assembly, const char* ns, const char* name) {
    auto* result = klass(assembly, ns, name);
    if (result == nullptr) throw std::runtime_error("Hello Kitty character motion: required class unavailable.");
    return result;
  };
  internal::renderer_class = resolve(core, "UnityEngine", "Renderer");
  internal::mesh_class = resolve(core, "UnityEngine", "MeshRenderer");
  internal::skinned_class = resolve(core, "UnityEngine", "SkinnedMeshRenderer");
  internal::material_class = resolve(core, "UnityEngine", "Material");
  internal::shader_class = resolve(core, "UnityEngine", "Shader");
  internal::property_block_class = resolve(core, "UnityEngine", "MaterialPropertyBlock");
  auto* object = resolve(core, "UnityEngine", "Object");
  auto* camera = resolve(core, "UnityEngine", "Camera");
  auto* bundle = resolve(asset_module, "UnityEngine", "AssetBundle");
  internal::find_renderers = internal::Method(object, "FindObjectsByType", {"Type", "FindObjectsSortMode"});
  internal::object_alive = internal::Method(object, "op_Implicit", {"Object"});
  internal::object_name = internal::Method(object, "get_name", {});
  internal::destroy_object = internal::Method(object, "Destroy", {"Object"});
  internal::shared_materials = internal::Method(internal::renderer_class, "get_sharedMaterials", {});
  internal::set_shared_materials = internal::Method(internal::renderer_class, "set_sharedMaterials", {"Material[]"});
  internal::get_property_block = internal::Method(internal::renderer_class, "GetPropertyBlock", {"MaterialPropertyBlock"});
  internal::property_block_ctor = internal::Method(internal::property_block_class, ".ctor", {});
  internal::property_block_empty = internal::Method(internal::property_block_class, "get_isEmpty", {});
  internal::renderer_motion = internal::Method(internal::renderer_class, "get_motionVectorGenerationMode", {});
  internal::skinned_motion = internal::Method(internal::skinned_class, "get_skinnedMotionVectors", {});
  internal::material_shader = internal::Method(internal::material_class, "get_shader", {});
  internal::set_material_shader = internal::Method(internal::material_class, "set_shader", {"Shader"});
  internal::material_float = internal::Method(internal::material_class, "GetFloat", {"String"});
  internal::material_queue = internal::Method(internal::material_class, "get_renderQueue", {});
  internal::set_material_queue = internal::Method(internal::material_class, "set_renderQueue", {"Int32"});
  internal::material_ctor = internal::Method(internal::material_class, ".ctor", {"Material"});
  internal::material_keywords = internal::Method(internal::material_class, "get_shaderKeywords", {});
  internal::set_material_keywords = internal::Method(internal::material_class, "set_shaderKeywords", {"String[]"});
  internal::find_pass = internal::Method(internal::material_class, "FindPass", {"String"});
  internal::camera_type = internal::Method(camera, "get_cameraType", {});
  internal::target_texture = internal::Method(camera, "get_targetTexture", {});
  internal::bundle_load = internal::Method(bundle, "LoadFromFileAsync_Internal", {"String", "UInt32", "UInt64"});
  internal::bundle_result = internal::Method(resolve(asset_module, "UnityEngine", "AssetBundleCreateRequest"), "get_assetBundle", {});
  internal::asset_load = internal::Method(bundle, "LoadAssetAsync", {"String", "Type"});
  internal::asset_result = internal::Method(resolve(asset_module, "UnityEngine", "AssetBundleRequest"), "get_asset", {});
  internal::async_done = internal::Method(resolve(core, "UnityEngine", "AsyncOperation"), "get_isDone", {});
  const auto* execute = internal::Method(resolve(urp, "UnityEngine.Rendering.Universal", "MotionVectorRenderPass"),
                                         "ExecutePass", {"RasterCommandBuffer", "PassData", "RendererList"});
  std::memcpy(&internal::original_execute, execute, sizeof(internal::original_execute));
  if (internal::original_execute == nullptr) throw std::runtime_error("Hello Kitty character motion: missing motion pass entry.");
  HMODULE pinned = nullptr;
  if (GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                         reinterpret_cast<LPCWSTR>(&internal::OnExecute), &pinned)
      == FALSE) {
    throw std::runtime_error("Hello Kitty character motion: callback owner could not be pinned.");
  }
  renodx::utils::detour::Install(std::array{
      renodx::utils::detour::Function(&internal::original_execute, &internal::OnExecute),
  });
  internal::installed = true;
}
}  // namespace hellokitty::character_motion

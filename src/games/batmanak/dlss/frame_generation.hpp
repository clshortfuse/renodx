/* Batman: Arkham Knight D3D12 presentation proxy for DLSS Frame Generation. */

#pragma once

#include <Windows.h>

#include <d3d11.h>
#include <wrl/client.h>

#include <array>
#include <bit>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <format>
#include <mutex>
#include <span>
#include <type_traits>
#include <vector>

#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../../mods/streamline.hpp"
#include "../../../mods/swapchain.hpp"  // IWYU pragma: keep
#include "../../../utils/command_action.hpp"
#include "../../../utils/device_proxy.hpp"
#include "../../../utils/dlss/frame_generation.hpp"
#include "../../../utils/dlss/temporal.hpp"
#include "../../../utils/render.hpp"
#include "../../../utils/resource.hpp"
#include "../../../utils/state.hpp"

namespace batmanak::dlss::frame_generation {

inline float custom_mode = 0.f;
inline float custom_scheduling_mode = 0.f;
inline float custom_multiplier = 2.f;
inline float custom_target_frame_rate = 0.f;
inline float custom_reflex_mode = static_cast<float>(renodx::utils::dlss::frame_generation::ReflexMode::ON);
inline float custom_ui_recomposition = 1.f;
inline bool startup_configured = false;
inline bool startup_proxy_requested = false;
inline bool attached = false;

inline bool IsRequested();
inline bool IsActive();

enum class BridgeFailure : uint8_t {
  NONE = 0u,
  INVALID_INPUTS,
  DEVICES_UNAVAILABLE,
  CREATE_D3D11_DEPTH,
  IMPORT_D3D12_DEPTH,
  CREATE_D3D11_MOTION,
  IMPORT_D3D12_MOTION,
  NATIVE_DEVICE,
  DEPTH_SHADER,
  DEPTH_UAV,
  MOTION_RESOURCE,
  HUDLESS_INPUT,
  CREATE_HUDLESS_OUTPUT,
  RENDER_HUDLESS_OUTPUT,
  CREATE_D3D11_UI_ALPHA,
  IMPORT_D3D12_UI_ALPHA,
  UI_ALPHA_VIEW,
};

struct BridgeStatus {
  bool proxy_device_ready = false;
  bool resources_ready = false;
  bool frame_ready = false;
  bool freshness_validated = false;
  uint32_t width = 0u;
  uint32_t height = 0u;
  uint64_t frame_index = UINT64_MAX;
  uint64_t hudless_handoff_frame_index = UINT64_MAX;
  uint64_t copy_count = 0u;
  uint64_t hudless_capture_count = 0u;
  uint64_t submission_count = 0u;
  BridgeFailure failure = BridgeFailure::NONE;
};

namespace internal {

using Microsoft::WRL::ComPtr;

struct SharedResourcePair {
  reshade::api::resource d3d11 = {};
  reshade::api::resource d3d12 = {};
};

struct HudlessOutput {
  renodx::utils::render::RenderPass pass;
  reshade::api::resource resource = {};
  reshade::api::resource source = {};
  uint32_t width = 0u;
  uint32_t height = 0u;
  uint64_t frame_index = UINT64_MAX;
  bool ready = false;
};

struct UIAlphaCompositor : renodx::mods::streamline::UIComposition {
  SharedResourcePair texture;
};

struct TemporalBridge {
  std::mutex mutex;
  reshade::api::device* d3d11_device = nullptr;
  reshade::api::device* d3d12_device = nullptr;
  SharedResourcePair depth;
  SharedResourcePair motion;
  UIAlphaCompositor ui;
  ComPtr<ID3D11UnorderedAccessView> depth_uav;
  ComPtr<ID3D11ComputeShader> depth_shader;
  HudlessOutput hudless;
  renodx::utils::dlss::temporal::FrameState temporal = {};
  BridgeStatus status;
  uint64_t first_resource_frame_index = UINT64_MAX;
};

inline TemporalBridge bridge;

// Original shaders and geometry remain bound at this post-draw callback.
// No shader hashes or rewritten bytecode are needed.
inline auto replay_ui_command = []<typename Context>(Context& command, const void* user_data) {
  std::scoped_lock lock(bridge.mutex);
  bridge.ui.Replay(&command);
};

inline auto observe_ui_command = []<typename Context>(Context& command)
  requires(std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::DrawArguments>
           || std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::DrawIndexedArguments>
           || std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::IndirectArguments>)
{
  renodx::utils::command_action::CallbackResult<Context> result;
  std::scoped_lock lock(bridge.mutex);
  auto& ui = bridge.ui;
  if (!ui.active || command.cmd_list != ui.command_list || command.IsDispatch()) return result;
  if (!renodx::utils::swapchain::HasBackBufferRenderTarget(command.cmd_list)) return result;
  result.replay = true;
  result.post_callback = replay_ui_command;
  return result;
};

inline void InvalidateUIOverwrite(reshade::api::command_list* command_list,
                                  reshade::api::resource destination) {
  std::scoped_lock lock(bridge.mutex);
  bridge.ui.InvalidateOverwrite(command_list, destination);
}

inline bool OnUICopy(reshade::api::command_list* command_list,
                     reshade::api::resource source, reshade::api::resource destination) {
  InvalidateUIOverwrite(command_list, destination);
  return false;
}

inline bool OnUICopyRegion(reshade::api::command_list* command_list,
                           reshade::api::resource source, uint32_t source_subresource, const reshade::api::subresource_box* source_box,
                           reshade::api::resource destination, uint32_t destination_subresource,
                           const reshade::api::subresource_box* destination_box, reshade::api::filter_mode filter) {
  InvalidateUIOverwrite(command_list, destination);
  return false;
}

inline bool OnUIClear(reshade::api::command_list* command_list,
                      reshade::api::resource_view view, const float* color, uint32_t rect_count, const reshade::api::rect* rects) {
  InvalidateUIOverwrite(command_list, command_list->get_device()->get_resource_from_view(view));
  return false;
}

inline void RecordFailureLocked(BridgeFailure failure) {
  if (bridge.status.failure == failure) return;
  bridge.status.failure = failure;
  reshade::log::message(
      reshade::log::level::warning,
      std::format(
          "Batman DLSS-G: shared temporal bridge failed at stage {}.",
          static_cast<uint32_t>(failure))
          .c_str());
}

inline void DestroyHudlessOutputLocked() {
  auto& hudless = bridge.hudless;
  if (bridge.d3d11_device != nullptr) {
    hudless.pass.DestroyAll(bridge.d3d11_device);
    if (hudless.resource.handle != 0u) {
      renodx::utils::resource::UpdateResourceInfo(
          hudless.resource,
          [](renodx::utils::resource::ResourceInfo* info) {
            info->destroyed = true;
          });
      bridge.d3d11_device->destroy_resource(hudless.resource);
    }
  }
  hudless = {};
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
}

inline bool TryDestroyResourcesLocked() {
  if (bridge.status.resources_ready && !renodx::mods::streamline::TryWaitForD3D11FrameInputRelease()) return false;
  DestroyHudlessOutputLocked();
  bridge.depth_uav.Reset();
  bridge.depth_shader.Reset();
  bridge.ui.Destroy();
  if (bridge.d3d11_device != nullptr) {
    for (const auto resource : {bridge.depth.d3d11, bridge.motion.d3d11,
                                bridge.ui.texture.d3d11}) {
      if (resource.handle != 0u) bridge.d3d11_device->destroy_resource(resource);
    }
  }
  if (bridge.d3d12_device != nullptr) {
    for (const auto resource : {bridge.depth.d3d12, bridge.motion.d3d12, bridge.ui.texture.d3d12}) {
      if (resource.handle != 0u) bridge.d3d12_device->destroy_resource(resource);
    }
  }
  bridge.depth = {};
  bridge.motion = {};
  bridge.ui = {};
  bridge.temporal = {};
  bridge.first_resource_frame_index = UINT64_MAX;
  bridge.status.resources_ready = false;
  bridge.status.frame_ready = false;
  bridge.status.freshness_validated = false;
  bridge.status.width = 0u;
  bridge.status.height = 0u;
  bridge.status.frame_index = UINT64_MAX;
  return true;
}

inline bool EnsureHudlessOutputLocked(
    reshade::api::command_list* command_list,
    reshade::api::resource source) {
  if (command_list == nullptr || source.handle == 0u
      || command_list->get_device() != bridge.d3d11_device
      || bridge.d3d11_device == nullptr
      || bridge.d3d11_device->get_api() != reshade::api::device_api::d3d11) {
    RecordFailureLocked(BridgeFailure::HUDLESS_INPUT);
    return false;
  }
  const auto source_desc = bridge.d3d11_device->get_resource_desc(source);
  if (source_desc.type != reshade::api::resource_type::texture_2d
      || source_desc.texture.width == 0u || source_desc.texture.height == 0u
      || source_desc.texture.depth_or_layers != 1u
      || source_desc.texture.levels != 1u || source_desc.texture.samples != 1u
      || reshade::api::format_to_default_typed(
             source_desc.texture.format,
             0u)
             != reshade::api::format::r16g16b16a16_float) {
    RecordFailureLocked(BridgeFailure::HUDLESS_INPUT);
    return false;
  }

  auto& hudless = bridge.hudless;
  const bool output_changed = hudless.resource.handle == 0u
                              || hudless.width != source_desc.texture.width
                              || hudless.height != source_desc.texture.height;
  const bool source_changed = hudless.source.handle != source.handle;
  if (output_changed) {
    DestroyHudlessOutputLocked();
    reshade::api::resource_desc output_desc = {};
    output_desc.type = reshade::api::resource_type::texture_2d;
    output_desc.texture = {
        source_desc.texture.width,
        source_desc.texture.height,
        1u,
        1u,
        reshade::api::format::r10g10b10a2_unorm,
        1u,
    };
    output_desc.heap = reshade::api::memory_heap::gpu_only;
    output_desc.usage = reshade::api::resource_usage::render_target
                        | reshade::api::resource_usage::shader_resource
                        | reshade::api::resource_usage::copy_source;
    if (!bridge.d3d11_device->create_resource(
            output_desc,
            nullptr,
            reshade::api::resource_usage::render_target,
            &hudless.resource)) {
      RecordFailureLocked(BridgeFailure::CREATE_HUDLESS_OUTPUT);
      reshade::log::message(reshade::log::level::error,
                            "Batman DLSS-G: required HUD-less output allocation failed.");
      assert(false && "Required Batman HUD-less output allocation failed");
      return false;
    }
    renodx::utils::resource::UpsertResourceInfo(
        hudless.resource,
        [&](renodx::utils::resource::ResourceInfo* info, bool inserted) {
          (void)inserted;
          *info = {
              .device = bridge.d3d11_device,
              .desc = output_desc,
              .resource = hudless.resource,
              .initial_state = reshade::api::resource_usage::render_target,
          };
        });
    hudless.width = source_desc.texture.width;
    hudless.height = source_desc.texture.height;
  }

  if (output_changed || source_changed) {
    hudless.pass.DestroyAll(bridge.d3d11_device);
    hudless.source = source;
    hudless.pass.render_target_slots.resources = {hudless.resource};
    hudless.pass.render_target_slots.view_descs = {
        reshade::api::resource_view_desc(
            reshade::api::resource_view_type::texture_2d,
            reshade::api::format::r10g10b10a2_unorm,
            0u,
            1u,
            0u,
            1u),
    };
    hudless.pass.shader_resource_slots.resources = {source};
    hudless.pass.shader_resource_slots.view_descs = {
        reshade::api::resource_view_desc(
            reshade::api::resource_view_type::texture_2d,
            reshade::api::format::r16g16b16a16_float,
            0u,
            1u,
            0u,
            1u),
    };
    hudless.pass.pipeline_subobjects.vertex_shader =
        __swap_chain_proxy_vertex_shader_dx11;
    hudless.pass.pipeline_subobjects.pixel_shader =
        __swap_chain_proxy_pixel_shader_dx11;
    hudless.pass.render_target_load_op =
        reshade::api::render_pass_load_op::discard;
    hudless.pass.revert_state_after_render = true;
    hudless.pass.use_render_pass = false;
    hudless.pass.sampler_descs.emplace_back();
  }
  return true;
}

inline bool CreatePairLocked(
    reshade::api::format format,
    uint32_t width,
    uint32_t height,
    SharedResourcePair* pair) {
  if (pair == nullptr || bridge.d3d11_device == nullptr
      || bridge.d3d12_device == nullptr) {
    RecordFailureLocked(BridgeFailure::DEVICES_UNAVAILABLE);
    reshade::log::message(reshade::log::level::error,
                          "Batman DLSS-G: shared-pair creation requires an output and both bridge devices.");
    assert(false && "Shared-pair creation requires an output and both bridge devices");
    return false;
  }
  reshade::api::resource_desc desc = {};
  desc.type = reshade::api::resource_type::texture_2d;
  desc.texture = {width, height, 1u, 1u, format, 1u};
  desc.heap = reshade::api::memory_heap::gpu_only;
  desc.usage = reshade::api::resource_usage::shader_resource
               | reshade::api::resource_usage::unordered_access
               | reshade::api::resource_usage::copy_source
               | reshade::api::resource_usage::copy_dest;
  desc.flags = reshade::api::resource_flags::shared
               | reshade::api::resource_flags::shared_nt_handle;
  BridgeFailure create_failure;
  BridgeFailure import_failure;
  switch (format) {
    case reshade::api::format::r8_unorm:
      create_failure = BridgeFailure::CREATE_D3D11_UI_ALPHA;
      import_failure = BridgeFailure::IMPORT_D3D12_UI_ALPHA;
      break;
    case reshade::api::format::r32_float:
      create_failure = BridgeFailure::CREATE_D3D11_DEPTH;
      import_failure = BridgeFailure::IMPORT_D3D12_DEPTH;
      break;
    default:
      create_failure = BridgeFailure::CREATE_D3D11_MOTION;
      import_failure = BridgeFailure::IMPORT_D3D12_MOTION;
      break;
  }

  void* shared_handle = nullptr;
  if (!bridge.d3d11_device->create_resource(
          desc,
          nullptr,
          reshade::api::resource_usage::general,
          &pair->d3d11,
          &shared_handle)
      || pair->d3d11.handle == 0u || shared_handle == nullptr) {
    pair->d3d11 = {};
    RecordFailureLocked(create_failure);
    reshade::log::message(reshade::log::level::error,
                          std::format("Batman DLSS-G: D3D11 shared texture creation failed: format={}, size={}x{}, handle={:p}.",
                                      static_cast<uint32_t>(format), width, height, shared_handle)
                              .c_str());
    assert(false && "Required D3D11 shared texture creation failed");
    return false;
  }
  void* import_handle = shared_handle;
  const bool imported = bridge.d3d12_device->create_resource(
      desc,
      nullptr,
      reshade::api::resource_usage::general,
      &pair->d3d12,
      &import_handle);
  CloseHandle(static_cast<HANDLE>(shared_handle));
  if (!imported || pair->d3d12.handle == 0u) {
    bridge.d3d11_device->destroy_resource(pair->d3d11);
    *pair = {};
    RecordFailureLocked(import_failure);
    reshade::log::message(reshade::log::level::error,
                          std::format("Batman DLSS-G: D3D12 shared texture import failed: format={}, size={}x{}, imported={}.",
                                      static_cast<uint32_t>(format), width, height, imported)
                              .c_str());
    assert(false && "Required D3D12 shared texture import failed");
    return false;
  }
  return true;
}

inline bool EnsureResourcesLocked(uint32_t width, uint32_t height) {
  if (bridge.status.resources_ready && bridge.status.width == width
      && bridge.status.height == height) {
    return true;
  }
  if (!TryDestroyResourcesLocked()) return false;
  if (width == 0u || height == 0u || bridge.d3d11_device == nullptr
      || bridge.d3d12_device == nullptr
      || !CreatePairLocked(
          reshade::api::format::r32_float,
          width,
          height,
          &bridge.depth)
      || !CreatePairLocked(
          reshade::api::format::r16g16_float,
          width,
          height,
          &bridge.motion)
      || !CreatePairLocked(
          reshade::api::format::r8_unorm, width, height, &bridge.ui.texture)) {
    TryDestroyResourcesLocked();
    return false;
  }

  auto* native_device = std::bit_cast<ID3D11Device*>(
      static_cast<uintptr_t>(bridge.d3d11_device->get_native()));
  auto* depth_resource = std::bit_cast<ID3D11Resource*>(
      static_cast<uintptr_t>(bridge.depth.d3d11.handle));
  if (native_device == nullptr || depth_resource == nullptr) {
    RecordFailureLocked(BridgeFailure::NATIVE_DEVICE);
    reshade::log::message(reshade::log::level::error,
                          "Batman DLSS-G: bridge resources require a native D3D11 device and depth resource.");
    assert(false && "Bridge resources require a native D3D11 device and depth resource");
    TryDestroyResourcesLocked();
    return false;
  }
  const HRESULT depth_shader_result = native_device->CreateComputeShader(
      __dlss_depth_extract.data(),
      __dlss_depth_extract.size(),
      nullptr,
      &bridge.depth_shader);
  if (FAILED(depth_shader_result)) {
    RecordFailureLocked(BridgeFailure::DEPTH_SHADER);
    reshade::log::message(reshade::log::level::error,
                          std::format("Batman DLSS-G: depth extraction shader creation failed: hr={:#x}.",
                                      static_cast<uint32_t>(depth_shader_result))
                              .c_str());
    assert(false && "Required Batman depth extraction shader creation failed");
    TryDestroyResourcesLocked();
    return false;
  }
  const HRESULT depth_uav_result = native_device->CreateUnorderedAccessView(
      depth_resource,
      nullptr,
      &bridge.depth_uav);
  if (FAILED(depth_uav_result)) {
    RecordFailureLocked(BridgeFailure::DEPTH_UAV);
    reshade::log::message(reshade::log::level::error,
                          std::format("Batman DLSS-G: depth UAV creation failed: hr={:#x}.",
                                      static_cast<uint32_t>(depth_uav_result))
                              .c_str());
    assert(false && "Required Batman depth UAV creation failed");
    TryDestroyResourcesLocked();
    return false;
  }
  if (!bridge.ui.Initialize(bridge.d3d11_device, width, height)) {
    RecordFailureLocked(BridgeFailure::UI_ALPHA_VIEW);
    TryDestroyResourcesLocked();
    return false;
  }
  bridge.status.resources_ready = true;
  bridge.status.width = width;
  bridge.status.height = height;
  bridge.status.failure = BridgeFailure::NONE;
  reshade::log::message(
      reshade::log::level::info,
      std::format(
          "Batman DLSS-G: created {}x{} ReShade D3D11/D3D12 shared depth and motion resources.",
          width,
          height)
          .c_str());
  return true;
}

inline void OnProxyDeviceCreated(
    reshade::api::device* reshade_device, [[maybe_unused]] ID3D12Device* device) {
  if (reshade_device == nullptr) return;
  std::scoped_lock lock(bridge.mutex);
  if (bridge.d3d12_device != nullptr
      && bridge.d3d12_device != reshade_device) {
    if (!TryDestroyResourcesLocked()) return;
  }
  bridge.d3d12_device = reshade_device;
  bridge.status.proxy_device_ready = true;
}

inline void OnProxyReset() {
  std::scoped_lock lock(bridge.mutex);
  TryDestroyResourcesLocked();
}

inline void OnProxyDestroyed() {
  std::scoped_lock lock(bridge.mutex);
  bridge.d3d12_device = nullptr;
  bridge.status.proxy_device_ready = false;
}

inline renodx::mods::streamline::HudlessInput GetHudlessSource() {
  std::scoped_lock lock(bridge.mutex);
  auto* source_device = bridge.d3d11_device;
  if (bridge.ui.active) {
    auto& ui = bridge.ui;
    if (!renodx::mods::streamline::TryWaitForD3D11FrameInputWrite()
        || !ui.ExtractAlpha(ui.command_list, ui.accumulation, ui.texture.d3d11)) {
      ui.complete = false;
    }
  }
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
  if (!IsActive() || source_device == nullptr
      || source_device->get_api() != reshade::api::device_api::d3d11
      || !bridge.hudless.ready || bridge.hudless.resource.handle == 0u
      || !bridge.status.frame_ready
      || bridge.hudless.frame_index != bridge.status.frame_index
      || bridge.temporal.frame_index != bridge.status.frame_index) {
    bridge.hudless.ready = false;
    return {};
  }
  const auto desc = source_device->get_resource_desc(bridge.hudless.resource);
  if (desc.type != reshade::api::resource_type::texture_2d
      || desc.texture.width != bridge.status.width
      || desc.texture.height != bridge.status.height
      || desc.texture.samples != 1u
      || reshade::api::format_to_default_typed(desc.texture.format, 0u)
             != reshade::api::format::r10g10b10a2_unorm) {
    bridge.hudless.ready = false;
    RecordFailureLocked(BridgeFailure::HUDLESS_INPUT);
    return {};
  }
  bridge.hudless.ready = false;
  bridge.status.hudless_handoff_frame_index = bridge.hudless.frame_index;
  return {.device = source_device, .resource = bridge.hudless.resource};
}

inline renodx::mods::streamline::FrameInput GetFrame() {
  std::scoped_lock lock(bridge.mutex);
  const auto& status = bridge.status;
  renodx::mods::streamline::FrameInput frame = {
      .device = bridge.d3d12_device,
      .temporal = bridge.temporal,
      .options = {
          .mode = renodx::utils::dlss::frame_generation::Mode::OFF,
          .frames_to_generate = static_cast<uint32_t>(custom_multiplier) - 1u,
          .reflex_mode = static_cast<renodx::utils::dlss::frame_generation::ReflexMode>(custom_reflex_mode),
          .ui_recomposition = custom_ui_recomposition == 1.f,
          .dynamic_target_frame_rate = custom_target_frame_rate,
      },
      .depth = bridge.depth.d3d12,
      .motion_vectors = bridge.motion.d3d12,
      .ui_alpha = bridge.ui.texture.d3d12,
  };
  if (IsRequested()) {
    frame.options.mode = (custom_scheduling_mode == 1.f
                              ? renodx::utils::dlss::frame_generation::Mode::AUTOMATIC
                              : renodx::utils::dlss::frame_generation::Mode::FIXED);
  }
  const bool ui_alpha_valid = bridge.ui.complete && bridge.ui.frame_index == status.frame_index;
  const auto& temporal = frame.temporal;
  frame.ready = IsRequested() && IsActive() && status.resources_ready && status.frame_ready && ui_alpha_valid
                && status.frame_index == temporal.frame_index
                && status.hudless_handoff_frame_index == status.frame_index
                && temporal.projection_valid && temporal.camera_matrices_valid
                && temporal.camera.valid && temporal.camera.position_valid
                && std::isfinite(temporal.camera_fov) && temporal.camera_fov > 0.f
                && std::isfinite(temporal.camera_aspect_ratio) && temporal.camera_aspect_ratio > 0.f
                && std::isfinite(temporal.camera_near) && temporal.camera_near > 0.f
                && std::isfinite(temporal.camera_far) && temporal.camera_far > temporal.camera_near;
  if (status.hudless_handoff_frame_index != UINT64_MAX) {
    frame.capture_frame_index = status.hudless_handoff_frame_index;
  }
  frame.failed = status.failure != BridgeFailure::NONE
                 && status.failure != BridgeFailure::DEVICES_UNAVAILABLE;
  if (!IsActive()) {
    frame.waiting_reason = "Restart required to enable Frame Generation";
  } else if (!status.proxy_device_ready) {
    frame.waiting_reason = "Waiting for presentation device";
  } else if (frame.failed) {
    frame.waiting_reason = "Temporal bridge operation failed";
  } else if (!status.resources_ready) {
    frame.waiting_reason = "Waiting for temporal resources";
  } else if (!status.frame_ready) {
    frame.waiting_reason = "Waiting for depth and motion";
  } else if (!ui_alpha_valid) {
    frame.waiting_reason = "Waiting for matching UI coverage";
  } else if (status.hudless_handoff_frame_index != status.frame_index) {
    frame.waiting_reason = "Waiting for matching HUD-less frame";
  } else if (!frame.ready) {
    frame.waiting_reason = "Waiting for matching camera data";
  }
  if (frame.ready) {
    frame.temporal.motion_vector_scale = {
        1.f / static_cast<float>(status.width),
        1.f / static_cast<float>(status.height),
    };
  }
  return frame;
}

inline void OnFrameSubmitted(bool, bool submitted, bool) {
  std::scoped_lock lock(bridge.mutex);
  if (submitted) {
    ++bridge.status.submission_count;
    if (bridge.status.submission_count == 1u) {
      reshade::log::message(
          reshade::log::level::info,
          "Batman DLSS-G: first frame-matched depth, motion, and HUD-less PQ full-frame submission succeeded.");
    }
  }
}

}  // namespace internal

inline bool IsRequested() {
  return custom_mode == 1.f;
}

inline bool IsActive() {
  return startup_configured ? startup_proxy_requested : IsRequested();
}

inline void SetSourceDevice(reshade::api::device* device) {
  std::scoped_lock lock(internal::bridge.mutex);
  if (internal::bridge.d3d11_device != nullptr
      && internal::bridge.d3d11_device != device) {
    if (!internal::TryDestroyResourcesLocked()) return;
  }
  internal::bridge.d3d11_device = device;
}

inline void DestroySourceDevice(reshade::api::device* device) {
  std::scoped_lock lock(internal::bridge.mutex);
  if (device != internal::bridge.d3d11_device) return;
  if (!internal::TryDestroyResourcesLocked()) return;
  internal::bridge.d3d11_device = nullptr;
}

inline bool CaptureHudlessColor(
    reshade::api::command_list* command_list,
    reshade::api::resource source,
    uint64_t frame_index,
    std::span<const float> shader_injection) {
  std::scoped_lock lock(internal::bridge.mutex);
  auto& bridge = internal::bridge;
  if (!IsActive() || command_list->get_device() != bridge.d3d11_device) return false;
  bridge.ui.active = false;
  bridge.ui.complete = false;
  bridge.hudless.ready = false;
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
  if (shader_injection.empty()) return false;
  const auto source_desc = command_list->get_device()->get_resource_desc(source);
  if (!internal::EnsureResourcesLocked(source_desc.texture.width, source_desc.texture.height)
      || !internal::EnsureHudlessOutputLocked(command_list, source)) {
    return false;
  }

  auto* native_context = std::bit_cast<ID3D11DeviceContext*>(
      static_cast<uintptr_t>(command_list->get_native()));
  if (native_context == nullptr) {
    internal::RecordFailureLocked(BridgeFailure::HUDLESS_INPUT);
    assert(native_context != nullptr && "Batman HUD-less capture requires a native D3D11 context");
    return false;
  }
  assert(renodx::utils::state::GetSnapshot(command_list).has_value()
         && "Batman HUD-less capture requires tracked command-list state for restoration");
  ID3D11UnorderedAccessView* previous_uav = nullptr;
  native_context->CSGetUnorderedAccessViews(0u, 1u, &previous_uav);
  ID3D11UnorderedAccessView* null_uav = nullptr;
  native_context->CSSetUnorderedAccessViews(0u, 1u, &null_uav, nullptr);
  bridge.hudless.pass.push_constants[renodx::utils::render::ConstantBuffersSlots{13u, 0u}] =
      shader_injection;
  const bool rendered = bridge.hudless.pass.Render(command_list);
  native_context->CSSetUnorderedAccessViews(0u, 1u, &previous_uav, nullptr);
  if (previous_uav != nullptr) previous_uav->Release();
  if (!rendered) {
    internal::RecordFailureLocked(BridgeFailure::RENDER_HUDLESS_OUTPUT);
    assert(rendered && "Batman HUD-less RenderPass failed; inspect pipeline, bindings, and state restoration");
    return false;
  }

  bridge.hudless.frame_index = frame_index;
  bridge.ui.Begin(command_list, frame_index);
  bridge.hudless.ready = true;
  ++bridge.status.hudless_capture_count;
  bridge.status.failure = BridgeFailure::NONE;
  if (bridge.status.hudless_capture_count == 1u) {
    reshade::log::message(
        reshade::log::level::info,
        "Batman DLSS-G: first HUD-less scene frame encoded to RGB10A2 BT.2020/PQ before UI.");
  }
  return true;
}

inline bool BridgeTemporalInputs(
    ID3D11DeviceContext* context,
    ID3D11ShaderResourceView* depth_source,
    ID3D11Texture2D* motion_source,
    const renodx::utils::dlss::temporal::FrameState& temporal) {
  if (context == nullptr || depth_source == nullptr || motion_source == nullptr
      || temporal.render_width == 0u || temporal.render_height == 0u) {
    std::scoped_lock lock(internal::bridge.mutex);
    internal::RecordFailureLocked(BridgeFailure::INVALID_INPUTS);
    return false;
  }
  std::scoped_lock lock(internal::bridge.mutex);
  if (!internal::EnsureResourcesLocked(
          temporal.render_width,
          temporal.render_height)) {
    return false;
  }

  auto* motion_destination = std::bit_cast<ID3D11Resource*>(
      static_cast<uintptr_t>(internal::bridge.motion.d3d11.handle));
  if (motion_destination == nullptr) {
    internal::RecordFailureLocked(BridgeFailure::MOTION_RESOURCE);
    reshade::log::message(reshade::log::level::error,
                          "Batman DLSS-G: initialized bridge is missing its motion destination resource.");
    assert(motion_destination != nullptr && "Initialized bridge requires a motion destination resource");
    return false;
  }
  if (!renodx::mods::streamline::TryWaitForD3D11FrameInputWrite()) {
    internal::bridge.status.frame_ready = false;
    return false;
  }
  context->CopyResource(motion_destination, motion_source);

  ID3D11UnorderedAccessView* depth_uav = internal::bridge.depth_uav.Get();
  context->CSSetShader(internal::bridge.depth_shader.Get(), nullptr, 0u);
  context->CSSetShaderResources(0u, 1u, &depth_source);
  context->CSSetUnorderedAccessViews(0u, 1u, &depth_uav, nullptr);
  context->Dispatch(
      (temporal.render_width + 7u) / 8u,
      (temporal.render_height + 7u) / 8u,
      1u);
  ID3D11ShaderResourceView* null_srv = nullptr;
  ID3D11UnorderedAccessView* null_uav = nullptr;
  context->CSSetShaderResources(0u, 1u, &null_srv);
  context->CSSetUnorderedAccessViews(0u, 1u, &null_uav, nullptr);
  context->CSSetShader(nullptr, nullptr, 0u);

  internal::bridge.temporal = temporal;
  internal::bridge.status.frame_ready = true;
  internal::bridge.status.frame_index = temporal.frame_index;
  ++internal::bridge.status.copy_count;
  if (internal::bridge.first_resource_frame_index == UINT64_MAX) {
    internal::bridge.first_resource_frame_index = temporal.frame_index;
  } else if (!internal::bridge.status.freshness_validated
             && temporal.frame_index
                    > internal::bridge.first_resource_frame_index) {
    internal::bridge.status.freshness_validated = true;
    reshade::log::message(
        reshade::log::level::info,
        std::format(
            "Batman DLSS-G: shared temporal bridge advanced from frame {} to frame {} after {} copies.",
            internal::bridge.first_resource_frame_index,
            temporal.frame_index,
            internal::bridge.status.copy_count)
            .c_str());
  }
  return true;
}

inline void InvalidateTemporalInputs(uint64_t frame_index) {
  std::scoped_lock lock(internal::bridge.mutex);
  internal::bridge.status.frame_ready = false;
  internal::bridge.status.frame_index = frame_index;
}

inline void ConfigureStartup() {
  if (startup_configured) return;
  startup_configured = true;
  startup_proxy_requested = IsRequested();
  if (!startup_proxy_requested) return;

  renodx::mods::streamline::ConfigureFeatures({
      .source_api = reshade::api::device_api::d3d11,
      .frame_generation = true,
  });
  reshade::log::message(
      reshade::log::level::info,
      "Batman DLSS-G: requested D3D11 frame generation; waiting for frame-matched inputs.");
}

inline void OnSettingChanged() {
  if (!startup_configured || !IsRequested() || startup_proxy_requested) return;
  reshade::log::message(
      reshade::log::level::info,
      "Batman DLSS-G: the requested proxy topology will be applied after restarting the game.");
}

inline void Use(DWORD reason) {
  switch (reason) {
    case DLL_PROCESS_ATTACH:
      if (attached || !startup_proxy_requested) return;
      renodx::utils::command_action::Register(internal::observe_ui_command,
                                              {.command_types = renodx::utils::command_action::COMMAND_TYPE_DIRECT_DRAW
                                                                | renodx::utils::command_action::COMMAND_TYPE_INDIRECT});
      reshade::register_event<reshade::addon_event::copy_resource>(internal::OnUICopy);
      reshade::register_event<reshade::addon_event::copy_texture_region>(internal::OnUICopyRegion);
      reshade::register_event<reshade::addon_event::clear_render_target_view>(internal::OnUIClear);
      renodx::utils::device_proxy::RegisterD3D12DeviceCreatedCallback(
          internal::OnProxyDeviceCreated);
      renodx::mods::streamline::RegisterHudlessSourceCallback(internal::GetHudlessSource);
      renodx::utils::device_proxy::RegisterBeforeResetCallback(
          internal::OnProxyReset);
      renodx::utils::device_proxy::RegisterBeforeDestroyCallback(
          internal::OnProxyReset);
      renodx::utils::device_proxy::RegisterAfterDestroyCallback(
          internal::OnProxyDestroyed);
      renodx::mods::streamline::Use(reason, {
                                                .frame_generation = {
                                                    .enabled = true,
                                                    .host = {
                                                        .project_id = "cde85805-060b-4adb-bacc-dd7f4ef4c784",
                                                        .engine_version = "UE3-BatmanAK",
                                                        .log_label = "Batman Streamline",
                                                        .load_debug_ui = false,
                                                    },
                                                    .get_frame = internal::GetFrame,
                                                    .on_frame_submitted = internal::OnFrameSubmitted,
                                                },
                                            });
      attached = true;
      break;
    case DLL_PROCESS_DETACH:
      if (!attached) return;
      renodx::utils::command_action::Unregister(internal::observe_ui_command);
      reshade::unregister_event<reshade::addon_event::copy_resource>(internal::OnUICopy);
      reshade::unregister_event<reshade::addon_event::copy_texture_region>(internal::OnUICopyRegion);
      reshade::unregister_event<reshade::addon_event::clear_render_target_view>(internal::OnUIClear);
      {
        std::scoped_lock lock(internal::bridge.mutex);
        if (internal::TryDestroyResourcesLocked()) {
          internal::bridge.d3d12_device = nullptr;
          internal::bridge.status.proxy_device_ready = false;
        }
      }
      renodx::utils::device_proxy::UnregisterAfterDestroyCallback(
          internal::OnProxyDestroyed);
      renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(
          internal::OnProxyReset);
      renodx::utils::device_proxy::UnregisterBeforeResetCallback(
          internal::OnProxyReset);
      renodx::mods::streamline::UnregisterHudlessSourceCallback(internal::GetHudlessSource);
      renodx::utils::device_proxy::UnregisterD3D12DeviceCreatedCallback(
          internal::OnProxyDeviceCreated);
      renodx::mods::streamline::Use(reason);
      attached = false;
      break;
    default:
      break;
  }
}

}  // namespace batmanak::dlss::frame_generation
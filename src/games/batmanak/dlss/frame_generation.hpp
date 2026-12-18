/* Batman: Arkham Knight D3D12 presentation proxy for DLSS Frame Generation. */

#pragma once

#include <Windows.h>

#include <d3d11.h>

#include <array>
#include <cassert>
#include <cmath>
#include <cstdint>
#include <format>
#include <mutex>
#include <type_traits>

#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../../mods/dlss/d3d11_frame_inputs.hpp"
#include "../../../mods/dlss/frame_generation_settings.hpp"
#include "../../../mods/streamline.hpp"
#include "../../../mods/swapchain.hpp"  // IWYU pragma: keep
#include "../../../utils/command_action.hpp"
#include "../../../utils/device_proxy.hpp"
#include "../../../utils/dlss/frame_generation.hpp"
#include "../../../utils/dlss/temporal.hpp"
#include "../../../utils/render.hpp"

namespace batmanak::dlss::frame_generation {

inline renodx::mods::dlss::frame_generation::Settings request;
inline bool startup_configured = false;
inline bool startup_proxy_requested = false;
inline bool attached = false;

inline bool IsRequested();
inline bool IsActive();

enum class BridgeFailure : uint8_t {
  NONE = 0u,
  INVALID_INPUTS,
  TEMPORAL_INPUTS,
  DEPTH_SHADER = 4u,
  DEPTH_UAV,
  HUDLESS_INPUT = 7u,
  CREATE_HUDLESS_OUTPUT,
  UI_ALPHA_VIEW = 10u,
};

struct BridgeStatus {
  bool proxy_device_ready = false;
  bool resources_ready = false;
  bool frame_ready = false;
  bool freshness_validated = false;
  uint64_t frame_index = UINT64_MAX;
  uint64_t hudless_handoff_frame_index = UINT64_MAX;
  uint64_t copy_count = 0u;
  uint64_t hudless_capture_count = 0u;
  uint64_t submission_count = 0u;
  BridgeFailure failure = BridgeFailure::NONE;
};

namespace internal {

struct TemporalBridge {
  std::mutex mutex;
  reshade::api::device* d3d11_device = nullptr;
  reshade::api::device* d3d12_device = nullptr;
  renodx::mods::dlss::D3D11TemporalInputs inputs;
  renodx::mods::streamline::UIComposition ui;
  reshade::api::resource_view depth_uav = {};
  renodx::utils::render::RenderPass depth_pass;
  reshade::api::resource hudless = {};
  renodx::mods::streamline::Constants conversion = {};
  uint64_t hudless_frame_index = UINT64_MAX;
  bool hudless_ready = false;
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

inline bool TryDestroyResourcesLocked() {
  if (bridge.status.resources_ready && !renodx::mods::streamline::TryWaitForD3D11FrameInputRelease()) return false;
  if (bridge.hudless.handle) bridge.d3d11_device->destroy_resource(bridge.hudless);
  bridge.hudless = {};
  bridge.hudless_ready = false;
  bridge.hudless_frame_index = UINT64_MAX;
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
  if (bridge.depth_uav.handle) {
    bridge.depth_pass.DestroyAll(bridge.d3d11_device);
    bridge.depth_pass = {};
    bridge.d3d11_device->destroy_resource_view(bridge.depth_uav);
    bridge.depth_uav = {};
  }
  bridge.ui.Destroy();
  bridge.inputs.ReleasePairs();
  bridge.ui = {};
  bridge.temporal = {};
  bridge.first_resource_frame_index = UINT64_MAX;
  bridge.status.resources_ready = false;
  bridge.status.frame_ready = false;
  bridge.status.freshness_validated = false;
  bridge.status.frame_index = UINT64_MAX;
  return true;
}

inline bool EnsureResourcesLocked(uint32_t width, uint32_t height) {
  if (bridge.status.resources_ready && bridge.inputs.Matches(bridge.d3d11_device, width, height, true)) return true;
  if (!TryDestroyResourcesLocked()) return false;
  if (width == 0u || height == 0u || !bridge.d3d11_device || !bridge.d3d12_device
      || !renodx::utils::device_proxy::IsProxyRuntimeAccessible()) return false;
  if (!bridge.inputs.TryAllocatePairs(bridge.d3d11_device, width, height, true)) {
    RecordFailureLocked(BridgeFailure::TEMPORAL_INPUTS);
    return false;
  }

  if (!bridge.d3d11_device->create_resource_view(
          bridge.inputs.pairs[0].host_shared_resource,
          reshade::api::resource_usage::unordered_access,
          reshade::api::resource_view_desc(reshade::api::format::r32_float),
          &bridge.depth_uav)) {
    RecordFailureLocked(BridgeFailure::DEPTH_UAV);
    reshade::log::message(reshade::log::level::error, "Batman DLSS-G: depth UAV creation failed.");
    assert(false && "Required Batman depth UAV creation failed");
    TryDestroyResourcesLocked();
    return false;
  }
  auto& pass = bridge.depth_pass;
  pass.pipeline_subobjects.compute_shader = __dlss_depth_extract;
  pass.shader_resource_slots.views.resize(1u);
  pass.unordered_access_slots.views = {bridge.depth_uav};
  pass.dispatch_group_counts = {(width + 7u) / 8u, (height + 7u) / 8u, 1u};
  // EvaluateBoundary owns the compute snapshot around motion, depth and NGX.
  pass.revert_state_after_render = false;
  if (!bridge.d3d11_device->create_resource(
          reshade::api::resource_desc(width, height, 1, 1, reshade::api::format::r16g16b16a16_float,
                                      1, reshade::api::memory_heap::gpu_only,
                                      reshade::api::resource_usage::copy_source | reshade::api::resource_usage::copy_dest),
          nullptr, reshade::api::resource_usage::copy_dest, &bridge.hudless)) {
    RecordFailureLocked(BridgeFailure::CREATE_HUDLESS_OUTPUT);
    reshade::log::message(reshade::log::level::error, "Batman DLSS-G: RGBA16F scene snapshot creation failed.");
    assert(false && "Required Batman HUD-less snapshot allocation failed");
    TryDestroyResourcesLocked();
    return false;
  }
  if (!bridge.ui.Initialize(bridge.d3d11_device, width, height)) {
    RecordFailureLocked(BridgeFailure::UI_ALPHA_VIEW);
    TryDestroyResourcesLocked();
    return false;
  }
  bridge.status.resources_ready = true;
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
    if (!renodx::mods::streamline::TryWaitForD3D11FrameInputWrite()) {
      bridge.hudless_ready = false;
      bridge.status.hudless_handoff_frame_index = UINT64_MAX;
      RecordFailureLocked(BridgeFailure::TEMPORAL_INPUTS);
      return {};
    }
    ui.complete = ui.ExtractAlpha(ui.command_list, ui.accumulation, bridge.inputs.pairs[2].host_shared_resource);
  }
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
  if (!IsActive() || source_device == nullptr
      || source_device->get_api() != reshade::api::device_api::d3d11
      || !bridge.hudless_ready || bridge.hudless.handle == 0u
      || !bridge.status.frame_ready
      || bridge.hudless_frame_index != bridge.status.frame_index
      || bridge.temporal.frame_index != bridge.status.frame_index) {
    bridge.hudless_ready = false;
    return {};
  }
  bridge.hudless_ready = false;
  bridge.status.hudless_handoff_frame_index = bridge.hudless_frame_index;
  return {.device = source_device, .resource = bridge.hudless, .output_conversion = bridge.conversion,
          .opaque_alpha = true, .producer_commands = bridge.ui.command_list};
}

inline renodx::mods::streamline::FrameInput GetFrame() {
  std::scoped_lock lock(bridge.mutex);
  const auto& status = bridge.status;
  renodx::mods::streamline::FrameInput frame = {
      .temporal = bridge.temporal,
      .options = request.CopyOptions(),
  };
  bridge.inputs.Bind(&frame);
  const bool requested = frame.options.mode != renodx::utils::dlss::frame_generation::Mode::OFF;
  if (!bridge.ui.complete || bridge.ui.frame_index != status.frame_index) frame.ui_alpha = {};
  const auto& temporal = frame.temporal;
  frame.ready = requested && IsActive() && status.resources_ready && status.frame_ready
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
  frame.failed = status.failure != BridgeFailure::NONE;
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
  } else if (status.hudless_handoff_frame_index != status.frame_index) {
    frame.waiting_reason = "Waiting for matching HUD-less frame";
  } else if (!frame.ready) {
    frame.waiting_reason = "Waiting for matching camera data";
  }
  if (frame.ready) {
    frame.temporal.motion_vector_scale = {
        1.f / static_cast<float>(bridge.inputs.width),
        1.f / static_cast<float>(bridge.inputs.height),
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
          "Batman DLSS-G: first frame-matched depth, motion, and HUD-less full-frame submission succeeded.");
    }
  }
}

}  // namespace internal

inline bool IsRequested() {
  return request.IsRequested();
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
    const renodx::mods::streamline::Constants& conversion) {
  std::scoped_lock lock(internal::bridge.mutex);
  auto& bridge = internal::bridge;
  if (!IsActive() || command_list->get_device() != bridge.d3d11_device) return false;
  bridge.ui.active = false;
  bridge.ui.complete = false;
  bridge.hudless_ready = false;
  bridge.status.hudless_handoff_frame_index = UINT64_MAX;
  const auto desc = bridge.d3d11_device->get_resource_desc(source);
  if (desc.type != reshade::api::resource_type::texture_2d
      || desc.texture.depth_or_layers != 1u || desc.texture.levels != 1u || desc.texture.samples != 1u
      || reshade::api::format_to_default_typed(desc.texture.format, 0u) != reshade::api::format::r16g16b16a16_float) {
    internal::RecordFailureLocked(BridgeFailure::HUDLESS_INPUT);
    return false;
  }
  if (!internal::EnsureResourcesLocked(desc.texture.width, desc.texture.height)) return false;

  // UI draws can overwrite the clone before the D3D12 output pass runs.
  auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(command_list->get_native()));
  assert(context->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE);
  command_list->copy_resource(source, bridge.hudless);
  bridge.conversion = conversion;
  bridge.hudless_frame_index = frame_index;
  bridge.ui.Begin(command_list, frame_index);
  bridge.hudless_ready = true;
  ++bridge.status.hudless_capture_count;
  bridge.status.failure = BridgeFailure::NONE;
  if (bridge.status.hudless_capture_count == 1u) {
    reshade::log::message(
        reshade::log::level::info,
        "Batman DLSS-G: first RGBA16F scene snapshot captured before UI.");
  }
  return true;
}

inline bool BridgeTemporalInputs(
    reshade::api::command_list* commands,
    reshade::api::resource_view depth_source,
    reshade::api::resource motion_source,
    const renodx::utils::dlss::temporal::FrameState& temporal) {
  if (!depth_source.handle || !motion_source.handle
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

  if (!renodx::mods::streamline::TryWaitForD3D11FrameInputWrite()) {
    internal::bridge.status.frame_ready = false;
    return false;
  }
  commands->copy_resource(motion_source, internal::bridge.inputs.pairs[1].host_shared_resource);
  auto& pass = internal::bridge.depth_pass;
  pass.shader_resource_slots.views[0] = depth_source;
  if (!pass.Render(commands)) {
    internal::RecordFailureLocked(BridgeFailure::DEPTH_SHADER);
    reshade::log::message(reshade::log::level::error, "Batman DLSS-G: depth extraction failed.");
    assert(false && "Required Batman depth extraction failed");
    return false;
  }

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
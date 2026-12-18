/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <optional>
#include <span>
#include <stdexcept>
#include <type_traits>

#include <d3d11.h>
#include <wrl/client.h>

#include "../../utils/command_action.hpp"
#include "../../utils/constants.hpp"
#include "../../utils/dlss/capture.hpp"
#include "../../utils/dlss/debug.hpp"
#include "../../utils/state.hpp"
#include "../streamline.hpp"
#include "./frame_generation_d3d11.hpp"

namespace renodx::mods::dlss::unity_frame_capture {

// The D3D11 immediate context owns capture and replay ordering. The native UI
// source remains untouched; coverage is accumulated in a separate texture.
struct Capture {
  reshade::api::device* device = nullptr;
  std::optional<utils::dlss::debug::TaggedResourceProviderHandle> provider;
  reshade::api::command_list* commands = nullptr;
  reshade::api::resource hudless = {};
  reshade::api::resource_view hudless_srv = {};
  reshade::api::resource_view alpha_srv = {};
  reshade::api::format view_format = reshade::api::format::unknown;
  streamline::UIComposition composition;
  Microsoft::WRL::ComPtr<ID3D11Resource> glow_source;
  Microsoft::WRL::ComPtr<ID3D11Resource> ui_target;
  reshade::api::resource_desc desc = {};
  uint64_t frame = 0;
  bool awaiting_copy = false;
  bool starting_ui = false;
  bool active = false;
  bool valid = false;
  bool failed = false;
  const char* invalid_reason = "Waiting for scene capture";
};

static Capture capture;

[[nodiscard]] inline frame_generation::D3D11Capture CopyCapture(frame_generation::D3D11Capture frame) {
  if (capture.failed || !capture.valid) {
    frame.failed = capture.failed;
    frame.waiting_reason = capture.invalid_reason;
  } else if (capture.frame != frame.temporal.frame_index || capture.desc.texture.width != frame.temporal.render_width
             || capture.desc.texture.height != frame.temporal.render_height || !frame.depth.handle || !frame.motion.handle) {
    frame.waiting_reason = "Waiting for matching depth and motion";
  } else {
    frame.commands = capture.commands;
    frame.hudless = capture.hudless_srv;
    frame.coverage = capture.composition.complete ? capture.alpha_srv : reshade::api::resource_view{};
  }
  return frame;
}

inline void InvalidateOverwrite(reshade::api::command_list* commands, reshade::api::resource destination) {
  if (!capture.active || commands != capture.composition.command_list) return;
  const reshade::api::resource ui_target = {reinterpret_cast<uintptr_t>(capture.ui_target.Get())};
  bool matches = destination == ui_target;
  if (!matches) {
    utils::resource::GetLiveResourceInfo(destination, [&](const auto& info) {
      matches = info.clone == ui_target;
    });
  }
  if (matches) {
    capture.valid = false;
    capture.invalid_reason = "UI target overwritten by copy/clear";
  }
}

inline bool OnCopy(reshade::api::command_list* commands, [[maybe_unused]] reshade::api::resource source, reshade::api::resource destination) {
  InvalidateOverwrite(commands, destination);
  return false;
}

inline bool OnCopyRegion(reshade::api::command_list* commands, [[maybe_unused]] reshade::api::resource source,
                         [[maybe_unused]] uint32_t source_subresource,
                         [[maybe_unused]] const reshade::api::subresource_box* source_box,
                         reshade::api::resource destination, [[maybe_unused]] uint32_t destination_subresource,
                         [[maybe_unused]] const reshade::api::subresource_box* destination_box,
                         [[maybe_unused]] reshade::api::filter_mode filter) {
  InvalidateOverwrite(commands, destination);
  return false;
}

inline bool OnClear(reshade::api::command_list* commands, reshade::api::resource_view view,
                    [[maybe_unused]] const float* color, [[maybe_unused]] uint32_t rect_count,
                    [[maybe_unused]] const reshade::api::rect* rects) {
  InvalidateOverwrite(commands, commands->get_device()->get_resource_from_view(view));
  return false;
}

inline auto observe_ui = []<typename Context>(Context& command)
  requires(std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::DrawArguments>
           || std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::DrawIndexedArguments>
           || std::is_same_v<typename Context::ArgumentType, renodx::utils::command_action::IndirectArguments>)
{
  renodx::utils::command_action::CallbackResult<Context> result;
  if (capture.active && !command.IsDispatch()
      && command.cmd_list == capture.commands) {
    result.post_callback = [](Context& draw, const void*) {
      if (!capture.active) return;
      capture.composition.Replay(&draw, {reinterpret_cast<uintptr_t>(capture.ui_target.Get())});
    };
  }
  return result;
};

namespace internal {
inline void ReleaseTargets(Capture* state) {
  if (state->alpha_srv.handle) {
    state->device->destroy_resource_view(state->alpha_srv);
    state->alpha_srv = {};
  }
  state->composition.Destroy();
  if (state->hudless_srv.handle) {
    state->device->destroy_resource_view(state->hudless_srv);
    state->hudless_srv = {};
  }
  if (state->hudless.handle) {
    state->device->destroy_resource(state->hudless);
    state->hudless = {};
  }
}
}  // namespace internal

inline void CaptureGlow(reshade::api::command_list* commands, uint64_t frame) {
  auto& state = capture;
  state.invalid_reason = "Scene capture incomplete";
  if (state.failed || commands->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  if (state.device != nullptr && state.device != commands->get_device()) return;
  if (state.device == nullptr) {
    state.device = commands->get_device();
    state.provider = utils::dlss::debug::RegisterTaggedResourceProvider(state.device, "unity-fg-inputs");
    if (!state.provider) {
      reshade::log::message(reshade::log::level::error, "Unity FG: could not register diagnostic resources.");
    }
  }
  state.active = false;
  state.valid = false;
  state.awaiting_copy = false;
  state.starting_ui = false;
  state.commands = commands;
  auto* device = state.device;
  const auto rtv = utils::state::GetRenderTarget(commands, 0u);
  if (!rtv.handle) return;
  const auto source = device->get_resource_from_view(rtv);
  const auto desc = device->get_resource_desc(source);
  const auto& texture = desc.texture;
  if (desc.type != reshade::api::resource_type::texture_2d || texture.samples != 1u
      || texture.depth_or_layers != 1u || texture.levels != 1u) return;
  // Retain the actual resource identity across Unity's intermediate blits.
  state.glow_source = reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(source.handle));
  const auto view_format = device->get_resource_view_desc(rtv).format;
  if (!state.hudless.handle || state.desc.texture.width != texture.width || state.desc.texture.height != texture.height
      || state.desc.texture.format != texture.format || state.view_format != view_format) {
    internal::ReleaseTargets(&state);
    using namespace reshade::api;
    utils::dlss::capture::CreateSnapshot(device, desc, view_format, &state.hudless, &state.hudless_srv);
    if (!state.composition.Initialize(device, texture.width, texture.height)
        || !device->create_resource_view(state.composition.accumulation, resource_usage::shader_resource,
                                         resource_view_desc(format::r8g8b8a8_unorm), &state.alpha_srv)) {
      internal::ReleaseTargets(&state);
      throw std::runtime_error("Unity FG: could not allocate HUD-less snapshot and UI coverage views.");
    }
    state.desc = desc;
    state.view_format = view_format;
  }
  state.frame = frame;
  state.awaiting_copy = true;
  state.invalid_reason = "waiting for scene copy/UI target";
}

inline void BeforeCopy(reshade::api::command_list* commands, uint64_t frame) {
  auto& state = capture;
  state.starting_ui = false;
  if (state.commands != commands || state.frame != frame) return;
  const auto srv = utils::state::GetBoundResourceView(commands, reshade::api::shader_stage::pixel,
                                                      reshade::api::descriptor_type::shader_resource_view, 0u);
  if (!srv.handle) return;
  const auto source = state.device->get_resource_from_view(srv);
  state.starting_ui = state.awaiting_copy && source.handle == reinterpret_cast<uintptr_t>(state.glow_source.Get());
  if (state.active && source.handle == reinterpret_cast<uintptr_t>(state.ui_target.Get())) {
    // Unity can copy the scene through several full-size temporaries before
    // any UI geometry. Follow those copies; only a copy after observed UI
    // closes the window. Never mistake the first intermediate for UI output.
    state.starting_ui = state.valid && state.composition.target.handle == 0u;
    state.active = false;
  }
}

inline void AfterCopy(reshade::api::command_list* commands) {
  auto& state = capture;
  if (!state.starting_ui || commands != state.commands) return;
  state.starting_ui = false;
  state.awaiting_copy = false;
  state.valid = false;
  state.invalid_reason = "Waiting for a compatible UI target";
  const auto rtv = utils::state::GetRenderTarget(commands, 0u);
  if (!rtv.handle) return;
  const auto target = state.device->get_resource_from_view(rtv);
  const auto desc = state.device->get_resource_desc(target);
  const auto& texture = desc.texture;
  const auto& scene = state.desc.texture;
  using reshade::api::format;
  const bool compatible_format = texture.format == scene.format
                                 || ((texture.format == format::r16g16b16a16_float || texture.format == format::r16g16b16a16_typeless)
                                     && (scene.format == format::r16g16b16a16_float || scene.format == format::r16g16b16a16_typeless));
  if (desc.type != reshade::api::resource_type::texture_2d || texture.width != scene.width || texture.height != scene.height
      || texture.samples != 1u || texture.depth_or_layers != 1u || texture.levels != 1u || !compatible_format) {
    state.invalid_reason = "UI target dimensions/format incompatible";
    return;
  }
  state.ui_target = reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(target.handle));
  // Only the final pre-UI orientation is consumed. Do not copy the glow source twice.
  commands->copy_resource(target, state.hudless);
  state.composition.Begin(commands, state.frame);
  state.valid = true;
  state.active = true;
}

// Unity versions that render UI directly into the post-tonemap target do not
// need Tunic's intervening copy boundary. Both routes initialize identical state.
inline void CaptureScene(reshade::api::command_list* commands, uint64_t frame) {
  try {
    CaptureGlow(commands, frame);
  } catch (const std::runtime_error& error) {
    capture.failed = true;
    capture.invalid_reason = "Scene capture allocation failed";
    reshade::log::message(reshade::log::level::error, error.what());
    assert(false && "Required Unity scene capture failed");
    return;
  }
  if (!capture.awaiting_copy || capture.device != commands->get_device()) return;
  capture.starting_ui = true;
  AfterCopy(commands);
}

inline void Publish(uint64_t frame) {
  auto& state = capture;
  state.awaiting_copy = false;
  state.starting_ui = false;
  state.active = false;
  if (state.valid && state.frame != frame) {
    state.valid = false;
    state.invalid_reason = "Waiting for scene capture";
  }
  if (!state.provider) return;
  const std::array resources = {
      utils::dlss::debug::TaggedResource{
          .tag = utils::dlss::debug::Tag::INPUT_COLOR,
          .resource = state.hudless,
          .frame_index = frame,
          .name = "FG HUD-less scene",
      },
      utils::dlss::debug::TaggedResource{
          .tag = utils::dlss::debug::Tag::UI_COVERAGE,
          .resource = state.composition.accumulation,
          .frame_index = frame,
          .name = "FG UI coverage",
      },
  };
  const size_t count = (state.valid && !state.failed ? (state.composition.complete ? 2u : 1u) : 0u);
  if (!utils::dlss::debug::PublishTaggedResources(*state.provider, std::span(resources).first(count))) {
    reshade::log::message(reshade::log::level::error, "Unity FG: could not publish diagnostic resources.");
    state.provider.reset();
  }
}

inline void Reset(reshade::api::device* device) {
  if (capture.device != device) return;
  if (capture.provider) {
    utils::dlss::debug::UnregisterTaggedResourceProvider(*capture.provider);
  }
  internal::ReleaseTargets(&capture);
  capture = {};
}

inline void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    utils::constants::capture_constant_buffers = true;
    utils::constants::Use(reason);
    utils::resource::Use(reason);
    renodx::utils::command_action::Use(reason);
    renodx::utils::command_action::Register(observe_ui, {
                                                            .command_types = renodx::utils::command_action::COMMAND_TYPE_DIRECT_DRAW
                                                                             | renodx::utils::command_action::COMMAND_TYPE_INDIRECT,
                                                        });
    reshade::register_event<reshade::addon_event::copy_resource>(OnCopy);
    reshade::register_event<reshade::addon_event::copy_texture_region>(OnCopyRegion);
    reshade::register_event<reshade::addon_event::clear_render_target_view>(OnClear);
    reshade::register_event<reshade::addon_event::destroy_device>(Reset);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::destroy_device>(Reset);
    reshade::unregister_event<reshade::addon_event::clear_render_target_view>(OnClear);
    reshade::unregister_event<reshade::addon_event::copy_texture_region>(OnCopyRegion);
    reshade::unregister_event<reshade::addon_event::copy_resource>(OnCopy);
    renodx::utils::command_action::Unregister(observe_ui);
    renodx::utils::command_action::Use(reason);
    Reset(capture.device);
    utils::resource::Use(reason);
    utils::constants::Use(reason);
  }
}

}  // namespace renodx::mods::dlss::unity_frame_capture
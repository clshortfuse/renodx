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
#include "../../utils/dlss/debug.hpp"
#include "../streamline.hpp"
#include "./frame_generation_d3d11.hpp"

namespace renodx::mods::dlss::unity_frame_capture {

// The D3D11 immediate context owns capture and replay ordering. The native UI
// source remains untouched; coverage is accumulated in a separate texture.
struct Capture {
  reshade::api::device* device = nullptr;
  std::optional<utils::dlss::debug::TaggedResourceProviderHandle> provider;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> hudless;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> hudless_srv;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> alpha_srv;
  streamline::UIComposition composition;
  Microsoft::WRL::ComPtr<ID3D11Resource> glow_source;
  Microsoft::WRL::ComPtr<ID3D11Resource> ui_target;
  D3D11_TEXTURE2D_DESC desc = {};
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
  } else if (capture.frame != frame.temporal.frame_index || capture.desc.Width != frame.temporal.render_width
             || capture.desc.Height != frame.temporal.render_height || !frame.depth.handle || !frame.motion.handle) {
    frame.waiting_reason = "Waiting for matching depth and motion";
  } else {
    frame.commands = capture.composition.command_list;
    frame.hudless = {reinterpret_cast<uintptr_t>(capture.hudless_srv.Get())};
    frame.coverage = {reinterpret_cast<uintptr_t>(capture.alpha_srv.Get())};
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
      && command.cmd_list->get_native() == reinterpret_cast<uintptr_t>(capture.context.Get())) {
    result.post_callback = [](Context& draw, const void*) {
      if (!capture.active) return;
      capture.composition.Replay(&draw, {reinterpret_cast<uintptr_t>(capture.ui_target.Get())});
      if (!capture.composition.complete) {
        capture.valid = false;
        capture.invalid_reason = "Unsupported UI draw state";
      }
    };
  }
  return result;
};

inline void CaptureGlow(reshade::api::command_list* commands, uint64_t frame) {
  auto& state = capture;
  if (state.failed || commands->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  if (state.device != nullptr && state.device != commands->get_device()) return;
  if (state.device == nullptr) {
    state.device = commands->get_device();
    state.provider = utils::dlss::debug::RegisterTaggedResourceProvider(state.device, "unity-fg-inputs");
    if (!state.provider) {
      reshade::log::message(reshade::log::level::error, "Unity FG: could not register diagnostic resources.");
    }
  }
  state.invalid_reason = "Scene capture incomplete";
  state.active = false;
  state.valid = false;
  state.awaiting_copy = false;
  state.starting_ui = false;
  state.context = reinterpret_cast<ID3D11DeviceContext*>(commands->get_native());
  Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv;
  state.context->OMGetRenderTargets(1, &rtv, nullptr);
  if (rtv == nullptr) return;
  rtv->GetResource(state.glow_source.ReleaseAndGetAddressOf());
  Microsoft::WRL::ComPtr<ID3D11Texture2D> source;
  if (FAILED(state.glow_source.As(&source))) return;
  D3D11_TEXTURE2D_DESC desc;
  source->GetDesc(&desc);
  if (desc.SampleDesc.Count != 1 || desc.ArraySize != 1 || desc.MipLevels != 1) return;
  if (state.hudless == nullptr || state.desc.Width != desc.Width || state.desc.Height != desc.Height || state.desc.Format != desc.Format) {
    state.hudless.Reset();
    state.hudless_srv.Reset();
    state.alpha_srv.Reset();
    state.composition.Destroy();
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    state.context->GetDevice(&device);
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    desc.CPUAccessFlags = 0;
    desc.MiscFlags = 0;
    D3D11_RENDER_TARGET_VIEW_DESC source_view;
    rtv->GetDesc(&source_view);
    const D3D11_SHADER_RESOURCE_VIEW_DESC srv_desc = {
        .Format = source_view.Format,
        .ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D,
        .Texture2D = {.MostDetailedMip = 0, .MipLevels = 1},
    };
    if (FAILED(device->CreateTexture2D(&desc, nullptr, &state.hudless))
        || FAILED(device->CreateShaderResourceView(state.hudless.Get(), &srv_desc, &state.hudless_srv))) {
      throw std::runtime_error("Unity FG: could not allocate HUD-less capture resources.");
    }
    if (!state.composition.Initialize(state.device, desc.Width, desc.Height)) {
      throw std::runtime_error("Unity FG: shared UI composition initialization failed.");
    }
    auto* accumulation = reinterpret_cast<ID3D11Texture2D*>(static_cast<uintptr_t>(state.composition.accumulation.handle));
    if (FAILED(device->CreateShaderResourceView(accumulation, nullptr, &state.alpha_srv))) {
      throw std::runtime_error("Unity FG: shared UI coverage transport view creation failed.");
    }
    state.desc = desc;
  }
  state.frame = frame;
  state.awaiting_copy = true;
  state.invalid_reason = "waiting for scene copy/UI target";
}

inline void BeforeCopy(reshade::api::command_list* commands, uint64_t frame) {
  auto& state = capture;
  state.starting_ui = false;
  if (state.context == nullptr || state.frame != frame
      || commands->get_native() != reinterpret_cast<uintptr_t>(state.context.Get())) return;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
  state.context->PSGetShaderResources(0, 1, &srv);
  Microsoft::WRL::ComPtr<ID3D11Resource> source;
  if (srv != nullptr) {
    srv->GetResource(&source);
  }
  state.starting_ui = state.awaiting_copy && source.Get() == state.glow_source.Get();
  if (state.active && source.Get() == state.ui_target.Get()) {
    // Unity can copy the scene through several full-size temporaries before
    // any UI geometry. Follow those copies; only a copy after observed UI
    // closes the window. Never mistake the first intermediate for UI output.
    state.starting_ui = state.valid && state.composition.target.handle == 0u;
    state.active = false;
  }
}

namespace internal {
inline void BeginUI(reshade::api::command_list* commands) {
  auto& state = capture;
  state.awaiting_copy = false;
  state.context->CopyResource(state.hudless.Get(), state.ui_target.Get());
  state.composition.Begin(commands, state.frame);
  state.valid = true;
  state.active = true;
  state.invalid_reason = "valid";
}
}  // namespace internal

// Some Unity games draw UI into the scene target without an intervening copy.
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
  capture.ui_target = capture.glow_source;
  internal::BeginUI(commands);
}

inline void AfterCopy(reshade::api::command_list* commands) {
  auto& state = capture;
  if (!state.starting_ui
      || commands->get_native() != reinterpret_cast<uintptr_t>(state.context.Get())) return;
  state.starting_ui = false;
  state.awaiting_copy = false;
  state.valid = false;
  state.invalid_reason = "Waiting for a compatible UI target";
  Microsoft::WRL::ComPtr<ID3D11RenderTargetView> rtv;
  state.context->OMGetRenderTargets(1, &rtv, nullptr);
  if (rtv == nullptr) return;
  rtv->GetResource(state.ui_target.ReleaseAndGetAddressOf());
  Microsoft::WRL::ComPtr<ID3D11Texture2D> target;
  if (FAILED(state.ui_target.As(&target))) return;
  D3D11_TEXTURE2D_DESC target_desc;
  target->GetDesc(&target_desc);
  const bool compatible_format = target_desc.Format == state.desc.Format
                                 || ((target_desc.Format == DXGI_FORMAT_R16G16B16A16_FLOAT || target_desc.Format == DXGI_FORMAT_R16G16B16A16_TYPELESS)
                                     && (state.desc.Format == DXGI_FORMAT_R16G16B16A16_FLOAT || state.desc.Format == DXGI_FORMAT_R16G16B16A16_TYPELESS));
  if (target_desc.Width != state.desc.Width || target_desc.Height != state.desc.Height
      || target_desc.SampleDesc.Count != 1 || target_desc.ArraySize != 1 || target_desc.MipLevels != 1
      || !compatible_format) {
    state.invalid_reason = "UI target dimensions/format incompatible";
    return;
  }
  internal::BeginUI(commands);
}

inline void Publish(uint64_t frame) {
  auto& state = capture;
  state.awaiting_copy = false;
  state.starting_ui = false;
  state.active = false;
  state.valid = state.valid && state.frame == frame;
  if (!state.provider) return;
  const std::array resources = {
      utils::dlss::debug::TaggedResource{
          .tag = utils::dlss::debug::Tag::INPUT_COLOR,
          .resource = {reinterpret_cast<uintptr_t>(state.hudless.Get())},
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
  capture.composition.Destroy();
  capture = {};
}

inline void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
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
  }
}

}  // namespace renodx::mods::dlss::unity_frame_capture
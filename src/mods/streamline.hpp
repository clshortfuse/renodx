/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include <d3d11_1.h>
#include <wrl/client.h>

#pragma push_macro("__ALL_CUSTOM_SHADERS")
#undef __ALL_CUSTOM_SHADERS
#include <renodx/mods/streamline/embed/shaders.h>
#pragma pop_macro("__ALL_CUSTOM_SHADERS")

#include "../utils/command_action.hpp"
#include "../utils/cross_addon.hpp"
#include "../utils/data.hpp"
#include "../utils/dlss/streamline.hpp"
#include "../utils/dlss/streamline_buffer_types.hpp"
#include "../utils/dlss/streamline_v2.hpp"
#include "../utils/pipeline.hpp"
#include "../utils/render.hpp"
#include "../utils/resource.hpp"
#include "../utils/state.hpp"
#include "./streamline/shared.h"
#include "./swapchain_v2.hpp"
#include "../utils/device_proxy.hpp"
#include "../utils/dlss/compatible_presentation.hpp"
#include "../utils/dlss/frame_generation.hpp"
#include "../utils/dlss/temporal.hpp"
#include "../utils/gpu_fence.hpp"
#include "../utils/log.hpp"

namespace renodx::mods::streamline {

using Constants = ShaderConstants;

static constexpr float COLOR_SPACE_NONE = -1.f;
static constexpr float COLOR_SPACE_BT709 = 0.f;
static constexpr float COLOR_SPACE_BT2020 = 1.f;

static constexpr float GAMMA_CORRECTION_NONE = 0.f;
static constexpr float GAMMA_CORRECTION_GAMMA_2_2 = 1.f;
static constexpr float GAMMA_CORRECTION_GAMMA_2_4 = 2.f;

static constexpr float ENCODING_NONE = 0.f;
static constexpr float ENCODING_SRGB = 1.f;
static constexpr float ENCODING_GAMMA_2_2 = 2.f;
static constexpr float ENCODING_PQ = 4.f;

static constexpr float SWAP_CHAIN_OUTPUT_PRESET_SDR = 0.f;
static constexpr float SWAP_CHAIN_OUTPUT_PRESET_HDR10 = 1.f;

struct HudlessConfig {
  float gamma_correction = GAMMA_CORRECTION_NONE;
  std::optional<float> source_encoding;
  float swap_chain_gamma_correction = GAMMA_CORRECTION_NONE;
  float swap_chain_clamp_color_space = COLOR_SPACE_NONE;
};

/// Requires initialized output settings with positive graphics white.
inline Constants MakeHudlessConstants(const auto& injection, const HudlessConfig& config) {
  assert(injection.graphics_white_nits > 0.f);
  // An omitted encoding follows IntermediatePass; explicit zero is linear.
  const float encoding = config.source_encoding.value_or(config.gamma_correction + 1.f);
  return {
      .peak_white_nits = injection.peak_white_nits,
      .diffuse_white_nits = injection.diffuse_white_nits,
      .graphics_white_nits = injection.graphics_white_nits,
      .gamma_correction = config.gamma_correction,
      .intermediate_scaling = injection.diffuse_white_nits / injection.graphics_white_nits,
      .intermediate_encoding = encoding,
      .intermediate_color_space = COLOR_SPACE_BT709,
      .swap_chain_decoding = encoding,
      .swap_chain_decoding_color_space = COLOR_SPACE_BT709,
      .swap_chain_scaling_nits = injection.graphics_white_nits,
      .swap_chain_clamp_nits = injection.peak_white_nits,
      .swap_chain_clamp_color_space = config.swap_chain_clamp_color_space,
      .swap_chain_encoding = ENCODING_PQ,
      .swap_chain_encoding_color_space = COLOR_SPACE_BT2020,
      .swap_chain_output_preset = injection.swap_chain_output_preset,
      .swap_chain_gamma_correction = config.swap_chain_gamma_correction,
  };
}

struct Features {
  reshade::api::device_api source_api = reshade::api::device_api::d3d12;
  bool frame_generation = false;
  bool neural_rendering = false;
};

// Declare supported features before module attachment; per-frame options select
// which features run. The game's independent output configuration is untouched.
inline void ConfigureFeatures(const Features& features) {
  if (!features.frame_generation && !features.neural_rendering) return;
  if (features.source_api != reshade::api::device_api::d3d9
      && features.source_api != reshade::api::device_api::d3d11
      && features.source_api != reshade::api::device_api::d3d12) {
    utils::log::e("Streamline: unsupported source API for D3D12 feature configuration: ", features.source_api);
    return;
  }
  if (features.frame_generation && features.source_api == reshade::api::device_api::d3d11) {
    utils::state::use_snapshot = true;
  }
  swapchain::v2::RequireOutputDevice(features.source_api, reshade::api::device_api::d3d12, features.frame_generation);
}

// The producer owns the tagged resources until the matching SDK input retirement.
enum class HudlessMode : std::uint8_t {
  OFF,
  PQ_REPLACEMENT,
  BLOCK_TAG,
};

using GetHudlessModeCallback = HudlessMode (*)();
using IsHudlessActiveCallback = bool (*)();
using GetConstantsCallback = Constants (*)();

struct HudlessPolicy {
  GetHudlessModeCallback get_mode = nullptr;
  IsHudlessActiveCallback is_active = nullptr;
  GetConstantsCallback get_constants = nullptr;
};

struct FrameInput {
  reshade::api::device* device = nullptr;
  utils::dlss::temporal::FrameState temporal;
  utils::dlss::frame_generation::Options options;
  reshade::api::resource depth = {};
  reshade::api::resource motion_vectors = {};
  reshade::api::resource ui_alpha = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::general;
  bool ready = false;
  std::string_view waiting_reason = "Waiting for scene inputs";
  bool failed = false;
  // Required for a ready frame; zero is a valid handoff identity.
  std::optional<uint64_t> capture_frame_index;
};

enum class FrameGenerationState : uint8_t { OFF, PAUSED, READY, FAILED, ACTIVE };

struct FrameGenerationStatus {
  FrameGenerationState state = FrameGenerationState::OFF;
  std::string reason;
  uint64_t frame_index = 0u;

  [[nodiscard]] bool IsReady() const {
    return state == FrameGenerationState::READY || state == FrameGenerationState::ACTIVE;
  }
};

struct FrameGenerationConfig {
  bool enabled = false;
  utils::dlss::frame_generation::HostConfig host;
  FrameInput (*get_frame)() = nullptr;
  void (*on_frame_submitted)(bool attempted, bool succeeded, bool inputs_retained) = nullptr;
  void (*on_frame_completed)(const utils::dlss::frame_generation::InputCompletion&) = nullptr;
};

struct HudlessInput {
  reshade::api::device* device = nullptr;
  reshade::api::resource resource = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::general;
  // D3D11 intermediates only. Omit for already output-encoded textures.
  std::optional<Constants> output_conversion;
  bool opaque_alpha = false;
  reshade::api::command_list* producer_commands = nullptr;
};

using HudlessSourceCallback = HudlessInput (*)();

struct UIReplayBlend {
  enum class Mode { SKIP, REPLACE, SOURCE_OVER };

  uint32_t write_mask = 0u;
  bool enabled = false;
  bool add = false;
  bool source_one = false;
  bool source_alpha = false;
  bool inverse_source_alpha_destination = false;

  [[nodiscard]] constexpr Mode Classify() const {
    if ((write_mask & 7u) != 7u) return Mode::SKIP;
    if (!enabled) return Mode::REPLACE;
    if (add && (source_one || source_alpha) && inverse_source_alpha_destination) return Mode::SOURCE_OVER;
    return Mode::SKIP;
  }
};

struct UIComposition {
  reshade::api::device* device = nullptr;
  reshade::api::resource accumulation = {};
  reshade::api::resource_view rtv = {};
  reshade::api::pipeline coverage_blend = {};
  utils::render::RenderPass extract_pass;
  reshade::api::device* extract_device = nullptr;
  reshade::api::resource extract_source = {};
  reshade::api::resource extract_destination = {};
  reshade::api::command_list* command_list = nullptr;
  reshade::api::resource target = {};
  uint64_t frame_index = UINT64_MAX;
  UINT om_uav_count = D3D11_PS_CS_UAV_REGISTER_COUNT;
  bool active = false;
  bool complete = false;

  // Call only after the transport has retired GPU readers, also on resize.
  void Destroy() {
    if (extract_device != nullptr) {
      extract_pass.DestroyAll(extract_device);
    }
    if (device != nullptr) {
      if (coverage_blend.handle != 0u) {
        device->destroy_pipeline(coverage_blend);
      }
      if (rtv.handle != 0u) {
        utils::resource::OnDestroyResourceView(device, rtv);
        device->destroy_resource_view(rtv);
      }
      if (accumulation.handle != 0u) {
        utils::resource::OnDestroyResource(device, accumulation);
        device->destroy_resource(accumulation);
      }
    }
    *this = {};
  }

  [[nodiscard]] bool Initialize(reshade::api::device* source_device, uint32_t width, uint32_t height) {
    assert(device == nullptr && source_device != nullptr && width != 0u && height != 0u);
    device = source_device;
    const auto api = device->get_api();
    if (api != reshade::api::device_api::d3d11) {
      utils::log::e("Streamline UI composition: unsupported capture backend ", static_cast<uint32_t>(api));
      Destroy();
      return false;
    }
    auto* native = reinterpret_cast<ID3D11Device*>(static_cast<uintptr_t>(device->get_native()));
    if (native->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1) {
      om_uav_count = D3D11_1_UAV_SLOT_COUNT;
    }
    constexpr auto format = reshade::api::format::r8g8b8a8_unorm;
    if (!device->create_resource(
            reshade::api::resource_desc(width, height, 1u, 1u, format, 1u,
                reshade::api::memory_heap::gpu_only,
                reshade::api::resource_usage::render_target | reshade::api::resource_usage::shader_resource
                    | reshade::api::resource_usage::copy_source),
            nullptr, reshade::api::resource_usage::general, &accumulation)) {
      utils::log::e("Streamline UI composition: coverage target creation failed");
      assert(false && "Required UI coverage target creation failed");
      Destroy();
      return false;
    }
    // Addon API allocations do not produce ReShade init events.
    utils::resource::OnInitResource(device, device->get_resource_desc(accumulation), nullptr,
        reshade::api::resource_usage::general, accumulation);
    if (!device->create_resource_view(accumulation, reshade::api::resource_usage::render_target,
            reshade::api::resource_view_desc(format), &rtv)) {
      utils::log::e("Streamline UI composition: coverage RTV creation failed");
      assert(false && "Required UI coverage RTV creation failed");
      Destroy();
      return false;
    }
    utils::resource::OnInitResourceView(device, accumulation, reshade::api::resource_usage::render_target,
        device->get_resource_view_desc(rtv), rtv);
    reshade::api::blend_desc blend = {
        .blend_enable = {true},
        .source_alpha_blend_factor = {reshade::api::blend_factor::one},
        .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
        .render_target_write_mask = {8u},
    };
    const reshade::api::pipeline_subobject subobject = {
        .type = reshade::api::pipeline_subobject_type::blend_state,
        .count = 1u,
        .data = &blend,
    };
    if (!device->create_pipeline({}, 1u, &subobject, &coverage_blend)) {
      utils::log::e("Streamline UI composition: coverage blend creation failed");
      assert(false && "Required UI coverage blend creation failed");
      Destroy();
      return false;
    }
    return true;
  }

  void Begin(reshade::api::command_list* cmd_list, uint64_t identity) {
    assert(device == cmd_list->get_device() && rtv.handle != 0u);
    const float clear[4] = {};
    cmd_list->clear_render_target_view(rtv, clear);
    command_list = cmd_list;
    target = {};
    frame_index = identity;
    active = true;
    complete = true;
  }

  void InvalidateOverwrite(reshade::api::command_list* cmd_list, reshade::api::resource destination) {
    if (!active || command_list != cmd_list || target.handle == 0u) return;
    bool matches = target == destination;
    utils::resource::GetLiveResourceInfo(destination, [&](const auto& info) {
      matches |= info.clone == target;
    });
    if (matches) {
      complete = false;
    }
  }

  // Both textures belong to cmd_list's device. On a separate output device,
  // the caller owns import, synchronization, and a non-predicated command list.
  [[nodiscard]] bool ExtractAlpha(reshade::api::command_list* cmd_list,
                                  reshade::api::resource source,
                                  reshade::api::resource destination) {
    active = false;
    auto* output_device = cmd_list->get_device();
    const bool uses_predication = output_device->get_api() == reshade::api::device_api::d3d11;
    assert(uses_predication || output_device->get_api() == reshade::api::device_api::d3d12);
    if (extract_device != output_device || extract_source != source || extract_destination != destination) {
      if (extract_device != nullptr) {
        extract_pass.DestroyAll(extract_device);
      }
      extract_device = output_device;
      extract_source = source;
      extract_destination = destination;
      extract_pass.shader_resource_slots.resources = {source};
      extract_pass.unordered_access_slots.resources = {destination};
      extract_pass.pipeline_subobjects.compute_shader = __streamline_ui_alpha_extract;
      const auto output_desc = output_device->get_resource_desc(destination);
      extract_pass.dispatch_group_counts = {
        (output_desc.texture.width + 7u) / 8u,
        (output_desc.texture.height + 7u) / 8u,
        1u,
      };
    }
    Microsoft::WRL::ComPtr<ID3D11Predicate> predicate;
    BOOL predicate_value = FALSE;
    ID3D11DeviceContext* context = nullptr;
    if (uses_predication) {
      context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(cmd_list->get_native()));
      context->GetPredication(&predicate, &predicate_value);
      context->SetPredication(nullptr, FALSE);
    }
    const bool rendered = extract_pass.Render(cmd_list);
    if (context != nullptr) {
      context->SetPredication(predicate.Get(), predicate_value);
    }
    if (!rendered) {
      complete = false;
      utils::log::e("Streamline UI composition: alpha extraction failed");
      assert(false && "Required UI alpha extraction failed");
      return false;
    }
    return complete;
  }

  template <typename Context>
  void Replay(Context* command) {
    Replay(command, {});
  }

  template <typename Context>
  void Replay(Context* command, reshade::api::resource ui_target) {
    if (!active || command->cmd_list != command_list || command->IsDispatch()) return;
    if (ui_target.handle == 0u && !utils::swapchain::HasBackBufferRenderTarget(command_list)) return;
    using Microsoft::WRL::ComPtr;
    ComPtr<ID3D11RenderTargetView> original_rtv;
    ComPtr<ID3D11DepthStencilView> original_dsv;
    ComPtr<ID3D11BlendState> original_blend;
    D3D11_BLEND_DESC blend = {};
    std::array<float, 4> blend_factor = {};
    UINT sample_mask = UINT_MAX;
    bool safe = true;
    reshade::api::resource current_target = {};
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(command_list->get_native()));
    std::array<ID3D11RenderTargetView*, 8> targets = {};
    context->OMGetRenderTargets(static_cast<UINT>(targets.size()), targets.data(), &original_dsv);
    original_rtv.Attach(targets[0]);
    if (original_rtv != nullptr) {
      current_target = device->get_resource_from_view({reinterpret_cast<uintptr_t>(original_rtv.Get())});
    }
    bool matches_ui_target = ui_target.handle == 0u || current_target == ui_target;
    for (size_t index = 1u; index < targets.size(); ++index) {
      if (targets[index] != nullptr) {
        safe = false;
        if (!matches_ui_target) {
          matches_ui_target = device->get_resource_from_view({reinterpret_cast<uintptr_t>(targets[index])}) == ui_target;
        }
        targets[index]->Release();
      }
    }
    if (!matches_ui_target) return;
    if (!safe || original_rtv == nullptr) return;
    context->OMGetBlendState(&original_blend, blend_factor.data(), &sample_mask);
    if (original_blend != nullptr) {
      original_blend->GetDesc(&blend);
    } else {
      blend.RenderTarget[0] = {FALSE, D3D11_BLEND_ONE, D3D11_BLEND_ZERO,
          D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO,
          D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL};
    }
    std::array<ID3D11UnorderedAccessView*, D3D11_1_UAV_SLOT_COUNT> uavs;
    context->OMGetRenderTargetsAndUnorderedAccessViews(0u, nullptr, nullptr, 0u, om_uav_count, uavs.data());
    for (auto* uav : std::span(uavs).first(om_uav_count)) {
      if (uav != nullptr) {
        safe = false;
        uav->Release();
      }
    }
    std::array<ID3D11Buffer*, 4> stream_outputs = {};
    context->SOGetTargets(4u, stream_outputs.data());
    for (auto* buffer : stream_outputs) {
      if (buffer != nullptr) {
        safe = false;
        buffer->Release();
      }
    }
    if (original_dsv != nullptr) {
      ComPtr<ID3D11DepthStencilState> depth_state;
      context->OMGetDepthStencilState(&depth_state, nullptr);
      if (depth_state != nullptr) {
        D3D11_DEPTH_STENCIL_DESC depth;
        depth_state->GetDesc(&depth);
        safe &= depth.DepthEnable == FALSE || depth.DepthWriteMask == D3D11_DEPTH_WRITE_MASK_ZERO;
        if (depth.StencilEnable != FALSE && depth.StencilWriteMask != 0u) {
          for (const auto& face : {depth.FrontFace, depth.BackFace}) {
            safe &= face.StencilFailOp == D3D11_STENCIL_OP_KEEP
                 && face.StencilDepthFailOp == D3D11_STENCIL_OP_KEEP
                 // ALWAYS/REPLACE writes the same reference again and cannot
                 // change replay acceptance. Other stencil mutations are unsafe.
                 && (face.StencilPassOp == D3D11_STENCIL_OP_KEEP
                   || (face.StencilFunc == D3D11_COMPARISON_ALWAYS
                     && face.StencilPassOp == D3D11_STENCIL_OP_REPLACE));
          }
        }
      } else {
        safe = false;
      }
    }
    if (target.handle != 0u && target != current_target) {
      complete = false;
    }
    target = current_target;
    const auto target_desc = device->get_resource_desc(target);
    const auto coverage_desc = device->get_resource_desc(accumulation);
    safe &= target_desc.texture.width == coverage_desc.texture.width
         && target_desc.texture.height == coverage_desc.texture.height
         && target_desc.texture.samples == 1u && target_desc.texture.depth_or_layers == 1u;
    const auto& original = blend.RenderTarget[0];
    const UIReplayBlend color = {
        .write_mask = original.RenderTargetWriteMask,
        .enabled = original.BlendEnable != FALSE,
        .add = original.BlendOp == D3D11_BLEND_OP_ADD,
        .source_one = original.SrcBlend == D3D11_BLEND_ONE,
        .source_alpha = original.SrcBlend == D3D11_BLEND_SRC_ALPHA,
        .inverse_source_alpha_destination = original.DestBlend == D3D11_BLEND_INV_SRC_ALPHA,
    };
    if (!safe || blend.AlphaToCoverageEnable != FALSE || color.Classify() != UIReplayBlend::Mode::SOURCE_OVER) return;
    command_list->bind_pipeline(reshade::api::pipeline_stage::output_merger, coverage_blend);
    const auto state = reshade::api::dynamic_state::sample_mask;
    command_list->bind_pipeline_states(1u, &state, &sample_mask);
    command_list->bind_render_targets_and_depth_stencil(1u, &rtv, {reinterpret_cast<uintptr_t>(original_dsv.Get())});
    const auto& args = command->arguments;
    if constexpr (std::is_same_v<typename Context::ArgumentType, utils::command_action::DrawArguments>) {
      command_list->draw(args.vertex_count, args.instance_count, args.first_vertex, args.first_instance);
    } else if constexpr (std::is_same_v<typename Context::ArgumentType, utils::command_action::DrawIndexedArguments>) {
      command_list->draw_indexed(args.index_count, args.instance_count, args.first_index, args.vertex_offset, args.first_instance);
    } else {
      command_list->draw_or_dispatch_indirect(args.command, args.buffer, args.offset, args.draw_count, args.stride);
    }
    // Tracked RTVs may name originals while native bindings use float clones.
    // Replay changes only OM state; restore those exact native bindings.
    auto* restored_rtv = original_rtv.Get();
    context->OMSetRenderTargets(1u, &restored_rtv, original_dsv.Get());
    context->OMSetBlendState(original_blend.Get(), blend_factor.data(), sample_mask);
  }
};

struct Config {
  FrameGenerationConfig frame_generation;
};

namespace internal {
static FrameGenerationConfig frame_generation_config;
static HudlessSourceCallback hudless_source_callback = nullptr;
struct ProvidedFrame {
  std::shared_mutex mutex;
  utils::dlss::frame_generation::Options options;
  FrameGenerationStatus status;
  HudlessInput hudless;
  std::optional<uint64_t> last_submitted_index;
  bool submitted = false;
};
static ProvidedFrame provided_frame;

struct HudlessTransfer {
  utils::device_proxy::ProxySharedResourcePair pair;
  reshade::api::resource_desc desc;
  reshade::api::command_queue* queue = nullptr;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> context11;
  std::unique_ptr<utils::gpu_fence::Fence> host_fence;
  std::unique_ptr<utils::gpu_fence::Fence> consumer_fence;
  uint64_t consumer_value = utils::gpu_fence::NO_SIGNAL;
  std::optional<uint32_t> tagged_frame;
  reshade::api::resource encoded = {};
  reshade::api::resource_view encoded_rtv = {};
  reshade::api::resource_view source_srv = {};
  reshade::api::pipeline_layout layout = {};
  reshade::api::descriptor_table source_table = {};
  reshade::api::pipeline pipeline = {};
  bool conversion_pending = false;
  bool failed = false;

  bool TryWaitForD3D11Write() {
    if (failed || tagged_frame) return false;
    if (consumer_value == utils::gpu_fence::NO_SIGNAL) return true;
    if (!utils::gpu_fence::QueueWait(context11.Get(), consumer_fence.get(), consumer_value)) {
      utils::log::e("Streamline: could not order D3D11 frame input reuse on the producer context");
      failed = true;
      return false;
    }
    consumer_value = utils::gpu_fence::NO_SIGNAL;
    return true;
  }

  bool TryWaitForRelease() {
    if (tagged_frame) {
      utils::log::e("Streamline: cannot release shared frame inputs without matching SDK completion");
      failed = true;
      return false;
    }
    if (queue) {
      queue->wait_idle();
    }
    return true;
  }
};
static HudlessTransfer hudless_transfer;

// Caller holds provided_frame.mutex. The output queue waits on both the
// producer copy and the SDK completion before these endpoints are released.
static void ResetHudlessTransfer() {
  auto& transfer = hudless_transfer;
  if (!transfer.TryWaitForRelease()) return;
  if (transfer.encoded.handle) {
    auto* device = transfer.pair.proxy_device;
    if (transfer.pipeline.handle) {
      device->destroy_pipeline(transfer.pipeline);
    }
    if (transfer.source_table.handle) {
      device->free_descriptor_table(transfer.source_table);
    }
    if (transfer.layout.handle) {
      device->destroy_pipeline_layout(transfer.layout);
    }
    if (transfer.source_srv.handle) {
      device->destroy_resource_view(transfer.source_srv);
    }
    if (transfer.encoded_rtv.handle) {
      device->destroy_resource_view(transfer.encoded_rtv);
    }
    utils::resource::OnDestroyResource(device, transfer.encoded);
    device->destroy_resource(transfer.encoded);
  }
  if (transfer.pair.host_shared_resource.handle || transfer.pair.proxy_shared_resource.handle) {
    utils::device_proxy::ReleaseProxySharedResourcePair(&transfer.pair);
  }
  transfer = {};
}

static void OnResolveHudlessSource(reshade::api::command_queue* queue, reshade::api::swapchain*, reshade::api::resource) {
  auto source = hudless_source_callback();
  std::unique_lock lock(provided_frame.mutex);
  provided_frame.hudless = {};
  auto& transfer = hudless_transfer;
  if (!source.resource.handle || transfer.failed || transfer.tagged_frame) return;
  if (source.device != queue->get_device()) {
    if (!source.device || source.device->get_api() != reshade::api::device_api::d3d11
        || queue->get_device()->get_api() != reshade::api::device_api::d3d12) return;
    auto desc = source.device->get_resource_desc(source.resource);
    if (desc.type != reshade::api::resource_type::texture_2d || desc.texture.samples != 1u
        || desc.texture.levels != 1u || desc.texture.depth_or_layers != 1u) return;
    desc.texture.format = reshade::api::format_to_default_typed(desc.texture.format, 0);
    if (transfer.queue != queue || transfer.pair.host_device != source.device
        || transfer.desc.texture.width != desc.texture.width || transfer.desc.texture.height != desc.texture.height
        || transfer.desc.texture.format != desc.texture.format) {
      ResetHudlessTransfer();
      desc.heap = reshade::api::memory_heap::gpu_only;
      desc.flags = reshade::api::resource_flags::none;
      desc.usage = reshade::api::resource_usage::shader_resource | reshade::api::resource_usage::copy_dest;
      if (!utils::device_proxy::AccessProxySharedResourcePair(source.device, desc, reshade::api::resource_usage::general,
                                                             &transfer.pair, [](const auto&) {})) {
        utils::log::e("Streamline: could not open the HUD-less shared texture");
        transfer.failed = true;
        return;
      }
      transfer.queue = queue;
      transfer.desc = desc;
      reinterpret_cast<ID3D11Device*>(static_cast<uintptr_t>(source.device->get_native()))->GetImmediateContext(&transfer.context11);
      try {
        transfer.host_fence = std::make_unique<utils::gpu_fence::Fence>(source.device);
        transfer.consumer_fence = std::make_unique<utils::gpu_fence::Fence>(queue->get_device());
      } catch (const std::runtime_error& error) {
        utils::log::e("Streamline: could not create HUD-less transfer fences: ", error.what());
        transfer.failed = true;
        return;
      }
    }
    // The proxy flushed the previous resolve before composition. Even an untagged
    // frame read the shared texture; signal here, never ahead of that flush.
    if (transfer.conversion_pending) {
      transfer.consumer_value = utils::gpu_fence::QueueSignal(queue, transfer.consumer_fence.get());
      if (transfer.consumer_value == utils::gpu_fence::NO_SIGNAL) {
        utils::log::e("Streamline: could not signal HUD-less conversion completion");
        transfer.failed = true;
        assert(false && "HUD-less conversion signal failed");
        return;
      }
      transfer.conversion_pending = false;
    }
    if (!transfer.TryWaitForD3D11Write()) return;
    if (source.producer_commands != nullptr) {
      if (source.producer_commands->get_device() != source.device
          || reinterpret_cast<ID3D11DeviceContext*>(source.producer_commands->get_native())->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) {
        utils::log::e("Streamline: HUD-less copy requires the producer's immediate command list");
        transfer.failed = true;
        return;
      }
      source.producer_commands->copy_resource(source.resource, transfer.pair.host_shared_resource);
    } else {
      // Legacy providers only supply the device and resource.
      transfer.context11->CopyResource(reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(transfer.pair.host_shared_resource.handle)),
                                       reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(source.resource.handle)));
    }
    const auto copied = utils::gpu_fence::QueueSignal(transfer.context11.Get(), transfer.host_fence.get());
    transfer.context11->Flush();
    if (copied == utils::gpu_fence::NO_SIGNAL || !utils::gpu_fence::QueueWait(queue, transfer.host_fence.get(), copied)) {
      utils::log::e("Streamline: could not synchronize the HUD-less copy");
      transfer.failed = true;
      return;
    }
    auto* device = transfer.pair.proxy_device;
    const auto shared = transfer.pair.proxy_shared_resource;
    if (!source.output_conversion) {
      provided_frame.hudless = {.device = device, .resource = shared};
      return;
    }

    using namespace reshade::api;
    constexpr auto target_format = format::r10g10b10a2_unorm;
    constexpr uint32_t constant_count = 17u;
    static_assert(sizeof(Constants) == (constant_count - 1u) * sizeof(float));
    if (!transfer.encoded.handle) {
      auto target = transfer.desc;
      target.texture.format = target_format;
      target.usage = resource_usage::render_target | resource_usage::shader_resource;
      if (!device->create_resource(target, nullptr, resource_usage::shader_resource, &transfer.encoded)) {
        utils::log::e("Streamline: could not allocate HUD-less RGB10A2 output");
        transfer.failed = true;
        assert(false && "HUD-less output allocation failed");
        return;
      }
      utils::resource::UpsertResourceInfo(transfer.encoded, [&](utils::resource::ResourceInfo* info, bool) {
        *info = {.device = device, .desc = target, .resource = transfer.encoded,
                 .destroyed = false, .initial_state = resource_usage::shader_resource};
      });
      const descriptor_range texture = {.count = 1u, .type = descriptor_type::texture_shader_resource_view};
      const std::array params = {
          pipeline_layout_param(1u, &texture),
          pipeline_layout_param(constant_range{.dx_register_index = 13u, .dx_register_space = 50u, .count = constant_count})};
      if (!device->create_resource_view(shared, resource_usage::shader_resource,
                                        resource_view_desc(desc.texture.format), &transfer.source_srv)
          || !device->create_resource_view(transfer.encoded, resource_usage::render_target,
                                           resource_view_desc(target_format), &transfer.encoded_rtv)
          || !device->create_pipeline_layout(static_cast<uint32_t>(params.size()), params.data(), &transfer.layout)
          || !device->allocate_descriptor_table(transfer.layout, 0u, &transfer.source_table)) {
        utils::log::e("Streamline: could not create HUD-less output bindings");
        transfer.failed = true;
        assert(false && "HUD-less binding setup failed");
        return;
      }
      // The table stays immutable until the shared pair retires. Only root constants vary.
      device->update_descriptors({.table = transfer.source_table, .count = 1u,
                                  .type = texture.type, .descriptors = &transfer.source_srv});
      utils::pipeline::PipelineSubobjects shaders = {
          .vertex_shader = __streamline_fullscreen_triangle_vertex_shader,
          .pixel_shader = __streamline_hudless_encode_pq_pixel_shader,
          .render_target_formats = {target_format}};
      transfer.pipeline = utils::pipeline::CreateRenderPipeline(device, transfer.layout, shaders);
      if (!transfer.pipeline.handle) {
        utils::log::e("Streamline: could not create HUD-less output pipeline");
        transfer.failed = true;
        assert(false && "HUD-less pipeline creation failed");
        return;
      }
    }
    std::array<float, constant_count> constants;
    std::memcpy(constants.data(), &*source.output_conversion, sizeof(Constants));
    constants.back() = (source.opaque_alpha ? 1.f : 0.f);
    const viewport area = {.width = static_cast<float>(desc.texture.width), .height = static_cast<float>(desc.texture.height),
                           .max_depth = 1.f};
    const rect bounds = {.right = static_cast<int32_t>(desc.texture.width), .bottom = static_cast<int32_t>(desc.texture.height)};
    auto* commands = queue->get_immediate_command_list();
    commands->barrier(shared, resource_usage::general, resource_usage::shader_resource);
    commands->barrier(transfer.encoded, resource_usage::shader_resource, resource_usage::render_target);
    commands->bind_pipeline(pipeline_stage::all_graphics, transfer.pipeline);
    commands->bind_render_targets_and_depth_stencil(1u, &transfer.encoded_rtv);
    commands->bind_descriptor_tables(shader_stage::all_graphics, transfer.layout, 0u, 1u, &transfer.source_table);
    commands->push_constants(shader_stage::all_graphics, transfer.layout, 1u, 0u, constant_count, constants.data());
    commands->bind_viewports(0u, 1u, &area);
    commands->bind_scissor_rects(0u, 1u, &bounds);
    commands->draw(3u, 1u, 0u, 0u);
    commands->barrier(transfer.encoded, resource_usage::render_target, resource_usage::shader_resource);
    commands->barrier(shared, resource_usage::shader_resource, resource_usage::general);
    transfer.conversion_pending = true;
    source = {.device = device, .resource = transfer.encoded, .state = resource_usage::shader_resource};
  }
  provided_frame.hudless = source;
}

static void OnSubmitProvidedFrame(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
                                  reshade::api::resource back_buffer) {
  auto input = frame_generation_config.get_frame();
  HudlessInput hudless;
  utils::dlss::frame_generation::Options options;
  {
    const std::shared_lock lock(provided_frame.mutex);
    hudless = provided_frame.hudless;
    if (hudless_transfer.failed) {
      input.failed = true;
      input.waiting_reason = "HUD-less texture transfer failed";
    }
    options = provided_frame.options;
    input.temporal.reset |= !provided_frame.status.IsReady();
    if (input.ready && !input.failed && provided_frame.last_submitted_index
        && input.temporal.frame_index <= *provided_frame.last_submitted_index) {
      input.ready = false;
      input.waiting_reason = "Waiting for a fresh scene frame";
    }
  }
  const bool requested = input.options.mode != utils::dlss::frame_generation::Mode::OFF;
  options.retain_resources_when_off = requested;
  options.reflex_mode = input.options.reflex_mode;
  options.frame_limit_us = input.options.frame_limit_us;
  if (input.ready && !input.failed && input.capture_frame_index != input.temporal.frame_index) {
    input.ready = false;
    input.waiting_reason = "Waiting for matching depth and motion";
  }
  bool attempted = false;
  bool succeeded = false;
  bool inputs_retained = false;
  auto* device = queue->get_device();
  if (requested && input.ready && !input.failed && device == input.device && device == hudless.device
      && input.depth.handle && input.motion_vectors.handle && hudless.resource.handle && back_buffer.handle) {
    const auto output = device->get_resource_desc(back_buffer);
    const auto depth = device->get_resource_desc(input.depth);
    const auto motion = device->get_resource_desc(input.motion_vectors);
    const auto color = device->get_resource_desc(hudless.resource);
    if (output.type == reshade::api::resource_type::texture_2d && depth.type == output.type
        && motion.type == output.type && color.type == output.type && color.texture.samples == 1u
        && depth.texture.width == motion.texture.width && depth.texture.height == motion.texture.height
        && color.texture.width == output.texture.width && color.texture.height == output.texture.height
        && reshade::api::format_to_default_typed(color.texture.format, 0u)
            == reshade::api::format_to_default_typed(output.texture.format, 0u)) {
      options = input.options;
      options.ui_recomposition &= input.ui_alpha.handle != 0u;
      options.retain_resources_when_off = true;
      options.width = output.texture.width;
      options.height = output.texture.height;
      options.color_format = output.texture.format;
      options.back_buffer_count = swapchain->get_back_buffer_count();
      options.mvec_depth_width = depth.texture.width;
      options.mvec_depth_height = depth.texture.height;
      options.depth_format = depth.texture.format;
      options.motion_format = motion.texture.format;
      options.hudless_format = color.texture.format;
      // UIAlpha is not the UIColorAndAlpha resource described by uiBufferFormat.
      options.ui_format = reshade::api::format::unknown;
      using namespace utils::dlss::frame_generation;
      const std::array resources = {
          FrameResource{.resource = input.depth, .usage = input.state, .type = ResourceType::DEPTH},
          FrameResource{.resource = input.motion_vectors, .usage = input.state, .type = ResourceType::MOTION_VECTORS},
          FrameResource{.resource = hudless.resource, .usage = hudless.state, .type = ResourceType::HUDLESS_COLOR},
          FrameResource{.resource = input.ui_alpha, .usage = input.state, .type = ResourceType::UI_ALPHA}};
      attempted = true;
      succeeded = SubmitFrame(options, {.frame_index = static_cast<uint32_t>(input.temporal.frame_index),
                                        .temporal = input.temporal,
                                        .resources = std::span(resources).first(input.ui_alpha.handle ? 4u : 3u)}, &inputs_retained);
    }
  }
  if (!succeeded) {
    options.mode = utils::dlss::frame_generation::Mode::OFF;
    if (utils::dlss::frame_generation::Disable(options)) {
      inputs_retained = false;
    }
  }
  const bool disable_rejected = !succeeded && utils::dlss::frame_generation::HasActiveConfiguration();
  {
    std::unique_lock lock(provided_frame.mutex);
    provided_frame.options = options;
    provided_frame.submitted = succeeded;
    if (inputs_retained && (hudless_transfer.pair.proxy_shared_resource.handle == hudless.resource.handle
                            || hudless_transfer.encoded.handle == hudless.resource.handle)) {
      hudless_transfer.tagged_frame = static_cast<uint32_t>(input.temporal.frame_index);
    }
    auto& status = provided_frame.status;
    status.frame_index = input.temporal.frame_index;
    if (disable_rejected) {
      status.state = FrameGenerationState::FAILED;
      status.reason = "Streamline did not disable frame generation";
    } else if (!requested) {
      status.state = FrameGenerationState::OFF;
      status.reason.clear();
    } else if (succeeded) {
      provided_frame.last_submitted_index = input.temporal.frame_index;
      status.state = FrameGenerationState::READY;
      status.reason.clear();
    } else if (attempted || input.failed) {
      status.state = FrameGenerationState::FAILED;
      status.reason.assign(attempted ? "Streamline submission failed" : input.waiting_reason);
    } else {
      status.state = FrameGenerationState::PAUSED;
      status.reason.assign(input.ready ? "Frame resources unavailable" : input.waiting_reason);
    }
  }
  if (frame_generation_config.on_frame_submitted != nullptr) {
    frame_generation_config.on_frame_submitted(attempted, succeeded, inputs_retained);
  }
}

static void OnFinishFrame() {
  utils::dlss::frame_generation::Options options;
  bool transferred;
  {
    std::unique_lock lock(provided_frame.mutex);
    if (!provided_frame.submitted && !utils::dlss::frame_generation::HasActiveFrame()) return;
    provided_frame.submitted = false;
    options = provided_frame.options;
    transferred = hudless_transfer.tagged_frame.has_value();
  }
  utils::dlss::frame_generation::InputCompletion completion;
  utils::dlss::frame_generation::FinishFrame(options, &completion);
  if (transferred) {
    std::unique_lock lock(provided_frame.mutex);
    auto& transfer = hudless_transfer;
    if (completion.fence && transfer.tagged_frame == completion.frame_index) {
      auto* queue = reinterpret_cast<ID3D12CommandQueue*>(static_cast<uintptr_t>(transfer.queue->get_native()));
      if (SUCCEEDED(queue->Wait(completion.fence.Get(), completion.value))) {
        transfer.consumer_value = utils::gpu_fence::QueueSignal(transfer.queue, transfer.consumer_fence.get());
        if (transfer.consumer_value != utils::gpu_fence::NO_SIGNAL) {
          transfer.conversion_pending = false;
          transfer.tagged_frame.reset();
        }
      }
    }
    if (transfer.tagged_frame) {
      utils::log::e("Streamline: could not retire HUD-less frame ", *transfer.tagged_frame);
      transfer.failed = true;
      provided_frame.status.state = FrameGenerationState::FAILED;
      provided_frame.status.reason = "HUD-less texture retirement failed";
    }
  }
  if (frame_generation_config.on_frame_completed) {
    frame_generation_config.on_frame_completed(completion);
  }
  if (completion.frames_actually_presented > 1u) {
    std::unique_lock lock(provided_frame.mutex);
    auto& status = provided_frame.status;
    if (status.state == FrameGenerationState::READY && static_cast<uint32_t>(status.frame_index) == completion.frame_index) {
      status.state = FrameGenerationState::ACTIVE;
    }
  }
}

static void OnResetProvidedFrame() {
  utils::dlss::frame_generation::Options options;
  {
    std::unique_lock lock(provided_frame.mutex);
    options = provided_frame.options;
    provided_frame.submitted = false;
    provided_frame.last_submitted_index.reset();
    provided_frame.hudless = {};
    ResetHudlessTransfer();
    if (hudless_transfer.failed) {
      provided_frame.status.state = FrameGenerationState::FAILED;
      provided_frame.status.reason = "HUD-less texture retirement failed";
    } else if (provided_frame.status.state != FrameGenerationState::OFF) {
      provided_frame.status.state = FrameGenerationState::PAUSED;
      provided_frame.status.reason = "Presentation reset";
    }
  }
  if (utils::dlss::frame_generation::HasActiveConfiguration()) {
    utils::dlss::frame_generation::Disable(options);
    if (utils::dlss::frame_generation::HasActiveConfiguration()) {
      std::unique_lock lock(provided_frame.mutex);
      provided_frame.status.state = FrameGenerationState::FAILED;
      provided_frame.status.reason = "Streamline did not disable frame generation";
    }
  }
}
}  // namespace internal

/// Before overwriting inputs submitted together with the shared HUD-less texture,
/// order writes on the same immediate context after the SDK reader. Not a CPU retirement wait.
[[nodiscard]] inline bool TryWaitForD3D11FrameInputWrite() {
  std::unique_lock lock(internal::provided_frame.mutex);
  return internal::hudless_transfer.TryWaitForD3D11Write();
}

/// Before releasing inputs submitted with the D3D11 HUD-less transfer, wait on the CPU
/// for their output-queue reads. A queued D3D11 reuse wait does not retire those reads.
[[nodiscard]] inline bool TryWaitForD3D11FrameInputRelease() {
  std::unique_lock lock(internal::provided_frame.mutex);
  return internal::hudless_transfer.TryWaitForRelease();
}

inline void RegisterHudlessSourceCallback(HudlessSourceCallback callback) {
  assert(callback != nullptr && internal::hudless_source_callback == nullptr);
  internal::hudless_source_callback = callback;
  if (internal::frame_generation_config.enabled) {
    swapchain::v2::swapchain_handler.before_render = internal::OnResolveHudlessSource;
  }
}

inline void UnregisterHudlessSourceCallback(HudlessSourceCallback callback) {
  assert(internal::hudless_source_callback == callback);
  swapchain::v2::swapchain_handler.before_render = nullptr;
  internal::hudless_source_callback = nullptr;
  std::unique_lock lock(internal::provided_frame.mutex);
  internal::provided_frame.hudless = {};
  internal::ResetHudlessTransfer();
}

// Native Streamline HUD-less PQ encoding and UIAlpha extraction policy.
namespace internal {

static constexpr size_t MAX_HUDLESS_COPY_ENTRIES = 8u;

struct HudlessPqCopyEntry {
  reshade::api::resource source = {};
  reshade::api::resource resource = {};
  reshade::api::resource_desc desc = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::undefined;
  struct {
    Constants color = {};
    float opaque_alpha = 0.f;
  } constants = {};
  utils::render::RenderPass pass;
};

struct UiAlphaCopyEntry {
  reshade::api::resource source = {};
  reshade::api::resource resource = {};
  reshade::api::resource_desc desc = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::undefined;
  utils::render::RenderPass pass;
};

struct __declspec(uuid("c3d7f2a8-6b14-4e95-8a2c-91f0b3e7d451")) HudlessPolicyDeviceData {
  std::shared_mutex mutex;
  utils::cross_addon::vector<HudlessPqCopyEntry> hudless_pq_copies;
  size_t hudless_pq_copy_cursor = 0u;
  utils::cross_addon::vector<UiAlphaCopyEntry> ui_alpha_copies;
  size_t ui_alpha_copy_cursor = 0u;
};

struct HudlessPolicyState {
  std::shared_mutex mutex;
  HudlessPolicy policy = {};
  bool attached = false;
  bool owns_streamline_attach = false;
  bool has_requested_dlssg_options = false;
  sl::ViewportHandle requested_dlssg_viewport = {};
  sl::DLSSGOptions requested_dlssg_options = {};
  std::atomic_uint32_t dlssg_reapply_step = 0u;
};

static HudlessPolicyState hudless_policy_state;

static HudlessPolicyDeviceData* GetOrCreateHudlessDeviceData(reshade::api::device* device) {
  if (device == nullptr) return nullptr;
  auto* data = utils::data::Get<HudlessPolicyDeviceData>(device);
  if (data != nullptr) return data;
  data = utils::platform::CreateSharedObject<HudlessPolicyDeviceData>();
  if (data == nullptr) return nullptr;
  data->hudless_pq_copies.reserve(MAX_HUDLESS_COPY_ENTRIES);
  data->ui_alpha_copies.reserve(MAX_HUDLESS_COPY_ENTRIES);
  device->set_private_data(
      reinterpret_cast<const uint8_t*>(&__uuidof(HudlessPolicyDeviceData)),
      reinterpret_cast<uintptr_t>(data));
  return data;
}

static void ResetHudlessPqEntry(reshade::api::device* device, HudlessPqCopyEntry* entry) {
  if (device == nullptr || entry == nullptr) return;
  entry->pass.DestroyAll(device);
  if (entry->resource.handle != 0u) {
    device->destroy_resource(entry->resource);
  }
  *entry = {};
}

static void ResetUiAlphaCopyEntry(reshade::api::device* device, UiAlphaCopyEntry* entry) {
  if (device == nullptr || entry == nullptr) return;
  entry->pass.DestroyAll(device);
  if (entry->resource.handle != 0u) {
    device->destroy_resource(entry->resource);
  }
  *entry = {};
}

static HudlessMode GetActiveHudlessMode() {
  HudlessPolicy policy;
  {
    const std::shared_lock lock(hudless_policy_state.mutex);
    policy = hudless_policy_state.policy;
  }
  if (policy.get_mode == nullptr) return HudlessMode::OFF;
  if (policy.is_active != nullptr && !policy.is_active()) return HudlessMode::OFF;
  return policy.get_mode();
}

static bool ShouldExtractUiAlphaTag() {
  if (GetActiveHudlessMode() != HudlessMode::PQ_REPLACEMENT) return false;
  const auto version = utils::dlss::streamline::GetStreamlineVersionInfo();
  if (!version.known
      || version.source != static_cast<uint32_t>(utils::dlss::streamline::StreamlineVersionSource::FeatureVersion)) {
    return false;
  }
  return version.major > 2u || (version.major == 2u && version.minor >= 13u);
}

static utils::dlss::streamline::v2::ResourceTagAction OnHudlessTagOverride(
    const sl::ViewportHandle&,
    const utils::dlss::streamline::v2::ResourceTagInfo& tag,
    reshade::api::command_list* cmd_list,
    utils::dlss::streamline::v2::ResourceTagReplacement* replacement) {
  using Action = utils::dlss::streamline::v2::ResourceTagAction;
  if (replacement == nullptr) return Action::KEEP;

  const auto matches_desc = [](const reshade::api::resource_desc& lhs, const reshade::api::resource_desc& rhs) {
    return lhs.type == rhs.type
           && lhs.texture.width == rhs.texture.width
           && lhs.texture.height == rhs.texture.height
           && lhs.texture.depth_or_layers == rhs.texture.depth_or_layers
           && lhs.texture.levels == rhs.texture.levels
           && lhs.texture.format == rhs.texture.format
           && lhs.texture.samples == rhs.texture.samples
           && lhs.heap == rhs.heap
           && lhs.usage == rhs.usage
           && lhs.flags == rhs.flags;
  };

  if (tag.type == sl::kBufferTypeUIColorAndAlpha) {
    if (!ShouldExtractUiAlphaTag()) return Action::KEEP;
    const auto source = tag.tagged_resource.resource;
    // Null resource clears must rewrite the tag type without substituting a live resource.
    if (source.handle == 0u) {
      replacement->type = sl::kBufferTypeUIAlpha;
      return Action::REPLACE;
    }
    if (cmd_list == nullptr) return Action::KEEP;
    auto* device = cmd_list->get_device();
    if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return Action::KEEP;
    auto* native_command_list = reinterpret_cast<ID3D12CommandList*>(static_cast<uintptr_t>(cmd_list->get_native()));
    if (native_command_list == nullptr) return Action::KEEP;
    const auto list_type = native_command_list->GetType();
    if (list_type != D3D12_COMMAND_LIST_TYPE_DIRECT && list_type != D3D12_COMMAND_LIST_TYPE_COMPUTE) {
      return Action::KEEP;
    }
    const auto source_state = tag.tagged_resource.state;
    const auto source_desc = utils::resource::GetResourceDesc(device, source);
    if (source_desc.type != reshade::api::resource_type::texture_2d
        || source_desc.texture.width == 0u
        || source_desc.texture.height == 0u
        || source_desc.texture.samples != 1u
        || (static_cast<uint32_t>(source_desc.usage)
            & static_cast<uint32_t>(reshade::api::resource_usage::shader_resource)) == 0u
        || source_state == reshade::api::resource_usage::undefined) {
      return Action::KEEP;
    }
    auto* data = GetOrCreateHudlessDeviceData(device);
    if (data == nullptr) return Action::KEEP;

    const std::unique_lock lock(data->mutex);
    UiAlphaCopyEntry* entry = nullptr;
    for (auto& candidate : data->ui_alpha_copies) {
      if (candidate.source.handle == 0u && candidate.resource.handle == 0u) {
        entry = &candidate;
        break;
      }
    }
    if (entry == nullptr) {
      if (data->ui_alpha_copies.size() < MAX_HUDLESS_COPY_ENTRIES) {
        entry = &data->ui_alpha_copies.emplace_back();
      } else {
        const size_t count = data->ui_alpha_copies.size();
        const size_t slot = data->ui_alpha_copy_cursor % count;
        entry = &data->ui_alpha_copies[slot];
        data->ui_alpha_copy_cursor = (slot + 1u) % count;
      }
    }

    auto target_desc = source_desc;
    target_desc.texture.format = reshade::api::format::r8_unorm;
    target_desc.heap = reshade::api::memory_heap::gpu_only;
    target_desc.usage = reshade::api::resource_usage::unordered_access
                        | reshade::api::resource_usage::shader_resource;
    target_desc.flags = reshade::api::resource_flags::none;
    if (entry->resource.handle == 0u
        || entry->source.handle != source.handle
        || !matches_desc(entry->desc, target_desc)) {
      ResetUiAlphaCopyEntry(device, entry);
      entry->source = source;
      entry->desc = target_desc;
      if (!device->create_resource(
              entry->desc,
              nullptr,
              reshade::api::resource_usage::shader_resource,
              &entry->resource)) {
        utils::log::e("mods::streamline: UI alpha texture creation failed for source=", source.handle);
        assert(false && "UI alpha texture creation failed");
        *entry = {};
        return Action::KEEP;
      }
      entry->state = reshade::api::resource_usage::shader_resource;
    }

    const auto source_format = reshade::api::format_to_default_typed(source_desc.texture.format, 0);
    auto& pass = entry->pass;
    const bool resources_changed = pass.shader_resource_slots.resources.size() != 1u
                                   || pass.shader_resource_slots.resources[0].handle != source.handle
                                   || pass.unordered_access_slots.resources.size() != 1u
                                   || pass.unordered_access_slots.resources[0].handle != entry->resource.handle;
    const bool formats_changed = pass.shader_resource_slots.view_descs.size() != 1u
                                 || pass.shader_resource_slots.view_descs[0].format != source_format
                                 || pass.unordered_access_slots.view_descs.size() != 1u
                                 || pass.unordered_access_slots.view_descs[0].format != reshade::api::format::r8_unorm;
    if (resources_changed || formats_changed) {
      pass.DestroyAll(device);
      pass = {};
      pass.shader_resource_slots.resources = {source};
      pass.shader_resource_slots.view_descs = {
          reshade::api::resource_view_desc(reshade::api::resource_view_type::texture_2d, source_format, 0u, 1u, 0u, 1u)};
      pass.unordered_access_slots.resources = {entry->resource};
      pass.unordered_access_slots.view_descs = {
          reshade::api::resource_view_desc(
              reshade::api::resource_view_type::texture_2d,
              reshade::api::format::r8_unorm,
              0u, 1u, 0u, 1u)};
      pass.pipeline_subobjects.compute_shader = __streamline_ui_alpha_extract;
      pass.dispatch_group_counts = {
          (source_desc.texture.width + 7u) / 8u,
          (source_desc.texture.height + 7u) / 8u,
          1u,
      };
      pass.revert_state_after_render = true;
    }

    const bool source_needs_barrier =
        (static_cast<uint32_t>(source_state)
         & static_cast<uint32_t>(reshade::api::resource_usage::shader_resource_non_pixel)) == 0u;
    const reshade::api::resource source_resources[1] = {source};
    const reshade::api::resource_usage source_before_states[1] = {source_state};
    const reshade::api::resource_usage source_during_states[1] = {reshade::api::resource_usage::shader_resource_non_pixel};
    const reshade::api::resource replacement_resources[1] = {entry->resource};
    const reshade::api::resource_usage replacement_before_states[1] = {entry->state};
    const reshade::api::resource_usage replacement_during_states[1] = {reshade::api::resource_usage::unordered_access};
    const reshade::api::resource_usage replacement_after_states[1] = {reshade::api::resource_usage::shader_resource};

    if (source_needs_barrier) {
      cmd_list->barrier(1u, source_resources, source_before_states, source_during_states);
    }
    cmd_list->barrier(1u, replacement_resources, replacement_before_states, replacement_during_states);
    const bool rendered = pass.Render(cmd_list);
    cmd_list->barrier(1u, replacement_resources, replacement_during_states, replacement_after_states);
    entry->state = reshade::api::resource_usage::shader_resource;
    if (source_needs_barrier) {
      cmd_list->barrier(1u, source_resources, source_during_states, source_before_states);
    }

    if (!rendered) {
      utils::log::e("mods::streamline: UI alpha extraction failed for source=", source.handle);
      assert(rendered && "UI alpha extraction render failed");
      return Action::KEEP;
    }

    replacement->resource = entry->resource;
    replacement->desc = entry->desc;
    replacement->state = reshade::api::resource_usage::shader_resource;
    replacement->type = sl::kBufferTypeUIAlpha;
    return Action::REPLACE;
  }

  if (tag.type != sl::kBufferTypeHUDLessColor) return Action::KEEP;

  const auto mode = GetActiveHudlessMode();
  if (mode == HudlessMode::BLOCK_TAG) return Action::DROP;
  if (mode != HudlessMode::PQ_REPLACEMENT) return Action::KEEP;

  const auto source = tag.tagged_resource.resource;
  if (cmd_list == nullptr || source.handle == 0u) return Action::KEEP;
  auto* device = cmd_list->get_device();
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return Action::KEEP;
  auto* native_command_list = reinterpret_cast<ID3D12CommandList*>(static_cast<uintptr_t>(cmd_list->get_native()));
  if (native_command_list == nullptr || native_command_list->GetType() != D3D12_COMMAND_LIST_TYPE_DIRECT) {
    return Action::KEEP;
  }
  const auto source_state = tag.tagged_resource.state;
  const auto source_desc = utils::resource::GetResourceDesc(device, source);
  if (source_desc.type != reshade::api::resource_type::texture_2d
      || source_desc.texture.width == 0u
      || source_desc.texture.height == 0u
      || source_desc.texture.samples != 1u
      || (static_cast<uint32_t>(source_desc.usage)
          & static_cast<uint32_t>(reshade::api::resource_usage::shader_resource)) == 0u
      || source_state == reshade::api::resource_usage::undefined) {
    return Action::KEEP;
  }

  GetConstantsCallback get_constants = nullptr;
  {
    const std::shared_lock lock(hudless_policy_state.mutex);
    get_constants = hudless_policy_state.policy.get_constants;
  }
  if (get_constants == nullptr) return Action::KEEP;

  auto* data = GetOrCreateHudlessDeviceData(device);
  if (data == nullptr) return Action::KEEP;

  const std::unique_lock lock(data->mutex);
  HudlessPqCopyEntry* entry = nullptr;
  for (auto& candidate : data->hudless_pq_copies) {
    if (candidate.source.handle == 0u && candidate.resource.handle == 0u) {
      entry = &candidate;
      break;
    }
  }
  if (entry == nullptr) {
    if (data->hudless_pq_copies.size() < MAX_HUDLESS_COPY_ENTRIES) {
      entry = &data->hudless_pq_copies.emplace_back();
    } else {
      const size_t count = data->hudless_pq_copies.size();
      const size_t slot = data->hudless_pq_copy_cursor % count;
      entry = &data->hudless_pq_copies[slot];
      data->hudless_pq_copy_cursor = (slot + 1u) % count;
    }
  }

  auto target_desc = source_desc;
  target_desc.texture.format = reshade::api::format::r10g10b10a2_unorm;
  target_desc.heap = reshade::api::memory_heap::gpu_only;
  target_desc.usage = reshade::api::resource_usage::render_target
                      | reshade::api::resource_usage::shader_resource;
  target_desc.flags = reshade::api::resource_flags::none;
  if (entry->resource.handle == 0u
      || entry->source.handle != source.handle
      || !matches_desc(entry->desc, target_desc)) {
    ResetHudlessPqEntry(device, entry);
    entry->source = source;
    entry->desc = target_desc;
    if (!device->create_resource(
            entry->desc,
            nullptr,
            reshade::api::resource_usage::shader_resource,
            &entry->resource)) {
      utils::log::e("mods::streamline: HUD-less PQ texture creation failed for source=", source.handle);
      assert(false && "HUD-less PQ texture creation failed");
      *entry = {};
      return Action::KEEP;
    }
    entry->state = reshade::api::resource_usage::shader_resource;
  }

  const auto source_format = reshade::api::format_to_default_typed(source_desc.texture.format, 0);
  const auto target_format = reshade::api::format_to_default_typed(entry->desc.texture.format, 0);
  auto& pass = entry->pass;
  const bool resources_changed = pass.render_target_slots.resources.size() != 1u
                                 || pass.render_target_slots.resources[0].handle != entry->resource.handle
                                 || pass.shader_resource_slots.resources.size() != 1u
                                 || pass.shader_resource_slots.resources[0].handle != source.handle;
  const bool formats_changed = pass.render_target_slots.view_descs.size() != 1u
                               || pass.render_target_slots.view_descs[0].format != target_format
                               || pass.shader_resource_slots.view_descs.size() != 1u
                               || pass.shader_resource_slots.view_descs[0].format != source_format;
  if (resources_changed || formats_changed) {
    pass.DestroyAll(device);
    pass = {};
    pass.render_target_slots.resources = {entry->resource};
    pass.render_target_slots.view_descs = {
        reshade::api::resource_view_desc(reshade::api::resource_view_type::texture_2d, target_format, 0u, 1u, 0u, 1u)};
    pass.shader_resource_slots.resources = {source};
    pass.shader_resource_slots.view_descs = {
        reshade::api::resource_view_desc(reshade::api::resource_view_type::texture_2d, source_format, 0u, 1u, 0u, 1u)};
  }

  static_assert(sizeof(entry->constants) == 17 * sizeof(float));
  entry->constants = {.color = get_constants(), .opaque_alpha = 0.f};
  pass.pipeline_subobjects.vertex_shader = __streamline_fullscreen_triangle_vertex_shader;
  pass.pipeline_subobjects.pixel_shader = __streamline_hudless_encode_pq_pixel_shader;
  pass.pipeline_subobjects.compute_shader = {};
  pass.push_constants[utils::render::ConstantBuffersSlots{13u, 50u}] = std::span<const float>(
      reinterpret_cast<const float*>(&entry->constants),
      sizeof(entry->constants) / sizeof(float));
  pass.revert_state_after_render = true;
  pass.use_render_pass = false;

  const bool source_needs_barrier = source_state != reshade::api::resource_usage::shader_resource;
  const reshade::api::resource source_resources[1] = {source};
  const reshade::api::resource_usage source_before_states[1] = {source_state};
  const reshade::api::resource_usage source_during_states[1] = {reshade::api::resource_usage::shader_resource};
  const reshade::api::resource replacement_resources[1] = {entry->resource};
  const reshade::api::resource_usage replacement_before_states[1] = {entry->state};
  const reshade::api::resource_usage replacement_during_states[1] = {reshade::api::resource_usage::render_target};
  const reshade::api::resource_usage replacement_after_states[1] = {reshade::api::resource_usage::shader_resource};

  if (source_needs_barrier) {
    cmd_list->barrier(1u, source_resources, source_before_states, source_during_states);
  }
  cmd_list->barrier(1u, replacement_resources, replacement_before_states, replacement_during_states);
  const bool rendered = pass.Render(cmd_list);
  cmd_list->barrier(1u, replacement_resources, replacement_during_states, replacement_after_states);
  entry->state = reshade::api::resource_usage::shader_resource;
  if (source_needs_barrier) {
    cmd_list->barrier(1u, source_resources, source_during_states, source_before_states);
  }

  if (!rendered) {
    utils::log::e("mods::streamline: HUD-less PQ conversion failed for source=", source.handle);
    assert(rendered && "HUD-less PQ conversion render failed");
    return Action::KEEP;
  }

  replacement->resource = entry->resource;
  replacement->desc = entry->desc;
  replacement->state = reshade::api::resource_usage::shader_resource;
  return Action::REPLACE;
}

static void OnHudlessDLSSGOptions(const sl::ViewportHandle&, sl::DLSSGOptions& options) {
  const auto mode = GetActiveHudlessMode();
  if (mode == HudlessMode::PQ_REPLACEMENT) {
    options.hudLessBufferFormat = DXGI_FORMAT_R10G10B10A2_UNORM;
    if (ShouldExtractUiAlphaTag()) {
      options.uiBufferFormat = DXGI_FORMAT_UNKNOWN;
    }
  } else if (mode == HudlessMode::BLOCK_TAG) {
    options.hudLessBufferFormat = DXGI_FORMAT_UNKNOWN;
  }
}

static void OnHudlessDLSSGOptionsResult(
    const sl::ViewportHandle& viewport,
    const sl::DLSSGOptions& requested_options,
    const sl::DLSSGOptions&,
    sl::Result) {
  const std::unique_lock lock(hudless_policy_state.mutex);
  hudless_policy_state.has_requested_dlssg_options = true;
  hudless_policy_state.requested_dlssg_viewport = viewport;
  hudless_policy_state.requested_dlssg_options = requested_options;
}

static void OnHudlessPresent(
    reshade::api::command_queue*,
    reshade::api::swapchain*,
    const reshade::api::rect*,
    const reshade::api::rect*,
    uint32_t,
    const reshade::api::rect*) {
  const auto reapply_step = hudless_policy_state.dlssg_reapply_step.load(std::memory_order_relaxed);
  if (reapply_step == 0u) return;

  sl::ViewportHandle viewport{};
  sl::DLSSGOptions requested_options{};
  {
    const std::shared_lock lock(hudless_policy_state.mutex);
    if (!hudless_policy_state.has_requested_dlssg_options) {
      hudless_policy_state.dlssg_reapply_step.store(0u, std::memory_order_relaxed);
      return;
    }
    viewport = hudless_policy_state.requested_dlssg_viewport;
    requested_options = hudless_policy_state.requested_dlssg_options;
  }
  const bool force_off = (reapply_step == 1u);
  auto applied_options = requested_options;
  OnHudlessDLSSGOptions(viewport, applied_options);
  if (force_off) {
    applied_options.mode = sl::DLSSGMode::eOff;
  }
  const auto result = utils::dlss::streamline::v2::InvokeDLSSGSetOptions(viewport, applied_options);
  const bool replayed = (result == sl::Result::eOk);
  auto expected_step = reapply_step;
  hudless_policy_state.dlssg_reapply_step.compare_exchange_strong(
      expected_step,
      (replayed && force_off ? 2u : 0u),
      std::memory_order_relaxed);
}

static void OnInitHudlessDevice(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return;
  GetOrCreateHudlessDeviceData(device);
}

static void OnDestroyHudlessDevice(reshade::api::device* device) {
  if (device == nullptr) return;
  auto* data = utils::data::Get<HudlessPolicyDeviceData>(device);
  if (data == nullptr) return;
  {
    const std::unique_lock lock(data->mutex);
    for (auto& entry : data->ui_alpha_copies) {
      ResetUiAlphaCopyEntry(device, &entry);
    }
    for (auto& entry : data->hudless_pq_copies) {
      ResetHudlessPqEntry(device, &entry);
    }
  }
  device->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(HudlessPolicyDeviceData)), 0);
  utils::platform::DeleteSharedObject(data);
}

static void OnDestroyHudlessResource(reshade::api::device* device, reshade::api::resource resource) {
  if (device == nullptr || resource.handle == 0u) return;
  auto* data = utils::data::Get<HudlessPolicyDeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);
  for (auto& entry : data->ui_alpha_copies) {
    if (entry.resource.handle == resource.handle) {
      entry.pass.DestroyAll(device);
      entry = {};
      continue;
    }
    if (entry.source.handle == resource.handle
        || (!entry.pass.shader_resource_slots.resources.empty()
            && entry.pass.shader_resource_slots.resources[0].handle == resource.handle)) {
      ResetUiAlphaCopyEntry(device, &entry);
    }
  }
  for (auto& entry : data->hudless_pq_copies) {
    if (entry.resource.handle == resource.handle) {
      entry.pass.DestroyAll(device);
      entry = {};
      continue;
    }
    if (entry.source.handle == resource.handle
        || (!entry.pass.shader_resource_slots.resources.empty()
            && entry.pass.shader_resource_slots.resources[0].handle == resource.handle)) {
      ResetHudlessPqEntry(device, &entry);
    }
  }
}

}  // namespace internal

inline void RegisterHudlessPolicy(const HudlessPolicy& policy) {
  const std::unique_lock lock(internal::hudless_policy_state.mutex);
  assert(!internal::hudless_policy_state.attached && "Register HUD-less policy before Streamline attach");
  assert(policy.get_mode != nullptr && "HUD-less policy requires get_mode");
  assert(policy.get_constants != nullptr && "HUD-less policy requires get_constants");
  internal::hudless_policy_state.policy = policy;
}

inline void UnregisterHudlessPolicy(const HudlessPolicy& policy) {
  const std::unique_lock lock(internal::hudless_policy_state.mutex);
  assert(!internal::hudless_policy_state.attached && "Unregister HUD-less policy after Streamline detach");
  if (internal::hudless_policy_state.policy.get_mode == policy.get_mode
      && internal::hudless_policy_state.policy.is_active == policy.is_active
      && internal::hudless_policy_state.policy.get_constants == policy.get_constants) {
    internal::hudless_policy_state.policy = {};
  }
}

inline void QueueDLSSGOptionsRestart() {
  if (!internal::hudless_policy_state.attached) return;
  internal::hudless_policy_state.dlssg_reapply_step.store(1u, std::memory_order_relaxed);
}

inline void Use(DWORD reason, const Config& config = {}) {
  auto& active = internal::frame_generation_config;
  auto& handler = swapchain::v2::swapchain_handler;
  if (reason == DLL_PROCESS_ATTACH && !active.enabled && config.frame_generation.enabled) {
    if (config.frame_generation.get_frame == nullptr || !utils::dlss::frame_generation::ConfigureHost(config.frame_generation.host)) {
      utils::log::e("Streamline: could not configure the frame generation provider.");
      return;
    }
    if (!utils::dlss::compatible_presentation::TryAttach()) return;
    utils::dlss::frame_generation::Use(reason);
    active = config.frame_generation;
    if (internal::hudless_source_callback) {
      handler.before_render = internal::OnResolveHudlessSource;
    }
    handler.before_present = internal::OnSubmitProvidedFrame;
    handler.after_present = internal::OnFinishFrame;
    handler.before_reset = internal::OnResetProvidedFrame;
  } else if (reason == DLL_PROCESS_DETACH && active.enabled) {
    handler.before_render = nullptr;
    internal::OnResetProvidedFrame();
    handler.before_present = nullptr;
    handler.after_present = nullptr;
    handler.before_reset = nullptr;
    utils::dlss::compatible_presentation::Use(reason);
    utils::dlss::frame_generation::Use(reason);
    active = {};
    auto& frame = internal::provided_frame;
    std::unique_lock lock(frame.mutex);
    frame.options = {};
    frame.status = {};
    frame.last_submitted_index.reset();
    frame.hudless = {};
    frame.submitted = false;
  }

  auto& policy_state = internal::hudless_policy_state;
  if (reason == DLL_PROCESS_ATTACH) {
    bool should_attach = false;
    {
      const std::unique_lock lock(policy_state.mutex);
      should_attach = !policy_state.attached && policy_state.policy.get_mode != nullptr;
      if (should_attach) policy_state.attached = true;
    }
    if (should_attach) {
      utils::state::use_snapshot = true;
      utils::state::Use(DLL_PROCESS_ATTACH);
      bool owns_attach = false;
      if (!utils::dlss::streamline::internal::attached) {
        owns_attach = utils::dlss::streamline::Use(DLL_PROCESS_ATTACH, {
            .load_missing_modules = false,
            .wrap_outer_swapchains = swapchain::v2::use_streamline,
            .use_resource_tag_hooks = true,
            .use_dlssg_feature_hooks = true,
            .retry_after_reshade_device_init = true,
        });
      }
      {
        const std::unique_lock lock(policy_state.mutex);
        policy_state.owns_streamline_attach = owns_attach;
      }
      utils::dlss::streamline::v2::override_tag = internal::OnHudlessTagOverride;
      utils::dlss::streamline::v2::override_dlssg_set_options = internal::OnHudlessDLSSGOptions;
      utils::dlss::streamline::v2::observe_dlssg_set_options_result = internal::OnHudlessDLSSGOptionsResult;
      utils::dlss::streamline::v2::NotifyCallbackDemandChanged();
      reshade::register_event<reshade::addon_event::init_device>(internal::OnInitHudlessDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(internal::OnDestroyHudlessDevice);
      reshade::register_event<reshade::addon_event::destroy_resource>(internal::OnDestroyHudlessResource);
      reshade::register_event<reshade::addon_event::present>(internal::OnHudlessPresent);
    }
  } else if (reason == DLL_PROCESS_DETACH) {
    bool should_detach = false;
    bool owns_attach = false;
    {
      const std::unique_lock lock(policy_state.mutex);
      should_detach = policy_state.attached;
      owns_attach = policy_state.owns_streamline_attach;
      policy_state.attached = false;
      policy_state.owns_streamline_attach = false;
      policy_state.has_requested_dlssg_options = false;
      policy_state.requested_dlssg_viewport = {};
      policy_state.requested_dlssg_options = {};
    }
    if (should_detach) {
      policy_state.dlssg_reapply_step.store(0u, std::memory_order_relaxed);
      reshade::unregister_event<reshade::addon_event::present>(internal::OnHudlessPresent);
      reshade::unregister_event<reshade::addon_event::destroy_resource>(internal::OnDestroyHudlessResource);
      reshade::unregister_event<reshade::addon_event::destroy_device>(internal::OnDestroyHudlessDevice);
      reshade::unregister_event<reshade::addon_event::init_device>(internal::OnInitHudlessDevice);
      utils::dlss::streamline::v2::override_tag = nullptr;
      utils::dlss::streamline::v2::override_dlssg_set_options = nullptr;
      utils::dlss::streamline::v2::observe_dlssg_set_options_result = nullptr;
      utils::dlss::streamline::v2::NotifyCallbackDemandChanged();
      if (owns_attach) {
        utils::dlss::streamline::Use(DLL_PROCESS_DETACH);
      }
      utils::state::Use(DLL_PROCESS_DETACH);
    }
  }
}

inline FrameGenerationStatus CopyFrameGenerationStatus() {
  FrameGenerationStatus status;
  {
    const std::shared_lock lock(internal::provided_frame.mutex);
    status = internal::provided_frame.status;
  }
  if (status.IsReady()) {
    const auto backend = utils::dlss::frame_generation::CopyStatus();
    if (backend.state_query_failed || !backend.state_ok) {
      status.state = FrameGenerationState::FAILED;
      status.reason = "Streamline runtime error";
    }
  }
  return status;
}

}  // namespace renodx::mods::streamline

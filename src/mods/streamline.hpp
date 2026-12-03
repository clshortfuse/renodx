/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cassert>
#include <cstdint>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>

#include "./swapchain_v2.hpp"
#include "../utils/device_proxy.hpp"
#include "../utils/dlss/compatible_presentation.hpp"
#include "../utils/dlss/frame_generation.hpp"
#include "../utils/dlss/temporal.hpp"
#include "../utils/gpu_fence.hpp"
#include "../utils/log.hpp"

namespace renodx::mods::streamline {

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
  swapchain::v2::RequireOutputDevice(features.source_api, reshade::api::device_api::d3d12, features.frame_generation);
}

// The producer owns the tagged resources until the matching SDK input retirement.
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

enum class FrameGenerationState : uint8_t { OFF, PAUSED, READY, FAILED };

struct FrameGenerationStatus {
  FrameGenerationState state = FrameGenerationState::OFF;
  std::string reason;
  uint64_t frame_index = 0u;
};

struct FrameGenerationConfig {
  bool enabled = false;
  utils::dlss::frame_generation::HostConfig host;
  FrameInput (*get_frame)() = nullptr;
  void (*on_frame_submitted)(bool attempted, bool succeeded) = nullptr;
  void (*on_frame_completed)(const utils::dlss::frame_generation::InputCompletion&) = nullptr;
};

struct HudlessInput {
  reshade::api::device* device = nullptr;
  reshade::api::resource resource = {};
  reshade::api::resource_usage state = reshade::api::resource_usage::general;
};

using HudlessSourceCallback = HudlessInput (*)();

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
    if (!transfer.TryWaitForD3D11Write()) return;
    transfer.context11->CopyResource(reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(transfer.pair.host_shared_resource.handle)),
                                     reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(source.resource.handle)));
    const auto copied = utils::gpu_fence::QueueSignal(transfer.context11.Get(), transfer.host_fence.get());
    transfer.context11->Flush();
    if (copied == utils::gpu_fence::NO_SIGNAL || !utils::gpu_fence::QueueWait(queue, transfer.host_fence.get(), copied)) {
      utils::log::e("Streamline: could not synchronize the HUD-less copy");
      transfer.failed = true;
      return;
    }
    source = {.device = transfer.pair.proxy_device, .resource = transfer.pair.proxy_shared_resource};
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
    input.temporal.reset |= provided_frame.status.state != FrameGenerationState::READY;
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
  auto* device = queue->get_device();
  if (requested && input.ready && !input.failed && device == input.device && device == hudless.device
      && input.depth.handle && input.motion_vectors.handle && hudless.resource.handle
      && (!input.options.ui_recomposition || input.ui_alpha.handle) && back_buffer.handle) {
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
                                        .resources = std::span(resources).first(input.ui_alpha.handle ? 4u : 3u)});
    }
  }
  if (!succeeded) {
    options.mode = utils::dlss::frame_generation::Mode::OFF;
    utils::dlss::frame_generation::Disable(options);
  }
  const bool disable_rejected = !succeeded && utils::dlss::frame_generation::HasActiveConfiguration();
  {
    std::unique_lock lock(provided_frame.mutex);
    provided_frame.options = options;
    provided_frame.submitted = succeeded;
    if (succeeded && hudless_transfer.pair.proxy_shared_resource.handle == hudless.resource.handle) {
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
    frame_generation_config.on_frame_submitted(attempted, succeeded);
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
  if (transferred || frame_generation_config.on_frame_completed) {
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
  } else {
    utils::dlss::frame_generation::FinishFrame(options);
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
}

inline FrameGenerationStatus CopyFrameGenerationStatus() {
  FrameGenerationStatus status;
  {
    const std::shared_lock lock(internal::provided_frame.mutex);
    status = internal::provided_frame.status;
  }
  if (status.state == FrameGenerationState::READY) {
    const auto backend = utils::dlss::frame_generation::CopyStatus();
    if (backend.state_query_failed || !backend.state_ok) {
      status.state = FrameGenerationState::FAILED;
      status.reason = "Streamline runtime error";
    }
  }
  return status;
}

}  // namespace renodx::mods::streamline

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <include/reshade.hpp>

#include <array>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <span>
#include <unordered_map>
#include <vector>

#include "./data.hpp"
#include "./log.hpp"
#include "./render.hpp"
#include "./resource.hpp"
#include "./resource_upgrade.hpp"
#include "./swapchain.hpp"
#include "./swapchain_handler_callbacks.hpp"

namespace renodx::utils::swapchain {

// Pure configuration: no live render resources or lifecycle subscriptions.
// Shader bytecode and constant storage are borrowed for all uses of the handler.
struct HandlerSettings {
  std::span<const std::uint8_t> vertex_shader;
  std::span<const std::uint8_t> pixel_shader;
  int32_t expected_constant_buffer_index = -1;
  uint32_t expected_constant_buffer_space = 0;
  bool revert_state = false;
  const float* shader_injection = nullptr;
  size_t shader_injection_size = 0;
  bool auto_device_flush = true;
};

// Native and transported swapchain output share one render/lifecycle owner.
// A handler used for recording is retained until all GPU executions retire.
struct Handler : HandlerCallbacks {
  explicit Handler(const HandlerSettings& configuration = {})
      : HandlerCallbacks{
            .context = this,
            .notify_before_render = [](void* context, reshade::api::command_queue* queue,
                                       reshade::api::swapchain* swapchain, reshade::api::resource buffer) {
              static_cast<Handler*>(context)->BeforeRender(queue, swapchain, buffer);
            },
            .notify_before_present = [](void* context, reshade::api::command_queue* queue,
                                        reshade::api::swapchain* swapchain, reshade::api::resource buffer) {
              static_cast<Handler*>(context)->BeforePresent(queue, swapchain, buffer);
            },
            .notify_after_present = [](void* context) { static_cast<Handler*>(context)->AfterPresent(); },
            .notify_before_reset = [](void* context) { static_cast<Handler*>(context)->BeforeReset(); },
        },
        settings(configuration) {}

  Handler(const Handler&) = delete;
  Handler& operator=(const Handler&) = delete;

  HandlerSettings settings;
  render::RenderPass pass;
  HandlerRecordingCompletion recording_completion;
  void (*reset_renderers)() = nullptr;
  void (*before_render)(reshade::api::command_queue*, reshade::api::swapchain*, reshade::api::resource) = nullptr;
  void (*before_present)(reshade::api::command_queue*, reshade::api::swapchain*, reshade::api::resource) = nullptr;
  void (*after_present)() = nullptr;
  void (*before_reset)() = nullptr;

  void BeforeRender(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
                    reshade::api::resource buffer) const {
    if (before_render != nullptr) {
      before_render(queue, swapchain, buffer);
    }
  }
  void BeforePresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
                     reshade::api::resource buffer) const {
    if (before_present != nullptr) {
      before_present(queue, swapchain, buffer);
    }
  }
  // Driver notification, not GPU completion or guaranteed successful display.
  void AfterPresent() const {
    if (after_present != nullptr) {
      after_present();
    }
  }
  void BeforeReset() const {
    ResetRenderers();
    if (before_reset != nullptr) {
      before_reset();
    }
  }
  void ResetRenderers() const {
    if (reset_renderers != nullptr) {
      reset_renderers();
    }
  }
  void Destroy(reshade::api::device* device) {
    if (recording_completion.wait != nullptr) {
      if (!recording_completion.wait(recording_completion.context)) {
        log::e("swapchain::Handler: recording completion wait failed; GPU retirement was not established");
        std::terminate();
      }
      recording_completion = {};
    }
    pass.DestroyAll(device);
  }

  static void DestroyRecordings(
      std::unordered_map<uint64_t,
                         std::unordered_map<reshade::api::command_queue*,
                                            std::unordered_map<reshade::api::command_list*, std::unique_ptr<Handler>>>>* recordings) {
    for (auto& [back_buffer, queues] : *recordings) {
      for (auto& [queue, renderers_by_command_list] : queues) {
        for (auto& [commands, renderer] : renderers_by_command_list) {
          renderer->Destroy(queue->get_device());
        }
      }
    }
    recordings->clear();
  }

  static void PrepareSourceClones(reshade::api::swapchain* swapchain,
                                  reshade::api::command_queue* queue,
                                  resource::ResourceUpgradeInfo* clone_target) {
    bool changed = false;
    for (uint32_t index = 0; index < swapchain->get_back_buffer_count(); ++index) {
      const auto buffer = swapchain->get_back_buffer(index);
      std::vector<uint64_t> views;
      bool prepare = false;
      bool replace = false;
      const auto enroll_clone = [&](resource::ResourceInfo* info) {
        info->clone_enabled = true;
        info->clone_can_deactivate = true;
        info->clone_target = clone_target;
        views.assign(info->resource_view_handles.begin(), info->resource_view_handles.end());
      };
      resource::UpdateResourceInfo(buffer, [&](auto* info) {
        if (info->destroyed) return;
        if (info->clone.handle != 0u && info->clone_desc.texture.format != clone_target->new_format) {
          replace = true;
          return;
        }
        if (info->clone_enabled && info->clone_can_deactivate
            && info->clone_target == clone_target && info->clone.handle != 0u) return;
        enroll_clone(info);
        prepare = true;
      });
      if (replace) {
        if (queue != nullptr) {
          queue->flush_immediate_command_list();
          queue->wait_idle();
        }
        resource::upgrade::DestroyClone(buffer);
        resource::UpdateResourceInfo(buffer, enroll_clone);
        prepare = true;
      }
      if (!prepare) continue;
      resource::upgrade::UpdateResourceViewsCloneState(views, true, true, clone_target);
      if (resource::upgrade::CloneResource(buffer).handle == 0u) {
        log::e("swapchain::Handler: source clone creation failed");
        assert(false && "Source clone creation failed");
        return;
      }
      changed = true;
    }
    // Persistent immediate-context bindings need rebinding before the next frame.
    if (changed && queue != nullptr) {
      auto* commands = queue->get_immediate_command_list();
      auto targets = GetRenderTargets(commands);
      resource::upgrade::RewriteRenderTargets(commands, targets.size(), targets.data(), GetDepthStencil(commands));
    }
  }

  // The caller retires renderers before releasing source resources.
  void ReleaseSource(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
                     reshade::api::swapchain** current_source) const {
    if (swapchain == nullptr) {
      swapchain = *current_source;
    }
    if (swapchain == nullptr) return;
    RestoreSourceBindings(queue);
    for (uint32_t index = 0; index < swapchain->get_back_buffer_count(); ++index) {
      resource::upgrade::DestroyClone(swapchain->get_back_buffer(index));
    }
    if (swapchain == *current_source) {
      *current_source = nullptr;
    }
  }

  static bool TryGetSource(reshade::api::command_queue* queue,
                           [[maybe_unused]] reshade::api::swapchain* swapchain, reshade::api::resource back_buffer,
                           HandlerSource* description, reshade::api::resource* source) {
    description->device = queue->get_device();
    const bool tracked = resource::GetLiveResourceInfo(back_buffer, [&](const auto& info) {
      *source = (info.clone_enabled && info.clone.handle != 0u ? info.clone : back_buffer);
      description->initial_state = info.initial_state;
    });
    assert(tracked && "Output source must be tracked");
    if (!tracked) return false;
    description->transport_desc = description->device->get_resource_desc(*source);
    return true;
  }

  bool RenderOutput(std::unique_ptr<Handler>* recording, reshade::api::command_list* commands,
                     reshade::api::resource source, reshade::api::resource target,
                     const HandlerRecordingCompletion& completion) const {
    assert(completion.wait != nullptr && "Output recording requires its producer completion dependency");
    if (*recording == nullptr) {
      *recording = std::make_unique<Handler>(settings);
    }
    (*recording)->recording_completion = completion;
    return (*recording)->TryRecordOutput(commands, source, target);
  }

  /// The source must already be shader-readable. The caller submits the list and
  /// keeps this handler alive until completion. D3D12 targets enter and leave in PRESENT.
  bool TryRecordOutput(reshade::api::command_list* commands, reshade::api::resource source,
                       reshade::api::resource target) {
    const auto api = commands->get_device()->get_api();
    if (api == reshade::api::device_api::d3d12) {
      commands->barrier(target, reshade::api::resource_usage::present, reshade::api::resource_usage::render_target);
    }
    if (pass.render_target_slots.resources.size() != 1 || pass.render_target_slots.resources[0].handle != target.handle) {
      pass.render_target_slots.views.clear();
      pass.render_target_slots.view_descs.clear();
      pass.render_target_slots.render_pass_descs.clear();
      pass.render_target_slots.resources = {target};
      pass.render_target_slots.resource_descs.clear();
    }
    if (pass.shader_resource_slots.resources.size() != 1 || pass.shader_resource_slots.resources[0].handle != source.handle) {
      pass.shader_resource_slots.views.clear();
      pass.shader_resource_slots.view_descs.clear();
      pass.shader_resource_slots.resources = {source};
      pass.shader_resource_slots.resource_descs.clear();
    }
    pass.render_target_load_op = reshade::api::render_pass_load_op::discard;
    pass.pipeline_subobjects.vertex_shader = settings.vertex_shader;
    pass.pipeline_subobjects.pixel_shader = settings.pixel_shader;
    pass.pipeline_subobjects.compute_shader = {};
    if (pass.sampler_descs.empty()) {
      pass.sampler_descs.push_back(reshade::api::sampler_desc{});
    }
    pass.push_constants.clear();
    const bool root_constants = api == reshade::api::device_api::d3d12 || api == reshade::api::device_api::vulkan;
    if (settings.shader_injection_size != 0u) {
      uint8_t register_index;
      if (settings.expected_constant_buffer_index == -1) {
        register_index = (root_constants ? 0 : 13);
      } else {
        register_index = static_cast<uint8_t>(settings.expected_constant_buffer_index);
      }
      const render::ConstantBuffersSlots slot = {
          .slot = register_index,
          .space = (root_constants ? static_cast<uint8_t>(settings.expected_constant_buffer_space) : uint8_t{0}),
      };
      pass.push_constants[slot] = std::span<const float>(settings.shader_injection, settings.shader_injection_size);
    }
    pass.revert_state_after_render = false;
    pass.flush_after_render = false;
    const bool rendered = pass.Render(commands);
    if (api == reshade::api::device_api::d3d12) {
      commands->barrier(target, reshade::api::resource_usage::render_target, reshade::api::resource_usage::present);
    }
    return rendered;
  }

  // Restore the original bindings before clone destruction. Null queue is
  // withdrawal only; caller keeps the queue and fallback views alive.
  static void RestoreSourceBindings(reshade::api::command_queue* queue) {
    if (queue == nullptr) return;
    auto* commands = queue->get_immediate_command_list();
    if (commands == nullptr) return;
    auto targets = GetRenderTargets(commands);
    if (targets.empty()) return;
    std::vector<reshade::api::resource_view> originals(targets.begin(), targets.end());
    const auto restore = [](reshade::api::resource_view view) {
      if (view.handle == 0u) return view;
      resource::GetResourceViewInfo(view, [&](const auto& info) {
        if (!info.destroyed && info.is_clone && info.fallback.handle != 0u) {
          view = info.fallback;
        }
      });
      return view;
    };
    for (auto& target : originals) {
      target = restore(target);
    }
    if (commands->get_device()->get_api() == reshade::api::device_api::opengl) {
      commands->bind_render_targets_and_depth_stencil(static_cast<uint32_t>(originals.size()), originals.data(), {});
    } else {
      commands->bind_render_targets_and_depth_stencil(static_cast<uint32_t>(originals.size()), originals.data(),
                                                    restore(GetDepthStencil(commands)));
    }
    queue->flush_immediate_command_list();
  }
};

}  // namespace renodx::utils::swapchain
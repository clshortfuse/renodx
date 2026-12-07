/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstdint>

#include <renodx/mods/streamline/embed/shaders.h>

#include "../../utils/device_proxy.hpp"
#include "../../utils/render.hpp"
#include "../streamline.hpp"

namespace renodx::mods::dlss {

struct D3D11FrameInputs {
  std::array<utils::device_proxy::ProxySharedResourcePair, 3> pairs = {};
  reshade::api::resource_view oriented_color = {};
  utils::render::RenderPass pass;

  [[nodiscard]] bool TryAllocate(reshade::api::device* device, uint32_t width, uint32_t height) {
    using namespace reshade::api;
    constexpr auto usage = resource_usage::shader_resource | resource_usage::unordered_access;
    constexpr std::array formats = {format::r32_float, format::r16g16_float, format::r8_unorm};
    for (size_t i = 0; i < formats.size(); ++i) {
      if (!utils::device_proxy::AccessProxySharedResourcePair(device,
              resource_desc(width, height, 1, 1, formats[i], 1, memory_heap::gpu_only, usage),
              resource_usage::general, &pairs[i], [](const auto&) {})
          || !device->create_resource_view(pairs[i].host_shared_resource, resource_usage::unordered_access,
                                           resource_view_desc(formats[i]), &uavs[i])) {
        reshade::log::message(reshade::log::level::error, "DLSS-G: could not allocate shared temporal input or write view.");
        return false;
      }
    }
    constexpr auto color_format = format::r16g16b16a16_float;
    if (!device->create_resource(resource_desc(width, height, 1, 1, color_format, 1, memory_heap::gpu_only, usage),
                                 nullptr, resource_usage::general, &oriented_texture)
        || !device->create_resource_view(oriented_texture, resource_usage::unordered_access, resource_view_desc(color_format), &uavs[3])
        || !device->create_resource_view(oriented_texture, resource_usage::shader_resource, resource_view_desc(color_format), &oriented_color)) {
      reshade::log::message(reshade::log::level::error, "DLSS-G: could not allocate oriented HUD-less texture or views.");
      return false;
    }
    pass.pipeline_subobjects.compute_shader = __streamline_temporal_inputs;
    pass.unordered_access_slots.views.assign(uavs.begin(), uavs.end());
    pass.dispatch_group_counts = {(width + 7) / 8, (height + 7) / 8, 1};
    return true;
  }

  [[nodiscard]] bool TryRelease() {
    if (!streamline::TryWaitForD3D11FrameInputRelease()) return false;
    if (auto* device = pairs.front().host_device) {
      pass.DestroyAll(device);
      for (auto& view : uavs) {
        if (view.handle) {
          device->destroy_resource_view(view);
          view = {};
        }
      }
      if (oriented_color.handle) {
        device->destroy_resource_view(oriented_color);
        oriented_color = {};
      }
      if (oriented_texture.handle) {
        device->destroy_resource(oriented_texture);
        oriented_texture = {};
      }
    }
    pass = {};
    for (auto& pair : pairs) {
      if (pair.host_device) {
        utils::device_proxy::ReleaseProxySharedResourcePair(&pair);
      }
    }
    return true;
  }

 private:
  std::array<reshade::api::resource_view, 4> uavs = {};
  reshade::api::resource oriented_texture = {};
};

}  // namespace renodx::mods::dlss

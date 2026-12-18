/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <cstdint>

#include <renodx/mods/streamline/embed/shaders.h>

#include "../../utils/device_proxy.hpp"
#include "../../utils/log.hpp"
#include "../../utils/render.hpp"
#include "../streamline.hpp"

namespace renodx::mods::dlss {

struct D3D11TemporalInputs {
  static constexpr std::array FORMATS = {reshade::api::format::r32_float, reshade::api::format::r16g16_float,
                                         reshade::api::format::r8_unorm};
  std::array<utils::device_proxy::ProxySharedResourcePair, FORMATS.size()> pairs = {};
  uint32_t width = 0u;
  uint32_t height = 0u;

  [[nodiscard]] bool Matches(reshade::api::device* device, uint32_t w, uint32_t h, bool coverage) const {
    return pairs[0].host_device == device && width == w && height == h
           && (pairs[2].host_shared_resource.handle != 0u) == coverage;
  }

  // Retire the old set and drop its views before changing dimensions or coverage.
  [[nodiscard]] bool TryAllocatePairs(reshade::api::device* device, uint32_t w, uint32_t h, bool coverage) {
    using namespace reshade::api;
    assert(pairs[0].host_device == nullptr);
    constexpr auto usage = resource_usage::shader_resource | resource_usage::unordered_access | resource_usage::copy_dest;
    const size_t count = (coverage ? pairs.size() : 2u);
    for (size_t i = 0; i < count; ++i) {
      if (!utils::device_proxy::AccessProxySharedResourcePair(
              device, resource_desc(w, h, 1, 1, FORMATS[i], 1, memory_heap::gpu_only, usage),
              resource_usage::general, &pairs[i], [](const auto&) {})) {
        utils::log::e("DLSS-G: shared temporal input allocation failed, slot=", i, " size=", w, "x", h);
        ReleasePairs();
        assert(false && "Required DLSS-G shared temporal input allocation failed");
        return false;
      }
    }
    width = w;
    height = h;
    return true;
  }

  void Bind(streamline::FrameInput* frame) const {
    frame->device = pairs[0].proxy_device;
    frame->depth = pairs[0].proxy_shared_resource;
    frame->motion_vectors = pairs[1].proxy_shared_resource;
    frame->ui_alpha = pairs[2].proxy_shared_resource;
  }

  void ReleasePairs() {
    for (auto& pair : pairs) {
      if (pair.host_device != nullptr) {
        utils::device_proxy::ReleaseProxySharedResourcePair(&pair);
      }
    }
    width = 0u;
    height = 0u;
  }
};

struct D3D11FrameInputs : D3D11TemporalInputs {
  reshade::api::resource_view oriented_color = {};
  utils::render::RenderPass pass;

  [[nodiscard]] bool TryAllocate(reshade::api::device* device, uint32_t width, uint32_t height, bool coverage = true) {
    using namespace reshade::api;
    constexpr auto usage = resource_usage::shader_resource | resource_usage::unordered_access;
    if (!TryAllocatePairs(device, width, height, coverage)) return false;
    for (size_t i = 0; i < pairs.size(); ++i) {
      if (!pairs[i].host_shared_resource.handle) continue;
      if (!device->create_resource_view(pairs[i].host_shared_resource, resource_usage::unordered_access,
                                        resource_view_desc(FORMATS[i]), &uavs[i])) {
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
    ReleasePairs();
    return true;
  }

 private:
  std::array<reshade::api::resource_view, 4> uavs = {};
  reshade::api::resource oriented_texture = {};
};

}  // namespace renodx::mods::dlss

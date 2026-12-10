/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>
#include <span>

#include <include/reshade.hpp>

#include "../../utils/log.hpp"

// The injected cbuffer must stay out of DXR local root signatures: the DXR spec forbids a register in both a global and
// a local one, so CreateStateObject would fail at launch, and a local one also lays out the game's shader records.
// ReShade exposes neither root signature flags nor local subobjects, so local layouts are recognized by binding only
// register space 1, which this engine uses for nothing else.
namespace hitmanwoa::pipeline_layouts {
namespace internal {

constexpr uint32_t LOCAL_ROOT_SIGNATURE_SPACE = 1;

// Local: at least one binding, and all of them in the local space.
static bool IsLocalRootSignature(std::span<const reshade::api::pipeline_layout_param> params) {
  using reshade::api::pipeline_layout_param_type;

  bool has_binding = false;
  const auto in_local_space = [&has_binding](uint32_t space) {
    has_binding = true;
    return space == LOCAL_ROOT_SIGNATURE_SPACE;
  };

  for (const auto& param : params) {
    switch (param.type) {
      case pipeline_layout_param_type::push_constants:
        if (!in_local_space(param.push_constants.dx_register_space)) return false;
        break;
      case pipeline_layout_param_type::push_descriptors:
        if (!in_local_space(param.push_descriptors.dx_register_space)) return false;
        break;
      case pipeline_layout_param_type::descriptor_table:
      case pipeline_layout_param_type::push_descriptors_with_ranges:
        for (const auto& range : std::span(param.descriptor_table.ranges, param.descriptor_table.count)) {
          if (!in_local_space(range.dx_register_space)) return false;
        }
        break;
      case pipeline_layout_param_type::descriptor_table_with_static_samplers:
      case pipeline_layout_param_type::push_descriptors_with_static_samplers:
        for (const auto& range : std::span(param.descriptor_table_with_static_samplers.ranges,
                                           param.descriptor_table_with_static_samplers.count)) {
          if (!in_local_space(range.dx_register_space)) return false;
        }
        break;
      default:
        break;
    }
  }
  return has_binding;
}

}  // namespace internal

// The game is D3D12 only; other APIs belong to overlays and must keep their layouts untouched.
static bool OnCreatePipelineLayout(
    reshade::api::device* device, std::span<reshade::api::pipeline_layout_param> params) {
  if (device->get_api() != reshade::api::device_api::d3d12) return false;
  if (!internal::IsLocalRootSignature(params)) return true;

  renodx::utils::log::i("hitmanwoa: not injecting into a DXR local root signature (", params.size(), " parameters)");
  return false;
}

// Declines the layouts creation declined; the shader module warns about one it is asked to finish without having
// changed it.
static bool OnInitPipelineLayout(
    reshade::api::device* device,
    reshade::api::pipeline_layout /*layout*/,
    std::span<const reshade::api::pipeline_layout_param> params) {
  return device->get_api() == reshade::api::device_api::d3d12 && !internal::IsLocalRootSignature(params);
}

}  // namespace hitmanwoa::pipeline_layouts

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11_1.h>
#include <wrl/client.h>

#include <cstdint>
#include <cstring>
#include <span>
#include <system_error>

#include "../constants.hpp"
#include "../state.hpp"

namespace renodx::utils::dlss::capture {

class D3D11PixelConstants {
 public:
  /// Copies a bound PS or VS float range from the CPU shadow. Enable
  /// constants::capture_constant_buffers before constants::Use. The caller serializes Copy and Reset.
  [[nodiscard]] bool Copy(
      reshade::api::command_list* command_list,
      uint32_t slot,
      uint32_t first_float,
      std::span<float> output,
      reshade::api::shader_stage stage = reshade::api::shader_stage::pixel) {
    if (command_list->get_device()->get_api() != reshade::api::device_api::d3d11) return false;
    if (stage != reshade::api::shader_stage::pixel && stage != reshade::api::shader_stage::vertex) return false;
    auto* native = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(command_list->get_native()));
    if (context.Get() != native) {
      context = native;
      context1.Reset();
      context.As(&context1);
    }
    Microsoft::WRL::ComPtr<ID3D11Buffer> buffer;
    UINT first_constant = 0;
    UINT constant_count = 0;
    if (context1 != nullptr) {
      if (stage == reshade::api::shader_stage::pixel) {
        context1->PSGetConstantBuffers1(slot, 1, buffer.GetAddressOf(), &first_constant, &constant_count);
      } else {
        context1->VSGetConstantBuffers1(slot, 1, buffer.GetAddressOf(), &first_constant, &constant_count);
      }
    } else {
      if (stage == reshade::api::shader_stage::pixel) {
        context->PSGetConstantBuffers(slot, 1, buffer.GetAddressOf());
      } else {
        context->VSGetConstantBuffers(slot, 1, buffer.GetAddressOf());
      }
    }
    if (buffer == nullptr) return false;
    const uint64_t relative_offset = static_cast<uint64_t>(first_float) * sizeof(float);
    if (context1 != nullptr) {
      const uint64_t bound_bytes = static_cast<uint64_t>(constant_count) * 16;
      if (relative_offset > bound_bytes || output.size_bytes() > bound_bytes - relative_offset) return false;
    }
    const auto bytes = constants::GetResourceCache(command_list->get_device(),
                                                  {static_cast<uint64_t>(reinterpret_cast<uintptr_t>(buffer.Get()))});
    const uint64_t offset = (static_cast<uint64_t>(first_constant) * 16) + relative_offset;
    if (bytes.empty() || offset > bytes.size() || output.size_bytes() > bytes.size() - offset) return false;
    if (!output.empty()) {
      std::memcpy(output.data(), bytes.data() + offset, output.size_bytes());
    }
    return true;
  }

  void Reset() {
    context1.Reset();
    context.Reset();
  }

 private:
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> context;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext1> context1;
};

// The caller owns both handles. Publish neither until the typed view exists.
inline void CreateSnapshot(reshade::api::device* device, const reshade::api::resource_desc& source,
                           reshade::api::format view_format, reshade::api::resource* texture,
                           reshade::api::resource_view* view) {
  using namespace reshade::api;
  constexpr auto usage = resource_usage::copy_dest | resource_usage::shader_resource;
  reshade::api::resource replacement = {};
  if (!device->create_resource(resource_desc(source.texture.width, source.texture.height, 1, 1, source.texture.format,
                                              1, memory_heap::gpu_only, usage),
                               nullptr, resource_usage::general, &replacement)) {
    throw std::system_error(std::make_error_code(std::errc::io_error), "DLSS capture: allocate input texture");
  }
  resource_view replacement_view = {};
  if (!device->create_resource_view(replacement, resource_usage::shader_resource, resource_view_desc(view_format), &replacement_view)) {
    device->destroy_resource(replacement);
    throw std::system_error(std::make_error_code(std::errc::io_error), "DLSS capture: create input view");
  }
  *texture = replacement;
  *view = replacement_view;
}

// One owner per temporal input. Immediate-context ordering preserves the copied
// version even when the engine immediately recycles its temporary source.
// A rejected capture leaves the last successful copy and its frame index intact.
class D3D11Texture {
 public:
  [[nodiscard]] bool CaptureShaderResource(
      reshade::api::command_list* command_list,
      reshade::api::shader_stage stage,
      uint32_t slot,
      uint64_t frame_index) {
    if (command_list->get_device()->get_api() != reshade::api::device_api::d3d11) return false;
    const auto view = state::GetBoundResourceView(
        command_list, stage, reshade::api::descriptor_type::shader_resource_view, slot, 0);
    return CopyView(command_list, view, frame_index);
  }

  [[nodiscard]] bool CaptureRenderTarget(
      reshade::api::command_list* command_list,
      uint32_t slot,
      uint64_t frame_index) {
    if (command_list->get_device()->get_api() != reshade::api::device_api::d3d11) return false;
    return CopyView(command_list, state::GetRenderTarget(command_list, slot), frame_index);
  }

  [[nodiscard]] reshade::api::resource Resource() const {
    return {static_cast<uint64_t>(reinterpret_cast<uintptr_t>(texture.Get()))};
  }

  [[nodiscard]] reshade::api::resource_view View() const {
    return {static_cast<uint64_t>(reinterpret_cast<uintptr_t>(shader_resource_view.Get()))};
  }

  /// Valid only while View() is non-null; zero is a valid capture index.
  [[nodiscard]] uint64_t FrameIndex() const { return captured_frame; }
  [[nodiscard]] uint32_t Width() const { return description.texture.width; }
  [[nodiscard]] uint32_t Height() const { return description.texture.height; }
  [[nodiscard]] bool OwnsDevice(reshade::api::device* device) const { return owner == device; }

  // Call when the owning device is destroyed, before releasing that owner.
  void Reset() {
    shader_resource_view.Reset();
    texture.Reset();
    description = {};
    captured_frame = 0;
    owner = nullptr;
  }

 private:
  [[nodiscard]] bool CopyView(
      reshade::api::command_list* command_list,
      reshade::api::resource_view view,
      uint64_t frame_index) {
    if (!view.handle) return false;
    auto* device = command_list->get_device();
    const auto source = device->get_resource_from_view(view);
    const auto desc = device->get_resource_desc(source);
    if (desc.type != reshade::api::resource_type::texture_2d || desc.texture.levels != 1u
        || desc.texture.depth_or_layers != 1u || desc.texture.samples != 1u) return false;
    const auto view_format = device->get_resource_view_desc(view).format;
    if (owner != device || Width() != desc.texture.width || Height() != desc.texture.height
        || description.texture.format != desc.texture.format || shader_view_format != view_format) {
      reshade::api::resource replacement = {};
      reshade::api::resource_view replacement_view = {};
      CreateSnapshot(device, desc, view_format, &replacement, &replacement_view);
      // D3D11 handles own one COM reference each; preserve this owner's copy semantics.
      texture.Attach(reinterpret_cast<ID3D11Texture2D*>(static_cast<uintptr_t>(replacement.handle)));
      shader_resource_view.Attach(reinterpret_cast<ID3D11ShaderResourceView*>(static_cast<uintptr_t>(replacement_view.handle)));
      description = desc;
      shader_view_format = view_format;
      owner = device;
    }
    command_list->copy_resource(source, Resource());
    captured_frame = frame_index;
    return true;
  }

  Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view;
  reshade::api::format shader_view_format = reshade::api::format::unknown;
  reshade::api::resource_desc description = {};
  uint64_t captured_frame = 0;
  reshade::api::device* owner = nullptr;
};

}  // namespace renodx::utils::dlss::capture

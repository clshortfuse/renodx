/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11_1.h>
#include <wrl/client.h>

#include <array>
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
    auto* native_view = reinterpret_cast<ID3D11ShaderResourceView*>(static_cast<uintptr_t>(view.handle));
    if (native_view == nullptr) return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC view_description = {};
    native_view->GetDesc(&view_description);
    return CopyView(command_list, native_view, view_description.Format, frame_index);
  }

  [[nodiscard]] bool CaptureRenderTarget(
      reshade::api::command_list* command_list,
      uint32_t slot,
      uint64_t frame_index) {
    if (command_list->get_device()->get_api() != reshade::api::device_api::d3d11) return false;
    if (slot >= D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT) return false;
    std::array<ID3D11RenderTargetView*, D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT> targets = {};
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(command_list->get_native()));
    context->OMGetRenderTargets(slot + 1u, targets.data(), nullptr);
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> native_view;
    native_view.Attach(targets[slot]);
    for (uint32_t index = 0; index < slot; ++index) {
      if (targets[index] != nullptr) {
        targets[index]->Release();
      }
    }
    if (native_view == nullptr) return false;
    D3D11_RENDER_TARGET_VIEW_DESC view_description = {};
    native_view->GetDesc(&view_description);
    return CopyView(command_list, native_view.Get(), view_description.Format, frame_index);
  }

  [[nodiscard]] reshade::api::resource Resource() const {
    return {static_cast<uint64_t>(reinterpret_cast<uintptr_t>(texture.Get()))};
  }

  [[nodiscard]] reshade::api::resource_view View() const {
    return {static_cast<uint64_t>(reinterpret_cast<uintptr_t>(shader_resource_view.Get()))};
  }

  /// Valid only while View() is non-null; zero is a valid capture index.
  [[nodiscard]] uint64_t FrameIndex() const { return captured_frame; }
  [[nodiscard]] uint32_t Width() const { return description.Width; }
  [[nodiscard]] uint32_t Height() const { return description.Height; }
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
      ID3D11View* view,
      DXGI_FORMAT view_format,
      uint64_t frame_index) {
    Microsoft::WRL::ComPtr<ID3D11Resource> source;
    view->GetResource(source.GetAddressOf());
    Microsoft::WRL::ComPtr<ID3D11Texture2D> source_texture;
    if (FAILED(source.As(&source_texture))) return false;
    D3D11_TEXTURE2D_DESC source_description = {};
    source_texture->GetDesc(&source_description);
    if (source_description.MipLevels != 1 || source_description.ArraySize != 1
        || source_description.SampleDesc.Count != 1) return false;

    if (texture == nullptr || owner != command_list->get_device() || description.Width != source_description.Width
        || description.Height != source_description.Height || description.Format != source_description.Format
        || shader_view_format != view_format) {
      const D3D11_TEXTURE2D_DESC new_description = {
          .Width = source_description.Width,
          .Height = source_description.Height,
          .MipLevels = 1,
          .ArraySize = 1,
          .Format = source_description.Format,
          .SampleDesc = {.Count = 1, .Quality = 0},
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = D3D11_BIND_SHADER_RESOURCE,
      };
      auto* device = reinterpret_cast<ID3D11Device*>(static_cast<uintptr_t>(command_list->get_device()->get_native()));
      Microsoft::WRL::ComPtr<ID3D11Texture2D> new_texture;
      const HRESULT result = device->CreateTexture2D(&new_description, nullptr, new_texture.GetAddressOf());
      if (FAILED(result)) {
        throw std::system_error(static_cast<int>(result), std::system_category(),
                                "DLSS capture: allocate owned D3D11 input texture");
      }
      const D3D11_SHADER_RESOURCE_VIEW_DESC view_description = {
          .Format = view_format,
          .ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D,
          .Texture2D = {.MostDetailedMip = 0, .MipLevels = 1},
      };
      Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> new_view;
      const HRESULT view_result = device->CreateShaderResourceView(new_texture.Get(), &view_description, new_view.GetAddressOf());
      if (FAILED(view_result)) {
        throw std::system_error(static_cast<int>(view_result), std::system_category(),
                                "DLSS capture: create owned D3D11 input view");
      }
      texture.Swap(new_texture);
      shader_resource_view.Swap(new_view);
      description = new_description;
      shader_view_format = view_format;
      owner = command_list->get_device();
    }
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(command_list->get_native()));
    context->CopyResource(texture.Get(), source_texture.Get());
    captured_frame = frame_index;
    return true;
  }

  Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> shader_resource_view;
  DXGI_FORMAT shader_view_format = DXGI_FORMAT_UNKNOWN;
  D3D11_TEXTURE2D_DESC description = {};
  uint64_t captured_frame = 0;
  reshade::api::device* owner = nullptr;
};

}  // namespace renodx::utils::dlss::capture

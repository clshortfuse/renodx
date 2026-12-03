/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

namespace renodx::utils::dlss::d3d11 {

/// Match the resource format, not its view format. Zero dimensions are unconstrained.
/// On success, retain the original single-subresource texture; this does not copy its pixels.
[[nodiscard]] inline bool GetTexture2D(ID3D11View* view, DXGI_FORMAT format, uint32_t width, uint32_t height,
                                       Microsoft::WRL::ComPtr<ID3D11Texture2D>* texture) {
  assert(texture != nullptr);
  if (view == nullptr || texture == nullptr) return false;
  Microsoft::WRL::ComPtr<ID3D11Resource> resource;
  view->GetResource(resource.GetAddressOf());
  Microsoft::WRL::ComPtr<ID3D11Texture2D> candidate;
  if (FAILED(resource.As(&candidate))) return false;
  D3D11_TEXTURE2D_DESC desc = {};
  candidate->GetDesc(&desc);
  if (desc.Format != format || (width != 0u && desc.Width != width) || (height != 0u && desc.Height != height)
      || desc.MipLevels != 1u || desc.ArraySize != 1u || desc.SampleDesc.Count != 1u) return false;
  *texture = std::move(candidate);
  return true;
}

class Preprocessor {
 public:
  /// Use the same conversion shader until Reset. Resources are cached by device and extent.
  [[nodiscard]] bool TryPrepareMotion(
      ID3D11Device* device,
      uint32_t width,
      uint32_t height,
      std::span<const uint8_t> shader,
      bool* recreated = nullptr) {
    if (recreated != nullptr) *recreated = false;
    if (device == nullptr || width == 0u || height == 0u
        || shader.empty()) {
      return false;
    }
    if (motion != nullptr && this->device.Get() == device && this->width == width && this->height == height) {
      return true;
    }

    Reset();
    this->device = device;
    this->width = width;
    this->height = height;
    if (FAILED(device->CreateComputeShader(
            shader.data(),
            shader.size(),
            nullptr,
            &motion_shader))) {
      Reset();
      return false;
    }

    const D3D11_BUFFER_DESC constant_desc = {
        .ByteWidth = 16u,
        .Usage = D3D11_USAGE_DEFAULT,
        .BindFlags = D3D11_BIND_CONSTANT_BUFFER,
    };
    if (FAILED(device->CreateBuffer(
            &constant_desc,
            nullptr,
            &motion_constants))) {
      Reset();
      return false;
    }

    D3D11_TEXTURE2D_DESC texture_desc = {
        .Width = width,
        .Height = height,
        .MipLevels = 1u,
        .ArraySize = 1u,
        .Format = DXGI_FORMAT_R16G16_FLOAT,
        .SampleDesc = {1u, 0u},
        .Usage = D3D11_USAGE_DEFAULT,
        .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS,
    };
    if (FAILED(device->CreateTexture2D(&texture_desc, nullptr, &motion))
        || FAILED(device->CreateUnorderedAccessView(
            motion.Get(),
            nullptr,
            &motion_uav))) {
      Reset();
      return false;
    }

    if (recreated != nullptr) *recreated = true;
    return true;
  }

  /// The caller owns compute-state restoration. Uses CS b0, t0 and u0 on the prepared device.
  [[nodiscard]] bool TryRunMotion(
      ID3D11DeviceContext* context,
      ID3D11ShaderResourceView* source_motion,
      float jitter_x,
      float jitter_y) {
    if (context == nullptr || source_motion == nullptr
        || motion_shader == nullptr || motion_constants == nullptr || motion_uav == nullptr) {
      return false;
    }

    struct MotionConstants {
      uint32_t width;
      uint32_t height;
      float jitter_x;
      float jitter_y;
    };
    const MotionConstants constants = {
        .width = width,
        .height = height,
        .jitter_x = jitter_x,
        .jitter_y = jitter_y,
    };
    context->UpdateSubresource(
        motion_constants.Get(),
        0u,
        nullptr,
        &constants,
        0u,
        0u);

    ID3D11Buffer* constant_buffer = motion_constants.Get();
    ID3D11UnorderedAccessView* output_motion = motion_uav.Get();
    context->CSSetShader(motion_shader.Get(), nullptr, 0u);
    context->CSSetConstantBuffers(0u, 1u, &constant_buffer);
    context->CSSetShaderResources(0u, 1u, &source_motion);
    context->CSSetUnorderedAccessViews(0u, 1u, &output_motion, nullptr);
    context->Dispatch((width + 7u) / 8u, (height + 7u) / 8u, 1u);

    ID3D11ShaderResourceView* null_srv = nullptr;
    ID3D11UnorderedAccessView* null_uav = nullptr;
    context->CSSetShaderResources(0u, 1u, &null_srv);
    context->CSSetUnorderedAccessViews(0u, 1u, &null_uav, nullptr);

    context->CSSetShader(nullptr, nullptr, 0u);
    return true;
  }

  void Reset() noexcept {
    device.Reset();
    motion_shader.Reset();
    motion_constants.Reset();
    motion.Reset();
    motion_uav.Reset();
    width = 0u;
    height = 0u;
  }

  [[nodiscard]] ID3D11Texture2D* GetMotion() const noexcept {
    return motion.Get();
  }

 private:
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  Microsoft::WRL::ComPtr<ID3D11ComputeShader> motion_shader;
  Microsoft::WRL::ComPtr<ID3D11Buffer> motion_constants;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> motion;
  Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> motion_uav;
  uint32_t width = 0u;
  uint32_t height = 0u;
};

}  // namespace renodx::utils::dlss::d3d11

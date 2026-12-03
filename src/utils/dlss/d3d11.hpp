/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11_1.h>
#include <wrl/client.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

namespace renodx::utils::dlss::d3d11 {

class ComputeState {
 public:
  explicit ComputeState(ID3D11DeviceContext* context) : context(context) {
    if (context == nullptr) return;
    Microsoft::WRL::ComPtr<ID3D11Device> device;
    context->GetDevice(&device);
    if (device->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_1) {
      uav_count = D3D11_1_UAV_SLOT_COUNT;
    }
    context->CSGetShader(&shader, class_instances.data(), &class_count);
    D3D11_FEATURE_DATA_D3D11_OPTIONS options = {};
    if (SUCCEEDED(device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options)))
        && options.ConstantBufferOffsetting && SUCCEEDED(context->QueryInterface(IID_PPV_ARGS(&context1)))) {
      context1->CSGetConstantBuffers1(0u, constant_buffers.size(), constant_buffers.data(),
                                      first_constants.data(), constant_counts.data());
    } else {
      context->CSGetConstantBuffers(0u, constant_buffers.size(), constant_buffers.data());
    }
    context->CSGetShaderResources(
        0u,
        static_cast<uint32_t>(shader_resources.size()),
        shader_resources.data());
    context->CSGetSamplers(
        0u,
        static_cast<uint32_t>(samplers.size()),
        samplers.data());
    context->CSGetUnorderedAccessViews(
        0u,
        uav_count,
        unordered_access_views.data());
  }

  ComputeState(const ComputeState&) = delete;
  ComputeState& operator=(const ComputeState&) = delete;

  ~ComputeState() {
    Restore();
    if (shader != nullptr) shader->Release();
    const auto release = [](const auto& values) {
      for (auto* value : values) {
        if (value != nullptr) {
          value->Release();
        }
      }
    };
    release(class_instances);
    release(constant_buffers);
    release(shader_resources);
    release(samplers);
    release(unordered_access_views);
  }

  [[nodiscard]] ID3D11ShaderResourceView* GetShaderResource(
      uint32_t slot) const noexcept {
    return slot < shader_resources.size() ? shader_resources[slot] : nullptr;
  }

  void Clear() {
    if (context == nullptr) return;
    static constexpr std::array<
        ID3D11Buffer*,
        D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT>
        NULL_BUFFERS = {};
    static constexpr std::array<
        ID3D11ShaderResourceView*,
        D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT>
        NULL_SRVS = {};
    static constexpr std::array<
        ID3D11SamplerState*,
        D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT>
        NULL_SAMPLERS = {};
    static constexpr std::array<
        ID3D11UnorderedAccessView*,
        D3D11_1_UAV_SLOT_COUNT>
        NULL_UAVS = {};
    context->CSSetShader(nullptr, nullptr, 0u);
    context->CSSetConstantBuffers(
        0u,
        static_cast<uint32_t>(NULL_BUFFERS.size()),
        NULL_BUFFERS.data());
    context->CSSetShaderResources(
        0u,
        static_cast<uint32_t>(NULL_SRVS.size()),
        NULL_SRVS.data());
    context->CSSetSamplers(
        0u,
        static_cast<uint32_t>(NULL_SAMPLERS.size()),
        NULL_SAMPLERS.data());
    context->CSSetUnorderedAccessViews(
        0u,
        uav_count,
        NULL_UAVS.data(),
        nullptr);
  }

  void Restore() {
    if (context == nullptr || restored) return;
    Clear();
    if (context1 != nullptr) {
      context1->CSSetConstantBuffers1(0u, constant_buffers.size(), constant_buffers.data(),
                                      first_constants.data(), constant_counts.data());
    } else {
      context->CSSetConstantBuffers(0u, constant_buffers.size(), constant_buffers.data());
    }
    context->CSSetShaderResources(
        0u,
        static_cast<uint32_t>(shader_resources.size()),
        shader_resources.data());
    context->CSSetSamplers(
        0u,
        static_cast<uint32_t>(samplers.size()),
        samplers.data());
    context->CSSetUnorderedAccessViews(
        0u,
        uav_count,
        unordered_access_views.data(),
        nullptr);
    context->CSSetShader(shader, class_instances.data(), class_count);
    restored = true;
  }

 private:
  ID3D11DeviceContext* context = nullptr;
  Microsoft::WRL::ComPtr<ID3D11DeviceContext1> context1;
  UINT uav_count = D3D11_PS_CS_UAV_REGISTER_COUNT;
  std::array<ID3D11ClassInstance*, D3D11_SHADER_MAX_INTERFACES> class_instances = {};
  UINT class_count = class_instances.size();
  std::array<UINT, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT> first_constants = {}, constant_counts = {};
  ID3D11ComputeShader* shader = nullptr;
  std::array<
      ID3D11Buffer*,
      D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT>
      constant_buffers = {};
  std::array<
      ID3D11ShaderResourceView*,
      D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT>
      shader_resources = {};
  std::array<
      ID3D11SamplerState*,
      D3D11_COMMONSHADER_SAMPLER_SLOT_COUNT>
      samplers = {};
  std::array<
      ID3D11UnorderedAccessView*,
      D3D11_1_UAV_SLOT_COUNT>
      unordered_access_views = {};
  bool restored = false;
};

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

  [[nodiscard]] bool TryPrepareExposure(
      ID3D11Texture2D* exposure_divisor, std::span<const uint8_t> shader) {
    if (device == nullptr || exposure_divisor == nullptr) return false;
    if (exposure_uav == nullptr) {
      const D3D11_TEXTURE2D_DESC desc = {
          .Width = 1u, .Height = 1u, .MipLevels = 1u, .ArraySize = 1u,
          .Format = DXGI_FORMAT_R16_FLOAT, .SampleDesc = {1u, 0u},
          .Usage = D3D11_USAGE_DEFAULT,
          .BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_UNORDERED_ACCESS,
      };
      if (FAILED(device->CreateComputeShader(shader.data(), shader.size(), nullptr, &exposure_shader))
          || FAILED(device->CreateTexture2D(&desc, nullptr, &exposure))
          || FAILED(device->CreateUnorderedAccessView(exposure.Get(), nullptr, &exposure_uav))) return false;
    }
    if (this->exposure_divisor.Get() == exposure_divisor
        && exposure_divisor_srv != nullptr) {
      return true;
    }

    exposure_divisor_srv.Reset();
    this->exposure_divisor = exposure_divisor;
    const D3D11_SHADER_RESOURCE_VIEW_DESC view_desc = {
        .Format = DXGI_FORMAT_R16_FLOAT,
        .ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D,
        .Texture2D = {
            .MostDetailedMip = 0u,
            .MipLevels = 1u,
        },
    };
    if (FAILED(device->CreateShaderResourceView(
            exposure_divisor,
            &view_desc,
            &exposure_divisor_srv))) {
      this->exposure_divisor.Reset();
      return false;
    }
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

  [[nodiscard]] bool TryRunExposure(ID3D11DeviceContext* context) {
    if (context == nullptr || exposure_shader == nullptr || exposure_divisor_srv == nullptr || exposure_uav == nullptr) return false;
    ID3D11ShaderResourceView* null_srv = nullptr;
    ID3D11UnorderedAccessView* null_uav = nullptr;
    ID3D11ShaderResourceView* divisor = exposure_divisor_srv.Get();
    ID3D11UnorderedAccessView* output_exposure = exposure_uav.Get();
    context->CSSetShader(exposure_shader.Get(), nullptr, 0u);
    context->CSSetShaderResources(0u, 1u, &divisor);
    context->CSSetUnorderedAccessViews(0u, 1u, &output_exposure, nullptr);
    context->Dispatch(1u, 1u, 1u);
    context->CSSetShaderResources(0u, 1u, &null_srv);
    context->CSSetUnorderedAccessViews(0u, 1u, &null_uav, nullptr);
    context->CSSetShader(nullptr, nullptr, 0u);
    return true;
  }

  void Reset() noexcept {
    device.Reset();
    motion_shader.Reset();
    exposure_shader.Reset();
    motion_constants.Reset();
    motion.Reset();
    motion_uav.Reset();
    exposure.Reset();
    exposure_uav.Reset();
    exposure_divisor.Reset();
    exposure_divisor_srv.Reset();
    width = 0u;
    height = 0u;
  }

  [[nodiscard]] ID3D11Texture2D* GetMotion() const noexcept {
    return motion.Get();
  }

  [[nodiscard]] ID3D11Texture2D* GetExposure() const noexcept {
    return exposure.Get();
  }

 private:
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  Microsoft::WRL::ComPtr<ID3D11ComputeShader> motion_shader;
  Microsoft::WRL::ComPtr<ID3D11ComputeShader> exposure_shader;
  Microsoft::WRL::ComPtr<ID3D11Buffer> motion_constants;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> motion;
  Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> motion_uav;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> exposure;
  Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> exposure_uav;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> exposure_divisor;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> exposure_divisor_srv;
  uint32_t width = 0u;
  uint32_t height = 0u;
};

}  // namespace renodx::utils::dlss::d3d11

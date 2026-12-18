/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11_1.h>
#include <wrl/client.h>

#include <array>
#include <bit>
#include <cassert>
#include <cstdint>
#include <span>
#include <utility>

#include "../render.hpp"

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

/// Shader bytecode must outlive the cached passes. The caller clears compute
/// bindings after each dispatch and restores the original state after evaluation.
class Preprocessor {
 public:
  Preprocessor() = default;
  Preprocessor(const Preprocessor&) = delete;
  Preprocessor& operator=(const Preprocessor&) = delete;
  ~Preprocessor() { Reset(); }

  [[nodiscard]] bool TryPrepareMotion(
      reshade::api::device* device,
      uint32_t width,
      uint32_t height,
      std::span<const uint8_t> shader,
      bool* recreated = nullptr) {
    if (recreated != nullptr) *recreated = false;
    if (device == nullptr || width == 0u || height == 0u || shader.empty()) return false;
    if (this->device == device && this->width == width && this->height == height) return true;

    Reset();
    if (!motion.TryCreate(device, width, height, reshade::api::format::r16g16_float, shader)) return false;
    this->device = device;
    this->width = width;
    this->height = height;
    motion.pass.dispatch_group_counts = {(width + 7u) / 8u, (height + 7u) / 8u, 1u};
    motion.pass.push_constants[{0u, 0u}] = motion_constants;
    if (recreated != nullptr) *recreated = true;
    return true;
  }

  [[nodiscard]] bool TryPrepareExposure(reshade::api::resource divisor, std::span<const uint8_t> shader) {
    if (device == nullptr || !divisor.handle || shader.empty()) return false;
    if (!exposure.resource.handle) {
      if (!exposure.TryCreate(device, 1u, 1u, reshade::api::format::r16_float, shader)) return false;
      exposure.pass.dispatch_group_counts = {1u, 1u, 1u};
    }
    if (exposure_divisor == divisor) return true;
    auto& view = exposure.pass.shader_resource_slots.views[0];
    if (view.handle) device->destroy_resource_view(view);
    view = {};
    exposure_divisor = {};
    if (!device->create_resource_view(
            divisor, reshade::api::resource_usage::shader_resource,
            reshade::api::resource_view_desc(reshade::api::resource_view_type::texture_2d,
                                             reshade::api::format::r16_float, 0u, 1u, 0u, 1u),
            &view)) return false;
    exposure_divisor = divisor;
    return true;
  }

  [[nodiscard]] bool TryRunMotion(reshade::api::command_list* commands, reshade::api::resource_view source_motion,
                                  float jitter_x, float jitter_y) {
    if (!source_motion.handle || commands == nullptr || commands->get_device() != device) return false;
    motion_constants = {std::bit_cast<float>(width), std::bit_cast<float>(height), jitter_x, jitter_y};
    motion.pass.shader_resource_slots.views[0] = source_motion;
    return motion.pass.Render(commands);
  }

  [[nodiscard]] bool TryRunExposure(reshade::api::command_list* commands) {
    return exposure_divisor.handle && commands != nullptr && commands->get_device() == device && exposure.pass.Render(commands);
  }

  void Reset() noexcept {
    if (device == nullptr) return;
    if (exposure_divisor.handle) device->destroy_resource_view(exposure.pass.shader_resource_slots.views[0]);
    exposure_divisor = {};
    exposure.Destroy(device);
    motion.Destroy(device);
    device = nullptr;
    width = height = 0u;
  }

  [[nodiscard]] reshade::api::resource GetMotion() const noexcept { return motion.resource; }
  [[nodiscard]] reshade::api::resource GetExposure() const noexcept { return exposure.resource; }

 private:
  struct Output {
    render::RenderPass pass;
    reshade::api::resource resource = {};
    reshade::api::resource_view uav = {};

    [[nodiscard]] bool TryCreate(reshade::api::device* device, uint32_t width, uint32_t height,
                                 reshade::api::format format, std::span<const uint8_t> shader) {
      using reshade::api::resource_usage;
      if (!device->create_resource(
              reshade::api::resource_desc(width, height, 1, 1, format, 1, reshade::api::memory_heap::gpu_only,
                                          resource_usage::shader_resource | resource_usage::unordered_access),
              nullptr, resource_usage::unordered_access, &resource)) return false;
      if (!device->create_resource_view(resource, resource_usage::unordered_access, reshade::api::resource_view_desc(format), &uav)) {
        Destroy(device);
        return false;
      }
      pass.pipeline_subobjects.compute_shader = shader;
      pass.shader_resource_slots.views.resize(1u);
      pass.unordered_access_slots.views = {uav};
      pass.revert_state_after_render = false;
      return true;
    }

    void Destroy(reshade::api::device* device) noexcept {
      if (!resource.handle) return;
      pass.DestroyAll(device);
      pass = {};
      if (uav.handle) device->destroy_resource_view(uav);
      device->destroy_resource(resource);
      uav = {};
      resource = {};
    }
  };

  reshade::api::device* device = nullptr;
  Output motion;
  Output exposure;
  reshade::api::resource exposure_divisor = {};
  std::array<float, 4> motion_constants = {};
  uint32_t width = 0u;
  uint32_t height = 0u;
};

}  // namespace renodx::utils::dlss::d3d11

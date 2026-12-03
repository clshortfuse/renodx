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

#include "../constants.hpp"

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

}  // namespace renodx::utils::dlss::capture

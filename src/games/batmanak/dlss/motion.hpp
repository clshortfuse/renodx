#pragma once

#include <cstdint>
#include <utility>

#include "../../../utils/dlss/d3d11.hpp"

namespace batmanak::dlss {

inline constexpr uint32_t MOTION_CAPTURE_SHADER = 0xF98BC308u;

struct CachedMotion {
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> view;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> resource;
  uint64_t present = 0u;

  // The late packing pass identifies the native velocity allocation. At the next
  // pre-DOF boundary, read that allocation's current contents, not last frame's copy.
  void Observe(ID3D11DeviceContext* context, uint64_t present_index) {
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> source;
    context->CSGetShaderResources(1u, 1u, source.GetAddressOf());
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    if (!renodx::utils::dlss::d3d11::GetTexture2D(source.Get(), DXGI_FORMAT_R16G16_FLOAT, 0u, 0u, &texture)) return;
    view = std::move(source);
    resource = std::move(texture);
    present = present_index;
  }

  [[nodiscard]] bool IsAvailableAtBoundary(uint64_t present_index) const {
    return resource != nullptr && present_index != 0u && present == present_index - 1u;
  }
};

}  // namespace batmanak::dlss

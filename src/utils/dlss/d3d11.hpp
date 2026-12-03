/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11.h>
#include <wrl/client.h>

#include <cassert>
#include <cstdint>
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

}  // namespace renodx::utils::dlss::d3d11

#pragma once

#include <d3d9.h>

#include <algorithm>
#include <array>
#include <span>
#include <type_traits>
#include <variant>
#include <vector>

#include "../../utils/state.hpp"

namespace hatintime {

struct DofPreparationPass {
  struct UserVertices { std::vector<unsigned char> bytes; UINT stride; };
  struct UserIndexed {
    UserVertices vertices;
    std::vector<unsigned char> indexes;
    UINT minimum, count;
    D3DFORMAT format;
  };

  struct DofPreparation {
    std::vector<DofPreparationPass> passes;

    void Capture(reshade::api::command_list* list, uint32_t hash, UINT count, bool indexed,
                 UINT stride, std::span<const unsigned char> vertices,
                 std::span<const unsigned char> indexes) {
      constexpr std::array<uint32_t, 8> sequence = {0x07AA8733, 0x09770847, 0x2397D4CF, 0x09770847,
                                                    0, 0x09770847, 0, 0x09770847};
      if (hash == sequence.front()) passes.clear();
      const bool filter = hash == 0xF03BDFBB || hash == 0x359755FA || hash == 0x7A2284AB || hash == 0xC6708BB0;
      if (!filter && (hash == 0 || std::ranges::find(sequence, hash) == sequence.end())) return;
      if (passes.size() == sequence.size() || sequence[passes.size()] != (filter ? 0u : hash)) {
        passes.clear();
        return;
      }
      if ((!indexed && !passes.empty()) || count != (indexed ? 6u : 3u)
          || (stride != 32 && stride != 48) || vertices.size() != (indexed ? 4u : 3u) * stride
          || indexes.size() != (indexed ? 6u * sizeof(uint16_t) : 0u)) {
        passes.clear();
        return;
      }
      for (size_t i = 0; i < indexes.size(); i += 2) {
        if (indexes[i] >= 4 || indexes[i + 1] != 0) {
          passes.clear();
          return;
        }
      }
      auto snapshot = renodx::utils::state::GetSnapshot(list);
      if (!snapshot || snapshot->GetPrimitiveTopology() != reshade::api::primitive_topology::triangle_list) {
        passes.clear();
        return;
      }
      UserVertices owned{{vertices.begin(), vertices.end()}, stride};
      if (indexed) {
        passes.push_back({std::move(*snapshot), D3DPT_TRIANGLELIST, 2,
                          UserIndexed{std::move(owned), {indexes.begin(), indexes.end()}, 0, 4, D3DFMT_INDEX16}});
      } else {
        passes.push_back({std::move(*snapshot), D3DPT_TRIANGLELIST, 1, std::move(owned)});
      }
    }

    HRESULT Replay(reshade::api::command_list* list, uint32_t motion_blur_hash, IDirect3DTexture9* resolved,
                   IDirect3DPixelShader9* depth_shader, const std::array<float, 4>& jitter_uv) {
      auto captured = std::move(passes);
      passes.clear();
      const bool complex = motion_blur_hash == 0x6B42306E && captured.size() == 2;
      if (!complex && (motion_blur_hash != 0xA49E8882 || captured.size() != 8)) return S_FALSE;
      if (!resolved || !depth_shader) return E_INVALIDARG;
      const auto prepared = captured.back().state.GetRenderTarget(0);
      const auto filtered = renodx::utils::state::GetBoundResourceView(list, reshade::api::shader_stage::pixel,
          reshade::api::descriptor_type::shader_resource_view, 3);
      if (!prepared.handle || !filtered.handle) return S_FALSE;
      auto* device = list->get_device();
      if (device->get_resource_from_view(prepared) != device->get_resource_from_view(filtered)) return S_FALSE;
      if (complex) {
        const auto taps = renodx::utils::state::GetBoundResourceView(list, reshade::api::shader_stage::pixel,
            reshade::api::descriptor_type::shader_resource_view, 2);
        if (!taps.handle || device->get_resource_from_view(taps) != device->get_resource_from_view(prepared)) return S_FALSE;
      }
      auto caller = renodx::utils::state::GetSnapshot(list);
      if (!caller) return E_UNEXPECTED;
      auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(list->get_native()));
      Microsoft::WRL::ComPtr<IDirect3DStateBlock9> native;
      HRESULT hr = host->CreateStateBlock(D3DSBT_ALL, &native);
      if (FAILED(hr)) return hr;
      for (const auto& pass : captured) {
        if (!pass.state.ApplyGraphics(true, list)) {
          hr = E_FAIL;
          break;
        }
        if (&pass == captured.data()) {
          hr = host->SetTexture(1, resolved);
          if (FAILED(hr)) break;
          hr = host->SetPixelShader(depth_shader);
          if (FAILED(hr)) break;
          hr = host->SetPixelShaderConstantF(220, jitter_uv.data(), 1);
          if (FAILED(hr)) break;
        }
        hr = pass.Replay(host);
        if (FAILED(hr)) break;
      }
      const bool restored = caller->ApplyGraphics(true, list);
      // The snapshot restores RT/DS; the native block also restores fixed-function and sampler state.
      const HRESULT native_hr = native->Apply();
      if (FAILED(native_hr)) return native_hr;
      if (!restored) return E_FAIL;
      return hr;
    }
  };

  renodx::utils::state::CommandListSnapshot state;
  D3DPRIMITIVETYPE topology;
  UINT primitive_count;
  std::variant<UserVertices, UserIndexed> geometry;

  HRESULT Replay(IDirect3DDevice9* device) const {
    return std::visit([&](const auto& draw) -> HRESULT {
      using T = std::decay_t<decltype(draw)>;
      if constexpr (std::is_same_v<T, UserVertices>) {
        return device->DrawPrimitiveUP(topology, primitive_count, draw.bytes.data(), draw.stride);
      } else {
        return device->DrawIndexedPrimitiveUP(topology, draw.minimum, draw.count, primitive_count,
            draw.indexes.data(), draw.format, draw.vertices.bytes.data(), draw.vertices.stride);
      }
    }, geometry);
  }
};

}  // namespace hatintime

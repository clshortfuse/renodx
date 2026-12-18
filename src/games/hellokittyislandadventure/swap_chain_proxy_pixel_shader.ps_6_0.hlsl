// CUSTOM: addon-owned final encoding for the D3D12 presentation proxy.
#include "./shared.h"

Texture2D<float4> source : register(t0);

float4 main(float4 position : SV_Position) : SV_Target {
  return float4(renodx::draw::SwapChainPass(source.Load(int3(int2(position.xy), 0)).rgb, position.xy), 1.f);
}
#include "./shared.h"

Texture2D<float4> source_texture : register(t0);

float4 main(float4 position : SV_Position) : SV_Target {
  float4 source_color = source_texture.Load(int3(int2(position.xy), 0));
  return float4(renodx::draw::SwapChainPass(source_color.rgb, position.xy), source_color.a);
}

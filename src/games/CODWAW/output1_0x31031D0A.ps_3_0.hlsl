// Call of Duty: World at War
// Main post-process color grade & HDR tonemapper (0x31031D0A).

#include "./waw_tonemap_common.hlsl"

sampler2D colorMapSampler : register(s0);

float4 colorTintBase  : register(c5);
float4 colorTintDelta : register(c6);
float4 colorBias      : register(c7);

struct PixelInput {
  float2 texCoord : TEXCOORD0;
};

float4 main(PixelInput input) : COLOR0 {
  float3 sampledColor = tex2D(colorMapSampler, input.texCoord).rgb;
  float3 mapped = RunWaWToneMap(sampledColor, colorTintBase, colorTintDelta, colorBias);
  return float4(mapped, 1.0f);
}

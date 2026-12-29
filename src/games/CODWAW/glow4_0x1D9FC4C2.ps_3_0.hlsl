// Call of Duty: World at War
// Alpha-blended post-process color grade / shellshock / motion-blur overlay (0x1D9FC4C2).
// Previously disabled with clip(-1.0f) because the original shader bypassed
// HDR tonemapping, paper-white scaling, and 2.2 encoding.
// Now runs the same tonemap pipeline as output1 (0x31031D0A) while preserving
// vertex tint (input.color.rgb) and output opacity (input.color.a).

#include "./waw_tonemap_common.hlsl"

sampler2D colorMapSampler : register(s0);

float4 colorTintBase  : register(c5);
float4 colorTintDelta : register(c6);
float4 colorBias      : register(c7);

struct PixelInput {
  float4 color    : COLOR0;
  float2 texCoord : TEXCOORD0;
};

float4 main(PixelInput input) : COLOR0 {
  float3 sampledColor = SafePositive(tex2D(colorMapSampler, input.texCoord).rgb)
                      * SafePositive(input.color.rgb);
  float3 mapped = RunWaWToneMap(sampledColor, colorTintBase, colorTintDelta, colorBias);
  return float4(mapped, SafeAlpha(input.color.a));
}

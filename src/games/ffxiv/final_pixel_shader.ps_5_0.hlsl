#include "./shared.h"

SamplerState sourceSampler_s : register(s0);
Texture2D<float4> sourceTexture : register(t0);

void main(
        float4 vpos : SV_Position,
        float2 texcoord : TEXCOORD,
    out float4 output : SV_Target0)
{
    float4 color = sourceTexture.Sample(sourceSampler_s, texcoord.xy);

    if (injectedData.toneMapType == 0) {
        color = saturate(color);
    }

    color.rgb = renodx::draw::SwapChainPass(color.rgb, texcoord.xy);
    output.rgba = color;
}

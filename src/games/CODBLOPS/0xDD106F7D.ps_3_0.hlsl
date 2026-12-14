// D3D9 readback blit that converts the HDR clone to sRGB.
sampler2D gSource : register(s0);

float3 LinearToSRGB(float3 linearColor) {
    linearColor = saturate(linearColor);
    const float3 low = linearColor * 12.92f;
    const float3 high = 1.055f * pow(linearColor, 1.0f / 2.4f) - 0.055f;
    const float3 useHigh = step(0.0031308f, linearColor);
    return lerp(low, high, useHigh);
}

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
    const float4 source = tex2D(gSource, texcoord);
    return float4(LinearToSRGB(source.rgb), saturate(source.a));
}

// World at War fullscreen bloom + god rays (original shader 0xCD4117DC).
// The original vertex shader supplies TEXCOORD0 only; this is not a particle.
sampler2D colorMapSampler : register(s0);
sampler2D godRaysSampler : register(s4);
float4 glowApply : register(c5);
// Matches shared.h / ShaderInjectData without importing the tone-map library.
float4 tonemapControls : register(c51);
float4 bloomControls : register(c59);

float SafePositive(float value) {
    return (value == value) ? min(max(value, 0.0f), 65504.0f) : 0.0f;
}

float3 SafePositive(float3 value) {
    return float3(SafePositive(value.r), SafePositive(value.g), SafePositive(value.b));
}

float4 main(float2 uv : TEXCOORD0) : COLOR0 {
    float3 bloom = SafePositive(tex2D(colorMapSampler, uv).rgb);
    float3 rays = SafePositive(tex2D(godRaysSampler, uv).rgb);
    float3 glow = bloom * SafePositive(glowApply.w)
                + rays * SafePositive(glowApply.z);

    // Vanilla uses native Screen blend; keep it unaltered except Bloom Strength.
    // HDR uses additive blend in 2.2-encoded space AFTER scene tone mapping, so
    // roll off high bloom peaks while preserving dim halos and RGB ratios so
    // blurred fire cannot push the already-tonemapped flame past Peak White.
    if (abs(tonemapControls.x) >= 0.5f) {
        float peak = max(glow.r, max(glow.g, glow.b));
        float shoulder = max(peak - 0.20f, 0.0f);
        float mappedPeak = 0.20f + shoulder / (1.0f + shoulder / 0.35f);
        glow *= (peak > 0.20f) ? mappedPeak / peak : 1.0f;
    }

    glow = SafePositive(glow * SafePositive(bloomControls.y));
    // Preserve original zero alpha. Bloom must not introduce scene opacity.
    return float4(glow, 0.0f);
}

#ifndef HITMANWOA_HDR_RESOLVE_HLSLI
#define HITMANWOA_HDR_RESOLVE_HLSLI

#include "../common.hlsli"

// Single source for the game's HDR_Resolve shaders, which encode the final image. Variant files set:
// HDR_RESOLVE_PC: the PC pixel shaders (HDR_ResolvePC_*_PS); 0 for the compute shaders (HDR_Resolve*_CS).
// HDR_RESOLVE_PQ: PQ output; 0 for SDR.
// HDR_RESOLVE_VR: the compute shaders' VR builds, on texture arrays.

#if !defined(HDR_RESOLVE_PC) || !defined(HDR_RESOLVE_PQ) || !defined(HDR_RESOLVE_VR)
#error "Set every HDR_RESOLVE_ define before including HDR_Resolve.hlsli."
#endif

struct S_cbHDRResolve {
  float4 vParams;
  float4x4 mContentToMonitor;
};

#if HDR_RESOLVE_VR
Texture2DArray<float4> mapTPC0 : register(t0);
#else
Texture2D<float4> mapTPC0 : register(t0);
#endif

#if !HDR_RESOLVE_PC
#if HDR_RESOLVE_VR
RWTexture2DArray<float4> uavHDRResolveOutput : register(u0);
#else
RWTexture2D<float4> uavHDRResolveOutput : register(u0);
#endif
#endif

cbuffer _cbHDRResolve : register(b5) {
  S_cbHDRResolve cbHDRResolve : packoffset(c0);
};

#if HDR_RESOLVE_PQ
// The game's values; renodx::color::BT709_TO_BT2020_MAT differs in the last digits.
static const float3x3 GAME_BT709_TO_BT2020_MAT = float3x3(
    0.6274039f, 0.32928303f, 0.043313067f,
    0.06909729f, 0.9195404f, 0.011362316f,
    0.01639144f, 0.088013306f, 0.89559525f);
#endif

// The output for every tone mapper but Vanilla, without the game's gamma or brightness settings. SDR displays are taken
// to decode with 2.2.
float4 ApplyRenoDXResolve(float4 color) {
#if HDR_RESOLVE_PQ
  // UI brightness arrives at GAME_HDR_BRIGHTNESS_SCALE and becomes PQ's paper white. Clipping in BT.2020 keeps colors
  // outside BT.709. The compute build's vanilla path skips the BT.2020 conversion; the mod's input is BT.709 either way.
  color.rgb /= GAME_HDR_BRIGHTNESS_SCALE;
  if (RENODX_SDR_EOTF_EMULATION != 0.f) {
    color.rgb = renodx::color::correct::GammaSafe(color.rgb);
  }
  float3 bt2020 = mul(GAME_BT709_TO_BT2020_MAT, color.rgb) * (RENODX_GRAPHICS_WHITE_NITS / 10000.f);
  return float4(renodx::color::pq::Encode(max(bt2020, 0.f)), 1.f);
#elif HDR_RESOLVE_PC
  // HDR_ResolvePC_GammaAdjust_PS reads the SDR post chain's sRGB encoding, which passes through with SDR EOTF emulation.
  if (RENODX_SDR_EOTF_EMULATION == 0.f) {
    color.rgb = renodx::color::gamma::EncodeSafe(renodx::color::srgb::DecodeSafe(color.rgb), 2.2f);
  }
  return float4(saturate(color.rgb), color.a);
#else
  // HDR_ResolveGamma22_CS reads the HDR post chain, linear with UI brightness at GAME_HDR_BRIGHTNESS_SCALE. Encoding
  // with sRGB is what emulates the SDR EOTF on a 2.2 display.
  color.rgb /= GAME_HDR_BRIGHTNESS_SCALE;
  if (RENODX_SDR_EOTF_EMULATION != 0.f) {
    color.rgb = renodx::color::srgb::EncodeSafe(color.rgb);
  } else {
    color.rgb = renodx::color::gamma::EncodeSafe(color.rgb, 2.2f);
  }
  return float4(saturate(color.rgb), color.a);
#endif
}

#if HDR_RESOLVE_PC

float4 main(noperspective float4 SV_Position: SV_Position) : SV_Target {
  float4 color = mapTPC0.Load(int3(uint2(SV_Position.xy), 0));

  [branch]
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    return ApplyRenoDXResolve(color);
  }

  // vParams.x is the game's gamma setting, vParams.y the PQ scale (1.0 = 10000 nits).
  float3 adjusted = pow(max(color.rgb, 0.f), cbHDRResolve.vParams.x);
#if HDR_RESOLVE_PQ
  // HDR_ResolvePC_PQ_PS
  float3 bt2020 = mul(GAME_BT709_TO_BT2020_MAT, adjusted);
  return float4(renodx::color::pq::Encode(abs(cbHDRResolve.vParams.y * bt2020)), 1.f);
#else
  // HDR_ResolvePC_GammaAdjust_PS
  return float4(saturate(adjusted), color.a);
#endif
}

#else

#if HDR_RESOLVE_PQ
// Up to one 8-bit step of noise either way on the PQ signal; vParams.y reseeds it.
float3 DitherPQ(float3 pq, uint2 pixel, float strength) {
  [branch]
  if (strength == 0.f) return pq;

  float2 position = cbHDRResolve.vParams.zw * float2(pixel);
  float seed = frac(cbHDRResolve.vParams.y * 10.f) + 1.f;
  float2 offset_a = seed * 0.11f;
  float2 offset_b = seed * 0.07f;
  float3 noise = float3(
      renodx::random::Generate(position + offset_a) + renodx::random::Generate(position + offset_b),
      renodx::random::Generate((position + 0.1f) + offset_a) + renodx::random::Generate((position + 0.1f) + offset_b),
      renodx::random::Generate((position + 0.14f) + offset_a) + renodx::random::Generate((position + 0.14f) + offset_b));
  return (saturate(1.f - pq) * ((noise * (1.f / 255.f)) - (1.f / 255.f)) * strength) + pq;
}
#endif

[numthreads(8, 8, 1)]
void main(
    uint3 SV_DispatchThreadID: SV_DispatchThreadID,
    uint3 SV_GroupID: SV_GroupID,
    uint3 SV_GroupThreadID: SV_GroupThreadID,
    uint SV_GroupIndex: SV_GroupIndex) {
#if HDR_RESOLVE_VR
  int3 coord = int3(SV_DispatchThreadID);
  float4 color = mapTPC0.Load(int4(coord, 0));
#else
  int2 coord = int2(SV_DispatchThreadID.xy);
  float4 color = mapTPC0.Load(int3(coord, 0));
#endif

  float4 output;
  [branch]
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    output = ApplyRenoDXResolve(color);
  } else {
#if HDR_RESOLVE_PQ
    // HDR_ResolvePQ_CS: PQ scaled by vParams.x, dithered, with no gamma and no BT.2020 conversion.
    float3 pq = renodx::color::pq::Encode(abs(cbHDRResolve.vParams.x * color.rgb));
    output = float4(DitherPQ(pq, SV_DispatchThreadID.xy, FX_DITHER_STRENGTH), 1.f);
#else
    // HDR_ResolveGamma22_CS: (color * mContentToMonitor - vParams.x) * vParams.y, then gamma 2.2.
    float3 monitor_color = mul(color.rgb, (float3x3)cbHDRResolve.mContentToMonitor);
    float3 scaled = max((monitor_color - cbHDRResolve.vParams.x) * cbHDRResolve.vParams.y, 0.f);
    // Double 1 / 2.2, as the game's; 1.f / 2.2f rounds one step lower.
    output = float4(pow(scaled, 1.0 / 2.2), color.a);
#endif
  }

  uavHDRResolveOutput[coord] = output;
}

#endif

#endif  // HITMANWOA_HDR_RESOLVE_HLSLI

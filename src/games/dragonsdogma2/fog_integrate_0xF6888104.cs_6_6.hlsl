#include "./shared.h"

Texture3D<float4> ShadedFogTexture : register(t0);

RWTexture3D<float4> RWVolumetricFogTexture : register(u0);

cbuffer VolumetricParams : register(b0) {
  float4 DepthDecodingParams : packoffset(c029.x);
  uint3 FrustumVolumeTextureSize : packoffset(c030.x);
  float3 InvFrustumVolumeTextureSize : packoffset(c031.x);
};

cbuffer VolumetricFogControlParams : register(b1) {
  float2 NearFadeParams : packoffset(c003.x);
};

SamplerState TrilinearClamp : register(s9, space32);

groupshared float4 gCachedShadedFogA[16];
groupshared float4 gCachedShadedFogB[16];

// Reconstructed from IntegrateCS (0xF6888104.cs_6_6.cso) DXIL disassembly
[numthreads(64, 1, 1)]
void main(
  uint3 SV_GroupID : SV_GroupID,
  uint3 SV_GroupThreadID : SV_GroupThreadID
) {
  uint tx = SV_GroupThreadID.x & 3u;
  uint ty = (SV_GroupThreadID.x >> 2u) & 3u;
  uint tz = (SV_GroupThreadID.x >> 4u) & 3u;
  uint idx = tx + ty * 4u;
  uint2 xy = uint2((SV_GroupID.x << 2u) | tx, (SV_GroupID.y << 2u) | ty);

  if (FrustumVolumeTextureSize.z == 0u) return;

  float4 accum = float4(0.0f, 0.0f, 0.0f, 1.0f);
  for (uint zBase = 0u; zBase < FrustumVolumeTextureSize.z; zBase += 4u) {
    uint z = zBase | tz;
    float fz = float(z);
    float3 uvw = float3(
        float(xy.x) * InvFrustumVolumeTextureSize.x,
        float(xy.y) * InvFrustumVolumeTextureSize.y,
        (fz + 0.5f) * InvFrustumVolumeTextureSize.z);

    float4 fog = ShadedFogTexture.SampleLevel(TrilinearClamp, uvw, 0.0f);
    // CUSTOM: Scale volumetric fog optical density and milky-white scattering brightness (1 = vanilla)
    float custom_fog_density = max(CUSTOM_FOG_DENSITY, 0.0f);
    float custom_fog_brightness = max(CUSTOM_FOG_BRIGHTNESS, 0.0f);
    fog.rgb *= custom_fog_density * custom_fog_brightness;
    fog.a *= custom_fog_density;

    float k = DepthDecodingParams.y * InvFrustumVolumeTextureSize.z;
    float sliceThick = DepthDecodingParams.x * (exp2(k * (fz + 1.0f)) - exp2(k * fz));
    float sliceTrans = exp2(fog.a * -1.4426950408889634f * sliceThick);
    float3 sliceScatter = (fog.a > 1e-5f) ? ((fog.rgb - sliceTrans * fog.rgb) / fog.a) : (fog.rgb * sliceThick);

    float4 cur = accum;
    if (tz == 0u) {
      cur = float4(accum.rgb + accum.a * sliceScatter, accum.a * sliceTrans);
      gCachedShadedFogA[idx] = cur;
    }
    GroupMemoryBarrierWithGroupSync();
    if (tz == 1u) {
      float4 prev = gCachedShadedFogA[idx];
      cur = float4(prev.rgb + prev.a * sliceScatter, prev.a * sliceTrans);
      gCachedShadedFogB[idx] = cur;
    }
    GroupMemoryBarrierWithGroupSync();
    if (tz == 2u) {
      float4 prev = gCachedShadedFogB[idx];
      cur = float4(prev.rgb + prev.a * sliceScatter, prev.a * sliceTrans);
      gCachedShadedFogA[idx] = cur;
    }
    GroupMemoryBarrierWithGroupSync();
    if (tz == 3u) {
      float4 prev = gCachedShadedFogA[idx];
      cur = float4(prev.rgb + prev.a * sliceScatter, prev.a * sliceTrans);
      gCachedShadedFogB[idx] = cur;
    }
    GroupMemoryBarrierWithGroupSync();

    float sliceDepth = DepthDecodingParams.x * exp2(DepthDecodingParams.y * fz * InvFrustumVolumeTextureSize.z) + DepthDecodingParams.z;
    float fade = saturate(exp2(NearFadeParams.y * -1.4426950408889634f * (sliceDepth - NearFadeParams.x)));
    RWVolumetricFogTexture[uint3(xy.x, xy.y, z)] = float4(cur.rgb * (1.0f - fade), lerp(cur.a, 1.0f, fade));

    accum = gCachedShadedFogB[idx];
  }
}

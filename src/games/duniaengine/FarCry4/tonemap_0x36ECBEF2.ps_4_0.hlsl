#include "../common.hlsl"


cbuffer CAdaptiveBloomParameterProvider : register(b0)
{
  float4 _ColorAdjustment : packoffset(c0);
  float4 _LoResTextureSize : packoffset(c1);
  float4 _LuminanceParams : packoffset(c2);
  float4 _SmallDepthUVScale : packoffset(c3);
  float4 _VignetteNoiseParams : packoffset(c4);
  float3 _BloomParams : packoffset(c5);
  float3 _ContrastData : packoffset(c6);
  float3 _OverlayColor : packoffset(c7);
  float _ColorRemapBlend : packoffset(c7.w);
  float _Saturation : packoffset(c8);
}

SamplerState ColorRemap0VolumeSampler__SampObj___s : register(s0);
SamplerState ColorRemap1VolumeSampler__SampObj___s : register(s1);
SamplerState PointTextureSampler__SampObj___s : register(s2);
SamplerState CombinedBloomSampler__SampObj___s : register(s3);
Texture3D<float4> ColorRemap0VolumeSampler__TexObj__ : register(t0);
Texture3D<float4> ColorRemap1VolumeSampler__TexObj__ : register(t1);
Texture2D<float4> PointTextureSampler__TexObj__ : register(t2);
Texture2D<float4> CombinedBloomSampler__TexObj__ : register(t3);


// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  float4 v2 : TEXCOORD1,
  uint v3 : SV_IsFrontFace0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = floor(v0.xy);
  r0.xy = (uint2)r0.xy;
  r0.x = mad((int)r0.x, 0x0019660d, (int)r0.y);
  r0.y = (uint)_VignetteNoiseParams.z;
  r0.x = (int)r0.x + (int)r0.y;
  r0.y = (int)r0.x ^ 61;
  r0.x = (uint)r0.x >> 16;
  r0.x = (int)r0.x ^ (int)r0.y;
  r0.x = (int)r0.x * 9;
  r0.y = (uint)r0.x >> 4;
  r0.x = (int)r0.y ^ (int)r0.x;
  r0.x = (int)r0.x * 0x27d4eb2d;
  r0.y = (uint)r0.x >> 15;
  r0.x = (int)r0.y ^ (int)r0.x;
  r0.x = (uint)r0.x;
  r0.x = r0.x * 4.65661287e-010 + -1;
  r0.yz = float2(-0.5,-0.5) + v2.xy;
  r0.y = dot(r0.yz, r0.yz);
  r0.y = 1 + -r0.y;
  r0.y = max(0, r0.y);
  r0.y = log2(r0.y);
  r0.y = _VignetteNoiseParams.x * r0.y * injectedData.fxVignette;
  r0.y = exp2(r0.y);
  r1.xyzw = PointTextureSampler__TexObj__.Sample(PointTextureSampler__SampObj___s, v2.xy).xyzw;
  r2.xyzw = CombinedBloomSampler__TexObj__.Sample(CombinedBloomSampler__SampObj___s, v1.zw).xyzw;
  r1.xyz = r2.xyz * _BloomParams.xxx * injectedData.fxBloom + r1.xyz;
  r0.yzw = r1.xyz * r0.yyy;
  // RenoDX: vanilla curve, saturation, sRGB encode and LUTs replaced
  // r1.xyz = r0.yzw * float3(9.77999973,9.77999973,9.77999973) + float3(4.80000019,4.80000019,4.80000019);
  // r1.xyz = r1.xyz * r0.yzw + float3(1.5,1.5,1.5);
  // r1.xyz = float3(1,1,1) / r1.xyz;
  // r2.xyz = r0.yzw * float3(10,10,10) + float3(1.29999995,1.29999995,1.29999995);
  // r0.yzw = r2.xyz * r0.yzw;
  // r0.yzw = saturate(r0.yzw * r1.xyz);
  // r1.x = dot(float3(0.308600008,0.609399974,0.0820000023), r0.yzw);
  // r0.yzw = -r1.xxx + r0.yzw;
  // r0.yzw = _Saturation * r0.yzw + r1.xxx;
  // r1.xyz = log2(abs(r0.yzw));
  // r1.xyz = float3(0.416666657,0.416666657,0.416666657) * r1.xyz;
  // r1.xyz = exp2(r1.xyz);
  // r1.xyz = r1.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  // r2.xyz = cmp(float3(0.00313080009,0.00313080009,0.00313080009) >= r0.yzw);
  // r0.yzw = float3(12.9200001,12.9200001,12.9200001) * r0.yzw;
  // r0.yzw = r2.xyz ? r0.yzw : r1.xyz;
  // r0.yzw = r0.yzw * float3(0.96875,0.96875,0.96875) + float3(0.015625,0.015625,0.015625);
  // r1.xyzw = ColorRemap1VolumeSampler__TexObj__.Sample(ColorRemap1VolumeSampler__SampObj___s, r0.yzw).xyzw;
  // r2.xyzw = ColorRemap0VolumeSampler__TexObj__.Sample(ColorRemap0VolumeSampler__SampObj___s, r0.yzw).xyzw;
  // r0.yzw = -r2.xyz + r1.xyz;
  // r0.yzw = _ColorRemapBlend * r0.yzw + r2.xyz;
  r0.yzw = applyUserTonemapFC4Adaptive(r0.yzw, _Saturation, ColorRemap0VolumeSampler__TexObj__, ColorRemap0VolumeSampler__SampObj___s, ColorRemap1VolumeSampler__TexObj__, ColorRemap1VolumeSampler__SampObj___s, _ColorRemapBlend);
  r0.yzw = renodx::color::srgb::EncodeSafe(r0.yzw);
  o0.xyz = PostToneMapScale(renodx::color::srgb::DecodeSafe(r0.xxx * _VignetteNoiseParams.yyy * injectedData.fxFilmGrain + r0.yzw));  // RenoDX
  o0.w = saturate(dot(r0.yzw, float3(0.298999995,0.587000012,0.114)));  // RenoDX: 8-bit alpha in vanilla
  return;
}

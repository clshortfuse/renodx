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

SamplerState PointTextureSampler__SampObj___s : register(s0);
SamplerState CombinedBloomSampler__SampObj___s : register(s1);
Texture2D<float4> PointTextureSampler__TexObj__ : register(t0);
Texture2D<float4> CombinedBloomSampler__TexObj__ : register(t1);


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

  r0.xyzw = PointTextureSampler__TexObj__.Sample(PointTextureSampler__SampObj___s, v2.xy).xyzw;
  r1.xyzw = CombinedBloomSampler__TexObj__.Sample(CombinedBloomSampler__SampObj___s, v1.zw).xyzw;
  r0.xyz = r1.xyz * _BloomParams.xxx * injectedData.fxBloom + r0.xyz;
  // RenoDX: vanilla curve, saturation, sRGB encode and LUTs replaced
  // r1.xyz = r0.xyz * float3(9.77999973,9.77999973,9.77999973) + float3(4.80000019,4.80000019,4.80000019);
  // r1.xyz = r1.xyz * r0.xyz + float3(1.5,1.5,1.5);
  // r1.xyz = float3(1,1,1) / r1.xyz;
  // r2.xyz = r0.xyz * float3(10,10,10) + float3(1.29999995,1.29999995,1.29999995);
  // r0.xyz = r2.xyz * r0.xyz;
  // r0.xyz = saturate(r0.xyz * r1.xyz);
  // r0.w = dot(float3(0.308600008,0.609399974,0.0820000023), r0.xyz);
  // r0.xyz = r0.xyz + -r0.www;
  // r0.xyz = _Saturation * r0.xyz + r0.www;
  // r1.xyz = log2(abs(r0.xyz));
  // r1.xyz = float3(0.416666657,0.416666657,0.416666657) * r1.xyz;
  // r1.xyz = exp2(r1.xyz);
  // r1.xyz = r1.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  // r2.xyz = cmp(float3(0.00313080009,0.00313080009,0.00313080009) >= r0.xyz);
  // r0.xyz = float3(12.9200001,12.9200001,12.9200001) * r0.xyz;
  // r0.xyz = r2.xyz ? r0.xyz : r1.xyz;
  r0.xyz = applyUserTonemapFC4Adaptive(r0.xyz, _Saturation);
  r0.xyz = renodx::color::srgb::EncodeSafe(r0.xyz);
  o0.w = saturate(dot(r0.xyz, float3(0.298999995,0.587000012,0.114)));  // RenoDX: 8-bit alpha in vanilla
  o0.xyz = PostToneMapScale(renodx::color::srgb::DecodeSafe(r0.xyz));  // RenoDX
  return;
}

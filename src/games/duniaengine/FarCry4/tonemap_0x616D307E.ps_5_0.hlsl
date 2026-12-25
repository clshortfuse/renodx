#include "../common.hlsl"


cbuffer CPostFxHDRBloomEffectsParameterProvider : register(b0)
{
  float4 _BloomSmoothingParams : packoffset(c0);
  float4 _BokehParams : packoffset(c1);
  float4 _ColorAdjustment : packoffset(c2);
  float4 _ColorBurnColorNormalized : packoffset(c3);
  float4 _ColorBurnParameters : packoffset(c4);
  float4 _ColorMaskAlphaOffset : packoffset(c5);
  float4 _ColorMaskColor : packoffset(c6);
  float4 _ColorMaskUVScaleBias : packoffset(c7);
  float4 _ColorSeparationOpacity : packoffset(c8);
  float4 _ColorSeparationUVScaleBias0 : packoffset(c9);
  float4 _ColorSeparationUVScaleBias1 : packoffset(c10);
  float4 _ColorSeparationUVScaleBias2 : packoffset(c11);
  float4 _CombineSettings : packoffset(c12);
  float4 _DistortionSharpnessAndFactor : packoffset(c13);
  float4 _FocusDistances : packoffset(c14);
  float4 _LoResTextureSize : packoffset(c15);
  float4 _LuminanceParams : packoffset(c16);
  float4 _OverlayColor : packoffset(c17);
  float4 _SourceDistortionTextureScaleBias : packoffset(c18);
  float4 _VignetteNoiseParams : packoffset(c19);
  float2 _ExposureZoom : packoffset(c20);
  float3 _ColorBurnColor : packoffset(c21);
  float _FocusPlane : packoffset(c21.w);
}

SamplerState PointTextureSampler_s : register(s0);
SamplerState LinearTextureSampler_s : register(s1);
Texture2D<float4> ColorSampler : register(t0);
Texture2D<float4> ColorAndMaskTexture : register(t1);
Texture2D<float4> CombinedBloomTexture : register(t2);
Texture2D<float> LinearDepthSampler : register(t3);
Texture2D<float4> BlurredSceneSampler : register(t4);
Texture3D<float4> ColorRemap0VolumeSampler : register(t5);
Texture2D<float4> ColorSeparationMaskTexture : register(t6);
Texture2D<float4> ColorMaskTexture : register(t7);
Texture2D<float4> DistortionTexture : register(t8);


// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_Position0,
  float2 v1 : TEXCOORD0,
  uint v2 : SV_IsFrontFace0,
  out float4 o0 : SV_Target0,
  out float4 o1 : SV_Target1)
{
  float4 r0,r1,r2,r3,r4;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyz = DistortionTexture.SampleLevel(LinearTextureSampler_s, v1.xy, 0).xyz;
  r0.x = 6.28319979 * r0.x;
  sincos(r0.x, r0.x, r1.x);
  r1.y = r0.x;
  r2.xyzw = r1.xxyy * r0.zzzz + v1.xxyy;
  r0.xz = r1.xy * r0.zz;
  r1.xy = float2(10,10) * r2.xz;
  r1.zw = r2.yw * float2(-10,-10) + float2(10,10);
  r1.xy = saturate(min(r1.xy, r1.zw));
  r1.zw = r0.xz * r1.xy + v1.xy;
  r0.xz = r1.xy * r0.xz;
  r0.w = DistortionTexture.SampleLevel(LinearTextureSampler_s, r1.zw, 0).w;
  r0.xz = r0.xz * r0.ww + v1.xy;
  r1.xyz = ColorSampler.SampleLevel(PointTextureSampler_s, r0.xz, 0).xyz;
  r2.xyz = BlurredSceneSampler.SampleLevel(LinearTextureSampler_s, r0.xz, 0).xyz;
  r3.xyz = r2.xyz + -r1.xyz;
  r1.xyz = r0.yyy * r3.xyz + r1.xyz;
  r2.xyz = r2.xyz + -r1.xyz;
  r1.xyz = -_DistortionSharpnessAndFactor.xxx * r2.xyz + r1.xyz;
  r0.yw = r0.xz * _ColorSeparationUVScaleBias0.xy + _ColorSeparationUVScaleBias0.zw;
  r2.x = ColorSampler.SampleLevel(LinearTextureSampler_s, r0.yw, 0).x;
  r3.x = ColorAndMaskTexture.SampleLevel(LinearTextureSampler_s, r0.yw, 0).x;
  r0.yw = r0.xz * _ColorSeparationUVScaleBias1.xy + _ColorSeparationUVScaleBias1.zw;
  r2.y = ColorSampler.SampleLevel(LinearTextureSampler_s, r0.yw, 0).y;
  r3.y = ColorAndMaskTexture.SampleLevel(LinearTextureSampler_s, r0.yw, 0).y;
  r0.yw = r0.xz * _ColorSeparationUVScaleBias2.xy + _ColorSeparationUVScaleBias2.zw;
  r4.xyzw = ColorAndMaskTexture.SampleLevel(LinearTextureSampler_s, r0.xz, 0).xyzw;
  r2.z = ColorSampler.SampleLevel(LinearTextureSampler_s, r0.yw, 0).z;
  r3.z = ColorAndMaskTexture.SampleLevel(LinearTextureSampler_s, r0.yw, 0).z;
  r0.xyz = -r4.xyz + r3.xyz;
  r2.xyz = r2.xyz + -r1.xyz;
  r3.xyz = ColorSeparationMaskTexture.SampleLevel(LinearTextureSampler_s, v1.xy, 0).xyz;
  r3.xyz = _ColorSeparationOpacity.xxx * r3.xyz;
  r1.xyz = r3.xyz * r2.xyz + r1.xyz;
  r0.xyz = r3.xyz * r0.xyz + r4.xyz;
  r0.xyz = r0.xyz + -r1.xyz;
  r0.w = LinearDepthSampler.SampleLevel(PointTextureSampler_s, v1.xy, 0).x;
  r2.xy = r0.ww * _FocusDistances.xz + _FocusDistances.yw;
  r0.w = cmp(r0.w < _FocusPlane);
  r0.w = r0.w ? r2.x : r2.y;
  r0.w = min(1, abs(r0.w));
  r0.w = r0.w * r0.w;
  r0.w = saturate(r0.w * _BokehParams.z + -0.5);
  r0.w = max(r0.w, r4.w);
  r0.w = min(1, r0.w);
  r0.xyz = r0.www * r0.xyz + r1.xyz;
  r1.xyz = CombinedBloomTexture.SampleLevel(LinearTextureSampler_s, v1.xy, 0).xyz;
  r0.xyz = r1.xyz * injectedData.fxBloom + r0.xyz;
  r1.xy = float2(-0.5,-0.5) + v1.xy;
  r0.w = dot(r1.xy, r1.xy);
  r0.w = 1 + -r0.w;
  r0.w = max(0, r0.w);
  r0.w = log2(r0.w);
  r0.w = _VignetteNoiseParams.x * r0.w * injectedData.fxVignette;
  r0.w = exp2(r0.w);
  r0.xyz = r0.xyz * r0.www;
  // RenoDX: vanilla curve, desaturation, sRGB encode and LUT replaced
  r1.w = dot(float3(0.298900008,0.587000012,0.114), saturate(vanillaTonemapFC4(r0.xyz)));
  // r1.xyz = r0.xyz * float3(9.77999973,9.77999973,9.77999973) + float3(4.80000019,4.80000019,4.80000019);
  // r1.xyz = r1.xyz * r0.xyz + float3(1.5,1.5,1.5);
  // r1.xyz = float3(1,1,1) / r1.xyz;
  // r2.xyz = r0.xyz * float3(10,10,10) + float3(1.29999995,1.29999995,1.29999995);
  // r0.xyz = r2.xyz * r0.xyz;
  // r0.xyz = saturate(r0.xyz * r1.xyz);
  // r1.w = dot(float3(0.298900008,0.587000012,0.114), r0.xyz);
  // r0.xyz = -r1.www + r0.xyz;
  // r0.xyz = _OverlayColor.www * r0.xyz + r1.www;
  // r2.xyz = log2(abs(r0.xyz));
  // r2.xyz = float3(0.416666657,0.416666657,0.416666657) * r2.xyz;
  // r2.xyz = exp2(r2.xyz);
  // r2.xyz = r2.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  // r3.xyz = cmp(float3(0.00313080009,0.00313080009,0.00313080009) >= r0.xyz);
  // r0.xyz = float3(12.9200001,12.9200001,12.9200001) * r0.xyz;
  // r0.xyz = r3.xyz ? r0.xyz : r2.xyz;
  // r0.xyz = r0.xyz * float3(0.96875,0.96875,0.96875) + float3(0.015625,0.015625,0.015625);
  // r0.xyz = ColorRemap0VolumeSampler.SampleLevel(LinearTextureSampler_s, r0.xyz, 0).xyz;
  r0.xyz = applyUserTonemapFC4(r0.xyz, _OverlayColor.w, ColorRemap0VolumeSampler, LinearTextureSampler_s);
  r0.xyz = renodx::color::srgb::EncodeSafe(r0.xyz);
  r2.xyz = float3(1,1,1) + -r0.xyz;
  r2.xyz = r2.xyz + r2.xyz;
  r3.xyz = float3(1,1,1) + -_OverlayColor.xyz;
  r2.xyz = -r2.xyz * r3.xyz + float3(1,1,1);
  r3.xyz = _OverlayColor.xyz * r0.xyz;
  r0.xyz = cmp(r0.xyz >= float3(0.5,0.5,0.5));
  r0.xyz = r0.xyz ? float3(1,1,1) : 0;
  r2.xyz = -r3.xyz * float3(2,2,2) + r2.xyz;
  r3.xyz = r3.xyz + r3.xyz;
  r0.xyz = r0.xyz * r2.xyz + r3.xyz;
  r0.w = dot(r0.xyz, r0.xyz);
  r0.w = rsqrt(r0.w);
  r2.xyz = r0.xyz * r0.www;
  r0.w = dot(_ColorBurnColorNormalized.xyz, r2.xyz);
  r0.w = max(_ColorBurnParameters.w, r0.w);
  r0.w = min(1, r0.w);
  r0.w = -_ColorBurnParameters.w + r0.w;
  r0.w = _ColorBurnColorNormalized.w * r0.w;
  r2.xyz = _ColorBurnColor.xyz * _ColorBurnParameters.yyy + float3(-1,-1,-1);
  r2.xyz = r0.www * r2.xyz + float3(1,1,1);
  r3.xyz = r2.xyz * r1.www;
  r2.xyz = -r2.xyz * r1.www + float3(1,1,1);
  r2.xyz = r1.www * r2.xyz + r3.xyz;
  r2.xyz = r2.xyz + -r0.xyz;
  r0.xyz = _ColorBurnParameters.xxx * r2.xyz + r0.xyz;
  r0.xyz = float3(-0.5,-0.5,-0.5) + r0.xyz;
  r0.xyz = saturate(_ColorBurnParameters.zzz * r0.xyz + float3(0.5,0.5,0.5));
  r2.xy = v1.xy * _ColorMaskUVScaleBias.xy + _ColorMaskUVScaleBias.zw;
  r2.xyzw = ColorMaskTexture.Sample(LinearTextureSampler_s, r2.xy).xyzw;
  r0.w = saturate(_ColorMaskColor.w * r2.w + _ColorMaskAlphaOffset.x);
  r2.xyz = _ColorMaskColor.xyz * r2.xyz + float3(-0.5,-0.5,-0.5);
  r2.xyz = r0.www * r2.xyz + float3(0.5,0.5,0.5);
  r0.xyz = r2.xyz * r0.xyz;
  r0.xyz = r0.xyz + r0.xyz;
  if (injectedData.toneMapType == 0.f) {  // RenoDX: game brightness only in vanilla
    r0.xyz = log2(abs(r0.xyz));
    r0.xyz = _ColorAdjustment.zzz * r0.xyz;
    r0.xyz = exp2(r0.xyz);
    r0.xyz = saturate(r0.xyz * _ColorAdjustment.yyy + _ColorAdjustment.xxx);
  }
  r2.xy = floor(v0.xy);
  r2.xy = (uint2)r2.xy;
  r0.w = mad((int)r2.x, 0x0019660d, (int)r2.y);
  r2.x = (uint)_VignetteNoiseParams.z;
  r0.w = (int)r0.w + (int)r2.x;
  r2.x = (int)r0.w ^ 61;
  r0.w = (uint)r0.w >> 16;
  r0.w = (int)r0.w ^ (int)r2.x;
  r0.w = (int)r0.w * 9;
  r2.x = (uint)r0.w >> 4;
  r0.w = (int)r0.w ^ (int)r2.x;
  r0.w = (int)r0.w * 0x27d4eb2d;
  r2.x = (uint)r0.w >> 15;
  r0.w = (int)r0.w ^ (int)r2.x;
  r0.w = (uint)r0.w;
  r0.w = r0.w * 4.65661287e-010 + -1;
  r1.xyz = r0.www * _VignetteNoiseParams.yyy * injectedData.fxFilmGrain + r0.xyz;
  r1.xyz = renodx::color::srgb::DecodeSafe(r1.xyz);  // RenoDX
  r1.xyz = PostToneMapScale(r1.xyz);
  o0.xyzw = r1.xyzw;
  o1.x = dot(r1.xyz, float3(0.212599993,0.715200007,0.0722000003));
  o1.yzw = float3(0,0,0);
  return;
}

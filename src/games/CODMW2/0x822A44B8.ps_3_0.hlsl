#include "./tone_mapping.hlsli"

sampler2D colorMapSampler : register(s0);
float4 colorTintBase : register(c3);
float4 colorTintDelta : register(c5);
float4 colorTintQuadraticDelta : register(c6);
float4 colorBias : register(c7);

static const float4 mw2_original_c0 = float4(0.298999995, 0.587000012, 0.114, 1);
float4 MW2OriginalColorRemap(float4 v0 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // 0  0x00000168:     texld_pp r0, v0, colorMapSampler
  r0 = (tex2D(colorMapSampler, (v0.xyzw).xy)).xyzw;
  // 0  0x00000178:     dp3_pp r0.w, r0, mw2_original_c0
  r0.w = (dot((r0.xyzw).xyz, (mw2_original_c0.xyzw).xyz).xxxx).w;
  // 1  0x00000188:     mov r1, colorTintDelta
  r1 = (colorTintDelta.xyzw).xyzw;
  // 2  0x00000194:     mad r1, r1.wxyz, r0.w, colorTintBase.wxyz
  r1 = (r1.wxyz * r0.wwww + colorTintBase.wxyz).xyzw;
  // 3  0x000001A8:     lrp r2.xyz, r1.x, r0.w, r0
  r2.xyz = (lerp(r0.xyzw, r0.wwww, r1.xxxx)).xyz;
  // 4  0x000001BC:     mul r0.x, r0.w, r0.w
  r0.x = (r0.wwww * r0.wwww).x;
  // 5  0x000001CC:     mad r0.xyz, r0.x, colorTintQuadraticDelta, r1.yzww
  r0.xyz = (r0.xxxx * colorTintQuadraticDelta.xyzw + r1.yzww).xyz;
  // 6  0x000001E0:     mad_pp oC0.xyz, r2, r0, colorBias
  oC0.xyz = (r2.xyzw * r0.xyzw + colorBias.xyzw).xyz;
  // 7  0x000001F4:     mov_pp oC0.w, mw2_original_c0.w
  oC0.w = (mw2_original_c0.wwww).w;
  return oC0;
}

float4 main(float2 uv : TEXCOORD0) : COLOR0 {
  if (RENODX_PEAK_WHITE_NITS <= 0.f || RENODX_DIFFUSE_WHITE_NITS <= 0.f) {
    return MW2OriginalColorRemap(float4(uv, 0.f, 0.f));
  }
  return float4(MW2ColorRemap(tex2D(colorMapSampler, uv).rgb, colorTintBase,
                            colorTintDelta, colorTintQuadraticDelta, colorBias), 1.f);
}

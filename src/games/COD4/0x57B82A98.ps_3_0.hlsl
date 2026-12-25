#include "./display_mapping.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c5 : register(c5);
float4 c6 : register(c6);
float4 c7 : register(c7);
static const float4 c0 = float4(0.298999995, 0.587000012, 0.114, 0);
float4 main(float4 v0 : COLOR0, float4 v1 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, oC0 = 0.f;
  // 0  0x0000013C:     texld_pp r0, v1, s0
  r0 = (tex2D(s0, (v1.xyzw).xy)).xyzw;
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r0.rgb = saturate(r0.rgb);
  }
  // 0  0x0000014C:     mul_pp r0.xyz, r0, v0
  r0.xyz = (r0.xyzw * v0.xyzw).xyz;
  float3 sampled_color = r0.rgb;
  // 1  0x0000015C:     dp3_pp r0.w, r0, c0
  r0.w = (dot((r0.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 2  0x0000016C:     mad r0.xyz, r0, c7.w, r0.w
  r0.xyz = (r0.xyzw * c7.wwww + r0.wwww).xyz;
  // 3  0x00000180:     mov r1.xyz, c6
  r1.xyz = (c6.xyzw).xyz;
  // 4  0x0000018C:     mad r1.xyz, r1, r0.w, c5
  r1.xyz = (r1.xyzw * r0.wwww + c5.xyzw).xyz;
  // 5  0x000001A0:     mad_pp oC0.xyz, r0, r1, c7
  oC0.xyz = (r0.xyzw * r1.xyzw + c7.xyzw).xyz;
  // 6  0x000001B4:     mov oC0.w, v0.w
  oC0.w = (v0.wwww).w;
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_DIFFUSE_WHITE_NITS > 0.f
      && RENODX_TONE_MAP_TYPE != RENODX_TONE_MAP_TYPE_VANILLA) {
    oC0.rgb = PreserveFilmHighlights(sampled_color, oC0.rgb, c7.rgb);
  }
  oC0.rgb = ApplyDisplayMapping(sampled_color, oC0.rgb);
  return oC0;
}

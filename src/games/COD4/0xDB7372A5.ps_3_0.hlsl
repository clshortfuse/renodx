#include "./display_mapping.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
sampler2D s4 : register(s4);
sampler2D s5 : register(s5);
sampler2D s6 : register(s6);
float4 c5 : register(c5);
float4 c6 : register(c6);
float4 c7 : register(c7);
float4 c8 : register(c8);
float4 c9 : register(c9);
float4 c10 : register(c10);
float4 c11 : register(c11);
float4 c20 : register(c20);
static const float4 c0 = float4(0.5, -1.5, 0.235294119, 0.0588235296);
static const float4 c1 = float4(1500000, 1, 0, 0);
static const float4 c2 = float4(0.298999995, 0.587000012, 0.114, 0);
float4 main(float4 v0 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, r3 = 0.f, r4 = 0.f, r5 = 0.f, oC0 = 0.f;
  // 0  0x000002AC:     mov r0.xy, c0
  r0.xy = (c0.xyzw).xy;
  // 1  0x000002B8:     mad r0.zw, c5, r0.xyxy, v0.xyxy
  r0.zw = (c5.xyzw * r0.xyxy + v0.xyxy).zw;
  // 2  0x000002CC:     texld r1, r0.zwzw, s0
  r1 = (tex2D(s0, (r0.zwzw).xy)).xyzw;
  r1.a = saturate(r1.a);
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r1.rgb = saturate(r1.rgb);
  }
  // 2  0x000002DC:     mul r1.xyz, r1, c0.z
  r1.xyz = (r1.xyzw * c0.zzzz).xyz;
  // 3  0x000002EC:     texld_pp r2, v0, s0
  r2 = (tex2D(s0, (v0.xyzw).xy)).xyzw;
  r2.a = saturate(r2.a);
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r2.rgb = saturate(r2.rgb);
  }
  // 3  0x000002FC:     mad r1.xyz, r2, c0.w, r1
  r1.xyz = (r2.xyzw * c0.wwww + r1.xyzw).xyz;
  // 4  0x00000310:     mad r0.zw, c5, -r0_abs.xyyx, v0.xyxy
  r0.zw = (c5.xyzw * -(abs(r0).xyyx) + v0.xyxy).zw;
  // 5  0x00000324:     texld r3, r0.zwzw, s0
  r3 = (tex2D(s0, (r0.zwzw).xy)).xyzw;
  r3.a = saturate(r3.a);
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r3.rgb = saturate(r3.rgb);
  }
  // 5  0x00000334:     mad r1.xyz, r3, c0.z, r1
  r1.xyz = (r3.xyzw * c0.zzzz + r1.xyzw).xyz;
  // 6  0x00000348:     mad r0.zw, c5, -r0.xyxy, v0.xyxy
  r0.zw = (c5.xyzw * -(r0.xyxy) + v0.xyxy).zw;
  // 7  0x0000035C:     texld r3, r0.zwzw, s0
  r3 = (tex2D(s0, (r0.zwzw).xy)).xyzw;
  r3.a = saturate(r3.a);
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r3.rgb = saturate(r3.rgb);
  }
  // 7  0x0000036C:     mad r1.xyz, r3, c0.z, r1
  r1.xyz = (r3.xyzw * c0.zzzz + r1.xyzw).xyz;
  // 8  0x00000380:     mad r0.xy, c5.zwzw, r0_abs.yxzw, v0
  r0.xy = (c5.zwzw * abs(r0).yxzw + v0.xyzw).xy;
  // 9  0x00000394:     texld r0, r0, s0
  r0 = (tex2D(s0, (r0.xyzw).xy)).xyzw;
  r0.a = saturate(r0.a);
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_TONE_MAP_TYPE == RENODX_TONE_MAP_TYPE_VANILLA) {
    r0.rgb = saturate(r0.rgb);
  }
  // 9  0x000003A4:     mad_pp r0.xyz, r0, c0.z, r1
  r0.xyz = (r0.xyzw * c0.zzzz + r1.xyzw).xyz;
  // 10  0x000003B8:     texld_pp r1, v0, s6
  r1 = (tex2D(s6, (v0.xyzw).xy)).xyzw;
  // 10  0x000003C8:     add r0.w, -r1.x, c1.x
  r0.w = (-(r1.xxxx) + c1.xxxx).w;
  // 11  0x000003D8:     mad_sat r1.x, c9.y, r1.x, c9.w
  r1.x = (saturate(c9.yyyy * r1.xxxx + c9.wwww)).x;
  // 12  0x000003EC:     mul_pp r1.x, r1.x, c10.w
  r1.x = (r1.xxxx * c10.wwww).x;
  // 13  0x000003FC:     texld_pp r3, v0, s4
  r3 = (tex2D(s4, (v0.xyzw).xy)).xyzw;
  r3.a = saturate(r3.a);
  // 13  0x0000040C:     max_pp r2.w, r1.x, r3.w
  r2.w = (max(r1.xxxx, r3.wwww)).w;
  // 14  0x0000041C:     cmp_pp r0.w, r0.w, r2.w, r3.w
  r0.w = ((r0.wwww >= 0.f ? r2.wwww : r3.wwww)).w;
  // 15  0x00000430:     mov r1, c11
  r1 = (c11.xyzw).xyzw;
  // 16  0x0000043C:     mad_sat_pp r1, r0.w, r1, c20
  r1 = (saturate(r0.wwww * r1.xyzw + c20.xyzw)).xyzw;
  // 17  0x00000450:     add_pp r4.xy, -r1, c1.y
  r4.xy = (-(r1.xyzw) + c1.yyyy).xy;
  // 18  0x00000460:     min_pp r5.xy, r4, r1.yzzw
  r5.xy = (min(r4.xyzw, r1.yzzw)).xy;
  // 19  0x00000470:     mul_pp r0.xyz, r0, r5.x
  r0.xyz = (r0.xyzw * r5.xxxx).xyz;
  // 20  0x00000480:     mad_pp r0.xyz, r2, r1.x, r0
  r0.xyz = (r2.xyzw * r1.xxxx + r0.xyzw).xyz;
  // 21  0x00000494:     mad_pp r0.xyz, r3, r5.y, r0
  r0.xyz = (r3.xyzw * r5.yyyy + r0.xyzw).xyz;
  // 22  0x000004A8:     texld_pp r2, v0, s5
  r2 = (tex2D(s5, (v0.xyzw).xy)).xyzw;
  r2.a = saturate(r2.a);
  // 22  0x000004B8:     mad_pp r0.xyz, r2, r1.w, r0
  r0.xyz = (r2.xyzw * r1.wwww + r0.xyzw).xyz;
  float3 combined_scene = r0.rgb;
  // 23  0x000004CC:     dp3_pp r0.w, r0, c2
  r0.w = (dot((r0.xyzw).xyz, (c2.xyzw).xyz).xxxx).w;
  // 24  0x000004DC:     mad r0.xyz, r0, c8.w, r0.w
  r0.xyz = (r0.xyzw * c8.wwww + r0.wwww).xyz;
  // 25  0x000004F0:     mov r1.xyz, c7
  r1.xyz = (c7.xyzw).xyz;
  // 26  0x000004FC:     mad r1.xyz, r1, r0.w, c6
  r1.xyz = (r1.xyzw * r0.wwww + c6.xyzw).xyz;
  // 27  0x00000510:     mad_pp oC0.xyz, r0, r1, c8
  oC0.xyz = (r0.xyzw * r1.xyzw + c8.xyzw).xyz;
  // 28  0x00000524:     mov oC0.w, c1.y
  oC0.w = (c1.yyyy).w;
  oC0.rgb = ApplyDisplayMapping(combined_scene, oC0.rgb);
  return oC0;
}

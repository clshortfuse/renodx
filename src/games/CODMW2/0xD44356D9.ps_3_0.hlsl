#include "./tone_mapping.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
sampler2D s4 : register(s4);
sampler2D s5 : register(s5);
sampler2D s6 : register(s6);
float4 c3 : register(c3);
float4 c5 : register(c5);
float4 c6 : register(c6);
float4 c7 : register(c7);
float4 c8 : register(c8);
float4 c9 : register(c9);
float4 c10 : register(c10);
float4 c11 : register(c11);
float4 c20 : register(c20);
static const float4 c0 = float4(0.0588235296, 1500000, 1, 0);
static const float4 c1 = float4(0.298999995, 0.587000012, 0.114, 0);
static const float4 c2 = float4(0.5, -1.5, -0.5, 0.235294119);
float4 main(float4 v0 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, r3 = 0.f, r4 = 0.f, r5 = 0.f, oC0 = 0.f;
  // 0  0x00000330:     mov r0.xyz, c2
  r0.xyz = (c2.xyzw).xyz;
  // 1  0x0000033C:     mad r1, c3.zwzw, r0.xyyz, v0.xyxy
  r1 = (c3.zwzw * r0.xyyz + v0.xyxy).xyzw;
  // 2  0x00000350:     texld_pp r2, r1, s0
  r2 = (tex2D(s0, (r1.xyzw).xy)).xyzw;
  // 2  0x00000360:     texld_pp r1, r1.zwzw, s0
  r1 = (tex2D(s0, (r1.zwzw).xy)).xyzw;
  // 2  0x00000370:     mul r2.xyz, r2, c2.w
  r2.xyz = (r2.xyzw * c2.wwww).xyz;
  // 3  0x00000380:     texld_pp r3, v0, s0
  r3 = (tex2D(s0, (v0.xyzw).xy)).xyzw;
  // 3  0x00000390:     mad_pp r2.xyz, r3, c0.x, r2
  r2.xyz = (r3.xyzw * c0.xxxx + r2.xyzw).xyz;
  // 4  0x000003A4:     mad_pp r1.xyz, r1, c2.w, r2
  r1.xyz = (r1.xyzw * c2.wwww + r2.xyzw).xyz;
  // 5  0x000003B8:     mad r0, c3.zwzw, -r0.xyyz, v0.xyxy
  r0 = (c3.zwzw * -(r0.xyyz) + v0.xyxy).xyzw;
  // 6  0x000003CC:     texld_pp r2, r0, s0
  r2 = (tex2D(s0, (r0.xyzw).xy)).xyzw;
  // 6  0x000003DC:     texld_pp r0, r0.zwzw, s0
  r0 = (tex2D(s0, (r0.zwzw).xy)).xyzw;
  // 6  0x000003EC:     mad_pp r1.xyz, r2, c2.w, r1
  r1.xyz = (r2.xyzw * c2.wwww + r1.xyzw).xyz;
  // 7  0x00000400:     mad_pp r0.xyz, r0, c2.w, r1
  r0.xyz = (r0.xyzw * c2.wwww + r1.xyzw).xyz;
  // 8  0x00000414:     texld_pp r1, v0, s6
  r1 = (tex2D(s6, (v0.xyzw).xy)).xyzw;
  // 8  0x00000424:     add r0.w, -r1.x, c0.y
  r0.w = (-(r1.xxxx) + c0.yyyy).w;
  // 9  0x00000434:     mad_sat_pp r1.x, c9.y, r1.x, c9.w
  r1.x = (saturate(c9.yyyy * r1.xxxx + c9.wwww)).x;
  // 10  0x00000448:     mul_pp r1.x, r1.x, c10.w
  r1.x = (r1.xxxx * c10.wwww).x;
  // 11  0x00000458:     texld_pp r2, v0, s4
  r2 = (tex2D(s4, (v0.xyzw).xy)).xyzw;
  // 11  0x00000468:     max_pp r3.w, r1.x, r2.w
  r3.w = (max(r1.xxxx, r2.wwww)).w;
  // 12  0x00000478:     cmp_pp r0.w, r0.w, r3.w, r2.w
  r0.w = ((r0.wwww >= 0.f ? r3.wwww : r2.wwww)).w;
  // 13  0x0000048C:     mov_pp r1, c11
  r1 = (c11.xyzw).xyzw;
  // 14  0x00000498:     mad_sat_pp r1, r0.w, r1, c20
  r1 = (saturate(r0.wwww * r1.xyzw + c20.xyzw)).xyzw;
  // 15  0x000004AC:     add_pp r4.xy, -r1, c0.z
  r4.xy = (-(r1.xyzw) + c0.zzzz).xy;
  // 16  0x000004BC:     min_pp r5.xy, r4, r1.yzzw
  r5.xy = (min(r4.xyzw, r1.yzzw)).xy;
  // 17  0x000004CC:     mul_pp r0.xyz, r0, r5.x
  r0.xyz = (r0.xyzw * r5.xxxx).xyz;
  // 18  0x000004DC:     mad_pp r0.xyz, r3, r1.x, r0
  r0.xyz = (r3.xyzw * r1.xxxx + r0.xyzw).xyz;
  // 19  0x000004F0:     mad_pp r0.xyz, r2, r5.y, r0
  r0.xyz = (r2.xyzw * r5.yyyy + r0.xyzw).xyz;
  // 20  0x00000504:     texld_pp r2, v0, s5
  r2 = (tex2D(s5, (v0.xyzw).xy)).xyzw;
  // 20  0x00000514:     mad_pp r0.xyz, r2, r1.w, r0
  r0.xyz = (r2.xyzw * r1.wwww + r0.xyzw).xyz;
  // Original DOF blend is complete. Match the plain remap's entire color path,
  // including post-tonemap highlight restoration and intermediate encoding.
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_DIFFUSE_WHITE_NITS > 0.f) {
    return float4(MW2ColorRemap(r0.rgb, c5, c6, c7, c8), 1.f);
  }
  // 21  0x00000528:     dp3_pp r0.w, r0, c1
  r0.w = (dot((r0.xyzw).xyz, (c1.xyzw).xyz).xxxx).w;
  // 22  0x00000538:     mov r1, c6
  r1 = (c6.xyzw).xyzw;
  // 23  0x00000544:     mad r1, r1.wxyz, r0.w, c5.wxyz
  r1 = (r1.wxyz * r0.wwww + c5.wxyz).xyzw;
  // 24  0x00000558:     lrp r2.xyz, r1.x, r0.w, r0
  r2.xyz = (lerp(r0.xyzw, r0.wwww, r1.xxxx)).xyz;
  // 25  0x0000056C:     mul r0.x, r0.w, r0.w
  r0.x = (r0.wwww * r0.wwww).x;
  // 26  0x0000057C:     mad r0.xyz, r0.x, c7, r1.yzww
  r0.xyz = (r0.xxxx * c7.xyzw + r1.yzww).xyz;
  // 27  0x00000590:     mad_pp oC0.xyz, r2, r0, c8
  oC0.xyz = (r2.xyzw * r0.xyzw + c8.xyzw).xyz;
  // 28  0x000005A4:     mov_pp oC0.w, c0.z
  oC0.w = (c0.zzzz).w;
  return oC0;
}

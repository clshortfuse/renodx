#include "./bloom.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c5 : register(c5);
float4 c6 : register(c6);
float4 c7 : register(c7);
float4 c8 : register(c8);
static const float4 c0 = float4(0.298999995, 0.587000012, 0.114, 2);
static const float4 c1 = float4(0.25, 0, 0, 0);
// Prefilter only the quarter-resolution glow input. Each native tap covers
// two source pixels per axis. Bound each sample before the nonlinear grade.
float4 SampleBloomInput(float2 uv) {
  float2 dx = ddx(uv) * 0.125f;
  float2 dy = ddy(uv) * 0.125f;
  return (saturate(tex2D(s0, uv - dx - dy))
        + saturate(tex2D(s0, uv + dx - dy))
        + saturate(tex2D(s0, uv - dx + dy))
        + saturate(tex2D(s0, uv + dx + dy))) * 0.25f;
}

float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, r3 = 0.f, oC0 = 0.f;
  // 0  0x00000188:     texld_pp r0, v1, s0
  r0 = SampleBloomInput(v1.xy);
  // 0  0x00000198:     dp3_pp r0.w, r0, c0
  r0.w = (dot((r0.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 1  0x000001A8:     mad r0.xyz, r0, c8.w, r0.w
  r0.xyz = (r0.xyzw * c8.wwww + r0.wwww).xyz;
  // 2  0x000001BC:     mov r1.xyz, c7
  r1.xyz = (c7.xyzw).xyz;
  // 3  0x000001C8:     mad r2.xyz, r1, r0.w, c6
  r2.xyz = (r1.xyzw * r0.wwww + c6.xyzw).xyz;
  // 4  0x000001DC:     add_sat_pp r0.w, r0.w, -c5.x
  r0.w = (saturate(r0.wwww + -(c5.xxxx))).w;
  // 5  0x000001EC:     mad_pp r0.xyz, r0, r2, c8
  r0.xyz = (r0.xyzw * r2.xyzw + c8.xyzw).xyz;
  // 6  0x00000200:     mul_pp r0.xyz, r0.w, r0
  r0.xyz = (r0.wwww * r0.xyzw).xyz;
  // 7  0x00000210:     mul_pp r0.xyz, r0, c5.y
  r0.xyz = (r0.xyzw * c5.yyyy).xyz;
  // 8  0x00000220:     texld_pp r2, v0, s0
  r2 = SampleBloomInput(v0.xy);
  // 8  0x00000230:     dp3_pp r0.w, r2, c0
  r0.w = (dot((r2.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 9  0x00000240:     mad r2.xyz, r2, c8.w, r0.w
  r2.xyz = (r2.xyzw * c8.wwww + r0.wwww).xyz;
  // 10  0x00000254:     mad r3.xyz, r1, r0.w, c6
  r3.xyz = (r1.xyzw * r0.wwww + c6.xyzw).xyz;
  // 11  0x00000268:     add_sat_pp r0.w, r0.w, -c5.x
  r0.w = (saturate(r0.wwww + -(c5.xxxx))).w;
  // 12  0x00000278:     mad_pp r2.xyz, r2, r3, c8
  r2.xyz = (r2.xyzw * r3.xyzw + c8.xyzw).xyz;
  // 13  0x0000028C:     mul_pp r2.xyz, r0.w, r2
  r2.xyz = (r0.wwww * r2.xyzw).xyz;
  // 14  0x0000029C:     mad r0.xyz, r2, c5.y, r0
  r0.xyz = (r2.xyzw * c5.yyyy + r0.xyzw).xyz;
  // 15  0x000002B0:     texld_pp r2, v2, s0
  r2 = SampleBloomInput(v2.xy);
  // 15  0x000002C0:     dp3_pp r0.w, r2, c0
  r0.w = (dot((r2.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 16  0x000002D0:     mad r2.xyz, r2, c8.w, r0.w
  r2.xyz = (r2.xyzw * c8.wwww + r0.wwww).xyz;
  // 17  0x000002E4:     mad r3.xyz, r1, r0.w, c6
  r3.xyz = (r1.xyzw * r0.wwww + c6.xyzw).xyz;
  // 18  0x000002F8:     add_sat_pp r0.w, r0.w, -c5.x
  r0.w = (saturate(r0.wwww + -(c5.xxxx))).w;
  // 19  0x00000308:     mad_pp r2.xyz, r2, r3, c8
  r2.xyz = (r2.xyzw * r3.xyzw + c8.xyzw).xyz;
  // 20  0x0000031C:     mul_pp r2.xyz, r0.w, r2
  r2.xyz = (r0.wwww * r2.xyzw).xyz;
  // 21  0x0000032C:     mad r0.xyz, r2, c5.y, r0
  r0.xyz = (r2.xyzw * c5.yyyy + r0.xyzw).xyz;
  // 22  0x00000340:     texld_pp r2, v3, s0
  r2 = SampleBloomInput(v3.xy);
  // 22  0x00000350:     dp3_pp r1.w, r2, c0
  r1.w = (dot((r2.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 23  0x00000360:     mad r2.xyz, r2, c8.w, r1.w
  r2.xyz = (r2.xyzw * c8.wwww + r1.wwww).xyz;
  // 24  0x00000374:     mad r1.xyz, r1, r1.w, c6
  r1.xyz = (r1.xyzw * r1.wwww + c6.xyzw).xyz;
  // 25  0x00000388:     add_sat_pp r1.w, r1.w, -c5.x
  r1.w = (saturate(r1.wwww + -(c5.xxxx))).w;
  // 26  0x00000398:     mad_pp r1.xyz, r2, r1, c8
  r1.xyz = (r2.xyzw * r1.xyzw + c8.xyzw).xyz;
  // 27  0x000003AC:     mul_pp r1.xyz, r1.w, r1
  r1.xyz = (r1.wwww * r1.xyzw).xyz;
  // 28  0x000003BC:     mul_pp r1.xyz, r1, c5.y
  r1.xyz = (r1.xyzw * c5.yyyy).xyz;
  // 29  0x000003CC:     mov r0.w, c0.w
  r0.w = (c0.wwww).w;
  // 30  0x000003D8:     mov r1.w, c0.w
  r1.w = (c0.wwww).w;
  // 31  0x000003E4:     add r0, r0, r1
  r0 = (r0.xyzw + r1.xyzw).xyzw;
  // 32  0x000003F4:     mul r1, r0, c1.x
  r1 = (r0.xyzw * c1.xxxx).xyzw;
  // 33  0x00000404:     dp3_pp r0.w, r1, c0
  r0.w = (dot((r1.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 34  0x00000414:     mad r0.xyz, r0, -c1.x, r0.w
  r0.xyz = (r0.xyzw * -(c1.xxxx) + r0.wwww).xyz;
  // 35  0x00000428:     mad oC0.xyz, c5.w, r0, r1
  oC0.xyz = (c5.wwww * r0.xyzw + r1.xyzw).xyz;
  // 36  0x0000043C:     mov oC0.w, r1.w
  oC0.w = (r1.wwww).w;
  // Retain dim halos. Fit hot cores before the UNORM blur chain can turn
  // them into flat saturated regions; preserve RGB ratios through the fit.
  oC0.rgb = ApplyBloomShoulder(oC0.rgb);
  return oC0;
}

#include "./tone_mapping.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c3 : register(c3);
float4 c5 : register(c5);
float4 c6 : register(c6);
float4 c7 : register(c7);
static const float4 c0 = float4(0.298999995, 0.587000012, 0.114, 0);
float4 main(float4 v0 : COLOR0, float4 v1 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // The damage blur reads the same pre-remap scene copy as the normal path.
  // Map once here, then retain the original vertex modulation/fade.
  if (RENODX_PEAK_WHITE_NITS > 0.f && RENODX_DIFFUSE_WHITE_NITS > 0.f) {
    return float4(MW2ColorRemap(tex2D(s0, v1.xy).rgb, c3, c5, c6, c7) * MW2Positive(v0.rgb),
                  MW2Coverage(v0.a));
  }
  // 0  0x00000174:     texld_pp r0, v1, s0
  r0 = (tex2D(s0, (v1.xyzw).xy)).xyzw;
  // 0  0x00000184:     dp3_pp r0.w, r0, c0
  r0.w = (dot((r0.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 1  0x00000194:     mov r1, c5
  r1 = (c5.xyzw).xyzw;
  // 2  0x000001A0:     mad r1, r1.wxyz, r0.w, c3.wxyz
  r1 = (r1.wxyz * r0.wwww + c3.wxyz).xyzw;
  // 3  0x000001B4:     lrp r2.xyz, r1.x, r0.w, r0
  r2.xyz = (lerp(r0.xyzw, r0.wwww, r1.xxxx)).xyz;
  // 4  0x000001C8:     mul r0.x, r0.w, r0.w
  r0.x = (r0.wwww * r0.wwww).x;
  // 5  0x000001D8:     mad r0.xyz, r0.x, c6, r1.yzww
  r0.xyz = (r0.xxxx * c6.xyzw + r1.yzww).xyz;
  // 6  0x000001EC:     mad_pp r0.xyz, r2, r0, c7
  r0.xyz = (r2.xyzw * r0.xyzw + c7.xyzw).xyz;
  // 7  0x00000200:     mul_pp oC0.xyz, r0, v0
  oC0.xyz = (r0.xyzw * v0.xyzw).xyz;
  // 8  0x00000210:     mov_pp oC0.w, v0.w
  oC0.w = (v0.wwww).w;
  return oC0;
}

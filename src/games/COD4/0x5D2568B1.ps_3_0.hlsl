// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
sampler2D s4 : register(s4);
static const float4 c0 = float4(-0.200000003, 2, 1.20000005, 0);
float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // 0  0x000000F8:     texld r0, v0, s0
  r0 = (tex2D(s0, (v0.xyzw).xy)).xyzw;
  // 0  0x00000108:     texld r1, v1, s4
  r1 = (tex2D(s4, (v1.xyzw).xy)).xyzw;
  // 0  0x00000118:     mul r2.xw, r0.x, r1.x
  r2.xw = (r0.xxxx * r1.xxxx).xw;
  // 1  0x00000128:     mad r2.yz, r0.x, r1.x, c0.x
  r2.yz = (r0.xxxx * r1.xxxx + c0.xxxx).yz;
  // 2  0x0000013C:     mul oC0, r2, c0.yzzz
  oC0 = (r2.xyzw * c0.yzzz).xyzw;
  // Restore the original UNORM output bounds before lens blending.
  return saturate(oC0);
}

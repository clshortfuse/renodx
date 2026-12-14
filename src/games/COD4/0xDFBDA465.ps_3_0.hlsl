#include "./blur.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c12 : register(c12);
float4 c13 : register(c13);
float4 c14 : register(c14);
float4 c15 : register(c15);
float4 c16 : register(c16);
float4 c17 : register(c17);
float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3, float4 v4 : TEXCOORD4, float4 v5 : TEXCOORD5) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // 0  0x0000010C:     texld r0, v1, s0
  r0 = (SampleBlurSource(s0, (v1.xyzw).xy)).xyzw;
  // 0  0x0000011C:     texld r1, v1.zwzw, s0
  r1 = (SampleBlurSource(s0, (v1.zwzw).xy)).xyzw;
  // 0  0x0000012C:     add r0, r0, r1
  r0 = (r0.xyzw + r1.xyzw).xyzw;
  // 1  0x0000013C:     mul r0, r0, c13.w
  r0 = (r0.xyzw * c13.wwww).xyzw;
  // 2  0x0000014C:     texld r1, v0, s0
  r1 = (SampleBlurSource(s0, (v0.xyzw).xy)).xyzw;
  // 2  0x0000015C:     texld r2, v0.zwzw, s0
  r2 = (SampleBlurSource(s0, (v0.zwzw).xy)).xyzw;
  // 2  0x0000016C:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 3  0x0000017C:     mad r0, c12.w, r1, r0
  r0 = (c12.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 4  0x00000190:     texld r1, v2, s0
  r1 = (SampleBlurSource(s0, (v2.xyzw).xy)).xyzw;
  // 4  0x000001A0:     texld r2, v2.zwzw, s0
  r2 = (SampleBlurSource(s0, (v2.zwzw).xy)).xyzw;
  // 4  0x000001B0:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 5  0x000001C0:     mad r0, c14.w, r1, r0
  r0 = (c14.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 6  0x000001D4:     texld r1, v3, s0
  r1 = (SampleBlurSource(s0, (v3.xyzw).xy)).xyzw;
  // 6  0x000001E4:     texld r2, v3.zwzw, s0
  r2 = (SampleBlurSource(s0, (v3.zwzw).xy)).xyzw;
  // 6  0x000001F4:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 7  0x00000204:     mad r0, c15.w, r1, r0
  r0 = (c15.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 8  0x00000218:     texld r1, v4, s0
  r1 = (SampleBlurSource(s0, (v4.xyzw).xy)).xyzw;
  // 8  0x00000228:     texld r2, v4.zwzw, s0
  r2 = (SampleBlurSource(s0, (v4.zwzw).xy)).xyzw;
  // 8  0x00000238:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 9  0x00000248:     mad r0, c16.w, r1, r0
  r0 = (c16.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 10  0x0000025C:     texld r1, v5, s0
  r1 = (SampleBlurSource(s0, (v5.xyzw).xy)).xyzw;
  // 10  0x0000026C:     texld r2, v5.zwzw, s0
  r2 = (SampleBlurSource(s0, (v5.zwzw).xy)).xyzw;
  // 10  0x0000027C:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 11  0x0000028C:     mad oC0, c17.w, r1, r0
  oC0 = (c17.wwww * r1.xyzw + r0.xyzw).xyzw;
  return oC0;
}

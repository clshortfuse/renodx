#include "./blur.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c12 : register(c12);
float4 c13 : register(c13);
float4 c14 : register(c14);
float4 c15 : register(c15);
float4 c16 : register(c16);
float4 c17 : register(c17);
float4 c18 : register(c18);
float4 c19 : register(c19);
float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3, float4 v4 : TEXCOORD4, float4 v5 : TEXCOORD5, float4 v6 : TEXCOORD6, float4 v7 : TEXCOORD7) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // 0  0x00000124:     texld r0, v1, s0
  r0 = (SampleBlurSource(s0, (v1.xyzw).xy)).xyzw;
  // 0  0x00000134:     texld r1, v1.zwzw, s0
  r1 = (SampleBlurSource(s0, (v1.zwzw).xy)).xyzw;
  // 0  0x00000144:     add r0, r0, r1
  r0 = (r0.xyzw + r1.xyzw).xyzw;
  // 1  0x00000154:     mul r0, r0, c13.w
  r0 = (r0.xyzw * c13.wwww).xyzw;
  // 2  0x00000164:     texld r1, v0, s0
  r1 = (SampleBlurSource(s0, (v0.xyzw).xy)).xyzw;
  // 2  0x00000174:     texld r2, v0.zwzw, s0
  r2 = (SampleBlurSource(s0, (v0.zwzw).xy)).xyzw;
  // 2  0x00000184:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 3  0x00000194:     mad r0, c12.w, r1, r0
  r0 = (c12.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 4  0x000001A8:     texld r1, v2, s0
  r1 = (SampleBlurSource(s0, (v2.xyzw).xy)).xyzw;
  // 4  0x000001B8:     texld r2, v2.zwzw, s0
  r2 = (SampleBlurSource(s0, (v2.zwzw).xy)).xyzw;
  // 4  0x000001C8:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 5  0x000001D8:     mad r0, c14.w, r1, r0
  r0 = (c14.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 6  0x000001EC:     texld r1, v3, s0
  r1 = (SampleBlurSource(s0, (v3.xyzw).xy)).xyzw;
  // 6  0x000001FC:     texld r2, v3.zwzw, s0
  r2 = (SampleBlurSource(s0, (v3.zwzw).xy)).xyzw;
  // 6  0x0000020C:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 7  0x0000021C:     mad r0, c15.w, r1, r0
  r0 = (c15.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 8  0x00000230:     texld r1, v4, s0
  r1 = (SampleBlurSource(s0, (v4.xyzw).xy)).xyzw;
  // 8  0x00000240:     texld r2, v4.zwzw, s0
  r2 = (SampleBlurSource(s0, (v4.zwzw).xy)).xyzw;
  // 8  0x00000250:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 9  0x00000260:     mad r0, c16.w, r1, r0
  r0 = (c16.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 10  0x00000274:     texld r1, v5, s0
  r1 = (SampleBlurSource(s0, (v5.xyzw).xy)).xyzw;
  // 10  0x00000284:     texld r2, v5.zwzw, s0
  r2 = (SampleBlurSource(s0, (v5.zwzw).xy)).xyzw;
  // 10  0x00000294:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 11  0x000002A4:     mad r0, c17.w, r1, r0
  r0 = (c17.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 12  0x000002B8:     texld r1, v6, s0
  r1 = (SampleBlurSource(s0, (v6.xyzw).xy)).xyzw;
  // 12  0x000002C8:     texld r2, v6.zwzw, s0
  r2 = (SampleBlurSource(s0, (v6.zwzw).xy)).xyzw;
  // 12  0x000002D8:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 13  0x000002E8:     mad r0, c18.w, r1, r0
  r0 = (c18.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 14  0x000002FC:     texld r1, v7, s0
  r1 = (SampleBlurSource(s0, (v7.xyzw).xy)).xyzw;
  // 14  0x0000030C:     texld r2, v7.zwzw, s0
  r2 = (SampleBlurSource(s0, (v7.zwzw).xy)).xyzw;
  // 14  0x0000031C:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 15  0x0000032C:     mad oC0, c19.w, r1, r0
  oC0 = (c19.wwww * r1.xyzw + r0.xyzw).xyzw;
  return oC0;
}

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c12 : register(c12);
float4 c13 : register(c13);
float4 c14 : register(c14);
float4 c15 : register(c15);
float4 c16 : register(c16);
float4 main(float4 v0 : TEXCOORD0, float4 v1 : TEXCOORD1, float4 v2 : TEXCOORD2, float4 v3 : TEXCOORD3, float4 v4 : TEXCOORD4) : COLOR0 {
  // This five-pair kernel is the late glow blur; the eight-pair DOF kernel
  // remains untouched. Keep tap weights/energy and tighten spatial spread.
  float4 center = ((v0.xy + v0.zw) * 0.5f).xyxy;
  v0 = lerp(center, v0, 0.35f);
  v1 = lerp(center, v1, 0.35f);
  v2 = lerp(center, v2, 0.35f);
  v3 = lerp(center, v3, 0.35f);
  v4 = lerp(center, v4, 0.35f);
  float4 r0 = 0.f, r1 = 0.f, r2 = 0.f, oC0 = 0.f;
  // 0  0x00000100:     texld r0, v1, s0
  r0 = (tex2D(s0, (v1.xyzw).xy)).xyzw;
  // 0  0x00000110:     texld r1, v1.zwzw, s0
  r1 = (tex2D(s0, (v1.zwzw).xy)).xyzw;
  // 0  0x00000120:     add r0, r0, r1
  r0 = (r0.xyzw + r1.xyzw).xyzw;
  // 1  0x00000130:     mul r0, r0, c13.w
  r0 = (r0.xyzw * c13.wwww).xyzw;
  // 2  0x00000140:     texld r1, v0, s0
  r1 = (tex2D(s0, (v0.xyzw).xy)).xyzw;
  // 2  0x00000150:     texld r2, v0.zwzw, s0
  r2 = (tex2D(s0, (v0.zwzw).xy)).xyzw;
  // 2  0x00000160:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 3  0x00000170:     mad r0, c12.w, r1, r0
  r0 = (c12.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 4  0x00000184:     texld r1, v2, s0
  r1 = (tex2D(s0, (v2.xyzw).xy)).xyzw;
  // 4  0x00000194:     texld r2, v2.zwzw, s0
  r2 = (tex2D(s0, (v2.zwzw).xy)).xyzw;
  // 4  0x000001A4:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 5  0x000001B4:     mad r0, c14.w, r1, r0
  r0 = (c14.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 6  0x000001C8:     texld r1, v3, s0
  r1 = (tex2D(s0, (v3.xyzw).xy)).xyzw;
  // 6  0x000001D8:     texld r2, v3.zwzw, s0
  r2 = (tex2D(s0, (v3.zwzw).xy)).xyzw;
  // 6  0x000001E8:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 7  0x000001F8:     mad r0, c15.w, r1, r0
  r0 = (c15.wwww * r1.xyzw + r0.xyzw).xyzw;
  // 8  0x0000020C:     texld r1, v4, s0
  r1 = (tex2D(s0, (v4.xyzw).xy)).xyzw;
  // 8  0x0000021C:     texld r2, v4.zwzw, s0
  r2 = (tex2D(s0, (v4.zwzw).xy)).xyzw;
  // 8  0x0000022C:     add r1, r1, r2
  r1 = (r1.xyzw + r2.xyzw).xyzw;
  // 9  0x0000023C:     mad oC0, c16.w, r1, r0
  oC0 = (c16.wwww * r1.xyzw + r0.xyzw).xyzw;
  return oC0;
}

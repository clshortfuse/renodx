#include "./bloom.hlsli"

// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
float4 c5 : register(c5);
float4 renodx_brightness : register(c50);
float4 bloom_controls : register(c59);
float4 main(float4 v0 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, oC0 = 0.f;
  // 0  0x000000D0:     texld r0, v0, s0
  r0 = (tex2D(s0, (v0.xyzw).xy)).xyzw;
  // 0  0x000000E0:     mul oC0.xyz, r0, c5.w
  oC0.xyz = (r0.xyzw * c5.wwww).xyz;
  // 1  0x000000F0:     mov oC0.w, r0.w
  oC0.w = (r0.wwww).w;
  // Screen blending requires bounded source RGB. Use a smooth, hue-preserving
  // fit for the final gain instead of hard-clipping the NV glow into a blob.
  if (renodx_brightness.x > 0.f) {
    oC0.rgb *= max(bloom_controls.y, 0.f);
  }
  oC0.rgb = ApplyBloomShoulder(oC0.rgb);
  return float4(oC0.rgb, saturate(oC0.a));
}

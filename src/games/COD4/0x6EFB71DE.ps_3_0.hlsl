// Mechanically translated from the MCP-captured original SM3 disassembly.
sampler2D s0 : register(s0);
static const float4 c0 = float4(0.298999995, 0.587000012, 0.114, 0.25);
float4 main(float4 v0 : COLOR0, float4 v1 : TEXCOORD0) : COLOR0 {
  float4 r0 = 0.f, r1 = 0.f, oC0 = 0.f;
  // 0  0x000000C4:     texld_pp r0, v1, s0
  r0 = (tex2D(s0, (v1.xyzw).xy)).xyzw;
  // Keep isolated HDR peaks from being fed back across moving silhouettes.
  // Only filter history above paper white, never the current scene.
  float peak = max(r0.r, max(r0.g, r0.b));
  float2 dx = ddx(v1.xy);
  float2 dy = ddy(v1.xy);
  if (peak > 1.f) {
    float3 adjacent = (tex2Dlod(s0, float4(v1.xy - dx, 0, 0)).rgb
                     + tex2Dlod(s0, float4(v1.xy + dx, 0, 0)).rgb
                     + tex2Dlod(s0, float4(v1.xy - dy, 0, 0)).rgb
                     + tex2Dlod(s0, float4(v1.xy + dy, 0, 0)).rgb) * 0.25f;
    float support = max(1.f, max(adjacent.r, max(adjacent.g, adjacent.b)));
    r0.rgb *= min(1.f, support / peak);
  }
  // 0  0x000000D4:     mul_pp r1.xyz, r0, v0
  r1.xyz = (r0.xyzw * v0.xyzw).xyz;
  // 1  0x000000E4:     dp3_pp r0.w, r1, c0
  r0.w = (dot((r1.xyzw).xyz, (c0.xyzw).xyz).xxxx).w;
  // 2  0x000000F4:     mad_pp r0.xyz, v0, -r0, r0.w
  r0.xyz = (v0.xyzw * -(r0.xyzw) + r0.wwww).xyz;
  // 3  0x00000108:     mad_pp oC0.xyz, r0, c0.w, r1
  oC0.xyz = (r0.xyzw * c0.wwww + r1.xyzw).xyz;
  // 4  0x0000011C:     mov oC0.w, v0.w
  oC0.w = (v0.wwww).w;
  return oC0;
}

// Replay of 0x07AA8733: only scene depth follows the jittered raster grid.
sampler scene : register(s0);
sampler resolved : register(s1);
sampler velocity : register(s2);
float4 projection : register(c2);
float4 jitter_uv : register(c220);

float ViewDepth(float2 uv) {
  float depth = tex2Dlod(scene, float4(uv + jitter_uv.xy, 0, 0)).a;
  return -projection.x / (depth + projection.y - 1.f);
}

half4 main(float4 coords0 : TEXCOORD0, float4 coords1 : TEXCOORD1) : COLOR0 {
  float2 uv[4] = {coords0.xy, coords0.wz, coords1.xy, coords1.wz};
  float4 depth;
  half3 rgb = 0;
  half valid = 0;
  [unroll] for (int i = 0; i < 4; ++i) {
    depth[i] = ViewDepth(uv[i]);
    rgb += 0.25h * tex2D(resolved, uv[i]).rgb;
    valid += dot(tex2D(velocity, uv[i]).xy, float2(1, 1)) > 0 ? 1.h : 0.h;
  }
  float average = dot(depth, float4(.25, .25, .25, .25));
  float4 delta = depth - average;
  float nearest = delta.x;
  [unroll] for (int j = 1; j < 4; ++j) {
    if (abs(delta[j]) < abs(nearest)) nearest = delta[j];
  }
  float selected = average + nearest;
  return half4(rgb, (valid > 1.h ? 1.h : -1.h) * (selected >= 14.f ? min(selected, 65503.f) : 65504.f));
}

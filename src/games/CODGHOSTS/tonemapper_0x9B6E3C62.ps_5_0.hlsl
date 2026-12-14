#include "./common.hlsl"

Texture2D<float4> t0 : register(t0);
SamplerState s0_s : register(s0);
Texture3D<float4> t4 : register(t4);
SamplerState s4_s : register(s4);

cbuffer cb2 : register(b2) { float4 cb2[37]; }

void main(float4 position : SV_POSITION0, float2 uv : TEXCOORD0, float exposure : TEXCOORD2, out float4 output : SV_TARGET0) {
  float4 source = t0.Sample(s0_s, uv);
  output.a = source.a;
  bool hdr = GhostsUseHDR();
  float3 scene = hdr ? GhostsPreControls(source.rgb) : source.rgb;
  float exp_val = hdr ? GhostsExposure(exposure) : exposure;
  float3 sdr = GhostsOriginalHable(scene, exp_val, cb2[3].xyz, cb2[4].xyz,
      cb2[5].xyz, cb2[6].xyz, cb2[7].xyz, cb2[8].xyz, cb2[9].xyz);
  float3 graded = t4.Sample(s4_s, saturate(sdr) * 0.9375f + 0.03125f).rgb;
  float3 color;
  if (hdr) {
    float3 hdr_curve = GhostsExtendedHable(scene, exp_val,
        cb2[3].xyz, cb2[4].xyz, cb2[6].xyz, cb2[7].xyz, cb2[8].xyz, cb2[9].xyz);
    color = GhostsDisplayMap(GhostsUpgradeGrade(hdr_curve, sdr, graded));
  } else {
    color = saturate(GhostsSafeColor(graded));
  }
  output.rgb = GhostsEncodeOutput(color, cb2[36].x, cb2[36].y);
}

// S1 (AW) / H1 shared weapon depth-of-field composite + grading (0x85051478)
#include "./common.hlsl"

Texture2D<float4> t5 : register(t5);
Texture2D<float4> t4 : register(t4);
Texture2D<float4> t3 : register(t3);
Texture2D<float4> t2 : register(t2);

SamplerState s4_s : register(s4);
SamplerState s3_s : register(s3);
SamplerState s2_s : register(s2);
SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2) {
  float4 cb2[30];
}

void main(
    float4 v0 : SV_POSITION0,
    float2 v1 : TEXCOORD0,
    out float4 o0 : SV_TARGET0) {
  // Filter RGB and the luminance saved in alpha by the rolloff pass
  // with the same five-tap kernel.
  float4 offsets = cb2[29].zwzw * float4(0.5, -1.5, -1.5, -0.5) + v1.xyxy;
  float4 blur = t4.Sample(s4_s, offsets.xy) * 0.235294119;
  float4 sharp = t4.Sample(s4_s, v1.xy);
  blur += sharp * 0.0588235296;
  blur += t4.Sample(s4_s, offsets.zw) * 0.235294119;
  offsets = cb2[29].zwzw * float4(-0.5, 1.5, 1.5, 0.5) + v1.xyxy;
  blur += t4.Sample(s4_s, offsets.xy) * 0.235294119;
  blur += t4.Sample(s4_s, offsets.zw) * 0.235294119;

  // Preserve the game's depth-dependent blend weights. The alpha in t2
  // is a blend mask, not the luminance carried by t4.
  float depth = t5.SampleLevel(s3_s, v1.xy, 0).x;
  float4 near_color = t2.Sample(s0_s, v1.xy);
  float blend = max(near_color.w, saturate(cb2[1].y * depth + cb2[1].w));
  depth -= 0.984375;
  blend = depth > 0 ? saturate(cb2[2].x * depth + cb2[2].z) : blend;
  float4 weights = saturate(blend * cb2[3] + cb2[4]);
  weights.yz = min(1 - weights.xy, weights.yz);
  float3 far_color = t3.Sample(s2_s, v1.xy).xyz;

  float3 color = blur.xyz * weights.y + sharp.xyz * weights.x
                 + near_color.xyz * weights.z + far_color * weights.w;
  float luminance = blur.w * weights.y + sharp.w * weights.x
                    + renodx::color::y::from::BT709(near_color.xyz) * weights.z
                    + renodx::color::y::from::BT709(far_color) * weights.w;

  LUTState st = LUTColorInit(color, luminance);
  LUTGammaEncode(st);
  // No 3D LUT; saturation/tint constants start at cb2[8].
  LUTSaturationAndTint(st, cb2[8], cb2[9], cb2[10], cb2[11]);
  LUTUpgradeAndTonemap(st);

  o0 = float4(st.rgb, 1.f);
}

#include "./shared.h"

Texture2D<float> device_depth : register(t0);
SamplerState depth_sampler : register(s0);

cbuffer MotionConstants : register(b0) {
  row_major float4x4 previous_view_projection : packoffset(c6);
}

// CUSTOM: Reproject jittered depth without depending on Unity's interpolated camera ray.
float4 main(float4 position : SV_Position, float2 uv : TEXCOORD0, float3 view_ray : TEXCOORD1) : SV_Target0 {
  float2 current_ndc = uv * float2(2.f, -2.f) + float2(-1.f, 1.f) - shader_injection.motion_jitter_ndc;
  float depth = device_depth.Sample(depth_sampler, uv);
  float4 world = mul(float4(current_ndc, depth, 1.f), shader_injection.current_clip_to_world);
  float4 previous_clip = mul(world, previous_view_projection);
  float2 previous_ndc = previous_clip.xy / previous_clip.w;
  return float4((current_ndc - previous_ndc) * float2(0.5f, -0.5f), 0.f, 1.f);
}

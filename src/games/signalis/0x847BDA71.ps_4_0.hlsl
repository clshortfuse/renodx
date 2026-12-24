Texture2D<float4> CurrentFrame : register(t0);
Texture2D<float4> PreviousFrame : register(t1);
Texture2D<float4> PreviousGhost : register(t2);

SamplerState CurrentSampler : register(s0);
SamplerState PreviousSampler : register(s1);
SamplerState GhostSampler : register(s2);

cbuffer GhostSettings : register(b0) {
  float4 cb0[4];
}

cbuffer ScreenSettings : register(b1) {
  float4 cb1[7];
}

void main(
    float2 unused_position : TEXCOORD2,
    float4 uv : TEXCOORD1,
    float4 position : SV_POSITION0,
    out float4 output : SV_Target0) {
  // These samples drive a CRT ghost mask, not scene color. UNORM originally
  // bounded its state and converted NaN to zero. Preserve that behavior in
  // float history targets so invalid initial/history pixels cannot feed back.
  float3 previous = saturate(PreviousFrame.Sample(PreviousSampler, uv.xy).rgb);
  float3 current = saturate(CurrentFrame.Sample(CurrentSampler, uv.xy).rgb);
  float difference = abs((previous.r - current.r)
                         + (previous.g - current.g)
                         + (previous.b - current.b))
                     * 0.333333343f;
  difference = difference < cb0[2].z ? 0.f : difference;
  float3 change = 1.f - current * difference * cb0[2].x;

  float2 offset = float2(1.f / cb1[6].x, 0.f);
  float3 ghost = saturate(PreviousGhost.Sample(GhostSampler, uv.xy).rgb);
  ghost += saturate(PreviousGhost.Sample(GhostSampler, uv.xy - offset).rgb);
  ghost += saturate(PreviousGhost.Sample(GhostSampler, uv.xy + offset).rgb);
  ghost *= 0.333333343f;
  ghost = 1.f - ghost * cb0[2].y;

  output = float4(saturate(cb0[3].rgb * (1.f - change * ghost)), 1.f);
}

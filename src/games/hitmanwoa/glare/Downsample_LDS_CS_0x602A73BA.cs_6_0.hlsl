#include "../common.hlsli"

struct S_cbGlareDownsample {
  float4 vHighResPixelToUV;
  float fSize;
};

Texture2D<float4> mapInputBuffer : register(t0);

RWTexture2D<float3> uavOutput : register(u0);

cbuffer _cbGlareDownsample : register(b5) {
  S_cbGlareDownsample cbGlareDownsample : packoffset(c0);
};

SamplerState samplerLinearClampNode : register(s4);

// Bilinear 2x2 averages of the input, shared across the group: two columns per thread and one row, plus a border.
groupshared float3 bank[20][10];

[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID, uint3 SV_GroupThreadID: SV_GroupThreadID) {
  uint2 high_res = SV_DispatchThreadID.xy << 1;
  uint local_x = SV_GroupThreadID.x << 1;
  float2 pixel_to_uv = cbGlareDownsample.vHighResPixelToUV.xy;

  // Rows are indexed as the game computes them, which keeps the compiled indexing identical.
  float2 uv = pixel_to_uv * float2(high_res - 1u);
  bank[local_x][(SV_GroupThreadID.y << 1) / 2] = mapInputBuffer.SampleLevel(samplerLinearClampNode, uv, 0.f).rgb;
  bank[local_x | 1][(SV_GroupThreadID.y << 1) / 2] =
      mapInputBuffer.SampleLevel(samplerLinearClampNode, uv + pixel_to_uv, 0.f).rgb;
  [branch]
  if (SV_GroupThreadID.x > 5u) {
    float2 pixel_to_uv = cbGlareDownsample.vHighResPixelToUV.xy;
    float2 uv_right = pixel_to_uv * float2(high_res.x + 3u, high_res.y - 1u);
    bank[local_x + 4][(SV_GroupThreadID.y << 1) / 2] =
        mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_right, 0.f).rgb;
    bank[local_x + 5][(SV_GroupThreadID.y << 1) / 2] =
        mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_right + pixel_to_uv, 0.f).rgb;
  }
  [branch]
  if (SV_GroupThreadID.y > 5u) {
    float2 pixel_to_uv = cbGlareDownsample.vHighResPixelToUV.xy;
    float2 uv_down = pixel_to_uv * float2(high_res.x - 1u, high_res.y + 3u);
    bank[local_x][(SV_GroupThreadID.y + 2) & 0x7FFFFFFF] =
        mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_down, 0.f).rgb;
    bank[local_x | 1][(SV_GroupThreadID.y + 2) & 0x7FFFFFFF] =
        mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_down + pixel_to_uv, 0.f).rgb;
    [branch]
    if (SV_GroupThreadID.x > 5u) {
      pixel_to_uv = cbGlareDownsample.vHighResPixelToUV.xy;
      float2 uv_corner = pixel_to_uv * float2(high_res.x + 3u, high_res.y + 3u);
      bank[local_x + 4][(SV_GroupThreadID.y + 2) & 0x7FFFFFFF] =
          mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_corner, 0.f).rgb;
      bank[local_x + 5][(SV_GroupThreadID.y + 2) & 0x7FFFFFFF] =
          mapInputBuffer.SampleLevel(samplerLinearClampNode, uv_corner + pixel_to_uv, 0.f).rgb;
    }
  }
  GroupMemoryBarrierWithGroupSync();
  uint local_y = SV_GroupThreadID.y << 1;

  // 13 taps: 1/8 for the center and the four inner taps, 1/16 for the four edge taps, 1/32 for the four corners.
  float3 inner = bank[local_x + 2][(local_y + 2) / 2] + bank[local_x | 1][local_y / 2] + bank[local_x + 3][local_y / 2]
                 + bank[local_x | 1][(local_y + 3) / 2] + bank[local_x + 3][(local_y + 3) / 2];
  float3 edges = bank[local_x + 2][local_y / 2] + bank[local_x][(local_y + 2) / 2] + bank[local_x + 4][(local_y + 2) / 2]
                 + bank[local_x + 2][(local_y + 4) / 2];
  float3 corners = bank[local_x][local_y / 2] + bank[local_x + 4][local_y / 2] + bank[local_x][(local_y + 4) / 2]
                   + bank[local_x + 4][(local_y + 4) / 2];
  uavOutput[SV_DispatchThreadID.xy] = ((inner / 2.f) + (edges / 4.f) + (corners / 8.f)) / 4.f;
}

#include "./bloom.hlsli"

struct SHDRAdaptationState {
  float m_fLuminanceGeometricMean;
  float m_fAdaptedMiddleGray;
  float m_fAdaptedBloomPoint;
  float m_fAdaptedBloomPointThreshold;
  float m_fAdaptedLuminance;
  float m_fAdaptedExposure;
  float m_fAdaptedBrightPassThreshold;
};

struct S_cbGlareBrightpass {
  float4 vPixelToUV;
  float fDepthFalloffStart;
  float fDepthFalloffRcpDistance;
  float fDepthFalloffPower;
};

Texture2D<float4> mapInputBuffer : register(t0);
StructuredBuffer<SHDRAdaptationState> srvHDRAdaptationState : register(t1);
Texture2D<float4> mapInputDepth : register(t2);

RWTexture2D<float3> uavOutput : register(u0);

// The current _cbSharedPerViewData has two more matrices near the start than the version with names, which puts vViewRemap at c76.
cbuffer _cbSharedPerViewData : register(b2) {
  float4 vViewRemap : packoffset(c76);
};

cbuffer _cbGlareBrightpass : register(b5) {
  S_cbGlareBrightpass cbGlareBrightpass : packoffset(c0);
};

SamplerState samplerPointClampNode : register(s0);
SamplerState samplerLinearClampNode : register(s4);

// The bright pass: the scene at a quarter of its resolution for the glare passes, faded toward the screen edges.
[numthreads(8, 8, 1)]
void main(uint3 SV_DispatchThreadID: SV_DispatchThreadID) {
  float2 uv = (float2(int2(SV_DispatchThreadID.xy)) * cbGlareBrightpass.vPixelToUV.xy) + cbGlareBrightpass.vPixelToUV.zw;
  [branch]
  if (FX_BLOOM_TYPE != 0.f) {
    // With no depth fade, since PostChainMerge has no depth to take back the same light.
    uint2 output_size;
    uavOutput.GetDimensions(output_size.x, output_size.y);
    uavOutput[SV_DispatchThreadID.xy] = ComputeEnhancedBrightPass(mapInputBuffer, SV_DispatchThreadID.xy, output_size,
                                                                  srvHDRAdaptationState[0].m_fAdaptedBrightPassThreshold);
    return;
  }
  float3 color = ComputeBloomEdgeFade(uv)
                 * ComputeVanillaBrightPass(mapInputBuffer, samplerPointClampNode, uv, cbGlareBrightpass.vPixelToUV.zw,
                                            srvHDRAdaptationState[0].m_fAdaptedBrightPassThreshold);
  color = select(isfinite(dot(color, 1.f)), color, 0.f);

  // Fades in with view depth, so nearby surfaces bloom less.
  float depth = mapInputDepth.SampleLevel(samplerLinearClampNode, uv, 0.f).x;
  float view_depth = 1.f / ((vViewRemap.z * depth) - vViewRemap.y);
  float depth_fade = pow(saturate((view_depth - cbGlareBrightpass.fDepthFalloffStart) * cbGlareBrightpass.fDepthFalloffRcpDistance),
                         cbGlareBrightpass.fDepthFalloffPower);
  uavOutput[SV_DispatchThreadID.xy] = depth_fade * color;
}

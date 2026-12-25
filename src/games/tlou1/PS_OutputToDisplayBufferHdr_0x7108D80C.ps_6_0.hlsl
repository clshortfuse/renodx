#include "./common.hlsli"

struct ApplyHdrCodingConstants {
  float pq_scaling;    // game paper white in nits (1.0 encoded = pq_scaling nits)
  float source_gamma;  // game decode gamma
  float2 source_offset;
};

Texture2D<float4> back_buffer : register(t0);

cbuffer cb0 : register(b0) {
  ApplyHdrCodingConstants apply_hdr_coding_constants : packoffset(c000.x);
};

float4 main(precise noperspective float4 SV_Position: SV_Position)
    : SV_Target {
  float4 gamma_bt709 = back_buffer.Load(int3(
      (int)(uint(apply_hdr_coding_constants.source_offset.x + SV_Position.x)),
      (int)(uint(apply_hdr_coding_constants.source_offset.y + SV_Position.y)),
      0));

  // Vanilla decode (also used by RenoDX unless 2.2 is chosen), so everything
  // below the highlight shoulder matches the game's own HDR.
  float gamma = apply_hdr_coding_constants.source_gamma;
  if (RENODX_TONE_MAP_TYPE != 0.f && RENODX_SDR_EOTF_EMULATION == 1.f) gamma = 2.2f;
  float3 linear_bt709 = sign(gamma_bt709.rgb) * pow(abs(gamma_bt709.rgb), gamma);

  float paper_white = apply_hdr_coding_constants.pq_scaling;
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    if (RENODX_DIFFUSE_WHITE_NITS > 0.f) paper_white = RENODX_DIFFUSE_WHITE_NITS;
    if (RENODX_TONE_MAP_TYPE == 1.f) {
      float peak_ratio = RENODX_PEAK_WHITE_NITS / paper_white;
      float anchor = min(1.f, peak_ratio * 0.5f);
      linear_bt709 *= ApplyAnchoredCInfinityShoulderLuminanceScale(max(linear_bt709, 0.f), peak_ratio, anchor, 1.f);
    }
  }

  float3 linear_bt2020 = max(renodx::color::bt2020::from::BT709(linear_bt709), 0.f);
  float3 pq_bt2020 = renodx::color::pq::Encode(linear_bt2020, paper_white);
  return float4(pq_bt2020, 1.f);
}

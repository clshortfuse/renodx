#include "./color_grade.hlsli"

float4 CBHDRFactor__packed0 : register(c1);
sampler2D base_map : register(s0);

float2 SampleExposureLog(float2 uv) {
  float4 packed = tex2D(base_map, uv);
  // On D3D9 ps_3_0 without /Gis, isfinite() is folded away; bounding against
  // FP16 max emits real comparisons that reject NaN and +/-INF.
  if (!all(abs(packed) <= 65504.f) || packed.a <= 0.f) return 0.f;
  // 0xC131F1DB/0x8559BC08 already scale scene RGB by y * z before packing, so
  // multiplying unpacked RGB by w (= 1 / z) recovers scene * y. In vanilla RE6,
  // the UNORM scene RT capped scene <= 1.0, so color <= CBHDRFactor__packed0.y.
  // Bounding metering to that native ceiling (without clamping rendered HDR)
  // keeps bright exteriors accurate while stopping small HDR spikes from
  // collapsing dark rooms to black.
  float3 raw_color = DecodeGameSRGB(max(packed.rgb, 0.f)) / max(packed.a, 1.e-5f);
  float max_meter_channel = (CBHDRFactor__packed0.y > 0.f && CBHDRFactor__packed0.y <= 65504.f)
      ? CBHDRFactor__packed0.y
      : 1.f;
  float3 color = min(raw_color * CBHDRFactor__packed0.w, max_meter_channel);
  float luminance = dot(color, float3(0.299010009f, 0.587000012f, 0.114f));
  if (!(luminance >= 0.f && luminance <= 65504.f)) return 0.f;
  return float2(log2(luminance + 1.e-5f) * 0.693147182f, 1.f);
}

float4 main(float4 uv0 : TEXCOORD0, float4 uv1 : TEXCOORD1) : COLOR0 {
  float2 measured = SampleExposureLog(uv0.zw) + SampleExposureLog(uv0.xy)
                    + SampleExposureLog(uv1.xy) + SampleExposureLog(uv1.zw);
  // Ignore invalid samples rather than poisoning every later reduction. With
  // no valid samples, log(1) supplies a finite neutral reference for this tile.
  return float4(measured.x / max(measured.y, 1.f), 0.f, 0.f, 0.f);
}

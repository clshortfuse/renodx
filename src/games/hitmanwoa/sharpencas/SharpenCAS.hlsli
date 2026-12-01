#ifndef HITMANWOA_SHARPENCAS_HLSLI
#define HITMANWOA_SHARPENCAS_HLSLI

#include "../common.hlsli"

// Single source for the game's SharpenCAS_CS builds (VR uses the same): AMD FidelityFX CAS, sharpen-only, with its fast
// approximations and a green-only amount. Each thread sharpens four pixels of a 16x16 block. Variant files set:
// SHARPENCAS_HDR_INPUT: HDR input, scaled by 0.1 into CAS's 0 to 1 and back; 0 treats the input as gamma 2.
// SHARPENCAS_VIGNETTE: fades sharpening toward the edges (m_fVignetteSharpenPower and m_fVignetteSharpenStrength).
// The mod adds Lilium's RCAS and a strength for both; both follow the vignette, and strength 0 copies the input.

#if !defined(SHARPENCAS_HDR_INPUT) || !defined(SHARPENCAS_VIGNETTE)
#error "Set every SHARPENCAS_ define before including SharpenCAS.hlsli."
#endif

// Floats stored as bits. Without the vignette only nConst1.x is read: the full-sharpening neighbor weight from CAS's
// CPU setup. Vignette builds: nConst0 = sharpness, vignette power, 1 / size; nConst1.x = vignette strength.
struct S_cbCAS {
  uint4 nConst0;
  uint4 nConst1;
  float4 fParams;
};

Texture2D<float4> mapInputCAS : register(t0);

RWTexture2D<float3> uavOutputCAS : register(u0);

cbuffer _cbCAS : register(b6) {
  S_cbCAS cbCAS : packoffset(c0);
};

// CAS's fast approximations of 1 / x and sqrt(x), on the float bits.
float ApproxRcpLow(float x) {
  return asfloat(0x7EF07EBBu - asuint(x));
}

float ApproxSqrtLow(float x) {
  return asfloat((asuint(x) >> 1) + 0x1FBC4639u);
}

float ApproxRcpMedium(float x) {
  float estimate = asfloat(0x7EF19FFFu - asuint(x));
  return estimate * (2.f - (estimate * x));
}

// The input in linear: HDR as is, gamma 2 squared.
float3 LoadLinearInput(int2 pixel) {
  float3 color = mapInputCAS.Load(int3(pixel, 0)).rgb;
#if SHARPENCAS_HDR_INPUT
  return color;
#else
  return color * color;
#endif
}

// Writes a linear value back in the input's encoding.
void StoreLinearOutput(uint2 pixel, float3 color) {
#if SHARPENCAS_HDR_INPUT
  uavOutputCAS[pixel] = color;
#else
  uavOutputCAS[pixel] = sqrt(color);
#endif
}

// CAS works in 0 to 1; the game's HDR builds scale by 0.1 in and 10 out.
float3 LoadCASInput(int2 pixel) {
#if SHARPENCAS_HDR_INPUT
  return LoadLinearInput(pixel) * 0.1f;
#else
  return LoadLinearInput(pixel);
#endif
}

#if SHARPENCAS_VIGNETTE
// The share of sharpening a pixel keeps: all at the center, less toward the edges.
float ComputeVignetteFade(uint2 pixel) {
  float2 rcp_size = asfloat(cbCAS.nConst0.zw);
  float2 ndc = mad(rcp_size * (float2(pixel) + 0.5f), 2.f, -1.f);
  float vignette_power = asfloat(cbCAS.nConst0.y);
  float vignette_strength = saturate(asfloat(cbCAS.nConst1.x));
  return lerp(1.f, pow(saturate(1.f - dot(ndc, ndc)), vignette_power), vignette_strength);
}
#endif

// The game's CAS; the strength setting scales its sharpness.
float3 ApplyCAS(uint2 pixel, float max_neighbor_weight) {
  float3 up = LoadCASInput(pixel + int2(0, -1));
  float3 left = LoadCASInput(pixel + int2(-1, 0));
  float3 center = LoadCASInput(pixel);
  float3 right = LoadCASInput(pixel + int2(1, 0));
  float3 down = LoadCASInput(pixel + int2(0, 1));

  // Sharpen less where the neighborhood is close to black or white.
  float min_green = min(min(left.g, min(center.g, right.g)), min(up.g, down.g));
  float max_green = max(max(left.g, max(center.g, right.g)), max(up.g, down.g));
  float amount = ApproxSqrtLow(saturate(min(min_green, 1.f - max_green) * ApproxRcpLow(max_green)));

  // Each neighbor gets a negative weight; the result is divided by the sum of all weights.
  float weight = amount * max_neighbor_weight * FX_SHARPENING_STRENGTH;
  float rcp_weight_sum = ApproxRcpMedium(1.f + (4.f * weight));
  float3 sharpened = saturate(((up * weight) + (left * weight) + (right * weight) + (down * weight) + center) * rcp_weight_sum);

#if SHARPENCAS_VIGNETTE
  // Rereads the center, as the game's shader does; reusing `center` changes the compiled math.
  sharpened = lerp(LoadCASInput(pixel), sharpened, ComputeVignetteFade(pixel));
#endif

#if SHARPENCAS_HDR_INPUT
  sharpened *= 10.f;
#endif
  return sharpened;
}

// RCAS values shared by a thread's four pixels.
struct RCASConstants {
  float sharpness;
  float input_peak;
  int2 last_pixel;
};

// Lilium's RCAS: FSR 1's robust CAS on luminance, limited against bright-edge overshoot. Luminance is divided by the
// tonemapped peak so the limiter sees it at 1.
float3 ApplyLiliumRCAS(uint2 pixel, RCASConstants rcas) {
  float3 center = LoadLinearInput(pixel);
  float center_y = renodx::color::y::from::BT709(center) / rcas.input_peak;
  // Neighbors past the image edge repeat the edge.
  float up_y = renodx::color::y::from::BT709(LoadLinearInput(clamp(int2(pixel) + int2(0, -1), 0, rcas.last_pixel))) / rcas.input_peak;
  float left_y = renodx::color::y::from::BT709(LoadLinearInput(clamp(int2(pixel) + int2(-1, 0), 0, rcas.last_pixel))) / rcas.input_peak;
  float right_y = renodx::color::y::from::BT709(LoadLinearInput(clamp(int2(pixel) + int2(1, 0), 0, rcas.last_pixel))) / rcas.input_peak;
  float down_y = renodx::color::y::from::BT709(LoadLinearInput(clamp(int2(pixel) + int2(0, 1), 0, rcas.last_pixel))) / rcas.input_peak;

  float ring_sum = up_y + left_y + right_y + down_y;
  float ring_min = min(min(up_y, left_y), min(right_y, down_y));
  float ring_max = max(max(up_y, left_y), max(right_y, down_y));

  // Limits the lobe so no neighbor pulls the result below black or past 1; the 0.99 cap stops bright-edge overshoot.
  float limited_ring_max = min(ring_max, 0.99f);
  float hit_min = ring_min * rcp(4.f * limited_ring_max);
  float hit_max = (1.f - limited_ring_max) * rcp((4.f * ring_min) - 4.f);
  // 0.1875 (0.25 - 1 / 16) is the most sharpening that still looks natural.
  float lobe = clamp(max(-hit_min, hit_max), -0.1875f, 0.f) * rcas.sharpness;

  // Sharpen less where the center stands out from its ring, which is more likely noise than detail.
  float noise = saturate(abs((0.25f * ring_sum) - center_y) * rcp(max(ring_max, center_y) - min(ring_min, center_y)));
  lobe *= 1.f - (0.5f * noise);

  // The color scales by the luminance change, which doesn't depend on the peak.
  float sharpened_y = ((ring_sum * lobe) + center_y) * rcp((4.f * lobe) + 1.f);
  float3 sharpened = center * clamp(sharpened_y / center_y, 0.f, 4.f);

#if SHARPENCAS_VIGNETTE
  sharpened = lerp(center, sharpened, ComputeVignetteFade(pixel));
#endif
#if SHARPENCAS_HDR_INPUT
  // The limiter only checks the ring, so an edge can overshoot the RenoDX tone mappers' peak.
  if (RENODX_TONE_MAP_TYPE != 0.f) {
    sharpened = min(sharpened, rcas.input_peak);
  }
#endif
  return sharpened;
}

void SharpenPixel(uint2 pixel, float max_neighbor_weight, RCASConstants rcas) {
  [branch]
  if (FX_SHARPENING_STRENGTH == 0.f) {
    uavOutputCAS[pixel] = mapInputCAS.Load(int3(pixel, 0)).rgb;
    return;
  }

  float3 sharpened;
  [branch]
  if (FX_SHARPENING_TYPE != 0.f) {
    sharpened = ApplyLiliumRCAS(pixel, rcas);
  } else {
    sharpened = ApplyCAS(pixel, max_neighbor_weight);
  }
  StoreLinearOutput(pixel, sharpened);
}

[numthreads(64, 1, 1)]
void main(
    uint3 SV_DispatchThreadID: SV_DispatchThreadID,
    uint3 SV_GroupID: SV_GroupID,
    uint3 SV_GroupThreadID: SV_GroupThreadID,
    uint SV_GroupIndex: SV_GroupIndex) {
  // CAS's thread layout: an 8x8 square, then steps of 8 to the block's other quarters.
  uint thread = SV_GroupThreadID.x;
  uint2 pixel = uint2((thread >> 1) & 7, ((thread >> 3) & 6) | (thread & 1)) + (SV_GroupID.xy << 4);

  // The full-amount neighbor weight, once per thread as in the game's shader; per pixel, the vignette builds compile
  // differently.
#if SHARPENCAS_VIGNETTE
  // Sharpness 0 to 1 gives neighbor weights of -1/8 to -1/5.
  float max_neighbor_weight = -rcp(lerp(8.f, 5.f, saturate(asfloat(cbCAS.nConst0.x))));
#else
  float max_neighbor_weight = asfloat(cbCAS.nConst1.x);
#endif

  RCASConstants rcas = (RCASConstants)0;
  [branch]
  if (FX_SHARPENING_TYPE != 0.f) {
    // Lilium's sharpness curve, 0.5 to 1; SharpenPixel skips strength 0.
    rcas.sharpness = exp2(FX_SHARPENING_STRENGTH - 1.f);

#if SHARPENCAS_HDR_INPUT
    // Where the tone mapper's peak lands in the input. Vanilla's isn't available, so 10, the range CAS assumes.
    rcas.input_peak = 10.f;
    if (RENODX_TONE_MAP_TYPE != 0.f) {
      rcas.input_peak = ComputeRenoDXOutputPeak();
    }
#else
    // SDR input already peaks at 1.
    rcas.input_peak = 1.f;
#endif

    uint2 size;
    mapInputCAS.GetDimensions(size.x, size.y);
    rcas.last_pixel = int2(size) - 1;
  }

  SharpenPixel(pixel, max_neighbor_weight, rcas);
  pixel.x += 8;
  SharpenPixel(pixel, max_neighbor_weight, rcas);
  pixel.y += 8;
  SharpenPixel(pixel, max_neighbor_weight, rcas);
  pixel.x -= 8;
  SharpenPixel(pixel, max_neighbor_weight, rcas);
}

#endif  // HITMANWOA_SHARPENCAS_HLSLI

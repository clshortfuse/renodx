// MIT License
//
// Copyright (c) 2026 OopyDoopy
// Prism v1.1.1 wrapper forwarding to shared src/shaders/tonemap/prism.hlsl.

#ifndef RENODX_LOCAL_PRISM_TM_HLSL_
#define RENODX_LOCAL_PRISM_TM_HLSL_

#include "../../shaders/tonemap/prism.hlsl"

float3 prism(float3 color, float peak) {
  float safe_peak = max(peak, 1e-6f);
  renodx::tonemap::prism::Config cfg = renodx::tonemap::prism::config::CreateResolved(
      safe_peak,
      0.18f.xxx,
      0.18f.xxx,
      PRISM_DEFAULT_INSET_LOW,
      PRISM_DEFAULT_INSET_MID,
      PRISM_DEFAULT_INSET_HIGH,
      1.5f,
      renodx::tonemap::prism::CONTRAST_FUNCTION_POW,
      1.f,
      1.f,
      1.f,
      1.f,
      1.f,
      0.5f,
      0.f,
      1.f,
      1.f,
      max(100.f, safe_peak * 10.f),
      renodx::tonemap::prism::SHOULDER_CINFINITY_REINHARD,
      renodx::tonemap::prism::GAMUT_TARGET_P3,
      true,
      renodx::tonemap::prism::INPUT_GAMUT_BT709);
  return max(renodx::tonemap::prism::BT709(max(color, 0.f), cfg), 0.f);
}

#endif  // RENODX_LOCAL_PRISM_TM_HLSL_

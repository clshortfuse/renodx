#ifndef RENODX_RE5_FINAL_OUTPUT_HLSLI_
#define RENODX_RE5_FINAL_OUTPUT_HLSLI_

#include "./display_mapping.hlsli"
#include "./ui_brightness.hlsli"

sampler2D scene_before_hud : register(s12);
sampler2D scene_transmission : register(s13);

float4 RenderFinalSwapchainOutput(
    float4 sample_color,
    float2 texcoord,
    float native_gamma,
    bool has_native_gamma) {
  float mode = RENODX_FINAL_OUTPUT_MODE;

  // Non-swapchain draws (such as 0xE586F2AD during 64x64 exposure reduction) or
  // live DevKit runs without the addon loaded must pass through unchanged.
  [branch]
  if (mode < 0.5f || RENODX_DIFFUSE_WHITE_NITS <= 0.f || RENODX_PEAK_WHITE_NITS <= 0.f) {
    if (has_native_gamma) {
      return float4(pow(max(min(sample_color.rgb, 1.f), 0.f), native_gamma), sample_color.a);
    }
    return sample_color;
  }

  [branch]
  if (!UseSceneHDR()) {
    float3 vanilla = saturate(sample_color.rgb);
    if (has_native_gamma) {
      vanilla = pow(max(vanilla, 0.f), native_gamma);
    }
    return float4(saturate(vanilla), saturate(sample_color.a));
  }

  // Menus, loading screens, and FMVs skip the gameplay LUT pass. Present them
  // directly at ToneMapUINits with EOTF emulation and no scene tonemapping.
  [branch]
  if (mode > 2.5f) {
    float3 ui_linear = DecodeGameSRGB(saturate(sample_color.rgb));
    renodx::draw::Config ui_config = renodx::draw::BuildConfig();
    ui_config.intermediate_scaling = 1.f;
    return float4(renodx::draw::RenderIntermediatePass(ui_linear, ui_config), saturate(sample_color.a));
  }

  bool split = (mode > 1.5f) && (RENODX_SCENE_HUD_SPLIT == 1.f);
  float3 scene_encoded = sample_color.rgb;
  [branch]
  if (split) {
    scene_encoded = tex2D(scene_before_hud, texcoord).rgb;
  }

  // Neutral gamma 1.0 in HDR; RenoDX Peak/Game Brightness and grading control presentation.
  float3 scene = CompressGameGamut(DecodeGameSRGBSafe(scene_encoded));
  float3 mapped = MapGameTone(scene, RENODX_TONE_MAP_TYPE, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);

  [branch]
  if (split) {
    float transmission = saturate(tex2D(scene_transmission, texcoord).r);
    [branch]
    if (transmission < 1.f || any(sample_color.rgb != scene_encoded)) {
      float3 hud = sample_color.rgb - scene_encoded * transmission;
      float coverage = transmission < 1.f ? 1.f - transmission : 1.f;
      float ui_white = EncodeGameSRGB(GameUIWhiteRelative().xxx).r;
      hud = LimitGameUIColor(hud, ui_white * coverage);
      mapped = DecodeGameSRGBSafe(EncodeGameSRGB(mapped) * transmission + hud);
    }
  }

  return float4(renodx::draw::RenderIntermediatePass(CompressGameGamut(mapped)), saturate(sample_color.a));
}

#endif

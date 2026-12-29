#include "./display_mapping.hlsli"
#include "./ui_brightness.hlsli"

sampler2D SSPoint__tBaseMap : register(s0);
sampler2D scene_before_hud : register(s12);
sampler2D scene_transmission : register(s13);
float3 fGamma : register(c1);

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 sample_color = tex2D(SSPoint__tBaseMap, texcoord);
  float gamma = max(fGamma.x, 1.e-6f);

  [branch]
  if (!UseSceneHDR()) {
    float3 original = pow(max(DecodeGameSRGB(saturate(sample_color.rgb)), 0.f), gamma);
    return saturate(float4(EncodeGameSRGB(original), sample_color.a));
  }

  // Menus, loading screens, and title screens that skip 3D scene rendering
  // present directly at ToneMapUINits without scene tone mapping.
  float mode = RENODX_FINAL_OUTPUT_MODE;
  [branch]
  if (mode > 2.5f) {
    float3 ui_linear = DecodeGameSRGB(saturate(sample_color.rgb));
    renodx::draw::Config ui_config = renodx::draw::BuildConfig();
    ui_config.intermediate_scaling = 1.f;
    return float4(renodx::draw::RenderIntermediatePass(ui_linear, ui_config), saturate(sample_color.a));
  }

  bool split = (RENODX_SCENE_HUD_SPLIT == 1.f) && (mode == 0.f || mode > 1.5f);
  float3 scene_encoded = sample_color.rgb;
  [branch]
  if (split) {
    scene_encoded = tex2D(scene_before_hud, texcoord).rgb;
  }

  // HDR brightness is controlled by RenoDX (neutral gamma 1.0 in HDR).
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

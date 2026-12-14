#include "./display_mapping.hlsli"
#include "./ui_brightness.hlsli"

sampler2D SSPoint__tBaseMap : register(s0);
sampler2D scene_before_hud : register(s12);
sampler2D scene_transmission : register(s13);
float3 fGamma : register(c1);

float3 GameGammaWithHeadroom(float3 color, float gamma) {
  return pow(min(color, 1.f), gamma) + max(color - 1.f, 0.f) * gamma;
}

float4 main(float2 texcoord : TEXCOORD0) : COLOR0 {
  float4 sample_color = tex2D(SSPoint__tBaseMap, texcoord);
  // HDR brightness is controlled by RenoDX. The game's slider drives fGamma.
  float gamma = UseSceneHDR() ? 1.f : max(fGamma.x, 1.e-6f);
  [branch]
  if (!UseSceneHDR()) {
    float3 original = pow(max(DecodeGameSRGB(saturate(sample_color.rgb)), 0.f), gamma);
    return saturate(float4(EncodeGameSRGB(original), sample_color.a));
  }

  bool split = RENODX_SCENE_HUD_SPLIT == 1.f;
  float3 scene_encoded = sample_color.rgb;
  [branch]
  if (split) {
    scene_encoded = tex2D(scene_before_hud, texcoord).rgb;
  }
  // Continue each channel at the white boundary with its local slope.
  float3 scene = GameGammaWithHeadroom(CompressGameGamut(DecodeGameSRGB(scene_encoded)), gamma);
  float3 mapped = MapGameTone(scene, RENODX_TONE_MAP_TYPE, RENODX_PEAK_WHITE_NITS / RENODX_DIFFUSE_WHITE_NITS);

  [branch]
  if (split) {
    float transmission = saturate(tex2D(scene_transmission, texcoord).r);
    [branch]
    if (transmission < 1.f || any(sample_color.rgb != scene_encoded)) {
      // Preserve the game's encoded blend domain. Its affine HUD contribution
      // is the composite minus the original scene times its transmission.
      float3 hud = sample_color.rgb - scene_encoded * transmission;
      // Additive-only overlays have no coverage loss to un-premultiply.
      float coverage = transmission < 1.f ? 1.f - transmission : 1.f;
      float ui_white = EncodeGameSRGB(GameUIWhiteRelative().xxx).r;
      hud = LimitGameUIColor(hud, ui_white * coverage);
      float3 mapped_pre_gamma = sign(mapped) * GameGammaWithHeadroom(abs(mapped), rcp(gamma));
      float3 recomposed = DecodeGameSRGB(EncodeGameSRGB(mapped_pre_gamma) * transmission + hud);
      mapped = sign(recomposed) * GameGammaWithHeadroom(abs(recomposed), gamma);
    }
  }
  // Gamma/EOTF correction and transport encoding belong after PsychoV/RenoDRT
  // and HUD composition. MapGameTone keeps PsychoV's input and peak linear.
  return float4(renodx::draw::RenderIntermediatePass(CompressGameGamut(mapped)), saturate(sample_color.a));
}

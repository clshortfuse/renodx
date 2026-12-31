#ifndef SRC_GAMES_NEVERNESSTOEVERNESS_COMPOSITE_COMPOSITE_HLSLI_
#define SRC_GAMES_NEVERNESSTOEVERNESS_COMPOSITE_COMPOSITE_HLSLI_

#include "../shared.h"

namespace nte {

// Decodes SDR UI code values to linear BT.709, 1.0 = UI white.
float3 DecodeUI(float3 encoded) {
  if (RENODX_GAMMA_CORRECTION != 0.f) return renodx::color::gamma::DecodeSafe(encoded, CUSTOM_DISPLAY_GAMMA);
  return renodx::color::srgb::DecodeSafe(encoded);
}

// Blends the premultiplied UI layer over the PQ scene in transfer-encoded space, as the SDR path does.
// Returns linear BT.2020 in nits.
float3 BlendUI(float4 ui, float3 scene_pq) {
  float3 scene = renodx::color::bt709::from::BT2020(
      renodx::color::pq::DecodeSafe(scene_pq, RENODX_GRAPHICS_WHITE_NITS));
  float3 scene_encoded;
  if (RENODX_GAMMA_CORRECTION != 0.f) {
    scene_encoded = renodx::color::gamma::EncodeSafe(scene, CUSTOM_DISPLAY_GAMMA);
  } else {
    scene_encoded = renodx::color::srgb::EncodeSafe(scene);
  }
  return renodx::color::bt2020::from::BT709(DecodeUI(ui.rgb + scene_encoded * (1.f - ui.a))) * RENODX_GRAPHICS_WHITE_NITS;
}

// The blur chain passes through a UNORM target that clips at 1.0. The original stores linear nits / 80
// there. Storing gamma-encoded values relative to the brightest output avoids the clip.
float3 EncodeBlur(float3 nits) {
  return pow(max(0.f, nits) / max(RENODX_PEAK_WHITE_NITS, RENODX_GRAPHICS_WHITE_NITS), 1.f / 2.2f);
}

float3 DecodeBlur(float3 encoded) {
  return pow(max(0.f, encoded), 2.2f) * max(RENODX_PEAK_WHITE_NITS, RENODX_GRAPHICS_WHITE_NITS);
}

}  // namespace nte

#endif  // SRC_GAMES_NEVERNESSTOEVERNESS_COMPOSITE_COMPOSITE_HLSLI_

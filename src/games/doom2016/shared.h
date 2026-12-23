#ifndef DOOM2016_SHARED_H
#define DOOM2016_SHARED_H

struct ShaderInjectData {
  float peak_nits;
  float paper_white;
  float ui_white;
  float scrgb;
  float tone_mapper;
  float hue_preservation;
  float exposure;
  float highlights;
  float shadows;
  float contrast;
  float saturation;
};

#ifndef __cplusplus
layout(push_constant) uniform RenoDX {
  ShaderInjectData settings;
};

bool hdrEnabled() {
  return settings.scrgb == 1.0 && settings.paper_white >= 48.0 && settings.peak_nits >= 48.0;
}
#endif
#endif

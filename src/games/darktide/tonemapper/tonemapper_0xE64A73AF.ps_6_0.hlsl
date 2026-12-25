// Same as 0xF00547F3 (Dec 2026 build, environment v2 offsets) plus one extra additive
// texture in t1/s1 (input_texture3), sampled at the scene UV and added after bloom.
#define TONEMAPPER_LAYOUT_EXTRA1
#define TONEMAPPER_USE_BLOOM 1
#define TONEMAPPER_USE_GLARE 1
#define TONEMAPPER_USE_COLOR_FILTER 1
#define TONEMAPPER_EXTRA_TEXTURE_COUNT 1
#define TONEMAPPER_ENVIRONMENT_V2
#include "tonemapper.hlsl"

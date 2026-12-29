// RenoDX ToneMapPass injection starting shapes.
// Use only after DevKit/resource analysis proves the shader receives real upstream data.
// Keep nearby vanilla code readable or commented when adapting decompiled shaders.
// This file is a snippet asset, not a standalone shader. Copy/adapt one pattern
// into the proven target shader and replace placeholder signal names there.

#if 0

// Required modern shared.h setup (before #include "../../shaders/renodx.hlsl").
// Without RENODX_RENO_DRT_TONE_MAP_METHOD, draw.hlsl/reno_drt.hlsl default to legacy DANIELE (0.f).
#define RENODX_TONE_MAP_TYPE                 shader_injection.tone_map_type
#define RENODX_PEAK_WHITE_NITS               shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS            shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS           shader_injection.graphics_white_nits
#define RENODX_RENO_DRT_TONE_MAP_METHOD      renodx::tonemap::renodrt::config::tone_map_method::NEUTWO
#define RENODX_TONE_MAP_CLAMP_PEAK           -1.f
#define RENODX_TONE_MAP_HUE_CORRECTION       0.f
#define RENODX_SWAP_CHAIN_OUTPUT_PRESET      shader_injection.swap_chain_output_preset
#define RENODX_GAMMA_CORRECTION              ((shader_injection.swap_chain_output_preset == 0.f) ? 0.f : shader_injection.gamma_correction)
#define RENODX_SWAP_CHAIN_GAMMA_CORRECTION   RENODX_GAMMA_CORRECTION

// Pattern 1: graded path with an engineered neutral/reference baseline.
// Do not set neutral_sdr to saturate(untonemapped). Raw hard clip of the HDR
// source destroys hue/saturation and is not a valid recommendation. Use a
// proven analytic vanilla tonemap, RenoDRT neutral, max-channel/gamut-compressed
// LUT proxy, or selective clip-emulation baseline that matches the grade path.
// All ToneMapPass inputs here are linear; decode sRGB/gamma LUT outputs before
// assigning them to neutral_sdr or graded_sdr.
float3 untonemapped = scene_color;              // Proven scene/pre-SDR signal.
float3 neutral_sdr = engineered_neutral_sdr;    // Proven neutral/reference baseline for UpgradeToneMap.
float3 graded_sdr = vanilla_graded_sdr;         // Vanilla SDR after grade/LUT/masks.
float3 output_color = renodx::draw::ToneMapPass(untonemapped, graded_sdr, neutral_sdr);

// Pattern 2: no grade/LUT preservation is needed.
float3 output_color_no_lut = renodx::draw::ToneMapPass(untonemapped);

// Pattern 3: graded SDR is trustworthy and default RenoDRT neutral is acceptable.
float3 output_color_graded = renodx::draw::ToneMapPass(untonemapped, graded_sdr);

// Pattern 4: intermediate-output shader path. Apply the proven tonemap first,
// then write through RenderIntermediatePass so the later swapchain proxy can
// decode/encode consistently.
float3 tonemapped = renodx::draw::ToneMapPass(untonemapped);
float3 intermediate = renodx::draw::RenderIntermediatePass(tonemapped);

#endif

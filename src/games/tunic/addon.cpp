/*
 * Copyright (C) 2023 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <DirectXMath.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/dlss_settings.hpp"
#include "../../mods/dlss/unity_frame_capture.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/dlss/capture.hpp"
#include "../../utils/dlss/nvngx_host.hpp"
#include "../../utils/path.hpp"
#include "../../utils/dlss/temporal.hpp"
#include "../../utils/unity.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"

namespace {

std::atomic_bool dlaa_requested = false;
ShaderInjectData shader_injection;
float dlaa_setting = 0.f;
float dlaa_model_setting = 2.f;
std::atomic_uint dlaa_model = 2;
std::atomic_bool reset_dlaa = true;
std::atomic_bool fg_requested = false;
float fg_setting = 0.f;
float fg_mode = 1.f;
float fg_multiplier = 2.f;
float fg_target_fps = 0.f;
float fg_reflex = static_cast<float>(renodx::utils::dlss::frame_generation::ReflexMode::ON);
float fg_ui = 1.f;
bool fg_startup_proxy = false;
uint64_t temporal_frame_index = 1;
uint64_t camera_constants_frame = 0;
uint64_t raster_constants_frame = 0;
uint64_t motion_capture_frame = 0;
std::array<float, 16> motion_view_projection = {};
std::array<float, 16> raster_view_projection = {};
renodx::utils::dlss::capture::D3D11PixelConstants pixel_constants;
renodx::utils::dlss::capture::D3D11Texture captured_depth;
renodx::utils::dlss::capture::D3D11Texture captured_motion;
renodx::utils::dlss::nvngx_host::D3D11Reconstruction reconstruction{/*invert_indicator_y=*/true};
reshade::api::swapchain* camera_host = nullptr;
uint64_t evaluated_frame = 0;
renodx::utils::dlss::temporal::FrameState fg_temporal;
std::array<float, 16> captured_fg_vp = {};
std::array<float, 16> previous_fg_vp = {};
uint64_t previous_fg_frame = 0;
renodx::utils::render::RenderPass fg_color_pass;
Microsoft::WRL::ComPtr<ID3D11Texture2D> fg_color;
Microsoft::WRL::ComPtr<ID3D11RenderTargetView> fg_color_rtv;
uint64_t fg_color_frame = 0;
std::array<renodx::utils::device_proxy::ProxySharedResourcePair, 3> fg_pairs;
std::array<reshade::api::resource_view, 4> fg_uavs = {};
reshade::api::resource fg_oriented_texture = {};
reshade::api::resource_view fg_oriented_color = {};
renodx::utils::render::RenderPass fg_input_pass;
bool fg_transport_failed = false;
struct PublishedFrame {
  std::mutex mutex;
  renodx::mods::streamline::FrameInput frame;
  reshade::api::device* source_device = nullptr;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> color;
  Microsoft::WRL::ComPtr<ID3D11Texture2D> offered_color;
};
PublishedFrame published;

void ResetFrameTransport() {
  {
    const std::scoped_lock lock(published.mutex);
    published.frame.ready = false;
    published.frame.capture_frame_index.reset();
    published.frame.depth = published.frame.motion_vectors = published.frame.ui_alpha = {};
    published.frame.device = nullptr;
    published.color.Reset();
  }
  if (!renodx::mods::streamline::TryWaitForD3D11FrameInputRelease()) {
    fg_transport_failed = true;
    return;
  }
  if (auto* device = fg_pairs.front().host_device) {
    fg_input_pass.DestroyAll(device);
    for (auto& view : fg_uavs) {
      if (view.handle) device->destroy_resource_view(view);
      view = {};
    }
    if (fg_oriented_color.handle) device->destroy_resource_view(fg_oriented_color);
    if (fg_oriented_texture.handle) device->destroy_resource(fg_oriented_texture);
    fg_oriented_color = {};
    fg_oriented_texture = {};
  }
  fg_input_pass = {};
  for (auto& pair : fg_pairs) {
    if (pair.host_device) renodx::utils::device_proxy::ReleaseProxySharedResourcePair(&pair);
  }
  fg_transport_failed = false;
}

renodx::mods::streamline::HudlessInput GetHudlessSource() {
  const std::scoped_lock lock(published.mutex);
  published.frame.ready = false;
  published.frame.capture_frame_index.reset();
  const auto& frame = published.frame;
  if (!fg_requested.load() || !published.color || frame.failed || !frame.device || !frame.depth.handle || !frame.motion_vectors.handle
      || (frame.options.ui_recomposition && !frame.ui_alpha.handle) || !frame.temporal.projection_valid || !frame.temporal.camera_matrices_valid
      || !frame.temporal.camera.valid || !frame.temporal.camera.position_valid) return {};
  published.offered_color = std::move(published.color);
  published.frame.capture_frame_index = published.frame.temporal.frame_index;
  published.frame.ready = true;
  return {.device = published.source_device, .resource = {reinterpret_cast<uintptr_t>(published.offered_color.Get())}};
}

bool IsTemporalRequested() {
  return dlaa_requested.load(std::memory_order_relaxed) || fg_requested.load(std::memory_order_relaxed);
}

bool OnCameraMotionDraw(reshade::api::command_list* commands) {
  shader_injection.camera_orthographic_motion_enabled = 0.f;
  if (!IsTemporalRequested() || !camera_host || commands->get_device() != camera_host->get_device()) return true;
  camera_constants_frame = 0;
  try {
    if (captured_depth.CaptureShaderResource(commands, reshade::api::shader_stage::pixel, 0, temporal_frame_index)
        && pixel_constants.Copy(commands, 0, 8, motion_view_projection)) {
      camera_constants_frame = temporal_frame_index;
      if (raster_constants_frame == temporal_frame_index
          && renodx::utils::unity::CopyMainCameraStateForD3D11OrthographicViewProjection(
              motion_view_projection, captured_depth.Width(), captured_depth.Height())
          && std::isfinite(raster_view_projection[12]) && std::isfinite(raster_view_projection[13])) {
        shader_injection.camera_jitter_ndc_x = raster_view_projection[12] - motion_view_projection[12];
        shader_injection.camera_jitter_ndc_y = raster_view_projection[13] - motion_view_projection[13];
        shader_injection.camera_orthographic_motion_enabled = 1.f;
      }
    }
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
  return true;
}

bool OnObjectMotionDraw(reshade::api::command_list* commands) {
  if (!IsTemporalRequested() || !camera_host || commands->get_device() != camera_host->get_device()) return true;
  raster_constants_frame = 0;
  if (pixel_constants.Copy(commands, 2, 68, raster_view_projection, reshade::api::shader_stage::vertex)) {
    raster_constants_frame = temporal_frame_index;
  }
  return true;
}

void OnMotionDrawn(reshade::api::command_list* commands) {
  if (!IsTemporalRequested() || !camera_host || commands->get_device() != camera_host->get_device()) return;
  motion_capture_frame = 0;
  try {
    if (captured_motion.CaptureRenderTarget(commands, 0, temporal_frame_index)) motion_capture_frame = temporal_frame_index;
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
}

std::optional<renodx::utils::unity::MainCameraState> MatchCamera(uint32_t width, uint32_t height) {
  if (camera_constants_frame != temporal_frame_index || raster_constants_frame != temporal_frame_index
      || motion_capture_frame != temporal_frame_index || captured_depth.FrameIndex() != temporal_frame_index
      || width != captured_depth.Width() || width != captured_motion.Width()
      || height != captured_depth.Height() || height != captured_motion.Height()) return std::nullopt;
  for (size_t i = 0; i < 16; ++i) {
    if (!std::isfinite(raster_view_projection[i]) || !std::isfinite(motion_view_projection[i])) return std::nullopt;
    if (i != 12 && i != 13 && std::abs(raster_view_projection[i] - motion_view_projection[i]) > 0.00001f) return std::nullopt;
  }
  return renodx::utils::unity::CopyMainCameraStateForD3D11OrthographicViewProjection(motion_view_projection, width, height);
}

bool OnBeforeDepthOfField(reshade::api::command_list* commands) {
  if (!dlaa_requested.load() || evaluated_frame == temporal_frame_index || camera_host == nullptr
      || camera_host->get_device() != commands->get_device()) return true;
  auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(commands->get_native()));
  if (context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return true;
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> srv;
  context->PSGetShaderResources(0, 1, &srv);
  if (!srv) return true;
  Microsoft::WRL::ComPtr<ID3D11Resource> resource;
  srv->GetResource(&resource);
  Microsoft::WRL::ComPtr<ID3D11Texture2D> scene;
  if (FAILED(resource.As(&scene))) return true;
  D3D11_TEXTURE2D_DESC desc;
  scene->GetDesc(&desc);
  if (desc.MipLevels != 1 || desc.ArraySize != 1 || desc.SampleDesc.Count != 1 || !MatchCamera(desc.Width, desc.Height)) return true;
  auto snapshot = renodx::utils::state::GetSnapshot(commands);
  if (!snapshot) {
    reshade::log::message(reshade::log::level::error, "Tunic DLAA: caller state unavailable before evaluation.");
    return true;
  }
  static const auto application_path = renodx::utils::path::GetExecutableBasePath();
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  context->GetDevice(&device);
  auto result = reconstruction.TryInitialize(device.Get(), "823405a8-6bcf-40b7-9e60-e4a732cda096", "2020.3.17", application_path.c_str());
  if (NVSDK_NGX_SUCCEED(result)) {
    static constexpr std::array presets = {NVSDK_NGX_DLSS_Hint_Render_Preset_Default, NVSDK_NGX_DLSS_Hint_Render_Preset_J,
                                           NVSDK_NGX_DLSS_Hint_Render_Preset_K, NVSDK_NGX_DLSS_Hint_Render_Preset_L, NVSDK_NGX_DLSS_Hint_Render_Preset_M};
    const float width = static_cast<float>(desc.Width), height = static_cast<float>(desc.Height);
    const bool reset = reset_dlaa.exchange(false) || evaluated_frame + 1 != temporal_frame_index;
    result = reconstruction.TryEvaluate(context, scene.Get(), desc,
        reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(captured_depth.Resource().handle)),
        reinterpret_cast<ID3D11Resource*>(static_cast<uintptr_t>(captured_motion.Resource().handle)), nullptr,
        (raster_view_projection[12] - motion_view_projection[12]) * width * 0.5f,
        (raster_view_projection[13] - motion_view_projection[13]) * height * -0.5f, reset,
        presets.at(dlaa_model.load()), NVSDK_NGX_DLSS_Feature_Flags_IsHDR | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted
                                           | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure, -width, -height);
  }
  snapshot->Apply();
  if (NVSDK_NGX_SUCCEED(result)) {
    evaluated_frame = temporal_frame_index;
  } else {
    reset_dlaa.store(true);
    renodx::utils::log::e("Tunic DLAA: NGX evaluation failed: ", static_cast<unsigned int>(result));
  }
  return true;
}

bool UpgradeRTVShader(reshade::api::command_list* cmd_list) {
  auto rtvs = renodx::utils::swapchain::GetRenderTargets(cmd_list);
  bool changed = false;
  for (auto rtv : rtvs) {
    changed = renodx::mods::swapchain::ActivateCloneHotSwap(cmd_list->get_device(), rtv);
  }
  if (changed) {
    renodx::mods::swapchain::FlushDescriptors(cmd_list);
    renodx::mods::swapchain::RewriteRenderTargets(cmd_list, rtvs.size(), rtvs.data(), {0});
  }
  return true;
}

const renodx::mods::shader::CustomShaders custom_shaders = {
    {0x25693184, {.crc32 = 0x25693184, .on_draw = &OnBeforeDepthOfField}},
    {0x8BCBB918, {.crc32 = 0x8BCBB918, .code = __0x8BCBB918, .on_draw = &OnCameraMotionDraw, .on_drawn = &OnMotionDrawn}},
    {0x942C12D2, {.crc32 = 0x942C12D2, .on_draw = &OnObjectMotionDraw}},
    {0x949E4014, {.crc32 = 0x949E4014, .on_draw = &OnObjectMotionDraw}},
    {0x9875C305, {.crc32 = 0x9875C305, .on_draw = &OnObjectMotionDraw}},
    {0x67F6DD7A, {.crc32 = 0x67F6DD7A, .on_draw = &OnObjectMotionDraw, .on_drawn = &OnMotionDrawn}},
    CustomShaderEntry(0xEEFE9737),                             // LUT
    CustomShaderEntry(0xAA66A0B6),                             // LUT + Noise
    {0x4AC5CC39, {.crc32 = 0x4AC5CC39, .code = __0x4AC5CC39, .on_draw = &UpgradeRTVShader,
                  .on_drawn = [](reshade::api::command_list* commands) {
                    if (!fg_requested.load() || camera_host == nullptr || commands->get_device() != camera_host->get_device()) return;
                    fg_temporal = {};
                    try {
                      renodx::mods::dlss::unity_frame_capture::CaptureGlow(commands, temporal_frame_index);
                      const auto& scene = renodx::mods::dlss::unity_frame_capture::capture;
                      if (!scene.awaiting_copy || scene.frame != temporal_frame_index) return;
                      const auto camera = MatchCamera(scene.desc.Width, scene.desc.Height);
                      if (!camera) return;
                      const auto load = [](const std::array<float, 16>& values) {
                        DirectX::XMFLOAT4X4 matrix;
                        std::memcpy(&matrix, values.data(), sizeof(matrix));
                        return DirectX::XMLoadFloat4x4(&matrix);
                      };
                      const auto store = [](DirectX::FXMMATRIX matrix, std::array<float, 16>* values) {
                        DirectX::XMFLOAT4X4 data;
                        DirectX::XMStoreFloat4x4(&data, matrix);
                        std::memcpy(values->data(), &data, sizeof(data));
                        return std::ranges::all_of(*values, [](float v) { return std::isfinite(v); });
                      };
                      const bool consecutive = previous_fg_frame != 0 && previous_fg_frame + 1 == temporal_frame_index;
                      const auto vp = load(motion_view_projection);
                      const auto projection = load(camera->camera_to_world) * vp;
                      const auto clip_to_previous = DirectX::XMMatrixInverse(nullptr, vp) * (consecutive ? load(previous_fg_vp) : vp);
                      const auto& m = camera->camera_to_world;
                      const float width = static_cast<float>(scene.desc.Width), height = static_cast<float>(scene.desc.Height);
                      renodx::utils::dlss::temporal::FrameState frame = {
                          .frame_index = temporal_frame_index, .render_width = scene.desc.Width, .render_height = scene.desc.Height,
                          .camera = {.right = {m[0], m[1], m[2]}, .up = {m[4], m[5], m[6]}, .forward = {-m[8], -m[9], -m[10]},
                                     .position = {m[12], m[13], m[14]}, .position_valid = true},
                          .jitter_offset = {(raster_view_projection[12] - motion_view_projection[12]) * width * 0.5f,
                                            (raster_view_projection[13] - motion_view_projection[13]) * height * -0.5f},
                          .camera_fov = DirectX::XMConvertToRadians(camera->field_of_view_degrees), .camera_aspect_ratio = width / height,
                          .camera_near = camera->near_plane, .camera_far = camera->far_plane,
                          .depth_inverted = true, .camera_motion_included = true, .reset = !consecutive, .orthographic_projection = true};
                      frame.camera_matrices_valid = renodx::utils::dlss::temporal::OrthonormalizeCamera(&frame.camera);
                      frame.projection_valid = store(projection, &frame.camera_view_to_clip)
                          && store(DirectX::XMMatrixInverse(nullptr, projection), &frame.clip_to_camera_view)
                          && store(clip_to_previous, &frame.clip_to_prev_clip)
                          && store(DirectX::XMMatrixInverse(nullptr, clip_to_previous), &frame.prev_clip_to_clip);
                      if (frame.camera_matrices_valid && frame.projection_valid) {
                        captured_fg_vp = motion_view_projection;
                        fg_temporal = frame;
                      }
                    } catch (const std::exception& error) {
                      renodx::mods::dlss::unity_frame_capture::Reset(commands->get_device());
                      reshade::log::message(reshade::log::level::error, error.what());
                    }
                  }}},
    {
        0x49E25D6C,
        {
            .crc32 = 0x49E25D6C,
            .on_draw = [](reshade::api::command_list* commands) {
              UpgradeRTVShader(commands);
              if (fg_requested.load()) renodx::mods::dlss::unity_frame_capture::BeforeCopy(commands, temporal_frame_index);
              return true;
            },
            .on_drawn = [](reshade::api::command_list* commands) {
              if (fg_requested.load()) renodx::mods::dlss::unity_frame_capture::AfterCopy(commands);
            },
        },
    }};

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .label = "Settings Mode",
        .labels = {"Simple", "Intermediate", "Advanced"},
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &RENODX_TONE_MAP_TYPE,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 3.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &RENODX_PEAK_WHITE_NITS,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 4000.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &RENODX_DIFFUSE_WHITE_NITS,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of 100% white in nits",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &RENODX_GRAPHICS_WHITE_NITS,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueProcessor",
        .binding = &RENODX_TONE_MAP_HUE_PROCESSOR,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Processor",
        .section = "Tone Mapping",
        .tooltip = "Selects hue processor",
        .labels = {"OKLab", "ICtCp", "darkTable UCS"},
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .is_visible = []() { return settings[0]->GetValue() >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &RENODX_TONE_MAP_HUE_SHIFT,
        .default_value = 100.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWorkingColorSpace",
        .binding = &RENODX_TONE_MAP_WORKING_COLOR_SPACE,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Working Color Space",
        .section = "Tone Mapping",
        .labels = {"BT709", "BT2020", "AP1"},
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .is_visible = []() { return settings[0]->GetValue() >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &RENODX_TONE_MAP_HUE_CORRECTION,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Hue retention strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return settings[0]->GetValue() >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &RENODX_GAMMA_CORRECTION,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Gamma Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"Off", "2.2", "BT.1886"},
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &RENODX_TONE_MAP_PER_CHANNEL,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .is_visible = []() { return settings[0]->GetValue() >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &RENODX_TONE_MAP_EXPOSURE,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &RENODX_TONE_MAP_HIGHLIGHTS,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &RENODX_TONE_MAP_SHADOWS,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &RENODX_TONE_MAP_CONTRAST,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &RENODX_TONE_MAP_SATURATION,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &RENODX_TONE_MAP_HIGHLIGHT_SATURATION,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE >= 1; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &RENODX_TONE_MAP_BLOWOUT,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &RENODX_TONE_MAP_FLARE,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = []() { return RENODX_TONE_MAP_TYPE == 3; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTStrength",
        .binding = &CUSTOM_LUT_STRENGTH,
        .default_value = 100.f,
        .label = "LUT Strength",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTScaling",
        .binding = &CUSTOM_LUT_SCALING,
        .default_value = 100.f,
        .label = "LUT Scaling",
        .section = "Color Grading",
        .tooltip = "Scales the color grade LUT to full range when size is clamped.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeLUTSampling",
        .binding = &CUSTOM_LUT_TETRAHEDRAL,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "LUT Sampling",
        .section = "Color Grading",
        .labels = {"Trilinear", "Tetrahedral"},
        .is_visible = []() { return settings[0]->GetValue() >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxNoise",
        .binding = &CUSTOM_NOISE,
        .default_value = 50.f,
        .label = "Noise",
        .section = "Effects",
        .tooltip = "Noise pattern added to game in some areas.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxScreenGlow",
        .binding = &CUSTOM_SCREEN_GLOW,
        .default_value = 100.f,
        .label = "Screen Glow",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "FxMotionBlur",
        .binding = &CUSTOM_MOTION_BLUR,
        .default_value = 100.f,
        .label = "Motion Blur",
        .section = "Effects",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Reset All",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "HDR Look",
        .section = "Options",
        .group = "button-line-1",
        .on_change = []() {
          for (auto* setting : settings) {
            if (setting->key.empty()) continue;
            if (!setting->can_reset) continue;
            if (setting->key == "ColorGradeSaturation" || setting->key == "ColorGradeContrast" || setting->key == "ColorGradeBlowout") {
              renodx::utils::settings::UpdateSetting(setting->key, 80.f);
            } else {
              renodx::utils::settings::UpdateSetting(setting->key, setting->default_value);
            }
          }
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Discord",
        .section = "Options",
        .group = "button-line-2",
        .tint = 0x5865F2,
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://discord.gg/", "F6AUTeWJHM");
        },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::BUTTON,
        .label = "Github",
        .section = "Options",
        .group = "button-line-2",
        .on_change = []() {
          renodx::utils::platform::LaunchURL("https://github.com/clshortfuse/renodx");
        },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSetting("DlaaEnabled", 0.f);
  renodx::utils::settings::UpdateSetting("DlssFrameGeneration", 0.f);
  renodx::utils::settings::UpdateSetting("ToneMapType", 0.f);
  renodx::utils::settings::UpdateSetting("ToneMapPeakNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapGameNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapUINits", 203.f);
  // renodx::utils::settings::UpdateSetting("ToneMapHueProcessor", 1.f);
  // renodx::utils::settings::UpdateSetting("ToneMapHueShift", 1.f);
  // renodx::utils::settings::UpdateSetting("ToneMapWorkingColorSpace", 1.f);
  // renodx::utils::settings::UpdateSetting("ToneMapHueCorrection", 1.f);
  renodx::utils::settings::UpdateSetting("GammaCorrection", 0.f);
  // renodx::utils::settings::UpdateSetting("ToneMapScaling", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeExposure", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeHighlights", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeShadows", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeContrast", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeSaturation", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeHighlightSaturation", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeBlowout", 1.f);
  // renodx::utils::settings::UpdateSetting("ColorGradeFlare", 1.f);
  renodx::utils::settings::UpdateSetting("ColorGradeLUTStrength", 100.f);
  renodx::utils::settings::UpdateSetting("ColorGradeLUTScaling", 0.f);
  renodx::utils::settings::UpdateSetting("ColorGradeLUTSampling", 0.f);
  renodx::utils::settings::UpdateSetting("FxNoise", 50.f);
  renodx::utils::settings::UpdateSetting("FxScreenGlow", 100.f);
  renodx::utils::settings::UpdateSetting("FxMotionBlur", 100.f);
}

bool fired_on_init_swapchain = false;

HHOOK camera_install_hook = nullptr;

LRESULT CALLBACK OnCameraThreadMessage(int code, WPARAM wparam, LPARAM lparam) {
  static std::atomic_flag installing_or_finished = ATOMIC_FLAG_INIT;
  if (code == HC_ACTION && IsTemporalRequested() && !installing_or_finished.test(std::memory_order_relaxed)
      && !installing_or_finished.test_and_set()) {
    try {
      if (renodx::utils::unity::InstallMainCameraMotionControl(IsTemporalRequested)
          == renodx::utils::unity::CameraControlState::WAITING_FOR_CAMERA) {
        installing_or_finished.clear();
      }
    } catch (const std::exception& error) {
      reshade::log::message(reshade::log::level::error, error.what());
    }
  }
  return CallNextHookEx(nullptr, code, wparam, lparam);
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (peak.has_value()) {
    settings[2]->default_value = peak.value();
    settings[2]->can_reset = true;
  }

}

void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (camera_host != swapchain) return;
  if (fg_startup_proxy) ResetFrameTransport();
  {
    const std::scoped_lock lock(published.mutex);
    published.frame = {};
    published.source_device = nullptr;
    published.color.Reset();
    published.offered_color.Reset();
  }
  renodx::mods::dlss::unity_frame_capture::Reset(swapchain->get_device());
  renodx::utils::unity::SetMainCameraJitterEnabled(false);
  reset_dlaa.store(true);
  reconstruction.Reset();
  fg_temporal = {};
  previous_fg_frame = 0;
  fg_color_pass.DestroyAll(swapchain->get_device());
  fg_color_pass = {};
  fg_color_rtv.Reset();
  fg_color.Reset();
  fg_color_frame = 0;
  captured_motion.Reset();
  captured_depth.Reset();
  pixel_constants.Reset();
  evaluated_frame = camera_constants_frame = raster_constants_frame = motion_capture_frame = 0;
  if (resize) return;
  camera_host = nullptr;
  if (camera_install_hook != nullptr && !UnhookWindowsHookEx(camera_install_hook)) {
    reshade::log::message(reshade::log::level::error, "Tunic: could not remove window-thread callback.");
  }
  camera_install_hook = nullptr;
}

void OnPresent(reshade::api::command_queue*, reshade::api::swapchain* swapchain, const reshade::api::rect*,
               const reshade::api::rect*, uint32_t, const reshade::api::rect*) {
  if (camera_host == nullptr && IsTemporalRequested() && swapchain->get_device()->get_api() == reshade::api::device_api::d3d11
      && (!fg_startup_proxy || renodx::utils::device_proxy::IsSelectedHostSwapchain(swapchain))) {
    DWORD process = 0;
    const DWORD thread = GetWindowThreadProcessId(static_cast<HWND>(swapchain->get_hwnd()), &process);
    if (thread != 0 && process == GetCurrentProcessId()) {
      camera_host = swapchain;
      camera_install_hook = SetWindowsHookExW(WH_CALLWNDPROC, OnCameraThreadMessage, nullptr, thread);
      if (!camera_install_hook) reshade::log::message(reshade::log::level::error, "Tunic: could not schedule camera installation on the window thread.");
    }
  }
  if (swapchain != camera_host) return;
  renodx::mods::dlss::unity_frame_capture::Publish(temporal_frame_index);
  const auto& scene = renodx::mods::dlss::unity_frame_capture::capture;
  fg_color_frame = 0;
  if (fg_requested.load() && scene.valid && scene.device == swapchain->get_device() && scene.context
      && scene.context->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE && fg_temporal.frame_index == temporal_frame_index) {
    auto* commands = scene.composition.command_list;
    D3D11_TEXTURE2D_DESC desc = {};
    if (fg_color) fg_color->GetDesc(&desc);
    if (!fg_color_rtv || desc.Width != scene.desc.Width || desc.Height != scene.desc.Height) {
      fg_color_pass.DestroyAll(scene.device);
      fg_color_pass = {};
      fg_color_rtv.Reset();
      fg_color.Reset();
      desc = {.Width = scene.desc.Width, .Height = scene.desc.Height, .MipLevels = 1, .ArraySize = 1,
              .Format = DXGI_FORMAT_R10G10B10A2_UNORM, .SampleDesc = {.Count = 1}, .Usage = D3D11_USAGE_DEFAULT,
              .BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE};
      Microsoft::WRL::ComPtr<ID3D11Device> device;
      scene.context->GetDevice(&device);
      if (FAILED(device->CreateTexture2D(&desc, nullptr, &fg_color)) || FAILED(device->CreateRenderTargetView(fg_color.Get(), nullptr, &fg_color_rtv))) {
        reshade::log::message(reshade::log::level::error, "Tunic FG: could not allocate the HUD-less HDR10 target.");
      } else {
        fg_color_pass.render_target_slots.views = {{reinterpret_cast<uintptr_t>(fg_color_rtv.Get())}};
        fg_color_pass.auto_generate_render_target_formats = false;
        fg_color_pass.pipeline_subobjects.render_target_formats = {reshade::api::format::r10g10b10a2_unorm};
        fg_color_pass.pipeline_subobjects.vertex_shader = __fg_output_vertex_dx11;
        fg_color_pass.pipeline_subobjects.pixel_shader = __fg_output_dx11;
        fg_color_pass.viewports = {{0.f, 0.f, static_cast<float>(desc.Width), static_cast<float>(desc.Height), 0.f, 1.f}};
        fg_color_pass.use_render_pass = false;
        fg_color_pass.sampler_descs.emplace_back();
        fg_color_pass.push_constants[{13, 0}] = {reinterpret_cast<const float*>(&shader_injection), sizeof(shader_injection) / sizeof(float)};
      }
    }
    if (!fg_transport_failed && fg_pairs.front().host_shared_resource.handle) {
      const auto size = scene.device->get_resource_desc(fg_pairs.front().host_shared_resource).texture;
      if (size.width != desc.Width || size.height != desc.Height) ResetFrameTransport();
    }
    if (!fg_transport_failed && !fg_oriented_color.handle && fg_color_rtv && renodx::utils::device_proxy::IsProxyRuntimeAccessible()) {
      using namespace reshade::api;
      constexpr std::array formats = {reshade::api::format::r32_float, reshade::api::format::r16g16_float, reshade::api::format::r8_unorm};
      for (size_t i = 0; i < formats.size(); ++i) {
        if (!renodx::utils::device_proxy::AccessProxySharedResourcePair(scene.device,
                reshade::api::resource_desc(desc.Width, desc.Height, 1, 1, formats[i], 1, reshade::api::memory_heap::gpu_only,
                    reshade::api::resource_usage::shader_resource | reshade::api::resource_usage::unordered_access),
                reshade::api::resource_usage::general, &fg_pairs[i], [](const auto&) {}) ||
            !scene.device->create_resource_view(fg_pairs[i].host_shared_resource, resource_usage::unordered_access,
                resource_view_desc(formats[i]), &fg_uavs[i])) {
          fg_transport_failed = true;
          break;
        }
      }
      constexpr auto color_format = format::r16g16b16a16_float;
      if (!fg_transport_failed && (!scene.device->create_resource(
              resource_desc(desc.Width, desc.Height, 1, 1, color_format, 1, memory_heap::gpu_only,
                            resource_usage::shader_resource | resource_usage::unordered_access),
              nullptr, resource_usage::general, &fg_oriented_texture)
          || !scene.device->create_resource_view(fg_oriented_texture, resource_usage::unordered_access, resource_view_desc(color_format), &fg_uavs[3])
          || !scene.device->create_resource_view(fg_oriented_texture, resource_usage::shader_resource, resource_view_desc(color_format), &fg_oriented_color))) {
        fg_transport_failed = true;
      }
      if (fg_transport_failed) {
        reshade::log::message(reshade::log::level::error, "Tunic FG: shared temporal input allocation failed.");
      } else {
        fg_input_pass.pipeline_subobjects.compute_shader = __streamline_temporal_inputs;
        fg_input_pass.unordered_access_slots.views.assign(fg_uavs.begin(), fg_uavs.end());
        fg_input_pass.dispatch_group_counts = {(desc.Width + 7) / 8, (desc.Height + 7) / 8, 1};
      }
    }
    if (!fg_transport_failed && fg_oriented_color.handle && fg_color_rtv && commands
        && captured_depth.FrameIndex() == temporal_frame_index && motion_capture_frame == temporal_frame_index
        && renodx::mods::streamline::TryWaitForD3D11FrameInputWrite()) {
      static constexpr std::array<float, 8> constants = {-1.f, 1.f, std::bit_cast<float>(1u), std::bit_cast<float>(1u), std::bit_cast<float>(1u)};
      fg_input_pass.push_constants[{0, 0}] = constants;
      fg_input_pass.shader_resource_slots.views = {captured_depth.View(), captured_motion.View(),
          {reinterpret_cast<uintptr_t>(scene.alpha_srv.Get())}, {reinterpret_cast<uintptr_t>(scene.hudless_srv.Get())}};
      fg_color_pass.shader_resource_slots.views = {fg_oriented_color};
      if (renodx::utils::state::GetSnapshot(commands) && fg_input_pass.Render(commands) && fg_color_pass.Render(commands)) {
        fg_color_frame = temporal_frame_index;
      } else {
        reshade::log::message(reshade::log::level::error, "Tunic FG: HUD-less HDR10 conversion did not run.");
      }
    }
  }
  if (fg_color_frame == temporal_frame_index) {
    previous_fg_vp = captured_fg_vp;
    previous_fg_frame = temporal_frame_index;
  } else {
    fg_temporal = {};
    previous_fg_frame = 0;
  }
  if (fg_startup_proxy) {
    const std::shared_lock settings_lock(renodx::utils::mutex::global_mutex);
    const std::scoped_lock lock(published.mutex);
    using Mode = renodx::utils::dlss::frame_generation::Mode;
    published.frame = {
        .temporal = fg_temporal,
        .options = {.mode = !fg_requested.load() ? Mode::OFF : (fg_mode == 1.f ? Mode::AUTOMATIC : Mode::FIXED),
                    .frames_to_generate = static_cast<uint32_t>(fg_multiplier) - 1u,
                    .reflex_mode = static_cast<renodx::utils::dlss::frame_generation::ReflexMode>(fg_reflex),
                    .ui_recomposition = fg_ui == 1.f, .dynamic_target_frame_rate = fg_target_fps},
        .waiting_reason = fg_color_frame ? "Waiting for shared depth and motion" : "Waiting for matching scene and camera"};
    published.frame.failed = fg_transport_failed;
    if (fg_transport_failed) published.frame.waiting_reason = "Temporal input transport failed";
    if (fg_color_frame && fg_pairs[0].proxy_device && fg_pairs[0].proxy_device == fg_pairs[1].proxy_device && fg_pairs[0].proxy_device == fg_pairs[2].proxy_device) {
      // The compute pass reflects texture Y. Apply that basis change only to the FG copy.
      auto& temporal = published.frame.temporal;
      temporal.motion_vector_scale = {1.f, 1.f};
      for (size_t i = 0; i < 16; ++i) {
        const bool row_y = i / 4 == 1, column_y = i % 4 == 1;
        if (column_y) temporal.camera_view_to_clip[i] *= -1.f;
        if (row_y) temporal.clip_to_camera_view[i] *= -1.f;
        if (row_y != column_y) {
          temporal.clip_to_prev_clip[i] *= -1.f;
          temporal.prev_clip_to_clip[i] *= -1.f;
        }
      }
      temporal.jitter_offset[1] *= -1.f;
      temporal.camera_pinhole_offset[1] *= -1.f;
      published.frame.device = fg_pairs[0].proxy_device;
      published.frame.depth = fg_pairs[0].proxy_shared_resource;
      published.frame.motion_vectors = fg_pairs[1].proxy_shared_resource;
      if (scene.composition.complete) published.frame.ui_alpha = fg_pairs[2].proxy_shared_resource;
      else if (published.frame.options.ui_recomposition) published.frame.waiting_reason = "Waiting for matching UI coverage";
    }
    published.source_device = swapchain->get_device();
    published.color = fg_color_frame ? fg_color : nullptr;
  }
  renodx::utils::unity::SetMainCameraJitterEnabled(dlaa_requested.load() && evaluated_frame == temporal_frame_index);
  ++temporal_frame_index;
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Tunic";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH: {
      if (!reshade::register_addon(h_module)) return FALSE;
      renodx::utils::dlss::debug::UseTaggedResources(fdw_reason);
      renodx::utils::state::use_snapshot = true;
      renodx::utils::constants::capture_constant_buffers = true;

      auto dlaa_controls = renodx::mods::dlss::reconstruction::CreateDlaaSettings(&dlaa_setting, &dlaa_model_setting);
      dlaa_controls[0]->parse = [](float value) {
        if (dlaa_requested.exchange(value == 1.f) != (value == 1.f)) {
          reset_dlaa.store(true);
          renodx::utils::unity::SetMainCameraJitterEnabled(false);
        }
        return value;
      };
      dlaa_controls[1]->parse = [count = dlaa_controls[1]->labels.size()](float value) {
        if (!(value >= 0.f && value < static_cast<float>(count))) {
          reshade::log::message(reshade::log::level::warning, "Tunic DLAA: invalid model selection; using Auto.");
          value = 0.f;
        }
        dlaa_model.store(static_cast<unsigned int>(value));
        return value;
      };
      settings.insert(settings.end(), dlaa_controls.begin(), dlaa_controls.end());
      auto fg_controls = renodx::mods::dlss::CreateFrameGenerationSettings(
          &fg_setting, &fg_mode, &fg_multiplier, &fg_target_fps, &fg_reflex, &fg_ui);
      fg_controls.front()->parse = [](float value) {
        fg_requested.store(fg_startup_proxy && value == 1.f);
        return value;
      };
      fg_controls.back()->on_draw = [draw_status = fg_controls.back()->on_draw]() {
        if (fg_setting == 1.f && !fg_startup_proxy) {
          ImGui::TextUnformatted("Frame Generation: Restart required");
          return false;
        }
        return draw_status();
      };
      settings.insert(settings.end(), fg_controls.begin(), fg_controls.end());

      renodx::mods::swapchain::use_resource_cloning = true;

      renodx::mods::swapchain::block_focus_loss = true;
      // Always upgrade first of format
      renodx::mods::swapchain::use_resource_cloning = true;
      renodx::mods::swapchain::swap_chain_upgrade_targets.push_back({
          .old_format = reshade::api::format::r8g8b8a8_typeless,
          .new_format = reshade::api::format::r16g16b16a16_float,
          .ignore_size = true,
          .use_resource_view_cloning = true,
          .use_resource_view_hot_swap = true,
      });
      renodx::mods::swapchain::swap_chain_upgrade_targets.push_back({
          .old_format = reshade::api::format::r8g8b8a8_typeless,
          .new_format = reshade::api::format::r16g16b16a16_float,
      });

      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::register_event<reshade::addon_event::present>(OnPresent);

      break;
    }
    case DLL_PROCESS_DETACH:
      if (fg_startup_proxy) {
        renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(ResetFrameTransport);
        renodx::utils::device_proxy::UnregisterBeforeResetCallback(ResetFrameTransport);
        ResetFrameTransport();
        renodx::mods::streamline::UnregisterHudlessSourceCallback(GetHudlessSource);
        renodx::mods::streamline::Use(fdw_reason);
      }
      if (camera_host != nullptr) OnDestroySwapchain(camera_host, false);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    fg_startup_proxy = fg_setting == 1.f;
    fg_requested.store(fg_startup_proxy);
    if (fg_startup_proxy) {
      renodx::mods::streamline::ConfigureFeatures({.source_api = reshade::api::device_api::d3d11, .frame_generation = true});
      renodx::mods::swapchain::swapchain_proxy_compatibility_mode = false;
      renodx::mods::swapchain::SetUseHDR10();
      renodx::mods::swapchain::expected_constant_buffer_index = 13;
      renodx::mods::swapchain::swap_chain_proxy_shaders = {
          {reshade::api::device_api::d3d11, {.vertex_shader = __fg_output_vertex_dx11, .pixel_shader = __fg_output_dx11}},
          {reshade::api::device_api::d3d12, {.vertex_shader = __fg_output_vertex_dx12, .pixel_shader = __fg_output_dx12}},
      };
    } else {
      renodx::mods::swapchain::swap_chain_proxy_vertex_shader = __swap_chain_proxy_vertex_shader;
      renodx::mods::swapchain::swap_chain_proxy_pixel_shader = __swap_chain_proxy_pixel_shader;
    }
  }
  renodx::utils::constants::Use(fdw_reason);
  renodx::mods::dlss::unity_frame_capture::Use(fdw_reason);

  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  if (fdw_reason == DLL_PROCESS_ATTACH && fg_startup_proxy) {
    renodx::utils::device_proxy::RegisterBeforeResetCallback(ResetFrameTransport);
    renodx::utils::device_proxy::RegisterBeforeDestroyCallback(ResetFrameTransport);
    renodx::mods::streamline::RegisterHudlessSourceCallback(GetHudlessSource);
    renodx::mods::streamline::Use(fdw_reason, {.frame_generation = {
        .enabled = true,
        .host = {.project_id = "823405a8-6bcf-40b7-9e60-e4a732cda096", .engine_version = "2020.3.17",
                 .log_label = "Tunic Streamline", .load_debug_ui = false},
        .get_frame = [] {
          const std::scoped_lock lock(published.mutex);
          auto frame = published.frame;
          if (!fg_requested.load()) frame.options.mode = renodx::utils::dlss::frame_generation::Mode::OFF;
          return frame;
        },
    }});
  }

  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  if (fdw_reason == DLL_PROCESS_DETACH) {
    renodx::utils::dlss::debug::UseTaggedResources(fdw_reason);
    reshade::unregister_addon(h_module);
  }
  return TRUE;
}

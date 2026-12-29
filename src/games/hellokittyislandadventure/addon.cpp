/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#include <windows.h>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/dlss/frame_generation_d3d11.hpp"
#include "../../mods/dlss/unity_dlaa.hpp"
#include "../../mods/dlss/unity_frame_capture.hpp"
#include "../../mods/dlss_settings.hpp"
#include "../../mods/shader.hpp"
#include "../../mods/swapchain_v2.hpp"
#include "../../templates/hdr10_output.hpp"
#include "../../utils/dlss/capture.hpp"
#include "../../utils/dlss/debug.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/unity.hpp"
#include "../../utils/windowing.hpp"
#include "./character_motion.hpp"
#include "./shared.h"
#include "./urp_camera.hpp"

namespace {
namespace output = renodx::templates::hdr10_output;
namespace settings_api = renodx::utils::settings;
namespace fg_capture = renodx::mods::dlss::unity_frame_capture;
namespace motion = hellokitty::character_motion;
namespace unity = renodx::utils::unity;
namespace fg = renodx::mods::dlss::frame_generation;
constexpr auto PROJECT_ID = "b7b8b690-bef7-441e-83c0-8753a69c2b14";
constexpr auto ENGINE_VERSION = "6000.0.78";
constexpr auto D3D11 = reshade::api::device_api::d3d11;
ShaderInjectData shader_injection = {};
renodx::mods::dlss::reconstruction::UnityDlaa dlaa;
fg::D3D11Integration frame_generation;
fg::D3D11Capture fg_inputs;
renodx::utils::dlss::capture::D3D11Texture preview_depth, preview_motion;
renodx::utils::dlss::capture::D3D11PixelConstants dlaa_constants;
std::array<float, 60> motion_camera_constants = {};
uint64_t preview_frame = 1;
uint64_t motion_camera_frame = 0;
uint32_t object_draws = 0;
Microsoft::WRL::ComPtr<ID3D11Resource> motion_source;
bool fg_startup_proxy = false;
bool camera_control_setup_finished = false;
HWND game_window = nullptr;

void ResetReconstruction() {
  dlaa.ResetDevice();
  unity::SetMainCameraJitterEnabled(false);
  fg_inputs = {};
  motion_source.Reset();
  motion_camera_frame = 0;
  object_draws = 0;
}

bool OnGameWindowMessage(HWND, UINT, WPARAM, LPARAM, LRESULT*, void*) {
  if (camera_control_setup_finished) return false;
  try {
    if (hellokitty::urp::InstallUrpMainCameraMotionControl()
        == renodx::utils::unity::CameraControlState::INSTALLED) {
      camera_control_setup_finished = true;
      motion::Install();
    }
  } catch (const std::exception& error) {
    camera_control_setup_finished = true;
    motion::failed.store(true);
    reshade::log::message(reshade::log::level::error, error.what());
  }
  return false;
}

void OnInitGameWindow(reshade::api::swapchain* chain, bool resize) {
  if (resize || game_window != nullptr || chain->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  const auto window = static_cast<HWND>(chain->get_hwnd());
  if (renodx::utils::windowing::HookSwapchainWindowProc(window, OnGameWindowMessage)) game_window = window;
}

void OnDestroyGameWindow(reshade::api::swapchain* chain, bool resize) {
  if (resize || game_window == nullptr || chain->get_device()->get_api() != reshade::api::device_api::d3d11 || chain->get_hwnd() != game_window) return;
  renodx::utils::windowing::UnhookSwapchainWindowProc(game_window);
  game_window = nullptr;
}

void OnDestroyDevice(reshade::api::device* device) {
  if (!preview_depth.OwnsDevice(device) && !preview_motion.OwnsDevice(device)) return;
  ResetReconstruction();
  preview_depth.Reset();
  preview_motion.Reset();
  dlaa_constants.Reset();
}

void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain* chain,
               const reshade::api::rect*, const reshade::api::rect*, uint32_t, const reshade::api::rect*) {
  auto* device = queue->get_device();
  if (device->get_api() != D3D11 || (fg_startup_proxy && !renodx::utils::device_proxy::IsSelectedHostSwapchain(chain))) return;
  motion::requested.store(dlaa.IsRequested() || (fg_startup_proxy && frame_generation.IsRequested()));
  if (!preview_depth.OwnsDevice(device)) return;
  fg_capture::Publish(preview_frame);
  dlaa.PublishDiagnostics(device, preview_frame, preview_depth, preview_motion, frame_generation);
  unity::SetMainCameraJitterEnabled(dlaa.HasOutput(preview_frame) && motion::ready.load());
  motion_source.Reset();
  object_draws = 0;
  ++preview_frame;
}

bool OnCameraMotionPreview(reshade::api::command_list* commands) {
  motion_camera_frame = 0;
  motion_source.Reset();
  object_draws = 0;
  try {
    if (preview_depth.CaptureShaderResource(commands, reshade::api::shader_stage::pixel, 0, preview_frame)
        && dlaa_constants.Copy(commands, 0, 82 * 4, motion_camera_constants)) motion_camera_frame = preview_frame;
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
  return true;
}

void OnCameraMotionDrawn(reshade::api::command_list* commands) {
  if (motion_camera_frame != preview_frame) return;
  try {
    if (!preview_motion.CaptureRenderTarget(commands, 0, preview_frame)) return;
    const auto view = renodx::utils::state::GetRenderTarget(commands, 0);
    if (view.handle) reinterpret_cast<ID3D11RenderTargetView*>(view.handle)->GetResource(motion_source.GetAddressOf());
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
}

void OnObjectMotionDrawn(reshade::api::command_list* commands) {
  if (!motion_source) return;
  const auto view = renodx::utils::state::GetRenderTarget(commands, 0);
  if (view.handle && commands->get_device()->get_resource_from_view(view).handle == reinterpret_cast<uintptr_t>(motion_source.Get())) ++object_draws;
}

bool OnBeforeBloom(reshade::api::command_list* commands) {
  if (!motion_source || motion_camera_frame != preview_frame || preview_depth.FrameIndex() != preview_frame
      || preview_motion.FrameIndex() != preview_frame) return true;
  const uint32_t width = preview_depth.Width();
  const uint32_t height = preview_depth.Height();
  if (preview_motion.Width() != width || preview_motion.Height() != height) return true;
  const auto source = renodx::utils::state::GetBoundResourceView(commands, reshade::api::shader_stage::pixel,
                                                                 reshade::api::descriptor_type::shader_resource_view, 0, 0);
  if (!source.handle) return true;
  auto* device = commands->get_device();
  const auto resource = device->get_resource_from_view(source);
  if (!resource.handle) return true;
  const auto desc = device->get_resource_desc(resource);
  if (desc.type != reshade::api::resource_type::texture_2d || desc.texture.width != width || desc.texture.height != height
      || desc.texture.samples != 1 || desc.texture.levels != 1 || desc.texture.depth_or_layers != 1
      || desc.texture.format != reshade::api::format::r11g11b10_float) return true;
  commands->copy_resource({reinterpret_cast<uintptr_t>(motion_source.Get())}, preview_motion.Resource());
  motion_source.Reset();
  if (!motion::ready.load() || motion::failed.load() || object_draws == 0) return true;
  renodx::utils::dlss::temporal::FrameState temporal = {
      .frame_index = preview_frame,
      .render_width = width,
      .render_height = height,
      .motion_vector_scale = {-static_cast<float>(width), -static_cast<float>(height)},
      .depth_inverted = true,
      .camera_motion_included = true,
  };
  const auto load_matrix = [](const float* source) {
    DirectX::XMFLOAT4X4 matrix;
    std::memcpy(&matrix, source, sizeof(matrix));
    return DirectX::XMLoadFloat4x4(&matrix);
  };
  const auto store_matrix = [](DirectX::FXMMATRIX matrix, std::array<float, 16>* output) {
    DirectX::XMFLOAT4X4 stored;
    DirectX::XMStoreFloat4x4(&stored, matrix);
    std::memcpy(output->data(), &stored, sizeof(stored));
  };
  std::array<float, 16> current_vp;
  std::copy_n(motion_camera_constants.data() + 44, current_vp.size(), current_vp.data());
  const auto camera = renodx::utils::unity::CopyMainCameraStateForD3D11ViewProjection(current_vp, width, height);
  if (camera.has_value()) {
    const auto current = load_matrix(current_vp.data());
    const auto previous = load_matrix(motion_camera_constants.data() + 28);
    const auto current_inverse = DirectX::XMMatrixInverse(nullptr, current);
    const auto projection = DirectX::XMMatrixMultiply(load_matrix(camera->camera_to_world.data()), current);
    store_matrix(projection, &temporal.camera_view_to_clip);
    store_matrix(DirectX::XMMatrixInverse(nullptr, projection), &temporal.clip_to_camera_view);
    // Factor out identity before multiplying to avoid cancellation at large world coordinates.
    const auto reprojection = DirectX::XMMatrixIdentity()
                              + DirectX::XMMatrixMultiply(current_inverse, previous - current);
    store_matrix(reprojection, &temporal.clip_to_prev_clip);
    store_matrix(DirectX::XMMatrixInverse(nullptr, reprojection), &temporal.prev_clip_to_clip);
    for (size_t axis = 0u; axis < 3u; ++axis) {
      temporal.camera.right[axis] = camera->camera_to_world[axis];
      temporal.camera.up[axis] = camera->camera_to_world[4 + axis];
      temporal.camera.forward[axis] = -camera->camera_to_world[8 + axis];
      temporal.camera.position[axis] = camera->camera_to_world[12 + axis];
    }
    temporal.camera.position_valid = true;
    temporal.camera.valid = renodx::utils::dlss::temporal::OrthonormalizeCamera(&temporal.camera);
    temporal.camera_near = camera->near_plane;
    temporal.camera_far = camera->far_plane;
    temporal.camera_fov = camera->field_of_view_degrees * (3.14159265358979323846f / 180.f);
    temporal.camera_aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
    temporal.orthographic_projection = camera->orthographic;
    temporal.projection_valid = std::isfinite(temporal.camera_near) && std::isfinite(temporal.camera_far)
                                && temporal.camera_near > 0.f && temporal.camera_far > temporal.camera_near;
    temporal.camera_matrices_valid = temporal.camera.valid;
    // U * inverse(J*U) = inverse(J), using actual bound GPU matrices.
    for (size_t row = 0u; row < 2u; ++row) {
      double translation = 0.;
      for (size_t column = 0u; column < 4u; ++column) {
        translation += static_cast<double>(motion_camera_constants[44 + column * 4 + row])
                       * motion_camera_constants[12 + column];
      }
      temporal.jitter_offset[row] = static_cast<float>(translation
                                                       * (row == 0u ? -0.5 * width : 0.5 * height));
    }
  }
  if (!temporal.projection_valid || !temporal.camera_matrices_valid
      || !std::ranges::all_of(temporal.jitter_offset, [](float value) { return std::isfinite(value) && std::abs(value) <= 1.f; })) return true;
  if (dlaa.IsRequested() && reinterpret_cast<ID3D11DeviceContext*>(commands->get_native())->GetType() == D3D11_DEVICE_CONTEXT_IMMEDIATE) {
    auto* scene = reinterpret_cast<ID3D11Texture2D*>(resource.handle);
    D3D11_TEXTURE2D_DESC scene_desc;
    scene->GetDesc(&scene_desc);
    dlaa.TryEvaluate(commands, scene, scene_desc, preview_depth.Resource(), preview_motion.Resource(), temporal, PROJECT_ID, ENGINE_VERSION);
  }
  if (fg_startup_proxy && frame_generation.IsRequested()) {
    fg_inputs = {
        .depth = preview_depth.View(),
        .motion = preview_motion.View(),
        .temporal = temporal,
        .conversion = renodx::mods::streamline::MakeHudlessConstants(shader_injection, {
                                                                                           .source_encoding = renodx::mods::streamline::ENCODING_NONE,
                                                                                           .swap_chain_gamma_correction = shader_injection.gamma_correction,
                                                                                       }),
        // The FG conversion submits normalized UV deltas with Streamline scale (1, 1).
        .motion_scale = {-1.f, 1.f},
        .reflect_y = true,
        .reflect_color_y = false,
    };
  }
  return true;
}

void OnToneMapDrawn(reshade::api::command_list* commands) {
  if (fg_startup_proxy && frame_generation.IsRequested() && fg_inputs.temporal.frame_index == preview_frame) {
    fg_capture::CaptureScene(commands, preview_frame);
  }
}

renodx::mods::shader::CustomShaders custom_shaders = {
    CustomShaderEntry(0x08CFBDB7),  // Scene composite / tone map
    {0xCDA22896, {.crc32 = 0xCDA22896, .code = __0xCDA22896, .on_drawn = OnToneMapDrawn}},
    {0x56047C94, {.crc32 = 0x56047C94, .on_draw = OnCameraMotionPreview, .on_drawn = OnCameraMotionDrawn}},
    // Only the local bundle's marked character pass, never the generic URP object pass.
    {0xB48BECF3, {.crc32 = 0xB48BECF3, .on_drawn = OnObjectMotionDrawn}},
    // Wait for the game's CustomLitCharacter, not the replacement material.
    {0x51ECA429, {.crc32 = 0x51ECA429, .on_draw = [](reshade::api::command_list*) {
                    motion::character_draw_seen.store(true, std::memory_order_relaxed);
                    return true;
                  }}},
    {0x21C5C41E, {.crc32 = 0x21C5C41E, .on_draw = OnBeforeBloom}},
    {0x20133A8B, {.crc32 = 0x20133A8B, .code = __0x20133A8B, .on_replace = (renodx::mods::shader::invoked_custom_swapchain_shader = &renodx::utils::swapchain::HasBackBufferRenderTarget), .on_draw = [](reshade::api::command_list* commands) {
                    renodx::mods::dlss::unity_frame_capture::BeforeCopy(commands, preview_frame);
                    return true;
                  },
                  .on_drawn = renodx::mods::dlss::unity_frame_capture::AfterCopy}},  // Final blit
};

bool IsTest35Enabled() { return shader_injection.tone_map_type == RENODX_TONE_MAP_TYPE_PSYCHOV35; }

settings_api::Setting tone_mapper{
    // A new key prevents old selector indices from becoming different mappers.
    .key = "HelloKittyToneMapper",
    .binding = &shader_injection.tone_map_type,
    .value_type = settings_api::SettingValueType::INTEGER,
    .default_value = 0.f,
    .label = "Tone Mapper",
    .section = "Grading",
    .labels = {"Vanilla", "PsychoV-35"},
    .parse = [](float value) {
      return value == 1.f ? RENODX_TONE_MAP_TYPE_PSYCHOV35 : RENODX_TONE_MAP_TYPE_VANILLA;
    },
};

settings_api::Setting gamma_correction{
    .key = "GammaCorrection",
    .binding = &shader_injection.gamma_correction,
    .value_type = settings_api::SettingValueType::INTEGER,
    .default_value = 1.f,
    .label = "SDR EOTF Emulation",
    .section = "Output",
    .labels = {"None", "2.2", "BT.1886"},
};

settings_api::Setting exposure{
    .key = "ColorGradeExposure",
    .binding = &shader_injection.tone_map_exposure,
    .default_value = 1.f,
    .label = "Exposure",
    .section = "Grading",
    .min = 0.f,
    .max = 2.f,
    .format = "%.2f",
    .is_enabled = &IsTest35Enabled,
};

settings_api::Settings settings = [] {
  settings_api::Settings controls = {
      &output::mode,
      output::peak.get(),
      output::game.get(),
      output::ui.get(),
      &gamma_correction,
      &tone_mapper,
      &exposure,
  };
  const auto add_slider = [&](const char* key, const char* label, float* binding, float scale) {
    controls.push_back(new settings_api::Setting{
        .key = key,
        .binding = binding,
        .default_value = 1.f / scale,
        .label = label,
        .section = "Grading",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = &IsTest35Enabled,
        .parse = [scale](float value) { return value * scale; },
    });
  };
  add_slider("ColorGradeHighlights", "Highlights", &shader_injection.tone_map_highlights, 0.02f);
  add_slider("ColorGradeShadows", "Shadows", &shader_injection.tone_map_shadows, 0.02f);
  add_slider("ColorGradeContrast", "Contrast", &shader_injection.tone_map_contrast, 0.02f);
  add_slider("ColorGradeSaturation", "Saturation", &shader_injection.tone_map_saturation, 0.02f);
  add_slider("ColorGradeConeResponse", "Cone Response", &shader_injection.custom_cone_response, 0.02f);
  add_slider("ColorGradeLUTStrength", "LUT Strength", &shader_injection.custom_lut_strength, 0.01f);
  add_slider("ColorGradeLUTScaling", "LUT Scaling", &shader_injection.custom_lut_scaling, 0.01f);
  return controls;
}();

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"DlaaEnabled", 0.f},
      {"DlssFrameGeneration", 0.f},
      {"HelloKittyToneMapper", 0.f},
      {"ToneMapPeakNits", 203.f},
      {"ToneMapGameNits", 203.f},
      {"ToneMapUINits", 203.f},
      {"GammaCorrection", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeHighlights", 50.f},
      {"ColorGradeShadows", 50.f},
      {"ColorGradeContrast", 50.f},
      {"ColorGradeSaturation", 50.f},
      {"ColorGradeConeResponse", 50.f},
      {"ColorGradeLUTStrength", 100.f},
      {"ColorGradeLUTScaling", 100.f},
  });
}
}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Hello Kitty Island Adventure";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  namespace shader = renodx::mods::shader;
  namespace swapchain = renodx::mods::swapchain;

  if (reason == DLL_PROCESS_ATTACH) {
    if (!reshade::register_addon(module)) return FALSE;

    shader::force_pipeline_cloning = true;
    shader::expected_constant_buffer_index = 13;
    shader::allow_multiple_push_constants = true;

    swapchain::SetUseHDR10(true);
    swapchain::prevent_full_screen = true;
    swapchain::force_borderless = true;
    swapchain::use_resource_cloning = true;
    swapchain::use_auto_upgrade = true;
    swapchain::expected_constant_buffer_index = 13;
    for (const auto old_format : {reshade::api::format::r8g8b8a8_typeless, reshade::api::format::r8g8b8a8_unorm}) {
      swapchain::swap_chain_upgrade_targets.push_back({
          .old_format = old_format,
          .new_format = reshade::api::format::r16g16b16a16_float,
          .use_resource_view_cloning = true,
          .usage_include = reshade::api::resource_usage::render_target,
      });
    }

    output::mode.is_global = false;
    output::mode.can_reset = false;
    auto dlaa_controls = dlaa.CreateSettings(renodx::utils::unity::SetMainCameraJitterEnabled);
    settings.insert(settings.end(), dlaa_controls.begin(), dlaa_controls.end());
    auto fg_controls = renodx::mods::dlss::CreateFrameGenerationSettings(&frame_generation, true);
    fg_controls.back()->on_draw = [draw_status = fg_controls.back()->on_draw]() {
      if (frame_generation.IsRequested() && !fg_startup_proxy) {
        ImGui::TextUnformatted("Frame Generation: Restart required");
        return false;
      }
      return draw_status();
    };
    settings.insert(settings.end(), fg_controls.begin(), fg_controls.end());
    settings_api::Use(reason, &settings, &OnPresetOff);
    fg_startup_proxy = frame_generation.IsRequested();
    shader_injection.output_proxy = fg_startup_proxy ? 1.f : 0.f;
    if (fg_startup_proxy) {
      renodx::mods::streamline::ConfigureFeatures({.source_api = D3D11, .frame_generation = true});
      swapchain::swapchain_proxy_compatibility_mode = false;
      swapchain::swap_chain_proxy_shaders = {{reshade::api::device_api::d3d12,
                                              {.vertex_shader = __streamline_fullscreen_triangle_vertex_shader, .pixel_shader = __swap_chain_proxy_pixel_shader}}};
    }
    reshade::register_event<reshade::addon_event::init_swapchain>(OnInitGameWindow);
    reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroyGameWindow);
    reshade::register_event<reshade::addon_event::present>(OnPresent);
    reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
    output::Use<shader_injection>(reason);
    swapchain::Use(reason, &shader_injection);
    if (fg_startup_proxy) {
      frame_generation.Use(reason, {.project_id = PROJECT_ID, .engine_version = ENGINE_VERSION, .log_label = "Hello Kitty Streamline", .disable_debug_text = true, .load_debug_ui = false}, []() {
        if (motion::failed.load()) return fg::D3D11Capture{.waiting_reason = "Character motion unavailable"};
        const auto frame = fg_inputs.temporal.frame_index;
        if (!frame || preview_depth.FrameIndex() != frame || preview_motion.FrameIndex() != frame || !motion::ready.load()) {
          return fg::D3D11Capture{.waiting_reason = "Waiting for character motion"};
        }
        return fg_capture::CopyCapture(fg_inputs);
      });
      renodx::utils::device_proxy::RegisterBeforeDestroyCallback(ResetReconstruction);
    }
    renodx::utils::dlss::debug::UseTaggedResources(reason);
    fg_capture::Use(reason);
    shader::Use(reason, custom_shaders, &shader_injection);
  } else if (reason == DLL_PROCESS_DETACH) {
    shader::Use(reason, custom_shaders, &shader_injection);
    motion::requested.store(false);
    if (fg_startup_proxy) renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(ResetReconstruction);
    ResetReconstruction();
    if (fg_startup_proxy) frame_generation.Use(reason);
    fg_capture::Use(reason);
    renodx::utils::dlss::debug::UseTaggedResources(reason);
    reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitGameWindow);
    reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroyGameWindow);
    reshade::unregister_event<reshade::addon_event::present>(OnPresent);
    reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
    if (game_window) renodx::utils::windowing::UnhookSwapchainWindowProc(game_window);
    swapchain::Use(reason, &shader_injection);
    output::Use<shader_injection>(reason);
    settings_api::Use(reason, &settings, &OnPresetOff);
    reshade::unregister_addon(module);
  }
  return TRUE;
}

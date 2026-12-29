#define ImTextureID ImU64

#include <d3d11.h>
#include <DirectXMath.h>

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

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
#include "./shared.h"

namespace {
namespace output = renodx::templates::hdr10_output;
namespace shader = renodx::mods::shader;
namespace swapchain = renodx::mods::swapchain;
namespace settings = renodx::utils::settings;
using reshade::api::format;

HWND game_window = nullptr;
namespace reconstruction = renodx::mods::dlss::reconstruction;
namespace fg_capture = renodx::mods::dlss::unity_frame_capture;
renodx::mods::dlss::frame_generation::D3D11Integration presentation;
reconstruction::UnityDlaa dlaa;
constexpr char PROJECT_ID[] = "927b6813-2e9b-43a1-8c6d-7e2e84e0892f";
constexpr char ENGINE_VERSION[] = "2019.4.11";
bool fg_startup_proxy = false;
bool camera_control_setup_finished = false;

bool IsTemporalRequested() {
  return dlaa.IsRequested() || (fg_startup_proxy && presentation.IsRequested());
}

void ResetReconstruction() {
  dlaa.ResetDevice();
}

bool OnGameWindowMessage(HWND, UINT, WPARAM, LPARAM, LRESULT*, void*) {
  if (camera_control_setup_finished) return false;
  try {
    if (renodx::utils::unity::InstallMainCameraMotionControl(IsTemporalRequested)
        == renodx::utils::unity::CameraControlState::INSTALLED) {
      camera_control_setup_finished = true;
      reshade::log::message(reshade::log::level::info, "Overcooked: main-camera motion control installed.");
    }
  } catch (const std::exception& error) {
    camera_control_setup_finished = true;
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

namespace temporal_debug = renodx::utils::dlss::debug;
renodx::utils::dlss::capture::D3D11Texture temporal_color, temporal_depth, temporal_motion;
renodx::utils::dlss::capture::D3D11PixelConstants temporal_constants;
std::array<float, 16> camera_view_projection{};
std::array<float, 16> raster_view_projection{};
uint64_t raster_matrix_frame = 0;
uint64_t camera_matrix_frame = 0;
uint64_t corrected_motion_frame = 0;
renodx::utils::dlss::temporal::FrameState frame_inputs;
renodx::mods::streamline::Constants frame_conversion = {};
std::array<float, 16> previous_view_projection{};
uint64_t temporal_frame = 1;

Microsoft::WRL::ComPtr<ID3D11Resource> live_motion_source;

void CaptureMotion(reshade::api::command_list* cmd) {
  if (temporal_depth.FrameIndex() != temporal_frame || temporal_motion.FrameIndex() == temporal_frame) return;
  try {
    if (!temporal_motion.CaptureRenderTarget(cmd, 0, temporal_frame)) return;
    auto* context = reinterpret_cast<ID3D11DeviceContext*>(cmd->get_native());
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> view;
    context->OMGetRenderTargets(1, view.GetAddressOf(), nullptr);
    live_motion_source.Reset();
    if (view) view->GetResource(live_motion_source.GetAddressOf());
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
}

ShaderInjectData shader_injection{.diffuse_white_nits = 203.f, .peak_white_nits = 1000.f, .graphics_white_nits = 203.f};

void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain* chain,
               const reshade::api::rect*, const reshade::api::rect*, uint32_t,
               const reshade::api::rect*) {
  if (!temporal_depth.OwnsDevice(queue->get_device())
      || (fg_startup_proxy && !renodx::utils::device_proxy::IsSelectedHostSwapchain(chain))) return;
  fg_capture::Publish(temporal_frame);
  renodx::utils::unity::SetMainCameraJitterEnabled(dlaa.HasOutput(temporal_frame));
  dlaa.PublishDiagnostics(queue->get_device(), temporal_frame, temporal_depth, temporal_motion, presentation, &temporal_color);
  live_motion_source.Reset();
  ++temporal_frame;
}

void OnDestroyTemporalDevice(reshade::api::device* device) {
  if (!temporal_depth.OwnsDevice(device)) return;
  temporal_color.Reset();
  live_motion_source.Reset();
  temporal_constants.Reset();
  camera_matrix_frame = 0;
  corrected_motion_frame = 0;
  renodx::utils::unity::SetMainCameraJitterEnabled(false);
  raster_matrix_frame = 0;
  frame_inputs = {};
  previous_view_projection = {};
  ResetReconstruction();
  temporal_motion.Reset();
  temporal_depth.Reset();
}

shader::CustomShaders custom_shaders;
settings::Settings controls = {
    &output::mode,
    output::peak.get(),
    output::game.get(),
    output::ui.get(),
};

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Overcooked! All You Can Eat";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  switch (reason) {
    case DLL_PROCESS_ATTACH: {
      if (!reshade::register_addon(module)) return FALSE;
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitGameWindow);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroyGameWindow);
      custom_shaders = {
          {0x3806037E, {.crc32 = 0x3806037E, .code = __0x3806037E}},
      };
      shader::expected_constant_buffer_index = 13;
      controls.push_back(new settings::Setting{
          .key = "GammaCorrection",
          .binding = &shader_injection.gamma_correction,
          .value_type = settings::SettingValueType::INTEGER,
          .default_value = 1.f,
          .label = "SDR EOTF Emulation",
          .section = "Output",
          .labels = {"Off", "2.2", "BT.1886"},
          .is_enabled = output::IsHdrEnabled,
      });
      controls.push_back(new settings::Setting{
          .key = "ToneMapper",
          .binding = &shader_injection.tone_map_type,
          .value_type = settings::SettingValueType::INTEGER,
          .default_value = 1.f,
          .label = "Tone Mapper",
          .section = "Grading",
          .labels = {"Vanilla", "PsychoV 35", "Neutwo"},
          .parse = [](float value) {
            if (value == 1.f) return 4.f;
            if (value == 2.f) return 3.f;
            return 0.f;
          },
      });
      controls.push_back(new settings::Setting{
          .key = "ColorGradeExposure",
          .binding = &shader_injection.tone_map_exposure,
          .default_value = 1.f,
          .label = "Exposure",
          .section = "Grading",
          .max = 2.f,
          .format = "%.2f",
      });
      for (const auto& [key, label, binding] : std::array{
               std::tuple{"ColorGradeHighlights", "Highlights", &shader_injection.tone_map_highlights},
               std::tuple{"ColorGradeShadows", "Shadows", &shader_injection.tone_map_shadows},
               std::tuple{"ColorGradeContrast", "Contrast", &shader_injection.tone_map_contrast},
               std::tuple{"ColorGradeSaturation", "Saturation", &shader_injection.tone_map_saturation},
           }) {
        controls.push_back(new settings::Setting{
            .key = key,
            .binding = binding,
            .default_value = 50.f,
            .label = label,
            .section = "Grading",
            .max = 100.f,
            .parse = [](float value) { return value * 0.02f; },
        });
      }
      controls.push_back(new settings::Setting{
          .key = "ColorGradeConeContrast",
          .binding = &shader_injection.psychov_cone_response,
          .default_value = 50.f,
          .label = "Cone Response",
          .section = "Grading",
          .max = 100.f,
          .parse = [](float value) { return value * 0.02f; },
          .is_visible = []() { return shader_injection.tone_map_type == 4.f; },
      });
      controls.push_back(new settings::Setting{
          .key = "PsychoVGamutCompression",
          .binding = &shader_injection.psychov_gamut_compression,
          .default_value = 1.f,
          .label = "Gamut Compression",
          .section = "Grading",
          .max = 1.f,
          .format = "%.2f",
          .is_visible = []() { return shader_injection.tone_map_type == 4.f; },
      });
      controls.push_back(new settings::Setting{
          .key = "PsychoVCompression",
          .binding = &shader_injection.psychov_compression,
          .default_value = 1.f,
          .label = "Compression",
          .section = "Grading",
          .max = 2.f,
          .format = "%.2f",
          .is_visible = []() { return shader_injection.tone_map_type == 4.f; },
      });
      controls.push_back(new settings::Setting{
          .key = "ColorGradeLUTStrength",
          .binding = &shader_injection.lut_strength,
          .default_value = 100.f,
          .label = "LUT Strength",
          .section = "Grading",
          .max = 100.f,
          .parse = [](float value) { return value * 0.01f; },
      });
      controls.push_back(new settings::Setting{
          .key = "ColorGradeLUTScaling",
          .binding = &shader_injection.lut_scaling,
          .label = "LUT Scaling",
          .section = "Grading",
          .max = 100.f,
          .parse = [](float value) { return value * 0.01f; },
      });
      controls.push_back(new settings::Setting{
          .key = "ColorGradeLUTSampling",
          .binding = &shader_injection.lut_sampling,
          .value_type = settings::SettingValueType::INTEGER,
          .default_value = 0.f,
          .label = "LUT Sampling",
          .section = "Grading",
          .labels = {"Trilinear", "Tetrahedral"},
      });
      controls.push_back(new settings::Setting{
          .key = "FxHueClip",
          .binding = &shader_injection.hue_clip,
          .label = "Hue Clip Emulation",
          .section = "Effects",
          .max = 100.f,
          .is_enabled = []() { return shader_injection.tone_map_type == 4.f; },
          .parse = [](float value) { return value * 0.01f; },
      });
      auto dlaa_controls = dlaa.CreateSettings(renodx::utils::unity::SetMainCameraJitterEnabled);
      controls.insert(controls.end(), dlaa_controls.begin(), dlaa_controls.end());
      auto fg_controls = renodx::mods::dlss::CreateFrameGenerationSettings(&presentation, true);
      fg_controls.back()->on_draw = [draw_status = fg_controls.back()->on_draw]() {
        if (presentation.IsRequested() && !fg_startup_proxy) {
          ImGui::TextUnformatted("Frame Generation: Restart required");
          return false;
        }
        return draw_status();
      };
      controls.insert(controls.end(), fg_controls.begin(), fg_controls.end());
      controls.push_back(new settings::Setting{
          .value_type = settings::SettingValueType::BUTTON,
          .label = "Reset All",
          .section = "Options",
          .on_change = []() { settings::ResetSettings(); },
      });
      output::UseBrightnessKeys();
      settings::Use(reason, &controls, []() {
        settings::UpdateSetting("ToneMapper", 0.f);
        settings::UpdateSetting("GameBrightness", 203.f);
        settings::UpdateSetting("UiBrightness", 203.f);
        settings::UpdateSetting("PeakBrightness", 203.f);
        settings::UpdateSetting("DlaaEnabled", 0.f);
        settings::UpdateSetting("DlssFrameGeneration", 0.f); }, []() { shader_injection.preset_off = settings::IsPresetOff() ? 1.f : 0.f; });
      fg_startup_proxy = presentation.IsRequested();
      custom_shaders.emplace(0x8BCBB918, shader::CustomShader{
                                             .crc32 = 0x8BCBB918,
                                             .code = __0x8BCBB918,
                                             .on_replace = [](reshade::api::command_list*) { return corrected_motion_frame == temporal_frame; },
                                             .on_draw = [](reshade::api::command_list* cmd) {
            corrected_motion_frame = 0;
            try {
              if (!temporal_depth.CaptureShaderResource(cmd, reshade::api::shader_stage::pixel, 0, temporal_frame)
                  || !temporal_constants.Copy(cmd, 0, 8, camera_view_projection)) return true;
              camera_matrix_frame = temporal_frame;
              const auto camera = renodx::utils::unity::CopyMainCameraStateForD3D11ViewProjection(
                  camera_view_projection, temporal_depth.Width(), temporal_depth.Height());
              if (!camera || camera->builtin_jitter_ndc == std::array<float, 2>{}) return true;
              DirectX::XMFLOAT4X4 vp;
              std::memcpy(&vp, camera_view_projection.data(), sizeof(vp));
              DirectX::XMFLOAT4X4 inverse_vp;
              DirectX::XMStoreFloat4x4(&inverse_vp, DirectX::XMMatrixInverse(nullptr, DirectX::XMLoadFloat4x4(&vp)));
              std::memcpy(shader_injection.current_clip_to_world, &inverse_vp, sizeof(inverse_vp));
              if (!std::ranges::all_of(shader_injection.current_clip_to_world, [](float value) { return std::isfinite(value); })) return true;
              shader_injection.motion_jitter_ndc[0] = camera->builtin_jitter_ndc[0];
              shader_injection.motion_jitter_ndc[1] = -camera->builtin_jitter_ndc[1];
              corrected_motion_frame = temporal_frame;
            } catch (const std::exception& error) {
              reshade::log::message(reshade::log::level::error, error.what());
            }
            return true; },
                                             .on_drawn = CaptureMotion,
                                         });
      custom_shaders.emplace(0x67F6DD7A, shader::CustomShader{
                                             .crc32 = 0x67F6DD7A,
                                             .on_draw = [](reshade::api::command_list* cmd) {
                                               if (raster_matrix_frame != temporal_frame
                                                   && temporal_constants.Copy(cmd, 2, 68, raster_view_projection, reshade::api::shader_stage::vertex)) {
                                                 raster_matrix_frame = temporal_frame;
                                               }
                                               return true;
                                             },
                                         });
      const auto capture_scene = [](reshade::api::command_list* cmd, uint32_t slot) {
        if (temporal_motion.FrameIndex() != temporal_frame || temporal_color.FrameIndex() == temporal_frame) return true;
        try {
          const auto source = renodx::utils::state::GetBoundResourceView(
              cmd, reshade::api::shader_stage::pixel, reshade::api::descriptor_type::shader_resource_view, slot, 0);
          if (source.handle == 0) return true;
          auto* device = cmd->get_device();
          const auto resource = device->get_resource_from_view(source);
          if (resource.handle == 0) return true;
          const auto desc = device->get_resource_desc(resource);
          if (desc.type != reshade::api::resource_type::texture_2d || desc.texture.width != temporal_motion.Width()
              || desc.texture.height != temporal_motion.Height()) return true;
          if (!live_motion_source || !temporal_color.CaptureShaderResource(cmd, reshade::api::shader_stage::pixel, slot, temporal_frame)) return true;
          // Refresh the retained copy once after all object-motion draws, not once per object.
          cmd->copy_resource({reinterpret_cast<uintptr_t>(live_motion_source.Get())}, temporal_motion.Resource());
          live_motion_source.Reset();
          if (temporal_depth.Width() == desc.texture.width && temporal_depth.Height() == desc.texture.height
              && camera_matrix_frame == temporal_frame && desc.texture.format == format::r16g16b16a16_float) {
            const auto camera = renodx::utils::unity::CopyMainCameraStateForD3D11ViewProjection(
                camera_view_projection, desc.texture.width, desc.texture.height);
            if (!camera.has_value() || raster_matrix_frame != temporal_frame) return true;
            size_t pivot = 0;
            for (size_t row = 1; row < 4; ++row) {
              if (std::abs(camera_view_projection[row * 4 + 3]) > std::abs(camera_view_projection[pivot + 3])) pivot = row * 4;
            }
            const float clip_w = camera_view_projection[pivot + 3];
            if (!std::isfinite(clip_w) || std::abs(clip_w) < 0.00001f) return true;
            // A perspective NDC translation changes clip X/Y by the offset times clip W.
            const float jitter_x = (raster_view_projection[pivot] - camera_view_projection[pivot]) / clip_w;
            const float jitter_y = (raster_view_projection[pivot + 1] - camera_view_projection[pivot + 1]) / clip_w;
            const bool corrected = corrected_motion_frame == temporal_frame;
            if (std::abs(jitter_x - (corrected ? shader_injection.motion_jitter_ndc[0] : 0.f)) * static_cast<float>(desc.texture.width) > 0.1f
                || std::abs(jitter_y - (corrected ? shader_injection.motion_jitter_ndc[1] : 0.f)) * static_cast<float>(desc.texture.height) > 0.1f) return true;
            for (size_t index = 0; index < camera_view_projection.size(); ++index) {
              const size_t axis = index % 4;
              const float expected = camera_view_projection[index]
                                     + (axis < 2 ? (axis == 0 ? jitter_x : jitter_y) * camera_view_projection[index - axis + 3] : 0.f);
              if (!std::isfinite(expected) || !std::isfinite(raster_view_projection[index])
                  || std::abs(expected - raster_view_projection[index]) > 0.00001f + 0.000001f * std::abs(expected)) return true;
            }
            const bool reset = frame_inputs.frame_index + 1 != temporal_frame || frame_inputs.frame_index == 0;
            const auto load_matrix = [](const auto& values) {
              DirectX::XMFLOAT4X4 matrix;
              std::memcpy(&matrix, values.data(), sizeof(matrix));
              return DirectX::XMLoadFloat4x4(&matrix);
            };
            const auto store_matrix = [](auto matrix, auto* values) {
              DirectX::XMFLOAT4X4 data;
              DirectX::XMStoreFloat4x4(&data, matrix);
              std::memcpy(values->data(), &data, sizeof(data));
            };
            const auto vp = load_matrix(camera_view_projection);
            const auto projection = DirectX::XMMatrixMultiply(load_matrix(camera->camera_to_world), vp);
            const auto clip_to_previous = DirectX::XMMatrixMultiply(
                DirectX::XMMatrixInverse(nullptr, vp), load_matrix(reset ? camera_view_projection : previous_view_projection));
            frame_inputs = {.frame_index = temporal_frame, .render_width = desc.texture.width, .render_height = desc.texture.height, .jitter_offset = {jitter_x * static_cast<float>(desc.texture.width) * 0.5f, jitter_y * static_cast<float>(desc.texture.height) * -0.5f}, .motion_vector_scale = {-static_cast<float>(desc.texture.width), -static_cast<float>(desc.texture.height)}, .depth_inverted = true, .camera_motion_included = true, .reset = reset, .orthographic_projection = camera->orthographic};
            store_matrix(projection, &frame_inputs.camera_view_to_clip);
            store_matrix(DirectX::XMMatrixInverse(nullptr, projection), &frame_inputs.clip_to_camera_view);
            store_matrix(clip_to_previous, &frame_inputs.clip_to_prev_clip);
            store_matrix(DirectX::XMMatrixInverse(nullptr, clip_to_previous), &frame_inputs.prev_clip_to_clip);
            const auto& world = camera->camera_to_world;
            frame_inputs.camera = {.right = {world[0], world[1], world[2]}, .up = {world[4], world[5], world[6]}, .forward = {-world[8], -world[9], -world[10]}, .position = {world[12], world[13], world[14]}, .position_valid = true};
            frame_inputs.camera_near = camera->near_plane;
            frame_inputs.camera_far = camera->far_plane;
            frame_inputs.camera_fov = camera->field_of_view_degrees * (DirectX::XM_PI / 180.f);
            frame_inputs.camera_aspect_ratio = static_cast<float>(desc.texture.width) / static_cast<float>(desc.texture.height);
            frame_inputs.camera_matrices_valid = renodx::utils::dlss::temporal::OrthonormalizeCamera(&frame_inputs.camera);
            frame_inputs.projection_valid = std::ranges::all_of(frame_inputs.clip_to_camera_view, [](float value) { return std::isfinite(value); })
                                            && std::ranges::all_of(frame_inputs.prev_clip_to_clip, [](float value) { return std::isfinite(value); });
            previous_view_projection = camera_view_projection;
            if (dlaa.IsRequested()) {
              auto* context = reinterpret_cast<ID3D11DeviceContext*>(cmd->get_native());
              if (context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return true;
              auto* scene = reinterpret_cast<ID3D11Texture2D*>(resource.handle);
              D3D11_TEXTURE2D_DESC scene_desc;
              scene->GetDesc(&scene_desc);
              if (scene_desc.MipLevels == 1 && scene_desc.ArraySize == 1 && scene_desc.SampleDesc.Count == 1) {
                dlaa.TryEvaluate(cmd, scene, scene_desc, temporal_depth.Resource(), temporal_motion.Resource(),
                                 frame_inputs, PROJECT_ID, ENGINE_VERSION);
              }
            }
          }
        } catch (const std::exception& error) {
          reshade::log::message(reshade::log::level::error, error.what());
        }
        return true;
      };
      // Kitchens without tilt shift still feed the scene to Uber at t1; t0 is a scalar.
      custom_shaders.emplace(0x200666E0, shader::CustomShader{
                                             .crc32 = 0x200666E0,
                                             .on_draw = [capture_scene](reshade::api::command_list* cmd) { return capture_scene(cmd, 0u); },
                                         });
      custom_shaders.at(0x3806037E).on_draw = [capture_scene](reshade::api::command_list* cmd) { return capture_scene(cmd, 1u); };
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyTemporalDevice);
      // Include GrabPass destinations so Unity can copy directly between matching formats.
      swapchain::resource_upgrade_infos.push_back({
          .old_format = format::r8g8b8a8_typeless,
          .new_format = format::r16g16b16a16_float,
          .usage_include = reshade::api::resource_usage::render_target | reshade::api::resource_usage::shader_resource,
      });
      swapchain::SetUseHDR10();
      swapchain::use_resource_cloning = true;
      swapchain::expected_constant_buffer_index = 13;
      if (fg_startup_proxy) {
        renodx::mods::streamline::ConfigureFeatures({.source_api = reshade::api::device_api::d3d11, .frame_generation = true});
        swapchain::swapchain_proxy_compatibility_mode = false;
        swapchain::swap_chain_proxy_shaders = {
            {reshade::api::device_api::d3d11, {.vertex_shader = __swap_chain_proxy_vertex_shader_dx11, .pixel_shader = __swap_chain_proxy_pixel_shader_dx11}},
            {reshade::api::device_api::d3d12, {.vertex_shader = __swap_chain_proxy_vertex_shader_dx12, .pixel_shader = __swap_chain_proxy_pixel_shader_dx12}},
        };
      } else {
        swapchain::swap_chain_proxy_vertex_shader = __swap_chain_proxy_vertex_shader_dx11;
        swapchain::swap_chain_proxy_pixel_shader = __swap_chain_proxy_pixel_shader_dx11;
      }
      output::Use<shader_injection>(reason);
      custom_shaders.emplace(0x404AE97C, shader::CustomShader{
                                             .crc32 = 0x404AE97C,
                                             .code = __0x404AE97C,
                                             .on_replace = [](reshade::api::command_list*) { return dlaa.HasOutput(temporal_frame); },
                                             .on_drawn = [](reshade::api::command_list* cmd) {
            if (!fg_startup_proxy || !presentation.IsRequested() || frame_inputs.frame_index != temporal_frame
                || !frame_inputs.projection_valid || !frame_inputs.camera_matrices_valid) return;
            fg_capture::CaptureScene(cmd, temporal_frame);
            frame_conversion = renodx::mods::streamline::MakeHudlessConstants(shader_injection, {
                .source_encoding = renodx::mods::streamline::ENCODING_SRGB,
                .swap_chain_gamma_correction = OVERCOOKED_OUTPUT_GAMMA(shader_injection),
            }); },
                                         });
      swapchain::Use(reason, &shader_injection);
      if (fg_startup_proxy) {
        presentation.Use(reason, {
                                     .project_id = PROJECT_ID,
                                     .engine_version = ENGINE_VERSION,
                                     .log_label = "Overcooked Streamline",
                                     .disable_debug_text = true,
                                     .load_debug_ui = false,
                                 },
                         []() {
                           // The proxy can request inputs on either side of the present callback.
                           const auto frame = frame_inputs.frame_index;
                           if (frame == 0 || temporal_depth.FrameIndex() != frame || temporal_motion.FrameIndex() != frame) {
                             return renodx::mods::dlss::frame_generation::D3D11Capture{};
                           }
                           return fg_capture::CopyCapture({
                               .depth = temporal_depth.View(),
                               .motion = temporal_motion.View(),
                               .temporal = frame_inputs,
                               .conversion = frame_conversion,
                               .motion_scale = {-1.f, 1.f},
                               .reflect_y = true,
                               // Overcooked renders UI directly into the final scene source; its color and coverage are already upright.
                               .reflect_color_y = false,
                           });
                         });
        renodx::utils::device_proxy::RegisterBeforeDestroyCallback(ResetReconstruction);
      }
      temporal_debug::UseTaggedResources(reason);
      fg_capture::Use(reason);
      shader::Use(reason, custom_shaders, &shader_injection);
      break;
    }
    case DLL_PROCESS_DETACH:
      if (!custom_shaders.empty()) {
        reshade::unregister_event<reshade::addon_event::present>(OnPresent);
        reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyTemporalDevice);
        if (fg_startup_proxy) renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(ResetReconstruction);
        ResetReconstruction();
        if (fg_startup_proxy) presentation.Use(reason);
        fg_capture::Use(reason);
        temporal_debug::UseTaggedResources(reason);
        shader::Use(reason, custom_shaders, &shader_injection);
        output::Use<shader_injection>(reason);
        swapchain::Use(reason, &shader_injection);
        reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitGameWindow);
        reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroyGameWindow);
        if (game_window != nullptr) renodx::utils::windowing::UnhookSwapchainWindowProc(game_window);
      }
      settings::Use(reason, &controls);
      reshade::unregister_addon(module);
      break;
  }
  return TRUE;
}

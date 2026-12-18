#define ImTextureID ImU64

#include <DirectXMath.h>

#include <array>
#include <tuple>

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../mods/dlss/frame_generation_d3d11.hpp"
#include "../../mods/dlss/unity_dlaa.hpp"
#include "../../mods/dlss/unity_frame_capture.hpp"
#include "../../mods/dlss_settings.hpp"
#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../templates/hdr10_output.hpp"
#include "../../utils/dlss/capture.hpp"
#include "../../utils/dlss/debug.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/state.hpp"
#include "./mono_camera.hpp"
#include "./shared.h"

namespace {
namespace output = renodx::templates::hdr10_output;
namespace settings = renodx::utils::settings;
namespace shader = renodx::mods::shader;
namespace swapchain = renodx::mods::swapchain;
namespace reconstruction = renodx::mods::dlss::reconstruction;
namespace mono_camera = totallyreliabledeliveryservice::mono_camera;
namespace temporal_debug = renodx::utils::dlss::debug;
namespace fg_capture = renodx::mods::dlss::unity_frame_capture;
namespace streamline = renodx::mods::streamline;

constexpr uint32_t SCENE_BLIT = 0x49E25D6C;
constexpr uint32_t CAMERA_MOTION = 0x8BCBB918;
constexpr uint32_t OBJECT_MOTION_VERTEX = 0xFB022757;
constexpr uint32_t PRISM_COMPOSITE = 0x1367C2D3;
constexpr auto D3D11 = reshade::api::device_api::d3d11;
constexpr auto PROJECT_ID = "8c6549cf-c99a-4f42-86a8-284211e87b45";
constexpr auto UNITY_VERSION = "2022.3.62f2";
renodx::mods::dlss::frame_generation::D3D11Integration frame_generation;
reconstruction::UnityDlaa dlaa;
bool fg_startup_proxy = false;

void ResetReconstruction() {
  dlaa.ResetDevice();
  mono_camera::RequestJitter(false);
}
renodx::utils::dlss::capture::D3D11Texture scene_depth, scene_motion;
renodx::utils::dlss::capture::D3D11PixelConstants constants;
Microsoft::WRL::ComPtr<ID3D11Resource> live_motion;
Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> replaced_motion_depth;
reshade::api::resource prism_depth_source = {};
std::array<float, 16> camera_vp, raster_vp, previous_vp;
uint64_t temporal_frame = 1;
uint64_t camera_frame = 0;
uint64_t raster_frame = 0;
bool correct_camera_motion = false;
renodx::utils::dlss::temporal::FrameState frame_inputs;
streamline::Constants frame_conversion = {};

ShaderInjectData shader_injection{};

void OnInitSwapchain(reshade::api::swapchain* chain, bool resize) {
  if (resize || chain->get_device()->get_api() != D3D11) return;
  static bool attempted = false;
  if (attempted) return;
  auto* mono = GetModuleHandleW(L"mono-2.0-bdwgc.dll");
  if (mono == nullptr) return;
  attempted = true;
  try {
    mono_camera::Install(mono);
  } catch (const std::exception& error) {
    reshade::log::message(reshade::log::level::error, error.what());
  }
}

void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain* chain,
               const reshade::api::rect*, const reshade::api::rect*, uint32_t,
               const reshade::api::rect*) {
  auto* device = queue->get_device();
  if (device->get_api() != D3D11 || !scene_depth.OwnsDevice(device)
      || (fg_startup_proxy && !renodx::utils::device_proxy::IsSelectedHostSwapchain(chain))) return;
  fg_capture::Publish(temporal_frame);
  dlaa.PublishDiagnostics(device, temporal_frame, scene_depth, scene_motion, frame_generation);
  mono_camera::RequestJitter(dlaa.HasOutput(temporal_frame));
  live_motion.Reset();
  ++temporal_frame;
}

void OnDestroyDevice(reshade::api::device* device) {
  if (!scene_depth.OwnsDevice(device)) return;
  scene_depth.Reset();
  scene_motion.Reset();
  constants.Reset();
  live_motion.Reset();
  replaced_motion_depth.Reset();
  prism_depth_source = {};
  correct_camera_motion = false;
  shader_injection.motion_jitter_x = shader_injection.motion_jitter_y = 0.f;
  frame_inputs = {};
  camera_frame = raster_frame = 0;
  ResetReconstruction();
}

shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

settings::Settings controls = {
    &output::mode,
    output::peak.get(),
    output::game.get(),
    output::ui.get(),
    new settings::Setting{
        .key = "ToneMapper",
        .binding = &shader_injection.tone_map_type,
        .value_type = settings::SettingValueType::INTEGER,
        .label = "Tone Mapper",
        .section = "Grading",
        .labels = {"Vanilla", "Neutwo", "PsychoV35"},
        .parse = [](float value) {
          if (value == 1.f) return 3.f;
          if (value == 2.f) return 4.f;
          return 0.f;
        },
    },
};
}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for Totally Reliable Delivery Service";

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    if (!reshade::register_addon(module)) return FALSE;
    shader::expected_constant_buffer_index = 13;
    swapchain::expected_constant_buffer_index = 13;
    swapchain::SetUseHDR10();
    swapchain::use_resource_cloning = true;
    swapchain::swapchain_proxy_compatibility_mode = false;
    swapchain::resource_upgrade_infos.push_back({
        .old_format = reshade::api::format::r8g8b8a8_typeless,
        .new_format = reshade::api::format::r16g16b16a16_float,
        .usage_include = reshade::api::resource_usage::render_target,
    });
    swapchain::swap_chain_proxy_shaders = {
        {D3D11, {.vertex_shader = __swap_chain_proxy_vertex_shader_dx11, .pixel_shader = __swap_chain_proxy_pixel_shader_dx11}},
        {reshade::api::device_api::d3d12, {.vertex_shader = __swap_chain_proxy_vertex_shader_dx12, .pixel_shader = __swap_chain_proxy_pixel_shader_dx12}},
    };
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
    auto dlaa_controls = dlaa.CreateSettings(mono_camera::RequestJitter);
    controls.insert(controls.end(), dlaa_controls.begin(), dlaa_controls.end());
    auto fg_controls = renodx::mods::dlss::CreateFrameGenerationSettings(&frame_generation, true);
    fg_controls.back()->on_draw = [draw_status = fg_controls.back()->on_draw]() {
      if (frame_generation.IsRequested() && !fg_startup_proxy) {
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
      settings::UpdateSetting("DlaaEnabled", 0.f);
      settings::UpdateSetting("DlssFrameGeneration", 0.f); }, [] { shader_injection.preset_off = settings::IsPresetOff() ? 1.f : 0.f; });
    fg_startup_proxy = frame_generation.IsRequested();
    if (fg_startup_proxy) streamline::ConfigureFeatures({.source_api = D3D11, .frame_generation = true});
    mono_camera::RequestMotion(true);
    custom_shaders.at(PRISM_COMPOSITE) = shader::CustomShader{
        .crc32 = PRISM_COMPOSITE,
        .code = __0x1367C2D3,
        .on_draw = [](reshade::api::command_list* cmd) {
          if (camera_frame == temporal_frame && scene_depth.FrameIndex() == temporal_frame) return true;
          const auto depth = renodx::utils::state::GetBoundResourceView(
              cmd, reshade::api::shader_stage::pixel, reshade::api::descriptor_type::shader_resource_view, 3, 0);
          if (depth.handle == 0) return true;
          // Unity clears this depth texture after Prism, before its camera-motion pass.
          try {
            if (scene_depth.CaptureShaderResource(cmd, reshade::api::shader_stage::pixel, 3, temporal_frame)) {
              prism_depth_source = cmd->get_device()->get_resource_from_view(depth);
            }
          } catch (const std::system_error& error) {
            reshade::log::message(reshade::log::level::error, error.what());
          }
          return true;
        },
    };
    custom_shaders.at(CAMERA_MOTION) = shader::CustomShader{
        .crc32 = CAMERA_MOTION,
        .code = __0x8BCBB918,
        .on_replace = [](reshade::api::command_list*) { return correct_camera_motion; },
        .on_draw = [](reshade::api::command_list* cmd) {
          correct_camera_motion = false;
          if (camera_frame == temporal_frame) return true;
          shader_injection.motion_jitter_x = shader_injection.motion_jitter_y = 0.f;
          try {
            const auto depth = renodx::utils::state::GetBoundResourceView(
                cmd, reshade::api::shader_stage::pixel, reshade::api::descriptor_type::shader_resource_view, 0, 0);
            const bool use_prism_depth = depth.handle != 0 && prism_depth_source.handle != 0
                && scene_depth.FrameIndex() == temporal_frame
                && cmd->get_device()->get_resource_from_view(depth) == prism_depth_source;
            prism_depth_source = {};
            if ((use_prism_depth || scene_depth.CaptureShaderResource(cmd, reshade::api::shader_stage::pixel, 0, temporal_frame))
                && constants.Copy(cmd, 0, 8, camera_vp)) {
              const auto camera = renodx::utils::unity::CopyMainCameraStateForD3D11ViewProjection(
                  camera_vp, scene_depth.Width(), scene_depth.Height());
              if (!camera) return true;
              camera_frame = temporal_frame;
              if (use_prism_depth && ((fg_startup_proxy && frame_generation.IsRequested()) || dlaa.IsRequested())) {
                auto* context = reinterpret_cast<ID3D11DeviceContext*>(cmd->get_native());
                auto* retained_depth = reinterpret_cast<ID3D11ShaderResourceView*>(scene_depth.View().handle);
                context->PSGetShaderResources(0, 1, replaced_motion_depth.ReleaseAndGetAddressOf());
                context->PSSetShaderResources(0, 1, &retained_depth);
              }
              if (camera->builtin_jitter_ndc != std::array<float, 2>{}) {
                DirectX::XMFLOAT4X4 vp;
                std::memcpy(&vp, camera_vp.data(), sizeof(vp));
                DirectX::XMFLOAT4X4 inverse_vp;
                DirectX::XMStoreFloat4x4(&inverse_vp, DirectX::XMMatrixInverse(nullptr, DirectX::XMLoadFloat4x4(&vp)));
                std::memcpy(shader_injection.current_clip_to_world, &inverse_vp, sizeof(inverse_vp));
                if (std::ranges::all_of(shader_injection.current_clip_to_world, [](float value) { return std::isfinite(value); })) {
                  shader_injection.motion_jitter_x = camera->builtin_jitter_ndc[0];
                  shader_injection.motion_jitter_y = -camera->builtin_jitter_ndc[1];
                  correct_camera_motion = true;
                }
              }
            }
          } catch (const std::exception& error) {
            reshade::log::message(reshade::log::level::error, error.what());
          }
          return true; },
        .on_drawn = [](reshade::api::command_list* cmd) {
          if (replaced_motion_depth) {
            auto* context = reinterpret_cast<ID3D11DeviceContext*>(cmd->get_native());
            context->PSSetShaderResources(0, 1, replaced_motion_depth.GetAddressOf());
            replaced_motion_depth.Reset();
          }
          if (camera_frame != temporal_frame || scene_motion.FrameIndex() == temporal_frame) return;
          try {
            if (!scene_motion.CaptureRenderTarget(cmd, 0, temporal_frame)) return;
            auto* context = reinterpret_cast<ID3D11DeviceContext*>(cmd->get_native());
            Microsoft::WRL::ComPtr<ID3D11RenderTargetView> view;
            context->OMGetRenderTargets(1, view.GetAddressOf(), nullptr);
            live_motion.Reset();
            if (view) view->GetResource(live_motion.GetAddressOf());
          } catch (const std::exception& error) {
            reshade::log::message(reshade::log::level::error, error.what());
          } },
    };
    custom_shaders.at(OBJECT_MOTION_VERTEX) = shader::CustomShader{
        .crc32 = OBJECT_MOTION_VERTEX,
        .code = __0xFB022757,
        .on_replace = [](reshade::api::command_list*) { return (fg_startup_proxy && frame_generation.IsRequested()) || dlaa.IsRequested(); },
        .on_draw = [](reshade::api::command_list* cmd) {
          if (camera_frame == temporal_frame && raster_frame != temporal_frame
              && constants.Copy(cmd, 2, 68, raster_vp, reshade::api::shader_stage::vertex)) raster_frame = temporal_frame;
          return true; },
    };
    // Unity also uses BlitCopy before Prism. Only the upgraded UI composition target is display-mapped.
    const auto is_composition_blit = [](reshade::api::command_list* cmd) {
      const auto view = renodx::utils::state::GetRenderTarget(cmd, 0);
      if (view.handle == 0) return false;
      bool upgraded = false;
      return renodx::utils::resource::GetResourceInfo(
                 cmd->get_device()->get_resource_from_view(view),
                 [&upgraded](const renodx::utils::resource::ResourceInfo& info) {
                   upgraded = info.upgraded && !info.is_swap_chain;
                 })
             && upgraded;
    };
    custom_shaders.at(SCENE_BLIT).on_replace = is_composition_blit;
    custom_shaders.at(SCENE_BLIT).on_draw = [](reshade::api::command_list* cmd) {
      if (!live_motion || scene_motion.FrameIndex() != temporal_frame) return true;
      try {
        const auto source = renodx::utils::state::GetBoundResourceView(
            cmd, reshade::api::shader_stage::pixel, reshade::api::descriptor_type::shader_resource_view, 0, 0);
        if (source.handle == 0) return true;
        auto* device = cmd->get_device();
        const auto resource = device->get_resource_from_view(source);
        if (resource.handle == 0) return true;
        const auto desc = device->get_resource_desc(resource);
        if (desc.type != reshade::api::resource_type::texture_2d
            || (desc.texture.format != reshade::api::format::r16g16b16a16_float && desc.texture.format != reshade::api::format::r16g16b16a16_typeless)
            || desc.texture.width != scene_motion.Width() || desc.texture.height != scene_motion.Height()
            || desc.texture.width != scene_depth.Width() || desc.texture.height != scene_depth.Height()) return true;
        cmd->copy_resource({reinterpret_cast<uintptr_t>(live_motion.Get())}, scene_motion.Resource());
        live_motion.Reset();

        const auto camera = renodx::utils::unity::CopyMainCameraStateForD3D11ViewProjection(
            camera_vp, desc.texture.width, desc.texture.height);
        if (!camera) return true;
        const float jitter_x = shader_injection.motion_jitter_x;
        const float jitter_y = shader_injection.motion_jitter_y;
        // Unity omits object-motion draws when no visible renderers need them.
        if (raster_frame == temporal_frame) {
          for (size_t index = 0; index < camera_vp.size(); ++index) {
            const size_t axis = index % 4;
            const float expected = camera_vp[index]
                                   + (axis < 2 ? (axis == 0 ? jitter_x : jitter_y) * camera_vp[index - axis + 3] : 0.f);
            if (!std::isfinite(expected) || !std::isfinite(raster_vp[index])
                || std::abs(expected - raster_vp[index]) > 0.00001f + 0.000001f * std::abs(expected)) return true;
          }
        }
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
        const bool reset = frame_inputs.frame_index == 0 || frame_inputs.frame_index + 1 != temporal_frame;
        const auto vp = load_matrix(camera_vp);
        const auto projection = DirectX::XMMatrixMultiply(load_matrix(camera->camera_to_world), vp);
        const auto clip_to_previous = DirectX::XMMatrixMultiply(
            DirectX::XMMatrixInverse(nullptr, vp), load_matrix(reset ? camera_vp : previous_vp));
        const auto& world = camera->camera_to_world;
        frame_inputs = {
            .frame_index = temporal_frame,
            .render_width = desc.texture.width,
            .render_height = desc.texture.height,
            .jitter_offset = {jitter_x * static_cast<float>(desc.texture.width) * 0.5f, jitter_y * static_cast<float>(desc.texture.height) * -0.5f},
            .motion_vector_scale = {-static_cast<float>(desc.texture.width), -static_cast<float>(desc.texture.height)},
            .depth_inverted = true,
            .camera_motion_included = true,
            .reset = reset,
            .orthographic_projection = camera->orthographic,
        };
        frame_inputs.camera = {.right = {world[0], world[1], world[2]}, .up = {world[4], world[5], world[6]}, .forward = {-world[8], -world[9], -world[10]}, .position = {world[12], world[13], world[14]}, .position_valid = true};
        frame_inputs.camera_near = camera->near_plane;
        frame_inputs.camera_far = camera->far_plane;
        frame_inputs.camera_fov = camera->field_of_view_degrees * (DirectX::XM_PI / 180.f);
        frame_inputs.camera_aspect_ratio = static_cast<float>(desc.texture.width) / static_cast<float>(desc.texture.height);
        store_matrix(projection, &frame_inputs.camera_view_to_clip);
        store_matrix(DirectX::XMMatrixInverse(nullptr, projection), &frame_inputs.clip_to_camera_view);
        store_matrix(clip_to_previous, &frame_inputs.clip_to_prev_clip);
        store_matrix(DirectX::XMMatrixInverse(nullptr, clip_to_previous), &frame_inputs.prev_clip_to_clip);
        frame_inputs.camera_matrices_valid = renodx::utils::dlss::temporal::OrthonormalizeCamera(&frame_inputs.camera);
        frame_inputs.projection_valid = std::ranges::all_of(frame_inputs.clip_to_camera_view, [](float value) { return std::isfinite(value); })
                                        && std::ranges::all_of(frame_inputs.prev_clip_to_clip, [](float value) { return std::isfinite(value); });
        previous_vp = camera_vp;
        if (frame_inputs.projection_valid && frame_inputs.camera_matrices_valid) {
          auto* texture = reinterpret_cast<ID3D11Texture2D*>(static_cast<uintptr_t>(resource.handle));
          D3D11_TEXTURE2D_DESC native_desc;
          texture->GetDesc(&native_desc);
          dlaa.TryEvaluate(cmd, texture, native_desc, scene_depth.Resource(), scene_motion.Resource(),
                           frame_inputs, PROJECT_ID, UNITY_VERSION);
        }
      } catch (const std::exception& error) {
        reshade::log::message(reshade::log::level::error, error.what());
      }
      return true;
    };
    custom_shaders.at(SCENE_BLIT).on_drawn = [is_composition_blit](reshade::api::command_list* cmd) {
      if (fg_startup_proxy && frame_generation.IsRequested() && frame_inputs.frame_index == temporal_frame
          && frame_inputs.projection_valid && frame_inputs.camera_matrices_valid && is_composition_blit(cmd)) {
        fg_capture::CaptureScene(cmd, temporal_frame);
        frame_conversion = streamline::MakeHudlessConstants(shader_injection, {
                                                                                  .source_encoding = streamline::ENCODING_NONE,
                                                                              });
      }
    };
    reshade::register_event<reshade::addon_event::present>(OnPresent);
    reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
    reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
  }

  if (reason == DLL_PROCESS_DETACH) {
    if (fg_startup_proxy) {
      renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(ResetReconstruction);
      renodx::utils::device_proxy::UnregisterBeforeResetCallback(ResetReconstruction);
      ResetReconstruction();
      frame_generation.Use(reason);
    } else {
      ResetReconstruction();
    }
    fg_capture::Use(reason);
  } else if (reason == DLL_PROCESS_ATTACH) {
    temporal_debug::UseTaggedResources(reason);
    fg_capture::Use(reason);
  }
  output::Use<shader_injection>(reason);
  swapchain::Use(reason, &shader_injection);
  if (reason == DLL_PROCESS_ATTACH && fg_startup_proxy) {
    frame_generation.Use(reason, {
                                     .project_id = PROJECT_ID,
                                     .engine_version = UNITY_VERSION,
                                     .log_label = "Totally Reliable Delivery Service Streamline",
                                     .disable_debug_text = true,
                                     .load_debug_ui = false,
                                 },
                         []() {
                           const auto frame = frame_inputs.frame_index;
                           if (frame == 0 || scene_depth.FrameIndex() != frame || scene_motion.FrameIndex() != frame) {
                             return renodx::mods::dlss::frame_generation::D3D11Capture{};
                           }
                           return fg_capture::CopyCapture({
                               .depth = scene_depth.View(),
                               .motion = scene_motion.View(),
                               .temporal = frame_inputs,
                               .conversion = frame_conversion,
                               .motion_scale = {-1.f, 1.f},
                               .reflect_y = true,
                               .reflect_color_y = false,
                           });
                         });
    renodx::utils::device_proxy::RegisterBeforeDestroyCallback(ResetReconstruction);
    renodx::utils::device_proxy::RegisterBeforeResetCallback(ResetReconstruction);
  }
  shader::Use(reason, custom_shaders, &shader_injection);

  if (reason == DLL_PROCESS_DETACH) {
    mono_camera::RequestMotion(false);
    reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
    reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
    reshade::unregister_event<reshade::addon_event::present>(OnPresent);
    settings::Use(reason, &controls);
    temporal_debug::UseTaggedResources(reason);
    reshade::unregister_addon(module);
  }
  return TRUE;
}

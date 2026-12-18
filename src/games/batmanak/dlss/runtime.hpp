#pragma once

#include <atomic>

#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../../utils/dlss/nvngx_host.hpp"
#include "./frame_generation.hpp"
#include "./motion.hpp"
#include "./projection_jitter.hpp"

namespace batmanak::dlss {

inline reshade::api::device* g_device = nullptr;
inline CachedMotion g_motion;
inline renodx::utils::dlss::nvngx_host::D3D11Reconstruction g_reconstruction;
inline reshade::api::resource g_native_ui_target = {};
inline reshade::api::swapchain* g_native_swapchain = nullptr;
inline uint64_t g_present_count = 0u;
inline float dlaa_setting = 0.f;
inline float model_setting = 2.f;
inline std::atomic<renodx::utils::dlss::nvngx_host::RenderPreset> requested_preset{
    renodx::utils::dlss::nvngx_host::RenderPreset::K};
inline renodx::utils::dlss::d3d11::Preprocessor preprocessor;
inline Microsoft::WRL::ComPtr<ID3D11Texture2D> exposure_divisor;
inline uint64_t exposure_present = 0;
inline std::optional<uint64_t> evaluated_present;
inline std::atomic_bool reconstructed_last_present{false};
inline std::optional<NVSDK_NGX_Result> last_reconstruction_error;
inline std::optional<uint64_t> bridged_present;

inline bool IsDlaaEnabled() {
  return dlaa_setting == 1.f && projection_jitter::IsAttached();
}

inline bool NeedsTemporalInputs() {
  return IsDlaaEnabled() || (frame_generation::IsActive() && frame_generation::IsRequested());
}

inline bool CaptureExposure(reshade::api::command_list* list) {
  if (!IsDlaaEnabled() || list->get_device() != g_device) return false;
  auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(list->get_native()));
  if (context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return false;
  Microsoft::WRL::ComPtr<ID3D11UnorderedAccessView> view;
  context->CSGetUnorderedAccessViews(0, 1, &view);
  if (renodx::utils::dlss::d3d11::GetTexture2D(view.Get(), DXGI_FORMAT_R16_FLOAT, 1, 1, &exposure_divisor)) {
    exposure_present = g_present_count;
  }
  return false;
}

inline bool EvaluateBoundary(reshade::api::command_list* list) {
  if (!NeedsTemporalInputs() || list->get_device() != g_device || g_native_swapchain == nullptr
      || !g_motion.IsAvailableAtBoundary(g_present_count)) return false;
  auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(list->get_native()));
  if (context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return false;
  renodx::utils::dlss::d3d11::ComputeState state(context);
  Microsoft::WRL::ComPtr<ID3D11Texture2D> color, depth;
  D3D11_TEXTURE2D_DESC desc = {};
  g_motion.resource->GetDesc(&desc);
  if (!renodx::utils::dlss::d3d11::GetTexture2D(state.GetShaderResource(1), DXGI_FORMAT_R11G11B10_FLOAT, desc.Width, desc.Height, &color)
      || !renodx::utils::dlss::d3d11::GetTexture2D(state.GetShaderResource(0), DXGI_FORMAT_R32G8X24_TYPELESS, desc.Width, desc.Height, &depth)) return false;
  color->GetDesc(&desc);
  projection_jitter::SetRenderSize(desc.Width, desc.Height);
  projection_jitter::FrameState camera = {};
  if (!projection_jitter::CopyFrameState(g_present_count + 1, &camera) || !camera.projection_valid) return false;
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  context->GetDevice(&device);
  bool recreated = false;
  if (!preprocessor.TryPrepareMotion(list->get_device(), desc.Width, desc.Height, __dlss_motion_preprocess, &recreated)) {
    reshade::log::message(reshade::log::level::error, "Batman DLAA: could not prepare GPU inputs.");
    return false;
  }
  state.Clear();
  if (!preprocessor.TryRunMotion(list, {reinterpret_cast<uintptr_t>(g_motion.view.Get())}, camera.jitter_pixels_x, camera.jitter_pixels_y)) {
    reshade::log::message(reshade::log::level::error, "Batman DLAA: GPU input conversion failed.");
    return false;
  }
  state.Clear();
  if (frame_generation::IsActive() && frame_generation::IsRequested() && bridged_present != g_present_count) {
    renodx::utils::dlss::temporal::FrameState frame = {
        .frame_index = g_present_count,
        .render_width = desc.Width,
        .render_height = desc.Height,
        .camera = {.right = camera.camera_right, .up = camera.camera_up, .forward = camera.camera_forward, .position = camera.camera_position, .valid = camera.camera_basis_valid, .position_valid = camera.camera_basis_valid},
        .camera_view_to_clip = camera.camera_view_to_clip,
        .clip_to_camera_view = camera.clip_to_camera_view,
        .clip_to_prev_clip = camera.clip_to_prev_clip,
        .prev_clip_to_clip = camera.prev_clip_to_clip,
        .jitter_offset = {camera.jitter_pixels_x, camera.jitter_pixels_y},
        .camera_fov = camera.camera_fov,
        .camera_aspect_ratio = camera.camera_aspect_ratio,
        .camera_near = camera.camera_near,
        .camera_far = camera.camera_far,
        .camera_matrices_valid = camera.camera_matrices_valid,
        .projection_valid = camera.projection_valid,
        .camera_motion_included = true,
        .reset = recreated || bridged_present != g_present_count - 1,
    };
    if (renodx::utils::dlss::temporal::OrthonormalizeCamera(&frame.camera)
        && frame_generation::BridgeTemporalInputs(list, {reinterpret_cast<uintptr_t>(state.GetShaderResource(0))}, preprocessor.GetMotion(), frame)) {
      bridged_present = g_present_count;
    } else {
      frame_generation::InvalidateTemporalInputs(g_present_count);
    }
    state.Clear();
  }
  if (!IsDlaaEnabled() || evaluated_present == g_present_count || !exposure_divisor || exposure_present != g_present_count - 1) return false;
  if (!preprocessor.TryPrepareExposure({reinterpret_cast<uintptr_t>(exposure_divisor.Get())}, __dlss_exposure_preprocess)
      || !preprocessor.TryRunExposure(list)) {
    reshade::log::message(reshade::log::level::error, "Batman DLAA: exposure conversion failed.");
    return false;
  }
  state.Clear();
  static const auto application_path = renodx::utils::path::GetExecutableBasePath();
  auto result = g_reconstruction.TryInitialize(device.Get(), "cde85805-060b-4adb-bacc-dd7f4ef4c784", "UE3-BatmanAK", application_path.c_str());
  if (NVSDK_NGX_SUCCEED(result)) {
    const auto preset = renodx::utils::dlss::nvngx_host::ToNativeRenderPreset(
        requested_preset.load(std::memory_order_relaxed));
    result = g_reconstruction.TryEvaluate(context, color.Get(), desc, depth.Get(),
                                          reinterpret_cast<ID3D11Resource*>(preprocessor.GetMotion().handle),
                                          reinterpret_cast<ID3D11Resource*>(preprocessor.GetExposure().handle),
                                          camera.jitter_pixels_x, camera.jitter_pixels_y,
                                          recreated || evaluated_present != g_present_count - 1, preset);
  }
  if (NVSDK_NGX_FAILED(result)) {
    if (last_reconstruction_error != result) {
      renodx::utils::log::e("Batman DLAA: native reconstruction failed: ", static_cast<unsigned int>(result));
      last_reconstruction_error = result;
    }
  } else {
    last_reconstruction_error.reset();
    evaluated_present = g_present_count;
  }
  return false;
}

inline bool CaptureMotion(reshade::api::command_list* cmd_list) {
  if (!NeedsTemporalInputs() || (frame_generation::IsActive() && !g_device)) return false;
  auto* device = cmd_list->get_device();
  if (device->get_api() != reshade::api::device_api::d3d11) return false;
  if (g_device != nullptr && device != g_device) return false;
  auto* context = reinterpret_cast<ID3D11DeviceContext*>(static_cast<uintptr_t>(cmd_list->get_native()));
  if (context->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE) return false;
  g_motion.Observe(context, g_present_count);
  if (g_motion.resource != nullptr) g_device = device;
  return false;
}

inline void OnPresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain,
                      const reshade::api::rect*, const reshade::api::rect*, uint32_t, const reshade::api::rect*) {
  if (frame_generation::IsActive()) {
    if (!renodx::utils::device_proxy::IsSelectedHostSwapchain(swapchain)) return;
    if (!g_device) {
      g_device = queue->get_device();
      frame_generation::SetSourceDevice(g_device);
    }
    g_native_swapchain = swapchain;
    if (bridged_present != g_present_count) frame_generation::InvalidateTemporalInputs(g_present_count);
  }
  if (queue->get_device() != g_device) return;
  if (g_native_swapchain == nullptr) {
    if (g_native_ui_target.handle == 0u || swapchain->get_current_back_buffer().handle != g_native_ui_target.handle) return;
    g_native_swapchain = swapchain;
    g_native_ui_target = {};
    g_motion = {};
  }
  if (swapchain == g_native_swapchain) {
    reconstructed_last_present.store(evaluated_present == g_present_count, std::memory_order_relaxed);
    projection_jitter::SetFrameGeneration(++g_present_count);
  }
}

inline void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool) {
  if (swapchain->get_device() != g_device) return;
  g_native_ui_target = {};
  if (swapchain != g_native_swapchain) return;
  if (frame_generation::IsActive()) frame_generation::InvalidateTemporalInputs(g_present_count);
  bridged_present.reset();
  evaluated_present.reset();
  reconstructed_last_present.store(false, std::memory_order_relaxed);
  exposure_divisor.Reset();
  projection_jitter::ResetFrameState();
  g_native_swapchain = nullptr;
  g_motion = {};
}

inline void OnDestroyDevice(reshade::api::device* device) {
  if (device != g_device) return;
  if (device != nullptr && frame_generation::IsActive()) frame_generation::DestroySourceDevice(device);
  g_reconstruction.Reset();
  preprocessor.Reset();
  exposure_divisor.Reset();
  evaluated_present.reset();
  reconstructed_last_present.store(false, std::memory_order_relaxed);
  last_reconstruction_error.reset();
  bridged_present.reset();
  projection_jitter::SetRenderSize(0, 0);
  projection_jitter::SetFrameGeneration(0);
  g_native_swapchain = nullptr;
  g_native_ui_target = {};
  g_motion = {};
  g_present_count = 0u;
  g_device = nullptr;
}

}  // namespace batmanak::dlss

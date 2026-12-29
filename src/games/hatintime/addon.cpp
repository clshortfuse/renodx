/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../templates/hdr10_output.hpp"
#include "../../utils/settings.hpp"
#include "./shared.h"
#ifdef _WIN64
#include <DirectXMath.h>
#include <atomic>
#include <bit>
#include <cmath>
#include <utility>
#include "../../mods/dlss_settings.hpp"
#include "../../mods/streamline.hpp"
#include "../../utils/dlss/temporal.hpp"
#include "../../utils/path.hpp"
#include "../../utils/resource.hpp"
#include "./dlss/projection_jitter.hpp"
#include "./postprocess.hpp"
#include "./reconstruction.hpp"
#endif

namespace {

renodx::mods::shader::CustomShaders custom_shaders = {
    __ALL_CUSTOM_SHADERS,
};

namespace output = renodx::templates::hdr10_output;
ShaderInjectData shader_injection;

float current_settings_mode = 0;

#ifdef _WIN64
renodx::mods::dlss::frame_generation::Settings fg_request;
bool fg_startup_proxy = false;

bool IsFrameGenerationEnabled() {
  return fg_startup_proxy && fg_request.IsRequested();
}

float dlaa_setting = 0.f, dlaa_model_setting = 2.f;
std::atomic<renodx::utils::dlss::nvngx_host::RenderPreset> requested_preset{
    renodx::utils::dlss::nvngx_host::RenderPreset::K};
std::shared_mutex reconstruction_mutex;
std::atomic_bool reconstruction_available{false};
std::optional<hatintime::ReconstructionRecording> reconstruction;

struct GeometryUpload {
  reshade::api::resource resource{};
  std::array<unsigned char, 192> bytes{};
  size_t size = 0;
};

struct DrawUploads {
  reshade::api::device* device = nullptr;
  const void* mapped = nullptr;
  GeometryUpload vertices, indexes;
  UINT stride = 0;
  bool indexes_bound = false;
};

thread_local DrawUploads uploads;
uint64_t projection_generation = 1;
std::atomic_bool dlaa_requested = false;
std::atomic_bool previous_frame_used_dlaa = false;
struct __declspec(uuid("dbccb6aa-9f9c-47b4-9ebd-62fd402ec67d")) DofCapture : hatintime::DofPreparationPass::DofPreparation {
  struct UIReplay {
    Microsoft::WRL::ComPtr<IDirect3DSurface9> target, coverage;
    Microsoft::WRL::ComPtr<IDirect3DVertexBuffer9> vertices;
    Microsoft::WRL::ComPtr<IDirect3DIndexBuffer9> indexes;
    UINT offset = 0, stride = 0;
  } ui;
  std::optional<hatintime::projection_jitter::FrameState> scene_projection;
  renodx::utils::dlss::temporal::CameraState scene_camera, previous_camera;
  renodx::utils::dlss::temporal::FrameState temporal;
  float horizontal_scale = 0.f, vertical_scale = 0.f;
  bool saw_scene_shader = false;
  std::array<bool, 4> reported_projection_states{};
  uint64_t last_attempt = 0;
  std::optional<std::pair<HRESULT, NVSDK_NGX_Result>> last_evaluation;
  Microsoft::WRL::ComPtr<IDirect3DPixelShader9> dof_depth_shader;
  std::optional<HRESULT> last_replay;
  struct FinalInputs {
    uint32_t final_hash = 0;
    Microsoft::WRL::ComPtr<IDirect3DTexture9> scene, resolved, motion_output, transferred;
  } final_inputs;
  Microsoft::WRL::ComPtr<IDirect3DBaseTexture9> restore_scene;
  bool used_dlaa_this_frame = false;
  bool final_up_stream = false;
  size_t last_reported_count = SIZE_MAX;
  std::optional<HRESULT> last_input_result;
  Microsoft::WRL::ComPtr<IDirect3DPixelShader9> dense_shader;
  Microsoft::WRL::ComPtr<IDirect3DTexture9> dense_texture;
  Microsoft::WRL::ComPtr<IDirect3DSurface9> dense_motion;
  std::unordered_map<uint32_t, Microsoft::WRL::ComPtr<IDirect3DPixelShader9>> velocity_mrt;
  Microsoft::WRL::ComPtr<IDirect3DTexture9> raw_velocity, packed_target;
  Microsoft::WRL::ComPtr<IDirect3DSurface9> raw_target;
  bool raw_written = false;
  std::optional<HRESULT> raw_result;
  UINT width = 0, height = 0;
  UINT view_width = 0, view_height = 0;

  void ReleaseMotion(reshade::api::device* device) {
    if (!dense_texture) return;
    const auto handle = reinterpret_cast<uintptr_t>(dense_texture.Get());
    renodx::utils::resource::OnDestroyResourceView(device, {handle});
    renodx::utils::resource::OnDestroyResource(device, {handle});
    dense_motion.Reset();
    dense_texture.Reset();
  }
};

void OnGeometryMap(reshade::api::device* device, reshade::api::resource resource, uint64_t offset,
                   uint64_t size, reshade::api::map_access access, void** data) {
  if (device->get_api() != reshade::api::device_api::d3d9) return;
  if (device != uploads.device || size != 12 || uploads.mapped) uploads = {};
  uploads.device = device;
  if (offset || access != reshade::api::map_access::write_discard || !data || !*data
      || (size != 12 && size != 96 && size != 128 && size != 192)) return;
  auto& upload = size == 12 ? uploads.indexes : uploads.vertices;
  upload.resource = resource;
  upload.size = static_cast<size_t>(size);
  uploads.mapped = *data;
}

void OnGeometryUnmap(reshade::api::device* device, reshade::api::resource resource) {
  if (uploads.device != device || !uploads.mapped) return;
  auto& upload = uploads.indexes.size ? uploads.indexes : uploads.vertices;
  if (upload.resource.handle != resource.handle) {
    uploads = {};
    return;
  }
  std::memcpy(upload.bytes.data(), uploads.mapped, upload.size);
  uploads.mapped = nullptr;
}

void OnGeometryVertices(reshade::api::command_list* list, uint32_t first, uint32_t count,
                        const reshade::api::resource* buffers, const uint64_t* offsets, const uint32_t* strides) {
  if (first != 0 || count == 0) return;
  if (fg_startup_proxy && list->get_device()->get_api() == reshade::api::device_api::d3d9) {
    if (auto* capture = list->get_device()->get_private_data<DofCapture>(); capture && capture->ui.target) {
      auto& ui = capture->ui;
      ui.vertices = buffers ? reinterpret_cast<IDirect3DVertexBuffer9*>(static_cast<uintptr_t>(buffers[0].handle)) : nullptr;
      ui.offset = offsets ? static_cast<UINT>(offsets[0]) : 0;
      ui.stride = strides ? strides[0] : 0;
    }
  }
  if (list->get_device() != uploads.device) return;
  uploads.stride = buffers && offsets && strides && !offsets[0] && buffers[0].handle == uploads.vertices.resource.handle ? strides[0] : 0;
}

void OnGeometryIndexes(reshade::api::command_list* list, reshade::api::resource buffer, uint64_t offset, uint32_t size) {
  if (fg_startup_proxy && list->get_device()->get_api() == reshade::api::device_api::d3d9) {
    if (auto* capture = list->get_device()->get_private_data<DofCapture>(); capture && capture->ui.target) {
      capture->ui.indexes = reinterpret_cast<IDirect3DIndexBuffer9*>(static_cast<uintptr_t>(buffer.handle));
    }
  }
  if (list->get_device() != uploads.device) return;
  uploads.indexes_bound = buffer.handle && buffer.handle == uploads.indexes.resource.handle && !offset && size == 2;
}

void CaptureGeometry(reshade::api::command_list* list, bool indexed, uint32_t count) {
  auto* device = list->get_device();
  if (device->get_api() != reshade::api::device_api::d3d9) return;
  auto* capture = device->get_private_data<DofCapture>();
  if (capture) {
    if (!capture->saw_scene_shader && indexed && capture->width && capture->height) {
      const auto vertex = renodx::utils::state::GetCurrentShaderHash(list, reshade::api::pipeline_stage::vertex_shader);
      if (vertex == 0x14D2B0CA || vertex == 0x941F3F08) {
        capture->saw_scene_shader = true;
        auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
        std::array<float, 16> gpu{};
        if (SUCCEEDED(host->GetVertexShaderConstantF(0, gpu.data(), 4))) {
          // A rigid view rotation preserves the dot product with the clip-W axis.
          const auto center = [](const auto& m, unsigned axis) {
            const float w2 = m[3] * m[3] + m[7] * m[7] + m[11] * m[11];
            return (m[axis] * m[3] + m[4 + axis] * m[7] + m[8 + axis] * m[11]) / w2;
          };
          // VS c0-c3 transform camera-relative coordinates. Remove the projection center
          // from X and Y before normalizing; the translation row is not a world position.
          const float center_x = center(gpu, 0);
          const float center_y = center(gpu, 1);
          auto& camera = capture->scene_camera;
          for (size_t i = 0; i < 3; ++i) {
            camera.forward[i] = gpu[4 * i + 3];
            camera.right[i] = gpu[4 * i] - center_x * camera.forward[i];
            camera.up[i] = gpu[4 * i + 1] - center_y * camera.forward[i];
          }
          using renodx::utils::dlss::temporal::Dot;
          const float w2 = Dot(camera.forward, camera.forward);
          if (w2 > 0.f) {
            capture->horizontal_scale = std::sqrt(Dot(camera.right, camera.right) / w2);
            capture->vertical_scale = std::sqrt(Dot(camera.up, camera.up) / w2);
          }
          (void)renodx::utils::dlss::temporal::OrthonormalizeCamera(&camera);
          for (const auto& frame : hatintime::projection_jitter::CopyFrameHistory()) {
            if (!frame.generation || projection_generation - frame.generation > 1
                || frame.width != capture->view_width || frame.height != capture->view_height) continue;
            const float x = (center_x - center(frame.unjittered_projection, 0)) * (0.5f * frame.width);
            const float y = (center_y - center(frame.unjittered_projection, 1)) * (-0.5f * frame.height);
            if (std::abs(x - frame.jitter_pixels_x) <= 0.001f && std::abs(y - frame.jitter_pixels_y) <= 0.001f) {
              if (capture->scene_projection) {
                // During recovery both generations may be unjittered. Only the offsets feed reconstruction.
                if (frame.jitter_pixels_x == 0.f && frame.jitter_pixels_y == 0.f
                    && capture->scene_projection->jitter_pixels_x == 0.f && capture->scene_projection->jitter_pixels_y == 0.f) {
                  if (frame.generation > capture->scene_projection->generation) capture->scene_projection = frame;
                  break;
                }
                capture->scene_projection.reset();
                break;
              }
              capture->scene_projection = frame;
            }
          }
        }
      }
    }
    const auto hash = renodx::utils::state::GetCurrentShaderHash(list, reshade::api::pipeline_stage::pixel_shader);
    if (hash == 0xA49E8882 || hash == 0x6B42306E) {
      if (fg_startup_proxy && capture->last_attempt == projection_generation) {
        const std::unique_lock lock(reconstruction_mutex);
        if (reconstruction) {
          reconstruction->pending = nullptr;
          reconstruction->captured_frame.reset();
        }
      }
      capture->final_inputs = {};
      auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
      Microsoft::WRL::ComPtr<IDirect3DSurface9> scene, packed_velocity;
      D3DSURFACE_DESC scene_desc{}, velocity_desc{};
      std::array<float, 4> depth_constants{}, velocity_scale{};
      std::array<float, 16> previous_transform{};
      const auto input_result = [&]() -> HRESULT {
        if (uploads.device != device || uploads.mapped || !uploads.stride || count != (indexed ? 6u : 3u)
            || uploads.vertices.size != (indexed ? 4ULL : 3ULL) * uploads.stride) return S_FALSE;
        if (indexed) {
          if (!uploads.indexes_bound || uploads.indexes.size != 6 * sizeof(uint16_t)) return S_FALSE;
          for (size_t i = 0; i < uploads.indexes.size; i += 2) {
            if (uploads.indexes.bytes[i] >= 4 || uploads.indexes.bytes[i + 1] != 0) return S_FALSE;
          }
        }
        const auto surface = [host](DWORD slot, IDirect3DSurface9** result, D3DSURFACE_DESC* desc) -> HRESULT {
          Microsoft::WRL::ComPtr<IDirect3DBaseTexture9> bound;
          HRESULT hr = host->GetTexture(slot, &bound);
          if (FAILED(hr)) return hr;
          if (!bound || bound->GetType() != D3DRTYPE_TEXTURE) return S_FALSE;
          auto* texture = static_cast<IDirect3DTexture9*>(bound.Get());
          hr = texture->GetLevelDesc(0, desc);
          if (FAILED(hr)) return hr;
          return texture->GetSurfaceLevel(0, result);
        };
        HRESULT hr = surface(0, scene.GetAddressOf(), &scene_desc);
        if (hr != S_OK) return hr;
        hr = surface(1, packed_velocity.GetAddressOf(), &velocity_desc);
        if (hr != S_OK) return hr;
        if (!capture->view_width || !capture->view_height || capture->view_width > scene_desc.Width
            || capture->view_height > scene_desc.Height || scene_desc.Width != velocity_desc.Width
            || scene_desc.Height != velocity_desc.Height || scene.Get() == packed_velocity.Get()) return S_FALSE;
        hr = host->GetPixelShaderConstantF(2, depth_constants.data(), 1);
        if (FAILED(hr)) return hr;
        hr = host->GetPixelShaderConstantF(47, previous_transform.data(), 4);
        if (FAILED(hr)) return hr;
        hr = host->GetPixelShaderConstantF(hash == 0x6B42306E ? 52 : 54, velocity_scale.data(), 1);
        if (FAILED(hr)) return hr;
        if (!std::isfinite(depth_constants[0]) || !std::isfinite(depth_constants[1])
            || !std::ranges::all_of(previous_transform, [](float value) { return std::isfinite(value); })
            || !std::isfinite(velocity_scale[0]) || !std::isfinite(velocity_scale[1])
            || velocity_scale[0] == 0.f || velocity_scale[1] == 0.f) return S_FALSE;
        if (!capture->dense_shader) {
          hr = host->CreatePixelShader(reinterpret_cast<const DWORD*>(__dense_motion_pixel_shader.data()), &capture->dense_shader);
          if (FAILED(hr)) return hr;
        }
        if (!capture->dense_motion || capture->width != scene_desc.Width || capture->height != scene_desc.Height) {
          Microsoft::WRL::ComPtr<IDirect3DTexture9> texture;
          hr = host->CreateTexture(scene_desc.Width, scene_desc.Height, 1, D3DUSAGE_RENDERTARGET,
                                   D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &texture, nullptr);
          if (FAILED(hr)) return hr;
          Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
          hr = texture->GetSurfaceLevel(0, &target);
          if (FAILED(hr)) return hr;
          capture->ReleaseMotion(device);
          capture->dense_texture = std::move(texture);
          capture->dense_motion = std::move(target);
          // For a linear D3D9 texture SRV the view handle is the texture itself.
          const reshade::api::resource_view view{reinterpret_cast<uintptr_t>(capture->dense_texture.Get())};
          const auto resource = device->get_resource_from_view(view);
          renodx::utils::resource::OnInitResource(device, device->get_resource_desc(resource), nullptr,
                                                  reshade::api::resource_usage::general, resource);
          renodx::utils::resource::OnInitResourceView(device, resource, reshade::api::resource_usage::shader_resource,
                                                      device->get_resource_view_desc(view), view);
          renodx::utils::log::i("Hat DLAA: dense motion SRV=", static_cast<void*>(capture->dense_texture.Get()));
          capture->width = scene_desc.Width;
          capture->height = scene_desc.Height;
        }
        auto caller = renodx::utils::state::GetSnapshot(list);
        if (!caller || caller->GetPrimitiveTopology() != reshade::api::primitive_topology::triangle_list) return S_FALSE;
        for (uint32_t slot = 1; slot < 4; ++slot) {
          if (caller->GetRenderTarget(slot).handle) return S_FALSE;
        }
        Microsoft::WRL::ComPtr<IDirect3DSurface9> previous_target, previous_depth;
        hr = host->GetRenderTarget(0, &previous_target);
        if (FAILED(hr)) return hr;
        hr = host->GetDepthStencilSurface(&previous_depth);
        if (FAILED(hr) && hr != D3DERR_NOTFOUND) return hr;
        Microsoft::WRL::ComPtr<IDirect3DStateBlock9> native_state;
        hr = host->CreateStateBlock(D3DSBT_ALL, &native_state);
        if (FAILED(hr)) return hr;
        const auto draw_motion = [&]() -> HRESULT {
          HRESULT result = host->SetDepthStencilSurface(nullptr);
          if (FAILED(result)) return result;
          result = host->SetRenderTarget(0, capture->dense_motion.Get());
          if (FAILED(result)) return result;
          const D3DVIEWPORT9 viewport{0, 0, capture->view_width, capture->view_height, 0.f, 1.f};
          result = host->SetViewport(&viewport);
          if (FAILED(result)) return result;
          for (auto state : {D3DRS_SCISSORTESTENABLE, D3DRS_ALPHATESTENABLE, D3DRS_ZENABLE, D3DRS_ZWRITEENABLE,
                             D3DRS_STENCILENABLE, D3DRS_ALPHABLENDENABLE, D3DRS_SRGBWRITEENABLE}) {
            result = host->SetRenderState(state, FALSE);
            if (FAILED(result)) return result;
          }
          result = host->SetRenderState(D3DRS_COLORWRITEENABLE, 0xf);
          if (FAILED(result)) return result;
          result = host->SetPixelShader(capture->dense_shader.Get());
          if (FAILED(result)) return result;
          Microsoft::WRL::ComPtr<IDirect3DTexture9> packed_texture;
          result = packed_velocity->GetContainer(IID_PPV_ARGS(&packed_texture));
          if (FAILED(result)) return result;
          const bool use_raw = capture->raw_written && packed_texture.Get() == capture->packed_target.Get();
          result = host->SetTexture(2, use_raw ? capture->raw_velocity.Get() : nullptr);
          if (FAILED(result)) return result;
          for (DWORD slot : {1u, 2u}) {
            for (auto filter : {D3DSAMP_MINFILTER, D3DSAMP_MAGFILTER}) {
              result = host->SetSamplerState(slot, filter, D3DTEXF_POINT);
              if (FAILED(result)) return result;
            }
            result = host->SetSamplerState(slot, D3DSAMP_SRGBTEXTURE, FALSE);
            if (FAILED(result)) return result;
          }
          result = host->SetPixelShaderConstantF(54, velocity_scale.data(), 1);
          if (FAILED(result)) return result;
          float size_and_raw_available[8] = {float(capture->view_width), float(capture->view_height), 1.f / scene_desc.Width, 1.f / scene_desc.Height, use_raw ? 1.f : 0.f};
          if (capture->scene_projection) {
            size_and_raw_available[5] = capture->scene_projection->jitter_pixels_x;
            size_and_raw_available[6] = capture->scene_projection->jitter_pixels_y;
          }
          result = host->SetPixelShaderConstantF(56, size_and_raw_available, 2);
          if (FAILED(result)) return result;
          if (indexed) return host->DrawIndexedPrimitiveUP(D3DPT_TRIANGLELIST, 0, 4, 2, uploads.indexes.bytes.data(),
                                                            D3DFMT_INDEX16, uploads.vertices.bytes.data(), uploads.stride);
          return host->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, uploads.vertices.bytes.data(), uploads.stride);
        }();
        // D3DSBT_ALL does not include render targets or the depth-stencil surface.
        const HRESULT target_hr = host->SetRenderTarget(0, previous_target.Get());
        const HRESULT depth_hr = host->SetDepthStencilSurface(previous_depth.Get());
        hr = native_state->Apply();
        if (FAILED(target_hr)) return target_hr;
        if (FAILED(depth_hr)) return depth_hr;
        if (FAILED(hr)) return hr;
        return draw_motion;
      }();
      if (capture->last_input_result != input_result) {
        capture->last_input_result = input_result;
        renodx::utils::log::i("Hat DLAA: packed-input dense motion draw hr=", input_result,
                              " dimensions=", scene_desc.Width, "x", scene_desc.Height);
      }
      if (hash == 0xA49E8882 && capture->last_reported_count != capture->passes.size()) {
        capture->last_reported_count = capture->passes.size();
        renodx::utils::log::i("Hat DLAA: standard DOF passes captured before motion blur: ", capture->passes.size(), "/8");
      }
      const bool supported_path = ((hash == 0xA49E8882 && capture->passes.size() == 8)
          || (hash == 0x6B42306E && capture->passes.size() == 2));
      if (input_result == S_OK) {
        const bool reconstruct = dlaa_requested.load() && supported_path;
        const bool generate = IsFrameGenerationEnabled();
        if ((reconstruct || generate) && capture->scene_projection
            && capture->scene_projection->width == capture->view_width && capture->scene_projection->height == capture->view_height
            && capture->last_attempt != projection_generation) {
          const std::unique_lock lock(reconstruction_mutex);
          if (reconstruction && reconstruction->output_device) {
            capture->last_attempt = projection_generation;
            NVSDK_NGX_Result ngx = NVSDK_NGX_Result_FAIL_NotInitialized;
            bool rotation_cut = false;
            const auto& current = capture->scene_camera;
            const auto& previous = capture->previous_camera;
            if (current.valid && previous.valid) {
              using renodx::utils::dlss::temporal::Dot;
              const float trace = Dot(current.right, previous.right) + Dot(current.up, previous.up)
                                  + Dot(current.forward, previous.forward);
              rotation_cut = trace <= 1.f + 2.f * std::cos(0.35f);
            }
            const auto hr = reconstruction->CaptureFrame(host, scene.Get(), capture->dense_motion.Get(), scene_desc, capture->view_width, capture->view_height,
                {__extract_scene_depth_dx12.data(), __extract_scene_depth_dx12.size()}, requested_preset.load(std::memory_order_relaxed),
                projection_generation, capture->scene_projection->jitter_pixels_x, capture->scene_projection->jitter_pixels_y,
                rotation_cut || !previous_frame_used_dlaa.load(), reconstruct ? &ngx : nullptr);
            if (generate && reconstruction->captured_frame == projection_generation && current.valid
                && depth_constants[0] < 0.f && depth_constants[1] > 0.f && depth_constants[1] < 1.f
                && capture->horizontal_scale > 0.f && capture->vertical_scale > 0.f) {
              using namespace DirectX;
              const auto store = [](FXMMATRIX matrix) {
                XMFLOAT4X4 values;
                XMStoreFloat4x4(&values, matrix);
                return std::bit_cast<std::array<float, 16>>(values);
              };
              const float sx = capture->horizontal_scale, sy = capture->vertical_scale;
              const float z = 1.f - depth_constants[1], translation = -depth_constants[0];
              const XMMATRIX projection(sx, 0, 0, 0, 0, sy, 0, 0, 0, 0, z, 1, 0, 0, translation, 0);
              // c47-c50 consume (NDC.xy * view depth, view depth, 1). Convert native Z to inverted scene alpha.
              const auto rows = std::bit_cast<XMFLOAT4X4>(previous_transform);
              const XMMATRIX invert_z(1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0, 0, 0, 1, 1);
              const auto to_previous = XMLoadFloat4x4(&rows) * invert_z;
              const auto inverse = XMMatrixInverse(nullptr, projection);
              const auto clip_to_previous = inverse * XMMatrixScaling(sx, sy, 1.f) * to_previous;
              const auto previous_to_clip = XMMatrixInverse(nullptr, clip_to_previous);
              const auto& last = capture->temporal;
              const bool reset = rotation_cut || !last.camera.position_valid || last.frame_index + 1 != projection_generation
                                 || last.render_width != capture->view_width || last.render_height != capture->view_height;
              auto& camera = capture->scene_camera;
              if (!reset) {
                // The current origin projects to row 3 in previous clip space. Recover its displacement
                // in the previous view basis, accumulating relative to the last reset, not the CPU projection.
                const auto prior_inverse = std::bit_cast<XMFLOAT4X4>(last.clip_to_camera_view);
                XMFLOAT3 delta;
                XMStoreFloat3(&delta, XMVector4Transform(to_previous.r[3], XMLoadFloat4x4(&prior_inverse)));
                for (size_t i = 0; i < 3; ++i) {
                  camera.position[i] = last.camera.position[i] + delta.x * last.camera.right[i]
                                       + delta.y * last.camera.up[i] + delta.z * last.camera.forward[i];
                }
              }
              camera.position_valid = std::ranges::all_of(camera.position, [](float v) { return std::isfinite(v); });
              if (camera.position_valid && !XMMatrixIsNaN(previous_to_clip) && !XMMatrixIsInfinite(previous_to_clip)
                  && !XMMatrixIsNaN(clip_to_previous) && !XMMatrixIsInfinite(clip_to_previous)) {
                const float near_plane = translation / depth_constants[1];
                capture->temporal = {
                    .frame_index = projection_generation, .render_width = capture->view_width, .render_height = capture->view_height,
                    .camera = camera, .camera_view_to_clip = store(projection), .clip_to_camera_view = store(inverse),
                    .clip_to_prev_clip = store(clip_to_previous), .prev_clip_to_clip = store(previous_to_clip),
                    .jitter_offset = {capture->scene_projection->jitter_pixels_x, capture->scene_projection->jitter_pixels_y},
                    .motion_vector_scale = {1.f / capture->view_width, 1.f / capture->view_height},
                    .camera_fov = 2.f * std::atan(1.f / sy), .camera_aspect_ratio = sy / sx,
                    .camera_near = near_plane, .camera_far = near_plane / z,
                    .camera_matrices_valid = true, .projection_valid = true, .depth_inverted = true,
                    .camera_motion_included = true, .reset = reset,
                };
              }
            }
            if (reconstruct && capture->last_evaluation != std::pair{hr, ngx}) {
              capture->last_evaluation = std::pair{hr, ngx};
              renodx::utils::log::i("Hat DLAA: evaluation/copyback hr=", hr, " NGX=", static_cast<unsigned>(ngx), " generation=", projection_generation);
            }
            if (!reconstruct && FAILED(hr) && capture->last_evaluation != std::pair{hr, ngx}) {
              capture->last_evaluation = std::pair{hr, ngx};
              renodx::utils::log::e("Hat FG: temporal capture failed hr=", hr);
            }
            if (reconstruct && hr == S_OK && NVSDK_NGX_SUCCEED(ngx)) {
              HRESULT replay = S_OK;
              if (!capture->dof_depth_shader) {
                replay = host->CreatePixelShader(reinterpret_cast<const DWORD*>(__dof_depth_jitter_compensation.data()), &capture->dof_depth_shader);
              }
              if (SUCCEEDED(replay)) {
                replay = capture->Replay(list, hash, reconstruction->frame.resolved.Get(), capture->dof_depth_shader.Get(),
                    {capture->scene_projection->jitter_pixels_x / scene_desc.Width, capture->scene_projection->jitter_pixels_y / scene_desc.Height, 0.f, 0.f});
              }
              if (capture->last_replay != replay) {
                capture->last_replay = replay;
                renodx::utils::log::i("Hat DLAA: DOF replay hr=", replay, " generation=", projection_generation);
              }
              if (replay == S_OK) {
                Microsoft::WRL::ComPtr<IDirect3DSurface9> output;
                auto& inputs = capture->final_inputs;
                inputs.final_hash = hash == 0x6B42306E ? 0x308A823E : 0xE9ADC9F0;
                if (SUCCEEDED(host->GetRenderTarget(0, &output)) && SUCCEEDED(output->GetContainer(IID_PPV_ARGS(&inputs.motion_output)))
                    && SUCCEEDED(scene->GetContainer(IID_PPV_ARGS(&inputs.scene)))) inputs.resolved = reconstruction->frame.resolved;
              }
            }
          }
        }
        const unsigned state = capture->scene_projection ? unsigned(projection_generation - capture->scene_projection->generation)
                                                        : capture->saw_scene_shader ? 2u : 3u;
        if (!capture->reported_projection_states[state]) {
          capture->reported_projection_states[state] = true;
          constexpr std::array reasons = {"current jitter matched", "preceding jitter matched", "no unique jitter match", "no eligible scene draw"};
          renodx::utils::log::i("Hat DLAA: ", reasons[state], " at motion generation=", projection_generation);
        }
      }
      capture->passes.clear();
    } else {
      if (capture->final_inputs.resolved && capture->final_inputs.motion_output) {
        auto& inputs = capture->final_inputs;
        auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
        Microsoft::WRL::ComPtr<IDirect3DBaseTexture9> source;
        Microsoft::WRL::ComPtr<IDirect3DSurface9> output;
        if (hash == 0x09770847 && SUCCEEDED(host->GetTexture(0, &source)) && source.Get() == inputs.motion_output.Get()
            && SUCCEEDED(host->GetRenderTarget(0, &output))) output->GetContainer(IID_PPV_ARGS(&inputs.transferred));
        inputs.motion_output.Reset();
      }
      capture->Capture(list, hash, count, indexed,
                       device == uploads.device && !uploads.mapped ? uploads.stride : 0,
                       std::span(uploads.vertices.bytes).first(uploads.vertices.size),
                       std::span(uploads.indexes.bytes).first(indexed && uploads.indexes_bound ? uploads.indexes.size : 0));
    }
  }
  uploads = {};
}

void ReplayUI(reshade::api::command_list* list, uint32_t count, uint32_t first, std::optional<int32_t> base) {
  auto* device = list->get_device();
  if (device->get_api() != reshade::api::device_api::d3d9) return;
  auto* capture = device->get_private_data<DofCapture>();
  if (!capture || !capture->ui.target) return;
  switch (renodx::utils::state::GetCurrentShaderHash(list, reshade::api::pipeline_stage::pixel_shader)) {
    case 0xD7D7206E: case 0xD2BD870E: case 0x61C22714: case 0xBEAA56F6: break;
    default: return;
  }
  auto& ui = capture->ui;
  auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
  Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
  if (FAILED(host->GetRenderTarget(0, &target)) || target != ui.target) return;
  for (DWORD i = 1; i < 4; ++i) {
    Microsoft::WRL::ComPtr<IDirect3DSurface9> other;
    if (SUCCEEDED(host->GetRenderTarget(i, &other)) && other) return;
  }
  DWORD mask, blend, z, write, stencil;
  if (FAILED(host->GetRenderState(D3DRS_COLORWRITEENABLE, &mask))
      || FAILED(host->GetRenderState(D3DRS_ZENABLE, &z)) || FAILED(host->GetRenderState(D3DRS_ZWRITEENABLE, &write))
      || (z && write) || FAILED(host->GetRenderState(D3DRS_STENCILENABLE, &stencil)) || stencil
      || FAILED(host->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend))) return;
  DWORD src = 0, dst = 0, op = 0;
  if (blend && (FAILED(host->GetRenderState(D3DRS_SRCBLEND, &src))
                || FAILED(host->GetRenderState(D3DRS_DESTBLEND, &dst))
                || FAILED(host->GetRenderState(D3DRS_BLENDOP, &op)))) return;
  using renodx::mods::streamline::UIReplayBlend;
  const auto mode = UIReplayBlend{
      .write_mask = mask,
      .enabled = blend != 0,
      .add = op == D3DBLENDOP_ADD,
      .source_one = src == D3DBLEND_ONE,
      .source_alpha = src == D3DBLEND_SRCALPHA,
      .inverse_source_alpha_destination = dst == D3DBLEND_INVSRCALPHA,
  }.Classify();
  if (mode == UIReplayBlend::Mode::SKIP) return;

  // ReShade publishes temporary UP buffers before the real draw without binding them on the device.
  // Preserve the native stream bindings and raster bounds for the original draw.
  Microsoft::WRL::ComPtr<IDirect3DStateBlock9> saved;
  D3DVIEWPORT9 viewport;
  RECT scissor;
  if (FAILED(host->GetViewport(&viewport)) || FAILED(host->GetScissorRect(&scissor))
      || FAILED(host->CreateStateBlock(D3DSBT_ALL, &saved))) return;
  if (FAILED(host->SetRenderTarget(0, ui.coverage.Get()))) return;
  // Accumulate the fraction of the background still visible. Opaque replacements retain none.
  if (SUCCEEDED(host->SetViewport(&viewport)) && SUCCEEDED(host->SetScissorRect(&scissor))
      && SUCCEEDED(host->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_ALPHA))
      && SUCCEEDED(host->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE))
      && SUCCEEDED(host->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE))
      && SUCCEEDED(host->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD))
      && SUCCEEDED(host->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO))
      && SUCCEEDED(host->SetRenderState(D3DRS_DESTBLEND, mode == UIReplayBlend::Mode::SOURCE_OVER ? D3DBLEND_INVSRCALPHA : D3DBLEND_ZERO))
      && (!ui.vertices || SUCCEEDED(host->SetStreamSource(0, ui.vertices.Get(), ui.offset, ui.stride)))
      && (!base || !ui.indexes || SUCCEEDED(host->SetIndices(ui.indexes.Get())))) {
    if (base) list->draw_indexed(count, 1, first, *base, 0);
    else list->draw(count, 1, first, 0);
  }
  const auto restore_target = host->SetRenderTarget(0, target.Get());
  const auto restore_state = saved->Apply();
  if (FAILED(restore_target) || FAILED(restore_state)) {
    renodx::utils::log::e("Hat FG: UI replay restore failed target=", restore_target, " state=", restore_state);
    capture->ui = {};
  }
}

bool OnGeometryDraw(reshade::api::command_list* list, uint32_t count, uint32_t instances, uint32_t first, uint32_t instance) {
  if (fg_startup_proxy && instances == 1 && !instance) ReplayUI(list, count, first, std::nullopt);
  auto* device = list->get_device();
  // The post-draw callback replays this UP draw even when reconstruction is Off.
  if (device == uploads.device && instances == 1 && !first && !instance && count && uploads.stride && !uploads.mapped
      && uploads.vertices.size == uint64_t(count) * uploads.stride) {
    const auto hash = renodx::utils::state::GetCurrentShaderHash(list, reshade::api::pipeline_stage::pixel_shader);
    auto* capture = device->get_private_data<DofCapture>();
    if (capture && (hash == 0xE9ADC9F0 || hash == 0x308A823E)) {
      auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
      const HRESULT hr = host->SetStreamSource(0, reinterpret_cast<IDirect3DVertexBuffer9*>(uploads.vertices.resource.handle), 0, uploads.stride);
      capture->final_up_stream = SUCCEEDED(hr);
      if (FAILED(hr)) renodx::utils::log::e("Hat DLAA: failed to bind final draw vertex stream hr=", hr);
    }
  }
  if (!dlaa_requested.load() && !IsFrameGenerationEnabled()) {
    uploads = {};
    return false;
  }
  CaptureGeometry(list, false, instances == 1 && !first && !instance ? count : 0);
  return false;
}

bool OnGeometryDrawIndexed(reshade::api::command_list* list, uint32_t count, uint32_t instances, uint32_t first, int32_t base, uint32_t instance) {
  if (!dlaa_requested.load() && !IsFrameGenerationEnabled()) {
    uploads = {};
    return false;
  }
  if (fg_startup_proxy && instances == 1 && !instance) ReplayUI(list, count, first, base);
  CaptureGeometry(list, true, instances == 1 && !first && !base && !instance ? count : 0);
  auto* device = list->get_device();
  if (device->get_api() != reshade::api::device_api::d3d9 || instances != 1 || instance != 0) return false;
  const auto hash = renodx::utils::state::GetCurrentShaderHash(list, reshade::api::pipeline_stage::pixel_shader);
  switch (hash) {
    case 0x62615462: case 0x60F58523: case 0x265A7A65: case 0xEB6FA79C:
    case 0x84B9B64E: case 0x4DEB9709: case 0x23026043: case 0x386E9AF3: break;
    default: return false;
  }
  auto* capture = device->get_private_data<DofCapture>();
  if (!capture) return false;
  auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
  Microsoft::WRL::ComPtr<IDirect3DSurface9> packed_surface, occupied;
  Microsoft::WRL::ComPtr<IDirect3DTexture9> packed;
  Microsoft::WRL::ComPtr<IDirect3DPixelShader9> original;
  D3DSURFACE_DESC desc{};
  DWORD blend = 0, mask = 0;
  bool drawn = false;
  const HRESULT hr = [&]() -> HRESULT {
    HRESULT result = host->GetRenderTarget(0, &packed_surface);
    if (FAILED(result)) return result;
    result = packed_surface->GetDesc(&desc);
    if (FAILED(result)) return result;
    if (desc.Format != D3DFMT_A8R8G8B8 || desc.MultiSampleType != D3DMULTISAMPLE_NONE) return S_FALSE;
    result = packed_surface->GetContainer(IID_PPV_ARGS(&packed));
    if (FAILED(result)) return result;
    result = host->GetRenderTarget(1, &occupied);
    if (result != D3DERR_NOTFOUND) return SUCCEEDED(result) ? S_FALSE : result;
    result = host->GetRenderState(D3DRS_ALPHABLENDENABLE, &blend);
    if (FAILED(result) || blend) return FAILED(result) ? result : S_FALSE;
    result = host->GetRenderState(D3DRS_COLORWRITEENABLE1, &mask);
    if (FAILED(result)) return result;
    result = host->GetPixelShader(&original);
    if (FAILED(result) || !original) return FAILED(result) ? result : S_FALSE;
    const auto snapshot = renodx::utils::state::GetSnapshot(list);
    if (!snapshot || snapshot->GetPrimitiveTopology() != reshade::api::primitive_topology::triangle_list || !count || count % 3) return S_FALSE;
    Microsoft::WRL::ComPtr<IDirect3DVertexBuffer9> vertices;
    UINT offset = 0, stride = 0;
    result = host->GetStreamSource(0, &vertices, &offset, &stride);
    if (FAILED(result) || !vertices || !stride || base < 0) return FAILED(result) ? result : S_FALSE;
    D3DVERTEXBUFFER_DESC vb{};
    result = vertices->GetDesc(&vb);
    if (FAILED(result)) return result;
    if (offset >= vb.Size || UINT(base) >= (vb.Size - offset) / stride) return S_FALSE;
    D3DVIEWPORT9 viewport{};
    result = host->GetViewport(&viewport);
    if (FAILED(result)) return result;
    auto& shader = capture->velocity_mrt[hash];
    if (!shader) {
      UINT bytes = 0;
      result = original->GetFunction(nullptr, &bytes);
      if (FAILED(result)) return result;
      if (bytes < 16 * sizeof(DWORD) || bytes % sizeof(DWORD)) return D3DERR_INVALIDCALL;
      std::vector<DWORD> code(bytes / sizeof(DWORD));
      result = original->GetFunction(code.data(), &bytes);
      if (FAILED(result)) return result;
      // These eight producers keep unnormalized XY in r0 until their final CMP, MAD, MOV.
      // Add a second output before the CMP; retain all material kills and the packed oC0.
      auto tail = code.end() - 14;
      if (code.front() != D3DPS_VERSION(3, 0) || tail[0] != 0x04000058 || tail[1] != 0x80230000
          || tail[3] != 0x80E40000 || tail[5] != 0x04000004 || tail[6] != 0x80230800
          || tail[7] != 0x80E40000 || tail[8] != tail[9] || tail[10] != 0x02000001
          || tail[11] != 0x800C0800 || tail[13] != D3DSIO_END) return D3DERR_INVALIDCALL;
      const DWORD half = tail[8];
      code.insert(tail, {0x02000001, 0x80030801, 0x80E40000,  // mov oC1.xy, r0
                         0x03000002, 0x800C0801, half, half}); // add oC1.zw, half, half
      if (hash == 0x62615462) {
        // The rigid producer retains current projection jitter after its blur scale is decoded.
        code.insert(code.end() - 14, {0x02000001, 0x80040801, 0xA00000DF});
        code.insert(code.begin() + 1, {0x05000051, 0xA00F00DF, 0x40400000, 0, 0, 0});
      } else if (hash == 0x23026043) {
        // Save signed displacement before the character material scales it for motion blur.
        constexpr DWORD scale_mul[] = {0x03000005, 0x802F0000, 0x80E40000, 0xA0E40012};
        auto at = std::search(code.begin(), code.end(), std::begin(scale_mul), std::end(scale_mul));
        if (at == code.end()) return D3DERR_INVALIDCALL;
        code.insert(at, {0x03000002, 0x8003001F, 0x80E40000, 0x80EE0000,
                         0x03000009, 0x8004001F, 0xA0E40012, 0xA0E40012});
        // When scale is zero, publish unscaled XY with tag 2; otherwise retain scaled XY and tag 1.
        code.insert(code.end() - 14, {0x04000058, 0x80030801, 0x81AA001F, 0x80E4001F, 0x80E40000,
                                     0x04000058, 0x80040801, 0x81AA001F, 0xA00000DF, 0xA05500DF});
        code.insert(code.begin() + 1, {0x05000051, 0xA00F00DF, 0x40000000, 0x3F800000, 0, 0});
      }
      result = host->CreatePixelShader(code.data(), &shader);
      if (FAILED(result)) return result;
    }
    if (capture->packed_target.Get() != packed.Get()) {
      Microsoft::WRL::ComPtr<IDirect3DTexture9> texture;
      Microsoft::WRL::ComPtr<IDirect3DSurface9> target;
      result = host->CreateTexture(desc.Width, desc.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &texture, nullptr);
      if (FAILED(result)) return result;
      result = texture->GetSurfaceLevel(0, &target);
      if (FAILED(result)) return result;
      capture->raw_velocity = std::move(texture);
      capture->raw_target = std::move(target);
      capture->packed_target = packed;
      capture->raw_written = false;
      capture->final_inputs = {};
    }
    if (!capture->raw_written) {
      result = host->ColorFill(capture->raw_target.Get(), nullptr, 0);
      if (FAILED(result)) return result;
    }
    result = host->SetRenderTarget(1, capture->raw_target.Get());
    if (FAILED(result)) return result;
    result = host->SetRenderState(D3DRS_COLORWRITEENABLE1, 0xf);
    if (SUCCEEDED(result)) result = host->SetViewport(&viewport);
    if (SUCCEEDED(result)) result = host->SetPixelShader(shader.Get());
    if (SUCCEEDED(result)) {
      result = host->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, base, 0, (vb.Size - offset) / stride - UINT(base), first, count / 3);
      drawn = SUCCEEDED(result);
      if (drawn) capture->raw_written = true;
    }
    const HRESULT restore_shader = host->SetPixelShader(original.Get());
    const HRESULT restore_mask = host->SetRenderState(D3DRS_COLORWRITEENABLE1, mask);
    const HRESULT restore_target = host->SetRenderTarget(1, nullptr);
    const HRESULT restore_viewport = host->SetViewport(&viewport);
    if (FAILED(restore_shader)) return restore_shader;
    if (FAILED(restore_mask)) return restore_mask;
    if (FAILED(restore_viewport)) return restore_viewport;
    return FAILED(restore_target) ? restore_target : result;
  }();
  if (capture->raw_result != hr) {
    capture->raw_result = hr;
    if (FAILED(hr)) renodx::utils::log::e("Hat raw velocity MRT failed: ", hr);
    else renodx::utils::log::i("Hat raw velocity MRT draw: hr=", hr, " producer=", hash);
  }
  return drawn;
}

renodx::mods::streamline::HudlessInput GetHudlessSource() {
  const std::shared_lock lock(reconstruction_mutex);
  if (!reconstruction || !reconstruction->pending || !IsFrameGenerationEnabled()) return {};
  return {.device = reconstruction->output_device,
          .resource = {reinterpret_cast<uintptr_t>(reconstruction->pending->hudless.Get())}};
}

void OnReconstructionDeviceCreated(reshade::api::device* output_device, ID3D12Device*) {
  const std::unique_lock lock(reconstruction_mutex);
  // A previous backend may still own inputs if its destruction fence failed.
  if (reconstruction && !reconstruction->TryShutdown()) return;
  // Keep NGX descriptor heaps and private command lists on the device used by Streamline.
  const auto result = reconstruction.emplace().Initialize(
      reinterpret_cast<ID3D12Device*>(static_cast<uintptr_t>(output_device->get_native())),
      renodx::utils::path::GetExecutableBasePath().c_str());
  reconstruction->output_device = output_device;
  reconstruction_available.store(NVSDK_NGX_SUCCEED(result), std::memory_order_relaxed);
  if (NVSDK_NGX_FAILED(result)) {
    renodx::utils::log::e("Hat DLAA: NGX initialization failed: ", static_cast<unsigned int>(result));
  }
}

void OnReconstructionDeviceDestroy() {
  const std::unique_lock lock(reconstruction_mutex);
  previous_frame_used_dlaa.store(false);
  reconstruction_available.store(false, std::memory_order_relaxed);
  if (reconstruction && reconstruction->TryShutdown()) reconstruction.reset();
}
#endif

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .binding = &current_settings_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .label = "Settings Mode",
        .labels = {"Simple", "Intermediate", "Advanced"},
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 3.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    &output::mode,
    output::peak.get(),
    output::game.get(),
    output::ui.get(),
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Gamma Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"Off", "2.2", "BT.1886"},
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWorkingColorSpace",
        .binding = &shader_injection.tone_map_working_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Working Color Space",
        .section = "Tone Mapping",
        .labels = {"BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueProcessor",
        .binding = &shader_injection.tone_map_hue_processor,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Processor",
        .section = "Tone Mapping",
        .tooltip = "Selects hue processor",
        .labels = {"OKLab", "ICtCp", "darkTable UCS"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 100.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Hue retention strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &shader_injection.tone_map_hue_shift,
        .default_value = 50.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampColorSpace",
        .binding = &shader_injection.tone_map_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Color Space",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampPeak",
        .binding = &shader_injection.tone_map_clamp_peak,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Peak",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type == 3; },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeScene",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Scene Grading",
        .section = "Color Grading",
        .tooltip = "Scene grading as applied by the game",
        .max = 100.f,
        .is_enabled = []() { return shader_injection.tone_map_type > 0; },
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Custom Color Space",
        .section = "Display Output",
        .tooltip = "Selects output color space"
                   "\nUS Modern for BT.709 D65."
                   "\nJPN Modern for BT.709 D93."
                   "\nUS CRT for BT.601 (NTSC-U)."
                   "\nJPN CRT for BT.601 ARIB-TR-B9 D93 (NTSC-J)."
                   "\nDefault: US CRT",
        .labels = {
            "US Modern",
            "JPN Modern",
            "US CRT",
            "JPN CRT",
        },
        .is_visible = []() { return settings[0]->GetValue() >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "IntermediateDecoding",
        .binding = &shader_injection.intermediate_encoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Intermediate Encoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) {
            if (value == 0) return shader_injection.gamma_correction + 1.f;
            return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Swapchain Decoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .parse = [](float value) {
            if (value == 0) return shader_injection.intermediate_encoding;
            return value - 1.f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainGammaCorrection",
        .binding = &shader_injection.swap_chain_gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Gamma Correction",
        .section = "Display Output",
        .labels = {"None", "2.2", "2.4"},
        .is_enabled = []() { return shader_injection.tone_map_type >= 1; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
};

const std::unordered_map<std::string, reshade::api::format> UPGRADE_TARGETS = {
    {"R8G8B8A8_TYPELESS", reshade::api::format::r8g8b8a8_typeless},
    {"B8G8R8A8_TYPELESS", reshade::api::format::b8g8r8a8_typeless},
    {"R8G8B8A8_UNORM", reshade::api::format::r8g8b8a8_unorm},
    {"B8G8R8A8_UNORM", reshade::api::format::b8g8r8a8_unorm},
    {"R8G8B8A8_SNORM", reshade::api::format::r8g8b8a8_snorm},
    {"R8G8B8A8_UNORM_SRGB", reshade::api::format::r8g8b8a8_unorm_srgb},
    {"B8G8R8A8_UNORM_SRGB", reshade::api::format::b8g8r8a8_unorm_srgb},
    {"R10G10B10A2_TYPELESS", reshade::api::format::r10g10b10a2_typeless},
    {"R10G10B10A2_UNORM", reshade::api::format::r10g10b10a2_unorm},
    {"B10G10R10A2_UNORM", reshade::api::format::b10g10r10a2_unorm},
    {"R11G11B10_FLOAT", reshade::api::format::r11g11b10_float},
    {"R16G16B16A16_TYPELESS", reshade::api::format::r16g16b16a16_typeless},
};

void OnPresetOff() {
#ifdef _WIN64
  renodx::utils::settings::UpdateSetting("DlaaEnabled", 0.f);
  renodx::utils::settings::UpdateSetting("DlssFrameGeneration", 0.f);
#endif
  //   renodx::utils::settings::UpdateSetting("toneMapType", 0.f);
  //   renodx::utils::settings::UpdateSetting("toneMapPeakNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGameNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapUINits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGammaCorrection", 0);
  //   renodx::utils::settings::UpdateSetting("colorGradeExposure", 1.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeHighlights", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeShadows", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeContrast", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeSaturation", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTStrength", 100.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTScaling", 0.f);
}

const auto UPGRADE_TYPE_NONE = 0.f;
const auto UPGRADE_TYPE_OUTPUT_SIZE = 1.f;
const auto UPGRADE_TYPE_OUTPUT_RATIO = 2.f;
const auto UPGRADE_TYPE_ANY = 3.f;

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX (Generic)";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
#ifdef _WIN64
  if (fdw_reason == DLL_PROCESS_DETACH && lpv_reserved != nullptr) return TRUE;
#endif
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        // while (!IsDebuggerPresent()) Sleep(100);

        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::allow_multiple_push_constants = true;
        renodx::mods::shader::constant_buffer_offset = 50 * 4;

        renodx::mods::swapchain::expected_constant_buffer_index = 13;
        renodx::mods::swapchain::expected_constant_buffer_space = 50;
        renodx::mods::swapchain::SetUseHDR10();
        renodx::mods::swapchain::prevent_full_screen = false;
        renodx::mods::swapchain::force_screen_tearing = false;
        renodx::mods::swapchain::use_resource_cloning = true;
        renodx::mods::swapchain::use_device_proxy = true;
        renodx::mods::swapchain::ignored_window_class_names = {
            "SplashScreenClass",
        };
        renodx::mods::swapchain::swap_chain_proxy_shaders = {
            {
                reshade::api::device_api::d3d11,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx11,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx11,
                },
            },
            {
                reshade::api::device_api::d3d12,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx12,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx12,
                },
            },
        };

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Force Borderless",
              .section = "Display Output",
              .tooltip = "Forces fullscreen to be borderless for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::force_borderless = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::force_borderless = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainPreventFullscreen",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Prevent Fullscreen",
              .section = "Display Output",
              .tooltip = "Prevent exclusive fullscreen for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::prevent_full_screen = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::prevent_full_screen = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }


        for (const auto& [key, format] : UPGRADE_TARGETS) {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "Upgrade_" + key,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = key,
              .section = "Resource Upgrades",
              .labels = {
                  "Off",
                  "Output size",
                  "Output ratio",
                  "Any size",
              },
              .is_global = true,
              .is_visible = []() { return settings[0]->GetValue() >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          settings.push_back(setting);

          auto value = setting->GetValue();
          if (value > 0) {
            renodx::mods::swapchain::swap_chain_upgrade_targets.push_back({
                .old_format = format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .ignore_size = (value == UPGRADE_TYPE_ANY),
                .use_resource_view_cloning = true,
                .aspect_ratio = static_cast<float>((value == UPGRADE_TYPE_OUTPUT_RATIO)
                                                       ? renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER
                                                       : renodx::mods::swapchain::SwapChainUpgradeTarget::ANY),
                .usage_include = reshade::api::resource_usage::render_target,
            });
            std::stringstream s;
            s << "Applying user resource upgrade for ";
            s << format << ": " << value;
            reshade::log::message(reshade::log::level::info, s.str().c_str());
          }
        }

#ifdef _WIN64
        auto dlaa_settings = renodx::mods::dlss::reconstruction::CreateDlaaSettings(&dlaa_setting, &dlaa_model_setting, &requested_preset);
        dlaa_settings[0]->parse = [](float value) {
          if (value == 0.f) previous_frame_used_dlaa.store(false);
          dlaa_requested.store(value == 1.f);
          return value;
        };
        settings.insert(settings.end(), dlaa_settings.begin(), dlaa_settings.end());
        auto fg_settings = renodx::mods::dlss::CreateFrameGenerationSettings(&fg_request, true);
        fg_settings.back()->on_draw = [draw_status = fg_settings.back()->on_draw]() {
          if (fg_request.IsRequested() && !fg_startup_proxy) {
            ImGui::TextUnformatted("Frame Generation: Restart required");
            return false;
          }
          return draw_status();
        };
        settings.insert(settings.end(), fg_settings.begin(), fg_settings.end());
#endif
        initialized = true;
      }

      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
#ifdef _WIN64
  const auto init_capture = +[](reshade::api::device* device) {
    if (device->get_api() == reshade::api::device_api::d3d9) {
      device->create_private_data<DofCapture>();
      (void)hatintime::projection_jitter::TryAttach();
    }
  };
  const auto destroy_capture = +[](reshade::api::device* device) {
    if (device->get_api() == reshade::api::device_api::d3d9) {
      if (auto* capture = device->get_private_data<DofCapture>()) capture->ReleaseMotion(device);
      device->destroy_private_data<DofCapture>();
    }
    if (uploads.device == device) uploads = {};
  };
  const auto end_frame = +[](reshade::api::command_queue* queue, reshade::api::swapchain* chain, const reshade::api::rect* src, const reshade::api::rect* dst, uint32_t, const reshade::api::rect*) {
    auto* device = queue->get_device();
    if (device->get_api() != reshade::api::device_api::d3d9) return;
    if (auto* capture = device->get_private_data<DofCapture>()) {
      if (!src) {
        const auto desc = device->get_resource_desc(chain->get_current_back_buffer());
        capture->view_width = desc.texture.width;
        capture->view_height = desc.texture.height;
      } else if (!dst && !src->left && !src->top && src->right > 0 && src->bottom > 0) {
        capture->view_width = src->right;
        capture->view_height = src->bottom;
      } else {
        capture->view_width = capture->view_height = 0;
      }
      if (fg_startup_proxy) {
        const std::unique_lock lock(reconstruction_mutex);
        if (reconstruction && reconstruction->pending) {
          auto& recording = *reconstruction;
          if (recording.pending_temporal.frame_index != projection_generation
              || !renodx::utils::device_proxy::IsSelectedHostSwapchain(chain)) {
            recording.pending = nullptr;
          } else if (capture->ui.target && reinterpret_cast<uintptr_t>(recording.frame.host_device) == device->get_native()) {
            auto& slot = *recording.pending;
            const auto hr = [&]() -> HRESULT {
              auto result = recording.WaitForHost();
              if (FAILED(result)) return result;
              if (!recording.opacity_pipeline) {
                const D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline = {
                    .pRootSignature = recording.root.Get(),
                    .CS = {__streamline_ui_retained_to_opacity.data(), __streamline_ui_retained_to_opacity.size()}};
                result = recording.device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(&recording.opacity_pipeline));
                if (FAILED(result)) return result;
              }
              if (!slot.opacity) {
                auto texture = slot.depth->GetDesc();
                texture.Format = DXGI_FORMAT_R8_UNORM;
                const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT, .CreationNodeMask = 1, .VisibleNodeMask = 1};
                result = recording.device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture,
                    D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&slot.opacity));
                if (FAILED(result)) return result;
              }
              result = recording.Begin({});
              if (FAILED(result)) return result;
              auto* coverage = recording.frame.color.modern.Get();
              auto descriptor = recording.descriptors->GetCPUDescriptorHandleForHeapStart();
              const auto stride = recording.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
              recording.device->CreateShaderResourceView(coverage, nullptr, descriptor);
              descriptor.ptr += 2 * stride;
              recording.device->CreateUnorderedAccessView(slot.opacity.Get(), nullptr, nullptr, descriptor);
              recording.Transition(coverage, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE);
              recording.Transition(slot.opacity.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
              auto* commands = recording.commands.Get();
              commands->SetDescriptorHeaps(1, recording.descriptors.GetAddressOf());
              commands->SetComputeRootSignature(recording.root.Get());
              commands->SetPipelineState(recording.opacity_pipeline.Get());
              commands->SetComputeRootDescriptorTable(0, recording.descriptors->GetGPUDescriptorHandleForHeapStart());
              commands->Dispatch((recording.frame.width + 7u) / 8u, (recording.frame.height + 7u) / 8u, 1);
              recording.Transition(slot.opacity.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON);
              recording.Transition(coverage, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_COMMON);
              return recording.SubmitAndWait();
            }();
            slot.opacity_ready = SUCCEEDED(hr);
            if (FAILED(hr)) renodx::utils::log::e("Hat FG: UI opacity extraction failed hr=", hr);
          }
        }
        capture->ui = {};
      }
      hatintime::projection_jitter::SetRenderSize(capture->view_width, capture->view_height);
      capture->passes.clear();
      capture->raw_written = false;
      capture->previous_camera = std::exchange(capture->scene_camera, {});
      capture->scene_projection.reset();
      capture->final_inputs = {};
      previous_frame_used_dlaa.store(std::exchange(capture->used_dlaa_this_frame, false) && dlaa_requested.load());
      capture->saw_scene_shader = false;
      hatintime::projection_jitter::SetFrameGeneration(projection_generation++);
    }
    if (uploads.device == device) uploads = {};
  };
  if (fdw_reason == DLL_PROCESS_ATTACH) {
      for (auto hash : {0xE9ADC9F0u, 0x308A823Eu}) {
      auto& final_shader = custom_shaders.at(hash);
      final_shader.on_draw = [hash](reshade::api::command_list* list) {
        auto* device = list->get_device();
        if (device->get_api() != reshade::api::device_api::d3d9) return true;
        auto* capture = device->get_private_data<DofCapture>();
        if (!capture || capture->final_inputs.final_hash != hash || !capture->final_inputs.transferred || !capture->final_inputs.resolved || !dlaa_requested.load()) return true;
        auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
        Microsoft::WRL::ComPtr<IDirect3DBaseTexture9> scene, filtered;
        if (SUCCEEDED(host->GetTexture(0, &scene)) && scene.Get() == capture->final_inputs.scene.Get()
            && SUCCEEDED(host->GetTexture(hash == 0x308A823E ? 4 : 3, &filtered)) && filtered.Get() == capture->final_inputs.transferred.Get()
            && SUCCEEDED(host->SetTexture(0, capture->final_inputs.resolved.Get()))) capture->restore_scene = std::move(scene);
        return true;
      };
      final_shader.on_drawn = [](reshade::api::command_list* list) {
        auto* device = list->get_device();
        if (device->get_api() != reshade::api::device_api::d3d9) return;
        auto* capture = device->get_private_data<DofCapture>();
        if (!capture) return;
        auto* host = reinterpret_cast<IDirect3DDevice9*>(static_cast<uintptr_t>(device->get_native()));
        if (capture->final_up_stream) {
          const HRESULT clear = host->SetStreamSource(0, nullptr, 0, 0);
          if (FAILED(clear)) renodx::utils::log::e("Hat DLAA: failed to clear UP stream hr=", clear);
          capture->final_up_stream = false;
        }
        if (IsFrameGenerationEnabled()) {
          const std::unique_lock lock(reconstruction_mutex);
          if (reconstruction) {
            reconstruction->pending = nullptr;
            if (capture->temporal.frame_index == projection_generation) {
              const auto hr = reconstruction->CaptureHudless(host, capture->temporal, shader_injection,
                                                            {__prepare_fg.data(), __prepare_fg.size()});
              if (FAILED(hr)) renodx::utils::log::e("Hat FG: HUD-less capture failed hr=", hr);
              capture->ui = {};
              if (hr == S_OK && fg_request.CopyOptions().ui_recomposition) {
                // The private queue has finished encoding the scene. Reuse its shared surface until Present.
                auto& ui = capture->ui;
                HRESULT result = host->GetRenderTarget(0, &ui.target);
                if (SUCCEEDED(result)) result = reconstruction->frame.color.host->GetSurfaceLevel(0, &ui.coverage);
                if (SUCCEEDED(result)) result = host->ColorFill(ui.coverage.Get(), nullptr, 0xffffffff);
                if (FAILED(result)) {
                  renodx::utils::log::e("Hat FG: UI coverage initialization failed hr=", result);
                  ui = {};
                }
              }
            }
          }
        }
        if (!capture->restore_scene) return;
        capture->used_dlaa_this_frame = true;
        const HRESULT hr = host->SetTexture(0, capture->restore_scene.Get());
        capture->restore_scene.Reset();
        capture->final_inputs = {};
        if (FAILED(hr)) renodx::utils::log::e("Hat DLAA: failed to restore final scene texture hr=", hr);
      };
      }
      renodx::utils::state::use_snapshot = true;
      fg_startup_proxy = fg_request.IsRequested();
      renodx::mods::swapchain::v2::RequireOutputDevice(reshade::api::device_api::d3d9, reshade::api::device_api::d3d12, fg_startup_proxy);
  } else if (fdw_reason == DLL_PROCESS_DETACH) {
    renodx::utils::device_proxy::UnregisterD3D12DeviceCreatedCallback(OnReconstructionDeviceCreated);
    renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(OnReconstructionDeviceDestroy);
    OnReconstructionDeviceDestroy();
    if (fg_startup_proxy) {
      renodx::mods::streamline::UnregisterHudlessSourceCallback(GetHudlessSource);
      renodx::mods::streamline::Use(fdw_reason);
    }
  }
  if (fdw_reason == DLL_PROCESS_ATTACH || fdw_reason == DLL_PROCESS_DETACH) {
    hatintime::projection_jitter::Use(fdw_reason, lpv_reserved, {
        .is_temporal_processing_enabled = +[] { return dlaa_requested.load() || IsFrameGenerationEnabled(); },
        .is_jitter_enabled = +[] { return dlaa_requested.load() && reconstruction_available.load(std::memory_order_relaxed)
                                         && previous_frame_used_dlaa.load(std::memory_order_relaxed); },
    });
    const auto event = [&]<reshade::addon_event E>(auto callback) {
      if (fdw_reason == DLL_PROCESS_ATTACH) reshade::register_event<E>(callback);
      else reshade::unregister_event<E>(callback);
    };
    event.operator()<reshade::addon_event::init_device>(init_capture);
    event.operator()<reshade::addon_event::destroy_device>(destroy_capture);
    event.operator()<reshade::addon_event::destroy_command_queue>(+[](reshade::api::command_queue* queue) {
      auto* device = queue->get_device();
      if (device->get_api() != reshade::api::device_api::d3d9) return;
      const std::unique_lock lock(reconstruction_mutex);
      if (!reconstruction) return;
      auto& frame = reconstruction->frame;
      if (reinterpret_cast<uintptr_t>(frame.host_device) != device->get_native()) return;
      // D3D9 fires this event before Reset. Release DEFAULT-pool references even for a same-size reset;
      // the modern allocations remain owned until CaptureFrame checks the D3D12 fence.
      frame.host_device = nullptr;
      frame.ready.Reset();
      frame.resolved.Reset();
      frame.color.host.Reset();
      frame.motion.host.Reset();
      frame.copyback.host.Reset();
      reconstruction->pending = nullptr;
      reconstruction->captured_frame.reset();
      reconstruction->last_resolved_frame.reset();
    });
    event.operator()<reshade::addon_event::destroy_swapchain>(+[](reshade::api::swapchain* chain, bool) {
      auto* device = chain->get_device();
      if (device->get_api() != reshade::api::device_api::d3d9) return;
      if (auto* capture = device->get_private_data<DofCapture>()) {
        capture->passes.clear();
        capture->ReleaseMotion(device);
        capture->width = capture->height = 0;
        capture->view_width = capture->view_height = 0;
        capture->used_dlaa_this_frame = false;
        previous_frame_used_dlaa.store(false, std::memory_order_relaxed);
        capture->final_inputs = {};
        capture->restore_scene.Reset();
        capture->scene_camera = {};
        capture->previous_camera = {};
        capture->temporal = {};
        capture->ui = {};
        capture->scene_projection.reset();
        capture->saw_scene_shader = false;
        hatintime::projection_jitter::SetRenderSize(0, 0);
        hatintime::projection_jitter::SetFrameGeneration(projection_generation++);
        capture->packed_target.Reset();
        capture->raw_target.Reset();
        capture->raw_velocity.Reset();
        capture->raw_written = false;
      }
    });
    event.operator()<reshade::addon_event::map_buffer_region>(OnGeometryMap);
    event.operator()<reshade::addon_event::unmap_buffer_region>(OnGeometryUnmap);
    event.operator()<reshade::addon_event::bind_vertex_buffers>(OnGeometryVertices);
    event.operator()<reshade::addon_event::bind_index_buffer>(OnGeometryIndexes);
    event.operator()<reshade::addon_event::draw>(OnGeometryDraw);
    event.operator()<reshade::addon_event::draw_indexed>(OnGeometryDrawIndexed);
    event.operator()<reshade::addon_event::present>(end_frame);
  }
#endif
  output::Use<shader_injection, reshade::api::device_api::d3d9>(fdw_reason);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
#ifdef _WIN64
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    renodx::utils::device_proxy::RegisterD3D12DeviceCreatedCallback(OnReconstructionDeviceCreated);
    renodx::utils::device_proxy::RegisterBeforeDestroyCallback(OnReconstructionDeviceDestroy);
    if (fg_startup_proxy) {
      renodx::mods::streamline::RegisterHudlessSourceCallback(GetHudlessSource);
      renodx::mods::streamline::Use(fdw_reason, {.frame_generation = {
          .enabled = true,
          .host = {.project_id = "fe7504e1-1c36-4db2-b6e7-f4dc77696c91", .engine_version = "UE3-HatInTime",
                   .log_label = "Hat Streamline", .load_debug_ui = false},
          .get_frame = [] {
            const std::unique_lock lock(reconstruction_mutex);
            renodx::mods::streamline::FrameInput input{.options = fg_request.CopyOptions()};
            if (!reconstruction || !reconstruction->pending) return input;
            if (!reconstruction->presenting_queue) {
              renodx::utils::device_proxy::AccessD3D12Context([](reshade::api::command_queue* queue, ID3D12Device*, ID3D12CommandQueue* execution) {
                if (queue->get_device() == reconstruction->output_device) reconstruction->presenting_queue = execution;
              });
              if (!reconstruction->presenting_queue) return input;
            }
            auto& slot = *reconstruction->pending;
            input.device = reconstruction->output_device;
            input.temporal = reconstruction->pending_temporal;
            input.depth = {reinterpret_cast<uintptr_t>(slot.depth.Get())};
            input.motion_vectors = {reinterpret_cast<uintptr_t>(slot.motion.Get())};
            if (input.options.ui_recomposition && slot.opacity_ready) {
              input.ui_alpha = {reinterpret_cast<uintptr_t>(slot.opacity.Get())};
            }
            input.capture_frame_index = input.temporal.frame_index;
            input.ready = true;
            slot.retained_frame = static_cast<uint32_t>(input.temporal.frame_index);
            return input;
          },
          .on_frame_submitted = [](bool, bool, bool retained) {
            const std::unique_lock lock(reconstruction_mutex);
            if (!reconstruction || !reconstruction->pending) return;
            if (!retained) reconstruction->pending->retained_frame.reset();
            reconstruction->pending = nullptr;
          },
          .on_frame_completed = [](const renodx::utils::dlss::frame_generation::InputCompletion& completion) {
            const std::unique_lock lock(reconstruction_mutex);
            if (!reconstruction) return;
            for (auto& slot : reconstruction->slots) {
              if (slot.retained_frame == completion.frame_index) {
                slot.completion = completion;
                break;
              }
            }
          },
      }});
    }
  }
#endif
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  if (fdw_reason == DLL_PROCESS_DETACH) reshade::unregister_addon(h_module);
  return TRUE;
}

#pragma once

#include <d3d9.h>
#include <wrl/client.h>

#include <array>
#include <cstdint>
#include <type_traits>

#include <include/reshade.hpp>

#include "../../utils/command_action.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/resource_upgrade.hpp"
#include "../../utils/state.hpp"
#include "./shared.h"

namespace re5_scene_hud {

using Microsoft::WRL::ComPtr;
namespace action = renodx::utils::command_action;
namespace api = reshade::api;

constexpr DWORD SCENE_SAMPLER = 12;
constexpr std::array<D3DSAMPLERSTATETYPE, 6> SAMPLER_STATES = {
    D3DSAMP_ADDRESSU,
    D3DSAMP_ADDRESSV,
    D3DSAMP_MINFILTER,
    D3DSAMP_MAGFILTER,
    D3DSAMP_MIPFILTER,
    D3DSAMP_SRGBTEXTURE,
};
constexpr std::array<DWORD, SAMPLER_STATES.size()> POINT_SAMPLER = {
    D3DTADDRESS_CLAMP,
    D3DTADDRESS_CLAMP,
    D3DTEXF_POINT,
    D3DTEXF_POINT,
    D3DTEXF_NONE,
    FALSE,
};

struct FinalOutputBinding {
  float* scene_hud_split = nullptr;
  float* final_output_mode = nullptr;
};

struct __declspec(uuid("4a9f2d71-8c34-4e65-9b12-71c5f082a9e3")) FrameLayers {
  ComPtr<IDirect3DTexture9> scene;
  ComPtr<IDirect3DTexture9> transmission;
  ComPtr<IDirect3DSurface9> scene_surface;
  ComPtr<IDirect3DSurface9> transmission_surface;
  uint32_t width = 0;
  uint32_t height = 0;
  uint64_t scene_source_surface = 0;
  uint64_t scene_source_texture = 0;
  uint64_t hud_target_texture = 0;
  uint64_t hud_target_surface = 0;
  bool scene_graded_this_frame = false;
  bool awaiting_scene_copy = false;
  bool capturing = false;
  bool samplers_saved = false;
  bool logged_split = false;
  std::array<ComPtr<IDirect3DBaseTexture9>, 2> original_textures;
  std::array<std::array<DWORD, SAMPLER_STATES.size()>, 2> original_samplers = {};
};

inline void OnInitDevice(api::device* device) {
  if (device->get_api() == api::device_api::d3d9) {
    device->create_private_data<FrameLayers>();
  }
}

inline void OnDestroyDevice(api::device* device) {
  if (device->get_api() == api::device_api::d3d9) {
    device->destroy_private_data<FrameLayers>();
  }
}

inline void OnResetCommandList(api::command_list* cmd) {
  if (auto* layers = cmd->get_device()->get_private_data<FrameLayers>()) {
    *layers = {};
  }
}

inline void OnDestroySwapchain(api::swapchain* swapchain, bool) {
  if (swapchain == nullptr) return;
  auto* device = swapchain->get_device();
  if (device == nullptr || device->get_api() != api::device_api::d3d9) return;
  if (auto* layers = device->get_private_data<FrameLayers>()) {
    *layers = {};
  }
}

inline void OnPresent(
    api::command_queue* queue,
    api::swapchain*,
    const api::rect*,
    const api::rect*,
    uint32_t,
    const api::rect*) {
  if (auto* layers = queue->get_device()->get_private_data<FrameLayers>()) {
    layers->scene_graded_this_frame = false;
    layers->awaiting_scene_copy = false;
    layers->capturing = false;
  }
}

inline void MarkSceneRendered(api::command_list* cmd) {
  if (auto* layers = cmd->get_device()->get_private_data<FrameLayers>()) {
    layers->scene_graded_this_frame = true;
  }
}

inline void CaptureScene(api::command_list* cmd) {
  auto* device = cmd->get_device();
  auto* layers = device->get_private_data<FrameLayers>();
  if (layers == nullptr) return;

  layers->scene_graded_this_frame = true;
  layers->awaiting_scene_copy = false;
  layers->capturing = false;
  layers->hud_target_texture = 0;
  layers->hud_target_surface = 0;

  auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
  ComPtr<IDirect3DSurface9> target;
  D3DSURFACE_DESC desc = {};
  D3DVIEWPORT9 viewport = {};
  if (FAILED(native->GetRenderTarget(0, target.GetAddressOf()))
      || FAILED(target->GetDesc(&desc))
      || desc.Format != D3DFMT_A16B16G16R16F
      || desc.MultiSampleType != D3DMULTISAMPLE_NONE
      || FAILED(native->GetViewport(&viewport)) || viewport.X != 0 || viewport.Y != 0
      || viewport.Width != desc.Width || viewport.Height != desc.Height) {
    return;
  }

  if (layers->width != desc.Width || layers->height != desc.Height) {
    layers->scene_surface.Reset();
    layers->transmission_surface.Reset();
    layers->scene.Reset();
    layers->transmission.Reset();
    layers->width = 0;
    layers->height = 0;
    if (FAILED(native->CreateTexture(
            desc.Width, desc.Height, 1, D3DUSAGE_RENDERTARGET,
            desc.Format, D3DPOOL_DEFAULT, layers->scene.GetAddressOf(), nullptr))
        || FAILED(native->CreateTexture(
            desc.Width, desc.Height, 1, D3DUSAGE_RENDERTARGET,
            desc.Format, D3DPOOL_DEFAULT, layers->transmission.GetAddressOf(), nullptr))
        || FAILED(layers->scene->GetSurfaceLevel(0, layers->scene_surface.GetAddressOf()))
        || FAILED(layers->transmission->GetSurfaceLevel(0, layers->transmission_surface.GetAddressOf()))) {
      return;
    }
    layers->width = desc.Width;
    layers->height = desc.Height;
  }

  if (FAILED(native->StretchRect(target.Get(), nullptr, layers->scene_surface.Get(), nullptr, D3DTEXF_NONE))
      || FAILED(native->ColorFill(layers->transmission_surface.Get(), nullptr, D3DCOLOR_ARGB(255, 255, 255, 255)))) {
    return;
  }

  layers->scene_source_surface = reinterpret_cast<uintptr_t>(target.Get());
  ComPtr<IDirect3DTexture9> target_texture;
  if (SUCCEEDED(target->GetContainer(IID_PPV_ARGS(target_texture.GetAddressOf())))) {
    layers->scene_source_texture = reinterpret_cast<uintptr_t>(target_texture.Get());
  } else {
    layers->scene_source_texture = 0;
  }
  // RE5 renders color grading into a standalone surface (0x015A7460), then copies
  // it to texture 0x2BAB30A0 where 2D HUD/UI draws composite before final blit.
  layers->awaiting_scene_copy = true;
}

inline void TrackCopy(api::command_list* cmd, api::resource source, api::resource dest, bool full_copy) {
  auto* layers = cmd->get_device()->get_private_data<FrameLayers>();
  if (layers == nullptr || (!layers->awaiting_scene_copy && !layers->capturing)) return;

  if (const auto clone = renodx::utils::resource::upgrade::GetResourceClone(source, {.allow_create = false});
      clone.handle != 0u) {
    source = clone;
  }
  if (const auto clone = renodx::utils::resource::upgrade::GetResourceClone(dest, {.allow_create = false});
      clone.handle != 0u) {
    dest = clone;
  }

  if (layers->awaiting_scene_copy) {
    if (full_copy && (source.handle == layers->scene_source_surface || source.handle == layers->scene_source_texture)) {
      auto* object = reinterpret_cast<IDirect3DResource9*>(static_cast<uintptr_t>(dest.handle));
      if (object != nullptr && object->GetType() == D3DRTYPE_TEXTURE) {
        auto* dest_texture = static_cast<IDirect3DTexture9*>(object);
        ComPtr<IDirect3DSurface9> dest_surface;
        D3DSURFACE_DESC dest_desc = {};
        if (SUCCEEDED(dest_texture->GetSurfaceLevel(0, dest_surface.GetAddressOf()))
            && SUCCEEDED(dest_surface->GetDesc(&dest_desc))
            && dest_desc.Width == layers->width && dest_desc.Height == layers->height
            && dest_desc.Format == D3DFMT_A16B16G16R16F) {
          layers->hud_target_texture = reinterpret_cast<uintptr_t>(dest_texture);
          layers->hud_target_surface = reinterpret_cast<uintptr_t>(dest_surface.Get());
          layers->awaiting_scene_copy = false;
          layers->capturing = true;
          return;
        }
      }
    }
    layers->awaiting_scene_copy = false;
    return;
  }

  if (dest.handle == layers->hud_target_texture || dest.handle == layers->hud_target_surface) {
    layers->capturing = false;
  }
}

inline bool OnCopyResource(api::command_list* cmd, api::resource source, api::resource dest) {
  TrackCopy(cmd, source, dest, true);
  return false;
}

inline bool OnCopyTexture(
    api::command_list* cmd,
    api::resource source,
    uint32_t source_subresource,
    const api::subresource_box* source_box,
    api::resource dest,
    uint32_t dest_subresource,
    const api::subresource_box* dest_box,
    api::filter_mode) {
  auto* layers = cmd->get_device()->get_private_data<FrameLayers>();
  if (layers == nullptr || (!layers->awaiting_scene_copy && !layers->capturing)) return false;

  const auto covers_target = [&](const api::subresource_box* box) {
    return box == nullptr
           || (box->left == 0 && box->top == 0 && box->front == 0
               && box->right == layers->width && box->bottom == layers->height && box->back == 1);
  };
  TrackCopy(
      cmd,
      source,
      dest,
      source_subresource == 0 && dest_subresource == 0
          && covers_target(source_box) && covers_target(dest_box));
  return false;
}

inline bool OnClearTarget(
    api::command_list* cmd,
    api::resource_view target,
    const float[4],
    uint32_t,
    const api::rect*) {
  if (auto* layers = cmd->get_device()->get_private_data<FrameLayers>(); layers != nullptr) {
    if (const auto clone = renodx::utils::resource::upgrade::GetResourceViewClone(target, {.allow_create = false});
        clone.handle != 0u) {
      target = clone;
    }
    const auto view = target.handle & ~uint64_t{1};
    if (layers->hud_target_surface == view) {
      layers->capturing = false;
    }
    if (layers->scene_source_surface == view) {
      layers->awaiting_scene_copy = false;
    }
  }
  return false;
}

inline constexpr auto COVERAGE_ACTION = []<typename Context>(Context& context)
  requires(std::is_same_v<typename Context::ArgumentType, action::DrawArguments>
           || std::is_same_v<typename Context::ArgumentType, action::DrawIndexedArguments>)
{
  action::CallbackResult<Context> result;
  auto* device = context.cmd_list->get_device();
  auto* layers = device->template get_private_data<FrameLayers>();
  if (layers == nullptr || !layers->capturing) return result;

  auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
  ComPtr<IDirect3DSurface9> target;
  if (FAILED(native->GetRenderTarget(0, target.GetAddressOf()))) return result;

  const auto target_view = reinterpret_cast<uintptr_t>(target.Get());
  if (target_view != layers->hud_target_surface) return result;

  // All 32 XfPrim 2D UI/HUD primitive shaders from RE5's shader.arc (both
  // gXfLHDREncodeFactor.w post-process UI and .x variants). Non-UI passes
  // (such as pause-screen blurs) cleanly disable scene/HUD split.
  switch (renodx::utils::state::GetCurrentShaderHash(context.cmd_list, api::pipeline_stage::pixel_shader)) {
    case 0x361BD72Du:
    case 0xB66B183Bu:
    case 0xE2CBBCCDu:
    case 0xF118C79Cu:
    case 0x99217A04u:
    case 0x5BD1FC92u:
    case 0xFE2F60F3u:
    case 0x1CA22335u:
    case 0x85C5A63Au:
    case 0x797A21D3u:
    case 0x471FE233u:
    case 0x7D95B68Fu:
    case 0xFD5193CBu:
    case 0xA2701E4Cu:
    case 0x656E7E35u:
    case 0xDF200FCDu:
    case 0x4E4A75E7u:
    case 0x2717CE9Au:
    case 0x73B76A6Cu:
    case 0x6064113Du:
    case 0x085DACA5u:
    case 0xCAAD2A33u:
    case 0x6F53B652u:
    case 0x8DDEF594u:
    case 0x14B9709Bu:
    case 0xE806F772u:
    case 0xA3DB49FFu:
    case 0x99511D43u:
    case 0x19953807u:
    case 0x46B4B580u:
    case 0x81AAD5F9u:
    case 0x3BE4A401u:
      break;
    default:
      layers->capturing = false;
      return result;
  }

  result.post_callback = [](Context& draw, const void*) {
    auto* device = draw.cmd_list->get_device();
    auto* layers = device->template get_private_data<FrameLayers>();
    auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
    constexpr std::array<D3DRENDERSTATETYPE, 9> states = {
        D3DRS_ALPHABLENDENABLE,
        D3DRS_SRCBLEND,
        D3DRS_DESTBLEND,
        D3DRS_BLENDOP,
        D3DRS_COLORWRITEENABLE,
        D3DRS_ZENABLE,
        D3DRS_ZWRITEENABLE,
        D3DRS_STENCILENABLE,
        D3DRS_SRGBWRITEENABLE,
    };
    std::array<DWORD, states.size()> saved = {};
    for (size_t i = 0; i < states.size(); ++i) {
      if (FAILED(native->GetRenderState(states[i], &saved[i]))) {
        layers->capturing = false;
        return;
      }
    }
    const auto [blend, source, destination, operation, write, depth, depth_write, stencil, srgb] = saved;
    constexpr DWORD rgb_mask = D3DCOLORWRITEENABLE_RED | D3DCOLORWRITEENABLE_GREEN | D3DCOLORWRITEENABLE_BLUE;
    if ((write & rgb_mask) == 0) return;

    // A destination-dependent source term or a nonlinear blend cannot be separated.
    if ((write & rgb_mask) != rgb_mask || (depth && depth_write) || stencil || srgb
        || (blend && (operation != D3DBLENDOP_ADD || source == D3DBLEND_DESTALPHA
                      || source == D3DBLEND_INVDESTALPHA || source == D3DBLEND_DESTCOLOR
                      || source == D3DBLEND_INVDESTCOLOR || source == D3DBLEND_SRCALPHASAT
                      || source == D3DBLEND_BOTHSRCALPHA || source == D3DBLEND_BOTHINVSRCALPHA
                      || (destination != D3DBLEND_ZERO && destination != D3DBLEND_ONE
                          && destination != D3DBLEND_SRCALPHA && destination != D3DBLEND_INVSRCALPHA)))) {
      layers->capturing = false;
      return;
    }
    if (blend && destination == D3DBLEND_ONE) return;

    ComPtr<IDirect3DSurface9> original_target;
    ComPtr<IDirect3DSurface9> second_target;
    D3DVIEWPORT9 viewport = {};
    RECT scissor = {};
    if (FAILED(native->GetRenderTarget(0, original_target.GetAddressOf()))
        || reinterpret_cast<uintptr_t>(original_target.Get()) != layers->hud_target_surface
        || (SUCCEEDED(native->GetRenderTarget(1, second_target.GetAddressOf())) && second_target != nullptr)
        || FAILED(native->GetViewport(&viewport)) || FAILED(native->GetScissorRect(&scissor))
        || FAILED(native->SetRenderTarget(0, layers->transmission_surface.Get()))) {
      layers->capturing = false;
      return;
    }

    const DWORD dest_blend = (blend ? destination : DWORD{D3DBLEND_ZERO});
    const bool bound = SUCCEEDED(native->SetViewport(&viewport))
                       && SUCCEEDED(native->SetScissorRect(&scissor))
                       && SUCCEEDED(native->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE))
                       && SUCCEEDED(native->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO))
                       && SUCCEEDED(native->SetRenderState(D3DRS_DESTBLEND, dest_blend))
                       && SUCCEEDED(native->SetRenderState(D3DRS_BLENDOP, D3DBLENDOP_ADD))
                       && SUCCEEDED(native->SetRenderState(D3DRS_COLORWRITEENABLE, D3DCOLORWRITEENABLE_RED));
    if (bound) {
      const auto& args = draw.arguments;
      if constexpr (std::is_same_v<typename Context::ArgumentType, action::DrawArguments>) {
        draw.cmd_list->draw(args.vertex_count, args.instance_count, args.first_vertex, args.first_instance);
      } else {
        draw.cmd_list->draw_indexed(
            args.index_count, args.instance_count, args.first_index, args.vertex_offset, args.first_instance);
      }
    }
    native->SetRenderTarget(0, original_target.Get());
    native->SetViewport(&viewport);
    native->SetScissorRect(&scissor);
    for (size_t i = 0; i < 5; ++i) {
      native->SetRenderState(states[i], saved[i]);
    }
    if (!bound) {
      layers->capturing = false;
    }
  };
  return result;
};

inline void RestoreFinalSamplers(api::command_list* cmd) {
  auto* device = cmd->get_device();
  auto* layers = device->get_private_data<FrameLayers>();
  if (layers == nullptr || !layers->samplers_saved) return;

  auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
  for (DWORD i = 0; i < layers->original_textures.size(); ++i) {
    native->SetTexture(SCENE_SAMPLER + i, layers->original_textures[i].Get());
    layers->original_textures[i].Reset();
    for (size_t j = 0; j < SAMPLER_STATES.size(); ++j) {
      native->SetSamplerState(SCENE_SAMPLER + i, SAMPLER_STATES[j], layers->original_samplers[i][j]);
    }
  }
  layers->samplers_saved = false;
}

inline bool BindFinalSamplers(api::command_list* cmd) {
  auto* device = cmd->get_device();
  auto* layers = device->get_private_data<FrameLayers>();
  if (layers == nullptr || !layers->capturing) return false;

  layers->capturing = false;
  auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
  ComPtr<IDirect3DBaseTexture9> composite;
  DWORD srgb = 0;
  if (FAILED(native->GetTexture(0, composite.GetAddressOf()))
      || reinterpret_cast<uintptr_t>(composite.Get()) != layers->hud_target_texture
      || FAILED(native->GetSamplerState(0, D3DSAMP_SRGBTEXTURE, &srgb)) || srgb) {
    return false;
  }

  for (DWORD i = 0; i < layers->original_textures.size(); ++i) {
    if (FAILED(native->GetTexture(SCENE_SAMPLER + i, layers->original_textures[i].ReleaseAndGetAddressOf()))) {
      return false;
    }
    for (size_t j = 0; j < SAMPLER_STATES.size(); ++j) {
      if (FAILED(native->GetSamplerState(SCENE_SAMPLER + i, SAMPLER_STATES[j], &layers->original_samplers[i][j]))) {
        return false;
      }
    }
  }
  layers->samplers_saved = true;
  bool bound = SUCCEEDED(native->SetTexture(SCENE_SAMPLER, layers->scene.Get()))
               && SUCCEEDED(native->SetTexture(SCENE_SAMPLER + 1, layers->transmission.Get()));
  for (DWORD i = 0; i < layers->original_textures.size(); ++i) {
    for (size_t j = 0; j < SAMPLER_STATES.size(); ++j) {
      if (FAILED(native->SetSamplerState(SCENE_SAMPLER + i, SAMPLER_STATES[j], POINT_SAMPLER[j]))) {
        bound = false;
      }
    }
  }
  if (!bound) {
    RestoreFinalSamplers(cmd);
  }
  if (bound && !layers->logged_split) {
    reshade::log::message(reshade::log::level::info, "[RE5] Scene/HUD split active on final swapchain output.");
    layers->logged_split = true;
  }
  return bound;
}

inline constexpr auto FINAL_OUTPUT_ACTION = []<typename Context>(Context& context)
  requires(std::is_same_v<typename Context::ArgumentType, action::DrawArguments>
           || std::is_same_v<typename Context::ArgumentType, action::DrawIndexedArguments>)
{
  action::CallbackResult<Context> result;
  const auto& binding = context.template GetCallbackData<FinalOutputBinding>();
  if (binding.scene_hud_split == nullptr || binding.final_output_mode == nullptr) {
    return result;
  }

  *binding.scene_hud_split = 0.f;
  *binding.final_output_mode = RE5_FINAL_OUTPUT_PASSTHROUGH;

  auto* state = action::GetSwapchainState(&context);
  bool is_swapchain_target = false;
  if (state != nullptr && !state->current_render_targets.empty()) {
    renodx::utils::resource::GetLiveResourceViewInfo(
        state->current_render_targets[0],
        [&](const auto& info) {
          is_swapchain_target = info.is_swap_chain;
        });
  }
  if (!is_swapchain_target) return result;

  auto* layers = context.cmd_list->get_device()->template get_private_data<FrameLayers>();
  if (BindFinalSamplers(context.cmd_list)) {
    *binding.scene_hud_split = 1.f;
    *binding.final_output_mode = RE5_FINAL_OUTPUT_SCENE_HUD;
  } else if (layers != nullptr && layers->scene_graded_this_frame) {
    *binding.final_output_mode = RE5_FINAL_OUTPUT_SCENE;
  } else {
    *binding.final_output_mode = RE5_FINAL_OUTPUT_UI_ONLY;
  }

  result.finalize_callback = [](Context& draw, const void*) {
    RestoreFinalSamplers(draw.cmd_list);
    const auto& draw_binding = draw.template GetCallbackData<FinalOutputBinding>();
    if (draw_binding.scene_hud_split != nullptr) {
      *draw_binding.scene_hud_split = 0.f;
    }
    if (draw_binding.final_output_mode != nullptr) {
      *draw_binding.final_output_mode = RE5_FINAL_OUTPUT_PASSTHROUGH;
    }
  };
  return result;
};

}  // namespace re5_scene_hud

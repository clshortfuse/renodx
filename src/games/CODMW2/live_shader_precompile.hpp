#pragma once

#include <d3d9.h>
#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <vector>

#include <include/reshade.hpp>

namespace mw2_live_shader_precompile {

enum class SamplerType : uint8_t {
  NONE = 0,
  TEX2D = 1,
  CUBE = 2,
  VOLUME = 3,
};

struct QueuedVertexShader {
  uintptr_t device = 0;
  IDirect3DVertexShader9* shader = nullptr;
};

struct QueuedPixelShader {
  uintptr_t device = 0;
  IDirect3DPixelShader9* shader = nullptr;
  std::array<SamplerType, 16> samplers = {};
  uint16_t shadow_sampler_mask = 0;
};

struct CustomPixelShaderBytecode {
  const uint8_t* code = nullptr;
  size_t code_size = 0;
};

struct ScratchResources {
  uintptr_t device = 0;
  IDirect3DSurface9* render_target = nullptr;
  IDirect3DSurface9* render_target_fp16 = nullptr;
  IDirect3DTexture9* texture_2d = nullptr;
  IDirect3DTexture9* texture_2d_fp16 = nullptr;
  IDirect3DCubeTexture9* texture_cube = nullptr;
  IDirect3DVolumeTexture9* texture_volume = nullptr;
  IDirect3DTexture9* texture_shadow_d24s8 = nullptr;
  IDirect3DVertexDeclaration9* vertex_decl = nullptr;
  IDirect3DVertexShader9* dummy_vs = nullptr;
  IDirect3DPixelShader9* dummy_ps = nullptr;
  IDirect3DStateBlock9* state_block = nullptr;
};

struct State {
  std::shared_mutex mutex;
  std::deque<QueuedVertexShader> pending_vs;
  std::deque<QueuedPixelShader> pending_ps;
  std::vector<CustomPixelShaderBytecode> custom_ps_bytecodes;
  uintptr_t custom_ps_warmed_device = 0;
  ScratchResources scratch;
  uint64_t total_warmed_vs = 0;
  uint64_t total_warmed_ps = 0;
  uint64_t total_warmed_shadow_ps = 0;
  uint64_t total_warmed_custom_ps = 0;
  uint64_t wave_warmed_vs = 0;
  uint64_t wave_warmed_ps = 0;
  uint64_t wave_warmed_shadow_ps = 0;
  uint64_t wave_frames = 0;
};

// Keep state module-local per RenoDX C++ style guidance.
static State state;
static std::atomic<bool> enabled{true};
static thread_local bool in_internal_d3d9_call = false;

inline void ReleaseScratchLocked() {
  auto& s = state.scratch;
  if (s.state_block != nullptr) {
    s.state_block->Release();
    s.state_block = nullptr;
  }
  if (s.dummy_ps != nullptr) {
    s.dummy_ps->Release();
    s.dummy_ps = nullptr;
  }
  if (s.dummy_vs != nullptr) {
    s.dummy_vs->Release();
    s.dummy_vs = nullptr;
  }
  if (s.vertex_decl != nullptr) {
    s.vertex_decl->Release();
    s.vertex_decl = nullptr;
  }
  if (s.texture_shadow_d24s8 != nullptr) {
    s.texture_shadow_d24s8->Release();
    s.texture_shadow_d24s8 = nullptr;
  }
  if (s.texture_volume != nullptr) {
    s.texture_volume->Release();
    s.texture_volume = nullptr;
  }
  if (s.texture_cube != nullptr) {
    s.texture_cube->Release();
    s.texture_cube = nullptr;
  }
  if (s.texture_2d_fp16 != nullptr) {
    s.texture_2d_fp16->Release();
    s.texture_2d_fp16 = nullptr;
  }
  if (s.texture_2d != nullptr) {
    s.texture_2d->Release();
    s.texture_2d = nullptr;
  }
  if (s.render_target_fp16 != nullptr) {
    s.render_target_fp16->Release();
    s.render_target_fp16 = nullptr;
  }
  if (s.render_target != nullptr) {
    s.render_target->Release();
    s.render_target = nullptr;
  }
  s.device = 0;
}

inline void RegisterCustomPixelShader(const uint8_t* code, size_t code_size) {
  if (code == nullptr || code_size < 8u || (code_size % 4u) != 0u) return;
  DWORD version_token = 0u;
  std::memcpy(&version_token, code, sizeof(version_token));
  if ((version_token & 0xFFFF0000u) != 0xFFFF0000u) return;
  std::unique_lock lock(state.mutex);
  state.custom_ps_bytecodes.push_back(CustomPixelShaderBytecode{
      .code = code,
      .code_size = code_size,
  });
}

inline void ReleasePendingShaders(
    std::deque<QueuedVertexShader>* vs_list,
    std::deque<QueuedPixelShader>* ps_list) {
  if (vs_list != nullptr) {
    for (auto& entry : *vs_list) {
      if (entry.shader != nullptr) {
        entry.shader->Release();
      }
    }
    vs_list->clear();
  }
  if (ps_list != nullptr) {
    for (auto& entry : *ps_list) {
      if (entry.shader != nullptr) {
        entry.shader->Release();
      }
    }
    ps_list->clear();
  }
}

inline void SetEnabled(bool value) {
  enabled.store(value, std::memory_order_release);
  if (!value) {
    std::deque<QueuedVertexShader> drop_vs;
    std::deque<QueuedPixelShader> drop_ps;
    {
      std::unique_lock lock(state.mutex);
      drop_vs.swap(state.pending_vs);
      drop_ps.swap(state.pending_ps);
      state.wave_warmed_vs = 0;
      state.wave_warmed_ps = 0;
      state.wave_warmed_shadow_ps = 0;
      state.wave_frames = 0;
    }
    ReleasePendingShaders(&drop_vs, &drop_ps);
  }
}

inline void Shutdown() {
  std::deque<QueuedVertexShader> drop_vs;
  std::deque<QueuedPixelShader> drop_ps;
  {
    std::unique_lock lock(state.mutex);
    drop_vs.swap(state.pending_vs);
    drop_ps.swap(state.pending_ps);
    ReleaseScratchLocked();
    state.custom_ps_warmed_device = 0;
    state.wave_warmed_vs = 0;
    state.wave_warmed_ps = 0;
    state.wave_warmed_shadow_ps = 0;
    state.wave_frames = 0;
  }
  ReleasePendingShaders(&drop_vs, &drop_ps);
}

inline void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  (void)resize;
  if (swapchain == nullptr) return;
  auto* device = swapchain->get_device();
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) return;
  std::unique_lock lock(state.mutex);
  ReleaseScratchLocked();
}

inline void OnDestroyDevice(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) return;
  Shutdown();
}

inline void OnInitPipeline(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects,
    reshade::api::pipeline pipeline) {
  (void)layout;
  if (!enabled.load(std::memory_order_acquire) || in_internal_d3d9_call) return;
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) return;
  if (pipeline.handle == 0 || subobjects == nullptr || subobject_count != 1u) return;

  const auto native_device = static_cast<uintptr_t>(device->get_native());
  if (native_device == 0) return;

  const auto& subobject = subobjects[0];
  if (subobject.type == reshade::api::pipeline_subobject_type::vertex_shader) {
    auto* vs = reinterpret_cast<IDirect3DVertexShader9*>(pipeline.handle);
    vs->AddRef();
    std::unique_lock lock(state.mutex);
    state.pending_vs.push_back(QueuedVertexShader{
        .device = native_device,
        .shader = vs,
    });
    return;
  }

  if (subobject.type == reshade::api::pipeline_subobject_type::pixel_shader) {
    std::array<SamplerType, 16> samplers = {};
    uint16_t shadow_mask = 0;
    const auto* desc = static_cast<const reshade::api::shader_desc*>(subobject.data);
    if (desc != nullptr && desc->code != nullptr && desc->code_size >= 8u && (desc->code_size % 4u) == 0u) {
      const auto* words = static_cast<const DWORD*>(desc->code);
      const size_t word_count = desc->code_size / sizeof(DWORD);
      size_t i = 1u;
      while (i < word_count && words[i] != 0x0000FFFFu) {
        const DWORD token = words[i];
        const DWORD opcode = token & 0xFFFFu;
        if (opcode == 0xFFFEu) {
          const size_t comment_words = (token >> 16) & 0x7FFFu;
          if (comment_words >= word_count - i) break;
          // Parse CTAB (D3DXSHADER_CONSTANTTABLE) to identify both orthographic
          // sun shadowmaps (shadowmapSamplerSun, sampled via texld) and spot
          // shadowmaps (shadowmapSamplerSpot, sampled via texldp).
          if (comment_words >= 8u && words[i + 1u] == 0x42415443u) {
            const auto* ctab = reinterpret_cast<const uint8_t*>(&words[i + 2u]);
            const size_t ctab_bytes = (comment_words - 1u) * sizeof(DWORD);
            if (ctab_bytes >= 28u) {
              uint32_t constants = 0;
              uint32_t const_info = 0;
              std::memcpy(&constants, ctab + 12u, sizeof(constants));
              std::memcpy(&const_info, ctab + 16u, sizeof(const_info));
              for (uint32_t c = 0u; c < constants; ++c) {
                const size_t entry_off = static_cast<size_t>(const_info) + static_cast<size_t>(c) * 20u;
                if (entry_off + 20u > ctab_bytes) break;
                uint32_t name_off = 0;
                uint16_t reg_set = 0;
                uint16_t reg_idx = 0;
                std::memcpy(&name_off, ctab + entry_off, sizeof(name_off));
                std::memcpy(&reg_set, ctab + entry_off + 4u, sizeof(reg_set));
                std::memcpy(&reg_idx, ctab + entry_off + 6u, sizeof(reg_idx));
                if (reg_set == 3u && reg_idx < 16u && name_off < ctab_bytes) {
                  const char* name = reinterpret_cast<const char*>(ctab + name_off);
                  const size_t max_len = ctab_bytes - name_off;
                  if (max_len >= 16u && std::strncmp(name, "shadowmapSampler", 16u) == 0) {
                    shadow_mask |= static_cast<uint16_t>(1u << reg_idx);
                  }
                }
              }
            }
          }
          i += 1u + comment_words;
          continue;
        }
        const size_t operand_words = (token >> 24) & 0xFu;
        if (operand_words >= word_count - i) break;
        if (opcode == 0x1Fu && operand_words >= 2u) {
          const DWORD dcl_token = words[i + 1u];
          const DWORD dst_token = words[i + 2u];
          const DWORD reg_type = ((dst_token >> 28) & 0x7u) | ((dst_token >> 8) & 0x18u);
          const DWORD reg_num = dst_token & 0x7FFu;
          if (reg_type == 10u && reg_num < 16u) {
            const DWORD tex_type = (dcl_token >> 27) & 0xFu;
            if (tex_type == 3u) {
              samplers[reg_num] = SamplerType::CUBE;
            } else if (tex_type == 4u) {
              samplers[reg_num] = SamplerType::VOLUME;
            } else {
              samplers[reg_num] = SamplerType::TEX2D;
            }
          }
        } else if (opcode == 0x42u && ((token >> 16) & 0xFu) == 1u && operand_words >= 3u) {
          // Fallback for shaders without CTAB: texldp projective shadow sampling.
          const DWORD sampler_token = words[i + 3u];
          const DWORD sampler_num = sampler_token & 0x7FFu;
          if (sampler_num < 16u) {
            shadow_mask |= static_cast<uint16_t>(1u << sampler_num);
          }
        }
        i += 1u + operand_words;
      }
    }

    auto* ps = reinterpret_cast<IDirect3DPixelShader9*>(pipeline.handle);
    ps->AddRef();
    std::unique_lock lock(state.mutex);
    state.pending_ps.push_back(QueuedPixelShader{
        .device = native_device,
        .shader = ps,
        .samplers = samplers,
        .shadow_sampler_mask = shadow_mask,
    });
  }
}

inline void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  (void)swapchain;
  (void)source_rect;
  (void)dest_rect;
  (void)dirty_rect_count;
  (void)dirty_rects;

  if (!enabled.load(std::memory_order_acquire)) return;
  if (queue == nullptr) return;
  auto* device = queue->get_device();
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) return;
  auto* native = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
  if (native == nullptr) return;
  const auto native_key = reinterpret_cast<uintptr_t>(native);

  bool need_custom_warmup = false;
  {
    std::shared_lock lock(state.mutex);
    need_custom_warmup = !state.custom_ps_bytecodes.empty()
                         && state.custom_ps_warmed_device != native_key;
    if (state.pending_vs.empty() && state.pending_ps.empty() && !need_custom_warmup) return;
  }

  static std::atomic_flag active = ATOMIC_FLAG_INIT;
  if (active.test_and_set(std::memory_order_acquire)) return;
  const auto release_active = [](std::atomic_flag* flag) {
    flag->clear(std::memory_order_release);
  };
  const std::unique_ptr<std::atomic_flag, decltype(release_active)> active_guard(&active, release_active);

  // Adaptive weighted batch: D24S8 hardware-PCF shadow shaders take ~3 ms each
  // in nvgpucomp64, so weight them 4x to keep loading-screen frames responsive
  // while still draining an entire mission before gameplay starts.
  std::vector<QueuedVertexShader> batch_vs;
  std::vector<QueuedPixelShader> batch_ps;
  std::vector<CustomPixelShaderBytecode> custom_ps_batch;
  std::deque<QueuedVertexShader> stale_vs;
  std::deque<QueuedPixelShader> stale_ps;
  {
    std::unique_lock lock(state.mutex);
    if (!state.custom_ps_bytecodes.empty() && state.custom_ps_warmed_device != native_key) {
      custom_ps_batch = state.custom_ps_bytecodes;
      state.custom_ps_warmed_device = native_key;
    }
    const size_t total_pending = state.pending_vs.size() + state.pending_ps.size();
    if (total_pending == 0u && custom_ps_batch.empty()) return;

    const bool burst_mode = (total_pending >= 32u);
    const size_t max_vs = (burst_mode ? 16u : 2u);
    const size_t max_ps_weight = (burst_mode ? 160u : 12u);

    while (!state.pending_vs.empty() && batch_vs.size() < max_vs) {
      auto entry = state.pending_vs.front();
      state.pending_vs.pop_front();
      if (entry.device == native_key && entry.shader != nullptr) {
        batch_vs.push_back(entry);
      } else {
        stale_vs.push_back(entry);
      }
    }
    size_t ps_weight = 0;
    while (!state.pending_ps.empty() && ps_weight < max_ps_weight) {
      auto entry = state.pending_ps.front();
      state.pending_ps.pop_front();
      if (entry.device == native_key && entry.shader != nullptr) {
        ps_weight += (entry.shadow_sampler_mask != 0u ? 4u : 1u);
        batch_ps.push_back(entry);
      } else {
        stale_ps.push_back(entry);
      }
    }
  }
  ReleasePendingShaders(&stale_vs, &stale_ps);
  if (batch_vs.empty() && batch_ps.empty() && custom_ps_batch.empty()) return;

  ScratchResources local_scratch = {};
  bool need_create = false;
  {
    std::unique_lock lock(state.mutex);
    if (state.scratch.device != native_key) {
      ReleaseScratchLocked();
    }
    if (state.scratch.render_target == nullptr) {
      need_create = true;
    } else {
      local_scratch = state.scratch;
    }
  }

  in_internal_d3d9_call = true;
  const auto clear_internal = [](bool* flag) { *flag = false; };
  const std::unique_ptr<bool, decltype(clear_internal)> internal_guard(&in_internal_d3d9_call, clear_internal);

  if (need_create) {
    ScratchResources created = {.device = native_key};
    static constexpr D3DVERTEXELEMENT9 kDummyElements[] = {
        {0, 0, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_POSITION, 0},
        {0, 16, D3DDECLTYPE_FLOAT4, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_TEXCOORD, 0},
        {0, 32, D3DDECLTYPE_D3DCOLOR, D3DDECLMETHOD_DEFAULT, D3DDECLUSAGE_COLOR, 0},
        D3DDECL_END(),
    };
    static constexpr DWORD kDummyVsCode[] = {
        0xFFFE0300u,  // vs_3_0
        0x0200001Fu, 0x80000000u, 0x900F0000u,  // dcl_position v0
        0x0200001Fu, 0x80000000u, 0xE00F0000u,  // dcl_position o0
        0x02000001u, 0xE00F0000u, 0x90E40000u,  // mov o0, v0
        0x0000FFFFu,  // end
    };
    static constexpr DWORD kDummyPsCode[] = {
        0xFFFF0300u,  // ps_3_0
        0x05000051u, 0xA00F0000u, 0x00000000u, 0x00000000u, 0x00000000u, 0x00000000u,  // def c0, 0, 0, 0, 0
        0x02000001u, 0x800F0800u, 0xA0E40000u,  // mov oC0, c0
        0x0000FFFFu,  // end
    };

    const bool ok =
        SUCCEEDED(native->CreateRenderTarget(
            4u, 4u, D3DFMT_A8R8G8B8, D3DMULTISAMPLE_NONE, 0u, FALSE, &created.render_target, nullptr))
        && SUCCEEDED(native->CreateTexture(
            4u, 4u, 1u, 0u, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &created.texture_2d, nullptr))
        && SUCCEEDED(native->CreateCubeTexture(
            4u, 1u, 0u, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &created.texture_cube, nullptr))
        && SUCCEEDED(native->CreateVolumeTexture(
            4u, 4u, 4u, 1u, 0u, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &created.texture_volume, nullptr))
        && SUCCEEDED(native->CreateVertexDeclaration(kDummyElements, &created.vertex_decl))
        && SUCCEEDED(native->CreateVertexShader(kDummyVsCode, &created.dummy_vs))
        && SUCCEEDED(native->CreatePixelShader(kDummyPsCode, &created.dummy_ps))
        && SUCCEEDED(native->CreateStateBlock(D3DSBT_ALL, &created.state_block));

    // Optional FP16 RT/texture (RenoDX upgraded post-process/DOF/ADS targets)
    // and D24S8 hardware-PCF shadowmap texture.
    if (ok) {
      if (FAILED(native->CreateRenderTarget(
              4u, 4u, D3DFMT_A16B16G16R16F, D3DMULTISAMPLE_NONE, 0u, FALSE,
              &created.render_target_fp16, nullptr))) {
        created.render_target_fp16 = nullptr;
      }
      if (FAILED(native->CreateTexture(
              4u, 4u, 1u, 0u, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT,
              &created.texture_2d_fp16, nullptr))) {
        created.texture_2d_fp16 = nullptr;
      }
      if (FAILED(native->CreateTexture(
              4u, 4u, 1u, D3DUSAGE_DEPTHSTENCIL, D3DFMT_D24S8, D3DPOOL_DEFAULT,
              &created.texture_shadow_d24s8, nullptr))) {
        created.texture_shadow_d24s8 = nullptr;
      }
      std::unique_lock lock(state.mutex);
      ReleaseScratchLocked();
      state.scratch = created;
      local_scratch = created;
    } else {
      if (created.state_block != nullptr) created.state_block->Release();
      if (created.dummy_ps != nullptr) created.dummy_ps->Release();
      if (created.dummy_vs != nullptr) created.dummy_vs->Release();
      if (created.vertex_decl != nullptr) created.vertex_decl->Release();
      if (created.texture_shadow_d24s8 != nullptr) created.texture_shadow_d24s8->Release();
      if (created.texture_volume != nullptr) created.texture_volume->Release();
      if (created.texture_cube != nullptr) created.texture_cube->Release();
      if (created.texture_2d_fp16 != nullptr) created.texture_2d_fp16->Release();
      if (created.texture_2d != nullptr) created.texture_2d->Release();
      if (created.render_target_fp16 != nullptr) created.render_target_fp16->Release();
      if (created.render_target != nullptr) created.render_target->Release();

      for (auto& entry : batch_vs) entry.shader->Release();
      for (auto& entry : batch_ps) entry.shader->Release();
      return;
    }
  }

  IDirect3DSurface9* prev_rt0 = nullptr;
  IDirect3DSurface9* prev_ds = nullptr;
  native->GetRenderTarget(0u, &prev_rt0);
  native->GetDepthStencilSurface(&prev_ds);
  const bool captured_state = SUCCEEDED(local_scratch.state_block->Capture());

  uint64_t warmed_vs_this_frame = 0;
  uint64_t warmed_ps_this_frame = 0;
  uint64_t warmed_shadow_ps_this_frame = 0;
  uint64_t warmed_custom_ps_this_frame = 0;
  if (captured_state) {
    const bool began_scene = SUCCEEDED(native->BeginScene());
    const D3DVIEWPORT9 viewport = {
        .X = 0u,
        .Y = 0u,
        .Width = 4u,
        .Height = 4u,
        .MinZ = 0.0f,
        .MaxZ = 1.0f,
    };

    const bool bound_rt =
        SUCCEEDED(native->SetRenderTarget(0u, local_scratch.render_target))
        && SUCCEEDED(native->SetDepthStencilSurface(nullptr))
        && SUCCEEDED(native->SetViewport(&viewport))
        && SUCCEEDED(native->SetVertexDeclaration(local_scratch.vertex_decl));

    if (bound_rt) {
      native->SetRenderState(D3DRS_ZENABLE, FALSE);
      native->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
      native->SetRenderState(D3DRS_STENCILENABLE, FALSE);
      native->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
      native->SetRenderState(D3DRS_ALPHAFUNC, D3DCMP_GREATEREQUAL);
      native->SetRenderState(D3DRS_ALPHAREF, 128u);
      native->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
      native->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
      native->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
      native->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
      native->SetRenderState(D3DRS_CLIPPLANEENABLE, 0u);

      for (DWORD sampler = 0u; sampler < 16u; ++sampler) {
        native->SetTexture(sampler, local_scratch.texture_2d);
        native->SetSamplerState(sampler, D3DSAMP_SRGBTEXTURE, FALSE);
      }

      struct DummyVertex {
        float data[12];
      };
      static constexpr DummyVertex kZeroTriangle[3] = {};

      if (!batch_vs.empty()) {
        native->SetPixelShader(local_scratch.dummy_ps);
        for (const auto& entry : batch_vs) {
          if (SUCCEEDED(native->SetVertexShader(entry.shader))) {
            native->SetRenderState(D3DRS_CLIPPLANEENABLE, 0u);
            const bool drew_base = SUCCEEDED(native->DrawPrimitiveUP(
                D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex)));
            // Also warm clip-plane variant (water/portal reflections).
            native->SetRenderState(D3DRS_CLIPPLANEENABLE, 1u);
            native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
            if (drew_base) {
              ++warmed_vs_this_frame;
            }
          }
        }
        native->SetRenderState(D3DRS_CLIPPLANEENABLE, 0u);
      }

      if (!custom_ps_batch.empty()) {
        native->SetVertexShader(local_scratch.dummy_vs);
        for (const auto& entry : custom_ps_batch) {
          IDirect3DPixelShader9* temp_ps = nullptr;
          if (FAILED(native->CreatePixelShader(
                  reinterpret_cast<const DWORD*>(entry.code), &temp_ps))
              || temp_ps == nullptr) {
            continue;
          }
          if (SUCCEEDED(native->SetPixelShader(temp_ps))) {
            // Warm RenoDX replacement shader on both A8R8G8B8 and upgraded
            // A16B16G16R16F targets (e.g. 0x73C978D2 ADS DOF blur).
            native->SetRenderTarget(0u, local_scratch.render_target);
            for (DWORD sampler = 0u; sampler < 16u; ++sampler) {
              native->SetTexture(sampler, local_scratch.texture_2d);
            }
            native->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
            native->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
            native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));

            native->SetRenderState(D3DRS_SRGBWRITEENABLE, TRUE);
            native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
            native->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);

            if (local_scratch.render_target_fp16 != nullptr && local_scratch.texture_2d_fp16 != nullptr) {
              native->SetRenderTarget(0u, local_scratch.render_target_fp16);
              for (DWORD sampler = 0u; sampler < 16u; ++sampler) {
                native->SetTexture(sampler, local_scratch.texture_2d_fp16);
              }
              native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
              native->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
              native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
              native->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
              native->SetRenderTarget(0u, local_scratch.render_target);
            }
            ++warmed_custom_ps_this_frame;
          }
          native->SetPixelShader(nullptr);
          temp_ps->Release();
        }
      }

      if (!batch_ps.empty()) {
        native->SetVertexShader(local_scratch.dummy_vs);
        const auto bind_samplers = [&](const QueuedPixelShader& entry, bool use_shadow_d24s8, bool use_fp16_2d) {
          IDirect3DTexture9* tex2d = (use_fp16_2d && local_scratch.texture_2d_fp16 != nullptr)
                                         ? local_scratch.texture_2d_fp16
                                         : local_scratch.texture_2d;
          for (DWORD sampler = 0u; sampler < 16u; ++sampler) {
            if (use_shadow_d24s8
                && local_scratch.texture_shadow_d24s8 != nullptr
                && (entry.shadow_sampler_mask & static_cast<uint16_t>(1u << sampler)) != 0u) {
              native->SetTexture(sampler, local_scratch.texture_shadow_d24s8);
              continue;
            }
            switch (entry.samplers[sampler]) {
              case SamplerType::CUBE:
                native->SetTexture(sampler, local_scratch.texture_cube);
                break;
              case SamplerType::VOLUME:
                native->SetTexture(sampler, local_scratch.texture_volume);
                break;
              case SamplerType::TEX2D:
              case SamplerType::NONE:
                native->SetTexture(sampler, tex2d);
                break;
            }
          }
        };

        for (const auto& entry : batch_ps) {
          if (FAILED(native->SetPixelShader(entry.shader))) continue;

          // Warm base (non-shadow) texture configuration on A8R8G8B8.
          native->SetRenderTarget(0u, local_scratch.render_target);
          bind_samplers(entry, false, false);
          native->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
          native->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
          if (SUCCEEDED(native->DrawPrimitiveUP(
                  D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex)))) {
            ++warmed_ps_this_frame;
          }

          // Warm D3D9 PS-epilogue alpha-test variant (reticles, sight glass, foliage).
          native->SetRenderState(D3DRS_ALPHATESTENABLE, TRUE);
          native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
          native->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);

          // For sun/spot shadow-receiving pixel shaders, also warm the exact
          // per-sampler D3DFMT_D24S8 hardware-PCF variant.
          if (entry.shadow_sampler_mask != 0u && local_scratch.texture_shadow_d24s8 != nullptr) {
            bind_samplers(entry, true, false);
            if (SUCCEEDED(native->DrawPrimitiveUP(
                    D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex)))) {
              ++warmed_shadow_ps_this_frame;
            }
          } else if (local_scratch.render_target_fp16 != nullptr && local_scratch.texture_2d_fp16 != nullptr) {
            // Non-shadow shaders include all post-process, DOF, ADS blur, scope,
            // and bloom passes that render to RenoDX's upgraded FP16 targets.
            native->SetRenderTarget(0u, local_scratch.render_target_fp16);
            bind_samplers(entry, false, true);
            native->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1u, kZeroTriangle, sizeof(DummyVertex));
            native->SetRenderTarget(0u, local_scratch.render_target);
          }
        }
      }
    }

    if (began_scene) {
      native->EndScene();
    }

    if (prev_rt0 != nullptr) {
      native->SetRenderTarget(0u, prev_rt0);
    }
    native->SetDepthStencilSurface(prev_ds);
    local_scratch.state_block->Apply();
  }

  if (prev_rt0 != nullptr) prev_rt0->Release();
  if (prev_ds != nullptr) prev_ds->Release();

  for (auto& entry : batch_vs) entry.shader->Release();
  for (auto& entry : batch_ps) entry.shader->Release();

  char log_message[256] = {};
  {
    std::unique_lock lock(state.mutex);
    state.total_warmed_vs += warmed_vs_this_frame;
    state.total_warmed_ps += warmed_ps_this_frame;
    state.total_warmed_shadow_ps += warmed_shadow_ps_this_frame;
    state.total_warmed_custom_ps += warmed_custom_ps_this_frame;
    state.wave_warmed_vs += warmed_vs_this_frame;
    state.wave_warmed_ps += warmed_ps_this_frame;
    state.wave_warmed_shadow_ps += warmed_shadow_ps_this_frame;
    ++state.wave_frames;

    if (state.pending_vs.empty() && state.pending_ps.empty()
        && (state.wave_warmed_vs != 0 || state.wave_warmed_ps != 0)) {
      std::snprintf(
          log_message,
          sizeof(log_message),
          "[MW2 Live Shader Precompile] warmed %llu shaders (%llu VS, %llu PS, %llu D24S8 shadow variants) across %llu frame(s); total: %llu VS, %llu PS, %llu shadow.",
          static_cast<unsigned long long>(state.wave_warmed_vs + state.wave_warmed_ps),
          static_cast<unsigned long long>(state.wave_warmed_vs),
          static_cast<unsigned long long>(state.wave_warmed_ps),
          static_cast<unsigned long long>(state.wave_warmed_shadow_ps),
          static_cast<unsigned long long>(state.wave_frames),
          static_cast<unsigned long long>(state.total_warmed_vs),
          static_cast<unsigned long long>(state.total_warmed_ps),
          static_cast<unsigned long long>(state.total_warmed_shadow_ps));
      state.wave_warmed_vs = 0;
      state.wave_warmed_ps = 0;
      state.wave_warmed_shadow_ps = 0;
      state.wave_frames = 0;
    }
  }
  if (log_message[0] != '\0') {
    reshade::log::message(reshade::log::level::info, log_message);
  }
}

inline bool OnDrawStatus() {
  uint64_t warmed_vs = 0;
  uint64_t warmed_ps = 0;
  uint64_t warmed_shadow = 0;
  size_t queued_vs = 0;
  size_t queued_ps = 0;
  {
    std::shared_lock lock(state.mutex);
    warmed_vs = state.total_warmed_vs;
    warmed_ps = state.total_warmed_ps;
    warmed_shadow = state.total_warmed_shadow_ps;
    queued_vs = state.pending_vs.size();
    queued_ps = state.pending_ps.size();
  }
  if (queued_vs != 0u || queued_ps != 0u) {
    ImGui::Text("Precompiling live shaders... queued: %zu VS, %zu PS (warmed: %llu VS, %llu PS, %llu shadow)",
                queued_vs, queued_ps,
                static_cast<unsigned long long>(warmed_vs),
                static_cast<unsigned long long>(warmed_ps),
                static_cast<unsigned long long>(warmed_shadow));
  } else {
    ImGui::TextDisabled("Live shaders precompiled: %llu VS, %llu PS (%llu D24S8 shadow variants)",
                        static_cast<unsigned long long>(warmed_vs),
                        static_cast<unsigned long long>(warmed_ps),
                        static_cast<unsigned long long>(warmed_shadow));
  }
  return false;
}

}  // namespace mw2_live_shader_precompile

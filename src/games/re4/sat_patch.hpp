/*
 * Copyright (C) 2026 GreatDanish
 * SPDX-License-Identifier: MIT
 */

// RE4 (2005) scene pixel shaders compute texture * vertex lighting * a brightness factor and clamp the
// lit colour to [0, 1] (mul_sat / add_sat / mad_sat) before fog, so anything brighter than white is lost
// inside the shader. This patches their ps_3_0 bytecode when the game creates them: the saturate on
// 3- and 4-channel mov/add/mad/mul into temp registers becomes max(x, 0), keeping the floor that stops
// negative light and dropping only the ceiling. Only shaders with a fog input (the 3D scene) are touched,
// so UI and post-processing keep their clamps.

#pragma once

#include <cstdint>
#include <cstring>
#include <deque>
#include <mutex>
#include <vector>

#include <include/reshade.hpp>

namespace re4::sat_patch {

inline float enabled = 1.f;  // bound to the "Recover Highlights" setting, read when shaders are created
inline uint32_t patched_shaders = 0;
inline uint32_t patched_instructions = 0;

namespace internal {

constexpr uint32_t kVersionPs30 = 0xFFFF0300;
constexpr uint32_t kEnd = 0x0000FFFF;
constexpr uint32_t kComment = 0xFFFE;
constexpr uint32_t kOpMov = 1, kOpAdd = 2, kOpMad = 4, kOpMul = 5, kOpMax = 11, kOpDcl = 31, kOpDef = 81;
constexpr uint32_t kUsageFog = 11;
constexpr uint32_t kZeroConstant = 222;  // c222: unused by every RE4 pixel shader

inline std::mutex mutex;
inline std::deque<std::vector<uint32_t>> storage;  // patched code must outlive CreatePixelShader

inline uint32_t RegisterType(uint32_t token) { return ((token >> 28) & 0x7) | ((token >> 8) & 0x18); }

inline int CountBits(uint32_t mask) {
  int n = 0;
  for (; mask != 0; mask >>= 1) n += static_cast<int>(mask & 1);
  return n;
}

// Returns the patched code, or empty when nothing applies.
inline std::vector<uint32_t> Patch(const uint32_t* code, size_t count) {
  if (count < 2 || code[0] != kVersionPs30) return {};

  // pass 1: does the shader declare a fog input?
  bool has_fog = false;
  for (size_t i = 1; i < count;) {
    const uint32_t t = code[i];
    if (t == kEnd) break;
    if ((t & 0xFFFF) == kComment) {
      i += 1 + ((t >> 16) & 0x7FFF);
      continue;
    }
    const uint32_t len = (t >> 24) & 0xF;
    if ((t & 0xFFFF) == kOpDcl && len >= 2 && (code[i + 1] & 0x1F) == kUsageFog) has_fog = true;
    i += 1 + len;
  }
  if (!has_fog) return {};

  std::vector<uint32_t> out;
  out.reserve(count + 64);
  out.push_back(code[0]);
  bool def_written = false;
  uint32_t hits = 0;
  for (size_t i = 1; i < count;) {
    const uint32_t t = code[i];
    if (t == kEnd) {
      out.push_back(t);
      break;
    }
    if ((t & 0xFFFF) == kComment) {
      const size_t n = 1 + ((t >> 16) & 0x7FFF);
      out.insert(out.end(), code + i, code + i + n);
      i += n;
      continue;
    }
    if (!def_written) {
      // def c222, 0, 0, 0, 0
      out.push_back(kOpDef | (5u << 24));
      out.push_back(0x80000000u | (2u << 28) | (0xFu << 16) | kZeroConstant);
      out.insert(out.end(), {0u, 0u, 0u, 0u});
      def_written = true;
    }
    const uint32_t op = t & 0xFFFF;
    const uint32_t len = (t >> 24) & 0xF;
    const size_t start = out.size();
    out.insert(out.end(), code + i, code + i + 1 + len);
    if ((op == kOpMov || op == kOpAdd || op == kOpMad || op == kOpMul) && len >= 2 && (t & 0x10000000) == 0) {
      uint32_t& dst = out[start + 1];
      const uint32_t mask = (dst >> 16) & 0xF;
      if ((dst & (1u << 20)) != 0 && RegisterType(dst) == 0 && CountBits(mask) >= 3) {
        dst &= ~(1u << 20);
        const uint32_t reg = dst & 0x7FF;
        // max rN.mask, rN, c222.x
        out.push_back(kOpMax | (3u << 24));
        out.push_back(dst);
        out.push_back(0x80000000u | (0xE4u << 16) | reg);
        out.push_back(0x80000000u | (2u << 28) | (0x00u << 16) | kZeroConstant);
        ++hits;
      }
    }
    i += 1 + len;
  }
  if (hits == 0) return {};
  patched_instructions += hits;
  ++patched_shaders;
  return out;
}

inline bool OnCreatePipeline(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects) {
  if (enabled == 0.f || device->get_api() != reshade::api::device_api::d3d9) return false;
  bool changed = false;
  for (uint32_t s = 0; s < subobject_count; ++s) {
    if (subobjects[s].type != reshade::api::pipeline_subobject_type::pixel_shader) continue;
    auto* desc = static_cast<reshade::api::shader_desc*>(subobjects[s].data);
    if (desc == nullptr || desc->code == nullptr || desc->code_size < 8 || (desc->code_size % 4) != 0) continue;
    auto patched = Patch(static_cast<const uint32_t*>(desc->code), desc->code_size / 4);
    if (patched.empty()) continue;
    const std::unique_lock lock(mutex);
    auto& kept = storage.emplace_back(std::move(patched));
    desc->code = kept.data();
    desc->code_size = kept.size() * 4;
    changed = true;
  }
  return changed;
}

}  // namespace internal

inline void Use(DWORD fdw_reason) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      reshade::register_event<reshade::addon_event::create_pipeline>(internal::OnCreatePipeline);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::create_pipeline>(internal::OnCreatePipeline);
      break;
  }
}

}  // namespace re4::sat_patch

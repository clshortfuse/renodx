#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>

#include <embed/compose_dlaa.h>
#include <embed/dense_motion.h>
#include <include/reshade.hpp>

#include "../../../mods/dlss_settings.hpp"
#include "../../../utils/dlss/d3d12_reconstruction.hpp"
#include "../../../utils/dlss/temporal.hpp"
#include "../../../utils/log.hpp"
#include "../../../utils/path.hpp"
#include "../../../utils/state.hpp"

namespace ff7remake::reconstruction {

using namespace reshade::api;
using renodx::utils::dlss::nvngx_host::RenderPreset;

inline float enabled = 0.f;
inline float model = static_cast<float>(RenderPreset::K);
inline std::atomic_bool requested = false;
inline std::atomic<RenderPreset> preset = RenderPreset::K;
inline std::shared_mutex mutex;
inline device* capture_device = nullptr;
inline std::optional<std::array<float, 4>> jitter;
inline std::array<resource, 4> scene_targets = {};
inline uint32_t stable_frames = 0;
inline bool observed_scene = false;

struct FrameBindings {
  descriptor_table motion = {};
  descriptor_table composition = {};
  resource_view vanilla = {};
  uint64_t retire = 0;
};

struct Recording {
  device* owner = nullptr;
  renodx::utils::dlss::nvngx_host::D3D12Reconstruction ngx;
  pipeline_layout layout = {};
  pipeline decode = {}, compose = {};
  resource motion = {}, scene_depth = {}, output = {}, combined = {};
  resource_view motion_uav = {}, depth_uav = {}, output_srv = {}, combined_uav = {};
  uint32_t width = 0, height = 0;
  RenderPreset active_model = RenderPreset::DEFAULT;
  std::array<FrameBindings, 3> bindings = {};
  fence completion = {};
  uint64_t submitted = 0;
  command_list* pending = nullptr;
  command_queue* executing_queue = nullptr;
  bool failed = false;
  bool selected = false;
  bool reset = true;
  renodx::utils::dlss::temporal::CameraState previous_camera;

  void ReleaseTextures() {
    for (auto& slot : bindings) {
      if (slot.vanilla.handle) owner->destroy_resource_view(slot.vanilla);
      slot.vanilla = {};
    }
    for (auto* view : {&motion_uav, &depth_uav, &output_srv, &combined_uav}) {
      if (view->handle) owner->destroy_resource_view(*view);
      *view = {};
    }
    for (auto* texture : {&motion, &scene_depth, &output, &combined}) {
      if (texture->handle) owner->destroy_resource(*texture);
      *texture = {};
    }
  }
};
inline std::unique_ptr<Recording> recording;

inline void Destroy(device* source) {
  std::unique_lock lock(mutex);
  if (source && capture_device != source) return;
  capture_device = nullptr;
  jitter.reset();
  scene_targets = {};
  stable_frames = 0;
  observed_scene = false;
  auto retiring = std::move(recording);
  lock.unlock();
  if (!retiring) return;
  auto& state = *retiring;
  auto* dev = state.owner;
  if (state.executing_queue) state.executing_queue->wait_idle();
  if (state.submitted && (!dev->wait(state.completion, state.submitted) || dev->get_completed_fence_value(state.completion) == UINT64_MAX)) {
    renodx::utils::log::e("FF7 DLAA: final GPU wait failed.");
  }
  const auto result = state.ngx.Shutdown();
  if (NVSDK_NGX_FAILED(result)) renodx::utils::log::e("FF7 DLAA: shutdown failed: ", static_cast<unsigned>(result));
  for (const auto& slot : state.bindings) {
    if (slot.motion.handle) dev->free_descriptor_table(slot.motion);
    if (slot.composition.handle) dev->free_descriptor_table(slot.composition);
  }
  state.ReleaseTextures();
  if (state.decode.handle) dev->destroy_pipeline(state.decode);
  if (state.compose.handle) dev->destroy_pipeline(state.compose);
  if (state.layout.handle) dev->destroy_pipeline_layout(state.layout);
  if (state.completion.handle) dev->destroy_fence(state.completion);
}

inline void OnDestroyQueue(command_queue* queue) {
  std::unique_lock lock(mutex);
  if (!recording || recording->executing_queue != queue) return;
  // The last scene may be submitted without another Present to signal its fence.
  recording->executing_queue = nullptr;
  recording->failed = true;
  lock.unlock();
  queue->wait_idle();
}

inline void OnExecute(command_queue* queue, command_list* list) {
  const std::scoped_lock lock(mutex);
  if (recording && recording->pending == list) recording->executing_queue = queue;
}

inline void OnPresent(command_queue* queue, swapchain*, const rect*, const rect*, uint32_t, const rect*) {
  const std::scoped_lock lock(mutex);
  if (capture_device != queue->get_device()) return;
  jitter.reset();
  observed_scene = false;
  if (!recording) return;
  auto& state = *recording;
  state.reset = !state.selected;
  state.selected = false;
  if (!state.pending || state.failed) return;
  if (state.executing_queue != queue || !queue->signal(state.completion, state.submitted + 1)) {
    renodx::utils::log::e("FF7 DLAA: could not retire scene commands on the presentation queue.");
    state.failed = true;
    return;
  }
  state.bindings[state.submitted % state.bindings.size()].retire = state.submitted + 1;
  ++state.submitted;
  state.pending = nullptr;
  state.executing_queue = nullptr;
}

template <size_t N>
inline bool ReadRows(device* dev, const buffer_range& range, const uint32_t (&indexes)[N], std::array<std::array<float, 4>, N>* rows) {
  constexpr auto stride = sizeof(std::array<float, 4>);
  const auto length = (*std::ranges::max_element(indexes) + 1) * stride;
  if (!range.buffer.handle || range.size < length) return false;
  const auto size = dev->get_resource_desc(range.buffer).buffer.size;
  if (range.offset > size || size - range.offset < length) return false;
  void* bytes = nullptr;
  if (!dev->map_buffer_region(range.buffer, range.offset, length, map_access::read_only, &bytes)) return false;
  for (size_t i = 0; i < N; ++i) {
    std::memcpy((*rows)[i].data(), static_cast<const uint8_t*>(bytes) + indexes[i] * stride, stride);
  }
  dev->unmap_buffer_region(range.buffer);
  return true;
}

inline bool CaptureJitter(command_list* list, uint32_t slot) {
  if (!requested.load() || list->get_device()->get_api() != device_api::d3d12) return true;
  const auto range = renodx::utils::state::CopyBoundConstantBuffer(list, shader_stage::pixel, slot);
  std::array<std::array<float, 4>, 1> value;
  const std::scoped_lock lock(mutex);
  if (!requested.load() || (capture_device && capture_device != list->get_device())) return true;
  capture_device = list->get_device();
  jitter.reset();
  if (range && ReadRows(capture_device, *range, {118}, &value) && std::isfinite(value[0][0]) && std::isfinite(value[0][1])) {
    jitter = value[0];
  }
  return true;
}

inline void AfterSceneTaa(command_list* list) {
  auto* dev = list->get_device();
  if (!requested.load() || dev->get_api() != device_api::d3d12) return;
  const std::scoped_lock lock(mutex);
  if (!jitter || capture_device != dev || observed_scene || (recording && (recording->pending || recording->failed))) return;
  const auto snapshot = renodx::utils::state::GetSnapshot(list);
  const auto view = renodx::utils::state::CopyBoundConstantBuffer(list, shader_stage::pixel, 1);
  std::array<std::array<float, 4>, 4> rows;
  if (!snapshot || !view || !ReadRows(dev, *view, {44, 45, 46, 128}, &rows)) return;
  const auto& [right, up, forward, exposure] = rows;
  const float pre_exposure = exposure[0];
  if (!std::isfinite(pre_exposure) || pre_exposure <= 0.f) return;
  const auto srv = [list](uint32_t slot) {
    return renodx::utils::state::GetBoundResourceView(list, shader_stage::pixel, descriptor_type::shader_resource_view, slot);
  };
  const auto depth_view = srv(1), color_view = srv(2), velocity = srv(4), target = snapshot->GetRenderTarget(0);
  if (!depth_view.handle || !color_view.handle || !velocity.handle || !target.handle) return;
  const auto depth = dev->get_resource_from_view(depth_view), color = dev->get_resource_from_view(color_view);
  const auto packed = dev->get_resource_from_view(velocity), vanilla = dev->get_resource_from_view(target);
  if (!depth.handle || !color.handle || !packed.handle || !vanilla.handle || vanilla == color) return;
  const auto desc = dev->get_resource_desc(vanilla);
  constexpr auto rgba = format::r16g16b16a16_float;
  constexpr auto read = resource_usage::shader_resource_non_pixel;
  constexpr auto write = resource_usage::unordered_access;
  constexpr auto pixel = resource_usage::shader_resource_pixel;
  if (desc.type != resource_type::texture_2d || desc.texture.format != rgba || desc.texture.samples != 1
      || desc.texture.depth_or_layers != 1 || desc.texture.levels != 1
      || (desc.usage & read) == 0 || (desc.usage & resource_usage::copy_dest) == 0) return;
  const auto w = desc.texture.width, h = desc.texture.height;
  for (auto input : {depth, packed, color}) {
    const auto input_desc = dev->get_resource_desc(input);
    if (input_desc.type != resource_type::texture_2d || input_desc.texture.width != w || input_desc.texture.height != h
        || input_desc.texture.samples != 1 || (input == color && input_desc.texture.format != rgba)) return;
  }

  // Gameplay can rotate four TAA targets. Evict the least recently seen after transitions.
  observed_scene = true;
  const auto target_it = std::ranges::find(scene_targets, vanilla);
  if (target_it == scene_targets.end()) {
    std::move_backward(scene_targets.begin(), scene_targets.end() - 1, scene_targets.end());
    scene_targets.front() = vanilla;
    stable_frames = 0;
    return;
  }
  std::rotate(scene_targets.begin(), target_it, target_it + 1);
  if (stable_frames < 120 && ++stable_frames < 120) return;
  if (!recording) {
    recording = std::make_unique<Recording>();
    auto& state = *recording;
    state.owner = dev;
    state.failed = true;
    const auto init = state.ngx.TryInitialize(reinterpret_cast<ID3D12Device*>(dev->get_native()),
                                              "3fef3404-e8d0-4585-830b-ba090696916c", "UE4.18-FF7Remake", renodx::utils::path::GetExecutableBasePath().c_str());
    if (NVSDK_NGX_FAILED(init)) {
      renodx::utils::log::e("FF7 DLAA: initialization failed: ", static_cast<unsigned>(init));
      return;
    }
    const descriptor_range ranges[] = {
        {.count = 2, .type = descriptor_type::texture_shader_resource_view},
        {.binding = 2, .count = 2, .type = descriptor_type::texture_unordered_access_view},
        {.binding = 4, .dx_register_index = 1, .count = 1, .type = descriptor_type::constant_buffer}};
    const pipeline_layout_param param(3, ranges);
    const auto create = [&](std::span<const uint8_t> code, pipeline* out) {
      shader_desc shader = {.code = code.data(), .code_size = code.size()};
      const pipeline_subobject object = {pipeline_subobject_type::compute_shader, 1, &shader};
      return dev->create_pipeline(state.layout, 1, &object, out);
    };
    if (!dev->create_fence(0, fence_flags::none, &state.completion) || !dev->create_pipeline_layout(1, &param, &state.layout)
        || !create(__dense_motion, &state.decode) || !create(__compose_dlaa, &state.compose)) {
      renodx::utils::log::e("FF7 DLAA: compute setup failed.");
      return;
    }
    for (auto& slot : state.bindings) {
      if (!dev->allocate_descriptor_table(state.layout, 0, &slot.motion) || !dev->allocate_descriptor_table(state.layout, 0, &slot.composition)) {
        renodx::utils::log::e("FF7 DLAA: descriptor allocation failed.");
        return;
      }
    }
    state.failed = false;
  }
  auto& state = *recording;
  renodx::utils::dlss::temporal::CameraState camera = {
      .right = {right[0], right[1], right[2]},
      .up = {up[0], up[1], up[2]},
      .forward = {forward[0], forward[1], forward[2]},
  };
  if (renodx::utils::dlss::temporal::OrthonormalizeCamera(&camera) && state.previous_camera.valid && !state.reset) {
    using renodx::utils::dlss::temporal::Dot;
    const float trace = Dot(camera.right, state.previous_camera.right)
                        + Dot(camera.up, state.previous_camera.up)
                        + Dot(camera.forward, state.previous_camera.forward);
    // The relative rotation has trace 1 + 2 cos(angle). Avoid acos for the cut test.
    state.reset = trace <= 1.f + 2.f * std::cos(0.35f);
  }
  state.previous_camera = camera;
  auto& slot = state.bindings[state.submitted % state.bindings.size()];
  const auto model_hint = preset.load();
  const bool resize = w != state.width || h != state.height;
  const auto retire = (resize || state.active_model != model_hint) ? state.submitted : slot.retire;
  if (retire && (!dev->wait(state.completion, retire) || dev->get_completed_fence_value(state.completion) == UINT64_MAX)) {
    renodx::utils::log::e("FF7 DLAA: GPU retirement failed.");
    state.failed = true;
    return;
  }
  if (resize) {
    state.ReleaseTextures();
    const auto texture = [&](format fmt, resource_usage usage, resource* out, resource_view* binding) {
      const auto next = (out == &state.combined ? resource_usage::copy_source : resource_usage::shader_resource);
      const resource_desc spec(w, h, 1, 1, fmt, 1, memory_heap::gpu_only, write | next);
      return dev->create_resource(spec, nullptr, write, out) && dev->create_resource_view(*out, usage, resource_view_desc(fmt), binding);
    };
    if (!texture(format::r16g16_float, write, &state.motion, &state.motion_uav)
        || !texture(format::r32_float, write, &state.scene_depth, &state.depth_uav)
        || !texture(rgba, resource_usage::shader_resource, &state.output, &state.output_srv)
        || !texture(rgba, write, &state.combined, &state.combined_uav)) {
      renodx::utils::log::e("FF7 DLAA: texture allocation failed.");
      state.failed = true;
      return;
    }
    state.width = w;
    state.height = h;
    state.reset = true;
  }
  if (slot.vanilla.handle) dev->destroy_resource_view(slot.vanilla);
  slot.vanilla = {};
  if (!dev->create_resource_view(vanilla, resource_usage::shader_resource, resource_view_desc(rgba), &slot.vanilla)) {
    renodx::utils::log::e("FF7 DLAA: missing TAA output view.");
    return;
  }
  // Motion reads through row 122. The exposure read above already proves 129 rows are available.
  const buffer_range constants{view->buffer, view->offset, 2048};
  const auto bind = [&](descriptor_table table, resource_view first, resource_view second, resource_view dest) {
    const resource_view inputs[] = {first, second};
    dev->update_descriptors({.table = table, .count = 2, .type = descriptor_type::texture_shader_resource_view, .descriptors = inputs});
    const resource_view outputs[] = {dest, state.depth_uav};
    dev->update_descriptors({.table = table, .binding = 2, .count = 2, .type = descriptor_type::texture_unordered_access_view, .descriptors = outputs});
    dev->update_descriptors({.table = table, .binding = 4, .count = 1, .type = descriptor_type::constant_buffer, .descriptors = &constants});
  };
  bind(slot.motion, depth_view, velocity, state.motion_uav);
  bind(slot.composition, state.output_srv, slot.vanilla, state.combined_uav);
  const auto dispatch = [&](pipeline shader, descriptor_table table) {
    list->bind_pipeline(pipeline_stage::all_compute, shader);
    list->bind_descriptor_tables(shader_stage::compute, state.layout, 0, 1, &table);
    list->dispatch((w + 7) / 8, (h + 7) / 8, 1);
  };
  auto* commands = reinterpret_cast<ID3D12GraphicsCommandList*>(list->get_native());
  state.pending = list;
  list->barrier(depth, pixel, read);
  list->barrier(packed, pixel, read);
  dispatch(state.decode, slot.motion);
  list->barrier(packed, read, pixel);
  list->barrier(depth, read, pixel);
  list->barrier(state.motion, write, read);
  list->barrier(state.scene_depth, write, read);

  auto result = state.ngx.TryPrepare(commands, w, h, DXGI_FORMAT_R16G16B16A16_FLOAT, model_hint);
  if (NVSDK_NGX_SUCCEED(result)) {
    state.reset |= state.active_model != model_hint;
    state.active_model = model_hint;
    list->barrier(color, pixel, read);
    const auto native = [](resource value) { return reinterpret_cast<ID3D12Resource*>(value.handle); };
    result = state.ngx.TryEvaluate(commands, native(color), native(state.scene_depth), native(state.motion), native(state.output),
                                   (*jitter)[0] * w * 0.5f, (*jitter)[1] * h * -0.5f, pre_exposure, state.reset);
    list->barrier(color, read, pixel);
  }
  list->barrier(state.scene_depth, read, write);
  list->barrier(state.motion, read, write);
  // NGX records outside ReShade's state cache, including during feature creation.
  list->bind_descriptor_tables(shader_stage::compute, state.layout, 0, 0, nullptr);
  if (NVSDK_NGX_SUCCEED(result)) {
    list->barrier(vanilla, resource_usage::render_target, read);
    list->barrier(state.output, write, read);
    dispatch(state.compose, slot.composition);
    list->barrier(state.output, read, write);
    list->barrier(state.combined, write, resource_usage::copy_source);
    list->barrier(vanilla, read, resource_usage::copy_dest);
    list->copy_texture_region(state.combined, 0, nullptr, vanilla, 0, nullptr);
    list->barrier(vanilla, resource_usage::copy_dest, resource_usage::render_target);
    list->barrier(state.combined, resource_usage::copy_source, write);
    state.selected = true;
  }
  snapshot->Apply();
  if (NVSDK_NGX_FAILED(result)) renodx::utils::log::e("FF7 DLAA: recording failed: ", static_cast<unsigned>(result));
}

}  // namespace ff7remake::reconstruction

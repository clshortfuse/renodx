/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d11.h>
#include <d3d12.h>
#include <d3d9.h>
#include <dxgi.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#include <windef.h>

#include <frozen/unordered_map.h>
#include <atomic>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <include/reshade_api_device.hpp>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include <gtl/phmap.hpp>
#include <include/reshade.hpp>

#include "../utils/bitwise.hpp"
#include "../utils/cross_addon.hpp"
#include "../utils/custom_command_list.hpp"
#include "../utils/data.hpp"
#include "../utils/device_proxy.hpp"
#include "../utils/device_upgrade.hpp"
#include "../utils/display_ownership.hpp"
#include "../utils/dlss/streamline.hpp"
#include "../utils/draw.hpp"
#include "../utils/format.hpp"
#include "../utils/gpu_fence.hpp"
#include "../utils/log.hpp"
#include "../utils/mutex.hpp"
#include "../utils/pipeline.hpp"
#include "../utils/resource.hpp"
#include "../utils/resource_upgrade.hpp"
#include "../utils/state.hpp"
#include "../utils/swapchain.hpp"
#include "../utils/swapchain_handler.hpp"
#include "../utils/windowing.hpp"

namespace renodx::mods::swapchain::v2 {

// Only one addon per process may call v2::Use. DeviceData belongs to that addon.

static bool enable_upgrade = true;
static bool uses_bridge_output = false;
static utils::swapchain::Handler swapchain_handler;
// The output callback and reset are serialized with device_proxy recordings.
// Each backbuffer/queue retains a renderer for every independently retired list.
static std::unordered_map<uint64_t,
                          std::unordered_map<reshade::api::command_queue*,
                                             std::unordered_map<reshade::api::command_list*,
                                                                std::unique_ptr<utils::swapchain::Handler>>>>
    bridge_renderers_by_back_buffer;
static reshade::api::swapchain* bridge_source_swapchain = nullptr;
static utils::resource::ResourceUpgradeInfo bridge_clone_target = {
    .new_format = reshade::api::format::r16g16b16a16_float,
    .use_resource_view_hot_swap = true,
    .usage_set = static_cast<uint32_t>(reshade::api::resource_usage::shader_resource
                                     | reshade::api::resource_usage::render_target),
    .view_upgrades = utils::resource::VIEW_UPGRADES_RGBA16F,
    .use_resource_view_cloning_and_upgrade = true,
};

static void ResetBridgeRenderers() {
  utils::swapchain::Handler::DestroyRecordings(&bridge_renderers_by_back_buffer);
}

static void PrepareBridgeSwapchainSource(reshade::api::swapchain* swapchain,
                                        reshade::api::command_queue* queue = nullptr) {
  if (!utils::device_proxy::IsSelectedHostSwapchain(swapchain)
      || !utils::device_proxy::IsProxyRuntimeAccessible()
      || !utils::bitwise::HasFlag(utils::device_proxy::shared.data->device_proxy_features.load(),
                                 static_cast<uint32_t>(utils::device_proxy::DEVICE_PROXY_FEATURE_OUTPUT))
      || utils::device_proxy::IsProxyDevice(swapchain->get_device())
      || !utils::device_proxy::IsSwapchainHandlerSelected(&swapchain_handler)) return;
  bridge_source_swapchain = swapchain;
  {
    const std::shared_lock lock(utils::device_proxy::shared.data->backend_mutex);
    bridge_clone_target.new_format = utils::device_proxy::shared.data->output_configuration.target_intermediate_format;
  }
  switch (bridge_clone_target.new_format) {
    case reshade::api::format::r16g16b16a16_float:
      bridge_clone_target.view_upgrades = utils::resource::VIEW_UPGRADES_RGBA16F;
      break;
    case reshade::api::format::r8g8b8a8_unorm:
      bridge_clone_target.view_upgrades = utils::resource::VIEW_UPGRADES_RGBA8_UNORM;
      break;
    case reshade::api::format::r10g10b10a2_unorm:
      bridge_clone_target.view_upgrades = utils::resource::VIEW_UPGRADES_R10G10B10A2_UNORM;
      break;
    default:
      utils::log::e("swapchain: unsupported bridge clone format");
      assert(false && "Unsupported bridge clone format");
      return;
  }
  utils::swapchain::Handler::PrepareSourceClones(swapchain, queue, &bridge_clone_target);
}

// Declare the backend requirement before Use; it does not select SDR or HDR.
inline void RequireOutputDevice(reshade::api::device_api source_api,
                                reshade::api::device_api required_api,
                                bool requires_presentation) {
  if (source_api == required_api) return;
  auto features = static_cast<uint32_t>(utils::device_proxy::DEVICE_PROXY_FEATURE_DEVICE);
  if (requires_presentation) {
    features |= utils::device_proxy::DEVICE_PROXY_FEATURE_OUTPUT;
  }
  if (utils::device_proxy::use_device_proxy) {
    utils::device_proxy::device_proxy_features |= features;
  } else {
    utils::device_proxy::device_proxy_features = features;
  }
  utils::device_proxy::use_device_proxy = true;
  utils::device_proxy::SetProxyDeviceTarget(required_api);
}

static void OnFinishPresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
  if (uses_bridge_output) {
    PrepareBridgeSwapchainSource(swapchain, queue);
  } else {
    swapchain_handler.AfterPresent();
  }
}

using ResourceUpgradeInfo = utils::resource::ResourceUpgradeInfo;
using SwapChainUpgradeTarget = utils::resource::ResourceUpgradeInfo;

struct __declspec(uuid("ae120887-1452-4d54-b697-b27e84d0b616")) NativeComposition {
  std::unordered_map<uint64_t, std::unique_ptr<utils::draw::SwapchainProxyPass>> passes_by_back_buffer;
};

struct OuterRecording {
  utils::custom_command_list::CustomCommandList<reshade::api::device_api::d3d12> commands;
  utils::gpu_fence::Fence fence;
  utils::swapchain::Handler pass;
  uint64_t retirement = 0;

  OuterRecording(reshade::api::device* device, UINT node_mask, const utils::swapchain::HandlerSettings& settings)
      : commands(utils::custom_command_list::Create<reshade::api::device_api::d3d12>(device, D3D12_COMMAND_LIST_TYPE_DIRECT, node_mask)),
        fence(device), pass(settings) {}

  ~OuterRecording() {
    if (commands != nullptr) {
      if (!fence.WaitForCompletion(retirement)) {
        utils::log::e("swapchain v2: cannot release outer recording before GPU retirement");
        std::terminate();
      }
      pass.Destroy(commands->get_device());
    }
  }
};

struct OuterBuffer {
  reshade::api::device* device;
  Microsoft::WRL::ComPtr<ID3D12Resource> original;
  reshade::api::resource replacement;
  std::vector<std::unique_ptr<OuterRecording>> recordings;

  ~OuterBuffer() {
    recordings.clear();
    utils::resource::OnDestroyResource(device, replacement);
    device->destroy_resource(replacement);
  }
};

struct __declspec(uuid("162dd05e-7240-4be9-a413-016a163433db")) OuterComposition {
  const std::shared_ptr<std::atomic_uint32_t> conversions =
      std::allocate_shared<std::atomic_uint32_t>(utils::cross_addon::allocator<std::atomic_uint32_t>{}, 0u);
  std::shared_mutex mutex;
  std::unordered_map<UINT, OuterBuffer> buffers;
};

struct __declspec(uuid("9b967dd3-cf41-47ae-aba3-e4163cec0afa")) DeviceData {
  std::shared_mutex mutex;

  std::unordered_map<reshade::api::swapchain*, reshade::api::swapchain_desc> upgraded_swapchains;

  reshade::api::resource_desc primary_swapchain_resource_desc;

  bool prevent_full_screen = false;
  bool fake_fullscreen_pending = false;

  reshade::api::pipeline_layout swap_chain_proxy_layout = {0};
  reshade::api::pipeline swap_chain_proxy_pipeline = {0};
  reshade::api::sampler swap_chain_proxy_sampler = {0};

  std::span<const std::uint8_t> swap_chain_proxy_vertex_shader;
  std::span<const std::uint8_t> swap_chain_proxy_pixel_shader;
  int32_t expected_constant_buffer_index = -1;
  uint32_t expected_constant_buffer_space = 0;
  bool swapchain_proxy_revert_state = false;

  // When proxying, use this clone info on swap chain and its views
  utils::resource::ResourceUpgradeInfo swap_chain_clone_info = {
      .new_format = reshade::api::format::r16g16b16a16_float,
      .usage_set =
          static_cast<uint32_t>(
              reshade::api::resource_usage::shader_resource
              | reshade::api::resource_usage::render_target),
      .use_resource_view_cloning_and_upgrade = true,
  };

  // When upgrading, use this upgrade info on swap chain and its views
  utils::resource::ResourceUpgradeInfo swap_chain_upgrade_info = {
      .new_format = reshade::api::format::r16g16b16a16_float,
      .usage_set =
          static_cast<uint32_t>(
              reshade::api::resource_usage::shader_resource
              | reshade::api::resource_usage::render_target),
      .use_resource_view_cloning_and_upgrade = true,
  };

  HWND primary_swapchain_window = nullptr;

  reshade::api::swapchain_desc swapchain_desc = {};
};

// Variables

static bool attached = false;
static bool use_streamline = false;
static bool device_proxy_attached = false;
static std::vector<utils::resource::ResourceUpgradeInfo> resource_upgrade_infos = {};

// Legacy name
[[deprecated("Use resource_upgrade_infos instead")]]
static std::vector<utils::resource::ResourceUpgradeInfo>& swap_chain_upgrade_targets = resource_upgrade_infos;
static reshade::api::format target_format = reshade::api::format::r16g16b16a16_float;
static std::atomic<reshade::api::color_space> target_color_space = reshade::api::color_space::extended_srgb_linear;
static std::atomic_bool live_color_requested = false;
struct NativeOutput {
  reshade::api::device* device;
  reshade::api::color_space last_requested_color_space;
  reshade::api::effect_runtime* runtime = nullptr;
};
static utils::data::ParallelFlatHashMap<uint64_t, NativeOutput, std::shared_mutex> outputs_by_native_swapchain;
static std::atomic_bool set_color_space = true;
static bool use_shared_device = false;
static bool& use_resource_cloning = utils::resource::upgrade::use_resource_cloning;
static bool& use_resource_cloning_dx12_only = utils::resource::upgrade::use_resource_cloning_dx12_only;
static bool use_resize_buffer = false;
static bool use_resize_buffer_on_set_full_screen = false;
static bool use_resize_buffer_on_demand = false;
static bool use_resize_buffer_on_present = false;
[[deprecated("No-op: host/proxy dependencies use GPU fence waits")]]
static bool& device_proxy_wait_idle_source = utils::device_proxy::device_proxy_wait_idle_source;
[[deprecated("No-op: host/proxy dependencies use GPU fence waits")]]
static bool& device_proxy_wait_idle_destination = utils::device_proxy::device_proxy_wait_idle_destination;
static bool upgrade_resource_views = true;
static bool prevent_full_screen = true;
static bool block_focus_loss = false;
static utils::windowing::WindowMessageCallback on_window_message = nullptr;
static bool force_borderless = true;
static bool force_screen_tearing = true;
static bool swapchain_proxy_compatibility_mode = true;
static bool swapchain_proxy_revert_state = false;
static bool& use_device_proxy = utils::device_proxy::use_device_proxy;
static reshade::api::device_api& proxy_device_target = utils::device_proxy::proxy_device_target;
static bool& use_auto_cloning = utils::resource::upgrade::use_auto_cloning;
static bool prevent_multiple_flip_swapchains_per_window = true;

static bool& bypass_dummy_windows = utils::swapchain::bypass_dummy_windows;
[[deprecated("Use use_auto_cloning instead")]]
static bool& use_auto_upgrade = utils::resource::upgrade::use_auto_cloning;
static gtl::flat_hash_set<std::string>& ignored_window_class_names = utils::swapchain::ignored_window_class_names;
static gtl::flat_hash_set<reshade::api::device_api>& ignored_device_apis = utils::swapchain::ignored_device_apis;
static reshade::api::format swap_chain_proxy_format = reshade::api::format::r16g16b16a16_float;
static std::span<const std::uint8_t> swap_chain_proxy_vertex_shader = {};
static std::span<const std::uint8_t> swap_chain_proxy_pixel_shader = {};
static int32_t expected_constant_buffer_index = -1;
static uint32_t expected_constant_buffer_space = 0;
static float* shader_injection = nullptr;
static size_t shader_injection_size = 0;
struct SwapChainProxyShaders {
  std::span<const std::uint8_t> vertex_shader;
  std::span<const std::uint8_t> pixel_shader;
};
static std::unordered_map<reshade::api::device_api, SwapChainProxyShaders> swap_chain_proxy_shaders = {};
static thread_local std::optional<reshade::api::swapchain_desc> original_swapchain_desc;
static thread_local std::optional<reshade::api::swapchain_desc> upgraded_swapchain_desc;
static thread_local std::optional<reshade::api::resource> local_original_resource;
static thread_local std::optional<reshade::api::resource_desc> local_original_resource_desc;
static thread_local std::optional<reshade::api::resource_view_desc> local_original_resource_view_desc;
static thread_local bool local_swapchain_resize = false;
static utils::data::ParallelNodeHashMap<HWND, gtl::flat_hash_set<reshade::api::swapchain*>, std::shared_mutex> flip_swapchains_by_window;
static utils::data::ParallelNodeHashMap<HWND, gtl::flat_hash_set<reshade::api::swapchain*>, std::shared_mutex> hooked_swapchains_by_window;

static DXGI_FORMAT OnStreamlineCreateSwapchainFormat(DXGI_FORMAT format) {
  if (enable_upgrade && target_format == reshade::api::format::r10g10b10a2_unorm) {
    return DXGI_FORMAT_R10G10B10A2_UNORM;
  }
  return format;
}

// Methods

static void DeviceProxyThread() {
  // Moved to utils::device_proxy
}

static IUnknown* GetDeviceProxy(renodx::utils::resource::ResourceInfo* host_resource_info, HWND hwnd = nullptr) {
  return renodx::utils::device_proxy::GetDeviceProxy(host_resource_info->desc, hwnd);
}

// clang-format off











































// THIS SPACE INTENTIONALLY LEFT BLANK

// clang-format on

static bool UsingSwapchainCompatibilityMode() {
  return swapchain_proxy_compatibility_mode && (target_format == swap_chain_proxy_format);
}

static void RemoveWindowBorder(HWND window) {
  renodx::utils::windowing::RemoveWindowBorder(window);
}

static void CheckSwapchainSize(
    reshade::api::swapchain* swapchain,
    const reshade::api::resource_desc& buffer_desc) {
  if (!prevent_full_screen && !force_borderless) return;
  HWND output_window = static_cast<HWND>(swapchain->get_hwnd());
  if (output_window == nullptr) {
#ifdef DEBUG_LEVEL_2
    reshade::log::message(reshade::log::level::debug, "No HWND?");
#endif
    return;
  }

  if (utils::swapchain::IsDXGI(swapchain)) {
    auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(swapchain->get_native());

    if (prevent_full_screen) {
      IDXGIFactory2* factory;
      if (SUCCEEDED(native_swapchain->GetParent(IID_PPV_ARGS(&factory)))) {
        factory->MakeWindowAssociation(output_window, DXGI_MWA_NO_WINDOW_CHANGES);
#ifdef DEBUG_LEVEL_2
        reshade::log::message(reshade::log::level::debug, "mods::swapchain::CheckSwapchainSize(set DXGI_MWA_NO_WINDOW_CHANGES)");
#endif
        factory->Release();
        factory = nullptr;
      } else {
        reshade::log::message(reshade::log::level::error, "mods::swapchain::CheckSwapchainSize(could not find DXGI factory)");
      }
    }
  }

  if (force_borderless) {
    utils::windowing::RemoveWindowBorder(output_window);

    HMONITOR monitor = MonitorFromWindow(output_window, MONITOR_DEFAULTTONEAREST);
    if (monitor == nullptr) {
      reshade::log::message(reshade::log::level::error, "mods::swapchain::OnSetFullscreenState(could not get monitor)");
      return;
    }
    MONITORINFO monitor_info = {};
    monitor_info.cbSize = sizeof(MONITORINFO);

    GetMonitorInfo(monitor, &monitor_info);

    const int screen_width = monitor_info.rcMonitor.right - monitor_info.rcMonitor.left;
    const int screen_height = monitor_info.rcMonitor.bottom - monitor_info.rcMonitor.top;

#ifdef DEBUG_LEVEL_2
    std::stringstream s;
    s << "mods::swapchain::CheckSwapchainSize(";
    s << "screen_width: " << screen_width;
    s << ", screen_height: " << screen_height;
    s << ", buffer_width: " << buffer_desc.texture.width;
    s << ", buffer_height: " << buffer_desc.texture.height;
    s << ", buffer_format: " << buffer_desc.texture.format;
    s << ", target_format: " << target_format;
    s << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif

    if (screen_width != buffer_desc.texture.width) return;
    if (screen_height != buffer_desc.texture.height) return;
    // if (window_rect.top == 0 && window_rect.left == 0) return;

    utils::windowing::SetWindowPositionAndSize(
        output_window,
        monitor_info.rcMonitor.left,
        monitor_info.rcMonitor.top,
        buffer_desc.texture.width,
        buffer_desc.texture.height);
  }
}

static bool OnSwapchainWindowMessage(
    HWND hwnd,
    UINT msg,
    WPARAM wparam,
    LPARAM lparam,
    LRESULT* out_result,
    void* callback_context) {
  if (block_focus_loss) {
    if (msg == WM_NCACTIVATE && wparam == FALSE) {
      *out_result = TRUE;
      return true;
    }
    if ((msg == WM_ACTIVATEAPP && wparam == FALSE)
        || (msg == WM_ACTIVATE && LOWORD(wparam) == WA_INACTIVE)
        || msg == WM_KILLFOCUS) {
      *out_result = 0;
      return true;
    }
  }
  if (on_window_message != nullptr
      && on_window_message(hwnd, msg, wparam, lparam, out_result, callback_context)) {
    return true;
  }
  if (msg == WM_ACTIVATEAPP && (wparam != FALSE)) {
    utils::windowing::RestoreWindowIfMinimized(hwnd, true);
  }
  return false;
}

static reshade::api::descriptor_table_update CloneDescriptorUpdateWithResourceView(
    const reshade::api::descriptor_table_update& update,
    const reshade::api::resource_view& view,
    const uint32_t& index = 0) {
  return renodx::utils::descriptor::CloneDescriptorUpdateWithResourceView(update, view, index);
}

static bool FlushResourceViewInDescriptorTable(
    reshade::api::device* device,
    const reshade::api::resource& resource) {
  return renodx::utils::resource::upgrade::FlushResourceViewInDescriptorTable(device, resource);
}

inline bool ActivateCloneHotSwap(
    reshade::api::device* device,
    const reshade::api::resource_view& resource_view) {
  return utils::resource::upgrade::ActivateCloneHotSwap(device, resource_view);
}

inline bool DeactivateCloneHotSwap(
    reshade::api::device* device,
    const reshade::api::resource_view& resource_view) {
  return utils::resource::upgrade::DeactivateCloneHotSwap(device, resource_view);
}

[[deprecated("Use CloneResource(const reshade::api::resource& resource) instead")]]
inline reshade::api::resource CloneResource(utils::resource::ResourceInfo* resource_info) {
  return renodx::utils::resource::upgrade::CloneResource(resource_info);
}

inline reshade::api::resource CloneResource(const reshade::api::resource& resource) {
  return renodx::utils::resource::upgrade::CloneResource(resource);
}

inline void SetupSwapchainProxyLayout(reshade::api::device* device, DeviceData* data) {
  // moved to utils::device_proxy
}

[[deprecated("Use GetResourceClone(const reshade::api::resource& resource) instead")]]
inline reshade::api::resource GetResourceClone(utils::resource::ResourceInfo* resource_info = nullptr) {
  return utils::resource::upgrade::GetResourceClone(resource_info);
}

inline reshade::api::resource GetResourceClone(const reshade::api::resource& resource) {
  return utils::resource::upgrade::GetResourceClone(resource);
}

[[deprecated("Use GetResourceViewClone(const reshade::api::resource_view& view) instead")]]
inline reshade::api::resource_view GetResourceViewClone(
    utils::resource::ResourceViewInfo* resource_view_info = nullptr) {
  if (resource_view_info == nullptr) return {0u};
  return utils::resource::upgrade::GetResourceViewClone(resource_view_info->view);
}

inline reshade::api::resource_view GetResourceViewClone(const reshade::api::resource_view& view) {
  return utils::resource::upgrade::GetResourceViewClone(view);
}

inline reshade::api::resource_view* ApplyRenderTargetClones(
    const reshade::api::resource_view* rtvs,
    const uint32_t& count) {
  return utils::resource::upgrade::ApplyRenderTargetClones(rtvs, count);
}

inline reshade::api::render_pass_render_target_desc* ApplyRenderTargetClones(
    const reshade::api::render_pass_render_target_desc* rts,
    const uint32_t& count) {
  return utils::resource::upgrade::ApplyRenderTargetClones(rts, count);
}

inline void RewriteRenderTargets(
    reshade::api::command_list* cmd_list,
    const uint32_t& count,
    const reshade::api::resource_view* rtvs,
    const reshade::api::resource_view& dsv) {
  renodx::utils::resource::upgrade::RewriteRenderTargets(cmd_list, count, rtvs, dsv);
}

inline void DiscardDescriptors(reshade::api::command_list* cmd_list) {
  utils::resource::upgrade::DiscardDescriptors(cmd_list);
}

inline void FlushDescriptors(reshade::api::command_list* cmd_list) {
  utils::resource::upgrade::FlushDescriptors(cmd_list);
}

inline void DrawSwapChainProxy(reshade::api::swapchain* swapchain, reshade::api::command_queue* queue) {
}

static void SetUseHDR10(const bool& value = true) {
  if (value) {
    target_format = reshade::api::format::r10g10b10a2_unorm;
    target_color_space = reshade::api::color_space::hdr10_st2084;
  } else {
    target_format = reshade::api::format::r16g16b16a16_float;
    target_color_space = reshade::api::color_space::extended_srgb_linear;
  }
  utils::device_proxy::SetTargetFormat(target_format);
  utils::device_proxy::SetTargetColorSpace(target_color_space);
}

/// Selects output signaling without changing storage format. The caller supplies matching encoded pixels.
static void SetColorSpace(reshade::api::color_space value) {
  target_color_space.store(value, std::memory_order_release);
  set_color_space.store(true, std::memory_order_release);
  live_color_requested.store(true, std::memory_order_release);
  utils::device_proxy::SetTargetColorSpace(value);
}

inline void SetUpgradeResourceViews(const bool& value = true) {
  upgrade_resource_views = value;
}

// Hooks

static void OnInitDevice(reshade::api::device* device) {
  if (ignored_device_apis.contains(device->get_api())) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "mods::swapchain::OnInitDevice(Abort from ignored device api: ";
    s << static_cast<uint32_t>(device->get_api());
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    return;
  }
#ifdef DEBUG_LEVEL_0
  std::stringstream s;
  s << "mods::swapchain::OnInitDevice(";
  s << PRINT_PTR((uintptr_t)(device));
  s << ", native: " << PRINT_PTR((uintptr_t)(device->get_native()));
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
  if (device->get_api() == reshade::api::device_api::opengl
      && utils::device_proxy::UseProxyRequested()) {
    static std::once_flag ownership_once;
    std::call_once(ownership_once, []() {
      if (!utils::display_ownership::EnableExclusiveFallback([]() {
            auto* const proxy = utils::device_proxy::shared.data;
            return proxy != nullptr
                   && proxy->proxy_reshade_device.load(std::memory_order_acquire) != nullptr
                   && utils::device_proxy::IsProxyRuntimeAccessible();
          })) {
        utils::log::e("swapchain v2: display ownership protection unavailable; device proxy disabled");
        utils::device_proxy::SetProxyEnabled(false);
      }
    });
  }
  auto* data = renodx::utils::data::Create<DeviceData>(device);

  const bool upgrade_infos_set = renodx::utils::resource::upgrade::SetUpgradeInfos(device, resource_upgrade_infos);
  assert(upgrade_infos_set && "utils::resource::upgrade::SetUpgradeInfos failed");
  if (!upgrade_infos_set) {
    reshade::log::message(reshade::log::level::error, "mods::swapchain::OnInitDevice(SetUpgradeInfos failed)");
  }

  const bool prevent_exclusive = utils::device_proxy::UseProxyRequested() || (enable_upgrade && prevent_full_screen);
  data->prevent_full_screen = prevent_exclusive;

  if (prevent_exclusive && device->get_api() == reshade::api::device_api::d3d9) {
    auto* native_device = reinterpret_cast<IDirect3DDevice9*>(device->get_native());
    const HRESULT hr = native_device->SetDialogBoxMode(TRUE);
    if (FAILED(hr)) {
      std::stringstream s;
      s << "mods::swapchain::OnInitDevice(SetDialogBoxMode failed: hr=0x";
      s << std::hex << static_cast<uint32_t>(hr) << std::dec << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
    } else {
#ifdef DEBUG_LEVEL_0
      reshade::log::message(reshade::log::level::debug,
                            "mods::swapchain::OnInitDevice(SetDialogBoxMode enabled)");
#endif
    }
  }

  if (!swap_chain_proxy_shaders.empty()) {
    if (auto pair = swap_chain_proxy_shaders.find(device->get_api());
        pair != swap_chain_proxy_shaders.end()) {
      data->swap_chain_proxy_vertex_shader = pair->second.vertex_shader;
      data->swap_chain_proxy_pixel_shader = pair->second.pixel_shader;
    }
  } else {
    data->swap_chain_proxy_vertex_shader = swap_chain_proxy_vertex_shader;
    data->swap_chain_proxy_pixel_shader = swap_chain_proxy_pixel_shader;
  }
  data->swapchain_proxy_revert_state = swapchain_proxy_revert_state;
  data->expected_constant_buffer_index = expected_constant_buffer_index;
  data->expected_constant_buffer_space = expected_constant_buffer_space;
}

static void ReleaseBridgeSource(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
  swapchain_handler.ReleaseSource(queue, swapchain, &bridge_source_swapchain);
}

static bool RenderBridgeOutput(reshade::api::command_list* commands,
                               reshade::api::command_queue* queue,
                               reshade::api::swapchain*,
                               reshade::api::resource source,
                               reshade::api::resource target,
                               const utils::swapchain::HandlerRecordingCompletion& completion) {
  if (bridge_renderers_by_back_buffer.empty()) {
    const auto* output = utils::data::Get<DeviceData>(commands->get_device());
    if (output == nullptr) {
      utils::log::e("swapchain v2: selected bridge output has no device data");
      return false;
    }
    swapchain_handler.settings = {
        .vertex_shader = output->swap_chain_proxy_vertex_shader,
        .pixel_shader = output->swap_chain_proxy_pixel_shader,
        .expected_constant_buffer_index = output->expected_constant_buffer_index,
        .expected_constant_buffer_space = output->expected_constant_buffer_space,
        .shader_injection = shader_injection,
        .shader_injection_size = shader_injection_size,
    };
  }
  return swapchain_handler.RenderOutput(&bridge_renderers_by_back_buffer[target.handle][queue][commands],
                                        commands, source, target, completion);
}

static bool OnOuterGetBuffer(IDXGISwapChain* chain, UINT index, REFIID iid, IUnknown* resource, IUnknown** result) {
  auto* paired = utils::dlss::streamline::FindReShadeSwapchain(chain);
  if (paired == nullptr) return true;
  auto* composition = utils::data::Get<OuterComposition>(paired);
  if (composition == nullptr) return true;
  Microsoft::WRL::ComPtr<ID3D12Resource> original;
  if (FAILED(resource->QueryInterface(IID_PPV_ARGS(&original)))) return true;
  const reshade::api::resource handle{reinterpret_cast<uintptr_t>(original.Get())};
  reshade::api::device* device = nullptr;
  reshade::api::resource_desc desc{};
  if (!utils::resource::GetLiveResourceInfo(handle, [&](const auto& info) {
        device = info.device;
        desc = info.desc;
      })) return true;
  auto* data = utils::data::Get<DeviceData>(device);
  if (data == nullptr) return true;
  const std::unique_lock lock(composition->mutex);
  auto& buffers = composition->buffers;
  auto it = buffers.find(index);
  const bool first_acquisition = it == buffers.end();
  if (first_acquisition) {
    desc.texture.format = data->swap_chain_clone_info.new_format;
    desc.flags = reshade::api::resource_flags::none;
    desc.usage |= reshade::api::resource_usage::shader_resource | reshade::api::resource_usage::render_target;
    reshade::api::resource replacement{};
    if (!device->create_resource(desc, nullptr, reshade::api::resource_usage::present, &replacement)) {
      utils::log::e("swapchain v2: failed to create outer replacement buffer ", index);
      return false;
    }
    utils::resource::OnInitResource(device, desc, nullptr, reshade::api::resource_usage::present, replacement);
    it = buffers.try_emplace(index, device, std::move(original), replacement).first;
  }
  const HRESULT hr = reinterpret_cast<ID3D12Resource*>(it->second.replacement.handle)->QueryInterface(iid, reinterpret_cast<void**>(result));
  if (FAILED(hr)) {
    utils::log::e("swapchain v2: replacement buffer interface unavailable: ", hr);
    if (first_acquisition) buffers.erase(it);
  }
  return false;
}

static HRESULT OnOuterBeforeResize(IDXGISwapChain* chain) {
  auto* paired = utils::dlss::streamline::FindReShadeSwapchain(chain);
  if (paired == nullptr) return S_OK;
  auto* composition = utils::data::Get<OuterComposition>(paired);
  if (composition == nullptr) return S_OK;
  const std::unique_lock lock(composition->mutex);
  for (const auto& [index, buffer] : composition->buffers) {
    for (const auto& recording : buffer.recordings) {
      if (!recording->fence.IsComplete(recording->retirement)) return E_FAIL;
    }
  }
  composition->buffers.clear();
  return S_OK;
}

static bool OnOuterPresent(IDXGISwapChain* chain, UINT, UINT flags, const DXGI_PRESENT_PARAMETERS*, bool, bool after, HRESULT,
                           utils::dlss::streamline::internal::swapchain::GameFacingPresentScope* scope) {
  if (after) return true;
  if ((flags & DXGI_PRESENT_TEST) != 0) return true;
  auto* paired = utils::dlss::streamline::FindReShadeSwapchain(chain);
  if (paired == nullptr) return true;
  auto* composition = utils::data::Get<OuterComposition>(paired);
  if (composition == nullptr) return true;
  Microsoft::WRL::ComPtr<IDXGISwapChain3> indexed;
  if (FAILED(chain->QueryInterface(IID_PPV_ARGS(&indexed)))) return true;
  const UINT index = indexed->GetCurrentBackBufferIndex();
  const std::unique_lock lock(composition->mutex);
  const auto found = composition->buffers.find(index);
  if (found == composition->buffers.end()) return true;
  auto& buffer = found->second;
  auto* data = utils::data::Get<DeviceData>(buffer.device);
  const reshade::api::resource target{reinterpret_cast<uintptr_t>(buffer.original.Get())};
  Microsoft::WRL::ComPtr<utils::dlss::streamline::SwapchainData> owner_data;
  UINT size = sizeof(void*);
  Microsoft::WRL::ComPtr<IUnknown> owner;
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
  if (SUCCEEDED(chain->GetPrivateData(__uuidof(utils::dlss::streamline::SwapchainData), &size, owner_data.GetAddressOf()))) {
    owner.Attach(owner_data->GetOwner(reshade::api::device_api::d3d12));
  }
  if (!owner || FAILED(owner.As(&queue))) {
    utils::log::e("swapchain v2: outer Present has no D3D12 queue");
    return false;
  }
  auto it = std::find_if(buffer.recordings.begin(), buffer.recordings.end(), [](const auto& slot) {
    return slot->fence.IsComplete(slot->retirement);
  });
  if (it == buffer.recordings.end()) {
    auto slot = std::make_unique<OuterRecording>(buffer.device, queue->GetDesc().NodeMask, utils::swapchain::HandlerSettings{
        .vertex_shader = data->swap_chain_proxy_vertex_shader, .pixel_shader = data->swap_chain_proxy_pixel_shader,
        .expected_constant_buffer_index = data->expected_constant_buffer_index,
        .expected_constant_buffer_space = data->expected_constant_buffer_space,
        .shader_injection = shader_injection, .shader_injection_size = shader_injection_size});
    if (!slot->commands) {
      utils::log::e("swapchain v2: outer Present command list unavailable");
      return false;
    }
    it = buffer.recordings.insert(it, std::move(slot));
  }
  auto& slot = **it;
  if (!utils::custom_command_list::Reset(slot.commands)) return false;
  auto* list = slot.commands.get();
  list->barrier(buffer.replacement, reshade::api::resource_usage::present, reshade::api::resource_usage::shader_resource_pixel);
  const bool rendered = slot.pass.TryRecordOutput(list, buffer.replacement, target);
  list->barrier(buffer.replacement, reshade::api::resource_usage::shader_resource_pixel, reshade::api::resource_usage::present);
  if (!utils::custom_command_list::Close(slot.commands)) return false;
  if (!rendered) {
    utils::log::e("swapchain v2: outer Present conversion was not recorded");
    return false;
  }
  ID3D12CommandList* submitted[]{reinterpret_cast<ID3D12GraphicsCommandList*>(list->get_native())};
  queue->ExecuteCommandLists(1, submitted);
  slot.retirement = utils::gpu_fence::QueueSignal(queue.Get(), &slot.fence);
  if (slot.retirement == utils::gpu_fence::NO_SIGNAL) {
    slot.retirement = utils::gpu_fence::QueueSignal(queue.Get(), &slot.fence);
    if (slot.retirement == utils::gpu_fence::NO_SIGNAL) {
      utils::log::e("swapchain v2: submitted conversion has no retirement point");
      std::terminate();
    }
  }
  scope->conversions = composition->conversions;
  scope->conversions->fetch_add(1u, std::memory_order_release);
  return true;
}

static void OnDestroyDevice(reshade::api::device* device) {
  std::stringstream s;
  s << "mods::swapchain::OnDestroyDevice(";
  s << reinterpret_cast<uintptr_t>(device);
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;

  renodx::utils::data::Delete(device, data);
}

inline void OnInitCommandList(reshade::api::command_list* cmd_list) {
}

static void OnDestroyCommandList(reshade::api::command_list* cmd_list) {
}

static bool ShouldModifySwapchain(HWND hwnd, reshade::api::device_api device_api) {
  return renodx::utils::swapchain::IsEligibleSwapchain(hwnd, device_api);
}

// Before CreatePipelineState
#if RESHADE_API_VERSION >= 17
static bool OnCreateSwapchain(reshade::api::device_api device_api, reshade::api::swapchain_desc& desc, void* hwnd) {
#else
static bool OnCreateSwapchain(reshade::api::swapchain_desc& desc, void* hwnd) {
  reshade::api::device_api device_api = reshade::api::device_api::d3d11;
#endif
  // When explicitly managing Streamline, leave downstream creation to that
  // integration without overwriting pending outer creation/resize bookkeeping.
  if (use_streamline && utils::dlss::streamline::IsCreatingSwapchain()) return false;
  if (!ShouldModifySwapchain(static_cast<HWND>(hwnd), device_api)) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "mods::swapchain::OnCreateSwapchain(Abort from ShouldModifySwapchain: ";
    s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    return false;
  }

  bool changed_color_space = false;
  bool resize = local_swapchain_resize;
  if (resize) {
    local_swapchain_resize = false;
  }
#ifdef DEBUG_LEVEL_0
  reshade::log::message(reshade::log::level::debug, "mods::swapchain::OnCreateSwapchain()");
#endif
  original_swapchain_desc = desc;
  upgraded_swapchain_desc.reset();
  if (!enable_upgrade) return false;

  if (!renodx::utils::bitwise::HasFlag(desc.back_buffer.usage, reshade::api::resource_usage::render_target)) {
    return false;
  }

  bool is_dxgi = false;
  bool is_vulkan = false;
  switch (device_api) {
    case reshade::api::device_api::d3d10:
    case reshade::api::device_api::d3d11:
    case reshade::api::device_api::d3d12:
      is_dxgi = true;
      break;
    case reshade::api::device_api::vulkan:
      is_vulkan = true;
      break;
    case reshade::api::device_api::d3d9:
    case reshade::api::device_api::opengl:
      break;
    default:
      assert(false);
      break;
  }

  auto old_fullscreen_state = desc.fullscreen_state;
  auto old_fullscreen_refresh_rate = desc.fullscreen_refresh_rate;
  auto old_format = desc.back_buffer.texture.format;
  auto old_present_mode = desc.present_mode;
  auto old_present_flags = desc.present_flags;
  auto old_buffer_count = desc.back_buffer_count;

  if (is_dxgi || is_vulkan) {
    if (!use_resize_buffer && !utils::device_proxy::UseProxyRequested()) {
      desc.back_buffer.texture.format = target_format;

      if (desc.back_buffer_count == 1) {
        // 0 is only for resize, so if game uses more than 2 buffers, that will be retained
        desc.back_buffer_count = 2;
      }
    }
  }

  if (is_dxgi) {
    if (!utils::device_proxy::IsCreatingProxySwapchain()
        && uses_bridge_output
        && utils::device_proxy::UseProxyRequested()) {
      if (device_api == reshade::api::device_api::d3d12) return false;
      switch (desc.present_mode) {
        case static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL):
          desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_SEQUENTIAL);
          break;
        case static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD):
          desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_DISCARD);
          break;
      }
      desc.present_flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
      desc.present_flags &= ~DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    } else if (!utils::device_proxy::UseProxyRequested()) {
      switch (desc.present_mode) {
        case static_cast<uint32_t>(DXGI_SWAP_EFFECT_SEQUENTIAL):
          desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL);
          break;
        case static_cast<uint32_t>(DXGI_SWAP_EFFECT_DISCARD):
          desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD);
          break;
      }

      if (!use_resize_buffer) {
        if (prevent_full_screen) {
          desc.present_flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
        }
        if (force_screen_tearing) {
          if (desc.present_mode != static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
              && desc.present_mode != static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD)) {
            reshade::log::message(reshade::log::level::warning, "mods::swapchain::OnCreateSwapchain(Force ALLOW_TEARING flag with non-flip present mode)");
          } else {
            desc.present_flags |= DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
          }
        }
      }
    }
  } else if (is_vulkan && set_color_space) {
#if RESHADE_API_VERSION >= 20
    desc.color_space = target_color_space;
    changed_color_space = true;
#else
    // Reshade API Version 20 introduced `color_space` in `reshade::api::swapchain_desc`, but older versions do not have this member.
    // Check for API Version 20+ DXGIDisableVBlankVirtualization and set it manually
    if (auto* reshade_module = reshade::internal::get_reshade_module_handle();
        reshade_module != nullptr && GetProcAddress(reshade_module, "DXGIDisableVBlankVirtualization") != nullptr) {
      reshade::log::message(reshade::log::level::info, "mods::swapchain::OnCreateSwapchain(Detected Reshade API Version 20 or above, setting color_space to target_color_space)");
      *reinterpret_cast<reshade::api::color_space*>(
          reinterpret_cast<std::byte*>(&desc) + sizeof(desc)) =
          target_color_space;
      changed_color_space = true;
    } else {
      reshade::log::message(reshade::log::level::warning, "mods::swapchain::OnCreateSwapchain(Failed to set color_space on Vulkan)");
    }
#endif
  } else if (device_api == reshade::api::device_api::d3d9) {
    if (prevent_full_screen || utils::device_proxy::UseProxyRequested()) {
      desc.present_flags &= ~D3DPRESENTFLAG_LOCKABLE_BACKBUFFER;
      // desc.present_mode |= D3DSWAPEFFECT_FLIPEX;
    }
  } else if (device_api == reshade::api::device_api::opengl) {
    // Nothing for now
  }
  if (prevent_full_screen || utils::device_proxy::UseProxyRequested()) {
    if (desc.fullscreen_state) {
      desc.fullscreen_state = false;
      desc.fullscreen_refresh_rate = 0.0f;
    }
  }

  bool changed = (old_format != desc.back_buffer.texture.format)
                 || (old_buffer_count != desc.back_buffer_count)
                 || (old_present_mode != desc.present_mode)
                 || (old_present_flags != desc.present_flags)
                 || (old_fullscreen_state != desc.fullscreen_state)
                 || (old_fullscreen_refresh_rate != desc.fullscreen_refresh_rate)
                 || changed_color_space;

  if (!resize
      && prevent_multiple_flip_swapchains_per_window
      && is_dxgi
      && (desc.present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
          || desc.present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD))
      && flip_swapchains_by_window.contains(static_cast<HWND>(hwnd))) {
    // https://learn.microsoft.com/en-us/windows/win32/api/d3d11/nf-d3d11-id3d11devicecontext-flush#deferred-destruction-issues-with-flip-presentation-swap-chains
    // Must flush other flip devices
    // Abort any modification and let it display in SDR
    reshade::log::message(reshade::log::level::warning, "mods::swapchain::OnCreateSwapchain(Flip swapchain already exists for this window, aborting modification)");
    return false;
  }

  if (!changed) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "mods::swapchain::OnCreateSwapchain(Abort from unchanged desc: ";
    s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    return false;
  }

#ifdef DEBUG_LEVEL_0
  std::stringstream s;
  s << "mods::swapchain::OnCreateSwapchain(";
  s << "swap: " << old_format << " => " << desc.back_buffer.texture.format;
  s << ", present mode: 0x" << std::hex << old_present_mode << std::dec << " => 0x" << std::hex << desc.present_mode << std::dec;
  s << ", present flag: 0x" << std::hex << old_present_flags << std::dec;

  static constexpr auto DXGI_SWAP_CHAIN_FLAG_NAMES = frozen::make_unordered_map<uint32_t, const char*>({
      {DXGI_SWAP_CHAIN_FLAG_NONPREROTATED, "NONPREROTATED"},
      {DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH, "ALLOW_MODE_SWITCH"},
      {DXGI_SWAP_CHAIN_FLAG_GDI_COMPATIBLE, "GDI_COMPATIBLE"},
      {DXGI_SWAP_CHAIN_FLAG_RESTRICTED_CONTENT, "RESTRICTED_CONTENT"},
      {DXGI_SWAP_CHAIN_FLAG_RESTRICT_SHARED_RESOURCE_DRIVER, "RESTRICT_SHARED_RESOURCE_DRIVER"},
      {DXGI_SWAP_CHAIN_FLAG_DISPLAY_ONLY, "DISPLAY_ONLY"},
      {DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT, "FRAME_LATENCY_WAITABLE_OBJECT"},
      {DXGI_SWAP_CHAIN_FLAG_FOREGROUND_LAYER, "FOREGROUND_LAYER"},
      {DXGI_SWAP_CHAIN_FLAG_FULLSCREEN_VIDEO, "FULLSCREEN_VIDEO"},
      {DXGI_SWAP_CHAIN_FLAG_YUV_VIDEO, "YUV_VIDEO"},
      {DXGI_SWAP_CHAIN_FLAG_HW_PROTECTED, "HW_PROTECTED"},
      {DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING, "ALLOW_TEARING"},
      {DXGI_SWAP_CHAIN_FLAG_RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS, "RESTRICTED_TO_ALL_HOLOGRAPHIC_DISPLAYS"},
  });
  {
    bool has_flag = false;
    for (const auto& [flag_value, flag_string] : DXGI_SWAP_CHAIN_FLAG_NAMES) {
      if (is_dxgi && renodx::utils::bitwise::HasFlag(old_present_flags, flag_value)) {
        s << (has_flag ? " | " : " (") << flag_string;
        has_flag = true;
      }
    }
    if (has_flag) s << ")";
  }

  if (is_dxgi) s << " => ";
  if (is_dxgi) s << "0x" << std::hex << desc.present_flags << std::dec;

  if (is_dxgi && old_present_flags != desc.present_flags) {
    bool has_flag = false;
    for (const auto& [flag_value, flag_string] : DXGI_SWAP_CHAIN_FLAG_NAMES) {
      if (renodx::utils::bitwise::HasFlag(desc.present_flags, flag_value)) {
        s << (has_flag ? " | " : " (") << flag_string;
        has_flag = true;
      }
    }
    if (has_flag) s << ")";
  }

  s << ", buffers:" << old_buffer_count << " => " << desc.back_buffer_count;
  s << ", fullscreen:" << old_fullscreen_state << " => " << desc.fullscreen_state;
  s << ", refresh:" << old_fullscreen_refresh_rate << " => " << desc.fullscreen_refresh_rate;
  s << ", width: " << desc.back_buffer.texture.width;
  s << ", height: " << desc.back_buffer.texture.height;
  s << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif

  upgraded_swapchain_desc = desc;

  return true;
}

static void OnPresentForResizeBuffer(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  if (use_resize_buffer_on_demand && !use_resize_buffer_on_present) return;
  reshade::unregister_event<reshade::addon_event::present>(OnPresentForResizeBuffer);
  renodx::utils::swapchain::ResizeBuffer(swapchain, target_format, target_color_space);
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  local_swapchain_resize = false;

  std::stringstream s;
  s << "mods::swapchain::OnInitSwapchain(";
  s << PRINT_PTR(reinterpret_cast<uintptr_t>(swapchain));
  s << ", resize: " << (resize ? "true" : "false");
  s << ")";
  reshade::log::message(reshade::log::level::debug, s.str().c_str());

  auto* device = swapchain->get_device();

  HWND hwnd = static_cast<HWND>(swapchain->get_hwnd());

  const auto& swapchain_desc_optional = upgraded_swapchain_desc.has_value() ? upgraded_swapchain_desc : original_swapchain_desc;

  if (!resize && hwnd != nullptr && utils::swapchain::IsDXGI(swapchain)
      && swapchain_desc_optional.has_value()
      && (swapchain_desc_optional->present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
          || swapchain_desc_optional->present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD))) {
    flip_swapchains_by_window.lazy_emplace_l(
        hwnd,
        [&](auto& entry) { entry.second.insert(swapchain); },
        [&](const auto& ctor) { ctor(hwnd, gtl::flat_hash_set<reshade::api::swapchain*>{swapchain}); });
  }

  if (utils::device_proxy::IsProxyDevice(device)) {
    // Don't modify proxy device swapchains
#ifdef DEBUG_LEVEL_0
    reshade::log::message(reshade::log::level::info, "mods::swapchain::OnInitSwapchain(Abort for proxy device swapchain.)");
#endif
    return;
  }

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;

  if (!ShouldModifySwapchain(hwnd, device->get_api())) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "mods::swapchain::OnInitSwapchain(Abort from ShouldModifySwapchain: ";
    s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    const std::unique_lock lock(data->mutex);
    data->upgraded_swapchains.erase(swapchain);
    return;
  }

  auto primary_swapchain_resource_desc = device->get_resource_desc(swapchain->get_current_back_buffer());

  {
    const std::unique_lock lock(data->mutex);
    if (!resize) {
      bool hook_window = block_focus_loss || on_window_message != nullptr;
      // OpenGL may not have fired create_swapchain
      if (swapchain_desc_optional.has_value()) {
        data->swapchain_desc = swapchain_desc_optional.value();
      }
      if (upgraded_swapchain_desc.has_value()) {
        data->upgraded_swapchains[swapchain] = upgraded_swapchain_desc.value();
        data->swap_chain_upgrade_info.new_format = upgraded_swapchain_desc.value().back_buffer.texture.format;

        if (original_swapchain_desc.has_value()) {
          if (original_swapchain_desc->fullscreen_state && !upgraded_swapchain_desc->fullscreen_state) {
            data->fake_fullscreen_pending = true;
            hook_window = true;
#ifdef DEBUG_LEVEL_0
            std::stringstream s;
            s << "mods::swapchain::OnInitSwapchain(fake_fullscreen_pending=1, hwnd="
              << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd))
              << ", reason=virtualize_initial_fullscreen)";
            reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
          }

          if (original_swapchain_desc->back_buffer.texture.format != upgraded_swapchain_desc->back_buffer.texture.format) {
            data->swap_chain_upgrade_info.new_format = upgraded_swapchain_desc->back_buffer.texture.format;
            if (upgraded_swapchain_desc->back_buffer.texture.format == reshade::api::format::r10g10b10a2_unorm) {
              data->swap_chain_upgrade_info.view_upgrades = utils::resource::VIEW_UPGRADES_R10G10B10A2_UNORM;
            }
          }
        }
        upgraded_swapchain_desc.reset();
      } else {
        data->swap_chain_upgrade_info.new_format = primary_swapchain_resource_desc.texture.format;
      }
      if (hook_window && hwnd != nullptr && utils::windowing::HookSwapchainWindowProc(hwnd, OnSwapchainWindowMessage, nullptr)) {
        hooked_swapchains_by_window.lazy_emplace_l(
            hwnd, [&](auto& entry) { entry.second.insert(swapchain); },
            [&](const auto& ctor) { ctor(hwnd, gtl::flat_hash_set<reshade::api::swapchain*>{swapchain}); });
      }
    }
    data->primary_swapchain_resource_desc = primary_swapchain_resource_desc;
    data->primary_swapchain_window = hwnd;
#ifdef DEBUG_LEVEL_0
    {
      std::stringstream s;
      s << "mods::swapchain::OnInitSwapchain(Primary swapchain desc: ";
      s << primary_swapchain_resource_desc.texture.width << "x" << primary_swapchain_resource_desc.texture.height;
      s << ", format: " << primary_swapchain_resource_desc.texture.format;
      s << ", hwnd: " << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
      s << ", device: " << PRINT_PTR(reinterpret_cast<uintptr_t>(device));
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif

    if (utils::device_proxy::UseProxyRequested() && uses_bridge_output) {
      PrepareBridgeSwapchainSource(swapchain);
      return;
    }
  }

  const bool compose = use_resource_cloning && !data->swap_chain_proxy_pixel_shader.empty();
  if (compose) {
    utils::data::Create<NativeComposition>(swapchain);
    if (use_streamline && device->get_api() == reshade::api::device_api::d3d12 && !data->swap_chain_proxy_vertex_shader.empty()) {
      utils::data::Create<OuterComposition>(swapchain);
    }
  }

  // Handle directly here instead of OnInitResourceInfo
  const auto back_buffer_count = swapchain->get_back_buffer_count();
  for (uint32_t index = 0; index < back_buffer_count; ++index) {
    const auto buffer = swapchain->get_back_buffer(index);
    renodx::utils::resource::UpdateResourceInfo(buffer, [&](utils::resource::ResourceInfo* info) {
      if (!info->is_swap_chain) return;
      if (info->desc.texture.width != primary_swapchain_resource_desc.texture.width
          || info->desc.texture.height != primary_swapchain_resource_desc.texture.height) {
        return;
      }
      if (data->swap_chain_upgrade_info.new_format != reshade::api::format::unknown
          && info->desc.texture.format != data->swap_chain_upgrade_info.new_format) {
        info->upgrade_target = &data->swap_chain_upgrade_info;
      }
      if (compose) {
        info->clone_target = &data->swap_chain_clone_info;
        info->clone_enabled = utils::device_proxy::UseProxyRequested() || !UsingSwapchainCompatibilityMode();
        info->clone_can_deactivate = false;
      }
    });
  }

  CheckSwapchainSize(swapchain, primary_swapchain_resource_desc);

  if (enable_upgrade && use_resize_buffer && primary_swapchain_resource_desc.texture.format != target_format) {
    if (use_resize_buffer_on_demand || use_resize_buffer_on_present) {
      reshade::register_event<reshade::addon_event::present>(OnPresentForResizeBuffer);
    } else if (!use_resize_buffer_on_set_full_screen) {
      utils::swapchain::ResizeBufferWithColorSpaceSetter(
          swapchain, target_format, target_color_space, utils::swapchain::TrySetDXGIColorSpace);
      if (utils::swapchain::IsDXGI(swapchain)) {
        outputs_by_native_swapchain.insert_or_assign(swapchain->get_native(), NativeOutput{.device = swapchain->get_device(), .last_requested_color_space = swapchain->get_color_space()});
      }
    }
    return;
  }

  if (utils::swapchain::IsDXGI(swapchain)) {
    if (set_color_space) {
      utils::swapchain::TrySetDXGIColorSpace(swapchain, target_color_space);
    }
    outputs_by_native_swapchain.insert_or_assign(swapchain->get_native(), NativeOutput{.device = swapchain->get_device(), .last_requested_color_space = swapchain->get_color_space()});
  } else if (set_color_space) {
    utils::swapchain::ChangeColorSpace(swapchain, target_color_space);
  }
}

static void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (auto* outer = utils::data::Get<OuterComposition>(swapchain)) {
    utils::data::Delete(swapchain, outer);
  }
  if (auto* composition = utils::data::Get<NativeComposition>(swapchain)) {
    for (auto& [handle, pass] : composition->passes_by_back_buffer) {
      pass->Destroy(swapchain->get_device());
    }
    utils::data::Delete(swapchain, composition);
  }
  outputs_by_native_swapchain.erase(swapchain->get_native());
  if (swapchain == bridge_source_swapchain) {
    bridge_source_swapchain = nullptr;
  }
  if (!uses_bridge_output) {
    swapchain_handler.BeforeReset();
  }
  if (resize) {
    // Next CreateSwapchain/InitSwapchain will be from resize (not new swapchain)
    local_swapchain_resize = true;
  }

  auto* device = swapchain->get_device();
  HWND hwnd = static_cast<HWND>(swapchain->get_hwnd());

  if (!resize && hwnd != nullptr && utils::swapchain::IsDXGI(swapchain)) {
    flip_swapchains_by_window.erase_if(hwnd, [&](auto& entry) {
      entry.second.erase(swapchain);
      return entry.second.empty();
    });
  }

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;

  bool should_unhook_wndproc = false;

  {
    const std::unique_lock lock(data->mutex);
    if (!resize) {
      data->upgraded_swapchains.erase(swapchain);

      if (hwnd != nullptr) {
        should_unhook_wndproc = hooked_swapchains_by_window.erase_if(hwnd, [&](auto& entry) {
          return entry.second.erase(swapchain) != 0 && entry.second.empty();
        });
      }
    }
  }

  if (should_unhook_wndproc) {
    utils::windowing::UnhookSwapchainWindowProc(hwnd, OnSwapchainWindowMessage, nullptr);
  }

#ifdef DEBUG_LEVEL_2
  std::stringstream s;
  s << "mods::swapchain::OnDestroySwapchain(";
  s << PRINT_PTR(reinterpret_cast<uintptr_t>(swapchain));
  s << ", resize: " << (resize ? "true" : "false");
  if (!resize) {
    s << ", unhook_wndproc: " << (should_unhook_wndproc ? "true" : "false");
  }
  s << ")";
  reshade::log::message(reshade::log::level::debug, s.str().c_str());
#endif
}

static bool IsUpgraded(reshade::api::swapchain* swapchain) {
  auto* data = renodx::utils::data::Get<DeviceData>(swapchain->get_device());
  if (data == nullptr) return false;
  return data->upgraded_swapchains.contains(swapchain);
}

inline bool OnCreateResource(
    reshade::api::device* device,
    reshade::api::resource_desc& desc,
    reshade::api::subresource_data* initial_data,
    reshade::api::resource_usage initial_state) {
  return true;
}

inline void OnInitResourceInfo(renodx::utils::resource::ResourceInfo* resource_info) {
}

inline void OnDestroyResourceInfo(utils::resource::ResourceInfo* info) {
}

inline bool OnCopyBufferToTexture(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint64_t source_offset,
    uint32_t row_length,
    uint32_t slice_height,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    const reshade::api::subresource_box* dest_box) {
  return false;
}

inline bool OnCreateResourceView(
    reshade::api::device* device,
    reshade::api::resource resource,
    reshade::api::resource_usage usage_type,
    reshade::api::resource_view_desc& desc) {
  return false;
}

inline void OnInitResourceViewInfo(utils::resource::ResourceViewInfo* resource_view_info) {
}

inline void OnDestroyResourceViewInfo(utils::resource::ResourceViewInfo* resource_view_info) {
}

inline bool OnCopyResource(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    reshade::api::resource dest) {
  return false;
}

inline bool OnUpdateDescriptorTables(
    reshade::api::device* device,
    uint32_t count,
    const reshade::api::descriptor_table_update* updates) {
  return false;
}

inline bool OnCopyDescriptorTables(
    reshade::api::device* device,
    uint32_t count,
    const reshade::api::descriptor_table_copy* copies) {
  return false;
}

inline void OnBindDescriptorTables(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t first,
    uint32_t count,
    const reshade::api::descriptor_table* tables) {
}

inline void OnPushDescriptors(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    const reshade::api::descriptor_table_update& update) {
}

inline void OnBindRenderTargetsAndDepthStencil(
    reshade::api::command_list* cmd_list,
    uint32_t count,
    const reshade::api::resource_view* rtvs,
    reshade::api::resource_view dsv) {
}

static void OnBeginRenderPass(
    reshade::api::command_list* cmd_list,
    uint32_t count,
    const reshade::api::render_pass_render_target_desc* rts,
    const reshade::api::render_pass_depth_stencil_desc* ds) {
}

static void OnEndRenderPass(reshade::api::command_list* cmd_list) {
}

inline bool OnClearRenderTargetView(
    reshade::api::command_list* cmd_list,
    reshade::api::resource_view rtv,
    const float color[4],
    uint32_t rect_count,
    const reshade::api::rect* rects) {
  return false;
}

inline bool OnClearUnorderedAccessViewUint(
    reshade::api::command_list* cmd_list,
    reshade::api::resource_view uav,
    const uint32_t values[4],
    uint32_t rect_count,
    const reshade::api::rect* rects) {
  return false;
}

inline bool OnClearUnorderedAccessViewFloat(
    reshade::api::command_list* cmd_list,
    reshade::api::resource_view uav,
    const float values[4],
    uint32_t rect_count,
    const reshade::api::rect* rects) {
  return false;
}

inline bool OnResolveTextureRegion(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    uint32_t dest_x,
    uint32_t dest_y,
    uint32_t dest_z,
    reshade::api::format format) {
  return false;
}

inline void OnBarrier(
    reshade::api::command_list* cmd_list,
    uint32_t count,
    const reshade::api::resource* resources,
    const reshade::api::resource_usage* old_states,
    const reshade::api::resource_usage* new_states) {
}

inline bool OnCopyTextureRegion(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    const reshade::api::subresource_box* dest_box,
    reshade::api::filter_mode filter) {
  return false;
}

static bool OnSetFullscreenState(reshade::api::swapchain* swapchain, bool fullscreen, void* hmonitor) {
  if (!enable_upgrade) return false;
  auto* device = swapchain->get_device();
  if (utils::device_proxy::IsProxyDevice(device)) return false;

  auto* private_data = renodx::utils::data::Get<DeviceData>(device);
  if (private_data == nullptr) return false;

  if (use_resize_buffer && use_resize_buffer_on_set_full_screen) {
    renodx::utils::swapchain::ResizeBuffer(swapchain, target_format, target_color_space);
  }

  if (!private_data->prevent_full_screen) {
    return false;
  }

  // Fullscreen requests are virtualized: mark pending and apply once the
  // window is in a foreground/visible present path.
  if (fullscreen) {
    private_data->fake_fullscreen_pending = true;
#ifdef DEBUG_LEVEL_0
    {
      std::stringstream s;
      s << "mods::swapchain::OnSetFullscreenState(fake_fullscreen_pending=1, hwnd="
        << PRINT_PTR(reinterpret_cast<uintptr_t>(swapchain->get_hwnd()))
        << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif
    return true;
  }

  private_data->fake_fullscreen_pending = false;
#ifdef DEBUG_LEVEL_0
  {
    std::stringstream s;
    s << "mods::swapchain::OnSetFullscreenState(fake_fullscreen_pending=0, hwnd="
      << PRINT_PTR(reinterpret_cast<uintptr_t>(swapchain->get_hwnd()))
      << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  }
#endif
  return false;
}

inline void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  auto* device = swapchain->get_device();
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;

  if (data->fake_fullscreen_pending) {
    auto* const hwnd = static_cast<HWND>(swapchain->get_hwnd());
    const bool can_apply = utils::windowing::CanApplyFakeFullscreen(hwnd);
    if (can_apply && utils::windowing::ApplyFakeFullscreen(swapchain, data->primary_swapchain_resource_desc)) {
      data->fake_fullscreen_pending = false;
#ifdef DEBUG_LEVEL_0
      std::stringstream s;
      s << "mods::swapchain::OnPresent(fake_fullscreen_pending=0, hwnd="
        << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd))
        << ", reason=applied_fake_fullscreen)";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    }
  }

  if (uses_bridge_output) {
    return;
  }

  if (auto* outer = utils::data::Get<OuterComposition>(swapchain);
      outer != nullptr && outer->conversions->load(std::memory_order_acquire) != 0u) return;
  const auto back_buffer = swapchain->get_current_back_buffer();
  swapchain_handler.BeforeRender(queue, swapchain, back_buffer);
  if (auto* composition = utils::data::Get<NativeComposition>(swapchain); composition != nullptr) {
    auto& proxy_pass = composition->passes_by_back_buffer[back_buffer.handle];
    if (!proxy_pass) {
      proxy_pass = std::make_unique<utils::draw::SwapchainProxyPass>(utils::draw::SwapchainProxyPass{
          .vertex_shader = data->swap_chain_proxy_vertex_shader,
          .pixel_shader = data->swap_chain_proxy_pixel_shader,
          .expected_constant_buffer_index = data->expected_constant_buffer_index,
          .expected_constant_buffer_space = data->expected_constant_buffer_space,
          .revert_state = data->swapchain_proxy_revert_state,
          .proxy_format = swap_chain_proxy_format,
          .shader_injection = shader_injection,
          .shader_injection_size = shader_injection_size,
      });
    }

    if (!proxy_pass->Render(swapchain, queue)) {
      proxy_pass->Destroy(device);
      composition->passes_by_back_buffer.erase(back_buffer.handle);
    }
  }
  swapchain_handler.BeforePresent(queue, swapchain, back_buffer);
}

static void OnPresentOutputColor(reshade::api::command_queue*, reshade::api::swapchain* swapchain,
                                 const reshade::api::rect*, const reshade::api::rect*, uint32_t, const reshade::api::rect*) {
  if (!live_color_requested.load(std::memory_order_acquire) || !set_color_space) return;
  const auto native = swapchain->get_native();
  const auto desired = target_color_space.load(std::memory_order_acquire);
  NativeOutput output{};
  if (!outputs_by_native_swapchain.if_contains(native, [&](const auto& entry) { output = entry.second; })
      || output.last_requested_color_space == desired) return;
  outputs_by_native_swapchain.modify_if(native, [&](auto& entry) { entry.second.last_requested_color_space = desired; });
  if (!utils::swapchain::TrySetDXGIColorSpace(swapchain, desired)) {
    utils::log::e("swapchain v2: failed to apply requested DXGI color space ", static_cast<uint32_t>(desired));
    return;
  }
  if (output.runtime != nullptr) {
    output.runtime->set_color_space(desired);
  }
}

static void OnInitOutputRuntime(reshade::api::effect_runtime* runtime) {
  outputs_by_native_swapchain.modify_if(runtime->get_native(), [&](auto& entry) {
    if (entry.second.device == runtime->get_device()) entry.second.runtime = runtime;
  });
}

static void OnDestroyOutputRuntime(reshade::api::effect_runtime* runtime) {
  outputs_by_native_swapchain.modify_if(runtime->get_native(), [&](auto& entry) {
    if (entry.second.runtime == runtime) entry.second.runtime = nullptr;
  });
}

template <typename T = float*>
static void Use(DWORD fdw_reason, T* new_injections = nullptr) {
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    if (new_injections != nullptr) {
      shader_injection_size = sizeof(T) / sizeof(uint32_t);
      shader_injection = reinterpret_cast<float*>(new_injections);
    }
    renodx::utils::device_upgrade::use_dx9ex_upgrade = renodx::utils::device_proxy::use_device_proxy;
    renodx::utils::resource::Use(fdw_reason);
    renodx::utils::swapchain::Use(fdw_reason);
    if (utils::device_proxy::UseProxyRequested()) {
      renodx::utils::device_proxy::Use(fdw_reason);
      device_proxy_attached = utils::device_proxy::shared.data != nullptr;
      uses_bridge_output = device_proxy_attached && utils::bitwise::HasFlag(
          utils::device_proxy::shared.data->device_proxy_features.load(std::memory_order_acquire),
          static_cast<uint32_t>(utils::device_proxy::DEVICE_PROXY_FEATURE_OUTPUT));
      if (uses_bridge_output) {
        utils::resource::upgrade::use_resource_cloning = true;
        swapchain_handler.reset_renderers = ResetBridgeRenderers;
        swapchain_handler.release = ReleaseBridgeSource;
        swapchain_handler.source = utils::swapchain::Handler::TryGetSource;
        swapchain_handler.output = RenderBridgeOutput;
        if (!utils::device_proxy::RegisterSwapchainHandler(&swapchain_handler)) {
          utils::log::e("swapchain v2: bridge output handler registration rejected");
        }
      }
      renodx::utils::device_proxy::SetProxyDeviceTarget(proxy_device_target);
      renodx::utils::device_upgrade::Use(fdw_reason);
    }
    if (swapchain_proxy_revert_state) {
      renodx::utils::state::use_snapshot = true;
      renodx::utils::state::Use(fdw_reason);
    }
    renodx::utils::resource::upgrade::Use(fdw_reason);
    if (use_resource_cloning) {
      // renodx::utils::descriptor::Use(fdw_reason);
    }
  }

  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (attached) return;
      attached = true;
      utils::display_ownership::Use(fdw_reason);
      if (use_streamline && use_resource_cloning) {
        utils::dlss::streamline::rewrite_resource_tags_to_clones = true;
        utils::custom_command_list::Use(fdw_reason);
        utils::dlss::streamline::internal::SetSwapchainCreateFormatCallback(&OnStreamlineCreateSwapchainFormat);
        utils::dlss::streamline::RegisterOnSwapchainGetBufferOverrideCallback(OnOuterGetBuffer);
        utils::dlss::streamline::RegisterOnSwapchainBeforeResizeCallback(OnOuterBeforeResize);
        utils::dlss::streamline::RegisterOnGameFacingSwapchainPresentCallback(OnOuterPresent);
        utils::dlss::streamline::Use(fdw_reason);
      }
#ifdef DEBUG_LEVEL_0
      reshade::log::message(reshade::log::level::info, "mods::swapchain attached.");
#endif
#if RESHADE_API_VERSION >= 17
      // create_device handled by utils::device_proxy
#endif
      reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::register_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      utils::resource::AddCallback(utils::resource::shared.data->on_init_swapchain_callbacks, &OnInitSwapchain);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::register_event<reshade::addon_event::present>(OnPresentOutputColor);
      reshade::register_event<reshade::addon_event::init_effect_runtime>(OnInitOutputRuntime);
      reshade::register_event<reshade::addon_event::destroy_effect_runtime>(OnDestroyOutputRuntime);

      // reshade::register_event<reshade::addon_event::create_pipeline>(on_create_pipeline);

      // renodx::utils::resource::store->on_init_resource_info_callbacks.emplace_back(&OnInitResourceInfo);
      // renodx::utils::resource::store->on_destroy_resource_info_callbacks.emplace_back(&OnDestroyResourceInfo);

      reshade::register_event<reshade::addon_event::present>(OnPresent);
      reshade::register_event<reshade::addon_event::finish_present>(OnFinishPresent);
      reshade::register_event<reshade::addon_event::set_fullscreen_state>(OnSetFullscreenState);

      break;
    case DLL_PROCESS_DETACH:
      if (!attached) return;
      attached = false;
      utils::display_ownership::Use(fdw_reason);
      if (use_streamline && use_resource_cloning) {
        utils::dlss::streamline::UnregisterOnGameFacingSwapchainPresentCallback(OnOuterPresent);
        utils::dlss::streamline::UnregisterOnSwapchainBeforeResizeCallback(OnOuterBeforeResize);
        utils::dlss::streamline::UnregisterOnSwapchainGetBufferOverrideCallback(OnOuterGetBuffer);
        utils::dlss::streamline::internal::SetSwapchainCreateFormatCallback(nullptr);
        utils::dlss::streamline::Use(fdw_reason);
        utils::custom_command_list::Use(fdw_reason);
      }
#if RESHADE_API_VERSION >= 17
      // create_device handled by utils::device_proxy
#endif

      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);

      reshade::unregister_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      utils::resource::RemoveCallback(utils::resource::shared.data->on_init_swapchain_callbacks, &OnInitSwapchain);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::unregister_event<reshade::addon_event::present>(OnPresentOutputColor);
      reshade::unregister_event<reshade::addon_event::init_effect_runtime>(OnInitOutputRuntime);
      reshade::unregister_event<reshade::addon_event::destroy_effect_runtime>(OnDestroyOutputRuntime);

      // reshade::register_event<reshade::addon_event::create_pipeline>(on_create_pipeline);

      // renodx::utils::resource::on_init_resource_info_callbacks.erase(&OnInitResourceInfo);
      // renodx::utils::resource::on_destroy_resource_info_callbacks.erase(&OnDestroyResourceInfo);
      // renodx::utils::resource::on_init_resource_view_info_callbacks.erase(&OnInitResourceViewInfo);
      // renodx::utils::resource::on_destroy_resource_view_info_callbacks.erase(&OnDestroyResourceViewInfo);

      reshade::unregister_event<reshade::addon_event::present>(OnPresent);

      reshade::unregister_event<reshade::addon_event::finish_present>(OnFinishPresent);
      reshade::unregister_event<reshade::addon_event::set_fullscreen_state>(OnSetFullscreenState);

      break;
  }

  if (fdw_reason == DLL_PROCESS_DETACH) {
    if (use_resource_cloning) {
      // renodx::utils::descriptor::Use(fdw_reason);
    }
    if (device_proxy_attached) {
      if (uses_bridge_output) {
        ResetBridgeRenderers();
        utils::device_proxy::UnregisterSwapchainHandler(&swapchain_handler);
      }
      renodx::utils::device_proxy::Use(fdw_reason);
      device_proxy_attached = false;
      uses_bridge_output = false;
    }
    renodx::utils::resource::upgrade::Use(fdw_reason);
    if (swapchain_proxy_revert_state) {
      renodx::utils::state::Use(fdw_reason);
    }
    renodx::utils::swapchain::Use(fdw_reason);
    renodx::utils::resource::Use(fdw_reason);
  }
}
}  // namespace renodx::mods::swapchain::v2

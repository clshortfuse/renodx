/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <d3d9.h>
#include <dxgi1_6.h>
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <deque>
#include <functional>
#include <ios>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <sstream>
#include <string>

#include <gtl/phmap.hpp>
#include <include/reshade.hpp>

#include "./cross_addon.hpp"
#include "./data.hpp"
#include "./device.hpp"
#include "./directx.hpp"
#include "./format.hpp"
#include "./log.hpp"
#include "./platform.hpp"
#include "./resource.hpp"

namespace renodx::utils::swapchain {

static float fps_limit = 0.f;
static gtl::flat_hash_set<std::string> ignored_window_class_names = {};
static gtl::flat_hash_set<reshade::api::device_api> ignored_device_apis = {};
static bool bypass_dummy_windows = true;

struct __declspec(uuid("d8a4e219-6c53-4b81-9f27-4e1a8d3c6b90")) DeviceData {
  std::shared_mutex mutex;
  cross_addon::flat_hash_set<reshade::api::effect_runtime*> effect_runtimes;
  reshade::api::swapchain* primary_swapchain = nullptr;
  reshade::api::resource_desc back_buffer_desc;
  reshade::api::color_space current_color_space = reshade::api::color_space::unknown;
};

struct __declspec(uuid("273667fa-178e-4ce8-8c9c-81a9802d27ad")) SwapchainData {
  uint32_t downstream_back_buffer_count = 0;
};

struct __declspec(uuid("3cf9a628-8518-4509-84c3-9fbe9a295212")) CommandListData {
  std::vector<reshade::api::resource_view> current_render_targets;
  reshade::api::resource_view current_depth_stencil = {0};
  bool has_swapchain_render_target_dirty = true;
  bool has_swapchain_render_target = false;
  uint8_t pass_count = 0;
};

static bool IsBackBuffer(reshade::api::resource resource) {
  bool is_swap_chain = false;
  resource::GetResourceInfo(resource, [&is_swap_chain](const resource::ResourceInfo& info) {
    is_swap_chain = info.is_swap_chain;
  });
  return is_swap_chain;
}

static CommandListData* GetCurrentState(reshade::api::command_list* cmd_list) {
  return renodx::utils::data::Get<CommandListData>(cmd_list);
}

static reshade::api::resource_desc GetBackBufferDesc(reshade::api::device* device) {
  reshade::api::resource_desc desc = {};
  {
    auto* device_data = renodx::utils::data::Get<DeviceData>(device);
    if (device_data == nullptr) {
      reshade::log::message(reshade::log::level::error, "GetBackBufferDesc(No device data)");
      return desc;
    }
    // const std::shared_lock lock(device_data->mutex);
    desc = device_data->back_buffer_desc;
  }
  return desc;
}

static reshade::api::resource_desc GetBackBufferDesc(reshade::api::command_list* cmd_list) {
  auto* device = cmd_list->get_device();
  if (device == nullptr) return {};
  return GetBackBufferDesc(device);
}

static bool HasBackBufferRenderTarget(reshade::api::command_list* cmd_list) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (cmd_list_data == nullptr) return false;
  if (!cmd_list_data->has_swapchain_render_target_dirty) {
    return cmd_list_data->has_swapchain_render_target;
  }

  const uint32_t count = static_cast<uint32_t>(cmd_list_data->current_render_targets.size());
  if (count == 0u) {
    cmd_list_data->has_swapchain_render_target_dirty = false;
    cmd_list_data->has_swapchain_render_target = false;
    return false;
  }

  bool found_swapchain_rtv = false;
  for (const auto& rtv : cmd_list_data->current_render_targets) {
    if (rtv.handle == 0u) continue;
    bool is_swap_chain = false;
    const auto found_resource_view_info = resource::GetResourceViewInfo(
        rtv,
        [&is_swap_chain](const resource::ResourceViewInfo& view_info) {
          is_swap_chain = view_info.is_swap_chain;
        });
    if (!found_resource_view_info || !is_swap_chain) continue;
    found_swapchain_rtv = true;
    break;
  }

  cmd_list_data->has_swapchain_render_target_dirty = false;
  cmd_list_data->has_swapchain_render_target = found_swapchain_rtv;
  return found_swapchain_rtv;
}

static std::vector<reshade::api::resource_view>& GetRenderTargets(reshade::api::command_list* cmd_list) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  assert(cmd_list_data != nullptr);
  return cmd_list_data->current_render_targets;
};

static reshade::api::resource_view& GetDepthStencil(reshade::api::command_list* cmd_list) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  assert(cmd_list_data != nullptr);
  return cmd_list_data->current_depth_stencil;
};

static bool IsDirectX(reshade::api::swapchain* swapchain) {
  auto* device = swapchain->get_device();
  return device::IsDirectX(device);
}

static bool IsDXGI(reshade::api::swapchain* swapchain) {
  auto* device = swapchain->get_device();
  return device::IsDXGI(device);
}

static std::optional<DXGI_OUTPUT_DESC1> GetDirectXOutputDesc1(reshade::api::swapchain* swapchain) {
  auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(swapchain->get_native());

  IDXGISwapChain4* swapchain4;

  if (!SUCCEEDED(native_swapchain->QueryInterface(IID_PPV_ARGS(&swapchain4)))) {
    reshade::log::message(reshade::log::level::error, "GetDirectXOutputDesc1(Failed to get native swap chain)");
    return std::nullopt;
  }

  DXGI_COLOR_SPACE_TYPE dx_color_space;

  IDXGIOutput* output;
  HRESULT hr = swapchain4->GetContainingOutput(&output);

  swapchain4->Release();
  swapchain4 = nullptr;

  if (!SUCCEEDED(hr)) {
    reshade::log::message(reshade::log::level::error, "GetDirectXOutputDesc1(Failed to get containing output)");
    return std::nullopt;
  }

  IDXGIOutput6* output6;
  hr = output->QueryInterface(&output6);

  output->Release();
  output = nullptr;

  if (!SUCCEEDED(hr)) {
    reshade::log::message(reshade::log::level::error, "GetDirectXOutputDesc1(Failed to query output6)");
    return std::nullopt;
  }

  // https://learn.microsoft.com/en-us/windows/win32/direct3darticles/high-dynamic-range#idxgioutput6
  DXGI_OUTPUT_DESC1 output_desc;

  hr = output6->GetDesc1(&output_desc);

  output6->Release();
  output6 = nullptr;

  if (!SUCCEEDED(hr)) {
    reshade::log::message(reshade::log::level::error, "GetDirectXOutputDesc1(Failed to get output desc)");
    return std::nullopt;
  }
  return output_desc;
}

static std::optional<float> GetPeakNits(reshade::api::swapchain* swapchain) {
  if (!IsDXGI(swapchain)) return std::nullopt;

  auto output_desc = GetDirectXOutputDesc1(swapchain);
  if (!output_desc.has_value()) return std::nullopt;

  // Current display colorspace (not swapchain)
  if (output_desc->ColorSpace != DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020
      && output_desc->ColorSpace != DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709) {
    std::stringstream s;
    s << "GetPeakNits(Not HDR Color Space: " << static_cast<int>(output_desc->ColorSpace);
    s << ", Peak Nits: " << output_desc->MaxLuminance << ")";
    reshade::log::message(reshade::log::level::debug, s.str().c_str());
    // Not WCG/HDR
    return std::nullopt;
  }

  return output_desc->MaxLuminance;
}

static float ComputeReferenceWhite(const float peak_nits) {
  // use high precision for calculations
  const double local_peak_nits = static_cast<double>(peak_nits);

  // source for all math functions: Rec. ITU-R BT.2100-3 Table 5 (end)

  // 75% HLG calculated at high precision
  // calculated as following:
  // a = 0.17883277
  // b = 1 - 4 * a
  // c = 0.5 - a * ln(4 * a)
  // then calculate the HLG inverse OETF with x=0.75
  // hlg_at_75_percent = (exp((0.75 - c) / a) + b) / 12
  const double hlg_at_75_percent = 0.26496256042100718;

  // get gamma for the HLG OOTF
  const double gamma = 1.2 + (0.42 * std::log10(local_peak_nits / 1000.0));

  // calculate the refernce white value
  // HLG OOTF
  // hlg_at_75_percent is both E and Y_S
  const double reference_white = local_peak_nits * std::pow(hlg_at_75_percent, gamma - 1.0) * hlg_at_75_percent;

  return std::clamp(std::roundf(static_cast<float>(reference_white)), 100.f, 300.f);
}

static bool IsHDRColorSpace(reshade::api::swapchain* swapchain) {
  switch (swapchain->get_color_space()) {
    case reshade::api::color_space::extended_srgb_linear:
    case reshade::api::color_space::hdr10_hlg:
    case reshade::api::color_space::hdr10_st2084:
      return true;
    default:
      return false;
  }
}

static bool GetHDRSupported(const DISPLAYCONFIG_PATH_INFO& path) {
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 advanced_color_info_2 = {};
  advanced_color_info_2.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2;
  advanced_color_info_2.header.size = sizeof(advanced_color_info_2);
  advanced_color_info_2.header.adapterId = path.targetInfo.adapterId;
  advanced_color_info_2.header.id = path.targetInfo.id;
  if (DisplayConfigGetDeviceInfo(&advanced_color_info_2.header) == ERROR_SUCCESS) {
    return advanced_color_info_2.highDynamicRangeSupported != 0;
  }
  // Fallback to older struct
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO advanced_color_info_1 = {};
  advanced_color_info_1.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
  advanced_color_info_1.header.size = sizeof(advanced_color_info_1);
  advanced_color_info_1.header.adapterId = path.targetInfo.adapterId;
  advanced_color_info_1.header.id = path.targetInfo.id;
  if (DisplayConfigGetDeviceInfo(&advanced_color_info_1.header) == ERROR_SUCCESS) {
    return advanced_color_info_1.advancedColorSupported != 0;
  }
  return false;
}

static bool GetHDREnabled(const DISPLAYCONFIG_PATH_INFO& path) {
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO_2 advanced_color_info_2 = {};
  advanced_color_info_2.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO_2;
  advanced_color_info_2.header.size = sizeof(advanced_color_info_2);
  advanced_color_info_2.header.adapterId = path.targetInfo.adapterId;
  advanced_color_info_2.header.id = path.targetInfo.id;
  if (DisplayConfigGetDeviceInfo(&advanced_color_info_2.header) == ERROR_SUCCESS) {
    return advanced_color_info_2.highDynamicRangeUserEnabled != 0;
  }
  // Fallback to older struct
  DISPLAYCONFIG_GET_ADVANCED_COLOR_INFO advanced_color_info_1 = {};
  advanced_color_info_1.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_ADVANCED_COLOR_INFO;
  advanced_color_info_1.header.size = sizeof(advanced_color_info_1);
  advanced_color_info_1.header.adapterId = path.targetInfo.adapterId;
  advanced_color_info_1.header.id = path.targetInfo.id;
  if (DisplayConfigGetDeviceInfo(&advanced_color_info_1.header) == ERROR_SUCCESS) {
    return advanced_color_info_1.advancedColorEnabled != 0;
  }
  return false;
}

static bool SetHDREnabled(const DISPLAYCONFIG_PATH_INFO& path, bool enabled = true) {
  if (GetHDREnabled(path) == enabled) return true;

  DISPLAYCONFIG_SET_HDR_STATE hdr_state = {};
  hdr_state.header.type = DISPLAYCONFIG_DEVICE_INFO_SET_HDR_STATE;
  hdr_state.header.size = sizeof(hdr_state);
  hdr_state.header.adapterId = path.targetInfo.adapterId;
  hdr_state.header.id = path.targetInfo.id;
  hdr_state.enableHdr = enabled ? 1 : 0;
  if (DisplayConfigSetDeviceInfo(&hdr_state.header) == ERROR_SUCCESS) {
    return true;
  }
  // Fallback to older struct
  DISPLAYCONFIG_SET_ADVANCED_COLOR_STATE advanced_color_state = {};
  advanced_color_state.header.type = DISPLAYCONFIG_DEVICE_INFO_SET_ADVANCED_COLOR_STATE;
  advanced_color_state.header.size = sizeof(advanced_color_state);
  advanced_color_state.header.adapterId = path.targetInfo.adapterId;
  advanced_color_state.header.id = path.targetInfo.id;
  advanced_color_state.enableAdvancedColor = enabled ? 1 : 0;
  return DisplayConfigSetDeviceInfo(&advanced_color_state.header) == ERROR_SUCCESS;
}

static bool SetHDREnabled(reshade::api::swapchain* swapchain, bool enabled = true) {
  if (!IsDXGI(swapchain)) return false;

  auto output_desc = GetDirectXOutputDesc1(swapchain);
  if (!output_desc.has_value()) return false;

  auto path = renodx::utils::platform::GetPathInfo(output_desc->Monitor);
  if (!path.has_value()) return false;

  return SetHDREnabled(path.value(), enabled);
}

struct DisplayInfo {
  reshade::api::swapchain* swapchain = nullptr;
  std::optional<DXGI_OUTPUT_DESC1> output_desc = std::nullopt;
  std::optional<DISPLAYCONFIG_PATH_INFO> display_config = std::nullopt;
  bool hdr_supported = false;
  bool hdr_enabled = false;
  bool hdr_forced = false;
  float peak_nits = 1000.f;
  float sdr_white_nits = 203.f;
  // Unreliable
  // reshade::api::format display_color_space = reshade::api::format::unknown;
};

static DisplayInfo GetDisplayInfo(reshade::api::swapchain* swapchain, bool force_hdr = false) {
  DisplayInfo info;
  if (!IsDXGI(swapchain)) return info;
  info.output_desc = GetDirectXOutputDesc1(swapchain);
  if (!info.output_desc.has_value()) return info;

  info.display_config = renodx::utils::platform::GetPathInfo(info.output_desc->Monitor);
  if (!info.display_config.has_value()) return info;

  info.hdr_supported = GetHDRSupported(info.display_config.value());

  info.hdr_enabled = GetHDREnabled(info.display_config.value());

  if (force_hdr && info.hdr_supported && !info.hdr_enabled) {
    if (SetHDREnabled(info.display_config.value(), true)) {
      info.hdr_enabled = true;
      info.hdr_forced = true;
      info.output_desc = GetDirectXOutputDesc1(swapchain);
    } else {
      reshade::log::message(reshade::log::level::error, "GetDisplayInfo(Failed to enable HDR on display)");
    }
  }

  // HDR needs to be enabled to get correct values
  if (info.hdr_enabled) {
    DISPLAYCONFIG_SDR_WHITE_LEVEL white_level = {};
    white_level.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL;
    white_level.header.size = sizeof(white_level);
    white_level.header.adapterId = info.display_config->targetInfo.adapterId;
    white_level.header.id = info.display_config->targetInfo.id;
    if (DisplayConfigGetDeviceInfo(&white_level.header) == ERROR_SUCCESS) {
      info.sdr_white_nits = static_cast<float>(white_level.SDRWhiteLevel) / 1000 * 80;  // From wingdi.h.
      if (info.sdr_white_nits == 200.f) {
        info.sdr_white_nits = 203.f;
      }
    }
    info.peak_nits = info.output_desc->MaxLuminance;
  }

  // DirectX still reports SDR color space when changing display mode to HDR

  // switch (info.output_desc->ColorSpace) {
  //   case DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709:
  //     info.display_color_space = reshade::api::format::r16g16b16a16_float;
  //     // assert(info.hdr_enabled == true);
  //     break;
  //   case DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020:
  //     info.display_color_space = reshade::api::format::r10g10b10a2_unorm;
  //     assert(info.hdr_enabled == true);
  //     break;
  //   default:
  //     assert(false);
  //     [[fallthrough]];
  //   case DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709:
  //     info.display_color_space = reshade::api::format::r8g8b8a8_unorm;
  //     assert(info.hdr_enabled == false);
  //     break;
  // }

  return info;
}

static std::optional<float> GetSDRWhiteNits(reshade::api::swapchain* swapchain) {
  if (!IsDXGI(swapchain)) return std::nullopt;

  auto output_desc = GetDirectXOutputDesc1(swapchain);
  if (!output_desc.has_value()) return std::nullopt;

  auto path = renodx::utils::platform::GetPathInfo(output_desc->Monitor);
  if (!path.has_value()) return std::nullopt;

  DISPLAYCONFIG_SDR_WHITE_LEVEL white_level = {};
  white_level.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SDR_WHITE_LEVEL;
  white_level.header.size = sizeof(white_level);
  white_level.header.adapterId = path->targetInfo.adapterId;
  white_level.header.id = path->targetInfo.id;
  if (DisplayConfigGetDeviceInfo(&white_level.header) == ERROR_SUCCESS) {
    auto white_nits = static_cast<float>(white_level.SDRWhiteLevel) / 1000 * 80;  // From wingdi.h.
    if (white_nits == 200.f) {
      white_nits = 203.f;
    }
    return white_nits;
  }

  return std::nullopt;
}

static bool TrySetDXGIColorSpace(reshade::api::swapchain* swapchain, reshade::api::color_space color_space) {
  DXGI_COLOR_SPACE_TYPE dx_color_space = DXGI_COLOR_SPACE_CUSTOM;
  switch (color_space) {
    case reshade::api::color_space::srgb_nonlinear:       dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709; break;
    case reshade::api::color_space::extended_srgb_linear: dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709; break;
    case reshade::api::color_space::hdr10_st2084:         dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020; break;
    case reshade::api::color_space::hdr10_hlg:            dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020; break;
    default:                                              return false;
  }

  auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(static_cast<uintptr_t>(swapchain->get_native()));
  if (native_swapchain == nullptr) return false;

  renodx::utils::directx::ReShadeRetrieveBaseInterface* reshade_base = nullptr;
  IUnknown* color_space_target = native_swapchain;
  if (SUCCEEDED(native_swapchain->QueryInterface(&reshade_base))) {
    color_space_target = reinterpret_cast<IUnknown*>(reshade_base);
  }

  IDXGISwapChain4* swapchain4 = nullptr;
  const HRESULT query_hr = color_space_target->QueryInterface(IID_PPV_ARGS(&swapchain4));
  if (reshade_base != nullptr) {
    reshade_base->Release();
  }

  if (FAILED(query_hr)) {
    reshade::log::message(reshade::log::level::error, "changeColorSpace(Failed to get native swap chain)");
    return false;
  }

  const HRESULT hr = swapchain4->SetColorSpace1(dx_color_space);

  if (FAILED(hr)) {
    swapchain4->Release();
    std::stringstream s;
    s << "renodx::utils::swapchain::ChangeColorSpace(Failed to set DirectX color space, hr = 0x" << std::hex << hr << std::dec << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
    return false;
  }

  // Notify SpecialK of color space change
  // {018B57E4-1493-4953-ADF2-DE6D99CC05E5}
  static constexpr GUID SKID_SWAP_CHAIN_COLOR_SPACE =
      {0x18b57e4, 0x1493, 0x4953, {0xad, 0xf2, 0xde, 0x6d, 0x99, 0xcc, 0x5, 0xe5}};

  const HRESULT marker_result = swapchain4->SetPrivateData(
      SKID_SWAP_CHAIN_COLOR_SPACE,
      sizeof(DXGI_COLOR_SPACE_TYPE),
      &dx_color_space);
  swapchain4->Release();
  if (FAILED(marker_result)) {
    utils::log::e("swapchain: failed to publish DXGI color space, hr=", marker_result);
  }
  return true;
}

static bool ChangeColorSpace(reshade::api::swapchain* swapchain, reshade::api::color_space color_space) {
  if (IsDXGI(swapchain) && !TrySetDXGIColorSpace(swapchain, color_space)) return false;

  auto* device = swapchain->get_device();

  cross_addon::flat_hash_set<reshade::api::effect_runtime*> runtimes;
  auto* data = renodx::utils::data::Get<DeviceData>(device);

  if (data != nullptr) {
    std::unique_lock lock(data->mutex);

    data->current_color_space = color_space;
    runtimes = data->effect_runtimes;
  }

  for (auto* runtime : runtimes) {
    runtime->set_color_space(color_space);
#ifdef DEBUG_LEVEL_0
    {
      std::stringstream s;
      s << "renodx::utils::swapchain::ChangeColorSpace(runtime set_color_space end, runtime=" << runtime;
      s << ", requested=" << color_space << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
#endif
  }

  return true;
}

template <typename SetColorSpace>
static void ResizeBufferWithColorSpaceSetter(
    reshade::api::swapchain* swapchain,
    reshade::api::format format,
    reshade::api::color_space color_space,
    SetColorSpace set_color_space) {
  if (!IsDXGI(swapchain)) return;
  auto* native_swapchain = reinterpret_cast<IDXGISwapChain*>(swapchain->get_native());

  IDXGISwapChain4* swapchain4;

  if (FAILED(native_swapchain->QueryInterface(IID_PPV_ARGS(&swapchain4)))) {
    reshade::log::message(reshade::log::level::error, "resize_buffer(Failed to get native swap chain)");
    return;
  }

  DXGI_SWAP_CHAIN_DESC1 desc;
  if (FAILED(swapchain4->GetDesc1(&desc))) {
    reshade::log::message(reshade::log::level::error, "resize_buffer(Failed to get desc)");
    swapchain4->Release();
    swapchain4 = nullptr;
    return;
  }

  // Reshade formats are mostly compatible with DXGI_FORMAT
  auto new_format = static_cast<DXGI_FORMAT>(format);

  if (desc.Format == new_format) {
#ifdef DEBUG_LEVEL_0
    reshade::log::message(reshade::log::level::debug, "resize_buffer(Format OK)");
#endif
    swapchain4->Release();
    swapchain4 = nullptr;
    return;
  }
#ifdef DEBUG_LEVEL_0
  reshade::log::message(reshade::log::level::debug, "resize_buffer(Resizing...)");
#endif

  const HRESULT hr = renodx::utils::resource::RegisterSwapchainChange(swapchain, [&]() {
    const HRESULT result = swapchain4->ResizeBuffers(
        desc.BufferCount == 1 ? 2 : 0,
        desc.Width,
        desc.Height,
        new_format,
        desc.Flags);
    swapchain4->Release();
    swapchain4 = nullptr;
    return result;
  });

  if (hr == DXGI_ERROR_INVALID_CALL) {
    std::stringstream s;
    s << "mods::swapchain::ResizeBuffer(DXGI_ERROR_INVALID_CALL";
    s << ", BufferCount = " << desc.BufferCount;
    s << ", Width = " << desc.Width;
    s << ", Height = " << desc.Height;
    s << ", Format = " << desc.Format;
    s << ", Flags = 0x" << std::hex << desc.Flags << std::dec;
    s << ')';
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    return;
  }
#ifdef DEBUG_LEVEL_0
  {
    std::stringstream s;
    s << "mods::swapchain::ResizeBuffer(";
    s << "resize: " << hr;
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  }
#endif

  if (color_space != reshade::api::color_space::unknown) {
    if (set_color_space(swapchain, color_space)) {
#ifdef DEBUG_LEVEL_0
      reshade::log::message(reshade::log::level::info, "resize_buffer(Color Space: OK)");
#endif
    } else {
      reshade::log::message(reshade::log::level::error, "resize_buffer(Color Space: Failed.)");
    }
  }
}

static void ResizeBuffer(
    reshade::api::swapchain* swapchain,
    reshade::api::format format = reshade::api::format::r16g16b16a16_float,
    reshade::api::color_space color_space = reshade::api::color_space::unknown) {
  ResizeBufferWithColorSpaceSetter(swapchain, format, color_space, ChangeColorSpace);
}

namespace internal {
static bool attached = false;

struct __declspec(uuid("b3e5d7a1-84c2-4f90-9d16-2a7c8e51f409")) SharedData {
  std::shared_mutex mutex;
  cross_addon::flat_hash_set<cross_addon::string> ignored_window_class_names;
  cross_addon::flat_hash_set<reshade::api::device_api> ignored_device_apis;
  bool bypass_dummy_windows = true;
};

static cross_addon::Shared<SharedData> shared;
}  // namespace internal

static bool IsEligibleSwapchain(HWND hwnd, reshade::api::device_api device_api) {
  // ReShade can report creation without a recognized device/queue proxy,
  // including Streamline work performed outside our thread-local scope.
  if (device_api == static_cast<reshade::api::device_api>(0)) return false;

  if (ignored_device_apis.contains(device_api)) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "utils::swapchain::IsEligibleSwapchain(Abort from ignored device api: ";
    s << static_cast<uint32_t>(device_api);
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    return false;
  }

  bool check_dummy_windows = bypass_dummy_windows;
  if (internal::shared.data != nullptr) {
    const std::shared_lock lock(internal::shared.data->mutex);
    if (internal::shared.data->ignored_device_apis.contains(device_api)) {
#ifdef DEBUG_LEVEL_0
      std::stringstream s;
      s << "utils::swapchain::IsEligibleSwapchain(Abort from ignored device api: ";
      s << static_cast<uint32_t>(device_api);
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
      return false;
    }
    check_dummy_windows = check_dummy_windows && internal::shared.data->bypass_dummy_windows;
  }

  if (renodx::utils::platform::IsToolWindow(hwnd)) {
#ifdef DEBUG_LEVEL_0
    std::stringstream s;
    s << "utils::swapchain::IsEligibleSwapchain(Tool Window: ";
    s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
    return false;
  }

  const auto class_name = renodx::utils::platform::GetWindowClassName(hwnd);
#ifdef DEBUG_LEVEL_0
  {
    std::stringstream s;
    s << "utils::swapchain::IsEligibleSwapchain(Checking class name: ";
    s << class_name;
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  }
#endif

  if (check_dummy_windows) {
    auto lower_case_view = class_name | std::views::transform([](char c) {
      return std::tolower(static_cast<unsigned char>(c));
    });
    if (!std::ranges::search(lower_case_view, std::string_view("dummy")).empty()) {
#ifdef DEBUG_LEVEL_0
      std::stringstream s;
      s << "utils::swapchain::IsEligibleSwapchain(Dummy window: ";
      s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
      return false;
    }
  }

  if (!class_name.empty()) {
    if (ignored_window_class_names.contains(class_name)) {
#ifdef DEBUG_LEVEL_0
      std::stringstream s;
      s << "utils::swapchain::IsEligibleSwapchain(Ignored class name: ";
      s << class_name;
      s << ", hwnd: ";
      s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
      return false;
    }
    if (internal::shared.data != nullptr) {
      const std::shared_lock lock(internal::shared.data->mutex);
      if (!internal::shared.data->ignored_window_class_names.empty()
          && internal::shared.data->ignored_window_class_names.contains(cross_addon::string(class_name))) {
#ifdef DEBUG_LEVEL_0
        std::stringstream s;
        s << "utils::swapchain::IsEligibleSwapchain(Ignored class name: ";
        s << class_name;
        s << ", hwnd: ";
        s << PRINT_PTR(reinterpret_cast<uintptr_t>(hwnd));
        s << ")";
        reshade::log::message(reshade::log::level::info, s.str().c_str());
#endif
        return false;
      }
    }
  }

  return true;
}

namespace internal {

static void OnInitDevice(reshade::api::device* device) {
  renodx::utils::data::Create<DeviceData>(device);
}
static void OnDestroyDevice(reshade::api::device* device) {
  renodx::utils::data::Delete<DeviceData>(device);
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  auto* device = swapchain->get_device();
  uint32_t back_buffer_count = 0;
  if (device->get_api() == reshade::api::device_api::d3d9) {
    D3DPRESENT_PARAMETERS params{};
    const auto result = reinterpret_cast<IDirect3DSwapChain9*>(static_cast<uintptr_t>(swapchain->get_native()))->GetPresentParameters(&params);
    if (FAILED(result)) {
      renodx::utils::log::e("utils::swapchain::OnInitSwapchain(GetPresentParameters failed: hr=", log::AsHex(static_cast<uint32_t>(result)), ")");
      assert(SUCCEEDED(result));
      return;
    }
    back_buffer_count = params.BackBufferCount;
  } else if (device->get_api() == reshade::api::device_api::d3d10
             || device->get_api() == reshade::api::device_api::d3d11) {
    DXGI_SWAP_CHAIN_DESC desc{};
    const auto result = reinterpret_cast<IDXGISwapChain*>(static_cast<uintptr_t>(swapchain->get_native()))->GetDesc(&desc);
    if (FAILED(result)) {
      renodx::utils::log::e("utils::swapchain::OnInitSwapchain(GetDesc failed: hr=", log::AsHex(static_cast<uint32_t>(result)), ")");
      assert(SUCCEEDED(result));
      return;
    }
    back_buffer_count = desc.BufferCount;
  } else {
    back_buffer_count = swapchain->get_back_buffer_count();
  }
  auto* swapchain_data = platform::CreateSharedObject<SwapchainData>();
  assert(swapchain_data != nullptr);
  if (swapchain_data == nullptr) return;
  swapchain_data->downstream_back_buffer_count = back_buffer_count;
  swapchain->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(SwapchainData)),
                              reinterpret_cast<uintptr_t>(swapchain_data));
  if (!IsEligibleSwapchain(static_cast<HWND>(swapchain->get_hwnd()), device->get_api())) return;
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);

  data->primary_swapchain = swapchain;
  data->back_buffer_desc = device->get_resource_desc(swapchain->get_current_back_buffer());
}

static void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  auto* swapchain_data = data::Get<SwapchainData>(swapchain);
  swapchain->set_private_data(reinterpret_cast<const uint8_t*>(&__uuidof(SwapchainData)), 0);
  platform::DeleteSharedObject(swapchain_data);
  auto* device = swapchain->get_device();
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);
  if (data->primary_swapchain == swapchain) {
    data->back_buffer_desc = {};
    if (!resize) {
      data->primary_swapchain = nullptr;
    }
  }
}

static void OnInitEffectRuntime(reshade::api::effect_runtime* runtime) {
  auto* device = runtime->get_device();
  auto* data = renodx::utils::data::Get<DeviceData>(device);

  // Runtime may be on a separate device
  std::stringstream s;
  if (data == nullptr) {
    s << "utils::swapchain::OnInitEffectRuntime(No device data: " << reinterpret_cast<uintptr_t>(device);
    s << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
    return;
  }

  reshade::api::color_space color_space;
  {
    const std::unique_lock lock(data->mutex);
    data->effect_runtimes.emplace(runtime);
    s << "utils::swapchain::OnInitEffectRuntime(Runtime: " << reinterpret_cast<uintptr_t>(device);
    if (!data->effect_runtimes.contains(runtime)) {
      s << " (new) ";
    }
    color_space = data->current_color_space;
  }
  if (color_space != reshade::api::color_space::unknown) {
    runtime->set_color_space(color_space);
    s << ", colorspace: ";
    s << color_space;
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  } else {
    s << ", colorspace: unknown";
    s << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
  }
}

static void OnDestroyEffectRuntime(reshade::api::effect_runtime* runtime) {
  auto* device = runtime->get_device();
  auto* data = renodx::utils::data::Get<DeviceData>(device);

  // Runtime may be on a separate device
  if (data == nullptr) return;

  const std::unique_lock lock(data->mutex);
  data->effect_runtimes.erase(runtime);
}

static void OnInitCommandList(reshade::api::command_list* cmd_list) {
  renodx::utils::data::Create<CommandListData>(cmd_list);
}

static void OnDestroyCommandList(reshade::api::command_list* cmd_list) {
  renodx::utils::data::Delete<CommandListData>(cmd_list);
}

inline void OnBindRenderTargetsAndDepthStencil(
    reshade::api::command_list* cmd_list,
    uint32_t count,
    const reshade::api::resource_view* rtvs,
    reshade::api::resource_view dsv) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (cmd_list_data == nullptr) return;
  cmd_list_data->has_swapchain_render_target_dirty = true;
  if (count != 0) {
    cmd_list_data->current_render_targets.assign(rtvs, rtvs + count);
  } else {
    cmd_list_data->current_render_targets.clear();
  }
  cmd_list_data->current_depth_stencil = dsv;
}

static void OnBeginRenderPass(
    reshade::api::command_list* cmd_list,
    uint32_t count, const reshade::api::render_pass_render_target_desc* rts,
    const reshade::api::render_pass_depth_stencil_desc* ds) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (cmd_list_data == nullptr) return;

  // Ignore subpasses
  if (cmd_list_data->pass_count++ != 0) return;

  cmd_list_data->current_render_targets.clear();
  cmd_list_data->current_render_targets.reserve(count);
  for (const auto& rt : std::span<const reshade::api::render_pass_render_target_desc>(rts, count)) {
    cmd_list_data->current_render_targets.push_back(rt.view);
  }
  if (ds != nullptr) {
    cmd_list_data->current_depth_stencil = ds->view;
  } else {
    cmd_list_data->current_depth_stencil = {0};
  }
  cmd_list_data->has_swapchain_render_target_dirty = true;
}

static void OnEndRenderPass(reshade::api::command_list* cmd_list) {
  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (cmd_list_data == nullptr) return;

  // Ignore subpasses
  if (--cmd_list_data->pass_count != 0) return;

  cmd_list_data->current_render_targets.clear();
  cmd_list_data->current_depth_stencil = {0};
  cmd_list_data->has_swapchain_render_target_dirty = true;
}

static void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  // Host and generated-frame presents can run concurrently on different threads.
  static thread_local std::chrono::high_resolution_clock::time_point last_time_point;
  static thread_local float last_fps_limit = 0.f;
  static thread_local std::chrono::nanoseconds busy_spin_duration{0};
  static thread_local std::uint32_t busy_spin_failures = 0;
  static thread_local std::deque<std::chrono::nanoseconds> wait_latency_history;
  constexpr size_t max_latency_history_size = 1000;
  const float target_fps = std::atomic_ref(fps_limit).load(std::memory_order_relaxed);
  if (last_fps_limit != target_fps) {
    busy_spin_duration = std::chrono::nanoseconds(0);
    wait_latency_history.clear();
    last_fps_limit = target_fps;
  }
  if (target_fps <= 0.f) return;

  const auto time_per_frame = std::chrono::high_resolution_clock::duration(std::chrono::milliseconds(1000)) / static_cast<double>(target_fps);
  const auto next_time_point = last_time_point + time_per_frame;

  auto now = std::chrono::high_resolution_clock::now();
  auto time_till_next_frame = next_time_point - now;
  if (time_till_next_frame.count() <= 0) {
    last_time_point = now;
    return;
  }

  // Use sleep/timer for as much as reliably possible
  auto wait_duration = time_till_next_frame - busy_spin_duration;
  if (wait_duration.count() > 0) {
#if defined(RENODX_FPS_LIMIT_HR_TIMER)
    static thread_local const std::unique_ptr<void, decltype(&CloseHandle)> waitable_timer(CreateWaitableTimerExW(
        nullptr, nullptr,
        CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
        TIMER_ALL_ACCESS), &CloseHandle);
    auto remaining = wait_duration;
    auto ticks = remaining.count() / 100;  // 100ns ticks
    while (remaining.count() > 0) {
      LARGE_INTEGER due;
      due.QuadPart = -ticks;
      SetWaitableTimerEx(waitable_timer.get(), &due, 0, nullptr, nullptr, nullptr, 0);
      WaitForSingleObject(waitable_timer.get(), INFINITE);
      remaining = next_time_point - busy_spin_duration - std::chrono::high_resolution_clock::now();
    }
#else
    std::this_thread::sleep_for(wait_duration);
#endif

    auto after_wait = std::chrono::high_resolution_clock::now();
    auto actual_wait_duration = after_wait - now;
    auto wait_latency = actual_wait_duration - wait_duration;

    // Record the wait latency
    wait_latency_history.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(wait_latency));
    if (wait_latency_history.size() > max_latency_history_size) {
      wait_latency_history.pop_front();
    }

    // Calculate the worst 1% latency
    if (wait_latency_history.size() >= max_latency_history_size / 10) {
      auto sorted_latencies = wait_latency_history;
      std::ranges::sort(sorted_latencies, std::greater<>());
      auto worst_1_percent = sorted_latencies[sorted_latencies.size() / 100];
      busy_spin_duration = std::chrono::duration_cast<std::chrono::nanoseconds>(worst_1_percent * 1.5);
    }

    busy_spin_failures = 0;
    now = after_wait;
  } else {
    ++busy_spin_failures;

    if (busy_spin_failures > target_fps) {
      // Full second of failures, try increasing
      busy_spin_failures = 0;

      if (wait_latency_history.empty()) {
        busy_spin_duration = std::chrono::nanoseconds(0);
      } else {
        auto sorted_latencies = wait_latency_history;
        std::ranges::sort(sorted_latencies, std::less<>());
        if (sorted_latencies[0] * 1.5 < time_per_frame) {
          // Decrease spin lock duration by 10%
          busy_spin_duration = std::chrono::duration_cast<std::chrono::nanoseconds>(busy_spin_duration * 0.90f);
        } else {
          // Lowest latency is longer than time per frame
        }
      }
    }
  }

  while (now < next_time_point) {
    YieldProcessor();  // __builtin_ia32_pause or _mm_pause
    // Spin lock until the next time point
    now = std::chrono::high_resolution_clock::now();
  }

  last_time_point = now;
}
}  // namespace internal

// This is the downstream swapchain count, after ReShade's swapchain changes.
static std::optional<uint32_t> GetDownstreamBackBufferCount(reshade::api::swapchain* swapchain) {
  const auto* data = data::Get<SwapchainData>(swapchain);
  if (data == nullptr) return std::nullopt;
  return data->downstream_back_buffer_count;
}

static void Use(DWORD fdw_reason) {
  renodx::utils::resource::Use(fdw_reason);
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH: {
      const auto sync_filters = [](internal::SharedData& data) {
        const std::unique_lock lock(data.mutex);
        for (const auto& class_name : ignored_window_class_names) {
          data.ignored_window_class_names.emplace(class_name);
        }
        for (const auto device_api : ignored_device_apis) {
          data.ignored_device_apis.insert(device_api);
        }
        if (!bypass_dummy_windows) {
          data.bypass_dummy_windows = false;
        }
      };
      if (internal::attached) {
        if (internal::shared.data != nullptr) {
          sync_filters(*internal::shared.data);
        }
        return;
      }
      internal::attached = true;

      reshade::log::message(reshade::log::level::info, "utils::swapchain attached.");

      internal::shared.RegisterModule(sync_filters);
      internal::shared.RegisterEvent<reshade::addon_event::init_device>(internal::OnInitDevice);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_device>(internal::OnDestroyDevice);
      internal::shared.RegisterEvent<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_swapchain>(internal::OnDestroySwapchain);
      internal::shared.RegisterEvent<reshade::addon_event::init_effect_runtime>(internal::OnInitEffectRuntime);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_effect_runtime>(internal::OnDestroyEffectRuntime);
      internal::shared.RegisterEvent<reshade::addon_event::init_command_list>(internal::OnInitCommandList);
      internal::shared.RegisterEvent<reshade::addon_event::destroy_command_list>(internal::OnDestroyCommandList);
      internal::shared.RegisterEvent<reshade::addon_event::bind_render_targets_and_depth_stencil>(internal::OnBindRenderTargetsAndDepthStencil);
      internal::shared.RegisterEvent<reshade::addon_event::begin_render_pass>(internal::OnBeginRenderPass);
      internal::shared.RegisterEvent<reshade::addon_event::end_render_pass>(internal::OnEndRenderPass);
      reshade::register_event<reshade::addon_event::present>(internal::OnPresent);
      break;
    }
    case DLL_PROCESS_DETACH:
      if (!internal::attached) return;
      internal::attached = false;
      reshade::unregister_event<reshade::addon_event::present>(internal::OnPresent);
      internal::shared.UnregisterEvent<reshade::addon_event::init_device>(internal::OnInitDevice);
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_device>(internal::OnDestroyDevice);
      internal::shared.UnregisterEvent<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_swapchain>(internal::OnDestroySwapchain);
      internal::shared.UnregisterEvent<reshade::addon_event::init_effect_runtime>(internal::OnInitEffectRuntime);
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_effect_runtime>(internal::OnDestroyEffectRuntime);
      internal::shared.UnregisterEvent<reshade::addon_event::init_command_list>(internal::OnInitCommandList);
      internal::shared.UnregisterEvent<reshade::addon_event::destroy_command_list>(internal::OnDestroyCommandList);
      internal::shared.UnregisterEvent<reshade::addon_event::bind_render_targets_and_depth_stencil>(internal::OnBindRenderTargetsAndDepthStencil);
      internal::shared.UnregisterEvent<reshade::addon_event::begin_render_pass>(internal::OnBeginRenderPass);
      internal::shared.UnregisterEvent<reshade::addon_event::end_render_pass>(internal::OnEndRenderPass);
      internal::shared.UnregisterModule();

      break;
  }
}
}  // namespace renodx::utils::swapchain

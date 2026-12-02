/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>
#include <d3d12.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <format>
#include <mutex>
#include <shared_mutex>
#include <string>
#include <include/reshade.hpp>
#include "../path.hpp"
#include "./owned_streamline.hpp"

namespace renodx::utils::dlss::frame_generation {

struct HostConfig {
  std::string project_id;
  std::string engine_version;
  std::string log_label = "RenoDX Streamline";
#if defined(NDEBUG)
  bool disable_debug_text = true;
  bool load_debug_ui = false;
#else
  bool disable_debug_text = false;
  bool load_debug_ui = true;
#endif
};

namespace internal {
struct Runtime {
  std::shared_mutex mutex;
  HostConfig config;
  owned_streamline::Api api;
  std::filesystem::path plugin_path;
  const wchar_t* plugin_paths[1] = {};
  bool initialization_attempted = false;
  bool initialized = false;
  reshade::api::device* bound_reshade_device = nullptr;
  bool features_ready = false;
};
inline Runtime runtime;

inline void LogMessage(sl::LogType type, const char* message) {
  auto level = reshade::log::level::info;
  if (type == sl::LogType::eError) {
    level = reshade::log::level::error;
  } else if (type == sl::LogType::eWarn) {
    level = reshade::log::level::warning;
  }
  reshade::log::message(
      level,
      std::format(
          "{}: {}",
          runtime.config.log_label,
          message != nullptr ? message : "")
          .c_str());
}

inline bool Initialize() {
  std::scoped_lock lock(runtime.mutex);
  if (runtime.initialized) return true;
  if (runtime.config.project_id.empty() || runtime.config.engine_version.empty()) {
    return false;
  }
  if (runtime.initialization_attempted) return false;
  runtime.initialization_attempted = true;

  runtime.plugin_path = path::GetExecutableBasePath();
  if (runtime.plugin_path.empty()) {
    reshade::log::message(reshade::log::level::error, "Streamline: could not locate the executable directory.");
    return false;
  }
  if (runtime.api.module == nullptr) {
    runtime.api.module = LoadLibraryW(
        (runtime.plugin_path / L"sl.interposer.dll").c_str());
  }
  if (runtime.api.module == nullptr
      || !runtime.api.ResolveCore(runtime.api.module)) {
    reshade::log::message(
        reshade::log::level::error,
        std::format(
            "{}: the matched sl.interposer.dll or required exports are unavailable.",
            runtime.config.log_label)
            .c_str());
    return false;
  }

  std::array<sl::Feature, 4u> features = {
      sl::kFeatureDLSS_G,
      sl::kFeatureReflex,
      sl::kFeaturePCL,
  };
  uint32_t feature_count = 3u;
  if (runtime.config.load_debug_ui) {
    features[feature_count++] = sl::kFeatureImGUI;
  }
  runtime.plugin_paths[0] = runtime.plugin_path.c_str();
  sl::Preferences preferences = {};
  preferences.logLevel = sl::LogLevel::eDefault;
  preferences.pathsToPlugins = runtime.plugin_paths;
  preferences.numPathsToPlugins = 1u;
  preferences.pathToLogsAndData = runtime.plugin_path.c_str();
  preferences.logMessageCallback = &LogMessage;
  preferences.flags = sl::PreferenceFlags::eUseManualHooking
                    | sl::PreferenceFlags::eUseFrameBasedResourceTagging;
  if (runtime.config.disable_debug_text) {
    preferences.flags |= sl::PreferenceFlags::eDisableDebugText;
  }
  preferences.featuresToLoad = features.data();
  preferences.numFeaturesToLoad = feature_count;
  preferences.engine = sl::EngineType::eCustom;
  preferences.engineVersion = runtime.config.engine_version.c_str();
  preferences.projectId = runtime.config.project_id.c_str();
  preferences.renderAPI = sl::RenderAPI::eD3D12;

  const auto result = runtime.api.init(preferences, sl::kSDKVersion);
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error, std::format("{}: slInit failed ({:#x}).", runtime.config.log_label, static_cast<uint32_t>(result)).c_str());
    return false;
  }
  runtime.initialized = true;
  reshade::log::message(
      reshade::log::level::info,
      std::format(
          "{}: initialized in manual-hooking mode with Frame Generation Off.",
          runtime.config.log_label)
          .c_str());
  return true;
}

inline bool BindDevice(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d12) return false;
  std::scoped_lock lock(runtime.mutex);
  if (!runtime.initialized) return false;
  if (runtime.bound_reshade_device != nullptr && runtime.bound_reshade_device != device) return false;
  if (runtime.features_ready) return true;

  auto* const native_device = reinterpret_cast<ID3D12Device*>(device->get_native());
  if (runtime.bound_reshade_device == nullptr) {
    const auto result = runtime.api.set_d3d_device(native_device);
    if (result != sl::Result::eOk) {
      reshade::log::message(reshade::log::level::error, std::format("{}: slSetD3DDevice failed ({:#x}).", runtime.config.log_label, static_cast<uint32_t>(result)).c_str());
      return false;
    }
    runtime.bound_reshade_device = device;
  }
  auto luid = native_device->GetAdapterLuid();
  sl::AdapterInfo adapter = {};
  adapter.deviceLUID = reinterpret_cast<uint8_t*>(&luid);
  adapter.deviceLUIDSizeInBytes = sizeof(luid);
  auto result = runtime.api.is_feature_supported(sl::kFeatureDLSS_G, adapter);
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error, std::format("{}: D3D12 device or adapter rejected ({:#x}).", runtime.config.log_label, static_cast<uint32_t>(result)).c_str());
    return false;
  }
  if (!runtime.api.ResolveDLSSG() || !runtime.api.ResolveLatency(true)) {
    reshade::log::message(reshade::log::level::error, "Streamline feature functions unavailable.");
    return false;
  }
  sl::ReflexOptions options = {};
  options.mode = sl::ReflexMode::eOff;
  result = runtime.api.set_reflex_options(options);
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error, std::format("{}: Reflex Off failed ({:#x}).", runtime.config.log_label, static_cast<uint32_t>(result)).c_str());
    return false;
  }
  runtime.features_ready = true;
  return true;
}

inline void Shutdown() {
  std::scoped_lock lock(runtime.mutex);
  runtime.initialization_attempted = false;
  if (!runtime.initialized) return;
  runtime.initialized = false;
  const auto result = runtime.api.shutdown();
  runtime.bound_reshade_device = nullptr;
  runtime.features_ready = false;
  runtime.api.ResetFeatureFunctions();
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error, std::format("{}: slShutdown failed ({:#x}).", runtime.config.log_label, static_cast<uint32_t>(result)).c_str());
  }
  // Keep the interposer loaded while DXGI and D3D12 wrappers unwind.
}
}  // namespace internal

inline bool ConfigureHost(const HostConfig& config) {
  if (config.project_id.empty() || config.engine_version.empty()
      || config.log_label.empty()) {
    return false;
  }
  std::scoped_lock lock(internal::runtime.mutex);
  if (internal::runtime.initialization_attempted) return false;
  internal::runtime.config = config;
  return true;
}

}  // namespace renodx::utils::dlss::frame_generation

/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <span>
#include <array>
#include <cstdint>
#include <filesystem>
#include <format>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <string>
#include <include/reshade.hpp>
#include "../path.hpp"
#include "./neural_rendering.hpp"
#include "./owned_streamline.hpp"

namespace renodx::utils::dlss::frame_generation {

enum class Mode : uint8_t {
  OFF,
  FIXED,
  AUTOMATIC,
};

enum class ReflexMode : uint8_t {
  OFF,
  ON,
  ON_WITH_BOOST,
};

enum class ResourceType : uint8_t {
  DEPTH,
  MOTION_VECTORS,
  HUDLESS_COLOR,
  UI_ALPHA,
  BACK_BUFFER,
};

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
  bool enable_neural_rendering = false;
};

struct Status {
  bool dynamic_mfg_supported = false;
  uint32_t frames_to_generate_max = 0u;
  bool state_query_failed = false;
  bool state_ok = true;
  bool neural_rendering_available = false;
};

struct Options {
  Mode mode = Mode::OFF;
  uint32_t frames_to_generate = 1u;
  uint32_t width = 0u;
  uint32_t height = 0u;
  uint32_t mvec_depth_width = 0u;
  uint32_t mvec_depth_height = 0u;
  reshade::api::format color_format = reshade::api::format::unknown;
  reshade::api::format motion_format = reshade::api::format::unknown;
  reshade::api::format depth_format = reshade::api::format::unknown;
  reshade::api::format hudless_format = reshade::api::format::unknown;
  reshade::api::format ui_format = reshade::api::format::unknown;
  uint32_t back_buffer_count = 0u;
  ReflexMode reflex_mode = ReflexMode::ON;
  uint32_t frame_limit_us = 0u;
  bool ui_recomposition = false;
  float dynamic_target_frame_rate = 0.f;
  bool retain_resources_when_off = false;
};

struct FrameResource {
  reshade::api::resource resource = {0u};
  reshade::api::resource_usage usage = reshade::api::resource_usage::undefined;
  ResourceType type = ResourceType::DEPTH;
};

struct FrameSubmission {
  uint32_t frame_index = 0u;
  temporal::FrameState temporal = {};
  std::span<const FrameResource> resources;
};

struct InputCompletion {
  uint32_t frame_index = 0u;
  Microsoft::WRL::ComPtr<ID3D12Fence> fence;
  uint64_t value = 0u;
  uint32_t frames_actually_presented = 0u;
};

namespace internal {
struct Runtime {
  std::shared_mutex mutex;
  HostConfig config;
  owned_streamline::Api api;
  neural_rendering::PFun_slDLSSNRSetOptions* set_neural_rendering_options = nullptr;
  std::filesystem::path plugin_path;
  const wchar_t* plugin_paths[1] = {};
  bool initialization_attempted = false;
  bool initialized = false;
  reshade::api::device* bound_reshade_device = nullptr;
  bool features_ready = false;
  bool multiple_presents_logged = false;
  bool state_ok = true;
  std::atomic_bool presentation_chain_ready = false;
  bool dynamic_mfg_supported = false;
  uint32_t frames_to_generate_max = 0u;
  bool state_query_failed = false;
  sl::FrameToken* frame_token = nullptr;
  owned_streamline::FrameGenerationTags frame_generation_tags;
  uint32_t requested_frame_index = 0u;
  std::optional<uint32_t> last_measured_frame;
  bool simulation_started = false;
  bool frame_tags_active = false;
  bool present_started = false;
  Options configured_options = {};
  sl::DLSSGMode configured_streamline_mode = sl::DLSSGMode::eOff;
  bool has_configured_options = false;
  bool options_applied_after_tags = false;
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

  std::array<sl::Feature, 5u> features = {
      sl::kFeatureDLSS_G,
      sl::kFeatureReflex,
      sl::kFeaturePCL,
  };
  uint32_t feature_count = 3u;
  if (runtime.config.load_debug_ui) {
    features[feature_count++] = sl::kFeatureImGUI;
  }
  if (runtime.config.enable_neural_rendering) {
    features[feature_count++] = sl::kFeatureDLSS_NR;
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
  if (runtime.config.enable_neural_rendering) {
    void* set_options = nullptr;
    auto nr_result = runtime.api.is_feature_supported(sl::kFeatureDLSS_NR, adapter);
    if (nr_result == sl::Result::eOk) {
      nr_result = runtime.api.get_feature_function(sl::kFeatureDLSS_NR, "slDLSSNRSetOptions", set_options);
    }
    if (nr_result == sl::Result::eOk) {
      runtime.set_neural_rendering_options = reinterpret_cast<neural_rendering::PFun_slDLSSNRSetOptions*>(set_options);
    } else {
      reshade::log::message(reshade::log::level::warning,
                            std::format("{}: Neural Rendering unavailable ({:#x}).", runtime.config.log_label,
                                        static_cast<uint32_t>(nr_result)).c_str());
    }
  }
  runtime.features_ready = true;
  return true;
}

inline bool ApplyOptionsLocked(const Options &requested, bool query_state, InputCompletion* completion = nullptr) {
  if (!runtime.features_ready) return false;
  if (requested.mode != Mode::OFF &&
      (requested.width == 0u || requested.height == 0u || requested.mvec_depth_width == 0u ||
       requested.mvec_depth_height == 0u || requested.back_buffer_count == 0u ||
       requested.color_format == reshade::api::format::unknown ||
       requested.motion_format == reshade::api::format::unknown ||
       requested.depth_format == reshade::api::format::unknown ||
       requested.hudless_format == reshade::api::format::unknown)) {
    return false;
  }

  Options options = requested;
  // DLSS-G requires active Reflex even when the independent Reflex setting is
  // Off.
  if (options.mode != Mode::OFF && options.reflex_mode == ReflexMode::OFF) {
    options.reflex_mode = ReflexMode::ON;
  }
  options.frames_to_generate = std::clamp(options.frames_to_generate, 1u, 5u);
  sl::DLSSGMode streamline_mode = sl::DLSSGMode::eOff;
  if (options.mode == Mode::FIXED) {
    streamline_mode = sl::DLSSGMode::eOn;
  } else if (options.mode == Mode::AUTOMATIC) {
    streamline_mode = sl::DLSSGMode::eDynamic;
  }
  if (streamline_mode == sl::DLSSGMode::eOn) {
    const uint32_t maximum = runtime.frames_to_generate_max;
    options.frames_to_generate = std::min(options.frames_to_generate, maximum == 0u ? 1u : maximum);
  } else if (streamline_mode == sl::DLSSGMode::eDynamic && !runtime.dynamic_mfg_supported) {
    streamline_mode = sl::DLSSGMode::eAuto;
    options.frames_to_generate = 1u;
  }

  if (!runtime.has_configured_options ||
      runtime.configured_options.reflex_mode != options.reflex_mode ||
      runtime.configured_options.frame_limit_us != options.frame_limit_us) {
    sl::ReflexOptions reflex_options = {};
    switch (options.reflex_mode) {
    case ReflexMode::OFF:
      reflex_options.mode = sl::ReflexMode::eOff;
      break;
    case ReflexMode::ON_WITH_BOOST:
      reflex_options.mode = sl::ReflexMode::eLowLatencyWithBoost;
      break;
    default:
      reflex_options.mode = sl::ReflexMode::eLowLatency;
      break;
    }
    reflex_options.frameLimitUs = options.frame_limit_us;
    const auto result = runtime.api.set_reflex_options(reflex_options);

    if (result != sl::Result::eOk)
      return false;
    runtime.configured_options.reflex_mode = options.reflex_mode;
    runtime.configured_options.frame_limit_us = options.frame_limit_us;
  }

  if (!runtime.has_configured_options ||
      (runtime.frame_tags_active && !runtime.options_applied_after_tags) ||
      runtime.configured_options.mode != options.mode ||
      runtime.configured_streamline_mode != streamline_mode ||
      runtime.configured_options.frames_to_generate != options.frames_to_generate ||
      runtime.configured_options.width != options.width ||
      runtime.configured_options.height != options.height ||
      runtime.configured_options.mvec_depth_width != options.mvec_depth_width ||
      runtime.configured_options.mvec_depth_height != options.mvec_depth_height ||
      runtime.configured_options.color_format != options.color_format ||
      runtime.configured_options.motion_format != options.motion_format ||
      runtime.configured_options.depth_format != options.depth_format ||
      runtime.configured_options.hudless_format != options.hudless_format ||
      runtime.configured_options.ui_format != options.ui_format ||
      runtime.configured_options.back_buffer_count != options.back_buffer_count ||
      runtime.configured_options.ui_recomposition != options.ui_recomposition ||
      runtime.configured_options.dynamic_target_frame_rate != options.dynamic_target_frame_rate ||
      runtime.configured_options.retain_resources_when_off != options.retain_resources_when_off) {
    sl::DLSSGOptions streamline_options = {};
    streamline_options.mode = streamline_mode;
    streamline_options.dynamicTargetFrameRate = options.dynamic_target_frame_rate;
    if (options.retain_resources_when_off) {
      streamline_options.flags = sl::DLSSGFlags::eRetainResourcesWhenOff;
    }
    streamline_options.numFramesToGenerate = options.frames_to_generate;
    streamline_options.numBackBuffers = options.back_buffer_count;
    streamline_options.mvecDepthWidth = options.mvec_depth_width;
    streamline_options.mvecDepthHeight = options.mvec_depth_height;
    streamline_options.colorWidth = options.width;
    streamline_options.colorHeight = options.height;
    streamline_options.colorBufferFormat = static_cast<DXGI_FORMAT>(options.color_format);
    streamline_options.mvecBufferFormat = options.mode != Mode::OFF
                                              ? static_cast<DXGI_FORMAT>(options.motion_format)
                                              : DXGI_FORMAT_UNKNOWN;
    streamline_options.depthBufferFormat = options.mode != Mode::OFF
                                               ? static_cast<DXGI_FORMAT>(options.depth_format)
                                               : DXGI_FORMAT_UNKNOWN;
    streamline_options.hudLessBufferFormat = options.mode != Mode::OFF
                                                 ? static_cast<DXGI_FORMAT>(options.hudless_format)
                                                 : DXGI_FORMAT_UNKNOWN;
    streamline_options.uiBufferFormat = options.mode != Mode::OFF && options.ui_recomposition
                                            ? static_cast<DXGI_FORMAT>(options.ui_format)
                                            : DXGI_FORMAT_UNKNOWN;
    streamline_options.enableUserInterfaceRecomposition =
        options.mode != Mode::OFF && options.ui_recomposition ? sl::Boolean::eTrue
                                                              : sl::Boolean::eFalse;
    const char *streamline_mode_name = "Unknown";
    switch (streamline_mode) {
    case sl::DLSSGMode::eOff:
      streamline_mode_name = "Off";
      break;
    case sl::DLSSGMode::eOn:
      streamline_mode_name = "On";
      break;
    case sl::DLSSGMode::eAuto:
      streamline_mode_name = "Auto";
      break;
    case sl::DLSSGMode::eDynamic:
      streamline_mode_name = "Dynamic";
      break;
    case sl::DLSSGMode::eCount:
      break;
    }
    const auto result = runtime.api.set_dlssg_options(sl::ViewportHandle(0u), streamline_options);
    reshade::log::message(result == sl::Result::eOk ? reshade::log::level::info
                                                    : reshade::log::level::error,
                          std::format("{}: DLSS-G options mode={} result={:#x}, output={}x{}, "
                                      "motion/depth={}x{}, back_buffers={}, "
                                      "retain_resources_when_off={}.",
                                      runtime.config.log_label, streamline_mode_name,
                                      static_cast<int32_t>(result), options.width, options.height,
                                      options.mvec_depth_width, options.mvec_depth_height,
                                      options.back_buffer_count, options.retain_resources_when_off)
                              .c_str());

    if (result != sl::Result::eOk)
      return false;
    runtime.configured_options = options;
    runtime.configured_streamline_mode = streamline_mode;
    runtime.has_configured_options = true;
    runtime.options_applied_after_tags = runtime.frame_tags_active;
  }

  if (query_state) {
    sl::DLSSGState state = {};
    const auto result = runtime.api.get_dlssg_state(sl::ViewportHandle(0u), state, nullptr);
    runtime.state_query_failed = result != sl::Result::eOk;

    if (result != sl::Result::eOk) {
      reshade::log::message(reshade::log::level::error,
                            std::format("{}: DLSS-G state query failed ({:#x}).",
                                        runtime.config.log_label, static_cast<int32_t>(result))
                                .c_str());
      return false;
    }
    {
      if (completion != nullptr) {
        *completion = {.frame_index = runtime.requested_frame_index,
                       .fence = static_cast<ID3D12Fence*>(state.inputsProcessingCompletionFence),
                       .value = state.lastPresentInputsProcessingCompletionFenceValue,
                       .frames_actually_presented = state.numFramesActuallyPresented};
      }
      runtime.frames_to_generate_max = state.numFramesToGenerateMax;

      runtime.dynamic_mfg_supported = state.bIsDynamicMFGSupported == sl::Boolean::eTrue;
      runtime.state_ok = state.status == sl::DLSSGStatus::eOk;
      if (options.mode != Mode::OFF && runtime.state_ok && state.numFramesActuallyPresented > 1u && !runtime.multiple_presents_logged) {
        runtime.multiple_presents_logged = true;
        reshade::log::message(reshade::log::level::info,
                              std::format("{}: DLSS-G reported {} frames presented since the previous state query (application frame {}).",
                                          runtime.config.log_label, state.numFramesActuallyPresented, runtime.requested_frame_index).c_str());
      }
      if (options.mode != Mode::OFF && !runtime.state_ok) {
        reshade::log::message(reshade::log::level::error,
                              std::format("{}: DLSS-G runtime status failure: {:#x}.",
                                          runtime.config.log_label,
                                          static_cast<uint32_t>(state.status))
                                  .c_str());
        assert((static_cast<uint32_t>(state.status) &
                static_cast<uint32_t>(sl::DLSSGStatus::eFailReflexNotDetectedAtRuntime)) == 0u &&
               "DLSS-G lost Reflex detection; inspect frame markers and "
               "matching resource tags in sl.log");
        return false;
      }
    }
  }
  return true;
}

inline bool TryWithdrawFrameTagsLocked() {
  const auto result = runtime.frame_generation_tags.Withdraw(runtime.api);
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error,
                          std::format("{}: could not withdraw frame tags: {:#x}.",
                                      runtime.config.log_label, static_cast<int32_t>(result))
                              .c_str());
    assert(result == sl::Result::eOk && "Outstanding frame tags must be withdrawn");
    return false;
  }
  runtime.frame_tags_active = false;
  return true;
}

inline void ReleaseActiveFrameLocked() {
  runtime.frame_token = nullptr;
  runtime.simulation_started = false;
  runtime.present_started = false;
}

inline bool EndFrameLocked() {
  runtime.last_measured_frame.reset();
  // Aborting a submission is not a completed Present.
  const bool withdrawn = TryWithdrawFrameTagsLocked();
  ReleaseActiveFrameLocked();
  return withdrawn;
}

inline bool AcquireFrameLocked(uint32_t frame_index) {
  // Streamline owns and reuses token slots. Withdraw before requesting another
  // slot.
  if (!TryWithdrawFrameTagsLocked())
    return false;
  uint32_t requested_index = frame_index;
  const auto token_result =
      runtime.api.get_new_frame_token(runtime.frame_token, &requested_index);

  if (token_result != sl::Result::eOk || runtime.frame_token == nullptr) {
    runtime.frame_token = nullptr;
    return false;
  }

  runtime.requested_frame_index = frame_index;
  runtime.simulation_started = false;
  runtime.present_started = false;
  return true;
}

inline void Shutdown(reshade::api::device* destroyed_device = nullptr) {
  std::scoped_lock lock(runtime.mutex);
  if (destroyed_device != nullptr && runtime.bound_reshade_device != destroyed_device) return;
  runtime.initialization_attempted = false;
  if (!runtime.initialized)
    return;
  EndFrameLocked();
  runtime.has_configured_options = false;
  runtime.frames_to_generate_max = 0u;
  runtime.multiple_presents_logged = false;
  runtime.dynamic_mfg_supported = false;
  runtime.state_query_failed = false;
  runtime.state_ok = true;
  runtime.presentation_chain_ready = false;
  runtime.initialized = false;
  const auto result = runtime.api.shutdown();
  runtime.bound_reshade_device = nullptr;
  runtime.frame_generation_tags = {};
  runtime.features_ready = false;
  runtime.set_neural_rendering_options = nullptr;
  runtime.api.ResetFeatureFunctions();
  if (result != sl::Result::eOk) {
    reshade::log::message(reshade::log::level::error,
                          std::format("{}: slShutdown failed ({:#x}).",
                                      runtime.config.log_label,
                                      static_cast<uint32_t>(result))
                              .c_str());
  }
  // Keep the interposer loaded while DXGI and D3D12 wrappers unwind.
}
}  // namespace internal

inline void Use(DWORD reason) {
  static bool attached = false;
  static constexpr auto on_destroy_device = +[](reshade::api::device* device) { internal::Shutdown(device); };
  if (reason == DLL_PROCESS_ATTACH && !attached) {
    reshade::register_event<reshade::addon_event::destroy_device>(on_destroy_device);
    attached = true;
  } else if (reason == DLL_PROCESS_DETACH && attached) {
    reshade::unregister_event<reshade::addon_event::destroy_device>(on_destroy_device);
    internal::Shutdown();
    attached = false;
  }
}

// Read cached SDK status without querying or consuming presentation state.
inline Status CopyStatus() {
  const std::shared_lock lock(internal::runtime.mutex);
  return {.dynamic_mfg_supported = internal::runtime.dynamic_mfg_supported,
          .frames_to_generate_max = internal::runtime.frames_to_generate_max,
          .state_query_failed = internal::runtime.state_query_failed,
          .state_ok = internal::runtime.state_ok,
          .neural_rendering_available = internal::runtime.set_neural_rendering_options != nullptr};
}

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

inline void SetPresentationChainReady(bool ready) {
  std::scoped_lock lock(internal::runtime.mutex);
  internal::runtime.presentation_chain_ready.store(ready,
                                                   std::memory_order_release);
  if (!ready) internal::EndFrameLocked();
}

inline bool ApplyOptions(const Options& options, bool query_state = false) {
  std::scoped_lock lock(internal::runtime.mutex);
  if (query_state || options.mode == Mode::OFF) internal::runtime.last_measured_frame.reset();
  return internal::ApplyOptionsLocked(options, query_state);
}

inline bool SubmitFrame(const Options& options,
                        const FrameSubmission& submission,
                        bool* inputs_retained = nullptr) {
  auto& runtime = internal::runtime;
  std::scoped_lock lock(runtime.mutex);

  if (inputs_retained != nullptr) {
    *inputs_retained = false;
  }
  const auto fail_submission = [inputs_retained]() {
    if (internal::EndFrameLocked() && inputs_retained != nullptr) {
      *inputs_retained = false;
    }
    return false;
  };
  if (!runtime.features_ready || (runtime.frame_token != nullptr &&
      (runtime.requested_frame_index != submission.frame_index || runtime.present_started))) {
    return false;
  }
  if (options.mode == Mode::OFF || submission.resources.empty()
      || submission.resources.size() > 8u || !submission.temporal.camera_matrices_valid
      || !submission.temporal.projection_valid
      || !runtime.presentation_chain_ready.load(std::memory_order_acquire)) {
    return fail_submission();
  }
  if (runtime.frame_token == nullptr) {
    if (!internal::AcquireFrameLocked(submission.frame_index))
      return false;
  }
  const auto mark = [&](sl::PCLMarker marker) {
    const auto result =
        runtime.api.set_pcl_marker(marker, *runtime.frame_token);
    if (result == sl::Result::eOk)
      return true;
    reshade::log::message(
        reshade::log::level::error,
        std::format("{}: marker {} failed ({:#x}).", runtime.config.log_label,
                    static_cast<uint32_t>(marker), static_cast<int32_t>(result))
            .c_str());
    return false;
  };
  if (runtime.simulation_started) {
    if (!mark(sl::PCLMarker::eSimulationEnd))
      return fail_submission();
    runtime.simulation_started = false;
  }
  if (!mark(sl::PCLMarker::eRenderSubmitStart))
    return fail_submission();
  const auto constants = owned_streamline::SetFrameConstants(
      runtime.api, *runtime.frame_token, sl::ViewportHandle(0u),
      submission.temporal);
  if (constants != sl::Result::eOk)
    return fail_submission();
  std::array<owned_streamline::FrameResource, 8u> resources = {};
  for (size_t index = 0u; index < submission.resources.size(); ++index) {
    const auto& source = submission.resources[index];
    if (source.resource.handle == 0u && source.type != ResourceType::BACK_BUFFER) {
      return fail_submission();
    }
    sl::BufferType buffer_type;
    switch (source.type) {
      case ResourceType::MOTION_VECTORS:
        buffer_type = sl::kBufferTypeMotionVectors;
        break;
      case ResourceType::HUDLESS_COLOR:
        buffer_type = sl::kBufferTypeHUDLessColor;
        break;
      case ResourceType::UI_ALPHA:
        buffer_type = sl::kBufferTypeUIAlpha;
        break;
      case ResourceType::BACK_BUFFER:
        buffer_type = sl::kBufferTypeBackbuffer;
        break;
      default:
        buffer_type = sl::kBufferTypeDepth;
        break;
    }
    const bool use_motion_extent = source.type == ResourceType::DEPTH || source.type == ResourceType::MOTION_VECTORS;
    resources[index] = {
        .native = reinterpret_cast<void*>(
            static_cast<uintptr_t>(source.resource.handle)),
        .state = (source.usage == reshade::api::resource_usage::general
                      ? static_cast<uint32_t>(D3D12_RESOURCE_STATE_COMMON)
                      : static_cast<uint32_t>(source.usage)),
        .type = buffer_type,
        .width = (use_motion_extent ? options.mvec_depth_width : options.width),
        .height =
            (use_motion_extent ? options.mvec_depth_height : options.height),
    };
  }

  if (inputs_retained != nullptr) {
    *inputs_retained = true;
  }
  auto result = runtime.frame_generation_tags.Submit(
      runtime.api, *runtime.frame_token,
      std::span(resources).first(submission.resources.size()));

  if (result != sl::Result::eOk)
    return fail_submission();
  runtime.frame_tags_active = true;
  if (!internal::ApplyOptionsLocked(options, false)) {
    return fail_submission();
  }
  if (!mark(sl::PCLMarker::eRenderSubmitEnd) || !mark(sl::PCLMarker::ePresentStart))
    return fail_submission();
  runtime.present_started = true;

  return true;
}

/// Returns the matching SDK input-retirement dependency through completion.
/// An empty fence is not proof that the inputs can be reused on another queue.
inline void FinishFrame(const Options& options, InputCompletion* completion) {
  if (completion != nullptr) *completion = {};
  auto& runtime = internal::runtime;
  std::scoped_lock lock(runtime.mutex);
  const bool had_present_start =
      runtime.frame_token != nullptr && runtime.present_started;
  bool present_completed = false;
  if (had_present_start) {
    const auto result = runtime.api.set_pcl_marker(sl::PCLMarker::ePresentEnd,
                                                   *runtime.frame_token);
    present_completed = result == sl::Result::eOk;
    if (!present_completed) {
      reshade::log::message(reshade::log::level::error,
                            std::format("{}: PresentEnd failed ({:#x}).",
                                        runtime.config.log_label,
                                        static_cast<int32_t>(result))
                                .c_str());
    }
  }
  internal::ReleaseActiveFrameLocked();
  runtime.frame_tags_active = false;
  const auto previous = runtime.last_measured_frame;
  runtime.last_measured_frame.reset();
  if (!had_present_start) return;
  const bool updated = internal::ApplyOptionsLocked(options, true, completion);
  if (!updated) {
    reshade::log::message(
        reshade::log::level::error,
        "Streamline: could not update completed frame state.");
  }
  if (present_completed && updated && options.mode != Mode::OFF) {
    runtime.last_measured_frame = runtime.requested_frame_index;
  }
  // The SDK counts all presents since the last query. Discard ambiguous counts, not retirement fences.
  if (completion && (!previous || runtime.last_measured_frame != *previous + 1u)) {
    completion->frames_actually_presented = 0u;
  }
}

inline void FinishFrame(const Options& options) {
  FinishFrame(options, nullptr);
}

/// Call only at the start of application simulation, before rendering this
/// frame.
inline bool TryBeginSimulation(uint32_t frame_index) {
  auto& runtime = internal::runtime;
  std::scoped_lock lock(runtime.mutex);
  if (!runtime.features_ready)
    return false;
  if (runtime.frame_token != nullptr) {
    return runtime.requested_frame_index == frame_index && runtime.simulation_started;
  }
  if (!internal::AcquireFrameLocked(frame_index))
    return false;
  auto result = runtime.api.reflex_sleep(*runtime.frame_token);

  if (result != sl::Result::eOk) {
    runtime.frame_token = nullptr;
    reshade::log::message(
        reshade::log::level::error,
        std::format("{}: Reflex sleep failed for frame {} ({:#x}).",
                    runtime.config.log_label, frame_index,
                    static_cast<int32_t>(result))
            .c_str());
    return false;
  }
  result = runtime.api.set_pcl_marker(sl::PCLMarker::eSimulationStart,
                                      *runtime.frame_token);

  runtime.simulation_started = result == sl::Result::eOk;
  if (!runtime.simulation_started) {
    runtime.frame_token = nullptr;
    reshade::log::message(
        reshade::log::level::error,
        std::format("{}: SimulationStart failed for frame {} ({:#x}).",
                    runtime.config.log_label, frame_index,
                    static_cast<int32_t>(result))
            .c_str());
  }
  return runtime.simulation_started;
}

/// Returns whether the SDK tags were withdrawn, not whether a presented frame has retired.
inline bool Disable(const Options& options) {
  auto& runtime = internal::runtime;
  std::scoped_lock lock(runtime.mutex);
  runtime.last_measured_frame.reset();
  auto disabled = options;
  disabled.mode = Mode::OFF;
  disabled.frames_to_generate = 1u;
  disabled.ui_recomposition = false;
  if (!internal::ApplyOptionsLocked(disabled, false)) {
    reshade::log::message(
        reshade::log::level::error,
        "Streamline: could not apply disabled frame-generation options.");
  }
  return internal::TryWithdrawFrameTagsLocked();
}

inline bool HasActiveFrame() {
  std::scoped_lock lock(internal::runtime.mutex);
  return internal::runtime.frame_token != nullptr;
}

// A failed later request does not replace the last options accepted by the SDK.
inline bool HasActiveConfiguration() {
  const std::shared_lock lock(internal::runtime.mutex);
  return internal::runtime.has_configured_options && internal::runtime.configured_options.mode != Mode::OFF;
}

}  // namespace renodx::utils::dlss::frame_generation

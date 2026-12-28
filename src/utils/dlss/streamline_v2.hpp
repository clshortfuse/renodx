/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <sl_core_types.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cstdlib>
#include <exception>
#include <iterator>
#include <memory>
#include <mutex>
#include <optional>
#include <ranges>
#include <shared_mutex>
#include <span>
#include <vector>


#include <d3d11.h>
#include <d3d12.h>
#include <dxgi.h>
#include <dxgi1_6.h>
#include <sl.h>
#include <sl_dlss.h>
#include <sl_dlss_g.h>
#include <sl_pcl.h>

#include <cstdint>
#include <filesystem>
#include <format>
#include <gtl/phmap.hpp>

#include <iostream>
#include <sstream>

#include <include/reshade.hpp>

#include <sl_helpers.h>
#include "../cross_addon.hpp"
#include "../data.hpp"
#include "../detour.hpp"
#include "../directx.hpp"
#include "../platform.hpp"
#include "../resource.hpp"
#include "./streamline_buffer_types.hpp"
#include "./streamline_constants.hpp"
#include "./streamline_evaluation.hpp"
#include "./streamline_resource_tag_replacement.hpp"


// https://github.com/NVIDIAGameWorks/Streamline/blob/main/docs/ProgrammingGuide.md
// https://github.com/NVIDIAGameWorks/Streamline/blob/main/docs/ProgrammingGuideDLSS_G.md
// https://github.com/NVIDIAGameWorks/Streamline/blob/main/docs/ProgrammingGuideManualHooking.md

namespace renodx::utils::dlss::streamline::v2 {

static evaluation::BeforeCallback dispatch_evaluation_before = nullptr;
static evaluation::AfterCallback dispatch_evaluation_after = nullptr;
static constants::Callback dispatch_constants = nullptr;
static decltype(&slInit) Real_slInit = nullptr;
static decltype(&slGetFeatureVersion) Real_slGetFeatureVersion = nullptr;
static decltype(&slSetD3DDevice) Real_slSetD3DDevice = nullptr;
static decltype(&slGetFeatureFunction) Real_slGetFeatureFunction = nullptr;
static bool rewrite_resource_tags_to_clones = false;
static resource_tag_replacement::ResourceLookupCallback lookup_tagged_resource = nullptr;
using DLSSGSetOptionsOverrideCallback = void (*)(const sl::ViewportHandle& viewport, sl::DLSSGOptions& options);
using DLSSGSetOptionsResultCallback = void (*)(const sl::ViewportHandle& viewport,
                                               const sl::DLSSGOptions& requested_options,
                                               const sl::DLSSGOptions& applied_options,
                                               sl::Result result);
static DLSSGSetOptionsOverrideCallback override_dlssg_set_options = nullptr;
static DLSSGSetOptionsResultCallback observe_dlssg_set_options_result = nullptr;
struct __declspec(uuid("35ccb8d2-2f5b-4ae4-9640-ba4750db4e4b")) DLSSGCallbackSharedData {
  cross_addon::CallbackRegistry<DLSSGSetOptionsResultCallback> result_callbacks;
};
static cross_addon::Shared<DLSSGCallbackSharedData> dlssg_callback_shared;
using MarkerObserverCallback = void (*)(sl::PCLMarker, const sl::FrameToken&, sl::Result);
struct __declspec(uuid("4dc5fa1f-f938-4fd3-8a1d-6e1d08f86c21")) MarkerCallbackSharedData {
  cross_addon::CallbackRegistry<MarkerObserverCallback> callbacks;
};
static cross_addon::Shared<MarkerCallbackSharedData> marker_callback_shared;
enum class ResourceTagAction : std::uint8_t {
  KEEP,
  DROP,
  REPLACE,
};
struct ResourceTagResource {
  reshade::api::resource resource = {};
  reshade::api::resource_desc desc;
  reshade::api::resource_usage state = reshade::api::resource_usage::undefined;
  const sl::Resource* streamline_resource = nullptr;
};
struct ResourceTagInfo {
  sl::BufferType type = {};
  sl::ResourceLifecycle lifecycle = {};
  sl::Extent extent = {};
  ResourceTagResource tagged_resource = {};
  const sl::ResourceTag* streamline_tag = nullptr;
  uint32_t frame_index = UINT32_MAX;
  uint64_t batch_sequence = 0u;
  uint32_t batch_tag_index = UINT32_MAX;
  uint32_t batch_tag_count = 0u;
};
struct ResourceTagReplacement {
  reshade::api::resource resource = {};
  reshade::api::resource_desc desc;
  reshade::api::resource_usage state = reshade::api::resource_usage::undefined;
  sl::Resource streamline_resource;
  std::optional<sl::BufferType> type;
};
using ResourceTagOverrideCallback = ResourceTagAction (*)(const sl::ViewportHandle& viewport,
                                                          const ResourceTagInfo& tag,
                                                          reshade::api::command_list* cmd_list,
                                                          ResourceTagReplacement* replacement);
static ResourceTagOverrideCallback override_tag = nullptr;
struct __declspec(uuid("a7e3d4c1-2b89-4f56-9a14-6c8f3e2d5b71")) ResourceTagOverrideCallbackSharedData {
  cross_addon::CallbackRegistry<ResourceTagOverrideCallback> callbacks;
};
static cross_addon::Shared<ResourceTagOverrideCallbackSharedData> resource_tag_override_callback_shared;
// Invoked once per tagging call, before resource overrides or observers. A
// replacement with a null resource explicitly releases the retained SDK tag.
static std::atomic<resource_tag_replacement::DispatchCallback> dispatch_tag_replacements = nullptr;
using ResourceTagBatchObserverCallback = void (*)(const sl::ViewportHandle& viewport, uint32_t frame_index,
                                                  uint64_t batch_sequence, reshade::api::command_list* cmd_list);
static ResourceTagBatchObserverCallback observe_resource_tag_batch = nullptr;
using ResourceTagsObserverCallback = void (*)(reshade::api::device* device, const sl::ViewportHandle& viewport,
                                              uint32_t frame_index, const sl::ResourceTag* tags, uint32_t count);
using ConstantsObserverCallback = void (*)(const sl::Constants& values, const sl::FrameToken& frame,
                                           const sl::ViewportHandle& viewport, sl::Result result);
using FeatureEvaluationPrepareCallback = void (*)(sl::Feature feature, const sl::FrameToken& frame,
                                                  const sl::BaseStructure** inputs, uint32_t num_inputs,
                                                  sl::CommandBuffer* application_command_buffer,
                                                  sl::CommandBuffer* evaluation_command_buffer);
using FeatureEvaluationObserverCallback = void (*)(sl::Feature feature, const sl::FrameToken& frame,
                                                   const sl::BaseStructure** inputs, uint32_t num_inputs,
                                                   sl::CommandBuffer* application_command_buffer,
                                                   sl::CommandBuffer* evaluation_command_buffer, sl::Result result);
using FeatureEvaluatedCallback = void (*)(sl::Feature feature, uint32_t frame_index, sl::Result result);
struct __declspec(uuid("18d1b68d-a6a8-4fbc-86f7-80c0cc1aa857")) EvaluationCallbackSharedData {
  cross_addon::CallbackRegistry<FeatureEvaluatedCallback> evaluated_callbacks;
  cross_addon::CallbackRegistry<ResourceTagsObserverCallback> resource_tags_callbacks;
  cross_addon::CallbackRegistry<ConstantsObserverCallback> constants_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluationPrepareCallback> prepare_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluationObserverCallback> observer_callbacks;
};
static cross_addon::Shared<EvaluationCallbackSharedData> evaluation_callback_shared;

// Observe the application batch at entry, including empty/null submissions,
// before overrides. The command buffer is borrowed only for this callback.
using TagSubmissionCallback = void (*)(const sl::ViewportHandle&, uint32_t,
                                       const sl::ResourceTag*, uint32_t, sl::CommandBuffer*);
struct __declspec(uuid("32f6202d-7f3f-4566-8a1e-6194abd9b8e3")) TagSubmissionSharedData {
  cross_addon::CallbackRegistry<TagSubmissionCallback> callbacks;
};
static cross_addon::Shared<TagSubmissionSharedData> tag_submission_shared;

struct __declspec(uuid("41880144-82ea-4f81-970c-650971392de3")) CallbackDemandSharedData {
  cross_addon::vector<void (*)()> callbacks;
};
static cross_addon::Shared<CallbackDemandSharedData> callback_demand_shared;
struct __declspec(uuid("d2f59b2f-1d21-4e81-bce0-e76fd5881425")) FeatureFunctionSharedData {
  std::recursive_mutex mutex;
  HMODULE interposer = nullptr;
  std::array<void*, 4> addresses = {};
  sl::Result (*invoke_options)(const sl::ViewportHandle&, const sl::DLSSGOptions&) = nullptr;
  bool (*evaluation_active)() = nullptr;
};
static cross_addon::Shared<FeatureFunctionSharedData> feature_function_shared;
using DLSSGGetStateResultCallback = void (*)(const sl::ViewportHandle&, const sl::DLSSGState&,
                                             const sl::DLSSGOptions*, sl::Result);
struct __declspec(uuid("4ea1185e-86c8-4121-9648-9d849fd01973")) DLSSGStateCallbackSharedData {
  cross_addon::CallbackRegistry<DLSSGGetStateResultCallback> callbacks;
};
static cross_addon::Shared<DLSSGStateCallbackSharedData> dlssg_state_callback_shared;

static void NotifyCallbackDemandChanged() {
  if (callback_demand_shared.data == nullptr) return;
  for (const auto callback : callback_demand_shared.data->callbacks) callback();
}

struct __declspec(uuid("001e85cc-bf67-46d5-bff3-20418d7248c0")) CommandListSharedData {
  std::atomic<sl::RenderAPI> render_api = sl::RenderAPI::eCount;
  cross_addon::parallel_flat_hash_map<uint64_t, reshade::api::command_list*, std::shared_mutex> native_lists;
};
static cross_addon::Shared<CommandListSharedData> command_list_shared;

static bool callback_registry_attached = false;

static decltype(&slEvaluateFeature) Real_slEvaluateFeature = nullptr;
static FeatureEvaluationPrepareCallback prepare_feature_evaluation = nullptr;
static thread_local bool feature_evaluation_active = false;

struct ScopedFeatureEvaluation {
  bool previous = feature_evaluation_active;

  ScopedFeatureEvaluation() { feature_evaluation_active = true; }
  ~ScopedFeatureEvaluation() { feature_evaluation_active = previous; }

  ScopedFeatureEvaluation(const ScopedFeatureEvaluation&) = delete;
  ScopedFeatureEvaluation& operator=(const ScopedFeatureEvaluation&) = delete;
};

static bool IsFeatureEvaluationActiveOnCurrentThread() {
  if (feature_function_shared.data != nullptr
      && feature_function_shared.data->evaluation_active != nullptr
      && feature_function_shared.data->evaluation_active != &IsFeatureEvaluationActiveOnCurrentThread) {
    return feature_function_shared.data->evaluation_active();
  }
  return feature_evaluation_active;
}

static ResourceTagsObserverCallback observe_resource_tags = nullptr;
static ConstantsObserverCallback observe_constants = nullptr;
static decltype(&slSetConstants) Real_slSetConstants = nullptr;

using DropSubmittedTagTypeCallback = bool (*)(sl::BufferType);
static DropSubmittedTagTypeCallback drop_submitted_tag_type = nullptr;

struct CallbackSlots {
  DropSubmittedTagTypeCallback* drop_type = &drop_submitted_tag_type;
  DLSSGSetOptionsOverrideCallback* options = &override_dlssg_set_options;
  DLSSGSetOptionsResultCallback* options_result = &observe_dlssg_set_options_result;
  ResourceTagOverrideCallback* tag = &override_tag;
  ResourceTagBatchObserverCallback* batch = &observe_resource_tag_batch;
  FeatureEvaluationPrepareCallback* prepare = &prepare_feature_evaluation;
  ResourceTagsObserverCallback* tags = &observe_resource_tags;
  ConstantsObserverCallback* constants = &observe_constants;
};
struct __declspec(uuid("9d41b7e2-5c83-4a19-b6f0-3e72c8a41d65")) CallbackSlotSharedData {
  cross_addon::vector<CallbackSlots*> modules;
};
static CallbackSlots callback_slots;
static cross_addon::Shared<CallbackSlotSharedData> callback_slot_shared;

static void AttachCallbackRegistryModules() {
  callback_registry_attached = true;
  callback_slot_shared.RegisterModule();
  callback_slot_shared.data->modules.push_back(&callback_slots);
  command_list_shared.RegisterModule();
  feature_function_shared.RegisterModule();
  tag_submission_shared.RegisterModule();
  marker_callback_shared.RegisterModule();
  dlssg_callback_shared.RegisterModule();
  dlssg_state_callback_shared.RegisterModule();
  resource_tag_override_callback_shared.RegisterModule();
  evaluation_callback_shared.RegisterModule();
  observed_streamline_version_shared.RegisterModule();
}

static void DetachCallbackRegistryModules() {
  callback_registry_attached = false;
  std::erase(callback_slot_shared.data->modules, &callback_slots);
  callback_slot_shared.UnregisterModule();
  command_list_shared.UnregisterModule();
  feature_function_shared.UnregisterModule();
  tag_submission_shared.data->callbacks.WithdrawModule();
  tag_submission_shared.UnregisterModule();
  marker_callback_shared.data->callbacks.WithdrawModule();
  marker_callback_shared.UnregisterModule();
  evaluation_callback_shared.data->evaluated_callbacks.WithdrawModule();
  evaluation_callback_shared.data->resource_tags_callbacks.WithdrawModule();
  evaluation_callback_shared.data->constants_callbacks.WithdrawModule();
  evaluation_callback_shared.data->prepare_callbacks.WithdrawModule();
  evaluation_callback_shared.data->observer_callbacks.WithdrawModule();
  evaluation_callback_shared.UnregisterModule();
  resource_tag_override_callback_shared.data->callbacks.WithdrawModule();
  resource_tag_override_callback_shared.UnregisterModule();
  dlssg_callback_shared.data->result_callbacks.WithdrawModule();
  dlssg_callback_shared.UnregisterModule();
  dlssg_state_callback_shared.data->callbacks.WithdrawModule();
  dlssg_state_callback_shared.UnregisterModule();
  observed_streamline_version_shared.UnregisterModule();
}

template <typename Callback>
static auto GetSlotCallbacks(Callback* CallbackSlots::* member) {
  static CallbackSlots* local[] = {&callback_slots};
  return (callback_slot_shared.data == nullptr ? std::span<CallbackSlots*>(local)
                                               : std::span<CallbackSlots*>(callback_slot_shared.data->modules))
         | std::views::transform([member](const CallbackSlots* module) { return *(module->*member); })
         | std::views::filter([](Callback callback) { return callback != nullptr; });
}

template <typename Callback>
static void RegisterCallback(cross_addon::CallbackRegistry<Callback>* callbacks, Callback callback) {
  if (callbacks->Register(callback)) NotifyCallbackDemandChanged();
}

template <typename Callback>
static void UnregisterCallback(cross_addon::CallbackRegistry<Callback>* callbacks, Callback callback) {
  if (callbacks->Unregister(callback)) NotifyCallbackDemandChanged();
}

static void RegisterOnDLSSGSetOptionsResultCallback(DLSSGSetOptionsResultCallback callback) {
  if (!callback_registry_attached) return;
  assert(dlssg_callback_shared.data != nullptr);
  if (dlssg_callback_shared.data == nullptr) return;
  RegisterCallback(&dlssg_callback_shared.data->result_callbacks, callback);
}
static void RegisterOnDLSSGGetStateResultCallback(DLSSGGetStateResultCallback callback) {
  if (!callback_registry_attached) return;
  if (dlssg_state_callback_shared.data == nullptr) return;
  RegisterCallback(&dlssg_state_callback_shared.data->callbacks, callback);
}
static void UnregisterOnDLSSGGetStateResultCallback(DLSSGGetStateResultCallback callback) {
  if (dlssg_state_callback_shared.data == nullptr) return;
  UnregisterCallback(&dlssg_state_callback_shared.data->callbacks, callback);
}
static void UnregisterOnDLSSGSetOptionsResultCallback(DLSSGSetOptionsResultCallback callback) {
  assert(dlssg_callback_shared.data != nullptr);
  if (dlssg_callback_shared.data == nullptr) return;
  UnregisterCallback(&dlssg_callback_shared.data->result_callbacks, callback);
}
static void RegisterOnResourceTagOverrideCallback(ResourceTagOverrideCallback callback) {
  if (!callback_registry_attached) return;
  assert(resource_tag_override_callback_shared.data != nullptr);
  if (resource_tag_override_callback_shared.data == nullptr) return;
  RegisterCallback(&resource_tag_override_callback_shared.data->callbacks, callback);
}
static void UnregisterOnResourceTagOverrideCallback(ResourceTagOverrideCallback callback) {
  assert(resource_tag_override_callback_shared.data != nullptr);
  if (resource_tag_override_callback_shared.data == nullptr) return;
  UnregisterCallback(&resource_tag_override_callback_shared.data->callbacks, callback);
}
static void RegisterOnResourceTagsCallback(ResourceTagsObserverCallback callback) {
  if (!callback_registry_attached) return;
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  RegisterCallback(&evaluation_callback_shared.data->resource_tags_callbacks, callback);
}
static void UnregisterOnResourceTagsCallback(ResourceTagsObserverCallback callback) {
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  UnregisterCallback(&evaluation_callback_shared.data->resource_tags_callbacks, callback);
}
static void RegisterOnConstantsCallback(ConstantsObserverCallback callback) {
  if (!callback_registry_attached) return;
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  RegisterCallback(&evaluation_callback_shared.data->constants_callbacks, callback);
}
static void RegisterOnMarkerCallback(MarkerObserverCallback callback) {
  if (!callback_registry_attached) return;
  if (marker_callback_shared.data != nullptr) {
    RegisterCallback(&marker_callback_shared.data->callbacks, callback);
  }
}
static void UnregisterOnMarkerCallback(MarkerObserverCallback callback) {
  if (marker_callback_shared.data != nullptr) {
    UnregisterCallback(&marker_callback_shared.data->callbacks, callback);
  }
}
static void UnregisterOnConstantsCallback(ConstantsObserverCallback callback) {
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  UnregisterCallback(&evaluation_callback_shared.data->constants_callbacks, callback);
}
static void RegisterOnFeatureEvaluateCallback(FeatureEvaluationPrepareCallback callback) {
  if (!callback_registry_attached) return;
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  RegisterCallback(&evaluation_callback_shared.data->prepare_callbacks, callback);
}
static void UnregisterOnFeatureEvaluateCallback(FeatureEvaluationPrepareCallback callback) {
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  UnregisterCallback(&evaluation_callback_shared.data->prepare_callbacks, callback);
}
static void RegisterOnFeatureEvaluatedCallback(FeatureEvaluationObserverCallback callback) {
  if (!callback_registry_attached) return;
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  RegisterCallback(&evaluation_callback_shared.data->observer_callbacks, callback);
}

static void RegisterOnFeatureEvaluatedCallback(FeatureEvaluatedCallback callback) {
  if (!callback_registry_attached) return;
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  RegisterCallback(&evaluation_callback_shared.data->evaluated_callbacks, callback);
}

static void UnregisterOnFeatureEvaluatedCallback(FeatureEvaluatedCallback callback) {
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  UnregisterCallback(&evaluation_callback_shared.data->evaluated_callbacks, callback);
}
static void UnregisterOnFeatureEvaluatedCallback(FeatureEvaluationObserverCallback callback) {
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data == nullptr) return;
  UnregisterCallback(&evaluation_callback_shared.data->observer_callbacks, callback);
}

static void RegisterOnTagSubmissionCallback(TagSubmissionCallback callback) {
  if (!callback_registry_attached) return;
  if (tag_submission_shared.data == nullptr) return;
  RegisterCallback(&tag_submission_shared.data->callbacks, callback);
}

static void UnregisterOnTagSubmissionCallback(TagSubmissionCallback callback) {
  if (tag_submission_shared.data == nullptr) return;
  UnregisterCallback(&tag_submission_shared.data->callbacks, callback);
}

static std::atomic_uint64_t resource_tag_batch_sequence = 0u;


SL_API sl::Result Hooked_slInit(const sl::Preferences& pref, uint64_t sdkVersion = sl::kSDKVersion) {
#ifdef DEBUG_LEVEL_0
  std::stringstream s;
  s << "utils::streamline_v2::slInit(pref = {";
  s << " showConsole: " << std::boolalpha << pref.showConsole;
  s << ", logLevel: " << static_cast<uint32_t>(pref.logLevel);
  if (pref.pathsToPlugins != nullptr && pref.numPathsToPlugins > 0)
    for (auto i = 0u; i < pref.numPathsToPlugins; ++i) {
      auto item = pref.pathsToPlugins[i];
      s << ", pathToPlugin[" << i << "]: ";
      if (item == nullptr) {
        s << "nullptr";
        break;
      } else {
        auto path = std::filesystem::path(item);
        s << path.string();
      }
    }
  s << ", pathToLogsAndData: "
    << (pref.pathToLogsAndData != nullptr ? std::filesystem::path(pref.pathToLogsAndData).string() : "");
  s << ", flags:";
  bool has_flag = false;
  if (pref.flags & sl::PreferenceFlags::eDisableCLStateTracking) {
    s << " eDisableCLStateTracking";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eDisableDebugText) {
    s << " eDisableDebugText";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eUseManualHooking) {
    s << " eUseManualHooking";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eAllowOTA) {
    s << " eAllowOTA";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eBypassOSVersionCheck) {
    s << " eBypassOSVersionCheck";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eUseDXGIFactoryProxy) {
    s << " eUseDXGIFactoryProxy";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eLoadDownloadedPlugins) {
    s << " eLoadDownloadedPlugins";
    has_flag = true;
  }
  if (pref.flags & sl::PreferenceFlags::eUseFrameBasedResourceTagging) {
    s << " eUseFrameBasedResourceTagging";
    has_flag = true;
  }
  if (!has_flag) {
    s << " None";
  }

  if (pref.numFeaturesToLoad > 0) {
    s << ", featuresToLoad: ";
    for (auto i = 0u; i < pref.numFeaturesToLoad; ++i) {
      switch (pref.featuresToLoad[i]) {
        case 0:    s << "DLSS"; break;
        case 1:    s << "NRD_INVALID"; break;
        case 2:    s << "NIS"; break;
        case 3:    s << "Reflex"; break;
        case 4:    s << "PCL"; break;
        case 5:    s << "DeepDVC"; break;
        case 6:    s << "Latewarp"; break;
        case 1000: s << "DLSS_G"; break;
        case 1001: s << "DLSS_RR"; break;
        case 1002: s << "NvPerf"; break;
        case 1003: s << "DirectSR"; break;
        case 9999: s << "ImGUI"; break;
        default:   s << std::format("Unknown ({})", static_cast<uint32_t>(pref.featuresToLoad[i])); break;
      }

      if (i < pref.numFeaturesToLoad - 1) {
        s << ", ";
      }
    }
  }

  s << ", applicationId: " << pref.applicationId;
  s << ", engine: " << static_cast<uint32_t>(pref.engine);
  // s << ", engineVersion: " << (pref.engineVersion != nullptr ? pref.engineVersion : "nullptr");
  // s << ", projectId: " << (pref.projectId != nullptr ? pref.projectId : "nullptr");
  s << ", renderAPI: " << static_cast<uint32_t>(pref.renderAPI);
  s << " })";
  log::d(s.str());
#endif

  renodx::utils::dlss::streamline::SetStreamlineSDKVersion(sdkVersion);

#if defined(DEBUG_LEVEL_3) && !defined(NDEBUG)
  auto pref_copy = pref;
  pref_copy.showConsole = true;
  pref_copy.logLevel = sl::LogLevel::eVerbose;
  pref_copy.pathToLogsAndData = L"./";
  const auto ret = Real_slInit(pref_copy, sdkVersion);
#else
  const auto ret = Real_slInit(pref, sdkVersion);
#endif
  if (ret == sl::Result::eOk) {
    if (command_list_shared.data != nullptr) {
      command_list_shared.data->render_api.store(pref.renderAPI, std::memory_order_release);
    }
    if (Real_slGetFeatureVersion != nullptr) {
      sl::FeatureVersion version{};
      sl::Feature queried_feature = sl::kFeatureDLSS_G;
      auto version_result = Real_slGetFeatureVersion(queried_feature, version);
      if (version_result != sl::Result::eOk || !version.versionSL) {
        queried_feature = sl::kFeatureCommon;
        version = {};
        version_result = Real_slGetFeatureVersion(queried_feature, version);
      }
      if (version_result == sl::Result::eOk && version.versionSL) {
        renodx::utils::dlss::streamline::SetStreamlineFeatureVersion(version.versionSL);
        log::i(std::format(
                   "utils::streamline_v2::Hooked_slInit(feature={}, sl={}.{}.{}, ngx={}.{}.{})",
                   (queried_feature == sl::kFeatureDLSS_G ? "DLSS_G" : "Common"),
                   version.versionSL.major, version.versionSL.minor, version.versionSL.build,
                   version.versionNGX.major, version.versionNGX.minor, version.versionNGX.build)
                   .c_str());
      } else {
        log::w(std::format(
                   "utils::streamline_v2::Hooked_slInit(feature version failed result={})",
                   static_cast<uint32_t>(version_result))
                   .c_str());
      }
    }
  }

  return ret;
}

SL_API sl::Result Hooked_slGetFeatureVersion(sl::Feature feature, sl::FeatureVersion& version) {
  const auto ret = Real_slGetFeatureVersion(feature, version);
  if (ret == sl::Result::eOk && (feature == sl::kFeatureDLSS_G || feature == sl::kFeatureCommon)) {
    renodx::utils::dlss::streamline::SetStreamlineFeatureVersion(version.versionSL);
  }
  return ret;
}

static constexpr GUID SKID_SWAP_CHAIN_COLOR_SPACE = {
    0x18b57e4, 0x1493, 0x4953, {0xad, 0xf2, 0xde, 0x6d, 0x99, 0xcc, 0x5, 0xe5}};
static constexpr GUID STREAMLINE_RETRIEVE_BASE_INTERFACE = {
    0xadec44e2, 0x61f0, 0x45c3, {0xad, 0x9f, 0x1b, 0x37, 0x37, 0x92, 0x84, 0xff}};

static bool SyncSwapChainColorSpace(reshade::api::swapchain* swapchain, reshade::api::color_space color_space) {
  DXGI_COLOR_SPACE_TYPE dx_color_space = DXGI_COLOR_SPACE_CUSTOM;
  switch (color_space) {
    case reshade::api::color_space::srgb_nonlinear:       dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P709; break;
    case reshade::api::color_space::extended_srgb_linear: dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G10_NONE_P709; break;
    case reshade::api::color_space::hdr10_st2084:         dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020; break;
    case reshade::api::color_space::hdr10_hlg:            dx_color_space = DXGI_COLOR_SPACE_RGB_FULL_G22_NONE_P2020; break;
    default:                                              dx_color_space = DXGI_COLOR_SPACE_CUSTOM; break;
  }
  if (dx_color_space == DXGI_COLOR_SPACE_CUSTOM || swapchain == nullptr) return false;

  auto* native_swapchain = reinterpret_cast<IUnknown*>(swapchain->get_native());
  if (native_swapchain == nullptr) return false;

  const auto get_streamline_base = [](IUnknown* proxy) -> IUnknown* {
    if (proxy == nullptr) return nullptr;
    IUnknown* native_base = nullptr;
    if (SUCCEEDED(proxy->QueryInterface(STREAMLINE_RETRIEVE_BASE_INTERFACE, reinterpret_cast<void**>(&native_base)))) {
      return native_base;
    }
    return nullptr;
  };

  const auto apply_dxgi_color_space = [dx_color_space](IUnknown* target) -> bool {
    if (target == nullptr) return false;
    IDXGISwapChain3* swapchain3 = nullptr;
    if (FAILED(target->QueryInterface(IID_PPV_ARGS(&swapchain3)))) return false;
    const HRESULT result = swapchain3->SetColorSpace1(dx_color_space);
    if (SUCCEEDED(result)) {
      swapchain3->SetPrivateData(SKID_SWAP_CHAIN_COLOR_SPACE, sizeof(DXGI_COLOR_SPACE_TYPE), &dx_color_space);
    }
    swapchain3->Release();
    return SUCCEEDED(result);
  };

  bool synced = apply_dxgi_color_space(native_swapchain);

  if (auto* streamline_base = get_streamline_base(native_swapchain); streamline_base != nullptr) {
    synced |= apply_dxgi_color_space(streamline_base);
    streamline_base->Release();
  }

  renodx::utils::directx::ReShadeRetrieveBaseInterface* reshade_base = nullptr;
  if (SUCCEEDED(native_swapchain->QueryInterface(&reshade_base)) && reshade_base != nullptr) {
    auto* reshade_native = reinterpret_cast<IUnknown*>(reshade_base);
    synced |= apply_dxgi_color_space(reshade_native);

    if (auto* streamline_base = get_streamline_base(reshade_native); streamline_base != nullptr) {
      synced |= apply_dxgi_color_space(streamline_base);
      streamline_base->Release();
    }

    reshade_base->Release();
  }

  return synced;
}

struct __declspec(uuid("7278d9cc-220b-4b89-bb85-e9cc4bd22b88")) ReShadeCommandListPrivateData {};

static void OnInitCommandList(reshade::api::command_list* cmd_list) {
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d12) return;
  if (const auto native = cmd_list->get_native(); native != 0u) {
    command_list_shared.data->native_lists.insert_or_assign(native, cmd_list);
    reinterpret_cast<ID3D12GraphicsCommandList*>(native)->SetPrivateData(
        __uuidof(ReShadeCommandListPrivateData), sizeof(native), &native);
  }
}

static void OnDestroyCommandList(reshade::api::command_list* cmd_list) {
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d12) return;
  const auto native = cmd_list->get_native();
  if (command_list_shared.data->native_lists.erase_if(native, [cmd_list](const auto& entry) {
        return entry.second == cmd_list;
      })) {
    reinterpret_cast<ID3D12GraphicsCommandList*>(native)->SetPrivateData(__uuidof(ReShadeCommandListPrivateData), 0u, nullptr);
  }
}

static sl::Result Hooked_slEvaluateFeature(sl::Feature feature, const sl::FrameToken& frame,
                                           const sl::BaseStructure** inputs, uint32_t numInputs,
                                           sl::CommandBuffer* cmdBuffer) {
  assert(evaluation_callback_shared.data != nullptr);
  auto* const callback_data = evaluation_callback_shared.data;
  const auto evaluate = [&]() {
    const ScopedFeatureEvaluation evaluation_scope;
    const sl::Result result = Real_slEvaluateFeature(feature, frame, inputs, numInputs, cmdBuffer);
    if (callback_data != nullptr) {
      for (const auto callback : callback_data->evaluated_callbacks.Callbacks()) {
        callback(feature, static_cast<uint32_t>(frame), result);
      }
    }
    return result;
  };
  if (dispatch_evaluation_before == nullptr && dispatch_evaluation_after == nullptr
      && GetSlotCallbacks(&CallbackSlots::prepare).empty()
      && (callback_data == nullptr
          || (callback_data->prepare_callbacks.empty() && callback_data->observer_callbacks.empty()))) {
    return evaluate();
  }
  for (const auto callback : GetSlotCallbacks(&CallbackSlots::prepare)) {
    callback(feature, frame, inputs, numInputs, cmdBuffer, cmdBuffer);
  }
  if (callback_data != nullptr) {
    for (const auto callback : callback_data->prepare_callbacks.Callbacks()) {
      callback(feature, frame, inputs, numInputs, cmdBuffer, cmdBuffer);
    }
  }
  const evaluation::Event event = {
      .feature = static_cast<uint32_t>(feature),
      .frame_index = static_cast<uint32_t>(frame),
      .input_count = numInputs,
      .application_command_buffer = cmdBuffer,
      .evaluation_command_buffer = cmdBuffer,
  };
  if (dispatch_evaluation_before != nullptr) dispatch_evaluation_before(event);
  const auto complete = [&](sl::Result result, std::exception_ptr failure) {
    if (callback_data != nullptr) {
      for (const auto callback : callback_data->observer_callbacks.Callbacks()) {
        try {
          callback(feature, frame, inputs, numInputs, cmdBuffer, cmdBuffer, result);
        } catch (...) {
          if (failure == nullptr) failure = std::current_exception();
        }
      }
    }
    if (dispatch_evaluation_after != nullptr) {
      try {
        dispatch_evaluation_after(event, static_cast<uint32_t>(result));
      } catch (...) {
        if (failure == nullptr) failure = std::current_exception();
      }
    }
    if (failure != nullptr) {
      std::rethrow_exception(failure);
    }
  };
  sl::Result result;
  try {
    result = evaluate();
  } catch (...) {
    complete(sl::Result::eErrorInvalidState, std::current_exception());
    throw;
  }
  complete(result, nullptr);
  return result;
}

SL_API sl::Result Hooked_slSetConstants(const sl::Constants& values, const sl::FrameToken& frame,
                                        const sl::ViewportHandle& viewport) {
  const auto result = Real_slSetConstants(values, frame, viewport);
  for (const auto callback : GetSlotCallbacks(&CallbackSlots::constants)) callback(values, frame, viewport, result);
  assert(evaluation_callback_shared.data != nullptr);
  if (evaluation_callback_shared.data != nullptr) {
    for (const auto callback : evaluation_callback_shared.data->constants_callbacks.Callbacks()) {
      callback(values, frame, viewport, result);
    }
  }
  if (dispatch_constants != nullptr) {
    dispatch_constants({.frame_index = static_cast<uint32_t>(frame),
                        .viewport = static_cast<uint32_t>(viewport),
                        .jitter_x = values.jitterOffset.x,
                        .jitter_y = values.jitterOffset.y,
                        .motion_vector_scale_x = values.mvecScale.x,
                        .motion_vector_scale_y = values.mvecScale.y,
                        .camera_near = values.cameraNear,
                        .camera_far = values.cameraFar,
                        .succeeded = result == sl::Result::eOk});
  }
  return result;
}

// slDLSSGSetOptions
extern "C" decltype(&slDLSSGSetOptions) Real_slDLSSGSetOptions = nullptr;
static sl::Result InvokeDLSSGSetOptions(const sl::ViewportHandle& viewport, const sl::DLSSGOptions& options) {
  if (feature_function_shared.data != nullptr
      && feature_function_shared.data->invoke_options != nullptr
      && feature_function_shared.data->invoke_options != &InvokeDLSSGSetOptions) {
    return feature_function_shared.data->invoke_options(viewport, options);
  }
  if (Real_slDLSSGSetOptions == nullptr) {
    if (Real_slGetFeatureFunction == nullptr) return sl::Result::eErrorFeatureMissing;
    void* function = nullptr;
    const auto result = Real_slGetFeatureFunction(sl::kFeatureDLSS_G, "slDLSSGSetOptions", function);
    if (result != sl::Result::eOk) return result;
    if (function == nullptr) return sl::Result::eErrorFeatureMissing;
    Real_slDLSSGSetOptions = reinterpret_cast<decltype(&slDLSSGSetOptions)>(function);
  }
  return Real_slDLSSGSetOptions(viewport, options);
}

extern "C" sl::Result Hooked_slDLSSGSetOptions(const sl::ViewportHandle& viewport, const sl::DLSSGOptions& options) {
  sl::DLSSGOptions applied_options = options;
  for (const auto callback : GetSlotCallbacks(&CallbackSlots::options)) {
    callback(viewport, applied_options);
  }
  const auto result = InvokeDLSSGSetOptions(viewport, applied_options);
  for (const auto callback : GetSlotCallbacks(&CallbackSlots::options_result)) {
    callback(viewport, options, applied_options, result);
  }
  assert(dlssg_callback_shared.data != nullptr);
  if (dlssg_callback_shared.data != nullptr) {
    for (const auto callback : dlssg_callback_shared.data->result_callbacks.Callbacks()) {
      callback(viewport, options, applied_options, result);
    }
  }
  return result;
}

static PFun_slDLSSGGetState* Real_slDLSSGGetState = nullptr;
static sl::Result Hooked_slDLSSGGetState(const sl::ViewportHandle& viewport, sl::DLSSGState& state,
                                         const sl::DLSSGOptions* options) {
  const auto result = Real_slDLSSGGetState(viewport, state, options);
  if (dlssg_state_callback_shared.data != nullptr) {
    for (const auto callback : dlssg_state_callback_shared.data->callbacks.Callbacks()) {
      callback(viewport, state, options, result);
    }
  }
  return result;
}

static PFun_slPCLSetMarker* Real_slReflexSetMarker = nullptr;
static PFun_slPCLSetMarker* Real_slPCLSetMarker = nullptr;

template <PFun_slPCLSetMarker** Original>
static sl::Result Hooked_StreamlineSetMarker(sl::PCLMarker marker, const sl::FrameToken& frame) {
  const auto result = (*Original)(marker, frame);
  if (marker_callback_shared.data != nullptr) {
    for (const auto callback : marker_callback_shared.data->callbacks.Callbacks()) callback(marker, frame, result);
  }
  return result;
}

static bool UpdateFeatureFunctionHooks(bool install) {
  if (feature_function_shared.data == nullptr) return true;
  const std::scoped_lock lock(feature_function_shared.data->mutex);
  static const std::array hooks = {
      detour::Function(&Real_slReflexSetMarker, &Hooked_StreamlineSetMarker<&Real_slReflexSetMarker>),
      detour::Function(&Real_slPCLSetMarker, &Hooked_StreamlineSetMarker<&Real_slPCLSetMarker>),
      detour::Function(&Real_slDLSSGGetState, &Hooked_slDLSSGGetState),
      detour::Function(&Real_slDLSSGSetOptions, &Hooked_slDLSSGSetOptions),
  };
  static std::array<bool, 4> installed = {};
  auto& registry = *feature_function_shared.data;
  for (size_t index = 0; index < hooks.size(); ++index) {
    if (installed[index] == install) continue;
    if (install) {
      if (registry.addresses[index] == nullptr) continue;
      // Reflex and PCL can expose the same marker function.
      bool alias = false;
      for (size_t other = 0; other < hooks.size(); ++other) {
        alias |= installed[other] && registry.addresses[other] == registry.addresses[index];
      }
      if (alias) continue;
      *hooks[index].original = registry.addresses[index];
    }
    try {
      if (install) {
        detour::Install(std::array{hooks[index]});
      } else {
        detour::Uninstall(std::array{hooks[index]});
      }
    } catch (const std::exception& error) {
      log::e("utils::dlss::streamline feature function hook failed: ", error.what());
      return false;
    }
    installed[index] = install;
    if (!install) *hooks[index].original = nullptr;
  }
  return true;
}

SL_API sl::Result Hooked_slGetFeatureFunction(sl::Feature feature, const char* functionName, void*& function) {
  const auto ret = Real_slGetFeatureFunction(feature, functionName, function);
  if (ret != sl::Result::eOk) {
    return ret;
  }

  if (function == nullptr || feature_function_shared.data == nullptr) return ret;
  const std::scoped_lock lock(feature_function_shared.data->mutex);
  auto& addresses = feature_function_shared.data->addresses;
  switch (feature) {
    case sl::kFeatureReflex:
      if (std::strcmp(functionName, "slReflexSetMarker") == 0) {
        addresses[0] = function;
      }
      break;
    case sl::kFeaturePCL:
      if (std::strcmp(functionName, "slPCLSetMarker") == 0) {
        addresses[1] = function;
      }
      break;
    case sl::kFeatureDLSS_G:
      if (std::strcmp(functionName, "slDLSSGGetState") == 0) {
        addresses[2] = function;
      }
      if (std::strcmp(functionName, "slDLSSGSetOptions") == 0) {
        addresses[3] = function;
      }
      break;
    default: break;
  }
  UpdateFeatureFunctionHooks(true);
  return ret;
}

static reshade::api::command_list* GetReShadeCommandList(sl::CommandBuffer* cmd_buffer) {
  if (cmd_buffer == nullptr || command_list_shared.data == nullptr) return nullptr;
  const auto& lists = command_list_shared.data->native_lists;
  const auto lookup = [&lists](uint64_t handle) {
    reshade::api::command_list* result = nullptr;
    lists.if_contains(handle, [&](const auto& entry) { result = entry.second; });
    return result;
  };
  if (auto* list = lookup(reinterpret_cast<uintptr_t>(cmd_buffer)); list != nullptr) return list;
  // The vendor's D3D12 application interface can forward private data to the
  // ReShade-observed list. Vulkan and unknown handles are not COM interfaces.
  if (command_list_shared.data->render_api.load(std::memory_order_acquire) != sl::RenderAPI::eD3D12) return nullptr;
  uint64_t handle = 0u;
  UINT size = sizeof(handle);
  auto* native = reinterpret_cast<ID3D12GraphicsCommandList*>(cmd_buffer);
  if (FAILED(native->GetPrivateData(__uuidof(ReShadeCommandListPrivateData), &size, &handle))
      || size != sizeof(handle)) return nullptr;
  return lookup(handle);
}

// Mirror the legacy signature without naming the deprecated API in a type expression.
static sl::Result (*Real_slSetTag)(const sl::ViewportHandle& viewport, const sl::ResourceTag* tags, uint32_t numTags,
                                   sl::CommandBuffer* cmdBuffer) = nullptr;

static reshade::api::resource_usage GetResourceTagState(uint32_t state) {
  if (state == UINT_MAX) {
    return reshade::api::resource_usage::undefined;
  }
  if (state == 0u) return reshade::api::resource_usage::general;
  return static_cast<reshade::api::resource_usage>(state);
}

static reshade::api::resource_desc GetResourceTagDesc(const sl::Resource& resource) {
  reshade::api::resource_desc tracked_desc = {};
  bool found_tracked_desc = false;
  if (resource.native != nullptr && renodx::utils::resource::shared.data != nullptr) {
    renodx::utils::resource::GetLiveResourceInfo(
        reshade::api::resource{reinterpret_cast<uintptr_t>(resource.native)},
        [&tracked_desc, &found_tracked_desc](const renodx::utils::resource::ResourceInfo& info) {
          tracked_desc = info.desc;
          found_tracked_desc = true;
        });
  }

  if (!found_tracked_desc && resource.width != 0u && resource.height != 0u) {
    tracked_desc = reshade::api::resource_desc(
        reshade::api::resource_type::texture_2d, resource.width, resource.height,
        resource.arrayLayers != 0u ? static_cast<uint16_t>(resource.arrayLayers) : 1u,
        resource.mipLevels != 0u ? static_cast<uint16_t>(resource.mipLevels) : 1u,
        static_cast<reshade::api::format>(resource.nativeFormat), 1u, reshade::api::memory_heap::unknown,
        static_cast<reshade::api::resource_usage>(resource.usage));
    return tracked_desc;
  }

  if (resource.width != 0u) tracked_desc.texture.width = resource.width;
  if (resource.height != 0u) tracked_desc.texture.height = resource.height;
  if (resource.nativeFormat != 0u) {
    tracked_desc.texture.format = static_cast<reshade::api::format>(resource.nativeFormat);
  }
  if (resource.mipLevels != 0u) {
    tracked_desc.texture.levels = static_cast<uint16_t>(resource.mipLevels);
  }
  if (resource.arrayLayers != 0u) {
    tracked_desc.texture.depth_or_layers = static_cast<uint16_t>(resource.arrayLayers);
  }
  if (resource.usage != 0u) {
    tracked_desc.usage = static_cast<reshade::api::resource_usage>(resource.usage);
  }
  return tracked_desc;
}

static sl::Result SubmitResourceTags(const sl::ViewportHandle& viewport, uint32_t frame_index,
                                     const sl::ResourceTag* tags, uint32_t numTags, sl::CommandBuffer* cmdBuffer,
                                     const char* name, const auto& forward) {
  if (tag_submission_shared.data != nullptr) {
    for (const auto callback : tag_submission_shared.data->callbacks.Callbacks()) {
      callback(viewport, frame_index, tags, numTags, cmdBuffer);
    }
  }
  // Type filters apply to top-level submissions, including tag clears. Resource
  // overrides below still apply only to live resources.
  std::vector<sl::ResourceTag> filtered_tags;
  auto filters = GetSlotCallbacks(&CallbackSlots::drop_type);
  if (tags != nullptr && !filters.empty()) {
    const auto drop = [&](const sl::ResourceTag& tag) {
      return std::ranges::any_of(filters, [&](const auto filter) { return filter(tag.type); });
    };
    const auto end = tags + numTags;
    const auto first = std::find_if(tags, end, drop);
    if (first != end) {
      filtered_tags.reserve(numTags - 1u);
      filtered_tags.insert(filtered_tags.end(), tags, first);
      std::remove_copy_if(first + 1, end, std::back_inserter(filtered_tags), drop);
      if (filtered_tags.empty()) return sl::Result::eOk;
      tags = filtered_tags.data();
      numTags = static_cast<uint32_t>(filtered_tags.size());
    }
  }
  std::vector<sl::ResourceTag> replacement_tags;
  std::vector<std::unique_ptr<sl::ResourceTag>> chained_tags;
  std::vector<std::unique_ptr<sl::PrecisionInfo>> precision_infos;
  if (tags != nullptr || numTags == 0u) {
    cross_addon::vector<resource_tag_replacement::Replacement> replacements;
    if (const auto dispatch = dispatch_tag_replacements.load(std::memory_order_acquire); dispatch != nullptr) {
      std::vector<resource_tag_replacement::Tag> submitted_tags;
      if (tags != nullptr) {
        submitted_tags.reserve(numTags);
        for (uint32_t index = 0u; index < numTags; ++index) {
          const auto& tag = tags[index];
          submitted_tags.push_back({.type = tag.type,
                                    .native = tag.resource == nullptr ? nullptr : tag.resource->native,
                                    .extent = tag.extent,
                                    .lifecycle = tag.lifecycle,
                                    .has_lifecycle = true});
          for (auto* next = tag.next; next != nullptr; next = next->next) {
            if (next->structType != sl::ResourceTag::s_structType) continue;
            const auto* chained_tag = static_cast<const sl::ResourceTag*>(next);
            submitted_tags.push_back({.type = chained_tag->type,
                                      .native = chained_tag->resource == nullptr ? nullptr : chained_tag->resource->native,
                                      .extent = chained_tag->extent,
                                      .lifecycle = chained_tag->lifecycle,
                                      .has_lifecycle = true});
          }
        }
      }
      dispatch({.viewport = viewport,
                .frame_index = frame_index,
                .tags = submitted_tags.data(),
                .count = static_cast<uint32_t>(submitted_tags.size()),
                .command_buffer = cmdBuffer},
               &replacements);
    }
    if (!replacements.empty()) {
      if (numTags != 0u) replacement_tags.assign(tags, tags + numTags);
      for (auto& tag : replacement_tags) {
        auto** link = &tag.next;
        while (*link != nullptr) {
          if ((*link)->structType == sl::ResourceTag::s_structType) {
            chained_tags.push_back(std::make_unique<sl::ResourceTag>(*static_cast<sl::ResourceTag*>(*link)));
            *link = chained_tags.back().get();
          } else if ((*link)->structType == sl::PrecisionInfo::s_structType) {
            precision_infos.push_back(std::make_unique<sl::PrecisionInfo>(*static_cast<sl::PrecisionInfo*>(*link)));
            *link = precision_infos.back().get();
          } else {
            // Unknown extension sizes cannot be safely cloned from BaseStructure.
            // Preserve the caller's chain rather than slicing or mutating it.
            for (auto* tail = (*link)->next; tail != nullptr; tail = tail->next) {
              if (tail->structType != sl::ResourceTag::s_structType) continue;
              const auto type = static_cast<const sl::ResourceTag*>(tail)->type;
              if (std::erase_if(replacements, [type](const auto& replacement) { return replacement.type == type; }) != 0u) {
                log::w("Streamline: skipped replacement for tag ", type, " behind an unsupported extension.");
              }
            }
            break;
          }
          link = &(*link)->next;
        }
      }
      for (const auto& replacement : replacements) {
        bool present = false;
        for (auto& tag : replacement_tags) {
          if (tag.type == replacement.type) {
            tag.resource = replacement.resource;
            present = true;
          }
        }
        for (auto& tag : chained_tags) {
          if (tag->type == replacement.type) {
            tag->resource = replacement.resource;
            present = true;
          }
        }
        if (!present) {
          replacement_tags.emplace_back();
          replacement_tags.back().resource = replacement.resource;
          replacement_tags.back().type = replacement.type;
          replacement_tags.back().lifecycle = sl::ResourceLifecycle::eValidUntilPresent;
        }
      }
      tags = replacement_tags.data();
      numTags = static_cast<uint32_t>(replacement_tags.size());
    }
  }
  if (tags == nullptr || numTags == 0u) return forward(tags, numTags);
  const uint64_t batch_sequence = resource_tag_batch_sequence.fetch_add(1u, std::memory_order_relaxed) + 1u;
  reshade::api::command_list* reshade_command_list = GetReShadeCommandList(cmdBuffer);
#if defined(DEBUG_LEVEL_2)
  for (auto i = 0u; i < numTags; ++i) {
    const auto& tag = tags[i];
    // A null resource removes an existing Streamline tag. Preserve that operation;
    // suppressing the removal could leave a stale resource registered.
    if (tag.resource == nullptr || tag.resource->native == nullptr) continue;
    std::stringstream s;
    s << "utils::streamline_v2::" << name << "(";
    switch (tag.type) {
      case sl::kBufferTypeDepth: s << "Depth"; break;
      case sl::kBufferTypeMotionVectors: s << "Motion Vectors"; break;
      case sl::kBufferTypeHUDLessColor: s << "HUDLess Color"; break;
      case sl::kBufferTypeScalingInputColor: s << "Scaling Input Color"; break;
      case sl::kBufferTypeScalingOutputColor: s << "Scaling Output Color"; break;
      case sl::kBufferTypeNormals: s << "Normals"; break;
      case sl::kBufferTypeRoughness: s << "Roughness"; break;
      case sl::kBufferTypeAlbedo: s << "Albedo"; break;
      case sl::kBufferTypeSpecularAlbedo: s << "Specular Albedo"; break;
      case sl::kBufferTypeIndirectAlbedo: s << "Indirect Albedo"; break;
      case sl::kBufferTypeSpecularMotionVectors: s << "Specular Motion Vectors"; break;
      case sl::kBufferTypeDisocclusionMask: s << "Disocclusion Mask"; break;
      case sl::kBufferTypeEmissive: s << "Emissive"; break;
      case sl::kBufferTypeExposure: s << "Exposure"; break;
      case sl::kBufferTypeNormalRoughness: s << "Normal Roughness"; break;
      case sl::kBufferTypeDiffuseHitNoisy: s << "Diffuse Hit Noisy"; break;
      case sl::kBufferTypeDiffuseHitDenoised: s << "Diffuse Hit Denoised"; break;
      case sl::kBufferTypeSpecularHitNoisy: s << "Specular Hit Noisy"; break;
      case sl::kBufferTypeSpecularHitDenoised: s << "Specular Hit Denoised"; break;
      case sl::kBufferTypeShadowNoisy: s << "Shadow Noisy"; break;
      case sl::kBufferTypeShadowDenoised: s << "Shadow Denoised"; break;
      case sl::kBufferTypeAmbientOcclusionNoisy: s << "Ambient Occlusion Noisy"; break;
      case sl::kBufferTypeAmbientOcclusionDenoised: s << "Ambient Occlusion Denoised"; break;
      case sl::kBufferTypeUIColorAndAlpha: s << "UI Color And Alpha"; break;
      case sl::kBufferTypeShadowHint: s << "Shadow Hint"; break;
      case sl::kBufferTypeReflectionHint: s << "Reflection Hint"; break;
      case sl::kBufferTypeParticleHint: s << "Particle Hint"; break;
      case sl::kBufferTypeTransparencyHint: s << "Transparency Hint"; break;
      case sl::kBufferTypeAnimatedTextureHint: s << "Animated Texture Hint"; break;
      case sl::kBufferTypeBiasCurrentColorHint: s << "Bias Current Color Hint"; break;
      case sl::kBufferTypeRaytracingDistance: s << "Raytracing Distance"; break;
      case sl::kBufferTypeReflectionMotionVectors: s << "Reflection Motion Vectors"; break;
      case sl::kBufferTypePosition: s << "Position"; break;
      case sl::kBufferTypeInvalidDepthMotionHint: s << "Invalid Depth Motion Hint"; break;
      case sl::kBufferTypeAlpha: s << "Alpha"; break;
      case sl::kBufferTypeOpaqueColor: s << "Opaque Color"; break;
      case sl::kBufferTypeReactiveMaskHint: s << "Reactive Mask Hint"; break;
      case sl::kBufferTypeTransparencyAndCompositionMaskHint: s << "Transparency And Composition Mask Hint"; break;
      case sl::kBufferTypeReflectedAlbedo: s << "Reflected Albedo"; break;
      case sl::kBufferTypeColorBeforeParticles: s << "Color Before Particles"; break;
      case sl::kBufferTypeColorBeforeTransparency: s << "Color Before Transparency"; break;
      case sl::kBufferTypeColorBeforeFog: s << "Color Before Fog"; break;
      case sl::kBufferTypeSpecularHitDistance: s << "Specular Hit Distance"; break;
      case sl::kBufferTypeSpecularRayDirectionHitDistance: s << "Specular Ray Direction Hit Distance"; break;
      case sl::kBufferTypeSpecularRayDirection: s << "Specular Ray Direction"; break;
      case sl::kBufferTypeDiffuseHitDistance: s << "Diffuse Hit Distance"; break;
      case sl::kBufferTypeDiffuseRayDirectionHitDistance: s << "Diffuse Ray Direction Hit Distance"; break;
      case sl::kBufferTypeDiffuseRayDirection: s << "Diffuse Ray Direction"; break;
      case sl::kBufferTypeHiResDepth: s << "HiRes Depth"; break;
      case sl::kBufferTypeLinearDepth: s << "Linear Depth"; break;
      case sl::kBufferTypeBidirectionalDistortionField: s << "Bidirectional Distortion Field"; break;
      case sl::kBufferTypeTransparencyLayer: s << "Transparency Layer"; break;
      case sl::kBufferTypeTransparencyLayerOpacity: s << "Transparency Layer Opacity"; break;
      case sl::kBufferTypeBackbuffer: s << "Backbuffer"; break;
      case sl::kBufferTypeNoWarpMask: s << "No Warp Mask"; break;
      case sl::kBufferTypeColorAfterParticles: s << "Color After Particles"; break;
      case sl::kBufferTypeColorAfterTransparency: s << "Color After Transparency"; break;
      case sl::kBufferTypeColorAfterFog: s << "Color After Fog"; break;
      case sl::kBufferTypeScreenSpaceSubsurfaceScatteringGuide: s << "Screen Space Subsurface Scattering Guide"; break;
      case sl::kBufferTypeColorBeforeScreenSpaceSubsurfaceScattering:
   s << "Color Before Screen Space Subsurface Scattering";
        break;
      case sl::kBufferTypeColorAfterScreenSpaceSubsurfaceScattering:
   s << "Color After Screen Space Subsurface Scattering";
        break;
      case sl::kBufferTypeScreenSpaceRefractionGuide: s << "Screen Space Refraction Guide"; break;
      case sl::kBufferTypeColorBeforeScreenSpaceRefraction: s << "Color Before Screen Space Refraction"; break;
      case sl::kBufferTypeColorAfterScreenSpaceRefraction: s << "Color After Screen Space Refraction"; break;
      case sl::kBufferTypeDepthOfFieldGuide: s << "Depth Of Field Guide"; break;
      case sl::kBufferTypeColorBeforeDepthOfField: s << "Color Before Depth Of Field"; break;
      case sl::kBufferTypeColorAfterDepthOfField: s << "Color After Depth Of Field"; break;
      case sl::kBufferTypeScalingOutputAlpha: s << "Scaling Output Alpha"; break;
      default: s << std::format("Unknown ({})", static_cast<uint32_t>(tag.type)); break;
    }
    s << ": ";
    s << PRINT_PTR((uintptr_t)tag.resource->native);
    s << ", state: ";
    switch ((D3D12_RESOURCE_STATES)tag.resource->state) {
      case D3D12_RESOURCE_STATE_COMMON:                            s << "Common"; break;
      case D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER:        s << "Vertex And Constant Buffer"; break;
      case D3D12_RESOURCE_STATE_INDEX_BUFFER:                      s << "Index Buffer"; break;
      case D3D12_RESOURCE_STATE_RENDER_TARGET:                     s << "Render Target"; break;
      case D3D12_RESOURCE_STATE_UNORDERED_ACCESS:                  s << "Unordered Access"; break;
      case D3D12_RESOURCE_STATE_DEPTH_WRITE:                       s << "Depth Write"; break;
      case D3D12_RESOURCE_STATE_DEPTH_READ:                        s << "Depth Read"; break;
      case D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE:         s << "Non Pixel Shader Resource"; break;
      case D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE:             s << "Pixel Shader Resource"; break;
      case D3D12_RESOURCE_STATE_STREAM_OUT:                        s << "Stream Out"; break;
      case D3D12_RESOURCE_STATE_INDIRECT_ARGUMENT:                 s << "Indirect Argument"; break;
      case D3D12_RESOURCE_STATE_COPY_DEST:                         s << "Copy Destination"; break;
      case D3D12_RESOURCE_STATE_COPY_SOURCE:                       s << "Copy Source"; break;
      case D3D12_RESOURCE_STATE_RESOLVE_DEST:                      s << "Resolve Destination"; break;
      case D3D12_RESOURCE_STATE_RESOLVE_SOURCE:                    s << "Resolve Source"; break;
      case D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE: s << "Raytracing Acceleration Structure"; break;
      case D3D12_RESOURCE_STATE_SHADING_RATE_SOURCE:               s << "Shading Rate Source"; break;
      // case D3D12_RESOURCE_STATE_PREDICATION:                       s << "Predication"; break;
      case D3D12_RESOURCE_STATE_VIDEO_DECODE_READ:   s << "Video Decode Read"; break;
      case D3D12_RESOURCE_STATE_VIDEO_DECODE_WRITE:  s << "Video Decode Write"; break;
      case D3D12_RESOURCE_STATE_VIDEO_PROCESS_READ:  s << "Video Process Read"; break;
      case D3D12_RESOURCE_STATE_VIDEO_PROCESS_WRITE: s << "Video Process Write"; break;
      case D3D12_RESOURCE_STATE_VIDEO_ENCODE_READ:   s << "Video Encode Read"; break;
      case D3D12_RESOURCE_STATE_VIDEO_ENCODE_WRITE:  s << "Video Encode Write"; break;
      default:                                       s << std::format("Unknown ({})", (uint32_t)tag.resource->state); break;
    }

    reshade::api::format resource_format = reshade::api::format::unknown;
    uint32_t resource_width = 0u;
    uint32_t resource_height = 0u;
    uint64_t clone_handle = 0u;
    reshade::api::format clone_format = reshade::api::format::unknown;
    uint32_t clone_width = 0u;
    uint32_t clone_height = 0u;
    renodx::utils::resource::GetResourceInfo(
        reshade::api::resource{(uint64_t)tag.resource->native},
        [&resource_format, &resource_width, &resource_height, &clone_handle, &clone_format, &clone_width,
         &clone_height](const renodx::utils::resource::ResourceInfo& info) {
          resource_format = info.desc.texture.format;
          resource_width = info.desc.texture.width;
          resource_height = info.desc.texture.height;
          clone_handle = info.clone.handle;
          clone_format = info.clone_desc.texture.format;
          clone_width = info.clone_desc.texture.width;
          clone_height = info.clone_desc.texture.height;
        });
    s << ", format: " << resource_format;
    if (resource_width != 0u || resource_height != 0u) {
      s << ", dimensions: " << resource_width << "x" << resource_height;
    }
    s << ", extent: " << tag.extent.left << "," << tag.extent.top << " " << tag.extent.width << "x"
      << tag.extent.height;
    if (clone_handle != 0u) {
      s << ", clone: ";
      s << PRINT_PTR(clone_handle);
      s << ", clone-format: ";
      s << clone_format;
      if (clone_width != 0u || clone_height != 0u) {
        s << ", clone-dimensions: " << clone_width << "x" << clone_height;
      }
    }

    s << ")";
    log::d(s.str());
  }
#endif

  assert(resource_tag_override_callback_shared.data != nullptr);
  const bool has_override_callbacks = !GetSlotCallbacks(&CallbackSlots::tag).empty()
                                      || (resource_tag_override_callback_shared.data != nullptr
                                          && !resource_tag_override_callback_shared.data->callbacks.empty());
  const auto observe_tags = [&](const sl::ResourceTag* output, uint32_t count) {
    auto* device = (reshade_command_list == nullptr ? nullptr : reshade_command_list->get_device());
    for (const auto callback : GetSlotCallbacks(&CallbackSlots::tags)) {
      callback(device, viewport, frame_index, output, count);
    }
    assert(evaluation_callback_shared.data != nullptr);
    if (evaluation_callback_shared.data == nullptr) return;
    for (const auto callback : evaluation_callback_shared.data->resource_tags_callbacks.Callbacks()) {
      callback(device, viewport, frame_index, output, count);
    }
  };
  if (!has_override_callbacks && !rewrite_resource_tags_to_clones) {
    observe_tags(tags, numTags);
    for (const auto callback : GetSlotCallbacks(&CallbackSlots::batch)) {
      callback(viewport, frame_index, batch_sequence, reshade_command_list);
    }
    return forward(tags, numTags);
  }

  static thread_local std::vector<sl::ResourceTag> rewritten_tags;
  static thread_local std::vector<sl::Resource> rewritten_resources;
  bool tag_list_modified = false;
  uint32_t output_tag_count = 0u;
  uint32_t rewritten_resource_count = 0u;
  uint32_t last_written_tag_index = 0u;
  const auto apply_resource_desc = [](sl::Resource* resource, const reshade::api::resource_desc& desc) {
    if (desc.type == reshade::api::resource_type::buffer) {
      resource->type = sl::ResourceType::eBuffer;
      resource->usage = static_cast<uint32_t>(desc.usage);
      return;
    }

    if (desc.type != reshade::api::resource_type::texture_1d && desc.type != reshade::api::resource_type::texture_2d
        && desc.type != reshade::api::resource_type::texture_3d && desc.type != reshade::api::resource_type::surface)
      return;

    resource->type = sl::ResourceType::eTex2d;
    resource->width = desc.texture.width;
    resource->height = desc.texture.height;
    resource->nativeFormat = static_cast<uint32_t>(desc.texture.format);
    resource->mipLevels = desc.texture.levels;
    resource->arrayLayers = desc.texture.depth_or_layers;
    resource->usage = static_cast<uint32_t>(desc.usage);
  };
  auto copy_tags_until = [&](uint32_t end_index) {
    if (rewritten_tags.size() < numTags) rewritten_tags.resize(numTags);
    while (last_written_tag_index < end_index) {
      rewritten_tags[output_tag_count++] = tags[last_written_tag_index++];
    }
  };
  const auto invoke_override_callbacks = [&](const ResourceTagInfo& tag_info, ResourceTagReplacement* replacement) {
    auto action = ResourceTagAction::KEEP;
    for (const auto callback : GetSlotCallbacks(&CallbackSlots::tag)) {
      action = callback(viewport, tag_info, reshade_command_list, replacement);
      if (action != ResourceTagAction::KEEP) break;
    }
    if (action == ResourceTagAction::KEEP && resource_tag_override_callback_shared.data != nullptr) {
      for (const auto callback : resource_tag_override_callback_shared.data->callbacks.Callbacks()) {
        action = callback(viewport, tag_info, reshade_command_list, replacement);
        if (action != ResourceTagAction::KEEP) break;
      }
    }
    return action;
  };
  for (auto i = 0u; i < numTags; ++i) {
    const auto& tag = tags[i];
    // A null resource removes an existing Streamline tag. Preserve that operation;
    // suppressing the removal could leave a stale resource registered.
    if (tag.resource == nullptr || tag.resource->native == nullptr) {
      if (has_override_callbacks) {
        ResourceTagReplacement replacement = {};
        const ResourceTagInfo tag_info = {
            .type = tag.type,
            .lifecycle = tag.lifecycle,
            .extent = tag.extent,
            .tagged_resource = {
                .resource = {},
                .desc = {},
                .state = reshade::api::resource_usage::undefined,
                .streamline_resource = nullptr,
            },
            .streamline_tag = &tag,
            .frame_index = frame_index,
            .batch_sequence = batch_sequence,
            .batch_tag_index = i,
            .batch_tag_count = numTags,
        };
        const auto action = invoke_override_callbacks(tag_info, &replacement);
        if (action == ResourceTagAction::REPLACE && replacement.type.has_value() && *replacement.type != tag.type) {
          tag_list_modified = true;
          copy_tags_until(i);
          rewritten_tags[output_tag_count] = tag;
          rewritten_tags[output_tag_count++].type = *replacement.type;
          last_written_tag_index = i + 1u;
        }
      }
      continue;
    }

    sl::Resource redirected_resource = *tag.resource;
    reshade::api::resource_desc redirected_desc = GetResourceTagDesc(redirected_resource);
    bool resource_rewritten = false;
    resource_tag_replacement::ResourceLookup lookup;
    const bool found = lookup_tagged_resource != nullptr
                       && lookup_tagged_resource(tag.resource->native, &lookup);
    if (found) {
      redirected_desc = lookup.desc;
      if (lookup.cloned) {
        redirected_resource.native = lookup.native;
        apply_resource_desc(&redirected_resource, redirected_desc);
        resource_rewritten = true;
      }
    }
    if (!found && !has_override_callbacks) {
      log::e(std::format("utils::streamline_v2::{}() - Resource info not found for resource: {}", name,
                         tag.resource->native)
                 .c_str());
      continue;
    }

    if (has_override_callbacks) {
      ResourceTagReplacement replacement = {};
      const ResourceTagInfo tag_info = {
          .type = tag.type,
          .lifecycle = tag.lifecycle,
          .extent = tag.extent,
          .tagged_resource = {
              .resource = reshade::api::resource{reinterpret_cast<uintptr_t>(redirected_resource.native)},
              .desc = redirected_desc,
              .state = GetResourceTagState(redirected_resource.state),
              .streamline_resource = &redirected_resource,
          },
          .streamline_tag = &tag,
          .frame_index = frame_index,
          .batch_sequence = batch_sequence,
          .batch_tag_index = i,
          .batch_tag_count = numTags,
      };
      const auto action = invoke_override_callbacks(tag_info, &replacement);
      switch (action) {
        case ResourceTagAction::DROP:
          tag_list_modified = true;
          copy_tags_until(i);
          last_written_tag_index = i + 1u;
          continue;
        case ResourceTagAction::REPLACE: {
          const bool type_rewritten = replacement.type.has_value() && *replacement.type != tag.type;
          if (replacement.streamline_resource.native != nullptr) {
            redirected_resource = replacement.streamline_resource;
            resource_rewritten = true;
          } else if (replacement.resource.handle != 0u) {
            auto desc = replacement.desc;
            if (desc.type == reshade::api::resource_type::unknown && reshade_command_list != nullptr) {
              if (auto* device = reshade_command_list->get_device(); device != nullptr) {
                desc = device->get_resource_desc(replacement.resource);
              }
            }
            if (desc.type != reshade::api::resource_type::unknown) {
              redirected_resource.native = reinterpret_cast<void*>(static_cast<uintptr_t>(replacement.resource.handle));
              if (replacement.state != reshade::api::resource_usage::undefined) {
                redirected_resource.state = static_cast<uint32_t>(replacement.state);
              }
              apply_resource_desc(&redirected_resource, desc);
              resource_rewritten = true;
            }
          }
          if (resource_rewritten || type_rewritten) {
            tag_list_modified = true;
            if (resource_rewritten && rewritten_resource_count == 0u && rewritten_resources.size() < numTags) {
              rewritten_resources.resize(numTags);
            }
            copy_tags_until(i);
            rewritten_tags[output_tag_count] = tag;
            if (resource_rewritten) {
              rewritten_resources[rewritten_resource_count] = redirected_resource;
              rewritten_tags[output_tag_count].resource = &rewritten_resources[rewritten_resource_count++];
            }
            if (type_rewritten) {
              rewritten_tags[output_tag_count].type = *replacement.type;
            }
            ++output_tag_count;
            last_written_tag_index = i + 1u;
          }
          continue;
        }
        case ResourceTagAction::KEEP:
        default:                      break;
      }
    }

    if (resource_rewritten) {
      tag_list_modified = true;
      if (rewritten_resource_count == 0u && rewritten_resources.size() < numTags) {
        rewritten_resources.resize(numTags);
      }
      copy_tags_until(i);

      rewritten_resources[rewritten_resource_count] = redirected_resource;
      rewritten_tags[output_tag_count] = tag;
      rewritten_tags[output_tag_count++].resource = &rewritten_resources[rewritten_resource_count++];
      last_written_tag_index = i + 1u;
    }
  }

  if (!tag_list_modified) {
    observe_tags(tags, numTags);
    for (const auto callback : GetSlotCallbacks(&CallbackSlots::batch)) {
      callback(viewport, frame_index, batch_sequence, reshade_command_list);
    }
    return forward(tags, numTags);
  }
  copy_tags_until(numTags);
  for (const auto callback : GetSlotCallbacks(&CallbackSlots::batch)) {
    callback(viewport, frame_index, batch_sequence, reshade_command_list);
  }
  if (output_tag_count == 0u) return sl::Result::eOk;

  observe_tags(rewritten_tags.data(), output_tag_count);
  return forward(rewritten_tags.data(), output_tag_count);
}

static sl::Result Hooked_slSetTag(const sl::ViewportHandle& viewport, const sl::ResourceTag* tags, uint32_t numTags,
                                  sl::CommandBuffer* cmdBuffer) {
  return SubmitResourceTags(viewport, UINT32_MAX, tags, numTags, cmdBuffer, "slSetTag",
                            [&](const sl::ResourceTag* output, uint32_t count) {
                              return Real_slSetTag(viewport, output, count, cmdBuffer);
                            });
}

static decltype(&slSetTagForFrame) Real_slSetTagForFrame = nullptr;
static sl::Result Hooked_slSetTagForFrame(const sl::FrameToken& frame, const sl::ViewportHandle& viewport,
                                          const sl::ResourceTag* tags, uint32_t numTags, sl::CommandBuffer* cmdBuffer) {
  return SubmitResourceTags(viewport, static_cast<uint32_t>(frame), tags, numTags, cmdBuffer, "slSetTagForFrame",
                            [&](const sl::ResourceTag* output, uint32_t count) {
                              return Real_slSetTagForFrame(frame, viewport, output, count, cmdBuffer);
                            });
}

SL_API sl::Result Hooked_slSetD3DDevice(void* device) {
  const auto result = Real_slSetD3DDevice(device);
  if (result == sl::Result::eOk && device != nullptr && command_list_shared.data != nullptr) {
    ID3D12Device* d3d12 = nullptr;
    if (SUCCEEDED(static_cast<IUnknown*>(device)->QueryInterface(IID_PPV_ARGS(&d3d12)))) {
      command_list_shared.data->render_api.store(sl::RenderAPI::eD3D12, std::memory_order_release);
      d3d12->Release();
    } else {
      command_list_shared.data->render_api.store(sl::RenderAPI::eCount, std::memory_order_release);
    }
  }
  return result;
}

static const std::vector<renodx::utils::detour::Export> INIT_INTERPOSER_HOOKS = {
    {"slInit", reinterpret_cast<void**>(&Real_slInit), &Hooked_slInit},
    {"slGetFeatureVersion", reinterpret_cast<void**>(&Real_slGetFeatureVersion), &Hooked_slGetFeatureVersion},
    {"slSetD3DDevice", reinterpret_cast<void**>(&Real_slSetD3DDevice), &Hooked_slSetD3DDevice},
};

static const std::vector<renodx::utils::detour::Export> RESOURCE_TAG_INTERPOSER_HOOKS = {
    {"slSetTag", reinterpret_cast<void**>(&Real_slSetTag), &Hooked_slSetTag},
    {"slSetTagForFrame", reinterpret_cast<void**>(&Real_slSetTagForFrame), &Hooked_slSetTagForFrame},
};

static const std::vector<renodx::utils::detour::Export> DLSSG_INTERPOSER_HOOKS = {
    {"slGetFeatureFunction", (void**)&Real_slGetFeatureFunction, &Hooked_slGetFeatureFunction},
};

static const std::vector<renodx::utils::detour::Export> FEATURE_EVALUATION_INTERPOSER_HOOKS = {
    {"slEvaluateFeature", reinterpret_cast<void**>(&Real_slEvaluateFeature), &Hooked_slEvaluateFeature},
};

static const std::vector<renodx::utils::detour::Export> CONSTANTS_INTERPOSER_HOOKS = {
    {"slSetConstants", reinterpret_cast<void**>(&Real_slSetConstants), &Hooked_slSetConstants},
};

}  // namespace renodx::utils::dlss::streamline::v2

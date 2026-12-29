/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#define SL1_NO_API_DECLARATIONS
#include "../../../include/streamline_v1/sl.h"
#undef SL1_NO_API_DECLARATIONS

#include <algorithm>
#include <atomic>
#include <exception>
#include <vector>

#include <sl.h>
#include <include/reshade.hpp>

#include "../cross_addon.hpp"
#include "../detour.hpp"
#include "../directx.hpp"
#include "./streamline_constants.hpp"
#include "./streamline_evaluation.hpp"
#include "./streamline_resource_tag_replacement.hpp"

namespace renodx::utils::dlss::streamline::v1 {

static sl1::PFunSlSetTag* Real_slSetTag = nullptr;
static sl1::PFunSlSetConstants* Real_slSetConstants = nullptr;
static sl1::PFunSlSetFeatureEnabled* Real_slSetFeatureEnabled = nullptr;
static sl1::PFunSlEvaluateFeature* Real_slEvaluateFeature = nullptr;

static std::atomic<resource_tag_replacement::DispatchCallback> dispatch_tag_replacements = nullptr;
static resource_tag_replacement::ResourceLookupCallback lookup_tagged_resource = nullptr;
static evaluation::BeforeCallback dispatch_evaluation_before = nullptr;
static evaluation::AfterCallback dispatch_evaluation_after = nullptr;
static constants::Callback dispatch_constants = nullptr;
template <typename FunctionPointer>
struct FunctionPointerCallbacks;

template <typename Result, typename... Arguments>
struct FunctionPointerCallbacks<Result (*)(Arguments...)> {
  using Before = void (*)(Arguments...);
  using After = void (*)(Arguments..., Result result);
};

using SetTagCallback = FunctionPointerCallbacks<decltype(Real_slSetTag)>::After;
using SetConstantsCallback = FunctionPointerCallbacks<decltype(Real_slSetConstants)>::After;
using SetFeatureEnabledCallback = FunctionPointerCallbacks<decltype(Real_slSetFeatureEnabled)>::After;
using FeatureEvaluateCallback = FunctionPointerCallbacks<decltype(Real_slEvaluateFeature)>::Before;
using FeatureEvaluatedCallback = FunctionPointerCallbacks<decltype(Real_slEvaluateFeature)>::After;

struct __declspec(uuid("dd1a2dae-1a80-485e-9efb-2468580bd103")) CallbackSharedData {
  cross_addon::CallbackRegistry<SetTagCallback> set_tag_callbacks;
  cross_addon::CallbackRegistry<SetConstantsCallback> set_constants_callbacks;
  cross_addon::CallbackRegistry<SetFeatureEnabledCallback> set_feature_enabled_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluateCallback> feature_evaluate_callbacks;
  cross_addon::CallbackRegistry<FeatureEvaluatedCallback> feature_evaluated_callbacks;
};
static cross_addon::Shared<CallbackSharedData> callback_shared;

// Return true to consume a tag submission without calling Streamline. Consumed
// calls return success; post-call observers only receive actual vendor calls.
using SetTagBlockCallback = bool (*)(const sl1::Resource*, sl1::BufferType, uint32_t, const sl1::Extent*);
struct __declspec(uuid("ebca78cd-df8f-4953-9e45-3aef79dd5015")) TagBlockCallbackSharedData {
  cross_addon::CallbackRegistry<SetTagBlockCallback> callbacks;
};
static cross_addon::Shared<TagBlockCallbackSharedData> tag_block_callback_shared;

using TagSubmissionCallback = void (*)(const sl1::Resource*, sl1::BufferType, uint32_t, const sl1::Extent*);
struct __declspec(uuid("9a7189be-fdbb-43a8-b71c-e43475289c2d")) TagSubmissionSharedData {
  cross_addon::CallbackRegistry<TagSubmissionCallback> callbacks;
};
static cross_addon::Shared<TagSubmissionSharedData> tag_submission_shared;

static bool callback_registry_attached = false;
static void (*notify_callback_demand_changed)() = nullptr;

static void AttachCallbackRegistryModule() {
  callback_registry_attached = true;
  tag_submission_shared.RegisterModule();
  callback_shared.RegisterModule();
  tag_block_callback_shared.RegisterModule();
}

static void DetachCallbackRegistryModule() {
  callback_registry_attached = false;
  tag_submission_shared.data->callbacks.WithdrawModule();
  tag_submission_shared.UnregisterModule();
  tag_block_callback_shared.data->callbacks.WithdrawModule();
  tag_block_callback_shared.UnregisterModule();
  callback_shared.data->set_tag_callbacks.WithdrawModule();
  callback_shared.data->set_constants_callbacks.WithdrawModule();
  callback_shared.data->set_feature_enabled_callbacks.WithdrawModule();
  callback_shared.data->feature_evaluate_callbacks.WithdrawModule();
  callback_shared.data->feature_evaluated_callbacks.WithdrawModule();
  callback_shared.UnregisterModule();
}

static void RegisterOnTagSubmissionCallback(TagSubmissionCallback callback) {
  if (!callback_registry_attached) return;
  if (tag_submission_shared.data == nullptr) return;
  tag_submission_shared.data->callbacks.Register(callback);
}

static void UnregisterOnTagSubmissionCallback(TagSubmissionCallback callback) {
  if (tag_submission_shared.data == nullptr) return;
  tag_submission_shared.data->callbacks.Unregister(callback);
}

static void RegisterOnSetTagCallback(SetTagCallback callback) {
  if (!callback_registry_attached) return;
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  callback_shared.data->set_tag_callbacks.Register(callback);
}

static void RegisterOnSetTagBlockCallback(SetTagBlockCallback callback) {
  if (!callback_registry_attached) return;
  if (tag_block_callback_shared.data == nullptr) return;
  tag_block_callback_shared.data->callbacks.Register(callback);
}

static void UnregisterOnSetTagBlockCallback(SetTagBlockCallback callback) {
  if (tag_block_callback_shared.data == nullptr) return;
  tag_block_callback_shared.data->callbacks.Unregister(callback);
}

static void UnregisterOnSetTagCallback(SetTagCallback callback) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  callback_shared.data->set_tag_callbacks.Unregister(callback);
}

static void RegisterOnSetConstantsCallback(SetConstantsCallback callback) {
  if (!callback_registry_attached) return;
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->set_constants_callbacks.Register(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void UnregisterOnSetConstantsCallback(SetConstantsCallback callback) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->set_constants_callbacks.Unregister(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void RegisterOnSetFeatureEnabledCallback(SetFeatureEnabledCallback callback) {
  if (!callback_registry_attached) return;
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->set_feature_enabled_callbacks.Register(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void UnregisterOnSetFeatureEnabledCallback(SetFeatureEnabledCallback callback) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->set_feature_enabled_callbacks.Unregister(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void RegisterOnFeatureEvaluateCallback(FeatureEvaluateCallback callback) {
  if (!callback_registry_attached) return;
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->feature_evaluate_callbacks.Register(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void UnregisterOnFeatureEvaluateCallback(FeatureEvaluateCallback callback) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->feature_evaluate_callbacks.Unregister(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void RegisterOnFeatureEvaluatedCallback(FeatureEvaluatedCallback callback) {
  if (!callback_registry_attached) return;
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->feature_evaluated_callbacks.Register(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static void UnregisterOnFeatureEvaluatedCallback(FeatureEvaluatedCallback callback) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data == nullptr) return;
  if (callback_shared.data->feature_evaluated_callbacks.Unregister(callback) && notify_callback_demand_changed != nullptr) {
    notify_callback_demand_changed();
  }
}

static bool Hooked_slSetTag(const sl1::Resource* resource, sl1::BufferType type, uint32_t viewport,
                            const sl1::Extent* extent) {
  if (tag_submission_shared.data != nullptr) {
    for (const auto callback : tag_submission_shared.data->callbacks.Callbacks()) {
      callback(resource, type, viewport, extent);
    }
  }
  cross_addon::vector<resource_tag_replacement::Replacement> replacements;
  if (const auto dispatch = dispatch_tag_replacements.load(std::memory_order_acquire); dispatch != nullptr) {
    const resource_tag_replacement::Tag tag = {
        .type = static_cast<sl::BufferType>(type),
        .native = resource == nullptr ? nullptr : resource->native,
        .extent = (extent == nullptr ? sl::Extent{} : sl::Extent{
            .top = extent->top, .left = extent->left, .width = extent->width, .height = extent->height}),
    };
    dispatch({.viewport = sl::ViewportHandle(viewport),
              .tags = &tag,
              .count = 1u,
              .v1 = true},
             &replacements);
  }
  sl1::Resource replacement_resource = {};
  bool replaced = false;
  for (auto replacement_it = replacements.rbegin(); replacement_it != replacements.rend(); ++replacement_it) {
    const auto& replacement = *replacement_it;
    if (replacement.type != static_cast<sl::BufferType>(type)) continue;
    replaced = true;
    if (replacement.resource == nullptr) {
      resource = nullptr;
      break;
    }
    replacement_resource = {
        .type = replacement.resource->type == sl::ResourceType::eBuffer
                    ? sl1::eResourceTypeBuffer
                    : sl1::eResourceTypeTex2d,
        .native = replacement.resource->native,
        .memory = replacement.resource->memory,
        .view = replacement.resource->view,
        .state = replacement.resource->state,
    };
    resource = &replacement_resource;
    break;
  }
  if (!replaced && tag_block_callback_shared.data != nullptr) {
    for (const auto callback : tag_block_callback_shared.data->callbacks.Callbacks()) {
      if (callback(resource, type, viewport, extent)) return true;
    }
  }
  sl1::Resource redirected_resource;
  if (!replaced && resource != nullptr && resource->native != nullptr && lookup_tagged_resource != nullptr) {
    resource_tag_replacement::ResourceLookup lookup;
    if (lookup_tagged_resource(resource->native, &lookup) && lookup.cloned) {
      redirected_resource = *resource;
      redirected_resource.native = lookup.native;
      resource = &redirected_resource;
    }
  }

  const bool result = Real_slSetTag(resource, type, viewport, extent);
  assert(callback_shared.data != nullptr);
  if (callback_shared.data != nullptr) {
    for (const auto callback : callback_shared.data->set_tag_callbacks.Callbacks()) {
      callback(resource, type, viewport, extent, result);
    }
  }
  return result;
}

static bool Hooked_slSetConstants(const sl1::Constants& constants, uint32_t frame_index, uint32_t viewport) {
  const bool result = Real_slSetConstants(constants, frame_index, viewport);
  assert(callback_shared.data != nullptr);
  if (callback_shared.data != nullptr) {
    for (const auto callback : callback_shared.data->set_constants_callbacks.Callbacks()) {
      callback(constants, frame_index, viewport, result);
    }
  }
  if (dispatch_constants != nullptr) {
    dispatch_constants({.frame_index = frame_index,
                        .viewport = viewport,
                        .jitter_x = constants.jitterOffset.x,
                        .jitter_y = constants.jitterOffset.y,
                        .motion_vector_scale_x = constants.mvecScale.x,
                        .motion_vector_scale_y = constants.mvecScale.y,
                        .camera_near = constants.cameraNear,
                        .camera_far = constants.cameraFar,
                        .succeeded = result});
  }
  return result;
}

static bool Hooked_slSetFeatureEnabled(sl1::Feature feature, bool enabled) {
  const bool result = Real_slSetFeatureEnabled(feature, enabled);
  assert(callback_shared.data != nullptr);
  if (callback_shared.data != nullptr) {
    for (const auto callback : callback_shared.data->set_feature_enabled_callbacks.Callbacks()) {
      callback(feature, enabled, result);
    }
  }
  return result;
}

static bool Hooked_slEvaluateFeature(sl1::CommandBuffer* command_buffer, sl1::Feature feature, uint32_t frame_index,
                                     uint32_t viewport) {
  assert(callback_shared.data != nullptr);
  if (callback_shared.data != nullptr) {
    for (const auto callback : callback_shared.data->feature_evaluate_callbacks.Callbacks()) {
      callback(command_buffer, feature, frame_index, viewport);
    }
  }
  const evaluation::Event event = {
      .feature = static_cast<uint32_t>(feature),
      .frame_index = frame_index,
      .viewport = viewport,
      .application_command_buffer = command_buffer,
      .evaluation_command_buffer = command_buffer,
      .has_viewport = true,
      .v1 = true,
  };
  if (dispatch_evaluation_before != nullptr) dispatch_evaluation_before(event);

  const auto complete = [&](bool result, std::exception_ptr failure) {
    if (callback_shared.data != nullptr) {
      for (const auto callback : callback_shared.data->feature_evaluated_callbacks.Callbacks()) {
        try {
          callback(command_buffer, feature, frame_index, viewport, result);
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
  bool result;
  try {
    result = Real_slEvaluateFeature(command_buffer, feature, frame_index, viewport);
  } catch (...) {
    complete(false, std::current_exception());
    throw;
  }
  complete(result, nullptr);
  return result;
}

static const std::vector<renodx::utils::detour::Export> FEATURE_EVALUATION_INTERPOSER_HOOKS = {
    {"slEvaluateFeature", reinterpret_cast<void**>(&Real_slEvaluateFeature), &Hooked_slEvaluateFeature},
};

static const std::vector<renodx::utils::detour::Export> CONSTANTS_INTERPOSER_HOOKS = {
    {"slSetConstants", reinterpret_cast<void**>(&Real_slSetConstants), &Hooked_slSetConstants},
};

static const std::vector<renodx::utils::detour::Export> FEATURE_ENABLED_INTERPOSER_HOOKS = {
    {"slSetFeatureEnabled", reinterpret_cast<void**>(&Real_slSetFeatureEnabled), &Hooked_slSetFeatureEnabled},
};

static const std::vector<renodx::utils::detour::Export> RESOURCE_TAG_INTERPOSER_HOOKS = {
    {"slSetTag", reinterpret_cast<void**>(&Real_slSetTag), &Hooked_slSetTag},
};

static bool IsReconstructionEvaluationObserverActive() {
  return Real_slSetTag != nullptr && Real_slSetConstants != nullptr && Real_slEvaluateFeature != nullptr;
}

}  // namespace renodx::utils::dlss::streamline::v1

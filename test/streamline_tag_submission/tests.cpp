/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include <windows.h>

#include <cstdint>
#include <iostream>

#include "src/utils/dlss/streamline_v2.hpp"
#include "src/utils/dlss/streamline_v1.hpp"

namespace v1 = renodx::utils::dlss::streamline::v1;
namespace v2 = renodx::utils::dlss::streamline::v2;
namespace tags = renodx::utils::dlss::streamline::resource_tag_replacement;

int main() {
  static int failures = 0;
  static const auto check = [](bool condition, const char* message) {
    if (!condition) {
      std::cerr << message << '\n';
      ++failures;
    }
  };
  static int identity;
  static unsigned submissions = 0;
  static unsigned forwards = 0;

  v1::CallbackSharedData legacy_callbacks;
  v1::callback_shared.data = &legacy_callbacks;
  v1::dispatch_tag_replacements = [](const tags::Submission& input, renodx::utils::cross_addon::vector<tags::Replacement>* output) {
    ++submissions;
    check(input.v1 && input.frame_index == UINT32_MAX && static_cast<uint32_t>(input.viewport) == 19u
              && input.count == 1u && input.tags[0].native == &identity && !input.tags[0].has_lifecycle
              && input.tags[0].type == static_cast<sl::BufferType>(sl1::eBufferTypeHUDLessColor),
          "Legacy dispatch lost the original resource or v1 tag identity");
    output->push_back({.type = static_cast<sl::BufferType>(sl1::eBufferTypeHUDLessColor), .resource = nullptr});
  };
  v1::Real_slSetTag = [](const sl1::Resource* resource, sl1::BufferType type, uint32_t viewport, const sl1::Extent*) {
    ++forwards;
    check(submissions == 1 && resource == nullptr && type == sl1::eBufferTypeHUDLessColor && viewport == 19u,
          "Legacy replacement must forward a clear after dispatch");
    return false;
  };
  sl1::Resource legacy = {};
  legacy.native = &identity;
  check(!v1::Hooked_slSetTag(&legacy, sl1::eBufferTypeHUDLessColor, 19u, nullptr) && forwards == 1,
        "Legacy vendor failure was lost or forwarding was skipped");
  v1::callback_shared.data = nullptr;

  struct Frame final : sl::FrameToken {
    explicit operator uint32_t() const override { return 31u; }
  };
  v2::ResourceTagOverrideCallbackSharedData overrides;
  v2::EvaluationCallbackSharedData evaluations;
  v2::resource_tag_override_callback_shared.data = &overrides;
  v2::evaluation_callback_shared.data = &evaluations;
  v2::drop_submitted_tag_type = [](sl::BufferType type) { return type == sl::kBufferTypeDepth; };
  v2::dispatch_tag_replacements = [](const tags::Submission& input, renodx::utils::cross_addon::vector<tags::Replacement>* output) {
    ++submissions;
    check(!input.v1 && input.frame_index == 31u && static_cast<uint32_t>(input.viewport) == 17u
              && input.command_buffer == nullptr && input.count == 2u && input.tags[0].type == sl::kBufferTypeMotionVectors
              && input.tags[1].type == sl::kBufferTypeHUDLessColor && input.tags[1].native == &identity
              && input.tags[1].has_lifecycle && input.tags[1].lifecycle == sl::ResourceLifecycle::eValidUntilPresent,
          "Frame dispatch must see the filtered batch including chained tags");
    output->push_back({.type = sl::kBufferTypeHUDLessColor, .resource = nullptr});
  };
  v2::Real_slSetTagForFrame = [](const sl::FrameToken& frame, const sl::ViewportHandle& viewport,
                                const sl::ResourceTag* batch, uint32_t count, sl::CommandBuffer* commands) {
    ++forwards;
    check(submissions == 2 && static_cast<uint32_t>(frame) == 31u && static_cast<uint32_t>(viewport) == 17u
              && commands == nullptr && count == 1u && batch[0].type == sl::kBufferTypeMotionVectors
              && batch[0].next != nullptr && batch[0].next->structType == sl::PrecisionInfo::s_structType
              && static_cast<const sl::PrecisionInfo*>(batch[0].next)->scale == 3.f,
          "Forwarding lost the frame context or precision extension");
    const auto* tail = count == 1u && batch[0].next != nullptr ? batch[0].next->next : nullptr;
    check(tail != nullptr && tail->structType == sl::ResourceTag::s_structType
              && static_cast<const sl::ResourceTag*>(tail)->type == sl::kBufferTypeHUDLessColor
              && static_cast<const sl::ResourceTag*>(tail)->resource == nullptr,
          "Chained replacement must reach the vendor as a clear");
    return sl::Result::eErrorInvalidParameter;
  };
  sl::Resource original = {};
  original.native = &identity;
  sl::ResourceTag hudless(&original, sl::kBufferTypeHUDLessColor, sl::ResourceLifecycle::eValidUntilPresent);
  sl::PrecisionInfo precision = {};
  precision.scale = 3.f;
  precision.next = &hudless;
  sl::ResourceTag batch[] = {{nullptr, sl::kBufferTypeDepth, sl::ResourceLifecycle::eOnlyValidNow},
                             {&original, sl::kBufferTypeMotionVectors, sl::ResourceLifecycle::eOnlyValidNow}};
  batch[1].next = &precision;
  const Frame frame;
  const sl::ViewportHandle viewport(17u);
  check(v2::Hooked_slSetTagForFrame(frame, viewport, batch, 1u, nullptr) == sl::Result::eOk
            && submissions == 1 && forwards == 1,
        "A fully filtered clear must not dispatch or forward");
  check(v2::Hooked_slSetTagForFrame(frame, viewport, batch, 2u, nullptr) == sl::Result::eErrorInvalidParameter
            && submissions == 2 && forwards == 2,
        "Frame vendor failure was lost or the batch was submitted more than once");
  check(batch[1].next == &precision && precision.next == &hudless && hudless.resource == &original,
        "Replacement modified the caller's extension chain");
  v2::evaluation_callback_shared.data = nullptr;
  v2::resource_tag_override_callback_shared.data = nullptr;
  return failures == 0 ? 0 : 1;
}

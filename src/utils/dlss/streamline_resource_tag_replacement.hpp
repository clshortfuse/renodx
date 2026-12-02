/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstdint>

#include <sl.h>
#include <include/reshade.hpp>

#include "../cross_addon.hpp"

namespace renodx::utils::dlss::streamline::resource_tag_replacement {

struct Replacement {
  sl::BufferType type = {};
  sl::Resource* resource = nullptr;
};

struct Tag {
  sl::BufferType type = {};
  void* native = nullptr;
  sl::Extent extent = {};
  sl::ResourceLifecycle lifecycle = sl::ResourceLifecycle::eOnlyValidNow;
  bool has_lifecycle = false;
};

// Tags and replacement resource pointers are borrowed for this submission only.
// Null native/resource denotes a tag removal, not an absent submission.
// For v1 submissions, tag types retain their v1 numeric IDs, not their v2 meanings.
struct Submission {
  sl::ViewportHandle viewport;
  uint32_t frame_index = UINT32_MAX;
  const Tag* tags = nullptr;
  uint32_t count = 0u;
  void* command_buffer = nullptr;
  bool v1 = false;
};

using ObservationCallback = void (*)(const Submission&);
using MutationCallback = void (*)(const Submission&, cross_addon::vector<Replacement>*);
using DispatchCallback = void (*)(const Submission&, cross_addon::vector<Replacement>*);

using Callback = void (*)(const sl::ViewportHandle&, uint32_t,
                          cross_addon::vector<Replacement>*);

struct ResourceLookup {
  void* native = nullptr;
  reshade::api::resource_desc desc;
  bool cloned = false;
};

using ResourceLookupCallback = bool (*)(void*, ResourceLookup*);

}  // namespace renodx::utils::dlss::streamline::resource_tag_replacement
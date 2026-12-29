/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../../utils/mcp/types.hpp"

namespace renodx::addons::devkit::mcp::resource_history {

using json = renodx::utils::mcp::json;

struct Event {
  std::size_t draw_index = 0u;
  std::string method;
  std::string binding;
  std::string access;
  std::optional<std::uint32_t> slot = std::nullopt;
  std::optional<std::uint32_t> space = std::nullopt;
  std::optional<std::string> resource_view_handle = std::nullopt;
  bool used_by_active_shader = false;
  std::vector<std::string> shader_hashes;
  json metadata = json::object();
};

// NOLINTNEXTLINE(readability-identifier-naming)
inline void to_json(json& j, const Event& value) {
  j = {
      {"drawIndex", value.draw_index},
      {"method", value.method},
      {"binding", value.binding},
      {"access", value.access},
      {"usedByActiveShader", value.used_by_active_shader},
      {"shaderHashes", value.shader_hashes},
      {"metadata", value.metadata},
  };
  if (value.slot.has_value()) {
    j["slot"] = value.slot.value();
  }
  if (value.space.has_value()) {
    j["space"] = value.space.value();
  }
  if (value.resource_view_handle.has_value()) {
    j["resourceViewHandle"] = value.resource_view_handle.value();
  }
}

}  // namespace renodx::addons::devkit::mcp::resource_history
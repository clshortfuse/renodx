/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <ranges>
#include <utility>

#include "../cross_addon.hpp"

namespace renodx::utils::dlss::streamline {

// Registration and withdrawal require quiescence, just like owner handoff.
template <typename Callback>
class CallbackRegistry {
 public:
  bool Register(Callback callback) {
    if (callback == nullptr) return false;
    const Entry entry{cross_addon::internal::GetModuleToken(), callback};
    if (std::ranges::find(entries, entry) != entries.end()) return false;
    entries.push_back(entry);
    return true;
  }

  bool Unregister(Callback callback) {
    return std::erase(entries, Entry{cross_addon::internal::GetModuleToken(), callback}) != 0u;
  }

  void WithdrawModule() {
    const auto* owner = cross_addon::internal::GetModuleToken();
    std::erase_if(entries, [owner](const Entry& entry) { return entry.first == owner; });
  }

  [[nodiscard]] bool empty() const { return entries.empty(); }

  [[nodiscard]] auto Callbacks() const {
    return std::views::values(entries);
  }

 private:
  using Entry = std::pair<cross_addon::internal::ModuleToken, Callback>;
  cross_addon::vector<Entry> entries;
};

}  // namespace renodx::utils::dlss::streamline

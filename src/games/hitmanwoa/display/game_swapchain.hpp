/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <concepts>

#include <include/reshade.hpp>

namespace hitmanwoa::display {

// The game's swapchain, or the effect runtime ReShade builds on it. ReShade also reports VR swapchains (OpenVR,
// OpenXR) on the game's D3D12 device; those have no window, and their native object is not a DXGI swapchain.
template <typename Swapchain>
  requires std::same_as<Swapchain, reshade::api::swapchain> || std::same_as<Swapchain, reshade::api::effect_runtime>
static bool IsGameSwapchain(Swapchain* swapchain) {
  return swapchain->get_hwnd() != nullptr && swapchain->get_device()->get_api() == reshade::api::device_api::d3d12;
}

}  // namespace hitmanwoa::display

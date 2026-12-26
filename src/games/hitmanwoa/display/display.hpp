/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include "./borderless.hpp"
#include "./focus.hpp"
#include "./nvapi_hdr.hpp"

// How the game reaches the display: HDR through the swapchain's DXGI color space instead of NVAPI, and exclusive
// fullscreen as a borderless window that keeps HDR through Alt+Tab.
namespace hitmanwoa::display {

// Focus reads the borderless state, so it attaches last and detaches first.
static void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    nvapi_hdr::Use(reason);
    borderless::Use(reason);
    focus::Use(reason);
  } else if (reason == DLL_PROCESS_DETACH) {
    focus::Use(reason);
    borderless::Use(reason);
    nvapi_hdr::Use(reason);
  }
}

}  // namespace hitmanwoa::display

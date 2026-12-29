/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#ifndef RENODX_MODS_SWAPCHAIN_VERSION
#define RENODX_MODS_SWAPCHAIN_VERSION 2
#endif

#if RENODX_MODS_SWAPCHAIN_VERSION == 1
#include "./swapchain_v1.hpp"
namespace renodx::mods::swapchain {
using namespace v1;
#else
#include "./swapchain_v2.hpp"
namespace renodx::mods::swapchain {
using namespace v2;
#endif

}  // namespace renodx::mods::swapchain

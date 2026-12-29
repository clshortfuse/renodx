/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <include/reshade.hpp>

#include "./dlss/nvngx.hpp"
#include "./dlss/streamline.hpp"
#include "./log.hpp"
#include "./platform.hpp"
#include "./vtable.hpp"

namespace renodx::utils::dlss_hook {

namespace internal {

static bool attached = false;
}  // namespace internal

std::string streamline_interposer_file_path;
std::string nvngx_dlss_file_path;

static void Use(DWORD fdw_reason) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (internal::attached) return;
      internal::attached = true;
      utils::log::i("utils::dlss_hook attached.");

      {
        // The legacy adapter loads the configured runtime before installing hooks.
        utils::platform::FindModule(streamline_interposer_file_path);
        if (!dlss::streamline::Use(DLL_PROCESS_ATTACH, {
                .interposer_file_path = streamline_interposer_file_path,
                .load_missing_modules = false,
                .wrap_outer_swapchains = false,
                .rewrite_resource_tags_to_clones = true,
            })) {
          utils::log::w("Streamline hooks are not ready at attach: ", streamline_interposer_file_path.c_str());
        }
        auto* nvngx_dlss = utils::platform::FindModule(nvngx_dlss_file_path);
        if (nvngx_dlss != nullptr) {
          utils::vtable::Hook(nvngx_dlss, dlss::nvngx::DLSS_HOOKS);
        } else {
          utils::log::w("NVNGX DLSS not found: ", nvngx_dlss_file_path.c_str());
        }
      }

      break;

    case DLL_PROCESS_DETACH:
      if (!internal::attached) return;
      internal::attached = false;
      // The add-on is resident. Process exit does not hand off live vendor hooks.
      break;
    default:
      break;
  }
}

}  // namespace renodx::utils::dlss_hook
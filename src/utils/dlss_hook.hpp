/*
 * Copyright (C) 2025 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <include/reshade.hpp>

#include "./dlss/nvngx.hpp"
#include "./dlss/streamline_v2.hpp"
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
        auto* sl_interposer = utils::platform::FindModule(streamline_interposer_file_path);
        if (sl_interposer != nullptr) {
          utils::vtable::Hook(sl_interposer, streamline::v2::INTERPOSER_HOOKS);
          reshade::register_event<reshade::addon_event::init_device>(streamline::v2::OnInitDevice);
          reshade::register_event<reshade::addon_event::destroy_device>(streamline::v2::OnDestroyDevice);
          reshade::register_event<reshade::addon_event::init_command_queue>(streamline::v2::OnInitCommandQueue);
          reshade::register_event<reshade::addon_event::destroy_command_queue>(streamline::v2::OnDestroyCommandQueue);
          reshade::register_event<reshade::addon_event::init_command_list>(streamline::v2::OnInitCommandList);
          reshade::register_event<reshade::addon_event::destroy_command_list>(streamline::v2::OnDestroyCommandList);
        } else {
          utils::log::w("Streamline interposer not found: ", streamline_interposer_file_path.c_str());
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
      reshade::unregister_event<reshade::addon_event::init_device>(streamline::v2::OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(streamline::v2::OnDestroyDevice);
      reshade::unregister_event<reshade::addon_event::init_command_queue>(streamline::v2::OnInitCommandQueue);
      reshade::unregister_event<reshade::addon_event::destroy_command_queue>(streamline::v2::OnDestroyCommandQueue);
      reshade::unregister_event<reshade::addon_event::init_command_list>(streamline::v2::OnInitCommandList);
      reshade::unregister_event<reshade::addon_event::destroy_command_list>(streamline::v2::OnDestroyCommandList);
      // utils::vtable::Unhook(streamline_interposer_file_path.c_str(), streamline::v2::INTERPOSER_HOOKS);
      // utils::vtable::Unhook(nvngx_dlss_file_path.c_str(), dlss::nvngx::DLSS_HOOKS);
      // internal::attached = false;
      break;
    default:
      break;
  }
}

}  // namespace renodx::utils::dlss_hook
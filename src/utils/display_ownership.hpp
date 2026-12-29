/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <windows.h>
#include <winternl.h>
#include <d3dkmthk.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <exception>
#include <mutex>
#include <shared_mutex>
#include <vector>

#include "./cross_addon.hpp"
#include "./detour.hpp"
#include "./log.hpp"
#include "./platform.hpp"

namespace renodx::utils::display_ownership {

using ExclusiveBlockPredicate = bool (*)();

// Intercepts WDDM D3DKMTSetVidPnSourceOwner{,1,2} in gdi32.dll (including calls
// from off-thread driver workers with no HWND/DC) and returns
// STATUS_GRAPHICS_VIDPN_SOURCE_IN_USE (0xC01E0342) when an active guard
// requires composited fallback instead of exclusive display ownership.
namespace internal {

// The shared instance and its inline native callbacks reference each other.
struct SharedData;
static cross_addon::Shared<SharedData> shared;
static bool module_registered = false;
static bool guard_active = false;
static ExclusiveBlockPredicate registered_predicate = nullptr;

struct __declspec(uuid("fde672e6-c1ed-4a51-887c-8ecc1527252f")) SharedData {
  mutable platform::SharedMutex mutex;

  NTSTATUS HandleOwnershipRequest(
      const D3DKMT_SETVIDPNSOURCEOWNER& base, const auto* request, auto original) const {
    const DWORD saved_error = GetLastError();
    if (active_guards.load(std::memory_order_acquire) != 0u
        && base.VidPnSourceCount == 1u && base.pType[0] == D3DKMT_VIDPNSOURCEOWNER_EXCLUSIVE) {
      std::vector<ExclusiveBlockPredicate> predicates;
      {
        const std::shared_lock lock(mutex);
        predicates.assign(block_predicates.begin(), block_predicates.end());
      }
      for (const auto predicate : predicates) {
        if (predicate == nullptr || predicate()) {
          constexpr auto status_graphics_vidpn_source_in_use = static_cast<NTSTATUS>(0xC01E0342u);
          SetLastError(saved_error);
          return status_graphics_vidpn_source_in_use;
        }
      }
    }
    SetLastError(saved_error);
    return original(request);
  }

  static NTSTATUS APIENTRY SetVidPnSourceOwner(const D3DKMT_SETVIDPNSOURCEOWNER* request) {
    return shared.data->HandleOwnershipRequest(
        *request, request, shared.data->original_set_vidpn_source_owner);
  }

  static NTSTATUS APIENTRY SetVidPnSourceOwner1(const D3DKMT_SETVIDPNSOURCEOWNER1* request) {
    return shared.data->HandleOwnershipRequest(
        request->Version0, request, shared.data->original_set_vidpn_source_owner1);
  }

  static NTSTATUS APIENTRY SetVidPnSourceOwner2(const D3DKMT_SETVIDPNSOURCEOWNER2* request) {
    return shared.data->HandleOwnershipRequest(
        request->Version1.Version0, request, shared.data->original_set_vidpn_source_owner2);
  }

  decltype(&SetVidPnSourceOwner) original_set_vidpn_source_owner = nullptr;
  decltype(&SetVidPnSourceOwner1) original_set_vidpn_source_owner1 = nullptr;
  decltype(&SetVidPnSourceOwner2) original_set_vidpn_source_owner2 = nullptr;
  cross_addon::vector<ExclusiveBlockPredicate> block_predicates;
  std::atomic_uint32_t active_guards = 0u;
  bool attempted = false;
  bool ready = false;
};

}  // namespace internal

/// Installs the gdi32 exclusive-ownership hooks on first call and registers
/// this module's guard predicate while attached. A null predicate blocks
/// single-source exclusive requests unconditionally until detach.
static bool EnableExclusiveFallback(ExclusiveBlockPredicate predicate = nullptr) {
  if (!internal::module_registered || internal::shared.data == nullptr) return false;
  auto* const data = internal::shared.data;
  const std::scoped_lock lock(data->mutex);
  if (!data->attempted) {
    data->attempted = true;
    // Native callbacks outlive consumers; keep their owning module resident.
    if (platform::PinModule(reinterpret_cast<const void*>(&internal::SharedData::SetVidPnSourceOwner))) {
      try {
        const auto result = detour::Install(GetModuleHandleW(L"gdi32.dll"), std::array{
            detour::Export{"D3DKMTSetVidPnSourceOwner", &data->original_set_vidpn_source_owner,
                           &internal::SharedData::SetVidPnSourceOwner},
            detour::Export{"D3DKMTSetVidPnSourceOwner1", &data->original_set_vidpn_source_owner1,
                           &internal::SharedData::SetVidPnSourceOwner1},
            detour::Export{"D3DKMTSetVidPnSourceOwner2", &data->original_set_vidpn_source_owner2,
                           &internal::SharedData::SetVidPnSourceOwner2}});
        data->ready = result.failed == 0u && data->original_set_vidpn_source_owner != nullptr;
        if (!data->ready) {
          log::e("display_ownership: hook installation failed: ", result.error.message(),
                 ", missing=", result.missing, ", failed=", result.failed);
        }
      } catch (const std::exception& error) {
        log::e("display_ownership: hook installation failed: ", error.what());
      }
    } else {
      log::e("display_ownership: owner module pin failed: ", GetLastError());
    }
  }
  if (data->ready) {
    if (!internal::guard_active) {
      data->block_predicates.push_back(predicate);
      data->active_guards.fetch_add(1u, std::memory_order_release);
      internal::guard_active = true;
      internal::registered_predicate = predicate;
    } else {
      assert(internal::registered_predicate == predicate
             && "display_ownership::EnableExclusiveFallback called with conflicting predicate");
    }
  }
  return data->ready;
}

static void Use(DWORD fdw_reason) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!internal::module_registered) {
        internal::module_registered = internal::shared.RegisterModule();
        if (!internal::module_registered) {
          log::e("display_ownership: module registration failed");
        }
      }
      break;
    case DLL_PROCESS_DETACH:
      if (internal::module_registered) {
        if (internal::guard_active) {
          auto* const data = internal::shared.data;
          {
            const std::scoped_lock lock(data->mutex);
            if (const auto it = std::ranges::find(data->block_predicates, internal::registered_predicate);
                it != data->block_predicates.end()) {
              data->block_predicates.erase(it);
            }
            data->active_guards.fetch_sub(1u, std::memory_order_release);
          }
          internal::guard_active = false;
          internal::registered_predicate = nullptr;
        }
        internal::shared.UnregisterModule();
        internal::module_registered = false;
      }
      break;
    default:
      break;
  }
}

}  // namespace renodx::utils::display_ownership

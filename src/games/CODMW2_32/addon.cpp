/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0
#define RENODX_MODS_SWAPCHAIN_VERSION 2

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>

#include <d3d11.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <deps/imgui/imgui.h>
#include <detours.h>
#include <dxgi.h>
#include <intrin.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <initializer_list>
#include <iomanip>
#include <limits>
#include <mutex>
#include <ranges>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/settings.hpp"
#include "./bloom_blend.hpp"
#include "./half_filter.hpp"
#include "./hook_transaction.hpp"
#include "./mw2_frame_pacing.hpp"
#include "./shared.h"

#ifndef RENODX_PSYCHOV24_SLIDER_LAYOUT_VERSION
#error "CODMW2_32: shared.h is outdated. Replace shared.h with the PsychoV24 slider version from the same package."
#endif

namespace {

constexpr DWORD MW2_TARGET_TIMESTAMP = 0x4B7215E1u;
constexpr DWORD MW2_TARGET_IMAGE_SIZE = 0x02150000u;

namespace cod_high_polling_mouse {

using GetCursorPosFn = BOOL(WINAPI*)(LPPOINT);
using SetCursorPosFn = BOOL(WINAPI*)(int, int);
using PeekMessageAFn = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT, UINT);
using GetMessageAFn = BOOL(WINAPI*)(LPMSG, HWND, UINT, UINT);

struct IATHook {
  uintptr_t* slot = nullptr;
  uintptr_t original = 0u;
  uintptr_t replacement = 0u;
};

inline std::atomic<bool> g_enabled{false};
inline std::atomic<bool> g_overlay_capturing_mouse{false};
inline std::atomic<uintptr_t> g_game_hwnd{0u};
inline std::atomic<bool> g_hooks_installed{false};
inline std::atomic<bool> g_raw_registered{false};
inline std::atomic<bool> g_logged_capture{false};
inline std::atomic<bool> g_logged_install_failure{false};

inline std::atomic<int64_t> g_raw_total_x{0};
inline std::atomic<int64_t> g_raw_total_y{0};
inline std::atomic<int64_t> g_raw_base_x{0};
inline std::atomic<int64_t> g_raw_base_y{0};
inline std::atomic<long> g_anchor_x{0};
inline std::atomic<long> g_anchor_y{0};
inline std::atomic<bool> g_anchor_valid{false};

inline std::atomic<uint64_t> g_last_center_set_tick{0u};
inline std::atomic<uint32_t> g_center_set_streak{0u};
inline std::atomic<long> g_last_center_x{0};
inline std::atomic<long> g_last_center_y{0};

inline GetCursorPosFn g_original_get_cursor_pos = nullptr;
inline SetCursorPosFn g_original_set_cursor_pos = nullptr;
inline PeekMessageAFn g_original_peek_message_a = nullptr;
inline GetMessageAFn g_original_get_message_a = nullptr;

inline IATHook g_get_cursor_hook = {};
inline IATHook g_set_cursor_hook = {};
inline IATHook g_peek_message_hook = {};
inline IATHook g_get_message_hook = {};

inline bool g_saved_raw_registration_valid = false;
inline RAWINPUTDEVICE g_saved_raw_registration = {};
inline HWND g_registered_hwnd = nullptr;

constexpr uint64_t kRelativeModeHoldMs = 120u;
constexpr uint64_t kRecenterSequenceGapMs = 100u;
constexpr uint32_t kRecenterStreakRequired = 2u;
constexpr int kCenterTolerancePixels = 96;
constexpr uint32_t kMaxInputMessagesDrainedPerCall = 512u;

void LogInfo(const char* text) {
  reshade::log::message(
      reshade::log::level::info,
      text != nullptr ? text : "[CoD Mouse Fix] (null)");
}

void LogWarning(const char* text) {
  reshade::log::message(
      reshade::log::level::warning,
      text != nullptr ? text : "[CoD Mouse Fix] (null)");
}

bool EqualAsciiInsensitive(const char* a, const char* b) {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    char ca = *a++;
    char cb = *b++;
    if (ca >= 'A' && ca <= 'Z') ca = static_cast<char>(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = static_cast<char>(cb - 'A' + 'a');
    if (ca != cb) return false;
  }
  return *a == '\0' && *b == '\0';
}

bool FindAndPatchMainExeIAT(
    const char* imported_dll,
    const char* imported_name,
    void* replacement,
    IATHook& hook) {
  if (imported_dll == nullptr || imported_name == nullptr || replacement == nullptr) {
    return false;
  }

  auto* module = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  if (module == nullptr) return false;

  auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(module);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return false;

  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(module + dos->e_lfanew);
  if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

  const auto& directory =
      nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (directory.VirtualAddress == 0u || directory.Size < sizeof(IMAGE_IMPORT_DESCRIPTOR)) {
    return false;
  }

  auto* descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
      module + directory.VirtualAddress);

  for (; descriptor->Name != 0u; ++descriptor) {
    const char* dll_name = reinterpret_cast<const char*>(module + descriptor->Name);
    if (!EqualAsciiInsensitive(dll_name, imported_dll)) continue;
    if (descriptor->OriginalFirstThunk == 0u || descriptor->FirstThunk == 0u) {
      return false;
    }

    auto* name_thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
        module + descriptor->OriginalFirstThunk);
    auto* iat_thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
        module + descriptor->FirstThunk);

    for (; name_thunk->u1.AddressOfData != 0u; ++name_thunk, ++iat_thunk) {
      if (IMAGE_SNAP_BY_ORDINAL(name_thunk->u1.Ordinal)) continue;

      auto* import = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(
          module + static_cast<uintptr_t>(name_thunk->u1.AddressOfData));
      const char* function_name = reinterpret_cast<const char*>(import->Name);
      if (std::strcmp(function_name, imported_name) != 0) continue;

      auto* slot = reinterpret_cast<uintptr_t*>(&iat_thunk->u1.Function);
      const uintptr_t original = *slot;
      const uintptr_t replacement_value = reinterpret_cast<uintptr_t>(replacement);

      DWORD old_protect = 0u;
      if (!VirtualProtect(slot, sizeof(uintptr_t), PAGE_READWRITE, &old_protect)) {
        return false;
      }

      *slot = replacement_value;
      FlushInstructionCache(GetCurrentProcess(), slot, sizeof(uintptr_t));

      DWORD ignored = 0u;
      VirtualProtect(slot, sizeof(uintptr_t), old_protect, &ignored);

      hook.slot = slot;
      hook.original = original;
      hook.replacement = replacement_value;
      return true;
    }
  }

  return false;
}

void RestoreIATHook(IATHook& hook) {
  if (hook.slot == nullptr || hook.original == 0u) {
    hook = {};
    return;
  }

  DWORD old_protect = 0u;
  if (VirtualProtect(hook.slot, sizeof(uintptr_t), PAGE_READWRITE, &old_protect)) {
    // Only undo our own pointer. If another component changed the slot after us,
    // leave its newer hook intact.
    if (*hook.slot == hook.replacement) {
      *hook.slot = hook.original;
      FlushInstructionCache(GetCurrentProcess(), hook.slot, sizeof(uintptr_t));
    }
    DWORD ignored = 0u;
    VirtualProtect(hook.slot, sizeof(uintptr_t), old_protect, &ignored);
  }

  hook = {};
}

HWND GameWindow() {
  return reinterpret_cast<HWND>(
      g_game_hwnd.load(std::memory_order_acquire));
}

bool IsGameForeground() {
  const HWND hwnd = GameWindow();
  return hwnd != nullptr && GetForegroundWindow() == hwnd;
}

bool IsNearClientCenter(HWND hwnd, int x, int y) {
  if (hwnd == nullptr) return false;

  RECT client = {};
  if (!GetClientRect(hwnd, &client)) return false;

  POINT center = {
      (client.left + client.right) / 2,
      (client.top + client.bottom) / 2,
  };
  if (!ClientToScreen(hwnd, &center)) return false;

  const long long dx = static_cast<long long>(x) - center.x;
  const long long dy = static_cast<long long>(y) - center.y;
  return dx >= -kCenterTolerancePixels && dx <= kCenterTolerancePixels
         && dy >= -kCenterTolerancePixels && dy <= kCenterTolerancePixels;
}

bool RelativeCaptureActive() {
  if (!g_enabled.load(std::memory_order_acquire)) return false;
  if (!g_raw_registered.load(std::memory_order_acquire)) return false;
  if (g_overlay_capturing_mouse.load(std::memory_order_acquire)) return false;
  if (!g_anchor_valid.load(std::memory_order_acquire)) return false;
  if (!IsGameForeground()) return false;
  if (g_center_set_streak.load(std::memory_order_acquire)
      < kRecenterStreakRequired) {
    return false;
  }

  const uint64_t last =
      g_last_center_set_tick.load(std::memory_order_acquire);
  const uint64_t now = GetTickCount64();
  return last != 0u && now >= last && (now - last) <= kRelativeModeHoldMs;
}

void SnapshotExistingRawMouseRegistration() {
  g_saved_raw_registration_valid = false;
  g_saved_raw_registration = {};

  UINT count = 0u;
  // With a null buffer Windows may report ERROR_INSUFFICIENT_BUFFER while still
  // returning the required count through puiNumDevices. The count is what matters
  // for this sizing query.
  GetRegisteredRawInputDevices(nullptr, &count, sizeof(RAWINPUTDEVICE));
  if (count == 0u) return;

  std::vector<RAWINPUTDEVICE> devices(count);
  UINT actual = count;
  if (GetRegisteredRawInputDevices(
          devices.data(),
          &actual,
          sizeof(RAWINPUTDEVICE))
      == static_cast<UINT>(-1)) {
    return;
  }

  for (UINT index = 0u; index < actual; ++index) {
    const auto& device = devices[index];
    if (device.usUsagePage == 0x01u && device.usUsage == 0x02u) {
      g_saved_raw_registration = device;
      g_saved_raw_registration_valid = true;
      return;
    }
  }
}

inline HANDLE g_raw_thread = nullptr;
inline DWORD g_raw_thread_id = 0u;
inline HWND g_raw_sink_hwnd = nullptr;

LRESULT CALLBACK RawInputSinkWndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
  if (msg == WM_INPUT) {
    alignas(RAWINPUT) std::array<uint8_t, 512u> storage = {};
    UINT size = static_cast<UINT>(storage.size());
    const UINT result = GetRawInputData(
        reinterpret_cast<HRAWINPUT>(lparam),
        RID_INPUT,
        storage.data(),
        &size,
        sizeof(RAWINPUTHEADER));
    if (result != static_cast<UINT>(-1) && result >= sizeof(RAWINPUTHEADER)) {
      const auto* raw = reinterpret_cast<const RAWINPUT*>(storage.data());
      if (raw->header.dwType == RIM_TYPEMOUSE
          && (raw->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0u) {
        if (raw->data.mouse.lLastX != 0) {
          g_raw_total_x.fetch_add(static_cast<int64_t>(raw->data.mouse.lLastX), std::memory_order_relaxed);
        }
        if (raw->data.mouse.lLastY != 0) {
          g_raw_total_y.fetch_add(static_cast<int64_t>(raw->data.mouse.lLastY), std::memory_order_relaxed);
        }
      }
    }
    return 0;
  }
  return DefWindowProcW(hwnd, msg, wparam, lparam);
}

DWORD WINAPI RawInputThreadProc(LPVOID) {
  WNDCLASSEXW wc = {};
  wc.cbSize = sizeof(wc);
  wc.lpfnWndProc = &RawInputSinkWndProc;
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpszClassName = L"RenoDX.CODMW2_32.RawInputSink";
  RegisterClassExW(&wc);

  HWND sink = CreateWindowExW(
      0u, wc.lpszClassName, L"", 0u, 0, 0, 0, 0, HWND_MESSAGE, nullptr, wc.hInstance, nullptr);
  if (sink == nullptr) return 0u;
  g_raw_sink_hwnd = sink;

  RAWINPUTDEVICE mouse = {};
  mouse.usUsagePage = 0x01u;
  mouse.usUsage = 0x02u;
  mouse.dwFlags = RIDEV_INPUTSINK;
  mouse.hwndTarget = sink;
  if (!RegisterRawInputDevices(&mouse, 1u, sizeof(mouse))) {
    DestroyWindow(sink);
    g_raw_sink_hwnd = nullptr;
    return 0u;
  }

  g_raw_registered.store(true, std::memory_order_release);
  MSG msg = {};
  while (GetMessageW(&msg, nullptr, 0u, 0u) > 0) {
    DispatchMessageW(&msg);
  }

  RAWINPUTDEVICE remove = {};
  remove.usUsagePage = 0x01u;
  remove.usUsage = 0x02u;
  remove.dwFlags = RIDEV_REMOVE;
  remove.hwndTarget = nullptr;
  RegisterRawInputDevices(&remove, 1u, sizeof(remove));

  DestroyWindow(sink);
  g_raw_sink_hwnd = nullptr;
  g_raw_registered.store(false, std::memory_order_release);
  return 0u;
}

bool RegisterRawMouse(HWND hwnd) {
  if (hwnd == nullptr) return false;
  if (g_raw_thread != nullptr) {
    g_registered_hwnd = hwnd;
    return true;
  }

  SnapshotExistingRawMouseRegistration();
  g_raw_thread = CreateThread(
      nullptr,
      256u * 1024u,
      &RawInputThreadProc,
      nullptr,
      STACK_SIZE_PARAM_IS_A_RESERVATION,
      &g_raw_thread_id);
  if (g_raw_thread == nullptr) return false;

  g_registered_hwnd = hwnd;
  return true;
}

void RestoreRawMouseRegistration() {
  if (g_raw_thread != nullptr) {
    if (g_raw_thread_id != 0u) {
      PostThreadMessageW(g_raw_thread_id, WM_QUIT, 0u, 0u);
    }
    WaitForSingleObject(g_raw_thread, 1000u);
    CloseHandle(g_raw_thread);
    g_raw_thread = nullptr;
    g_raw_thread_id = 0u;
  }
  g_raw_registered.store(false, std::memory_order_release);

  if (g_saved_raw_registration_valid) {
    RegisterRawInputDevices(
        &g_saved_raw_registration,
        1u,
        sizeof(g_saved_raw_registration));
  }

  g_registered_hwnd = nullptr;
  g_saved_raw_registration_valid = false;
  g_saved_raw_registration = {};
}

void ProcessRawInput(HRAWINPUT handle) {
  if (handle == nullptr) return;

  alignas(RAWINPUT) std::array<uint8_t, 512u> storage = {};
  UINT size = static_cast<UINT>(storage.size());
  const UINT result = GetRawInputData(
      handle,
      RID_INPUT,
      storage.data(),
      &size,
      sizeof(RAWINPUTHEADER));
  if (result == static_cast<UINT>(-1) || result < sizeof(RAWINPUTHEADER)) return;

  const auto* raw = reinterpret_cast<const RAWINPUT*>(storage.data());
  if (raw->header.dwType != RIM_TYPEMOUSE) return;

  const RAWMOUSE& mouse = raw->data.mouse;
  if ((mouse.usFlags & MOUSE_MOVE_ABSOLUTE) != 0u) {
    // Standard gaming mice report relative movement. Ignore absolute devices
    // rather than guessing a coordinate transform (touch/tablet/light-gun).
    return;
  }

  if (mouse.lLastX != 0) {
    g_raw_total_x.fetch_add(
        static_cast<int64_t>(mouse.lLastX),
        std::memory_order_relaxed);
  }
  if (mouse.lLastY != 0) {
    g_raw_total_y.fetch_add(
        static_cast<int64_t>(mouse.lLastY),
        std::memory_order_relaxed);
  }
}

void ConsumeDroppedInputMessage(const MSG& message) {
  if (message.message == WM_INPUT) {
    ProcessRawInput(reinterpret_cast<HRAWINPUT>(message.lParam));
    // Foreground WM_INPUT cleanup normally happens through DefWindowProc after
    // DispatchMessage. We intentionally consume this message, so perform that
    // cleanup here.
    if (message.hwnd != nullptr) {
      DefWindowProcA(
          message.hwnd,
          message.message,
          message.wParam,
          message.lParam);
    }
  }
  // WM_MOUSEMOVE is intentionally discarded in relative gameplay mode. Its
  // movement is already represented by the accumulated WM_INPUT deltas.
}

bool IsMovementOnlyMessage(const MSG& message) {
  return message.message == WM_INPUT || message.message == WM_MOUSEMOVE;
}

BOOL WINAPI HookGetCursorPos(LPPOINT point) {
  if (point == nullptr || !RelativeCaptureActive()) {
    return g_original_get_cursor_pos != nullptr
               ? g_original_get_cursor_pos(point)
               : FALSE;
  }

  const int64_t dx =
      g_raw_total_x.load(std::memory_order_relaxed)
      - g_raw_base_x.load(std::memory_order_relaxed);
  const int64_t dy =
      g_raw_total_y.load(std::memory_order_relaxed)
      - g_raw_base_y.load(std::memory_order_relaxed);

  constexpr int64_t kMaximumVirtualDelta = 32767;
  const int64_t safe_dx = std::clamp(
      dx,
      -kMaximumVirtualDelta,
      kMaximumVirtualDelta);
  const int64_t safe_dy = std::clamp(
      dy,
      -kMaximumVirtualDelta,
      kMaximumVirtualDelta);

  point->x = static_cast<LONG>(
      static_cast<int64_t>(g_anchor_x.load(std::memory_order_relaxed)) + safe_dx);
  point->y = static_cast<LONG>(
      static_cast<int64_t>(g_anchor_y.load(std::memory_order_relaxed)) + safe_dy);
  return TRUE;
}

BOOL WINAPI HookSetCursorPos(int x, int y) {
  const HWND hwnd = GameWindow();
  const uint64_t now = GetTickCount64();

  if (g_enabled.load(std::memory_order_acquire)
      && hwnd != nullptr
      && GetForegroundWindow() == hwnd
      && IsNearClientCenter(hwnd, x, y)) {
    const uint64_t previous_tick =
        g_last_center_set_tick.load(std::memory_order_relaxed);
    const long previous_x = g_last_center_x.load(std::memory_order_relaxed);
    const long previous_y = g_last_center_y.load(std::memory_order_relaxed);

    const bool close_to_previous =
        previous_tick != 0u
        && now >= previous_tick
        && (now - previous_tick) <= kRecenterSequenceGapMs
        && (static_cast<long long>(x) - previous_x) >= -4
        && (static_cast<long long>(x) - previous_x) <= 4
        && (static_cast<long long>(y) - previous_y) >= -4
        && (static_cast<long long>(y) - previous_y) <= 4;

    uint32_t streak = close_to_previous
                          ? g_center_set_streak.load(std::memory_order_relaxed) + 1u
                          : 1u;
    streak = std::min<uint32_t>(streak, 1000u);

    g_center_set_streak.store(streak, std::memory_order_release);
    g_last_center_set_tick.store(now, std::memory_order_release);
    g_last_center_x.store(x, std::memory_order_relaxed);
    g_last_center_y.store(y, std::memory_order_relaxed);
    g_anchor_x.store(x, std::memory_order_relaxed);
    g_anchor_y.store(y, std::memory_order_relaxed);
    g_anchor_valid.store(true, std::memory_order_release);

    // A recenter marks the exact point at which the native engine considers all
    // prior movement consumed. Preserve that behavior with raw cumulative totals.
    g_raw_base_x.store(
        g_raw_total_x.load(std::memory_order_relaxed),
        std::memory_order_relaxed);
    g_raw_base_y.store(
        g_raw_total_y.load(std::memory_order_relaxed),
        std::memory_order_relaxed);

    if (streak >= kRecenterStreakRequired
        && !g_logged_capture.exchange(true, std::memory_order_acq_rel)) {
      LogInfo(
          "[CoD4 Raw Input] Relative gameplay capture detected; movement is now sourced from WM_INPUT while WaW keeps its native sensitivity/ADS math.");
    }
  } else if (hwnd != nullptr && GetForegroundWindow() != hwnd) {
    g_center_set_streak.store(0u, std::memory_order_release);
    g_anchor_valid.store(false, std::memory_order_release);
  }

  return g_original_set_cursor_pos != nullptr
             ? g_original_set_cursor_pos(x, y)
             : FALSE;
}

BOOL WINAPI HookPeekMessageA(
    LPMSG message,
    HWND hwnd,
    UINT min_filter,
    UINT max_filter,
    UINT remove_message) {
  if (g_original_peek_message_a == nullptr) return FALSE;

  const BOOL first = g_original_peek_message_a(
      message,
      hwnd,
      min_filter,
      max_filter,
      remove_message);

  if (!first
      || message == nullptr
      || (remove_message & PM_REMOVE) == 0u
      || min_filter != 0u
      || max_filter != 0u
      || !RelativeCaptureActive()) {
    return first;
  }

  if (!IsMovementOnlyMessage(*message)) return first;

  ConsumeDroppedInputMessage(*message);

  for (uint32_t drained = 1u;
       drained < kMaxInputMessagesDrainedPerCall;
       ++drained) {
    MSG next = {};
    if (!g_original_peek_message_a(
            &next,
            hwnd,
            0u,
            0u,
            PM_REMOVE)) {
      return FALSE;
    }

    if (!IsMovementOnlyMessage(next)) {
      *message = next;
      return TRUE;
    }

    ConsumeDroppedInputMessage(next);
  }

  // Leave any remaining queue entries for the next engine pump iteration rather
  // than spending unbounded time inside one call.
  return FALSE;
}

BOOL WINAPI HookGetMessageA(
    LPMSG message,
    HWND hwnd,
    UINT min_filter,
    UINT max_filter) {
  if (g_original_get_message_a == nullptr) return -1;

  const BOOL first = g_original_get_message_a(
      message,
      hwnd,
      min_filter,
      max_filter);

  if (first <= 0
      || message == nullptr
      || min_filter != 0u
      || max_filter != 0u
      || !RelativeCaptureActive()
      || !IsMovementOnlyMessage(*message)) {
    return first;
  }

  ConsumeDroppedInputMessage(*message);

  // A classic idTech/CoD pump often does PeekMessage(PM_NOREMOVE) followed by
  // GetMessage. After consuming the mouse burst, never block here waiting for a
  // non-mouse message: drain with the original PeekMessage and return WM_NULL if
  // the queue becomes empty so the engine can continue its frame.
  for (uint32_t drained = 1u;
       drained < kMaxInputMessagesDrainedPerCall;
       ++drained) {
    MSG next = {};
    if (g_original_peek_message_a == nullptr
        || !g_original_peek_message_a(
            &next,
            hwnd,
            0u,
            0u,
            PM_REMOVE)) {
      *message = {};
      message->hwnd = GameWindow();
      message->message = WM_NULL;
      return TRUE;
    }

    if (next.message == WM_QUIT) {
      *message = next;
      return FALSE;
    }

    if (!IsMovementOnlyMessage(next)) {
      *message = next;
      return TRUE;
    }

    ConsumeDroppedInputMessage(next);
  }

  *message = {};
  message->hwnd = GameWindow();
  message->message = WM_NULL;
  return TRUE;
}

bool InstallHooks() {
  if (g_hooks_installed.load(std::memory_order_acquire)) return true;

  const bool got_cursor = FindAndPatchMainExeIAT(
      "user32.dll",
      "GetCursorPos",
      reinterpret_cast<void*>(&HookGetCursorPos),
      g_get_cursor_hook);
  if (got_cursor) {
    g_original_get_cursor_pos = reinterpret_cast<GetCursorPosFn>(
        g_get_cursor_hook.original);
  }

  const bool set_cursor = FindAndPatchMainExeIAT(
      "user32.dll",
      "SetCursorPos",
      reinterpret_cast<void*>(&HookSetCursorPos),
      g_set_cursor_hook);
  if (set_cursor) {
    g_original_set_cursor_pos = reinterpret_cast<SetCursorPosFn>(
        g_set_cursor_hook.original);
  }

  const bool complete = got_cursor && set_cursor;
  if (!complete) {
    RestoreIATHook(g_set_cursor_hook);
    RestoreIATHook(g_get_cursor_hook);
    g_original_get_cursor_pos = nullptr;
    g_original_set_cursor_pos = nullptr;

    if (!g_logged_install_failure.exchange(true, std::memory_order_acq_rel)) {
      LogWarning(
          "[MW2 x86 Raw Input] Could not find stock user32 IAT entries (GetCursorPos/SetCursorPos); Raw Input left disabled.");
    }
    return false;
  }

  g_hooks_installed.store(true, std::memory_order_release);
  LogInfo(
      "[MW2 x86 Raw Input] Cursor hooks installed with dedicated HWND_MESSAGE raw-input sink thread.");
  return true;
}

void SetEnabled(bool enabled) {
  g_enabled.store(enabled, std::memory_order_release);
  if (!enabled) {
    g_center_set_streak.store(0u, std::memory_order_release);
    g_anchor_valid.store(false, std::memory_order_release);
  }
}

void Update(HWND hwnd, bool enabled, bool overlay_capturing_mouse) {
  SetEnabled(enabled);

  const bool previous_overlay_state =
      g_overlay_capturing_mouse.exchange(
          overlay_capturing_mouse,
          std::memory_order_acq_rel);

  // Do not carry mouse motion accumulated while the ReShade UI was open back
  // into gameplay. Re-anchor the raw-delta bridge on both overlay transitions.
  if (previous_overlay_state != overlay_capturing_mouse) {
    const int64_t total_x = g_raw_total_x.load(std::memory_order_relaxed);
    const int64_t total_y = g_raw_total_y.load(std::memory_order_relaxed);
    g_raw_base_x.store(total_x, std::memory_order_relaxed);
    g_raw_base_y.store(total_y, std::memory_order_relaxed);
    g_anchor_valid.store(false, std::memory_order_release);
    g_center_set_streak.store(0u, std::memory_order_release);
  }

  const uintptr_t previous_hwnd =
      g_game_hwnd.exchange(
          reinterpret_cast<uintptr_t>(hwnd),
          std::memory_order_acq_rel);

  if (!enabled || hwnd == nullptr) {
    if (g_raw_thread != nullptr) {
      RestoreRawMouseRegistration();
    }
    return;
  }

  if (!InstallHooks()) return;

  if (g_raw_thread == nullptr
      || previous_hwnd != reinterpret_cast<uintptr_t>(hwnd)
      || g_registered_hwnd != hwnd) {
    if (g_raw_thread == nullptr) {
      if (!RegisterRawMouse(hwnd)) {
        LogWarning(
            "[MW2 x86 Raw Input] Could not start raw-input sink thread; native mouse path remains active.");
        return;
      }
    } else {
      g_registered_hwnd = hwnd;
    }

    g_raw_total_x.store(0, std::memory_order_relaxed);
    g_raw_total_y.store(0, std::memory_order_relaxed);
    g_raw_base_x.store(0, std::memory_order_relaxed);
    g_raw_base_y.store(0, std::memory_order_relaxed);
    g_anchor_valid.store(false, std::memory_order_release);
    g_center_set_streak.store(0u, std::memory_order_release);
  }
}

void Shutdown() {
  g_enabled.store(false, std::memory_order_release);
  g_overlay_capturing_mouse.store(false, std::memory_order_release);
  g_center_set_streak.store(0u, std::memory_order_release);
  g_anchor_valid.store(false, std::memory_order_release);

  RestoreRawMouseRegistration();

  RestoreIATHook(g_get_message_hook);
  RestoreIATHook(g_peek_message_hook);
  RestoreIATHook(g_set_cursor_hook);
  RestoreIATHook(g_get_cursor_hook);

  g_original_get_cursor_pos = nullptr;
  g_original_set_cursor_pos = nullptr;
  g_original_peek_message_a = nullptr;
  g_original_get_message_a = nullptr;
  g_hooks_installed.store(false, std::memory_order_release);
  g_game_hwnd.store(0u, std::memory_order_release);
}

}  // namespace cod_high_polling_mouse

namespace mw2_plutonium_mouse_fix {

using SetThreadExecutionStateFn = EXECUTION_STATE(WINAPI*)(EXECUTION_STATE);

struct IATHook {
  uintptr_t* slot = nullptr;
  uintptr_t original = 0u;
  uintptr_t replacement = 0u;
};

inline std::atomic<bool> g_enabled{true};
inline std::atomic<bool> g_installed{false};
inline std::atomic<bool> g_logged_suppression{false};
inline SetThreadExecutionStateFn g_original_set_thread_execution_state = nullptr;
inline IATHook g_hook = {};

bool EqualAsciiInsensitive(const char* a, const char* b) {
  if (a == nullptr || b == nullptr) return false;
  while (*a != '\0' && *b != '\0') {
    char ca = *a++;
    char cb = *b++;
    if (ca >= 'A' && ca <= 'Z') ca = static_cast<char>(ca - 'A' + 'a');
    if (cb >= 'A' && cb <= 'Z') cb = static_cast<char>(cb - 'A' + 'a');
    if (ca != cb) return false;
  }
  return *a == '\0' && *b == '\0';
}

bool PatchMainExeIAT(
    const char* imported_dll,
    const char* imported_name,
    void* replacement,
    IATHook& hook) {
  if (imported_dll == nullptr || imported_name == nullptr || replacement == nullptr) {
    return false;
  }

  auto* module = reinterpret_cast<uint8_t*>(GetModuleHandleW(nullptr));
  if (module == nullptr) return false;

  auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(module);
  if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return false;

  auto* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(module + dos->e_lfanew);
  if (nt->Signature != IMAGE_NT_SIGNATURE) return false;

  const auto& directory =
      nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
  if (directory.VirtualAddress == 0u
      || directory.Size < sizeof(IMAGE_IMPORT_DESCRIPTOR)) {
    return false;
  }

  auto* descriptor = reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(
      module + directory.VirtualAddress);

  for (; descriptor->Name != 0u; ++descriptor) {
    const char* dll_name = reinterpret_cast<const char*>(module + descriptor->Name);
    if (!EqualAsciiInsensitive(dll_name, imported_dll)) continue;
    if (descriptor->OriginalFirstThunk == 0u || descriptor->FirstThunk == 0u) {
      return false;
    }

    auto* name_thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
        module + descriptor->OriginalFirstThunk);
    auto* iat_thunk = reinterpret_cast<IMAGE_THUNK_DATA*>(
        module + descriptor->FirstThunk);

    for (; name_thunk->u1.AddressOfData != 0u; ++name_thunk, ++iat_thunk) {
      if (IMAGE_SNAP_BY_ORDINAL(name_thunk->u1.Ordinal)) continue;

      auto* import = reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(
          module + static_cast<uintptr_t>(name_thunk->u1.AddressOfData));
      if (std::strcmp(reinterpret_cast<const char*>(import->Name), imported_name) != 0) {
        continue;
      }

      auto* slot = reinterpret_cast<uintptr_t*>(&iat_thunk->u1.Function);
      const uintptr_t original = *slot;
      const uintptr_t replacement_value = reinterpret_cast<uintptr_t>(replacement);

      DWORD old_protect = 0u;
      if (!VirtualProtect(slot, sizeof(uintptr_t), PAGE_READWRITE, &old_protect)) {
        return false;
      }

      *slot = replacement_value;
      FlushInstructionCache(GetCurrentProcess(), slot, sizeof(uintptr_t));
      DWORD ignored = 0u;
      VirtualProtect(slot, sizeof(uintptr_t), old_protect, &ignored);

      hook.slot = slot;
      hook.original = original;
      hook.replacement = replacement_value;
      return true;
    }
  }

  return false;
}

void RestoreHook() {
  if (g_hook.slot != nullptr && g_hook.original != 0u) {
    DWORD old_protect = 0u;
    if (VirtualProtect(
            g_hook.slot,
            sizeof(uintptr_t),
            PAGE_READWRITE,
            &old_protect)) {
      if (*g_hook.slot == g_hook.replacement) {
        *g_hook.slot = g_hook.original;
        FlushInstructionCache(
            GetCurrentProcess(),
            g_hook.slot,
            sizeof(uintptr_t));
      }
      DWORD ignored = 0u;
      VirtualProtect(g_hook.slot, sizeof(uintptr_t), old_protect, &ignored);
    }
  }

  g_hook = {};
  g_original_set_thread_execution_state = nullptr;
  g_installed.store(false, std::memory_order_release);
}

bool IsT4PerMessageExecutionStateCaller(uintptr_t caller) {
  if (caller < 8u || g_hook.slot == nullptr) return false;

  // Retail T4 emits:
  //   6A 02                push ES_DISPLAY_REQUIRED
  //   FF 15 xx xx xx xx    call dword ptr [SetThreadExecutionState IAT]
  // Match the instruction bytes and require the indirect-call operand to point
  // at the exact IAT slot we hooked. This survives T4 executables whose image
  // layout differs while avoiding unrelated SetThreadExecutionState calls.
  const auto* code = reinterpret_cast<const uint8_t*>(caller);
  if (code[-8] != 0x6Au || code[-7] != 0x02u
      || code[-6] != 0xFFu || code[-5] != 0x15u) {
    return false;
  }

  uintptr_t called_slot = 0u;
  std::memcpy(&called_slot, code - 4, sizeof(uint32_t));
  return called_slot == reinterpret_cast<uintptr_t>(g_hook.slot);
}

EXECUTION_STATE WINAPI HookSetThreadExecutionState(EXECUTION_STATE flags) {
  if (g_enabled.load(std::memory_order_acquire)) {
    const uintptr_t caller = reinterpret_cast<uintptr_t>(_ReturnAddress());

    const bool t4_display_required =
        flags == ES_DISPLAY_REQUIRED
        || flags == (ES_CONTINUOUS | ES_DISPLAY_REQUIRED);

    if (t4_display_required && IsT4PerMessageExecutionStateCaller(caller)) {
      if (!g_logged_suppression.exchange(true, std::memory_order_acq_rel)) {
        reshade::log::message(
            reshade::log::level::info,
            "[MW2 x86 Mouse Input Fix] Plutonium-style fix active: skipping the per-window-message SetThreadExecutionState call.");
      }

      // The stock caller ignores the return value. Return a non-zero execution
      // state to preserve successful-call semantics without entering kernel32.
      return flags != 0u ? flags : ES_DISPLAY_REQUIRED;
    }
  }

  return g_original_set_thread_execution_state != nullptr
             ? g_original_set_thread_execution_state(flags)
             : static_cast<EXECUTION_STATE>(0u);
}

bool Install() {
  if (g_installed.load(std::memory_order_acquire)) return true;

  if (!PatchMainExeIAT(
          "kernel32.dll",
          "SetThreadExecutionState",
          reinterpret_cast<void*>(&HookSetThreadExecutionState),
          g_hook)) {
    reshade::log::message(
        reshade::log::level::warning,
        "[MW2 x86 Mouse Input Fix] Could not hook the main EXE SetThreadExecutionState import; Plutonium-style mouse fix unavailable.");
    return false;
  }

  g_original_set_thread_execution_state =
      reinterpret_cast<SetThreadExecutionStateFn>(g_hook.original);
  g_installed.store(true, std::memory_order_release);

  reshade::log::message(
      reshade::log::level::info,
      "[MW2 x86 Mouse Input Fix] T4 fix_mouse_lag-style hook installed; per-message execution-state call will be signature-matched at runtime.");
  return true;
}

void SetEnabled(bool enabled) {
  g_enabled.store(enabled, std::memory_order_release);
}

void Update(bool enabled) {
  g_enabled.store(enabled, std::memory_order_release);
  if (enabled) Install();
}

void Shutdown() {
  g_enabled.store(false, std::memory_order_release);
  RestoreHook();
}

}  // namespace mw2_plutonium_mouse_fix

float cod_high_polling_mouse_fix = 1.f;
float mw2_mouse_input_fix = 1.f;

// Track the ReShade overlay through the add-on API instead of calling
// ImGui::GetCurrentContext() from Present. The RenoDX target does not export
// that ImGui symbol, which caused an lld-link failure in the full-smoothness
// builds. Returning false preserves ReShade's normal open/close behavior.
std::atomic<bool> g_reshade_overlay_open{false};

bool OnReShadeOpenOverlay(
    reshade::api::effect_runtime* runtime,
    bool open,
    reshade::api::input_source source) {
  (void)runtime;
  (void)source;
  g_reshade_overlay_open.store(open, std::memory_order_release);
  return false;
}

#define UpgradeRTVReplaceShader(value)       \
  {                                          \
      value,                                 \
      {                                      \
          .crc32 = value,                    \
          .code = __##value,                 \
          .on_draw = [](auto* cmd_list) {                                                             \
            auto rtvs = renodx::utils::swapchain::GetRenderTargets(cmd_list);                         \
            bool changed = false;                                                                     \
            for (auto rtv : rtvs) {                                                                   \
              changed |= renodx::mods::swapchain::ActivateCloneHotSwap(cmd_list->get_device(), rtv);   \
            }                                                                                         \
            if (changed) {                                                                            \
              renodx::mods::swapchain::FlushDescriptors(cmd_list);                                    \
              renodx::mods::swapchain::RewriteRenderTargets(cmd_list, rtvs.size(), rtvs.data(), {0}); \
            }                                                                                         \
            return true; }, \
      },                                     \
  }

#define UpgradeRTVShader(value)              \
  {                                          \
      value,                                 \
      {                                      \
          .crc32 = value,                    \
          .on_draw = [](auto* cmd_list) {                                                           \
            auto rtvs = renodx::utils::swapchain::GetRenderTargets(cmd_list);                       \
            bool changed = false;                                                                   \
            for (auto rtv : rtvs) {                                                                 \
              changed |= renodx::mods::swapchain::ActivateCloneHotSwap(cmd_list->get_device(), rtv); \
            }                                                                                       \
            if (changed) {                                                                          \
              renodx::mods::swapchain::FlushDescriptors(cmd_list);                                  \
              renodx::mods::swapchain::RewriteRenderTargets(cmd_list, rtvs.size(), rtvs.data(), {0});      \
            }                                                                                       \
            return true; }, \
      },                                     \
  }
renodx::mods::shader::CustomShaders custom_shaders = {
// CustomShaderEntry(0x00000000),
// CustomSwapchainShader(0x00000000),
// BypassShaderEntry(0x00000000),
#ifdef __ALL_CUSTOM_SHADERS
    __ALL_CUSTOM_SHADERS,
#endif

};

ShaderInjectData shader_injection;

float current_settings_mode = 0;
float force_windowed_borderless = 0.f;

constexpr float TONE_MAP_TYPE_VANILLA = 0.f;
constexpr float TONE_MAP_TYPE_RENODRT = 3.f;
constexpr float TONE_MAP_TYPE_PSYCHOV24 = 24.f;
constexpr float TONE_MAP_TYPE_PSYCHOV35 = 35.f;
constexpr float TONE_MAP_TYPE_PRISM = 31.f;

inline bool IsCustomToneMapperEnabled() {
  return shader_injection.tone_map_type != TONE_MAP_TYPE_VANILLA;
}

inline bool IsRenoDRTEnabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_RENODRT;
}

inline bool IsPsychoV24Enabled() {
  return shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV24;
}

void ApplySwapChainEncoding(float value) {
  const bool is_hdr10 = value == 4.f;

  renodx::mods::swapchain::SetUseHDR10(is_hdr10);
  renodx::mods::swapchain::use_resize_buffer = value < 4.f;
  shader_injection.swap_chain_encoding_color_space = is_hdr10 ? 1.f : 0.f;
}

// ============================================================================
// D3D9 cloned-resource copy/readback fix
// ============================================================================
//
// ReShade reports IDirect3DDevice9::GetRenderTargetData through copy_resource.
// It reports UpdateSurface/StretchRect through copy_texture_region, and some
// StretchRect/MSAA paths through resolve_texture_region.
//
// The game may create an 8-bit system-memory surface and read an upgraded
// R16G16B16A16_FLOAT scene/swapchain clone into it. D3D9 cannot directly copy
// between those different formats. The original call can therefore fail and
// leave the destination black or unchanged.
//
// This handler:
//   1. Chains GPU copies through matching RenoDX clones when both sides have one.
//   2. For a float16 -> 8-bit CPU readback, first reads the float clone into a
//      matching CPU-visible float16 staging surface.
//   3. Converts that staging image into the game's original 8-bit destination.
//   4. Returns true only after fully replacing the incompatible original copy.
//
// The CPU fallback is intentionally restricted to D3D9, full-surface copies,
// equal dimensions, R16G16B16A16_FLOAT sources and common 32-bit SDR formats.

constexpr bool DX9_READBACK_FIX_ENABLED = true;

// Primary path: convert the live FP16 clone into the game's original 8-bit
// render target entirely on the D3D9 GPU immediately before a readback.
constexpr bool DX9_READBACK_GPU_BLIT_ENABLED = true;

// Safety net for unusual DX9 surfaces that cannot be sampled/rendered by the
// native blit path. This retains the known-working CPU behavior, but should not
// be reached for ordinary render-target readbacks.
constexpr bool DX9_READBACK_CPU_FALLBACK_ENABLED = true;

// RenoDX's scRGB/HDR clone is normally linear. Enable this to hand the game a
// conventional SDR/screenshot-like nonlinear representation.
constexpr bool DX9_READBACK_ENCODE_SRGB = true;

// Preserve the source alpha by default. Change to true only if the game's
// readback consumer requires an opaque X8/A8 surface.
constexpr bool DX9_READBACK_FORCE_OPAQUE_ALPHA = false;

thread_local bool g_inside_dx9_replacement_copy = false;

uint32_t g_dx9_readback_success_logs = 0;
uint32_t g_dx9_readback_failure_logs = 0;
uint32_t g_dx9_chain_logs = 0;
uint32_t g_dx9_gpu_blit_success_logs = 0;
uint32_t g_dx9_gpu_blit_failure_logs = 0;

struct DX9NativeReadbackBlitCache {
  reshade::api::device* device = nullptr;
  IDirect3DPixelShader9* pixel_shader = nullptr;
  IDirect3DStateBlock9* state_block = nullptr;
  IDirect3DTexture9* sampling_texture = nullptr;
  uint32_t sampling_width = 0u;
  uint32_t sampling_height = 0u;
};

std::mutex g_dx9_native_readback_mutex;
DX9NativeReadbackBlitCache g_dx9_native_readback_cache;

struct ScopedDX9ReplacementCopy {
  ScopedDX9ReplacementCopy() { g_inside_dx9_replacement_copy = true; }
  ~ScopedDX9ReplacementCopy() { g_inside_dx9_replacement_copy = false; }

  ScopedDX9ReplacementCopy(const ScopedDX9ReplacementCopy&) = delete;
  ScopedDX9ReplacementCopy& operator=(const ScopedDX9ReplacementCopy&) = delete;
};

struct DX9CopyEndpoint {
  reshade::api::resource input = {0u};
  reshade::api::resource original = {0u};
  reshade::api::resource clone = {0u};

  reshade::api::resource_desc input_desc = {};
  reshade::api::resource_desc original_desc = {};
  reshade::api::resource_desc clone_desc = {};

  bool has_live_tracking = false;
  bool has_clone = false;
  bool input_is_clone = false;
  bool clone_enabled = false;
};

bool IsTextureResource(const reshade::api::resource_desc& desc) {
  return desc.type == reshade::api::resource_type::surface
         || desc.type == reshade::api::resource_type::texture_1d
         || desc.type == reshade::api::resource_type::texture_2d
         || desc.type == reshade::api::resource_type::texture_3d;
}

bool SameTextureExtent(const reshade::api::resource_desc& left,
                       const reshade::api::resource_desc& right) {
  if (!IsTextureResource(left) || !IsTextureResource(right)) return false;

  return left.texture.width == right.texture.width
         && left.texture.height == right.texture.height
         && left.texture.depth_or_layers == right.texture.depth_or_layers;
}

bool ExactCopyCompatible(const reshade::api::resource_desc& source_desc,
                         const reshade::api::resource_desc& dest_desc) {
  if (source_desc.type != dest_desc.type) return false;
  if (!SameTextureExtent(source_desc, dest_desc)) return false;

  return source_desc.texture.format == dest_desc.texture.format
         && source_desc.texture.levels == dest_desc.texture.levels
         && source_desc.texture.samples == dest_desc.texture.samples;
}

DX9CopyEndpoint ResolveDX9CopyEndpoint(
    reshade::api::device* device,
    reshade::api::resource input) {
  DX9CopyEndpoint endpoint = {};
  endpoint.input = input;
  endpoint.original = input;

  if (device == nullptr || input.handle == 0u) return endpoint;

  endpoint.input_desc =
      renodx::utils::resource::GetResourceDesc(device, input);
  endpoint.original_desc = endpoint.input_desc;

  endpoint.has_live_tracking =
      renodx::utils::resource::GetLiveResourceInfo(
          input,
          [&](const renodx::utils::resource::ResourceInfo& info) {
            endpoint.original =
                info.resource.handle != 0u ? info.resource : input;
            endpoint.original_desc =
                info.desc.type != reshade::api::resource_type::unknown
                    ? info.desc
                    : endpoint.input_desc;

            endpoint.clone = info.clone;
            endpoint.clone_desc = info.clone_desc;
            endpoint.has_clone =
                info.clone.handle != 0u
                && info.clone_desc.type
                       != reshade::api::resource_type::unknown;
            endpoint.input_is_clone = info.is_clone;
            endpoint.clone_enabled = info.clone_enabled;
          });

  // RenoDX generally tracks the parent/original entry. If ReShade gives this
  // callback the clone handle itself, locate the parent whose clone matches it.
  //
  // PERFORMANCE: the old condition scanned the complete tracked-resource list for
  // every ordinary non-cloned D3D9 surface because has_clone was false. RenoDX
  // clones created by these BO1 upgrade rules are R16G16B16A16_FLOAT, so only a
  // float16 input can plausibly be a clone handle that needs the reverse lookup.
  // Original B8G8R8A8_UNORM/R16G16B16A16_UNORM resources still use the direct
  // GetLiveResourceInfo path above and keep the exact same cloning behavior.
  const bool may_be_clone_handle =
      endpoint.input_desc.type != reshade::api::resource_type::unknown
      && endpoint.input_desc.texture.format
             == reshade::api::format::r16g16b16a16_float;

  if (may_be_clone_handle
      && (!endpoint.has_clone || endpoint.input_is_clone)) {
    bool found_parent = false;
    renodx::utils::resource::ForEachResourceInfo(
        [&](const renodx::utils::resource::ResourceInfo& info) {
          if (found_parent) return;
          if (info.destroyed || info.clone.handle != input.handle) return;

          found_parent = true;
          endpoint.has_live_tracking = true;
          endpoint.input_is_clone = true;
          endpoint.original = info.resource;
          endpoint.original_desc = info.desc;
          endpoint.clone = input;
          endpoint.clone_desc =
              info.clone_desc.type != reshade::api::resource_type::unknown
                  ? info.clone_desc
                  : endpoint.input_desc;
          endpoint.has_clone = true;
          endpoint.clone_enabled = info.clone_enabled;
        });
  }

  return endpoint;
}

reshade::api::resource SelectCloneForCopy(const DX9CopyEndpoint& endpoint) {
  if (endpoint.has_clone && endpoint.clone.handle != 0u) {
    return endpoint.clone;
  }
  return endpoint.input;
}

reshade::api::resource_desc SelectCloneDescForCopy(
    const DX9CopyEndpoint& endpoint) {
  if (endpoint.has_clone
      && endpoint.clone_desc.type
             != reshade::api::resource_type::unknown) {
    return endpoint.clone_desc;
  }
  return endpoint.input_desc;
}

bool IsFloat16RGBA(reshade::api::format format) {
  return format == reshade::api::format::r16g16b16a16_float;
}

bool IsSupportedSDRReadbackFormat(reshade::api::format format) {
  switch (format) {
    case reshade::api::format::b8g8r8a8_unorm:
    case reshade::api::format::b8g8r8a8_unorm_srgb:
    case reshade::api::format::b8g8r8x8_unorm:
    case reshade::api::format::b8g8r8x8_unorm_srgb:
    case reshade::api::format::r8g8b8a8_unorm:
    case reshade::api::format::r8g8b8a8_unorm_srgb:
    case reshade::api::format::r8g8b8x8_unorm:
    case reshade::api::format::r8g8b8x8_unorm_srgb:
      return true;
    default:
      return false;
  }
}

bool IsBGRAReadbackFormat(reshade::api::format format) {
  switch (format) {
    case reshade::api::format::b8g8r8a8_unorm:
    case reshade::api::format::b8g8r8a8_unorm_srgb:
    case reshade::api::format::b8g8r8x8_unorm:
    case reshade::api::format::b8g8r8x8_unorm_srgb:
      return true;
    default:
      return false;
  }
}

bool IsX8ReadbackFormat(reshade::api::format format) {
  switch (format) {
    case reshade::api::format::b8g8r8x8_unorm:
    case reshade::api::format::b8g8r8x8_unorm_srgb:
    case reshade::api::format::r8g8b8x8_unorm:
    case reshade::api::format::r8g8b8x8_unorm_srgb:
      return true;
    default:
      return false;
  }
}

bool IsCPUVisibleReadbackHeap(reshade::api::memory_heap heap) {
  return heap == reshade::api::memory_heap::gpu_to_cpu
         || heap == reshade::api::memory_heap::cpu_only;
}

float HalfToFloat(uint16_t value) {
  const uint32_t sign = (value >> 15u) & 0x1u;
  const uint32_t exponent = (value >> 10u) & 0x1Fu;
  const uint32_t mantissa = value & 0x3FFu;

  float result = 0.0f;

  if (exponent == 0u) {
    // Half subnormal: mantissa / 1024 * 2^-14 = mantissa * 2^-24.
    result = std::ldexp(static_cast<float>(mantissa), -24);
  } else if (exponent == 0x1Fu) {
    if (mantissa == 0u) {
      result = std::numeric_limits<float>::infinity();
    } else {
      result = std::numeric_limits<float>::quiet_NaN();
    }
  } else {
    result = std::ldexp(
        1.0f + static_cast<float>(mantissa) / 1024.0f,
        static_cast<int>(exponent) - 15);
  }

  return sign != 0u ? -result : result;
}

float SanitizeUnit(float value) {
  if (!std::isfinite(value)) return 0.0f;
  return std::clamp(value, 0.0f, 1.0f);
}

float LinearToSRGB(float linear) {
  linear = SanitizeUnit(linear);

  if (linear <= 0.0031308f) {
    return 12.92f * linear;
  }

  return 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f;
}

uint8_t FloatToUNorm8(float value, bool encode_srgb) {
  value = encode_srgb ? LinearToSRGB(value) : SanitizeUnit(value);
  return static_cast<uint8_t>(
      std::clamp(
          static_cast<int>(std::lround(value * 255.0f)),
          0,
          255));
}

// Fast safety fallback. This precomputes the exact old half-float -> 8-bit
// conversion once, so a rare unsupported GPU-blit surface does not fall back to
// millions of std::pow calls.
struct DX9HalfToUNorm8Tables {
  std::array<uint8_t, 65536u> srgb = {};
  std::array<uint8_t, 65536u> linear = {};
};

DX9HalfToUNorm8Tables g_dx9_half_to_unorm8_tables;
std::once_flag g_dx9_half_to_unorm8_once;

void EnsureDX9HalfToUNorm8Tables() {
  std::call_once(
      g_dx9_half_to_unorm8_once,
      []() {
        for (uint32_t bits = 0u; bits <= 0xFFFFu; ++bits) {
          const float value = HalfToFloat(static_cast<uint16_t>(bits));
          g_dx9_half_to_unorm8_tables.srgb[bits] =
              FloatToUNorm8(value, true);
          g_dx9_half_to_unorm8_tables.linear[bits] =
              FloatToUNorm8(value, false);
        }
      });
}

void ConvertDX9HalfReadbackToSDR(
    const reshade::api::subresource_data& source_data,
    const reshade::api::subresource_data& dest_data,
    uint32_t width,
    uint32_t height,
    reshade::api::format dest_format) {
  EnsureDX9HalfToUNorm8Tables();

  const auto* source_base =
      static_cast<const uint8_t*>(source_data.data);
  auto* dest_base = static_cast<uint8_t*>(dest_data.data);

  const auto& rgb_table =
      DX9_READBACK_ENCODE_SRGB
          ? g_dx9_half_to_unorm8_tables.srgb
          : g_dx9_half_to_unorm8_tables.linear;
  const auto& alpha_table = g_dx9_half_to_unorm8_tables.linear;

  const bool write_bgra = IsBGRAReadbackFormat(dest_format);
  const bool force_opaque =
      DX9_READBACK_FORCE_OPAQUE_ALPHA
      || IsX8ReadbackFormat(dest_format);

  for (uint32_t y = 0u; y < height; ++y) {
    const auto* source_row = reinterpret_cast<const uint16_t*>(
        source_base + static_cast<size_t>(y) * source_data.row_pitch);
    auto* dest_row =
        dest_base + static_cast<size_t>(y) * dest_data.row_pitch;

    for (uint32_t x = 0u; x < width; ++x) {
      const auto* source_pixel = source_row + static_cast<size_t>(x) * 4u;
      auto* dest_pixel = dest_row + static_cast<size_t>(x) * 4u;

      const uint8_t r = rgb_table[source_pixel[0]];
      const uint8_t g = rgb_table[source_pixel[1]];
      const uint8_t b = rgb_table[source_pixel[2]];
      const uint8_t a =
          force_opaque ? 255u : alpha_table[source_pixel[3]];

      if (write_bgra) {
        dest_pixel[0] = b;
        dest_pixel[1] = g;
        dest_pixel[2] = r;
      } else {
        dest_pixel[0] = r;
        dest_pixel[1] = g;
        dest_pixel[2] = b;
      }
      dest_pixel[3] = a;
    }
  }
}

void WriteSDRPixel(
    uint8_t* dest,
    reshade::api::format dest_format,
    float red,
    float green,
    float blue,
    float alpha) {
  const uint8_t r = FloatToUNorm8(red, DX9_READBACK_ENCODE_SRGB);
  const uint8_t g = FloatToUNorm8(green, DX9_READBACK_ENCODE_SRGB);
  const uint8_t b = FloatToUNorm8(blue, DX9_READBACK_ENCODE_SRGB);

  const bool force_opaque =
      DX9_READBACK_FORCE_OPAQUE_ALPHA
      || IsX8ReadbackFormat(dest_format);

  const uint8_t a =
      force_opaque ? 255u : FloatToUNorm8(alpha, false);

  if (IsBGRAReadbackFormat(dest_format)) {
    dest[0] = b;
    dest[1] = g;
    dest[2] = r;
    dest[3] = a;
  } else {
    dest[0] = r;
    dest[1] = g;
    dest[2] = b;
    dest[3] = a;
  }
}

void LogDX9ReadbackFailure(
    const char* reason,
    const reshade::api::resource_desc& source_desc,
    const reshade::api::resource_desc& dest_desc) {
  if (g_dx9_readback_failure_logs >= 8u) return;
  ++g_dx9_readback_failure_logs;

  std::stringstream stream;
  stream << "[RenoDX DX9 Readback] " << reason;
  stream << " (source: " << source_desc.texture.format;
  stream << ", destination: " << dest_desc.texture.format;
  stream << ", size: " << source_desc.texture.width;
  stream << "x" << source_desc.texture.height << ")";
  reshade::log::message(
      reshade::log::level::warning,
      stream.str().c_str());
}

bool TryChainDX9CopyResource(
    reshade::api::command_list* cmd_list,
    const DX9CopyEndpoint& source_endpoint,
    const DX9CopyEndpoint& dest_endpoint) {
  if (!source_endpoint.has_clone || !dest_endpoint.has_clone) return false;

  const reshade::api::resource selected_source =
      SelectCloneForCopy(source_endpoint);
  const reshade::api::resource selected_dest =
      SelectCloneForCopy(dest_endpoint);

  if (selected_source.handle == 0u || selected_dest.handle == 0u) return false;

  // Nothing to replace if the application already supplied both clone handles.
  if (selected_source.handle == source_endpoint.input.handle
      && selected_dest.handle == dest_endpoint.input.handle) {
    return false;
  }

  const reshade::api::resource_desc selected_source_desc =
      SelectCloneDescForCopy(source_endpoint);
  const reshade::api::resource_desc selected_dest_desc =
      SelectCloneDescForCopy(dest_endpoint);

  if (!ExactCopyCompatible(
          selected_source_desc,
          selected_dest_desc)) {
    return false;
  }

  {
    ScopedDX9ReplacementCopy guard;
    cmd_list->copy_resource(selected_source, selected_dest);
  }

  if (g_dx9_chain_logs < 8u) {
    ++g_dx9_chain_logs;
    std::stringstream stream;
    stream << "[RenoDX DX9 Readback] Chained copy_resource through clones: ";
    stream << selected_source_desc.texture.format;
    stream << " -> " << selected_dest_desc.texture.format;
    reshade::log::message(
        reshade::log::level::info,
        stream.str().c_str());
  }

  return true;
}

bool TryRedirectDX9CloneReadbackToOriginal(
    reshade::api::command_list* cmd_list,
    const DX9CopyEndpoint& source_endpoint,
    reshade::api::resource dest,
    const reshade::api::resource_desc& dest_desc) {
  if (!source_endpoint.input_is_clone) return false;
  if (source_endpoint.original.handle == 0u
      || source_endpoint.original.handle
             == source_endpoint.input.handle) {
    return false;
  }
  if (!IsCPUVisibleReadbackHeap(dest_desc.heap)) return false;
  if (!ExactCopyCompatible(
          source_endpoint.original_desc,
          dest_desc)) {
    return false;
  }

  {
    ScopedDX9ReplacementCopy guard;
    cmd_list->copy_resource(source_endpoint.original, dest);
  }

  if (g_dx9_chain_logs < 8u) {
    ++g_dx9_chain_logs;
    std::stringstream stream;
    stream << "[RenoDX DX9 Readback] Redirected clone readback to its ";
    stream << "matching original SDR resource (";
    stream << source_endpoint.original_desc.texture.format;
    stream << " -> " << dest_desc.texture.format << ")";
    reshade::log::message(
        reshade::log::level::info,
        stream.str().c_str());
  }

  return true;
}

// ============================================================================
// Native D3D9 GPU FP16 -> SDR readback blit
// ============================================================================
//
// This is the DX9 equivalent of the Starfield readback idea, but it is generic
// to upgraded game resources and does not depend on photo mode or Starfield's
// embedded screenshot shaders. The FP16 RenoDX clone is sampled by a tiny
// runtime-compiled ps_3_0 shader and written into the game's original 8-bit
// render target. The game's normal compatible 8-bit readback can then proceed.
//
// If the clone is a standalone IDirect3DSurface9 (not directly sampleable), a
// reusable A16B16G16R16F render-target texture is used as a GPU-only sampling
// intermediate via StretchRect. No FP16 pixels are mapped to the CPU on this
// primary path.

using DX9D3DCompileFn = HRESULT(WINAPI*)(
    LPCVOID,
    SIZE_T,
    LPCSTR,
    const D3D_SHADER_MACRO*,
    ID3DInclude*,
    LPCSTR,
    LPCSTR,
    UINT,
    UINT,
    ID3DBlob**,
    ID3DBlob**);

DX9D3DCompileFn GetDX9D3DCompile() {
  static DX9D3DCompileFn compile = []() -> DX9D3DCompileFn {
    const char* compiler_names[] = {
        "d3dcompiler_47.dll",
        "d3dcompiler_46.dll",
        "d3dcompiler_43.dll",
    };

    for (const char* name : compiler_names) {
      HMODULE module = LoadLibraryA(name);
      if (module == nullptr) continue;
      auto* proc = GetProcAddress(module, "D3DCompile");
      if (proc != nullptr) {
        return reinterpret_cast<DX9D3DCompileFn>(proc);
      }
    }
    return nullptr;
  }();
  return compile;
}

void ReleaseDX9NativeReadbackCacheUnlocked() {
  auto& cache = g_dx9_native_readback_cache;

  if (cache.sampling_texture != nullptr) {
    cache.sampling_texture->Release();
    cache.sampling_texture = nullptr;
  }
  if (cache.state_block != nullptr) {
    cache.state_block->Release();
    cache.state_block = nullptr;
  }
  if (cache.pixel_shader != nullptr) {
    cache.pixel_shader->Release();
    cache.pixel_shader = nullptr;
  }

  cache = {};
}

void ClearDX9NativeReadbackCache() {
  // Used only at DLL detach. Do not Release COM objects while the Windows loader
  // lock is held. Normal Reset/device teardown releases them through the
  // destroy_device callback; process teardown reclaims anything remaining.
  g_dx9_native_readback_cache = {};
}

IDirect3DDevice9* GetNativeD3D9Device(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) {
    return nullptr;
  }
  return reinterpret_cast<IDirect3DDevice9*>(device->get_native());
}

IDirect3DSurface9* GetDX9SurfaceFromResource(reshade::api::resource resource) {
  if (resource.handle == 0u) return nullptr;

  auto* object = reinterpret_cast<IUnknown*>(
      static_cast<uintptr_t>(resource.handle));
  if (object == nullptr) return nullptr;

  IDirect3DSurface9* surface = nullptr;
  if (SUCCEEDED(object->QueryInterface(
          __uuidof(IDirect3DSurface9),
          reinterpret_cast<void**>(&surface)))) {
    return surface;
  }

  IDirect3DTexture9* texture = nullptr;
  if (FAILED(object->QueryInterface(
          __uuidof(IDirect3DTexture9),
          reinterpret_cast<void**>(&texture)))) {
    return nullptr;
  }

  const HRESULT hr = texture->GetSurfaceLevel(0u, &surface);
  texture->Release();
  return SUCCEEDED(hr) ? surface : nullptr;
}

IDirect3DTexture9* GetDX9TextureFromResource(reshade::api::resource resource) {
  if (resource.handle == 0u) return nullptr;

  auto* object = reinterpret_cast<IUnknown*>(
      static_cast<uintptr_t>(resource.handle));
  if (object == nullptr) return nullptr;

  IDirect3DTexture9* texture = nullptr;
  if (FAILED(object->QueryInterface(
          __uuidof(IDirect3DTexture9),
          reinterpret_cast<void**>(&texture)))) {
    return nullptr;
  }
  return texture;
}

bool EnsureDX9NativeReadbackShader(
    IDirect3DDevice9* d3d_device,
    DX9NativeReadbackBlitCache& cache) {
  if (cache.pixel_shader != nullptr) return true;
  if (d3d_device == nullptr) return false;

  auto* compile = GetDX9D3DCompile();
  if (compile == nullptr) {
    if (g_dx9_gpu_blit_failure_logs < 8u) {
      ++g_dx9_gpu_blit_failure_logs;
      reshade::log::message(
          reshade::log::level::warning,
          "[RenoDX DX9 Readback] Could not load D3DCompile for GPU readback blit");
    }
    return false;
  }

  // Matches the old CPU fallback: clamp to SDR, encode linear RGB to sRGB, and
  // preserve alpha unless the destination is an X8 surface.
  static constexpr char PIXEL_SHADER_SOURCE[] = R"hlsl(
    sampler2D SourceSampler : register(s0);
    float4 ReadbackOptions : register(c0); // x = force opaque alpha

    float3 LinearToSRGB(float3 linearColor)
    {
        linearColor = saturate(linearColor);
        float3 low = linearColor * 12.92;
        float3 exponentValue = float3(1.0 / 2.4, 1.0 / 2.4, 1.0 / 2.4);
        float3 high = 1.055 * pow(max(linearColor, 0.0), exponentValue) - 0.055;
        float3 threshold = float3(0.0031308, 0.0031308, 0.0031308);
        float3 useHigh = step(threshold, linearColor);
        return lerp(low, high, useHigh);
    }

    float4 main(float2 texCoord : TEXCOORD0) : COLOR0
    {
        float4 color = tex2D(SourceSampler, texCoord);
        float3 linearRGB = saturate(color.rgb);
        float3 encodedRGB = LinearToSRGB(linearRGB);
        color.rgb = lerp(linearRGB, encodedRGB, saturate(ReadbackOptions.y));
        color.a = lerp(saturate(color.a), 1.0, saturate(ReadbackOptions.x));
        return color;
    }
  )hlsl";

  ID3DBlob* shader_blob = nullptr;
  ID3DBlob* error_blob = nullptr;
  const HRESULT compile_hr = compile(
      PIXEL_SHADER_SOURCE,
      sizeof(PIXEL_SHADER_SOURCE) - 1u,
      "renodx_dx9_readback_blit",
      nullptr,
      nullptr,
      "main",
      "ps_3_0",
      D3DCOMPILE_OPTIMIZATION_LEVEL3,
      0u,
      &shader_blob,
      &error_blob);

  if (FAILED(compile_hr) || shader_blob == nullptr) {
    if (g_dx9_gpu_blit_failure_logs < 8u) {
      ++g_dx9_gpu_blit_failure_logs;
      std::stringstream stream;
      stream << "[RenoDX DX9 Readback] Failed to compile native ps_3_0 readback blit";
      stream << " (hr=0x" << std::hex << static_cast<uint32_t>(compile_hr) << std::dec << ")";
      if (error_blob != nullptr && error_blob->GetBufferPointer() != nullptr) {
        stream << ": " << static_cast<const char*>(error_blob->GetBufferPointer());
      }
      reshade::log::message(reshade::log::level::warning, stream.str().c_str());
    }
    if (error_blob != nullptr) error_blob->Release();
    if (shader_blob != nullptr) shader_blob->Release();
    return false;
  }

  const HRESULT create_hr = d3d_device->CreatePixelShader(
      static_cast<const DWORD*>(shader_blob->GetBufferPointer()),
      &cache.pixel_shader);

  if (error_blob != nullptr) error_blob->Release();
  shader_blob->Release();

  if (FAILED(create_hr) || cache.pixel_shader == nullptr) {
    if (g_dx9_gpu_blit_failure_logs < 8u) {
      ++g_dx9_gpu_blit_failure_logs;
      reshade::log::message(
          reshade::log::level::warning,
          "[RenoDX DX9 Readback] Failed to create native D3D9 pixel shader");
    }
    return false;
  }

  return true;
}

bool EnsureDX9NativeReadbackStateBlock(
    IDirect3DDevice9* d3d_device,
    DX9NativeReadbackBlitCache& cache) {
  if (cache.state_block != nullptr) return true;
  if (d3d_device == nullptr) return false;
  return SUCCEEDED(d3d_device->CreateStateBlock(
      D3DSBT_ALL,
      &cache.state_block));
}

bool EnsureDX9SamplingTexture(
    IDirect3DDevice9* d3d_device,
    DX9NativeReadbackBlitCache& cache,
    uint32_t width,
    uint32_t height) {
  if (d3d_device == nullptr || width == 0u || height == 0u) return false;

  if (cache.sampling_texture != nullptr
      && cache.sampling_width == width
      && cache.sampling_height == height) {
    return true;
  }

  if (cache.sampling_texture != nullptr) {
    cache.sampling_texture->Release();
    cache.sampling_texture = nullptr;
  }
  cache.sampling_width = 0u;
  cache.sampling_height = 0u;

  const HRESULT hr = d3d_device->CreateTexture(
      width,
      height,
      1u,
      D3DUSAGE_RENDERTARGET,
      D3DFMT_A16B16G16R16F,
      D3DPOOL_DEFAULT,
      &cache.sampling_texture,
      nullptr);

  if (FAILED(hr) || cache.sampling_texture == nullptr) return false;

  cache.sampling_width = width;
  cache.sampling_height = height;
  return true;
}

IDirect3DTexture9* PrepareDX9ReadbackSourceTexture(
    IDirect3DDevice9* d3d_device,
    DX9NativeReadbackBlitCache& cache,
    reshade::api::resource clone,
    const reshade::api::resource_desc& clone_desc) {
  // Best case: the clone is already a texture and can be sampled directly.
  if (IDirect3DTexture9* texture = GetDX9TextureFromResource(clone)) {
    return texture;  // QueryInterface reference, caller releases.
  }

  // D3D9 render targets may instead be standalone surfaces. Keep the conversion
  // GPU-only by StretchRect'ing that FP16 surface into a reusable FP16 texture.
  IDirect3DSurface9* clone_surface = GetDX9SurfaceFromResource(clone);
  if (clone_surface == nullptr) return nullptr;

  if (!EnsureDX9SamplingTexture(
          d3d_device,
          cache,
          clone_desc.texture.width,
          clone_desc.texture.height)) {
    clone_surface->Release();
    return nullptr;
  }

  IDirect3DSurface9* sampling_surface = nullptr;
  const HRESULT level_hr = cache.sampling_texture->GetSurfaceLevel(
      0u,
      &sampling_surface);
  if (FAILED(level_hr) || sampling_surface == nullptr) {
    clone_surface->Release();
    return nullptr;
  }

  const HRESULT copy_hr = d3d_device->StretchRect(
      clone_surface,
      nullptr,
      sampling_surface,
      nullptr,
      D3DTEXF_NONE);

  sampling_surface->Release();
  clone_surface->Release();

  if (FAILED(copy_hr)) return nullptr;

  cache.sampling_texture->AddRef();
  return cache.sampling_texture;
}

struct DX9FullscreenVertex {
  float x;
  float y;
  float z;
  float rhw;
  float u;
  float v;
};

bool BlitDX9CloneToOriginalSDR(
    reshade::api::device* device,
    const DX9CopyEndpoint& source_endpoint) {
  if (!DX9_READBACK_GPU_BLIT_ENABLED || device == nullptr) return false;
  if (!source_endpoint.has_clone
      || !source_endpoint.clone_enabled
      || source_endpoint.clone.handle == 0u
      || source_endpoint.original.handle == 0u) {
    return false;
  }

  if (!IsFloat16RGBA(source_endpoint.clone_desc.texture.format)) return false;
  if (!IsSupportedSDRReadbackFormat(source_endpoint.original_desc.texture.format)) {
    return false;
  }
  if (!SameTextureExtent(
          source_endpoint.clone_desc,
          source_endpoint.original_desc)) {
    return false;
  }
  if (source_endpoint.clone_desc.texture.samples != 1u
      || source_endpoint.original_desc.texture.samples != 1u
      || source_endpoint.clone_desc.texture.depth_or_layers != 1u
      || source_endpoint.original_desc.texture.depth_or_layers != 1u) {
    return false;
  }

  IDirect3DDevice9* d3d_device = GetNativeD3D9Device(device);
  if (d3d_device == nullptr) return false;

  std::scoped_lock cache_lock(g_dx9_native_readback_mutex);
  auto& cache = g_dx9_native_readback_cache;

  if (cache.device != device) {
    ReleaseDX9NativeReadbackCacheUnlocked();
    cache.device = device;
  }

  if (!EnsureDX9NativeReadbackShader(d3d_device, cache)
      || !EnsureDX9NativeReadbackStateBlock(d3d_device, cache)) {
    return false;
  }

  IDirect3DTexture9* source_texture = PrepareDX9ReadbackSourceTexture(
      d3d_device,
      cache,
      source_endpoint.clone,
      source_endpoint.clone_desc);
  if (source_texture == nullptr) return false;

  IDirect3DSurface9* destination_surface =
      GetDX9SurfaceFromResource(source_endpoint.original);
  if (destination_surface == nullptr) {
    source_texture->Release();
    return false;
  }

  // Capture the complete game state before touching RT/shader/sampler bindings.
  // D3D9 state blocks do not reliably restore render targets/depth surfaces, so
  // save those explicitly too.
  if (FAILED(cache.state_block->Capture())) {
    destination_surface->Release();
    source_texture->Release();
    return false;
  }

  IDirect3DSurface9* old_render_target = nullptr;
  IDirect3DSurface9* old_depth_stencil = nullptr;
  d3d_device->GetRenderTarget(0u, &old_render_target);
  d3d_device->GetDepthStencilSurface(&old_depth_stencil);

  const uint32_t width = source_endpoint.original_desc.texture.width;
  const uint32_t height = source_endpoint.original_desc.texture.height;
  D3DVIEWPORT9 viewport = {
      0u,
      0u,
      width,
      height,
      0.0f,
      1.0f,
  };

  const DX9FullscreenVertex vertices[4] = {
      {-0.5f, -0.5f, 0.0f, 1.0f, 0.0f, 0.0f},
      {static_cast<float>(width) - 0.5f, -0.5f, 0.0f, 1.0f, 1.0f, 0.0f},
      {-0.5f, static_cast<float>(height) - 0.5f, 0.0f, 1.0f, 0.0f, 1.0f},
      {static_cast<float>(width) - 0.5f,
       static_cast<float>(height) - 0.5f,
       0.0f,
       1.0f,
       1.0f,
       1.0f},
  };

  const float shader_options[4] = {
      (DX9_READBACK_FORCE_OPAQUE_ALPHA
       || IsX8ReadbackFormat(source_endpoint.original_desc.texture.format))
          ? 1.0f
          : 0.0f,
      DX9_READBACK_ENCODE_SRGB ? 1.0f : 0.0f,
      0.0f,
      0.0f,
  };

  HRESULT draw_hr = S_OK;
  bool began_scene = false;
  {
    // Prevent the StretchRect/copy activity generated by this compatibility
    // pass from recursively entering the addon readback handlers.
    ScopedDX9ReplacementCopy guard;

    // GetRenderTargetData-style reads frequently occur after EndScene. Begin a
    // tiny scene when possible. If BeginScene returns D3DERR_INVALIDCALL the
    // game is already inside a scene, so drawing may proceed normally.
    const HRESULT begin_scene_hr = d3d_device->BeginScene();
    began_scene = SUCCEEDED(begin_scene_hr);

    if (FAILED(d3d_device->SetRenderTarget(0u, destination_surface))
        || FAILED(d3d_device->SetDepthStencilSurface(nullptr))
        || FAILED(d3d_device->SetViewport(&viewport))
        || FAILED(d3d_device->SetVertexShader(nullptr))
        || FAILED(d3d_device->SetPixelShader(cache.pixel_shader))
        || FAILED(d3d_device->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1))
        || FAILED(d3d_device->SetTexture(0u, source_texture))) {
      draw_hr = E_FAIL;
    }

    if (SUCCEEDED(draw_hr)) {
      d3d_device->SetSamplerState(0u, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
      d3d_device->SetSamplerState(0u, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
      d3d_device->SetSamplerState(0u, D3DSAMP_MINFILTER, D3DTEXF_POINT);
      d3d_device->SetSamplerState(0u, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
      d3d_device->SetSamplerState(0u, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
      d3d_device->SetSamplerState(0u, D3DSAMP_SRGBTEXTURE, FALSE);

      d3d_device->SetRenderState(D3DRS_ZENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
      d3d_device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
      d3d_device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
      d3d_device->SetRenderState(
          D3DRS_COLORWRITEENABLE,
          D3DCOLORWRITEENABLE_RED
              | D3DCOLORWRITEENABLE_GREEN
              | D3DCOLORWRITEENABLE_BLUE
              | D3DCOLORWRITEENABLE_ALPHA);

      d3d_device->SetPixelShaderConstantF(0u, shader_options, 1u);

      draw_hr = d3d_device->DrawPrimitiveUP(
          D3DPT_TRIANGLESTRIP,
          2u,
          vertices,
          sizeof(DX9FullscreenVertex));
    }

    if (began_scene) {
      const HRESULT end_scene_hr = d3d_device->EndScene();
      if (SUCCEEDED(draw_hr) && FAILED(end_scene_hr)) draw_hr = end_scene_hr;
    }
  }

  // Restore RT/depth explicitly, then restore the rest of the game state.
  if (old_render_target != nullptr) {
    d3d_device->SetRenderTarget(0u, old_render_target);
  }
  d3d_device->SetDepthStencilSurface(old_depth_stencil);
  cache.state_block->Apply();

  if (old_depth_stencil != nullptr) old_depth_stencil->Release();
  if (old_render_target != nullptr) old_render_target->Release();
  destination_surface->Release();
  source_texture->Release();

  if (FAILED(draw_hr)) {
    if (g_dx9_gpu_blit_failure_logs < 8u) {
      ++g_dx9_gpu_blit_failure_logs;
      reshade::log::message(
          reshade::log::level::warning,
          "[RenoDX DX9 Readback] Native GPU FP16 -> SDR blit failed; using CPU fallback");
    }
    return false;
  }

  if (g_dx9_gpu_blit_success_logs < 8u) {
    ++g_dx9_gpu_blit_success_logs;
    std::stringstream stream;
    stream << "[RenoDX DX9 Readback] GPU FP16 -> SDR compatibility blit (";
    stream << source_endpoint.clone_desc.texture.format;
    stream << " -> " << source_endpoint.original_desc.texture.format;
    stream << ", " << width << "x" << height << ")";
    reshade::log::message(
        reshade::log::level::info,
        stream.str().c_str());
  }

  return true;
}

enum class DX9GPUReadbackResult : uint32_t {
  NOT_HANDLED = 0u,
  CONTINUE_ORIGINAL_COPY,
  REPLACED_COPY,
};

DX9GPUReadbackResult TryHandleDX9ReadbackOnGPU(
    reshade::api::command_list* cmd_list,
    const DX9CopyEndpoint& source_endpoint,
    reshade::api::resource dest,
    const reshade::api::resource_desc& dest_desc) {
  if (!DX9_READBACK_GPU_BLIT_ENABLED
      || cmd_list == nullptr
      || dest.handle == 0u) {
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  if (!source_endpoint.has_clone
      || !source_endpoint.clone_enabled
      || !IsFloat16RGBA(source_endpoint.clone_desc.texture.format)
      || !IsSupportedSDRReadbackFormat(
          source_endpoint.original_desc.texture.format)
      || !IsSupportedSDRReadbackFormat(dest_desc.texture.format)
      || source_endpoint.original_desc.texture.format != dest_desc.texture.format
      || !IsCPUVisibleReadbackHeap(dest_desc.heap)
      || !SameTextureExtent(source_endpoint.clone_desc, dest_desc)
      || !SameTextureExtent(source_endpoint.original_desc, dest_desc)) {
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  auto* device = cmd_list->get_device();
  if (device == nullptr
      || device->get_api() != reshade::api::device_api::d3d9) {
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  if (!BlitDX9CloneToOriginalSDR(device, source_endpoint)) {
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  // ReShade may report the app's readback source either as the original handle
  // or directly as the enabled clone. If it is the original, leave the original
  // D3D9 GetRenderTargetData/copy alone: it is now an ordinary 8-bit -> 8-bit
  // readback. If it is the clone, replace only that incompatible copy with the
  // newly refreshed original SDR surface.
  if (!source_endpoint.input_is_clone) {
    return DX9GPUReadbackResult::CONTINUE_ORIGINAL_COPY;
  }

  IDirect3DDevice9* d3d_device = GetNativeD3D9Device(device);
  IDirect3DSurface9* original_surface =
      GetDX9SurfaceFromResource(source_endpoint.original);
  IDirect3DSurface9* dest_surface = GetDX9SurfaceFromResource(dest);

  if (d3d_device == nullptr
      || original_surface == nullptr
      || dest_surface == nullptr) {
    if (dest_surface != nullptr) dest_surface->Release();
    if (original_surface != nullptr) original_surface->Release();
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  HRESULT copy_hr = E_FAIL;
  {
    ScopedDX9ReplacementCopy guard;
    copy_hr = d3d_device->GetRenderTargetData(original_surface, dest_surface);
  }

  dest_surface->Release();
  original_surface->Release();

  if (FAILED(copy_hr)) {
    return DX9GPUReadbackResult::NOT_HANDLED;
  }

  return DX9GPUReadbackResult::REPLACED_COPY;
}

void OnInitDeviceDX9NativeReadback(reshade::api::device* device) {
  if (device == nullptr || device->get_api() != reshade::api::device_api::d3d9) {
    return;
  }

  std::scoped_lock lock(g_dx9_native_readback_mutex);
  if (g_dx9_native_readback_cache.device != device) {
    ReleaseDX9NativeReadbackCacheUnlocked();
    g_dx9_native_readback_cache.device = device;
  }
}

void OnDestroyDeviceDX9NativeReadback(reshade::api::device* device) {
  if (device == nullptr) return;

  std::scoped_lock lock(g_dx9_native_readback_mutex);
  if (g_dx9_native_readback_cache.device == device) {
    ReleaseDX9NativeReadbackCacheUnlocked();
  }
}

// Reusable CPU-visible FP16 staging surface for GetRenderTargetData.
// The old path allocated and destroyed this surface for every incompatible
// FP16 -> 8-bit readback. Caching it removes that repeated D3D9 resource churn.
struct DX9ReadbackStagingCache {
  reshade::api::device* device = nullptr;
  reshade::api::resource resource = {0u};
  reshade::api::resource_desc desc = {};
};

std::mutex g_dx9_readback_staging_mutex;
DX9ReadbackStagingCache g_dx9_readback_staging_cache;

bool DX9StagingDescMatches(
    const reshade::api::resource_desc& cached,
    const reshade::api::resource_desc& wanted) {
  if (cached.type == reshade::api::resource_type::unknown
      || wanted.type == reshade::api::resource_type::unknown) {
    return false;
  }

  return cached.type == wanted.type
         && cached.heap == wanted.heap
         && cached.usage == wanted.usage
         && cached.texture.format == wanted.texture.format
         && cached.texture.width == wanted.texture.width
         && cached.texture.height == wanted.texture.height
         && cached.texture.depth_or_layers == wanted.texture.depth_or_layers
         && cached.texture.levels == wanted.texture.levels
         && cached.texture.samples == wanted.texture.samples;
}

bool EnsureDX9ReadbackStaging(
    reshade::api::device* device,
    const reshade::api::resource_desc& wanted_desc,
    reshade::api::resource& staging) {
  if (device == nullptr) return false;

  auto& cache = g_dx9_readback_staging_cache;

  if (cache.device == device
      && cache.resource.handle != 0u
      && DX9StagingDescMatches(cache.desc, wanted_desc)) {
    staging = cache.resource;
    return true;
  }

  // Same live D3D9 device but dimensions/format changed: release the old cached
  // surface before replacing it. If the device changed, simply forget the old
  // handle; the old D3D9 device owns its resources and reclaims them on teardown.
  if (cache.device == device && cache.resource.handle != 0u) {
    device->destroy_resource(cache.resource);
  }

  cache = {};
  cache.device = device;

  if (!device->create_resource(
          wanted_desc,
          nullptr,
          reshade::api::resource_usage::copy_dest,
          &cache.resource)) {
    cache = {};
    return false;
  }

  cache.desc = wanted_desc;
  staging = cache.resource;
  return true;
}

// Called only while g_dx9_readback_staging_mutex is already held.
void InvalidateDX9ReadbackStaging(reshade::api::device* device) {
  auto& cache = g_dx9_readback_staging_cache;

  if (device != nullptr
      && cache.device == device
      && cache.resource.handle != 0u) {
    device->destroy_resource(cache.resource);
  }

  cache = {};
}

void ClearDX9ReadbackStagingCache() {
  // DLL_PROCESS_DETACH runs under the loader lock, so do not wait on the staging
  // mutex or call through a possibly-destroyed D3D9 device here. The D3D9 device
  // owns the cached allocation and frees it during device/process teardown.
  g_dx9_readback_staging_cache = {};
}

bool TryConvertDX9FloatReadbackToSDR(
    reshade::api::command_list* cmd_list,
    const DX9CopyEndpoint& source_endpoint,
    reshade::api::resource dest,
    const reshade::api::resource_desc& dest_desc) {
  auto* device = cmd_list != nullptr ? cmd_list->get_device() : nullptr;
  if (device == nullptr) return false;

  const reshade::api::resource float_source =
      SelectCloneForCopy(source_endpoint);
  const reshade::api::resource_desc float_source_desc =
      SelectCloneDescForCopy(source_endpoint);

  if (float_source.handle == 0u) return false;
  if (!IsTextureResource(float_source_desc)
      || !IsTextureResource(dest_desc)) {
    return false;
  }
  if (!IsFloat16RGBA(float_source_desc.texture.format)) return false;
  if (!IsSupportedSDRReadbackFormat(dest_desc.texture.format)) return false;
  if (!IsCPUVisibleReadbackHeap(dest_desc.heap)) return false;
  if (!SameTextureExtent(float_source_desc, dest_desc)) return false;
  if (float_source_desc.texture.depth_or_layers != 1u
      || dest_desc.texture.depth_or_layers != 1u) {
    return false;
  }
  if (float_source_desc.texture.samples != 1u
      || dest_desc.texture.samples != 1u) {
    return false;
  }

  // GetRenderTargetData is a whole-surface operation, so make a matching
  // CPU-visible float surface first. Its format matches the cloned source,
  // allowing D3D9 to perform the GPU readback legally.
  reshade::api::resource_desc staging_desc = float_source_desc;
  staging_desc.heap = reshade::api::memory_heap::gpu_to_cpu;
  staging_desc.usage = reshade::api::resource_usage::copy_dest;
  staging_desc.flags = {};
  staging_desc.texture.depth_or_layers = 1u;
  staging_desc.texture.levels = 1u;
  staging_desc.texture.samples = 1u;

  reshade::api::resource staging = {0u};

  // One cached staging surface is shared by D3D9 readbacks. Hold the lock across
  // copy/map/CPU conversion so another callback cannot overwrite it mid-readback.
  std::scoped_lock staging_lock(g_dx9_readback_staging_mutex);

  if (!EnsureDX9ReadbackStaging(
          device,
          staging_desc,
          staging)) {
    LogDX9ReadbackFailure(
        "Could not create/reuse the float16 CPU staging surface",
        float_source_desc,
        dest_desc);
    return false;
  }

  {
    ScopedDX9ReplacementCopy guard;
    cmd_list->copy_resource(float_source, staging);
  }

  reshade::api::subresource_data source_data = {};
  if (!device->map_texture_region(
          staging,
          0u,
          nullptr,
          reshade::api::map_access::read_only,
          &source_data)) {
    InvalidateDX9ReadbackStaging(device);
    LogDX9ReadbackFailure(
        "Could not map the float16 CPU staging surface",
        float_source_desc,
        dest_desc);
    return false;
  }

  reshade::api::subresource_data dest_data = {};
  if (!device->map_texture_region(
          dest,
          0u,
          nullptr,
          reshade::api::map_access::write_only,
          &dest_data)) {
    device->unmap_texture_region(staging, 0u);
    LogDX9ReadbackFailure(
        "Could not map the game's 8-bit readback surface",
        float_source_desc,
        dest_desc);
    return false;
  }

  const uint32_t width = float_source_desc.texture.width;
  const uint32_t height = float_source_desc.texture.height;

  ConvertDX9HalfReadbackToSDR(
      source_data,
      dest_data,
      width,
      height,
      dest_desc.texture.format);

  device->unmap_texture_region(dest, 0u);
  device->unmap_texture_region(staging, 0u);

  if (g_dx9_readback_success_logs < 8u) {
    ++g_dx9_readback_success_logs;

    std::stringstream stream;
    stream << "[RenoDX DX9 Readback] Replaced incompatible float16 -> SDR ";
    stream << "GetRenderTargetData copy (";
    stream << float_source_desc.texture.format;
    stream << " -> " << dest_desc.texture.format;
    stream << ", " << width << "x" << height << ")";
    reshade::log::message(
        reshade::log::level::info,
        stream.str().c_str());
  }

  return true;
}

bool OnDX9CopyResource(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    reshade::api::resource dest) {
  if (!DX9_READBACK_FIX_ENABLED
      || g_inside_dx9_replacement_copy
      || cmd_list == nullptr
      || source.handle == 0u
      || dest.handle == 0u) {
    return false;
  }

  auto* device = cmd_list->get_device();
  if (device == nullptr
      || device->get_api() != reshade::api::device_api::d3d9) {
    return false;
  }

  const DX9CopyEndpoint source_endpoint =
      ResolveDX9CopyEndpoint(device, source);
  const DX9CopyEndpoint dest_endpoint =
      ResolveDX9CopyEndpoint(device, dest);

  // First handle normal GPU scratch copies where both original resources were
  // cloned/upgraded. This is the D3D9 equivalent of resource chaining.
  if (TryChainDX9CopyResource(
          cmd_list,
          source_endpoint,
          dest_endpoint)) {
    return true;
  }

  // Then handle GetRenderTargetData. If ReShade supplied the clone handle
  // directly and RenoDX still has a matching original SDR surface, prefer that
  // zero-conversion path before falling back to CPU float16 -> 8-bit conversion.
  // ResolveDX9CopyEndpoint already queried this descriptor. Reuse it instead of
  // asking the resource tracker/device for the same description a second time.
  const reshade::api::resource_desc& dest_desc = dest_endpoint.input_desc;

  switch (TryHandleDX9ReadbackOnGPU(
      cmd_list,
      source_endpoint,
      dest,
      dest_desc)) {
    case DX9GPUReadbackResult::REPLACED_COPY:
      return true;
    case DX9GPUReadbackResult::CONTINUE_ORIGINAL_COPY:
      return false;
    default:
      break;
  }

  if (TryRedirectDX9CloneReadbackToOriginal(
          cmd_list,
          source_endpoint,
          dest,
          dest_desc)) {
    return true;
  }

  if (DX9_READBACK_CPU_FALLBACK_ENABLED
      && TryConvertDX9FloatReadbackToSDR(
          cmd_list,
          source_endpoint,
          dest,
          dest_desc)) {
    return true;
  }

  return false;
}

bool OnDX9CopyTextureRegion(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    const reshade::api::subresource_box* dest_box,
    reshade::api::filter_mode filter) {
  if (!DX9_READBACK_FIX_ENABLED
      || g_inside_dx9_replacement_copy
      || cmd_list == nullptr
      || source.handle == 0u
      || dest.handle == 0u) {
    return false;
  }

  auto* device = cmd_list->get_device();
  if (device == nullptr
      || device->get_api() != reshade::api::device_api::d3d9) {
    return false;
  }

  const DX9CopyEndpoint source_endpoint =
      ResolveDX9CopyEndpoint(device, source);
  const DX9CopyEndpoint dest_endpoint =
      ResolveDX9CopyEndpoint(device, dest);

  if (!source_endpoint.has_clone || !dest_endpoint.has_clone) return false;

  const reshade::api::resource selected_source =
      SelectCloneForCopy(source_endpoint);
  const reshade::api::resource selected_dest =
      SelectCloneForCopy(dest_endpoint);

  const reshade::api::resource_desc selected_source_desc =
      SelectCloneDescForCopy(source_endpoint);
  const reshade::api::resource_desc selected_dest_desc =
      SelectCloneDescForCopy(dest_endpoint);

  // The original source/destination boxes remain valid only when cloning kept
  // each resource's dimensions unchanged.
  if (!SameTextureExtent(
          source_endpoint.original_desc,
          selected_source_desc)
      || !SameTextureExtent(
          dest_endpoint.original_desc,
          selected_dest_desc)
      || selected_source_desc.texture.format
             != selected_dest_desc.texture.format) {
    return false;
  }

  if (selected_source.handle == source.handle
      && selected_dest.handle == dest.handle) {
    return false;
  }

  {
    ScopedDX9ReplacementCopy guard;
    cmd_list->copy_texture_region(
        selected_source,
        source_subresource,
        source_box,
        selected_dest,
        dest_subresource,
        dest_box,
        filter);
  }

  return true;
}

bool OnDX9ResolveTextureRegion(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    uint32_t dest_x,
    uint32_t dest_y,
    uint32_t dest_z,
    reshade::api::format format) {
  if (!DX9_READBACK_FIX_ENABLED
      || g_inside_dx9_replacement_copy
      || cmd_list == nullptr
      || source.handle == 0u
      || dest.handle == 0u) {
    return false;
  }

  (void)format;

  auto* device = cmd_list->get_device();
  if (device == nullptr
      || device->get_api() != reshade::api::device_api::d3d9) {
    return false;
  }

  const DX9CopyEndpoint source_endpoint =
      ResolveDX9CopyEndpoint(device, source);
  const DX9CopyEndpoint dest_endpoint =
      ResolveDX9CopyEndpoint(device, dest);

  if (!source_endpoint.has_clone || !dest_endpoint.has_clone) return false;

  const reshade::api::resource selected_source =
      SelectCloneForCopy(source_endpoint);
  const reshade::api::resource selected_dest =
      SelectCloneForCopy(dest_endpoint);

  const reshade::api::resource_desc selected_source_desc =
      SelectCloneDescForCopy(source_endpoint);
  const reshade::api::resource_desc selected_dest_desc =
      SelectCloneDescForCopy(dest_endpoint);

  if (!SameTextureExtent(
          source_endpoint.original_desc,
          selected_source_desc)
      || !SameTextureExtent(
          dest_endpoint.original_desc,
          selected_dest_desc)
      || selected_source_desc.texture.format
             != selected_dest_desc.texture.format) {
    return false;
  }

  if (selected_source.handle == source.handle
      && selected_dest.handle == dest.handle) {
    return false;
  }

  const reshade::api::format selected_format =
      selected_dest_desc.texture.format;

  {
    ScopedDX9ReplacementCopy guard;
    cmd_list->resolve_texture_region(
        selected_source,
        source_subresource,
        source_box,
        selected_dest,
        dest_subresource,
        dest_x,
        dest_y,
        dest_z,
        selected_format);
  }

  return true;
}

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "SettingsMode",
        .binding = &current_settings_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .can_reset = false,
        .label = "Settings Mode",
        .labels = {"Simple", "Intermediate", "Advanced"},
        .is_global = true,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .can_reset = true,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Sets the tone mapper type",
        .labels = {"Vanilla", "RenoDRT", "PsychoV24", "PsychoV35", "PrismTM"},
        .parse = [](float value) {
          if (value < 0.5f) return TONE_MAP_TYPE_VANILLA;
          if (value < 1.5f) return TONE_MAP_TYPE_RENODRT;
          if (value < 2.5f) return TONE_MAP_TYPE_PSYCHOV24;
          if (value < 3.5f) return TONE_MAP_TYPE_PSYCHOV35;
          return TONE_MAP_TYPE_PRISM; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of peak white in nits",
        .min = 48.f,
        .max = 4000.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the value of 100% white in nits",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Tone Mapping",
        .tooltip = "Sets the brightness of UI and HUD elements in nits",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Gamma Correction",
        .section = "Tone Mapping",
        .tooltip = "Emulates a display EOTF.",
        .labels = {"Off", "2.2", "BT.1886"},
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapScaling",
        .binding = &shader_injection.tone_map_per_channel,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Scaling",
        .section = "Tone Mapping",
        .tooltip = "Luminance scales colors consistently while per-channel saturates and blows out sooner",
        .labels = {"Luminance", "Per Channel"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapWorkingColorSpace",
        .binding = &shader_injection.tone_map_working_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Working Color Space",
        .section = "Tone Mapping",
        .labels = {"BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "HDRBoost",
        .binding = &shader_injection.hdr_boost,
        .default_value = 0.f,
        .label = "HDR Boost",
        .section = "Tone Mapping",
        .tooltip = "Applies the common.hlsl HDRBoost power curve before RenoDRT or PsychoV24. 0 disables it; 20 matches the common.hlsl default power of 0.20. Values above 50 are intentionally unavailable because the original curve can extrapolate above that point.",
        .min = 0.f,
        .max = 50.f,
        .format = "%.0f%%",
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueProcessor",
        .binding = &shader_injection.tone_map_hue_processor,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Hue Processor",
        .section = "Tone Mapping",
        .tooltip = "Selects hue processor",
        .labels = {"OKLab", "ICtCp", "darkTable UCS"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueCorrection",
        .binding = &shader_injection.tone_map_hue_correction,
        .default_value = 0.f,
        .label = "Hue Correction",
        .section = "Tone Mapping",
        .tooltip = "Hue retention strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapHueShift",
        .binding = &shader_injection.tone_map_hue_shift,
        .default_value = 50.f,
        .label = "Hue Shift",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .min = 0.f,
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampColorSpace",
        .binding = &shader_injection.tone_map_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Color Space",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapClampPeak",
        .binding = &shader_injection.tone_map_clamp_peak,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Clamp Peak",
        .section = "Tone Mapping",
        .tooltip = "Hue-shift emulation strength.",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Adds or removes highlight color.",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .tooltip = "Controls highlight desaturation due to overexposure.",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeFlare",
        .binding = &shader_injection.tone_map_flare,
        .default_value = 0.f,
        .label = "Flare",
        .section = "Color Grading",
        .tooltip = "Flare/Glare Compensation",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24Compression",
        .binding = &shader_injection.psychov24_compression,
        .default_value = 0.f,
        .label = "PsychoV Compression",
        .section = "Color Grading",
        .tooltip = "PsychoV response compression. 0 = auto compression, 50 = 1.00, 100 = 2.00, 200 = 4.00.",
        .min = 0.f,
        .max = 400.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV24Enabled() || shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24ConeResponse",
        .binding = &shader_injection.psychov24_cone_response,
        .default_value = 50.f,
        .label = "PsychoV Cone Response",
        .section = "Color Grading",
        .tooltip = "Scales PsychoV cone response. 50 = 1.00 neutral. Higher values increase PsychoV24 contrast/purity response.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV24Enabled() || shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .parse = [](float value) { return value * 0.02f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24GamutCompression",
        .binding = &shader_injection.psychov24_gamut_compression,
        .default_value = 100.f,
        .label = "PsychoV Gamut Compression",
        .section = "Color Grading",
        .tooltip = "PsychoV gamut compression strength.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.2f",
        .is_enabled = []() { return IsPsychoV24Enabled() || shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24GamutMode",
        .binding = &shader_injection.psychov24_gamut_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "PsychoV Gamut Mode",
        .section = "Color Grading",
        .labels = {"BT709", "BT2020"},
        .is_enabled = []() { return IsPsychoV24Enabled() || shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV35Purity",
        .binding = &shader_injection.psychov35_purity,
        .default_value = 100.f,
        .label = "PsychoV35 Purity",
        .section = "Color Grading",
        .tooltip = "PsychoV35 adaptation-relative purity. 100% is neutral.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.0f%%",
        .is_enabled = []() { return shader_injection.tone_map_type == TONE_MAP_TYPE_PSYCHOV35; },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24HighlightSaturation",
        .binding = &shader_injection.psychov24_highlight_saturation,
        .default_value = 100.f,
        .label = "PsychoV24 Highlight Saturation",
        .section = "Color Grading",
        .tooltip = "Controls PsychoV24 highlight saturation inside the tonemapper. 100% is neutral; lower values reduce highlight color and higher values increase it.",
        .min = 0.f,
        .max = 200.f,
        .format = "%.0f%%",
        .is_enabled = []() { return IsPsychoV24Enabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "PsychoV24GamutHueRestore",
        .binding = &shader_injection.psychov24_gamut_hue_restore,
        .default_value = 0.f,
        .label = "PsychoV24 Gamut Hue Restore",
        .section = "Color Grading",
        .tooltip = "Restores the pre-gamut hue direction after PsychoV24 gamut compression. 0% disables it; 100% applies the full hue restoration.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .is_enabled = []() { return IsPsychoV24Enabled(); },
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 2; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeScene",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Scene Grading",
        .section = "Color Grading",
        .tooltip = "Scene grading as applied by the game",
        .max = 100.f,
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value * 0.01f; },
    },

    new renodx::utils::settings::Setting{
        .key = "BloomBrightness",
        .binding = &shader_injection.bloom_brightness,
        .default_value = 300.f,
        .label = "Bloom Brightness",
        .section = "Bloom",
        .tooltip = "Scales the restored bloom while preserving its corrected color. 100 = original restored brightness.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "BloomFlareSize",
        .binding = &shader_injection.bloom_flare_size,
        .default_value = 100.f,
        .label = "Flare Size",
        .section = "Bloom",
        .tooltip = "Controls how much of broad, screen-covering lens flare is retained. 0 keeps mostly the bright core; 100 retains the full flare extent.",
        .min = 0.f,
        .max = 100.f,
        .format = "%.0f%%",
        .parse = [](float value) { return value * 0.01f; },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainCustomColorSpace",
        .binding = &shader_injection.swap_chain_custom_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Custom Color Space",
        .section = "Display Output",
        .tooltip = "Selects output color space"
                   "\nUS Modern for BT.709 D65."
                   "\nJPN Modern for BT.709 D93."
                   "\nUS CRT for BT.601 (NTSC-U)."
                   "\nJPN CRT for BT.601 ARIB-TR-B9 D93 (NTSC-J)."
                   "\nDefault: US CRT",
        .labels = {
            "US Modern",
            "JPN Modern",
            "US CRT",
            "JPN CRT",
        },
        .is_visible = []() { return current_settings_mode >= 1; },
    },
    new renodx::utils::settings::Setting{
        .key = "IntermediateDecoding",
        .binding = &shader_injection.intermediate_encoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Intermediate Encoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) {
            if (value == 0) return shader_injection.gamma_correction + 1.f;
            return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainDecoding",
        .binding = &shader_injection.swap_chain_decoding,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Swapchain Decoding",
        .section = "Display Output",
        .labels = {"Auto", "None", "SRGB", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) {
            if (value == 0) return shader_injection.intermediate_encoding;
            return value - 1.f; },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainGammaCorrection",
        .binding = &shader_injection.swap_chain_gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 0.f,
        .label = "Gamma Correction",
        .section = "Display Output",
        .labels = {"None", "2.2", "2.4"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .is_visible = []() { return false; },
    },
    new renodx::utils::settings::Setting{
        .key = "SwapChainClampColorSpace",
        .binding = &shader_injection.swap_chain_clamp_color_space,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Clamp Color Space",
        .section = "Display Output",
        .labels = {"None", "BT709", "BT2020", "AP1"},
        .is_enabled = []() { return IsCustomToneMapperEnabled(); },
        .parse = [](float value) { return value - 1.f; },
        .is_visible = []() { return false; },
    },
};

const std::unordered_map<std::string, reshade::api::format> UPGRADE_TARGETS = {
    /* {"R8G8B8A8_TYPELESS", reshade::api::format::r8g8b8a8_typeless},
    {"B8G8R8A8_TYPELESS", reshade::api::format::b8g8r8a8_typeless},
    {"R8G8B8A8_UNORM", reshade::api::format::r8g8b8a8_unorm},
    {"B8G8R8A8_UNORM", reshade::api::format::b8g8r8a8_unorm},
    {"R8G8B8A8_SNORM", reshade::api::format::r8g8b8a8_snorm},
    {"R8G8B8A8_UNORM_SRGB", reshade::api::format::r8g8b8a8_unorm_srgb},
    {"B8G8R8A8_UNORM_SRGB", reshade::api::format::b8g8r8a8_unorm_srgb},
    {"R10G10B10A2_TYPELESS", reshade::api::format::r10g10b10a2_typeless},
    {"R10G10B10A2_UNORM", reshade::api::format::r10g10b10a2_unorm},
    {"B10G10R10A2_UNORM", reshade::api::format::b10g10r10a2_unorm},
    {"R11G11B10_FLOAT", reshade::api::format::r11g11b10_float},
    {"R16G16B16A16_TYPELESS", reshade::api::format::r16g16b16a16_typeless}, */
};

void OnPresetOff() {
  //   renodx::utils::settings::UpdateSetting("toneMapType", 0.f);
  //   renodx::utils::settings::UpdateSetting("toneMapPeakNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGameNits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapUINits", 203.f);
  //   renodx::utils::settings::UpdateSetting("toneMapGammaCorrection", 0);
  //   renodx::utils::settings::UpdateSetting("colorGradeExposure", 1.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeHighlights", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeShadows", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeContrast", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeSaturation", 50.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTStrength", 100.f);
  //   renodx::utils::settings::UpdateSetting("colorGradeLUTScaling", 0.f);
}

const auto UPGRADE_TYPE_NONE = 0.f;
const auto UPGRADE_TYPE_OUTPUT_SIZE = 1.f;
const auto UPGRADE_TYPE_OUTPUT_RATIO = 2.f;
const auto UPGRADE_TYPE_ANY = 3.f;

// ============================================================================
// D3D9 windowed -> borderless windowed, sized from the real backbuffer
// ============================================================================
//
// Do not derive borderless size from GetClientRect() and do not blindly stretch
// the HWND to the monitor. Both can disagree with an explicitly-sized D3D9
// backbuffer.
//
// Instead, OnPresent obtains the ACTUAL swapchain backbuffer resource and passes
// its texture dimensions here. A borderless popup has no non-client frame, so
// making its outer size equal to the backbuffer size also makes its client area
// equal to the backbuffer size.
//
// This keeps the game's D3D9 presentation/readback dimensions coherent and does
// not modify any of the DX9 CPU blit/readback handlers below.

void ApplyWindowedBorderless(
    HWND hwnd,
    uint32_t backbuffer_width,
    uint32_t backbuffer_height) {
  if (force_windowed_borderless < 0.5f) return;
  if (hwnd == nullptr || !IsWindow(hwnd)) return;
  if (backbuffer_width == 0u || backbuffer_height == 0u) return;

  const LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
  const LONG_PTR ex_style = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);

  // Never touch child windows.
  if ((style & WS_CHILD) != 0) return;

  // Only convert a normal framed/windowed HWND.
  // An exclusive/fullscreen popup normally has none of these frame bits, so it
  // remains completely untouched.
  constexpr LONG_PTR WINDOWED_FRAME_BITS =
      WS_CAPTION | WS_THICKFRAME | WS_BORDER | WS_DLGFRAME;

  if ((style & WINDOWED_FRAME_BITS) == 0) return;

  HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);

  MONITORINFO monitor_info = {};
  monitor_info.cbSize = sizeof(monitor_info);
  if (!GetMonitorInfoW(monitor, &monitor_info)) return;

  const RECT& monitor_rect = monitor_info.rcMonitor;
  const int monitor_width = monitor_rect.right - monitor_rect.left;
  const int monitor_height = monitor_rect.bottom - monitor_rect.top;

  const int target_width = static_cast<int>(backbuffer_width);
  const int target_height = static_cast<int>(backbuffer_height);

  // Full native-resolution windowed mode becomes monitor-filling borderless.
  // Smaller D3D9 backbuffers stay at their actual render size and are centered.
  const int target_x =
      (target_width == monitor_width)
          ? monitor_rect.left
          : monitor_rect.left + ((monitor_width - target_width) / 2);

  const int target_y =
      (target_height == monitor_height)
          ? monitor_rect.top
          : monitor_rect.top + ((monitor_height - target_height) / 2);

  LONG_PTR borderless_style = style;
  borderless_style &= ~(WS_CAPTION | WS_THICKFRAME | WS_BORDER | WS_DLGFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
  borderless_style |= WS_POPUP | WS_VISIBLE;

  LONG_PTR borderless_ex_style = ex_style;
  borderless_ex_style &= ~(WS_EX_DLGMODALFRAME | WS_EX_CLIENTEDGE | WS_EX_STATICEDGE | WS_EX_WINDOWEDGE);

  if (borderless_style != style) {
    SetWindowLongPtrW(hwnd, GWL_STYLE, borderless_style);
  }

  if (borderless_ex_style != ex_style) {
    SetWindowLongPtrW(hwnd, GWL_EXSTYLE, borderless_ex_style);
  }

  // Do not force Z-order/focus changes. Only apply the frame change, position,
  // and dimensions that correspond to the real D3D9 backbuffer.
  SetWindowPos(
      hwnd,
      nullptr,
      target_x,
      target_y,
      target_width,
      target_height,
      SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_ASYNCWINDOWPOS | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
}

void OnPresent(reshade::api::command_queue* queue,
               reshade::api::swapchain* swapchain,
               const reshade::api::rect* source_rect,
               const reshade::api::rect* dest_rect,
               uint32_t dirty_rect_count,
               const reshade::api::rect* dirty_rects) {
  (void)source_rect;
  (void)dest_rect;
  (void)dirty_rect_count;
  (void)dirty_rects;
  if (queue == nullptr) return;
  auto* device = queue->get_device();
  if (device == nullptr) return;

  const auto api = device->get_api();

  if (api == reshade::api::device_api::d3d9) {
    if (swapchain == nullptr) return;
    HWND hwnd = reinterpret_cast<HWND>(swapchain->get_hwnd());
    if (hwnd == nullptr) return;

    mw2_plutonium_mouse_fix::Update(mw2_mouse_input_fix >= 0.5f);
    const bool overlay_capturing_mouse =
        g_reshade_overlay_open.load(std::memory_order_acquire);
    {
      cod_high_polling_mouse::Update(
          hwnd,
          cod_high_polling_mouse_fix >= 0.5f,
          overlay_capturing_mouse);
    }

    uint32_t backbuffer_width = 0u;
    uint32_t backbuffer_height = 0u;
    const reshade::api::resource backbuffer = swapchain->get_back_buffer(0u);
    if (backbuffer.handle != 0u) {
      const reshade::api::resource_desc backbuffer_desc =
          device->get_resource_desc(backbuffer);
      backbuffer_width = backbuffer_desc.texture.width;
      backbuffer_height = backbuffer_desc.texture.height;
    }
    ApplyWindowedBorderless(hwnd, backbuffer_width, backbuffer_height);
    return;
  }

  if (api == reshade::api::device_api::opengl) {
    shader_injection.custom_flip_uv_y = 1.f;
  }
}
bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX - Modern Warfare 2 (32-bit SP)";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "MW2 x86 rendering port with raw mouse input and custom native FPS pacing";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH: {
      wchar_t executable_path[MAX_PATH] = {};
      if (GetModuleFileNameW(nullptr, executable_path, MAX_PATH) == 0) return FALSE;
      const wchar_t* executable_name = std::wcsrchr(executable_path, L'\\');
      if (executable_name == nullptr || lstrcmpiW(executable_name + 1, L"iw4sp.exe") != 0) return FALSE;
      const auto* module = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
      if (module == nullptr) return FALSE;
      const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
      if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return FALSE;
      const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(module + dos->e_lfanew);
      if (nt->Signature != IMAGE_NT_SIGNATURE
          || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
          || nt->FileHeader.TimeDateStamp != MW2_TARGET_TIMESTAMP
          || nt->OptionalHeader.SizeOfImage != MW2_TARGET_IMAGE_SIZE) return FALSE;

      // Hooks and in-flight callbacks require process-lifetime module storage.
      // Do this before registering callbacks; do not detach live hooks in DllMain.
      HMODULE pinned = nullptr;
      if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                              reinterpret_cast<LPCWSTR>(&DllMain), &pinned)) return FALSE;
      if (!reshade::register_addon(h_module)) return FALSE;
      reshade::log::message(reshade::log::level::info,
                            "[MW2 x86] Separate 32-bit target: ten inherited shader candidates, raw mouse bridge and guarded native FPS pacing; no x64 engine hooks.");

      if (!initialized) {
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_space = 50;
        renodx::mods::shader::expected_constant_buffer_index = 13;
        renodx::mods::shader::allow_multiple_push_constants = true;
        renodx::mods::shader::constant_buffer_offset = 50 * 4;
        renodx::mods::swapchain::set_color_space = false;
        // V36 uses MW2's native com_maxfps. Do not stack RenoDX's separate
        // swapchain FPS limiter on top of the engine limiter.
        renodx::utils::swapchain::fps_limit = 0.f;
        renodx::mods::swapchain::use_device_proxy = true;
        renodx::mods::swapchain::use_resource_cloning = true;
        renodx::mods::swapchain::swap_chain_proxy_shaders = {
            {
                reshade::api::device_api::d3d11,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx11,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx11,
                },
            },
            {
                reshade::api::device_api::d3d12,
                {
                    .vertex_shader = __swap_chain_proxy_vertex_shader_dx12,
                    .pixel_shader = __swap_chain_proxy_pixel_shader_dx12,
                },
            },
        };

        // Always register Present so Windowed Borderless works even when the
        // display proxy is disabled.
        reshade::register_event<reshade::addon_event::present>(OnPresent);
        reshade::register_event<reshade::addon_event::present>(mw2_frame_pacing::OnPresent);
        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "MW2X86NativeFpsLimit",
              .binding = &mw2_frame_pacing::fps_limit,
              .default_value = 120.f,
              .label = "In-Game FPS Limit (com_maxfps)",
              .section = "Performance",
              .tooltip = "Sets MW2 x86 single-player's native FPS limit. Type a custom value or use the slider. 0 = uncapped. Smooth Frame Pacing finishes fractional frame deadlines at the visible display proxy without bypassing engine simulation timing.",
              .min = 0.f,
              .max = 500.f,
              .format = "%.0f FPS",
              .on_change_value = [](float, float current) {
                mw2_frame_pacing::fps_limit = std::clamp(std::round(current), 0.f, 500.f);
                mw2_frame_pacing::requested_limit.store(
                    static_cast<int>(mw2_frame_pacing::fps_limit), std::memory_order_relaxed);
                renodx::utils::swapchain::fps_limit = 0.f; },
              .is_global = true,
              .is_visible = []() { return true; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          mw2_frame_pacing::fps_limit = std::clamp(std::round(setting->GetValue()), 0.f, 500.f);
          mw2_frame_pacing::requested_limit.store(
              static_cast<int>(mw2_frame_pacing::fps_limit), std::memory_order_relaxed);
          settings.push_back(setting);
        }
        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "MW2X86SmoothFramePacing",
              .binding = &mw2_frame_pacing::smooth_pacing,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Smooth Frame Pacing",
              .section = "Performance",
              .tooltip = "Retains native com_maxfps timing and finishes fractional display-frame deadlines with an adaptive high-resolution timer and short spin finish. Late frames pass immediately. Also works on native D3D9 when the display proxy is disabled. 0 FPS remains uncapped.",
              .labels = {"Stock Visible Output", "Smooth Visible QPC"},
              .on_change_value = [](float, float current) { mw2_frame_pacing::enabled.store(current >= 0.5f, std::memory_order_relaxed); },
              .is_global = true,
              .is_visible = []() { return true; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          mw2_frame_pacing::enabled.store(setting->GetValue() >= 0.5f, std::memory_order_relaxed);
          settings.push_back(setting);
        }
        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "MW2X86MouseInputFix",
              .binding = &mw2_mouse_input_fix,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Mouse Input Fix",
              .section = "Performance",
              .tooltip = "Skips only signature-matched per-message display wake calls from the game. Other SetThreadExecutionState calls remain intact.",
              .labels = {"Off", "Plutonium-style mouse lag fix"},
              .on_change_value = [](float, float current) { mw2_plutonium_mouse_fix::SetEnabled(current >= 0.5f); },
              .is_global = true,
              .is_visible = []() { return true; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          mw2_mouse_input_fix = setting->GetValue();
          mw2_plutonium_mouse_fix::SetEnabled(mw2_mouse_input_fix >= 0.5f);
          settings.push_back(setting);
        }

        reshade::register_event<reshade::addon_event::reshade_open_overlay>(
            OnReShadeOpenOverlay);

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "MW2X86RawMouseInput",
              .binding = &cod_high_polling_mouse_fix,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Plutonium-Style High Polling Mouse Fix",
              .section = "Performance",
              .tooltip = "Plutonium/IW-family style path: accumulates WM_INPUT deltas and feeds them through MW2's native cursor-relative input path, replacing legacy cursor-derived dx/dy while preserving the game's own sensitivity, ADS, m_yaw/m_pitch, recentering and camera code. High-rate WM_INPUT/WM_MOUSEMOVE bursts are collapsed only during active gameplay to reduce message-pump overhead. Disable to restore the stock mouse path.",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) {
                (void)previous;
                cod_high_polling_mouse_fix = current;
                cod_high_polling_mouse::SetEnabled(current >= 0.5f); },
              .is_global = true,
              .is_visible = []() { return true; },
          };
          renodx::utils::settings::LoadSetting(
              renodx::utils::settings::global_name,
              setting);
          cod_high_polling_mouse_fix = setting->GetValue();
          cod_high_polling_mouse::SetEnabled(
              cod_high_polling_mouse_fix >= 0.5f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Force Borderless",
              .section = "Display Output",
              .tooltip = "Forces fullscreen to be borderless for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::force_borderless = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::force_borderless = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainWindowedBorderless",
              .binding = &force_windowed_borderless,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Windowed Borderless",
              .section = "Display Output",
              .tooltip = "Converts normal Windowed mode to borderless using the actual D3D9 swapchain backbuffer dimensions. Use the monitor native resolution for full-monitor borderless.",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .is_global = true,
              .is_visible = []() { return true; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          force_windowed_borderless = setting->GetValue();
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainPreventFullscreen",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Prevent Fullscreen",
              .section = "Display Output",
              .tooltip = "Prevent exclusive fullscreen for proper HDR",
              .labels = {
                  "Disabled",
                  "Enabled",
              },
              .on_change_value = [](float previous, float current) { renodx::mods::swapchain::prevent_full_screen = (current == 1.f); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::prevent_full_screen = (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainEncoding",
              .binding = &shader_injection.swap_chain_encoding,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 5.f,
              .label = "Encoding",
              .section = "Display Output",
              .labels = {"None", "SRGB", "2.2", "2.4", "HDR10", "scRGB"},
              .is_enabled = []() { return IsCustomToneMapperEnabled(); },
              .on_change_value = [](float previous, float current) { ApplySwapChainEncoding(current); },
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          ApplySwapChainEncoding(setting->GetValue());
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxy",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Use Display Proxy",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          bool use_device_proxy = setting->GetValue() == 1.f;
          renodx::mods::swapchain::use_device_proxy = use_device_proxy;
          renodx::mods::swapchain::set_color_space = !use_device_proxy;
          if (!use_device_proxy) {
            shader_injection.custom_flip_uv_y = 0.f;
          }
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxyBaseWaitIdle",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Base Wait Idle",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::device_proxy_wait_idle_source =
              (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainDeviceProxyProxyWaitIdle",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Proxy Wait Idle",
              .section = "Display Proxy",
              .labels = {"Off", "On"},
              .is_global = true,
              .is_visible = []() { return current_settings_mode >= 2; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          renodx::mods::swapchain::device_proxy_wait_idle_destination =
              (setting->GetValue() == 1.f);
          settings.push_back(setting);
        }

        for (const auto& [key, format] : UPGRADE_TARGETS) {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "Upgrade_" + key,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = key,
              .section = "Resource Upgrades",
              .labels = {
                  "Off",
                  "Output size",
                  "Output ratio",
                  "Any size",
              },
              .is_global = true,
              .is_visible = []() { return false; },
          };
          renodx::utils::settings::LoadSetting(renodx::utils::settings::global_name, setting);
          settings.push_back(setting);

          auto value = setting->GetValue();
          if (value > 0) {
            renodx::mods::swapchain::swap_chain_upgrade_targets.push_back({
                .old_format = format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .ignore_size = (value == UPGRADE_TYPE_ANY),
                .use_resource_view_cloning = true,
                .aspect_ratio = static_cast<float>((value == UPGRADE_TYPE_OUTPUT_RATIO)
                                                       ? renodx::mods::swapchain::SwapChainUpgradeTarget::BACK_BUFFER
                                                       : renodx::mods::swapchain::SwapChainUpgradeTarget::ANY),
                .usage_include = reshade::api::resource_usage::render_target,
            });
            std::stringstream s;
            s << "Applying user resource upgrade for ";
            s << format << ": " << value;
            reshade::log::message(reshade::log::level::info, s.str().c_str());
          }
        }

        // Upgrade only render-target resources and keep resource-view cloning
        // enabled so clears, RTVs and SRV variants continue to reference the same
        // upgraded resource.

        const reshade::api::format scene_intermediate_formats[] = {
            reshade::api::format::r8g8b8a8_unorm,
            reshade::api::format::r8g8b8a8_typeless,
            reshade::api::format::r8g8b8a8_unorm_srgb,
            reshade::api::format::b8g8r8a8_unorm,
            reshade::api::format::r10g10b10a2_unorm,
            reshade::api::format::b10g10r10a2_unorm,
        };

        const float scene_intermediate_aspect_ratios[] = {
            16.f / 9.f,  // Standard widescreen
            16.f / 10.f,
            24.f / 10.f,  // 3840x1600
            43.f / 18.f,  // 3440x1440
            64.f / 27.f,  // 5120x2160
        };

        for (const auto old_format : scene_intermediate_formats) {
          for (const float aspect_ratio : scene_intermediate_aspect_ratios) {
            renodx::mods::swapchain::resource_upgrade_infos.push_back({
                .old_format = old_format,
                .new_format = reshade::api::format::r16g16b16a16_float,
                .ignore_size = false,
                .use_resource_view_cloning = true,
                .use_resource_view_hot_swap = false,
                .aspect_ratio = aspect_ratio,
                .aspect_ratio_tolerance = 0.001f,
                .usage_include = reshade::api::resource_usage::render_target,
                .name = "Scene Intermediate",
            });
          }
        }

        reshade::register_event<reshade::addon_event::init_device>(half_filter::Init);
        reshade::register_event<reshade::addon_event::destroy_device>(half_filter::Destroy);
        reshade::register_event<reshade::addon_event::destroy_swapchain>(half_filter::DestroySwapchain);
        reshade::register_event<reshade::addon_event::present>(half_filter::Present);
        // D3D9 upgraded-resource readback compatibility. The native GPU blit
        // refreshes the game's original SDR resource immediately before a
        // qualifying readback; CPU conversion remains only as a safety fallback.
        reshade::register_event<reshade::addon_event::init_device>(
            OnInitDeviceDX9NativeReadback);
        reshade::register_event<reshade::addon_event::destroy_device>(
            OnDestroyDeviceDX9NativeReadback);
        reshade::register_event<reshade::addon_event::copy_resource>(
            OnDX9CopyResource);
        reshade::register_event<reshade::addon_event::copy_texture_region>(
            OnDX9CopyTextureRegion);
        reshade::register_event<reshade::addon_event::resolve_texture_region>(
            OnDX9ResolveTextureRegion);

        reshade::log::message(
            reshade::log::level::info,
            "[MW2 Port] Native mouse/FPS pacing enabled; archive/sync acceleration and engine half-resolution filters remain unported.");

        initialized = true;
      }
      break;
    }
    case DLL_PROCESS_DETACH: {
      g_reshade_overlay_open.store(false, std::memory_order_release);

      // ExitProcess terminates the other process threads before DLL detach, and
      // the OS is about to discard the entire address space. Restoring executable
      // code bytes, IAT hooks, Raw Input registrations or thread-local timer
      // handles here is unnecessary and can race ReShade/driver teardown.
      //
      // A true FreeLibrary/hot-unload has lpv_reserved == nullptr, so retain the
      // full reversible cleanup only for that case.
      const bool process_terminating = (lpv_reserved != nullptr);
      if (!process_terminating) {
        cod_high_polling_mouse::Shutdown();
        mw2_plutonium_mouse_fix::Shutdown();
      }

      ClearDX9ReadbackStagingCache();
      ClearDX9NativeReadbackCache();
      reshade::unregister_event<reshade::addon_event::resolve_texture_region>(
          OnDX9ResolveTextureRegion);
      reshade::unregister_event<reshade::addon_event::copy_texture_region>(
          OnDX9CopyTextureRegion);
      reshade::unregister_event<reshade::addon_event::copy_resource>(
          OnDX9CopyResource);
      reshade::unregister_event<reshade::addon_event::destroy_device>(
          OnDestroyDeviceDX9NativeReadback);
      reshade::unregister_event<reshade::addon_event::init_device>(
          OnInitDeviceDX9NativeReadback);
      reshade::unregister_event<reshade::addon_event::reshade_open_overlay>(
          OnReShadeOpenOverlay);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::present>(mw2_frame_pacing::OnPresent);
      reshade::unregister_event<reshade::addon_event::init_device>(half_filter::Init);
      reshade::unregister_event<reshade::addon_event::destroy_device>(half_filter::Destroy);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(half_filter::DestroySwapchain);
      reshade::unregister_event<reshade::addon_event::present>(half_filter::Present);
      reshade::unregister_addon(h_module);
      break;
    }
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    reshade::log::message(reshade::log::level::info,
                          "[MW2 Rendering] Captured color remap, SDR bloom extraction, finite blur and particle fixes registered.");
    for (const uint32_t hash : {0x95D04DFAu, 0xE629B681u, 0xAF7D4D6Du, 0x411AEC47u}) {
      auto it = custom_shaders.find(hash);
      if (it == custom_shaders.end()) continue;
      it->second.on_draw = [](reshade::api::command_list* cmd) {
        // Restoration uses the existing native draw hooks, without replay.
        if (!half_filter::installed || reinterpret_cast<IDirect3DDevice9*>(cmd->get_device()->get_native()) != half_filter::gpu) return true;
        return mw2_bloom::Begin(cmd, IsCustomToneMapperEnabled());
      };
    }
  }
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}

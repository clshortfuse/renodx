/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>
#include <TlHelp32.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <cwctype>
#include <format>
#include <functional>
#include <limits>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include "../../../utils/detour.hpp"
#include "../../../utils/mcp/arguments.hpp"
#include "../../../utils/mcp/server.hpp"
#include "../../../utils/mcp/types.hpp"

namespace renodx::addons::devkit::mcp::virtual_input {

using json = renodx::utils::mcp::json;
using ToolResult = renodx::utils::mcp::ToolResult;

struct ToolContext {
  std::function<std::uint32_t(const json&)> resolve_device_index;
  std::function<HWND(std::uint32_t)> get_primary_swapchain_hwnd;
};

namespace internal {

#if defined(_WIN64)
inline constexpr std::uintptr_t SYNTHETIC_RAWINPUT_TAG = 0x524E445800000000ULL;
inline constexpr std::uintptr_t SYNTHETIC_RAWINPUT_MASK = 0xFFFFFFFF00000000ULL;
#else
inline constexpr std::uintptr_t SYNTHETIC_RAWINPUT_TAG = 0x524E0000u;
inline constexpr std::uintptr_t SYNTHETIC_RAWINPUT_MASK = 0xFFFF0000u;
#endif

inline constexpr std::size_t RAW_INPUT_RING_SIZE = 256u;
inline constexpr std::size_t MAX_GAMEPADS = 4u;
inline constexpr std::size_t MAX_XINPUT_SLOTS = 4u;
inline constexpr std::uint32_t RAW_INPUT_TTL_MS = 2000u;
inline constexpr std::uint32_t FOCUS_SPOOF_TAIL_MS = 100u;
inline constexpr std::int64_t MAX_HOLD_MS = 10000;
inline constexpr std::int64_t MAX_WAIT_AFTER_MS = 30000;
inline constexpr std::int64_t MAX_HOLD_FRAMES = 600;
inline constexpr std::int64_t MAX_WAIT_AFTER_FRAMES = 1800;
inline constexpr std::int64_t MAX_TIMEOUT_MS = 120000;
inline constexpr std::int64_t MAX_STEPS = 200;
inline constexpr std::size_t MAX_SEQUENCE_STEPS = 64u;

enum class KeyDelivery : std::uint8_t {
  RAW_INPUT,
  WINDOW_MESSAGE,
  BOTH,
};

struct RawInputSlot {
  HRAWINPUT token = nullptr;
  RAWINPUT packet = {};
  UINT size = 0u;
  std::chrono::steady_clock::time_point expires_at = {};
};

struct KeyHold {
  std::uint32_t wait_count = 0u;
  bool has_deadline = false;
  std::chrono::steady_clock::time_point expires_at = {};
  HWND hwnd = nullptr;
  KeyDelivery delivery = KeyDelivery::RAW_INPUT;
  std::uint16_t scan_code = 0u;
  bool extended = false;
  bool is_mouse_button = false;
  std::uint16_t mouse_up_flag = 0u;
};

struct VirtualGamepad {
  bool active = false;
  bool connected = false;
  bool has_deadline = false;
  std::chrono::steady_clock::time_point expires_at = {};
  XINPUT_GAMEPAD gamepad = {};
  DWORD packet_number = 1u;
};

struct PendingRelease {
  HWND hwnd = nullptr;
  std::uint8_t vkey = 0u;
  KeyDelivery delivery = KeyDelivery::RAW_INPUT;
  std::uint16_t scan_code = 0u;
  bool extended = false;
  bool is_mouse_button = false;
  std::uint16_t mouse_up_flag = 0u;
};

struct XInputSlot {
  DWORD(WINAPI* real_get_state)(DWORD, XINPUT_STATE*) = nullptr;
  DWORD(WINAPI* real_get_state_ex)(DWORD, XINPUT_STATE*) = nullptr;
  DWORD(WINAPI* real_get_caps)(DWORD, DWORD, XINPUT_CAPABILITIES*) = nullptr;
};

struct State {
  std::shared_mutex mutex;
  std::array<RawInputSlot, RAW_INPUT_RING_SIZE> raw_input_ring = {};
  std::uint32_t next_raw_input_seq = 1u;
  std::array<KeyHold, 256> key_holds = {};
  std::array<VirtualGamepad, MAX_GAMEPADS> gamepads = {};
  HWND focus_target_hwnd = nullptr;
  HWND activation_notified_hwnd = nullptr;
  std::chrono::steady_clock::time_point focus_spoof_until = {};
  int virtual_cursor_x = 0;
  int virtual_cursor_y = 0;
  std::chrono::steady_clock::time_point virtual_cursor_until = {};
  HANDLE keyboard_device = nullptr;
  HANDLE mouse_device = nullptr;
  bool user32_hooks_attempted = false;
  bool user32_hooks_installed = false;
  bool raw_input_hook_installed = false;
  bool focus_hooks_installed = false;
  std::size_t xinput_hook_count = 0u;
};

inline State g_state = {};
inline std::atomic_bool g_has_active_keys = false;
inline std::atomic_bool g_has_active_gamepad = false;
inline std::atomic_bool g_focus_spoof_active = false;
inline std::atomic_bool g_cursor_guard_active = false;
inline std::atomic_bool g_virtual_cursor_active = false;
inline std::atomic_bool g_shutdown_requested = false;
inline std::atomic_uint64_t g_raw_input_keyboard_reads = 0u;
inline std::atomic_uint64_t g_raw_input_mouse_reads = 0u;
inline std::atomic_uint64_t g_xinput_get_state_calls = 0u;
inline std::atomic_uint64_t g_xinput_virtual_served = 0u;
inline std::atomic_uint64_t g_focus_spoof_served = 0u;
inline std::atomic_uint64_t g_present_count = 0u;

inline json BuildTelemetryJson() {
  return json{
      {"rawInputKeyboardReads", g_raw_input_keyboard_reads.load(std::memory_order_relaxed)},
      {"rawInputMouseReads", g_raw_input_mouse_reads.load(std::memory_order_relaxed)},
      {"xinputGetStateCalls", g_xinput_get_state_calls.load(std::memory_order_relaxed)},
      {"xinputVirtualServed", g_xinput_virtual_served.load(std::memory_order_relaxed)},
      {"focusSpoofServed", g_focus_spoof_served.load(std::memory_order_relaxed)},
      {"presentCount", g_present_count.load(std::memory_order_relaxed)},
  };
}

inline UINT(WINAPI* g_real_get_raw_input_data)(HRAWINPUT, UINT, LPVOID, PUINT, UINT) = nullptr;
inline SHORT(WINAPI* g_real_get_key_state)(int) = nullptr;
inline SHORT(WINAPI* g_real_get_async_key_state)(int) = nullptr;
inline BOOL(WINAPI* g_real_get_keyboard_state)(PBYTE) = nullptr;
inline HWND(WINAPI* g_real_get_foreground_window)() = nullptr;
inline HWND(WINAPI* g_real_get_active_window)() = nullptr;
inline HWND(WINAPI* g_real_get_focus)() = nullptr;
inline HWND(WINAPI* g_real_get_capture)() = nullptr;
inline BOOL(WINAPI* g_real_clip_cursor)(const RECT*) = nullptr;
inline BOOL(WINAPI* g_real_set_cursor_pos)(int, int) = nullptr;
inline BOOL(WINAPI* g_real_get_cursor_pos)(LPPOINT) = nullptr;

inline std::array<XInputSlot, MAX_XINPUT_SLOTS> g_xinput_slots = {};

inline void UpdateFastPathFlagsLocked() {
  bool any_key = false;
  for (const auto& hold : g_state.key_holds) {
    if (hold.wait_count > 0u || hold.has_deadline) {
      any_key = true;
      break;
    }
  }
  bool any_gamepad = false;
  for (const auto& gp : g_state.gamepads) {
    if (gp.active || gp.connected) {
      any_gamepad = true;
      break;
    }
  }
  const bool spoof = (g_state.focus_target_hwnd != nullptr)
                     && (g_state.focus_spoof_until > std::chrono::steady_clock::now());
  const bool vcursor = (g_state.virtual_cursor_until > std::chrono::steady_clock::now());
  g_has_active_keys.store(any_key, std::memory_order_release);
  g_has_active_gamepad.store(any_gamepad, std::memory_order_release);
  g_focus_spoof_active.store(spoof, std::memory_order_release);
  g_virtual_cursor_active.store(vcursor, std::memory_order_release);
}

inline void PostRawInputPacket(HWND hwnd, const RAWINPUT& packet, UINT packet_size) {
  if (hwnd == nullptr || IsWindow(hwnd) == FALSE) return;
  HRAWINPUT token = nullptr;
  {
    const std::unique_lock lock(g_state.mutex);
    const std::uint32_t seq = g_state.next_raw_input_seq++;
    if (g_state.next_raw_input_seq == 0u) {
      g_state.next_raw_input_seq = 1u;
    }
    token = reinterpret_cast<HRAWINPUT>(SYNTHETIC_RAWINPUT_TAG | static_cast<std::uintptr_t>(seq));
    auto& slot = g_state.raw_input_ring[seq & (RAW_INPUT_RING_SIZE - 1u)];
    slot = RawInputSlot{
        .token = token,
        .packet = packet,
        .size = packet_size,
        .expires_at = std::chrono::steady_clock::now() + std::chrono::milliseconds(RAW_INPUT_TTL_MS),
    };
  }
  PostMessageW(hwnd, WM_INPUT, RIM_INPUT, reinterpret_cast<LPARAM>(token));
}

inline void PostPendingReleases(const std::vector<PendingRelease>& releases) {
  HANDLE keyboard_device = nullptr;
  HANDLE mouse_device = nullptr;
  {
    const std::shared_lock lock(g_state.mutex);
    keyboard_device = g_state.keyboard_device;
    mouse_device = g_state.mouse_device;
  }

  for (const auto& release : releases) {
    if (release.hwnd == nullptr || IsWindow(release.hwnd) == FALSE) continue;
    if (release.is_mouse_button) {
      RAWINPUT packet = {
          .header = {
              .dwType = RIM_TYPEMOUSE,
              .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)),
              .hDevice = mouse_device,
              .wParam = RIM_INPUT,
          },
      };
      packet.data.mouse.usFlags = MOUSE_MOVE_RELATIVE;
      packet.data.mouse.usButtonFlags = release.mouse_up_flag;
      PostRawInputPacket(release.hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)));
      continue;
    }

    if (release.delivery == KeyDelivery::RAW_INPUT || release.delivery == KeyDelivery::BOTH) {
      RAWINPUT packet = {
          .header = {
              .dwType = RIM_TYPEKEYBOARD,
              .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)),
              .hDevice = keyboard_device,
              .wParam = RIM_INPUT,
          },
      };
      packet.data.keyboard = RAWKEYBOARD{
          .MakeCode = release.scan_code,
          .Flags = static_cast<USHORT>(RI_KEY_BREAK | (release.extended ? RI_KEY_E0 : 0u)),
          .Reserved = 0u,
          .VKey = release.vkey,
          .Message = WM_KEYUP,
          .ExtraInformation = 0u,
      };
      PostRawInputPacket(release.hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)));
    }
    if (release.delivery == KeyDelivery::WINDOW_MESSAGE || release.delivery == KeyDelivery::BOTH) {
      const LPARAM lparam = static_cast<LPARAM>(
          1u
          | (static_cast<std::uint32_t>(release.scan_code) << 16u)
          | (release.extended ? (1u << 24u) : 0u)
          | (1u << 30u)
          | (1u << 31u));
      PostMessageW(release.hwnd, WM_KEYUP, static_cast<WPARAM>(release.vkey), lparam);
    }
  }
}

inline UINT WINAPI HookedGetRawInputData(
    HRAWINPUT h_raw_input,
    UINT ui_command,
    LPVOID p_data,
    PUINT pcb_size,
    UINT cb_size_header) {
  const auto token_bits = reinterpret_cast<std::uintptr_t>(h_raw_input);
  if ((token_bits & SYNTHETIC_RAWINPUT_MASK) != SYNTHETIC_RAWINPUT_TAG) {
    return g_real_get_raw_input_data(h_raw_input, ui_command, p_data, pcb_size, cb_size_header);
  }
  if (pcb_size == nullptr || cb_size_header != sizeof(RAWINPUTHEADER)) {
    return static_cast<UINT>(-1);
  }

  UINT required_size = 0u;
  if (ui_command == RID_HEADER) {
    required_size = static_cast<UINT>(sizeof(RAWINPUTHEADER));
  } else if (ui_command != RID_INPUT) {
    return static_cast<UINT>(-1);
  }

  const auto now = std::chrono::steady_clock::now();
  const auto seq = static_cast<std::uint32_t>(token_bits & (RAW_INPUT_RING_SIZE - 1u));
  const std::shared_lock lock(g_state.mutex);
  const auto& slot = g_state.raw_input_ring[seq];
  if (slot.token != h_raw_input || now > slot.expires_at) {
    return static_cast<UINT>(-1);
  }
  if (ui_command == RID_INPUT) {
    required_size = slot.size;
  }
  if (p_data == nullptr) {
    *pcb_size = required_size;
    return 0u;
  }
  if (*pcb_size < required_size) {
    *pcb_size = required_size;
    return static_cast<UINT>(-1);
  }
  std::memcpy(p_data, &slot.packet, required_size);
  *pcb_size = required_size;
  if (ui_command == RID_INPUT) {
    if (slot.packet.header.dwType == RIM_TYPEKEYBOARD) {
      g_raw_input_keyboard_reads.fetch_add(1u, std::memory_order_relaxed);
    } else if (slot.packet.header.dwType == RIM_TYPEMOUSE) {
      g_raw_input_mouse_reads.fetch_add(1u, std::memory_order_relaxed);
    }
  }
  return required_size;
}

inline bool IsKeyHeldLocked(
    const State& state,
    int vkey,
    std::chrono::steady_clock::time_point now) {
  auto is_slot_held = [&](int slot_vkey) {
    const auto& hold = state.key_holds[static_cast<std::size_t>(slot_vkey)];
    return hold.wait_count > 0u || (hold.has_deadline && now < hold.expires_at);
  };
  if (is_slot_held(vkey)) return true;
  switch (vkey) {
    case VK_CONTROL: return is_slot_held(VK_LCONTROL) || is_slot_held(VK_RCONTROL);
    case VK_SHIFT:   return is_slot_held(VK_LSHIFT) || is_slot_held(VK_RSHIFT);
    case VK_MENU:    return is_slot_held(VK_LMENU) || is_slot_held(VK_RMENU);
    default:         return false;
  }
}

inline SHORT WINAPI HookedGetKeyState(int vkey) {
  const SHORT result = g_real_get_key_state(vkey);
  if (!g_has_active_keys.load(std::memory_order_acquire) || vkey <= 0 || vkey >= 256) {
    return result;
  }
  const auto now = std::chrono::steady_clock::now();
  const std::shared_lock lock(g_state.mutex);
  if (IsKeyHeldLocked(g_state, vkey, now)) {
    return static_cast<SHORT>(static_cast<std::uint16_t>(result) | 0x8000u);
  }
  return result;
}

inline SHORT WINAPI HookedGetAsyncKeyState(int vkey) {
  const SHORT result = g_real_get_async_key_state(vkey);
  if (!g_has_active_keys.load(std::memory_order_acquire) || vkey <= 0 || vkey >= 256) {
    return result;
  }
  const auto now = std::chrono::steady_clock::now();
  const std::shared_lock lock(g_state.mutex);
  if (IsKeyHeldLocked(g_state, vkey, now)) {
    return static_cast<SHORT>(static_cast<std::uint16_t>(result) | 0x8001u);
  }
  return result;
}

inline BOOL WINAPI HookedGetKeyboardState(PBYTE key_state) {
  const BOOL ok = g_real_get_keyboard_state(key_state);
  if (ok == FALSE || key_state == nullptr || !g_has_active_keys.load(std::memory_order_acquire)) {
    return ok;
  }
  const auto now = std::chrono::steady_clock::now();
  const std::shared_lock lock(g_state.mutex);
  for (std::size_t vk = 1u; vk < g_state.key_holds.size(); ++vk) {
    if (IsKeyHeldLocked(g_state, static_cast<int>(vk), now)) {
      key_state[vk] |= 0x80u;
    }
  }
  return ok;
}

inline HWND WINAPI HookedGetForegroundWindow() {
  if (g_focus_spoof_active.load(std::memory_order_acquire)) {
    const auto now = std::chrono::steady_clock::now();
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      if (now < g_state.focus_spoof_until) {
        target = g_state.focus_target_hwnd;
      }
    }
    if (target != nullptr && IsWindow(target) != FALSE) {
      g_focus_spoof_served.fetch_add(1u, std::memory_order_relaxed);
      return target;
    }
  }
  return g_real_get_foreground_window();
}

inline HWND WINAPI HookedGetActiveWindow() {
  if (g_focus_spoof_active.load(std::memory_order_acquire)) {
    const auto now = std::chrono::steady_clock::now();
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      if (now < g_state.focus_spoof_until) {
        target = g_state.focus_target_hwnd;
      }
    }
    if (target != nullptr && IsWindow(target) != FALSE
        && GetWindowThreadProcessId(target, nullptr) == GetCurrentThreadId()) {
      g_focus_spoof_served.fetch_add(1u, std::memory_order_relaxed);
      return target;
    }
  }
  return g_real_get_active_window();
}

inline HWND WINAPI HookedGetFocus() {
  if (g_focus_spoof_active.load(std::memory_order_acquire)) {
    const auto now = std::chrono::steady_clock::now();
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      if (now < g_state.focus_spoof_until) {
        target = g_state.focus_target_hwnd;
      }
    }
    if (target != nullptr && IsWindow(target) != FALSE
        && GetWindowThreadProcessId(target, nullptr) == GetCurrentThreadId()) {
      g_focus_spoof_served.fetch_add(1u, std::memory_order_relaxed);
      return target;
    }
  }
  return g_real_get_focus();
}

inline HWND WINAPI HookedGetCapture() {
  if (g_focus_spoof_active.load(std::memory_order_acquire)) {
    const auto now = std::chrono::steady_clock::now();
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      if (now < g_state.focus_spoof_until) {
        target = g_state.focus_target_hwnd;
      }
    }
    if (target != nullptr && IsWindow(target) != FALSE
        && GetWindowThreadProcessId(target, nullptr) == GetCurrentThreadId()) {
      g_focus_spoof_served.fetch_add(1u, std::memory_order_relaxed);
      return target;
    }
  }
  return g_real_get_capture();
}

inline BOOL WINAPI HookedClipCursor(const RECT* rect) {
  if (g_cursor_guard_active.load(std::memory_order_acquire) && rect != nullptr) {
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      target = (g_state.activation_notified_hwnd != nullptr
                    ? g_state.activation_notified_hwnd
                    : g_state.focus_target_hwnd);
    }
    if (target != nullptr && g_real_get_foreground_window != nullptr
        && g_real_get_foreground_window() != target) {
      return TRUE;
    }
  }
  return g_real_clip_cursor(rect);
}

inline BOOL WINAPI HookedSetCursorPos(int x, int y) {
  if (g_cursor_guard_active.load(std::memory_order_acquire)) {
    HWND target = nullptr;
    {
      const std::shared_lock lock(g_state.mutex);
      target = (g_state.activation_notified_hwnd != nullptr
                    ? g_state.activation_notified_hwnd
                    : g_state.focus_target_hwnd);
    }
    if (target != nullptr && g_real_get_foreground_window != nullptr
        && g_real_get_foreground_window() != target) {
      const std::unique_lock lock(g_state.mutex);
      g_state.virtual_cursor_x = x;
      g_state.virtual_cursor_y = y;
      return TRUE;
    }
  }
  return g_real_set_cursor_pos(x, y);
}

inline BOOL WINAPI HookedGetCursorPos(LPPOINT out_point) {
  if (g_virtual_cursor_active.load(std::memory_order_acquire) && out_point != nullptr) {
    HWND target = nullptr;
    int vx = 0;
    int vy = 0;
    bool valid = false;
    const auto now = std::chrono::steady_clock::now();
    {
      const std::shared_lock lock(g_state.mutex);
      target = (g_state.activation_notified_hwnd != nullptr
                    ? g_state.activation_notified_hwnd
                    : g_state.focus_target_hwnd);
      if (now < g_state.virtual_cursor_until) {
        vx = g_state.virtual_cursor_x;
        vy = g_state.virtual_cursor_y;
        valid = true;
      }
    }
    if (valid && target != nullptr && g_real_get_foreground_window != nullptr
        && g_real_get_foreground_window() != target) {
      out_point->x = vx;
      out_point->y = vy;
      return TRUE;
    }
  }
  return g_real_get_cursor_pos(out_point);
}

template <std::size_t Slot>
inline DWORD WINAPI HookedXInputGetState(DWORD user_index, XINPUT_STATE* out_state) {
  g_xinput_get_state_calls.fetch_add(1u, std::memory_order_relaxed);
  if (g_has_active_gamepad.load(std::memory_order_acquire)
      && user_index < MAX_GAMEPADS
      && out_state != nullptr) {
    const auto now = std::chrono::steady_clock::now();
    const std::shared_lock lock(g_state.mutex);
    const auto& gp = g_state.gamepads[user_index];
    if (gp.active && (!gp.has_deadline || now < gp.expires_at)) {
      out_state->dwPacketNumber = gp.packet_number;
      out_state->Gamepad = gp.gamepad;
      g_xinput_virtual_served.fetch_add(1u, std::memory_order_relaxed);
      return ERROR_SUCCESS;
    }
    if (gp.connected) {
      out_state->dwPacketNumber = gp.packet_number;
      out_state->Gamepad = XINPUT_GAMEPAD{};
      g_xinput_virtual_served.fetch_add(1u, std::memory_order_relaxed);
      return ERROR_SUCCESS;
    }
  }
  return g_xinput_slots[Slot].real_get_state(user_index, out_state);
}

template <std::size_t Slot>
inline DWORD WINAPI HookedXInputGetStateEx(DWORD user_index, XINPUT_STATE* out_state) {
  g_xinput_get_state_calls.fetch_add(1u, std::memory_order_relaxed);
  if (g_has_active_gamepad.load(std::memory_order_acquire)
      && user_index < MAX_GAMEPADS
      && out_state != nullptr) {
    const auto now = std::chrono::steady_clock::now();
    const std::shared_lock lock(g_state.mutex);
    const auto& gp = g_state.gamepads[user_index];
    if (gp.active && (!gp.has_deadline || now < gp.expires_at)) {
      out_state->dwPacketNumber = gp.packet_number;
      out_state->Gamepad = gp.gamepad;
      g_xinput_virtual_served.fetch_add(1u, std::memory_order_relaxed);
      return ERROR_SUCCESS;
    }
    if (gp.connected) {
      out_state->dwPacketNumber = gp.packet_number;
      out_state->Gamepad = XINPUT_GAMEPAD{};
      g_xinput_virtual_served.fetch_add(1u, std::memory_order_relaxed);
      return ERROR_SUCCESS;
    }
  }
  return g_xinput_slots[Slot].real_get_state_ex(user_index, out_state);
}

template <std::size_t Slot>
inline DWORD WINAPI HookedXInputGetCapabilities(
    DWORD user_index,
    DWORD flags,
    XINPUT_CAPABILITIES* out_caps) {
  const DWORD result = g_xinput_slots[Slot].real_get_caps(user_index, flags, out_caps);
  if (result == ERROR_SUCCESS) return result;
  if (g_has_active_gamepad.load(std::memory_order_acquire)
      && user_index < MAX_GAMEPADS
      && out_caps != nullptr) {
    const auto now = std::chrono::steady_clock::now();
    const std::shared_lock lock(g_state.mutex);
    const auto& gp = g_state.gamepads[user_index];
    if ((gp.active && (!gp.has_deadline || now < gp.expires_at)) || gp.connected) {
      *out_caps = XINPUT_CAPABILITIES{
          .Type = XINPUT_DEVTYPE_GAMEPAD,
          .SubType = XINPUT_DEVSUBTYPE_GAMEPAD,
          .Flags = 0u,
          .Gamepad = {
              .wButtons = 0xF3FFu,
              .bLeftTrigger = 0xFFu,
              .bRightTrigger = 0xFFu,
              .sThumbLX = -1,
              .sThumbLY = -1,
              .sThumbRX = -1,
              .sThumbRY = -1,
          },
          .Vibration = {
              .wLeftMotorSpeed = 0u,
              .wRightMotorSpeed = 0u,
          },
      };
      return ERROR_SUCCESS;
    }
  }
  return result;
}

inline const std::array<DWORD(WINAPI*)(DWORD, XINPUT_STATE*), MAX_XINPUT_SLOTS> XINPUT_GET_STATE_HOOKS = {
    &HookedXInputGetState<0>,
    &HookedXInputGetState<1>,
    &HookedXInputGetState<2>,
    &HookedXInputGetState<3>,
};

inline const std::array<DWORD(WINAPI*)(DWORD, XINPUT_STATE*), MAX_XINPUT_SLOTS> XINPUT_GET_STATE_EX_HOOKS = {
    &HookedXInputGetStateEx<0>,
    &HookedXInputGetStateEx<1>,
    &HookedXInputGetStateEx<2>,
    &HookedXInputGetStateEx<3>,
};

inline const std::array<DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*), MAX_XINPUT_SLOTS> XINPUT_GET_CAPS_HOOKS = {
    &HookedXInputGetCapabilities<0>,
    &HookedXInputGetCapabilities<1>,
    &HookedXInputGetCapabilities<2>,
    &HookedXInputGetCapabilities<3>,
};

inline const std::array<renodx::utils::detour::Export, 11> USER32_EXPORTS = {
    renodx::utils::detour::Export("GetRawInputData", &g_real_get_raw_input_data, &HookedGetRawInputData),
    renodx::utils::detour::Export("GetKeyState", &g_real_get_key_state, &HookedGetKeyState),
    renodx::utils::detour::Export("GetAsyncKeyState", &g_real_get_async_key_state, &HookedGetAsyncKeyState),
    renodx::utils::detour::Export("GetKeyboardState", &g_real_get_keyboard_state, &HookedGetKeyboardState),
    renodx::utils::detour::Export("GetForegroundWindow", &g_real_get_foreground_window, &HookedGetForegroundWindow),
    renodx::utils::detour::Export("GetActiveWindow", &g_real_get_active_window, &HookedGetActiveWindow),
    renodx::utils::detour::Export("GetFocus", &g_real_get_focus, &HookedGetFocus),
    renodx::utils::detour::Export("GetCapture", &g_real_get_capture, &HookedGetCapture),
    renodx::utils::detour::Export("ClipCursor", &g_real_clip_cursor, &HookedClipCursor),
    renodx::utils::detour::Export("SetCursorPos", &g_real_set_cursor_pos, &HookedSetCursorPos),
    renodx::utils::detour::Export("GetCursorPos", &g_real_get_cursor_pos, &HookedGetCursorPos),
};

}  // namespace internal

inline void TickExpired() {
  internal::g_present_count.fetch_add(1u, std::memory_order_relaxed);
  if (!internal::g_has_active_keys.load(std::memory_order_acquire)
      && !internal::g_has_active_gamepad.load(std::memory_order_acquire)
      && !internal::g_focus_spoof_active.load(std::memory_order_acquire)) {
    return;
  }

  std::vector<internal::PendingRelease> releases;
  const auto now = std::chrono::steady_clock::now();
  {
    const std::unique_lock lock(internal::g_state.mutex);
    for (std::size_t vk = 1u; vk < internal::g_state.key_holds.size(); ++vk) {
      auto& hold = internal::g_state.key_holds[vk];
      if (hold.wait_count == 0u && hold.has_deadline && now >= hold.expires_at) {
        releases.push_back(internal::PendingRelease{
            .hwnd = hold.hwnd,
            .vkey = static_cast<std::uint8_t>(vk),
            .delivery = hold.delivery,
            .scan_code = hold.scan_code,
            .extended = hold.extended,
            .is_mouse_button = hold.is_mouse_button,
            .mouse_up_flag = hold.mouse_up_flag,
        });
        hold = internal::KeyHold{};
      }
    }
    for (auto& gp : internal::g_state.gamepads) {
      if (gp.active && gp.has_deadline && now >= gp.expires_at) {
        gp.active = false;
        gp.has_deadline = false;
        gp.gamepad = XINPUT_GAMEPAD{};
        ++gp.packet_number;
      }
    }
    if (internal::g_state.focus_spoof_until <= now) {
      if (internal::g_state.activation_notified_hwnd == nullptr) {
        internal::g_state.focus_target_hwnd = nullptr;
      }
      internal::g_state.focus_spoof_until = {};
    }
    if (internal::g_state.virtual_cursor_until <= now) {
      internal::g_state.virtual_cursor_until = {};
    }
    internal::UpdateFastPathFlagsLocked();
  }
  if (!releases.empty()) {
    internal::PostPendingReleases(releases);
  }
}

inline std::pair<std::size_t, std::size_t> ClearAll() {
  std::vector<internal::PendingRelease> releases;
  std::size_t cleared_keys = 0u;
  std::size_t cleared_gamepads = 0u;
  {
    const std::unique_lock lock(internal::g_state.mutex);
    for (std::size_t vk = 1u; vk < internal::g_state.key_holds.size(); ++vk) {
      auto& hold = internal::g_state.key_holds[vk];
      if (hold.wait_count > 0u || hold.has_deadline) {
        releases.push_back(internal::PendingRelease{
            .hwnd = hold.hwnd,
            .vkey = static_cast<std::uint8_t>(vk),
            .delivery = hold.delivery,
            .scan_code = hold.scan_code,
            .extended = hold.extended,
            .is_mouse_button = hold.is_mouse_button,
            .mouse_up_flag = hold.mouse_up_flag,
        });
        hold = internal::KeyHold{};
        ++cleared_keys;
      }
    }
    for (auto& gp : internal::g_state.gamepads) {
      if (gp.active || gp.connected) {
        gp.active = false;
        gp.connected = false;
        gp.has_deadline = false;
        gp.gamepad = XINPUT_GAMEPAD{};
        ++gp.packet_number;
        ++cleared_gamepads;
      }
    }
    if (internal::g_state.activation_notified_hwnd == nullptr) {
      internal::g_state.focus_target_hwnd = nullptr;
    }
    internal::g_state.focus_spoof_until = {};
    internal::g_state.virtual_cursor_until = {};
    internal::UpdateFastPathFlagsLocked();
  }
  if (!releases.empty()) {
    internal::PostPendingReleases(releases);
  }
  return {cleared_keys, cleared_gamepads};
}

inline void Shutdown() {
  internal::g_shutdown_requested.store(true, std::memory_order_release);
  ClearAll();

  bool has_user32_hooks = false;
  std::vector<renodx::utils::detour::Function> xinput_functions;
  {
    const std::unique_lock lock(internal::g_state.mutex);
    has_user32_hooks = internal::g_real_get_raw_input_data != nullptr
                       || internal::g_real_get_key_state != nullptr
                       || internal::g_real_get_async_key_state != nullptr
                       || internal::g_real_get_keyboard_state != nullptr
                       || internal::g_real_get_foreground_window != nullptr
                       || internal::g_real_get_active_window != nullptr
                       || internal::g_real_get_focus != nullptr
                       || internal::g_real_get_capture != nullptr
                       || internal::g_real_clip_cursor != nullptr
                       || internal::g_real_set_cursor_pos != nullptr
                       || internal::g_real_get_cursor_pos != nullptr;
    for (std::size_t slot_index = 0u; slot_index < internal::g_xinput_slots.size(); ++slot_index) {
      auto& slot = internal::g_xinput_slots[slot_index];
      if (slot.real_get_state != nullptr) {
        xinput_functions.emplace_back(&slot.real_get_state, internal::XINPUT_GET_STATE_HOOKS[slot_index]);
      }
      if (slot.real_get_state_ex != nullptr) {
        xinput_functions.emplace_back(&slot.real_get_state_ex, internal::XINPUT_GET_STATE_EX_HOOKS[slot_index]);
      }
      if (slot.real_get_caps != nullptr) {
        xinput_functions.emplace_back(&slot.real_get_caps, internal::XINPUT_GET_CAPS_HOOKS[slot_index]);
      }
    }
  }

  if (has_user32_hooks) {
    try {
      renodx::utils::detour::Uninstall(internal::USER32_EXPORTS);
    } catch (const std::exception& error) {
      // Detach proceeds even if another component already modified user32 hooks.
      reshade::log::message(
          reshade::log::level::warning,
          std::format("devkit::virtual_input::Shutdown(user32 uninstall failed: {})", error.what()).c_str());
    }
  }
  if (!xinput_functions.empty()) {
    try {
      renodx::utils::detour::Uninstall(xinput_functions);
    } catch (const std::exception& error) {
      // Detach proceeds even if an XInput DLL was already unloaded.
      reshade::log::message(
          reshade::log::level::warning,
          std::format("devkit::virtual_input::Shutdown(XInput uninstall failed: {})", error.what()).c_str());
    }
  }

  const std::unique_lock lock(internal::g_state.mutex);
  internal::g_xinput_slots = {};
  internal::g_cursor_guard_active.store(false, std::memory_order_release);
  internal::g_virtual_cursor_active.store(false, std::memory_order_release);
  internal::g_state.focus_target_hwnd = nullptr;
  internal::g_state.activation_notified_hwnd = nullptr;
  internal::g_state.virtual_cursor_until = {};
  internal::g_state.user32_hooks_attempted = false;
  internal::g_state.user32_hooks_installed = false;
  internal::g_state.raw_input_hook_installed = false;
  internal::g_state.focus_hooks_installed = false;
  internal::g_state.xinput_hook_count = 0u;
  internal::g_state.keyboard_device = nullptr;
  internal::g_state.mouse_device = nullptr;
}

inline ToolResult HandleClearInputTool() {
  const auto [cleared_keys, cleared_gamepads] = ClearAll();
  bool user32_hooks = false;
  std::size_t xinput_hooks = 0u;
  {
    const std::shared_lock lock(internal::g_state.mutex);
    user32_hooks = internal::g_state.user32_hooks_installed;
    xinput_hooks = internal::g_state.xinput_hook_count;
  }
  return ToolResult{
      .text = std::format("Cleared {} key/button hold(s) and {} virtual gamepad(s).", cleared_keys, cleared_gamepads),
      .structured_content = json{
          {"clearedKeys", cleared_keys},
          {"clearedGamepads", cleared_gamepads},
          {"user32HooksInstalled", user32_hooks},
          {"xinputHookCount", xinput_hooks},
          {"telemetry", internal::BuildTelemetryJson()},
      },
  };
}

inline ToolResult HandleSendInputTool(const json& arguments, const ToolContext& context) {
  if (internal::g_shutdown_requested.load(std::memory_order_acquire)) {
    throw std::runtime_error("Virtual input is shutting down.");
  }

  auto to_lower_ascii = [](std::string_view input) {
    std::string out;
    out.reserve(input.size());
    for (const unsigned char ch : input) {
      out.push_back(static_cast<char>(std::tolower(ch)));
    }
    return out;
  };

  auto parse_float_range = [](const json& obj, std::string_view key, double min_val, double max_val) -> std::optional<double> {
    const auto* value = renodx::utils::mcp::arguments::FindValue(obj, key);
    if (value == nullptr || value->is_null()) return std::nullopt;
    if (!value->is_number()) {
      throw std::invalid_argument(std::format("{} must be a number.", key));
    }
    const double number = value->get<double>();
    if (!std::isfinite(number) || number < min_val || number > max_val) {
      throw std::invalid_argument(std::format("{} must be finite and between {} and {}.", key, min_val, max_val));
    }
    return number;
  };

  auto parse_delivery = [&](const json& obj, internal::KeyDelivery fallback_enum, const std::string& fallback_str)
      -> std::pair<internal::KeyDelivery, std::string> {
    const auto opt_delivery = renodx::utils::mcp::arguments::GetOptional<std::string>(obj, "delivery");
    if (!opt_delivery.has_value()) {
      return {fallback_enum, fallback_str};
    }
    std::string delivery_str = to_lower_ascii(opt_delivery.value());
    if (delivery_str == "raw_input") {
      return {internal::KeyDelivery::RAW_INPUT, std::move(delivery_str)};
    }
    if (delivery_str == "window_message") {
      return {internal::KeyDelivery::WINDOW_MESSAGE, std::move(delivery_str)};
    }
    if (delivery_str == "both") {
      return {internal::KeyDelivery::BOTH, std::move(delivery_str)};
    }
    throw std::invalid_argument("delivery must be 'raw_input', 'window_message', or 'both'.");
  };

  struct ParsedKey {
    std::string name;
    std::uint8_t vkey = 0u;
    std::uint16_t scan_code = 0u;
    bool extended = false;
  };

  struct ParsedMouseButton {
    std::string name;
    std::uint8_t vkey = 0u;
    std::uint16_t down_flag = 0u;
    std::uint16_t up_flag = 0u;
  };

  struct ParsedStep {
    std::vector<ParsedKey> keys;
    internal::KeyDelivery delivery = internal::KeyDelivery::RAW_INPUT;
    std::string delivery_str = "raw_input";
    std::int32_t mouse_dx = 0;
    std::int32_t mouse_dy = 0;
    std::int32_t mouse_wheel = 0;
    std::vector<ParsedMouseButton> mouse_buttons;
    std::uint32_t gp_user = 0u;
    WORD gp_buttons = 0u;
    std::optional<double> opt_lx = std::nullopt;
    std::optional<double> opt_ly = std::nullopt;
    std::optional<double> opt_rx = std::nullopt;
    std::optional<double> opt_ry = std::nullopt;
    std::optional<double> opt_lt = std::nullopt;
    std::optional<double> opt_rt = std::nullopt;
    bool has_keyboard = false;
    bool has_mouse = false;
    bool has_gamepad = false;
    bool clear = false;
    bool spoof_focus = true;
    bool keep_connected = true;
    std::int64_t hold_ms = 0;
    std::int64_t hold_frames = 0;
    std::int64_t wait_after_ms = 0;
    std::int64_t wait_after_frames = 0;
    std::int64_t steps = 1;
  };

  const auto* seq_json = renodx::utils::mcp::arguments::FindValue(arguments, "sequence");
  const bool is_sequence = (seq_json != nullptr && !seq_json->is_null());
  std::vector<const json*> step_sources;
  if (is_sequence) {
    if (!seq_json->is_array() || seq_json->empty()) {
      throw std::invalid_argument("sequence must be a non-empty array of step objects.");
    }
    if (seq_json->size() > internal::MAX_SEQUENCE_STEPS) {
      throw std::invalid_argument(std::format("sequence must contain at most {} steps.", internal::MAX_SEQUENCE_STEPS));
    }
    constexpr std::array<std::string_view, 13> STEP_ONLY_KEYS = {
        "keys",
        "mouseDeltaX",
        "mouseDeltaY",
        "mouseWheel",
        "mouseButtons",
        "gamepadButtons",
        "leftStickX",
        "leftStickY",
        "rightStickX",
        "rightStickY",
        "leftTrigger",
        "rightTrigger",
        "clear",
    };
    for (const std::string_view field : STEP_ONLY_KEYS) {
      if (const auto* value = renodx::utils::mcp::arguments::FindValue(arguments, field);
          value != nullptr && !value->is_null()) {
        throw std::invalid_argument(std::format("{} cannot be combined with top-level sequence; place it inside sequence entries.", field));
      }
    }
    step_sources.reserve(seq_json->size());
    for (std::size_t i = 0u; i < seq_json->size(); ++i) {
      if (!(*seq_json)[i].is_object()) {
        throw std::invalid_argument(std::format("sequence[{}]: step must be a JSON object.", i));
      }
      step_sources.push_back(&(*seq_json)[i]);
    }
  } else {
    step_sources.push_back(&arguments);
  }

  const auto [default_delivery, default_delivery_str] = parse_delivery(arguments, internal::KeyDelivery::RAW_INPUT, "raw_input");
  const std::uint32_t default_gp_user = renodx::utils::mcp::arguments::GetOptional<std::uint32_t>(arguments, "gamepadUserIndex").value_or(0u);
  if (default_gp_user >= internal::MAX_GAMEPADS) {
    throw std::invalid_argument("gamepadUserIndex must be between 0 and 3.");
  }
  const bool default_keep_connected = renodx::utils::mcp::arguments::GetOptional<bool>(arguments, "gamepadKeepConnected").value_or(true);
  const bool default_spoof_focus = renodx::utils::mcp::arguments::GetOptional<bool>(arguments, "spoofFocus").value_or(true);
  auto default_hold_ms = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "holdMs");
  if (default_hold_ms.has_value()) {
    *default_hold_ms = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("holdMs", *default_hold_ms, 0, internal::MAX_HOLD_MS);
  }
  auto default_hold_frames = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "holdFrames");
  if (default_hold_frames.has_value()) {
    *default_hold_frames = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("holdFrames", *default_hold_frames, 0, internal::MAX_HOLD_FRAMES);
  }
  auto default_wait_after_ms = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "waitAfterMs");
  if (default_wait_after_ms.has_value()) {
    *default_wait_after_ms = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("waitAfterMs", *default_wait_after_ms, 0, internal::MAX_WAIT_AFTER_MS);
  }
  auto default_wait_after_frames = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "waitAfterFrames");
  if (default_wait_after_frames.has_value()) {
    *default_wait_after_frames = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("waitAfterFrames", *default_wait_after_frames, 0, internal::MAX_WAIT_AFTER_FRAMES);
  }
  const std::int64_t default_steps = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>(
      "steps",
      renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "steps").value_or(1),
      1,
      internal::MAX_STEPS);
  const bool wait = renodx::utils::mcp::arguments::GetOptional<bool>(arguments, "wait").value_or(true);
  const std::int64_t timeout_ms = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>(
      "timeoutMs",
      renodx::utils::mcp::arguments::GetOptional<std::int64_t>(arguments, "timeoutMs").value_or(60000),
      100,
      internal::MAX_TIMEOUT_MS);

  auto parse_step = [&](const json& step_obj) -> ParsedStep {
    ParsedStep step = {};

    if (const auto* keys_json = renodx::utils::mcp::arguments::FindValue(step_obj, "keys");
        keys_json != nullptr && !keys_json->is_null()) {
      if (!keys_json->is_array()) {
        throw std::invalid_argument("keys must be an array of strings.");
      }
      for (const auto& entry : *keys_json) {
        if (!entry.is_string()) {
          throw std::invalid_argument("keys entries must be strings.");
        }
        const std::string raw_name = entry.get<std::string>();
        const std::string lower = to_lower_ascii(raw_name);
        std::uint8_t vk = 0u;
        bool extended = false;
        if (lower.size() == 1u && lower[0] >= 'a' && lower[0] <= 'z') {
          vk = static_cast<std::uint8_t>('A' + (lower[0] - 'a'));
        } else if (lower.size() == 1u && lower[0] >= '0' && lower[0] <= '9') {
          vk = static_cast<std::uint8_t>(lower[0]);
        } else if (lower.size() >= 2u && lower[0] == 'f') {
          int fn_num = 0;
          bool digits = true;
          for (std::size_t i = 1u; i < lower.size(); ++i) {
            if (lower[i] < '0' || lower[i] > '9') {
              digits = false;
              break;
            }
            fn_num = (fn_num * 10) + (lower[i] - '0');
          }
          if (digits && fn_num >= 1 && fn_num <= 24) {
            vk = static_cast<std::uint8_t>(VK_F1 + (fn_num - 1));
          }
        } else if (lower == "escape" || lower == "esc") {
          vk = VK_ESCAPE;
        } else if (lower == "enter" || lower == "return") {
          vk = VK_RETURN;
        } else if (lower == "space" || lower == "spacebar") {
          vk = VK_SPACE;
        } else if (lower == "tab") {
          vk = VK_TAB;
        } else if (lower == "backspace" || lower == "bs") {
          vk = VK_BACK;
        } else if (lower == "shift" || lower == "lshift") {
          vk = VK_LSHIFT;
        } else if (lower == "rshift") {
          vk = VK_RSHIFT;
        } else if (lower == "ctrl" || lower == "control" || lower == "lctrl") {
          vk = VK_LCONTROL;
        } else if (lower == "rctrl") {
          vk = VK_RCONTROL;
          extended = true;
        } else if (lower == "alt" || lower == "lalt") {
          vk = VK_LMENU;
        } else if (lower == "ralt") {
          vk = VK_RMENU;
          extended = true;
        } else if (lower == "up" || lower == "arrowup") {
          vk = VK_UP;
          extended = true;
        } else if (lower == "down" || lower == "arrowdown") {
          vk = VK_DOWN;
          extended = true;
        } else if (lower == "left" || lower == "arrowleft") {
          vk = VK_LEFT;
          extended = true;
        } else if (lower == "right" || lower == "arrowright") {
          vk = VK_RIGHT;
          extended = true;
        } else if (lower == "home") {
          vk = VK_HOME;
          extended = true;
        } else if (lower == "end") {
          vk = VK_END;
          extended = true;
        } else if (lower == "pageup" || lower == "pgup") {
          vk = VK_PRIOR;
          extended = true;
        } else if (lower == "pagedown" || lower == "pgdn") {
          vk = VK_NEXT;
          extended = true;
        } else if (lower == "insert" || lower == "ins") {
          vk = VK_INSERT;
          extended = true;
        } else if (lower == "delete" || lower == "del") {
          vk = VK_DELETE;
          extended = true;
        } else if (lower == "minus" || lower == "-") {
          vk = VK_OEM_MINUS;
        } else if (lower == "equals" || lower == "=") {
          vk = VK_OEM_PLUS;
        } else if (lower == "comma" || lower == ",") {
          vk = VK_OEM_COMMA;
        } else if (lower == "period" || lower == ".") {
          vk = VK_OEM_PERIOD;
        } else if (lower == "slash" || lower == "/") {
          vk = VK_OEM_2;
        } else if (lower == "grave" || lower == "tilde" || lower == "`") {
          vk = VK_OEM_3;
        } else if (lower == "capslock") {
          vk = VK_CAPITAL;
        }
        if (vk == 0u) {
          throw std::invalid_argument(std::format("Unknown key name '{}'.", raw_name));
        }
        const std::uint16_t scan_code = static_cast<std::uint16_t>(MapVirtualKeyW(vk, MAPVK_VK_TO_VSC));
        step.keys.push_back(ParsedKey{
            .name = raw_name,
            .vkey = vk,
            .scan_code = scan_code,
            .extended = extended,
        });
      }
    }

    auto [step_delivery, step_delivery_str] = parse_delivery(step_obj, default_delivery, default_delivery_str);
    step.delivery = step_delivery;
    step.delivery_str = std::move(step_delivery_str);

    step.mouse_dx = renodx::utils::mcp::arguments::GetOptional<std::int32_t>(step_obj, "mouseDeltaX").value_or(0);
    step.mouse_dy = renodx::utils::mcp::arguments::GetOptional<std::int32_t>(step_obj, "mouseDeltaY").value_or(0);
    step.mouse_wheel = renodx::utils::mcp::arguments::GetOptional<std::int32_t>(step_obj, "mouseWheel").value_or(0);

    if (const auto* buttons_json = renodx::utils::mcp::arguments::FindValue(step_obj, "mouseButtons");
        buttons_json != nullptr && !buttons_json->is_null()) {
      if (!buttons_json->is_array()) {
        throw std::invalid_argument("mouseButtons must be an array of strings.");
      }
      for (const auto& entry : *buttons_json) {
        if (!entry.is_string()) {
          throw std::invalid_argument("mouseButtons entries must be strings.");
        }
        const std::string raw_name = entry.get<std::string>();
        const std::string lower = to_lower_ascii(raw_name);
        if (lower == "left") {
          step.mouse_buttons.push_back({.name = raw_name, .vkey = VK_LBUTTON, .down_flag = RI_MOUSE_LEFT_BUTTON_DOWN, .up_flag = RI_MOUSE_LEFT_BUTTON_UP});
        } else if (lower == "right") {
          step.mouse_buttons.push_back({.name = raw_name, .vkey = VK_RBUTTON, .down_flag = RI_MOUSE_RIGHT_BUTTON_DOWN, .up_flag = RI_MOUSE_RIGHT_BUTTON_UP});
        } else if (lower == "middle") {
          step.mouse_buttons.push_back({.name = raw_name, .vkey = VK_MBUTTON, .down_flag = RI_MOUSE_MIDDLE_BUTTON_DOWN, .up_flag = RI_MOUSE_MIDDLE_BUTTON_UP});
        } else if (lower == "x1") {
          step.mouse_buttons.push_back({.name = raw_name, .vkey = VK_XBUTTON1, .down_flag = RI_MOUSE_BUTTON_4_DOWN, .up_flag = RI_MOUSE_BUTTON_4_UP});
        } else if (lower == "x2") {
          step.mouse_buttons.push_back({.name = raw_name, .vkey = VK_XBUTTON2, .down_flag = RI_MOUSE_BUTTON_5_DOWN, .up_flag = RI_MOUSE_BUTTON_5_UP});
        } else {
          throw std::invalid_argument(std::format("Unknown mouse button '{}'.", raw_name));
        }
      }
    }

    step.gp_user = renodx::utils::mcp::arguments::GetOptional<std::uint32_t>(step_obj, "gamepadUserIndex").value_or(default_gp_user);
    if (step.gp_user >= internal::MAX_GAMEPADS) {
      throw std::invalid_argument("gamepadUserIndex must be between 0 and 3.");
    }

    bool has_gp_buttons = false;
    if (const auto* gp_json = renodx::utils::mcp::arguments::FindValue(step_obj, "gamepadButtons");
        gp_json != nullptr && !gp_json->is_null()) {
      if (!gp_json->is_array()) {
        throw std::invalid_argument("gamepadButtons must be an array of strings.");
      }
      for (const auto& entry : *gp_json) {
        if (!entry.is_string()) {
          throw std::invalid_argument("gamepadButtons entries must be strings.");
        }
        const std::string raw_name = entry.get<std::string>();
        const std::string lower = to_lower_ascii(raw_name);
        if (lower == "a") {
          step.gp_buttons |= XINPUT_GAMEPAD_A;
        } else if (lower == "b") {
          step.gp_buttons |= XINPUT_GAMEPAD_B;
        } else if (lower == "x") {
          step.gp_buttons |= XINPUT_GAMEPAD_X;
        } else if (lower == "y") {
          step.gp_buttons |= XINPUT_GAMEPAD_Y;
        } else if (lower == "lb") {
          step.gp_buttons |= XINPUT_GAMEPAD_LEFT_SHOULDER;
        } else if (lower == "rb") {
          step.gp_buttons |= XINPUT_GAMEPAD_RIGHT_SHOULDER;
        } else if (lower == "back") {
          step.gp_buttons |= XINPUT_GAMEPAD_BACK;
        } else if (lower == "start") {
          step.gp_buttons |= XINPUT_GAMEPAD_START;
        } else if (lower == "ls") {
          step.gp_buttons |= XINPUT_GAMEPAD_LEFT_THUMB;
        } else if (lower == "rs") {
          step.gp_buttons |= XINPUT_GAMEPAD_RIGHT_THUMB;
        } else if (lower == "dpadup") {
          step.gp_buttons |= XINPUT_GAMEPAD_DPAD_UP;
        } else if (lower == "dpaddown") {
          step.gp_buttons |= XINPUT_GAMEPAD_DPAD_DOWN;
        } else if (lower == "dpadleft") {
          step.gp_buttons |= XINPUT_GAMEPAD_DPAD_LEFT;
        } else if (lower == "dpadright") {
          step.gp_buttons |= XINPUT_GAMEPAD_DPAD_RIGHT;
        } else {
          throw std::invalid_argument(std::format("Unknown gamepad button '{}'.", raw_name));
        }
        has_gp_buttons = true;
      }
    }

    step.opt_lx = parse_float_range(step_obj, "leftStickX", -1.0, 1.0);
    step.opt_ly = parse_float_range(step_obj, "leftStickY", -1.0, 1.0);
    step.opt_rx = parse_float_range(step_obj, "rightStickX", -1.0, 1.0);
    step.opt_ry = parse_float_range(step_obj, "rightStickY", -1.0, 1.0);
    step.opt_lt = parse_float_range(step_obj, "leftTrigger", 0.0, 1.0);
    step.opt_rt = parse_float_range(step_obj, "rightTrigger", 0.0, 1.0);

    step.has_gamepad = has_gp_buttons || step.opt_lx.has_value() || step.opt_ly.has_value()
                       || step.opt_rx.has_value() || step.opt_ry.has_value()
                       || step.opt_lt.has_value() || step.opt_rt.has_value();
    step.has_mouse = (step.mouse_dx != 0) || (step.mouse_dy != 0) || (step.mouse_wheel != 0) || !step.mouse_buttons.empty();
    step.has_keyboard = !step.keys.empty();
    step.clear = renodx::utils::mcp::arguments::GetOptional<bool>(step_obj, "clear").value_or(false);
    step.spoof_focus = renodx::utils::mcp::arguments::GetOptional<bool>(step_obj, "spoofFocus").value_or(default_spoof_focus);
    step.keep_connected = renodx::utils::mcp::arguments::GetOptional<bool>(step_obj, "gamepadKeepConnected").value_or(default_keep_connected);

    const bool has_input = step.has_keyboard || step.has_mouse || step.has_gamepad;
    const auto explicit_hold_ms = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(step_obj, "holdMs");
    const auto explicit_hold_frames = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(step_obj, "holdFrames");
    const auto explicit_wait_after_ms = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(step_obj, "waitAfterMs");
    const auto explicit_wait_after_frames = renodx::utils::mcp::arguments::GetOptional<std::int64_t>(step_obj, "waitAfterFrames");

    step.hold_frames = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>(
        "holdFrames",
        explicit_hold_frames.value_or(default_hold_frames.value_or(0)),
        0,
        internal::MAX_HOLD_FRAMES);
    if (explicit_hold_ms.has_value()) {
      step.hold_ms = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("holdMs", *explicit_hold_ms, 0, internal::MAX_HOLD_MS);
    } else if (explicit_hold_frames.has_value() && *explicit_hold_frames > 0) {
      step.hold_ms = 0;
    } else if (default_hold_ms.has_value()) {
      step.hold_ms = *default_hold_ms;
    } else {
      step.hold_ms = (has_input && step.hold_frames == 0) ? 100 : 0;
    }

    step.wait_after_frames = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>(
        "waitAfterFrames",
        explicit_wait_after_frames.value_or(default_wait_after_frames.value_or(0)),
        0,
        internal::MAX_WAIT_AFTER_FRAMES);
    if (explicit_wait_after_ms.has_value()) {
      step.wait_after_ms = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>("waitAfterMs", *explicit_wait_after_ms, 0, internal::MAX_WAIT_AFTER_MS);
    } else if (explicit_wait_after_frames.has_value() && *explicit_wait_after_frames > 0) {
      step.wait_after_ms = 0;
    } else {
      step.wait_after_ms = default_wait_after_ms.value_or(0);
    }

    step.steps = renodx::utils::mcp::arguments::ValidateRange<std::int64_t>(
        "steps",
        renodx::utils::mcp::arguments::GetOptional<std::int64_t>(step_obj, "steps").value_or(default_steps),
        1,
        internal::MAX_STEPS);

    if (!has_input && !step.clear && step.hold_ms == 0 && step.hold_frames == 0
        && step.wait_after_ms == 0 && step.wait_after_frames == 0) {
      throw std::invalid_argument("At least one keyboard, mouse, gamepad input, clear, or positive hold/wait duration is required.");
    }
    return step;
  };

  // Pre-validate all steps before installing hooks or sending input.
  std::vector<ParsedStep> parsed_steps;
  parsed_steps.reserve(step_sources.size());
  bool any_keyboard = false;
  bool any_mouse = false;
  bool any_gamepad = false;
  bool any_spoof_focus = false;
  bool any_raw_input = false;
  bool any_waited_timing = false;
  for (std::size_t i = 0u; i < step_sources.size(); ++i) {
    ParsedStep step = {};
    try {
      step = parse_step(*step_sources[i]);
    } catch (const std::exception& ex) {
      if (is_sequence) {
        throw std::invalid_argument(std::format("sequence[{}]: {}", i, ex.what()));
      }
      throw;
    }
    any_keyboard = any_keyboard || step.has_keyboard;
    any_mouse = any_mouse || step.has_mouse;
    any_gamepad = any_gamepad || step.has_gamepad;
    any_spoof_focus = any_spoof_focus || (step.spoof_focus && (step.has_keyboard || step.has_mouse || step.has_gamepad));
    any_raw_input = any_raw_input
                    || (step.has_keyboard && (step.delivery == internal::KeyDelivery::RAW_INPUT || step.delivery == internal::KeyDelivery::BOTH))
                    || step.has_mouse;
    any_waited_timing = any_waited_timing || step.hold_frames > 0 || step.wait_after_ms > 0 || step.wait_after_frames > 0;
    parsed_steps.push_back(std::move(step));
  }

  if (!wait && (parsed_steps.size() > 1u || any_waited_timing)) {
    throw std::invalid_argument("wait=false is only supported for a single step without holdFrames, waitAfterMs, or waitAfterFrames.");
  }

  const std::uint32_t device_index = context.resolve_device_index(arguments);
  const HWND hwnd = context.get_primary_swapchain_hwnd(device_index);
  const bool needs_hwnd = any_keyboard || any_mouse || any_spoof_focus;
  if (needs_hwnd && (hwnd == nullptr || IsWindow(hwnd) == FALSE)) {
    throw std::runtime_error("Primary swapchain window is unavailable for virtual input.");
  }

  // Lazy detour installation on first use.
  bool raw_input_hook_ok = false;
  bool focus_hooks_ok = false;
  std::size_t xinput_hooks = 0u;
  {
    bool install_user32 = false;
    bool scan_xinput = false;
    {
      const std::unique_lock lock(internal::g_state.mutex);
      if (!internal::g_state.user32_hooks_attempted) {
        internal::g_state.user32_hooks_attempted = true;
        install_user32 = true;
      }
      if (internal::g_state.xinput_hook_count == 0u && any_gamepad) {
        scan_xinput = true;
      }
    }

    if (install_user32) {
      HANDLE found_keyboard = nullptr;
      HANDLE found_mouse = nullptr;
      UINT device_count = 0u;
      if (GetRawInputDeviceList(nullptr, &device_count, sizeof(RAWINPUTDEVICELIST)) == 0u && device_count > 0u) {
        std::vector<RAWINPUTDEVICELIST> devices(device_count);
        const UINT written = GetRawInputDeviceList(devices.data(), &device_count, sizeof(RAWINPUTDEVICELIST));
        if (written != static_cast<UINT>(-1)) {
          for (UINT i = 0u; i < written; ++i) {
            if (devices[i].dwType == RIM_TYPEKEYBOARD && found_keyboard == nullptr) {
              found_keyboard = devices[i].hDevice;
            } else if (devices[i].dwType == RIM_TYPEMOUSE && found_mouse == nullptr) {
              found_mouse = devices[i].hDevice;
            }
          }
        }
      }

      bool installed = false;
      if (HMODULE user32 = GetModuleHandleW(L"user32.dll"); user32 != nullptr) {
        const auto res = renodx::utils::detour::Install(user32, internal::USER32_EXPORTS);
        installed = (res.failed == 0u && res.Active() > 0u);
      }

      const std::unique_lock lock(internal::g_state.mutex);
      internal::g_state.keyboard_device = found_keyboard;
      internal::g_state.mouse_device = found_mouse;
      internal::g_state.user32_hooks_installed = installed;
      internal::g_state.raw_input_hook_installed = (internal::g_real_get_raw_input_data != nullptr);
      internal::g_state.focus_hooks_installed = (internal::g_real_get_foreground_window != nullptr);
    }

    if (scan_xinput) {
      wchar_t system_dir_buf[MAX_PATH] = {};
      const UINT sys_len = GetSystemDirectoryW(system_dir_buf, MAX_PATH);
      std::wstring system_dir(system_dir_buf, sys_len);
      for (auto& ch : system_dir) {
        ch = static_cast<wchar_t>(std::towlower(ch));
      }

      struct ModuleCandidate {
        HMODULE module = nullptr;
        std::wstring path_lower;
        bool in_system_dir = false;
      };
      std::vector<ModuleCandidate> candidates;

      HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, GetCurrentProcessId());
      if (snapshot != INVALID_HANDLE_VALUE) {
        MODULEENTRY32W entry = {.dwSize = sizeof(MODULEENTRY32W)};
        if (Module32FirstW(snapshot, &entry) != FALSE) {
          do {
            std::wstring name_lower(entry.szModule);
            for (auto& ch : name_lower) {
              ch = static_cast<wchar_t>(std::towlower(ch));
            }
            if (name_lower != L"xinput1_4.dll"
                && name_lower != L"xinput1_3.dll"
                && name_lower != L"xinput9_1_0.dll"
                && name_lower != L"xinputuap.dll") {
              continue;
            }
            std::wstring path_lower(entry.szExePath);
            for (auto& ch : path_lower) {
              ch = static_cast<wchar_t>(std::towlower(ch));
            }
            const bool in_sys = !system_dir.empty() && path_lower.starts_with(system_dir);
            candidates.push_back(ModuleCandidate{
                .module = entry.hModule,
                .path_lower = std::move(path_lower),
                .in_system_dir = in_sys,
            });
          } while (Module32NextW(snapshot, &entry) != FALSE);
        }
        CloseHandle(snapshot);
      }

      std::ranges::stable_sort(candidates, [](const ModuleCandidate& a, const ModuleCandidate& b) {
        return a.in_system_dir && !b.in_system_dir;
      });

      std::vector<renodx::utils::detour::Function> xinput_functions;
      std::vector<FARPROC> hooked_procs;
      std::size_t slot_index = 0u;
      for (const auto& candidate : candidates) {
        if (slot_index >= internal::MAX_XINPUT_SLOTS) break;
        FARPROC get_state_proc = GetProcAddress(candidate.module, "XInputGetState");
        if (get_state_proc == nullptr) {
          get_state_proc = GetProcAddress(candidate.module, MAKEINTRESOURCEA(2));
        }
        if (get_state_proc == nullptr) continue;
        if (std::ranges::find(hooked_procs, get_state_proc) != hooked_procs.end()) continue;
        hooked_procs.push_back(get_state_proc);

        FARPROC get_state_ex_proc = GetProcAddress(candidate.module, MAKEINTRESOURCEA(100));
        FARPROC get_caps_proc = GetProcAddress(candidate.module, "XInputGetCapabilities");

        internal::g_xinput_slots[slot_index].real_get_state =
            reinterpret_cast<DWORD(WINAPI*)(DWORD, XINPUT_STATE*)>(get_state_proc);
        xinput_functions.emplace_back(
            &internal::g_xinput_slots[slot_index].real_get_state,
            internal::XINPUT_GET_STATE_HOOKS[slot_index]);

        if (get_state_ex_proc != nullptr
            && get_state_ex_proc != get_state_proc
            && std::ranges::find(hooked_procs, get_state_ex_proc) == hooked_procs.end()) {
          hooked_procs.push_back(get_state_ex_proc);
          internal::g_xinput_slots[slot_index].real_get_state_ex =
              reinterpret_cast<DWORD(WINAPI*)(DWORD, XINPUT_STATE*)>(get_state_ex_proc);
          xinput_functions.emplace_back(
              &internal::g_xinput_slots[slot_index].real_get_state_ex,
              internal::XINPUT_GET_STATE_EX_HOOKS[slot_index]);
        }

        if (get_caps_proc != nullptr
            && std::ranges::find(hooked_procs, get_caps_proc) == hooked_procs.end()) {
          hooked_procs.push_back(get_caps_proc);
          internal::g_xinput_slots[slot_index].real_get_caps =
              reinterpret_cast<DWORD(WINAPI*)(DWORD, DWORD, XINPUT_CAPABILITIES*)>(get_caps_proc);
          xinput_functions.emplace_back(
              &internal::g_xinput_slots[slot_index].real_get_caps,
              internal::XINPUT_GET_CAPS_HOOKS[slot_index]);
        }
        ++slot_index;
      }

      std::size_t installed_count = 0u;
      if (!xinput_functions.empty()) {
        try {
          renodx::utils::detour::Install(xinput_functions);
          installed_count = slot_index;
        } catch (const std::exception& error) {
          reshade::log::message(
              reshade::log::level::warning,
              std::format("devkit::virtual_input::HandleSendInputTool(XInput detour install failed: {})", error.what())
                  .c_str());
          for (std::size_t i = 0u; i < slot_index; ++i) {
            internal::g_xinput_slots[i] = {};
          }
          installed_count = 0u;
        }
      }
      const std::unique_lock lock(internal::g_state.mutex);
      internal::g_state.xinput_hook_count = installed_count;
    }

    const std::shared_lock lock(internal::g_state.mutex);
    raw_input_hook_ok = internal::g_state.raw_input_hook_installed;
    focus_hooks_ok = internal::g_state.focus_hooks_installed;
    xinput_hooks = internal::g_state.xinput_hook_count;
  }

  if (any_raw_input && !raw_input_hook_ok) {
    throw std::runtime_error("Failed to install user32!GetRawInputData hook required for raw_input delivery.");
  }
  if (any_gamepad && xinput_hooks == 0u) {
    throw std::runtime_error("No loaded XInput DLL could be hooked for virtual gamepad input.");
  }

  auto convert_stick = [](double v) -> SHORT {
    const double scaled = (v >= 0.0) ? (v * 32767.0) : (v * 32768.0);
    return static_cast<SHORT>(std::clamp(std::llround(scaled), -32768LL, 32767LL));
  };
  auto convert_trigger = [](double v) -> BYTE {
    return static_cast<BYTE>(std::clamp(std::llround(v * 255.0), 0LL, 255LL));
  };

  const auto call_start_time = std::chrono::steady_clock::now();
  const auto call_deadline = call_start_time + std::chrono::milliseconds(timeout_ms);
  const std::uint64_t call_start_frame = internal::g_present_count.load(std::memory_order_relaxed);
  bool cancelled = false;
  bool timed_out = false;

  auto sleep_until_ms_or_frames = [&](bool has_time,
                                      std::chrono::steady_clock::time_point target_time,
                                      bool has_frame,
                                      std::uint64_t target_frame,
                                      bool keep_focus_spoof) {
    while (true) {
      const auto loop_now = std::chrono::steady_clock::now();
      const bool time_done = !has_time || (loop_now >= target_time);
      const bool frame_done = !has_frame || (internal::g_present_count.load(std::memory_order_relaxed) >= target_frame);
      if (time_done && frame_done) {
        return;
      }
      if (renodx::utils::mcp::Server::IsCurrentRequestCancelled()
          || internal::g_shutdown_requested.load(std::memory_order_acquire)) {
        cancelled = true;
        return;
      }
      if (loop_now >= call_deadline) {
        timed_out = true;
        return;
      }
      if (keep_focus_spoof && hwnd != nullptr) {
        const std::unique_lock lock(internal::g_state.mutex);
        const auto min_spoof = loop_now + std::chrono::milliseconds(internal::FOCUS_SPOOF_TAIL_MS);
        if (internal::g_state.focus_spoof_until < min_spoof) {
          internal::g_state.focus_target_hwnd = hwnd;
          internal::g_state.focus_spoof_until = loop_now + std::chrono::milliseconds(internal::FOCUS_SPOOF_TAIL_MS + 200u);
          internal::g_focus_spoof_active.store(true, std::memory_order_release);
        }
      }
      auto sleep_budget = std::chrono::milliseconds(10);
      if (has_time && !time_done) {
        const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(target_time - loop_now);
        if (remaining < sleep_budget) {
          sleep_budget = remaining;
        }
      }
      const auto deadline_remaining = std::chrono::duration_cast<std::chrono::milliseconds>(call_deadline - loop_now);
      if (deadline_remaining < sleep_budget) {
        sleep_budget = deadline_remaining;
      }
      if (sleep_budget > std::chrono::milliseconds(0)) {
        std::this_thread::sleep_for(sleep_budget);
      } else {
        std::this_thread::yield();
      }
    }
  };

  json steps_summary = json::array();
  std::size_t steps_completed = 0u;

  for (std::size_t step_index = 0u; step_index < parsed_steps.size(); ++step_index) {
    if (renodx::utils::mcp::Server::IsCurrentRequestCancelled()
        || internal::g_shutdown_requested.load(std::memory_order_acquire)) {
      cancelled = true;
      break;
    }
    if (std::chrono::steady_clock::now() >= call_deadline) {
      timed_out = true;
      break;
    }

    const auto& step = parsed_steps[step_index];
    const auto step_start_time = std::chrono::steady_clock::now();
    const std::uint64_t step_start_frame = internal::g_present_count.load(std::memory_order_relaxed);
    const bool step_has_input = step.has_keyboard || step.has_mouse || step.has_gamepad;

    if (step.clear) {
      ClearAll();
    }

    if (step_has_input) {
      const auto now = std::chrono::steady_clock::now();
      HANDLE keyboard_device = nullptr;
      HANDLE mouse_device = nullptr;
      std::uint32_t owned_gamepad_packet = 0u;
      std::vector<internal::PendingRelease> wait_owned_releases;
      bool notify_device_change = false;
      bool notify_activation = false;

      {
        const std::unique_lock lock(internal::g_state.mutex);
        keyboard_device = internal::g_state.keyboard_device;
        mouse_device = internal::g_state.mouse_device;

        if (step.spoof_focus && hwnd != nullptr) {
          const auto extra_ms = step.hold_ms + step.wait_after_ms
                                + ((step.hold_frames > 0 || step.wait_after_frames > 0) ? 500 : 0)
                                + static_cast<std::int64_t>(internal::FOCUS_SPOOF_TAIL_MS);
          const auto spoof_deadline = now + std::chrono::milliseconds(extra_ms);
          internal::g_state.focus_target_hwnd = hwnd;
          if (spoof_deadline > internal::g_state.focus_spoof_until) {
            internal::g_state.focus_spoof_until = spoof_deadline;
          }
        }

        if ((step.has_mouse || step.spoof_focus) && hwnd != nullptr
            && internal::g_real_get_foreground_window != nullptr
            && internal::g_real_get_foreground_window() != hwnd
            && internal::g_real_clip_cursor != nullptr
            && internal::g_real_set_cursor_pos != nullptr) {
          internal::g_cursor_guard_active.store(true, std::memory_order_release);
          internal::g_state.focus_target_hwnd = hwnd;
          if (internal::g_state.activation_notified_hwnd != hwnd) {
            internal::g_state.activation_notified_hwnd = hwnd;
            notify_activation = true;
          }
        }

        if (step.has_mouse && hwnd != nullptr && internal::g_state.virtual_cursor_until <= now) {
          RECT client_rect = {};
          if (GetClientRect(hwnd, &client_rect) != FALSE) {
            POINT center = {
                .x = (client_rect.right - client_rect.left) / 2,
                .y = (client_rect.bottom - client_rect.top) / 2,
            };
            if (ClientToScreen(hwnd, &center) != FALSE) {
              internal::g_state.virtual_cursor_x = center.x;
              internal::g_state.virtual_cursor_y = center.y;
            }
          }
          internal::g_state.virtual_cursor_until = now + std::chrono::milliseconds(step.hold_ms + 200);
        }

        const auto deadline = now + std::chrono::milliseconds(step.hold_ms);
        for (const auto& key : step.keys) {
          auto& hold = internal::g_state.key_holds[key.vkey];
          hold.hwnd = hwnd;
          hold.delivery = step.delivery;
          hold.scan_code = key.scan_code;
          hold.extended = key.extended;
          hold.is_mouse_button = false;
          hold.mouse_up_flag = 0u;
          if (wait) {
            ++hold.wait_count;
            wait_owned_releases.push_back(internal::PendingRelease{
                .hwnd = hwnd,
                .vkey = key.vkey,
                .delivery = step.delivery,
                .scan_code = key.scan_code,
                .extended = key.extended,
                .is_mouse_button = false,
                .mouse_up_flag = 0u,
            });
          } else {
            hold.has_deadline = true;
            hold.expires_at = std::max(hold.expires_at, deadline);
          }
        }

        for (const auto& btn : step.mouse_buttons) {
          auto& hold = internal::g_state.key_holds[btn.vkey];
          hold.hwnd = hwnd;
          hold.delivery = internal::KeyDelivery::RAW_INPUT;
          hold.scan_code = 0u;
          hold.extended = false;
          hold.is_mouse_button = true;
          hold.mouse_up_flag = btn.up_flag;
          if (wait) {
            ++hold.wait_count;
            wait_owned_releases.push_back(internal::PendingRelease{
                .hwnd = hwnd,
                .vkey = btn.vkey,
                .delivery = internal::KeyDelivery::RAW_INPUT,
                .scan_code = 0u,
                .extended = false,
                .is_mouse_button = true,
                .mouse_up_flag = btn.up_flag,
            });
          } else {
            hold.has_deadline = true;
            hold.expires_at = std::max(hold.expires_at, deadline);
          }
        }

        if (step.has_gamepad) {
          auto& gp = internal::g_state.gamepads[step.gp_user];
          const bool was_connected = gp.connected;
          gp.active = true;
          gp.connected = step.keep_connected;
          gp.has_deadline = !wait;
          gp.expires_at = (wait ? std::chrono::steady_clock::time_point{} : deadline);
          gp.gamepad = XINPUT_GAMEPAD{
              .wButtons = step.gp_buttons,
              .bLeftTrigger = convert_trigger(step.opt_lt.value_or(0.0)),
              .bRightTrigger = convert_trigger(step.opt_rt.value_or(0.0)),
              .sThumbLX = convert_stick(step.opt_lx.value_or(0.0)),
              .sThumbLY = convert_stick(step.opt_ly.value_or(0.0)),
              .sThumbRX = convert_stick(step.opt_rx.value_or(0.0)),
              .sThumbRY = convert_stick(step.opt_ry.value_or(0.0)),
          };
          ++gp.packet_number;
          owned_gamepad_packet = gp.packet_number;
          notify_device_change = !was_connected;
        }

        internal::UpdateFastPathFlagsLocked();
      }

      // Pure in-process notifications only; never steal OS focus or clip the user's cursor.
      if (notify_activation && hwnd != nullptr && IsWindow(hwnd) != FALSE) {
        PostMessageW(hwnd, WM_ACTIVATEAPP, TRUE, 0);
        PostMessageW(hwnd, WM_ACTIVATE, WA_ACTIVE, 0);
        PostMessageW(hwnd, WM_SETFOCUS, 0, 0);
      }
      if (notify_device_change && hwnd != nullptr && IsWindow(hwnd) != FALSE) {
        PostMessageW(hwnd, WM_DEVICECHANGE, 0x0007u, 0);  // DBT_DEVNODES_CHANGED
      }

      struct HoldReleaseGuard {
        bool armed = false;
        bool owns_gamepad = false;
        std::uint32_t gamepad_user = 0u;
        std::uint32_t gamepad_packet = 0u;
        std::vector<internal::PendingRelease>* releases = nullptr;

        ~HoldReleaseGuard() {
          if (!armed) return;
          std::vector<internal::PendingRelease> to_post;
          {
            const std::unique_lock lock(internal::g_state.mutex);
            if (releases != nullptr) {
              for (const auto& release : *releases) {
                auto& hold = internal::g_state.key_holds[release.vkey];
                if (hold.wait_count == 0u) continue;
                --hold.wait_count;
                if (hold.wait_count == 0u && !hold.has_deadline) {
                  to_post.push_back(release);
                  hold = internal::KeyHold{};
                }
              }
            }
            if (owns_gamepad) {
              auto& gp = internal::g_state.gamepads[gamepad_user];
              if (gp.active && gp.packet_number == gamepad_packet) {
                gp.active = false;
                gp.has_deadline = false;
                gp.gamepad = XINPUT_GAMEPAD{};
                ++gp.packet_number;
              }
            }
            internal::UpdateFastPathFlagsLocked();
          }
          if (!to_post.empty()) {
            internal::PostPendingReleases(to_post);
          }
        }
      } release_guard{
          .armed = wait,
          .owns_gamepad = wait && step.has_gamepad,
          .gamepad_user = step.gp_user,
          .gamepad_packet = owned_gamepad_packet,
          .releases = &wait_owned_releases,
      };

      // Emit keyboard down events.
      for (const auto& key : step.keys) {
        if (step.delivery == internal::KeyDelivery::RAW_INPUT || step.delivery == internal::KeyDelivery::BOTH) {
          RAWINPUT packet = {
              .header = {
                  .dwType = RIM_TYPEKEYBOARD,
                  .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)),
                  .hDevice = keyboard_device,
                  .wParam = RIM_INPUT,
              },
          };
          packet.data.keyboard = RAWKEYBOARD{
              .MakeCode = key.scan_code,
              .Flags = static_cast<USHORT>(RI_KEY_MAKE | (key.extended ? RI_KEY_E0 : 0u)),
              .Reserved = 0u,
              .VKey = key.vkey,
              .Message = WM_KEYDOWN,
              .ExtraInformation = 0u,
          };
          internal::PostRawInputPacket(hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWKEYBOARD)));
        }
        if (step.delivery == internal::KeyDelivery::WINDOW_MESSAGE || step.delivery == internal::KeyDelivery::BOTH) {
          const LPARAM lparam = static_cast<LPARAM>(
              1u
              | (static_cast<std::uint32_t>(key.scan_code) << 16u)
              | (key.extended ? (1u << 24u) : 0u));
          PostMessageW(hwnd, WM_KEYDOWN, static_cast<WPARAM>(key.vkey), lparam);
        }
      }

      // Emit mouse button down events and wheel event.
      for (const auto& btn : step.mouse_buttons) {
        RAWINPUT packet = {
            .header = {
                .dwType = RIM_TYPEMOUSE,
                .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)),
                .hDevice = mouse_device,
                .wParam = RIM_INPUT,
            },
        };
        packet.data.mouse.usFlags = MOUSE_MOVE_RELATIVE;
        packet.data.mouse.usButtonFlags = btn.down_flag;
        internal::PostRawInputPacket(hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)));
      }
      if (step.mouse_wheel != 0) {
        RAWINPUT packet = {
            .header = {
                .dwType = RIM_TYPEMOUSE,
                .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)),
                .hDevice = mouse_device,
                .wParam = RIM_INPUT,
            },
        };
        packet.data.mouse.usFlags = MOUSE_MOVE_RELATIVE;
        packet.data.mouse.usButtonFlags = RI_MOUSE_WHEEL;
        packet.data.mouse.usButtonData = static_cast<USHORT>(static_cast<std::int16_t>(std::clamp(step.mouse_wheel, -32768, 32767)));
        internal::PostRawInputPacket(hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)));
      }

      auto post_mouse_delta = [&](std::int32_t dx, std::int32_t dy) {
        if (dx == 0 && dy == 0) return;
        {
          const std::unique_lock lock(internal::g_state.mutex);
          internal::g_state.virtual_cursor_x += dx;
          internal::g_state.virtual_cursor_y += dy;
          internal::g_state.virtual_cursor_until = std::chrono::steady_clock::now() + std::chrono::milliseconds(step.hold_ms + 200);
          internal::g_virtual_cursor_active.store(true, std::memory_order_release);
        }
        RAWINPUT packet = {
            .header = {
                .dwType = RIM_TYPEMOUSE,
                .dwSize = static_cast<DWORD>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)),
                .hDevice = mouse_device,
                .wParam = RIM_INPUT,
            },
        };
        packet.data.mouse.usFlags = MOUSE_MOVE_RELATIVE;
        packet.data.mouse.lLastX = dx;
        packet.data.mouse.lLastY = dy;
        internal::PostRawInputPacket(hwnd, packet, static_cast<UINT>(sizeof(RAWINPUTHEADER) + sizeof(RAWMOUSE)));
      };

      if (wait) {
        std::int32_t emitted_dx = 0;
        std::int32_t emitted_dy = 0;
        const std::int64_t step_count = ((step.mouse_dx != 0 || step.mouse_dy != 0) ? step.steps : 1);
        const auto hold_start = std::chrono::steady_clock::now();
        const std::uint64_t hold_start_frame = internal::g_present_count.load(std::memory_order_relaxed);
        const bool has_hold_time = step.hold_ms > 0;
        const bool has_hold_frame = step.hold_frames > 0;

        for (std::int64_t interp = 1; interp <= step_count; ++interp) {
          if (step.mouse_dx != 0 || step.mouse_dy != 0) {
            const std::int32_t target_dx = static_cast<std::int32_t>((static_cast<std::int64_t>(step.mouse_dx) * interp) / step_count);
            const std::int32_t target_dy = static_cast<std::int32_t>((static_cast<std::int64_t>(step.mouse_dy) * interp) / step_count);
            post_mouse_delta(target_dx - emitted_dx, target_dy - emitted_dy);
            emitted_dx = target_dx;
            emitted_dy = target_dy;
          }

          const auto interp_target_time = hold_start + std::chrono::milliseconds((step.hold_ms * interp) / step_count);
          const std::uint64_t interp_target_frame = hold_start_frame
                                                    + static_cast<std::uint64_t>((step.hold_frames * interp) / step_count);
          sleep_until_ms_or_frames(has_hold_time, interp_target_time, has_hold_frame, interp_target_frame, step.spoof_focus);
          if (cancelled || timed_out) break;
        }

        if (!cancelled && !timed_out && (has_hold_time || has_hold_frame)) {
          sleep_until_ms_or_frames(
              has_hold_time,
              hold_start + std::chrono::milliseconds(step.hold_ms),
              has_hold_frame,
              hold_start_frame + static_cast<std::uint64_t>(step.hold_frames),
              step.spoof_focus);
        }
      } else if (step.mouse_dx != 0 || step.mouse_dy != 0) {
        std::int32_t emitted_dx = 0;
        std::int32_t emitted_dy = 0;
        for (std::int64_t interp = 1; interp <= step.steps; ++interp) {
          const std::int32_t target_dx = static_cast<std::int32_t>((static_cast<std::int64_t>(step.mouse_dx) * interp) / step.steps);
          const std::int32_t target_dy = static_cast<std::int32_t>((static_cast<std::int64_t>(step.mouse_dy) * interp) / step.steps);
          post_mouse_delta(target_dx - emitted_dx, target_dy - emitted_dy);
          emitted_dx = target_dx;
          emitted_dy = target_dy;
        }
      }
    } else if (wait && (step.hold_ms > 0 || step.hold_frames > 0)) {
      const auto hold_start = std::chrono::steady_clock::now();
      const std::uint64_t hold_start_frame = internal::g_present_count.load(std::memory_order_relaxed);
      sleep_until_ms_or_frames(
          step.hold_ms > 0,
          hold_start + std::chrono::milliseconds(step.hold_ms),
          step.hold_frames > 0,
          hold_start_frame + static_cast<std::uint64_t>(step.hold_frames),
          step.spoof_focus);
    }

    if (wait && !cancelled && !timed_out && (step.wait_after_ms > 0 || step.wait_after_frames > 0)) {
      const auto wait_start = std::chrono::steady_clock::now();
      const std::uint64_t wait_start_frame = internal::g_present_count.load(std::memory_order_relaxed);
      sleep_until_ms_or_frames(
          step.wait_after_ms > 0,
          wait_start + std::chrono::milliseconds(step.wait_after_ms),
          step.wait_after_frames > 0,
          wait_start_frame + static_cast<std::uint64_t>(step.wait_after_frames),
          step.spoof_focus && !step.clear);
    }

    const bool step_completed = !cancelled && !timed_out;
    if (step_completed) {
      ++steps_completed;
    }

    json step_keys = json::array();
    for (const auto& key : step.keys) {
      step_keys.push_back(key.name);
    }
    json step_mouse_buttons = json::array();
    for (const auto& btn : step.mouse_buttons) {
      step_mouse_buttons.push_back(btn.name);
    }
    const auto step_elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                     std::chrono::steady_clock::now() - step_start_time)
                                     .count();
    steps_summary.push_back(json{
        {"index", step_index},
        {"keys", std::move(step_keys)},
        {"mouseButtons", std::move(step_mouse_buttons)},
        {"mouseDeltaX", step.mouse_dx},
        {"mouseDeltaY", step.mouse_dy},
        {"mouseWheel", step.mouse_wheel},
        {"gamepadActive", step.has_gamepad},
        {"clear", step.clear},
        {"holdMs", step.hold_ms},
        {"holdFrames", step.hold_frames},
        {"waitAfterMs", step.wait_after_ms},
        {"waitAfterFrames", step.wait_after_frames},
        {"startFrame", step_start_frame},
        {"endFrame", internal::g_present_count.load(std::memory_order_relaxed)},
        {"elapsedMs", step_elapsed_ms},
        {"completed", step_completed},
    });

    if (!step_completed) {
      break;
    }
  }

  const std::uint64_t call_end_frame = internal::g_present_count.load(std::memory_order_relaxed);
  const auto& summary_step = parsed_steps.front();
  json keys_sent = json::array();
  for (const auto& key : summary_step.keys) {
    keys_sent.push_back(key.name);
  }
  json mouse_buttons_sent = json::array();
  for (const auto& btn : summary_step.mouse_buttons) {
    mouse_buttons_sent.push_back(btn.name);
  }

  std::string result_text;
  if (cancelled) {
    result_text = (is_sequence
                       ? std::format("Virtual input cancelled and released after {}/{} step(s).", steps_completed, parsed_steps.size())
                       : "Virtual input cancelled and released.");
  } else if (timed_out) {
    result_text = std::format("Virtual input timed out after {}/{} step(s).", steps_completed, parsed_steps.size());
  } else if (is_sequence) {
    result_text = std::format("Executed {} virtual input step(s).", steps_completed);
  } else {
    result_text = "Sent virtual input.";
  }

  return ToolResult{
      .text = std::move(result_text),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"hwnd", hwnd != nullptr ? std::format("0x{:X}", reinterpret_cast<std::uintptr_t>(hwnd)) : std::string()},
          {"hooksInstalled", raw_input_hook_ok},
          {"focusHooksInstalled", focus_hooks_ok},
          {"xinputHookCount", xinput_hooks},
          {"delivery", summary_step.delivery_str},
          {"holdMs", summary_step.hold_ms},
          {"holdFrames", summary_step.hold_frames},
          {"waitAfterMs", summary_step.wait_after_ms},
          {"waitAfterFrames", summary_step.wait_after_frames},
          {"steps", summary_step.steps},
          {"waited", wait},
          {"cancelled", cancelled},
          {"timedOut", timed_out},
          {"spoofFocus", summary_step.spoof_focus},
          {"keysSent", std::move(keys_sent)},
          {"mouseButtonsSent", std::move(mouse_buttons_sent)},
          {"mouseDeltaX", summary_step.mouse_dx},
          {"mouseDeltaY", summary_step.mouse_dy},
          {"mouseWheel", summary_step.mouse_wheel},
          {"gamepadActive", summary_step.has_gamepad},
          {"gamepadUserIndex", summary_step.gp_user},
          {"gamepadKeepConnected", summary_step.keep_connected},
          {"sequenceMode", is_sequence},
          {"stepsRequested", parsed_steps.size()},
          {"stepsCompleted", steps_completed},
          {"startFrame", call_start_frame},
          {"endFrame", call_end_frame},
          {"stepsSummary", std::move(steps_summary)},
          {"telemetry", internal::BuildTelemetryJson()},
      },
  };
}

}  // namespace renodx::addons::devkit::mcp::virtual_input

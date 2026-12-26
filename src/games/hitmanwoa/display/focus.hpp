/*
 * Copyright (C) 2026 Musa Haji
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <intrin.h>
#include <Windows.h>

// The game uses DirectInput 8; dinput.h needs the version before it is included.
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <Xinput.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <mutex>
#include <vector>

#include <include/reshade.hpp>

#include "../../../utils/detour.hpp"
#include "../../../utils/log.hpp"
#include "../../../utils/windowing.hpp"
#include "./borderless.hpp"
#include "./game_swapchain.hpp"

// In exclusive fullscreen the game drops fullscreen and HDR on focus loss and only sometimes recovers, so while
// fullscreen is faked, focus loss is hidden from it. Minimizing isn't hidden: the game sizes itself from the window.
// While it is really in the background, in any window mode, its keyboard, mouse and XInput pad reads come back empty
// and its cursor clips are dropped. Only calls from the game's executable are affected. Pads the game reads through
// libScePad are not covered.
namespace hitmanwoa::display::focus {
namespace internal {

static std::atomic<HWND> game_window = nullptr;
static std::atomic<bool> is_really_active = true;

static uintptr_t game_module_begin = 0;
static uintptr_t game_module_size = 0;
static std::once_flag install_once;

static bool IsGameCall(void* return_address) {
  return reinterpret_cast<uintptr_t>(return_address) - game_module_begin < game_module_size;
}

static bool IsGameCallInBackground(void* return_address) {
  return !is_really_active && IsGameCall(return_address);
}

// Logs the first drop per source, showing which paths the game uses. Read first, since drops come many times a frame.
static void LogFirstDrop(std::atomic_flag* logged, const char* source) {
  if (logged->test(std::memory_order_relaxed)) return;
  if (!logged->test_and_set()) {
    renodx::utils::log::i("hitmanwoa: dropping the game's ", source, " input while it is in the background");
  }
}

static std::atomic_flag key_state_logged;
static std::atomic_flag keyboard_state_logged;
static std::atomic_flag cursor_logged;
static std::atomic_flag xinput_logged;
static std::atomic_flag direct_input_logged;
static std::atomic_flag message_queue_logged;
static std::atomic_flag window_message_logged;

// Presses, characters, moves and wheel turns. Releases still reach the game, so nothing it saw pressed stays held.
static bool IsPressOrMoveMessage(UINT message) {
  switch (message) {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
    case WM_CHAR:
    case WM_SYSCHAR:
    case WM_DEADCHAR:
    case WM_SYSDEADCHAR:
    case WM_MOUSEMOVE:
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONDBLCLK:
    case WM_MBUTTONDOWN:
    case WM_MBUTTONDBLCLK:
    case WM_XBUTTONDOWN:
    case WM_XBUTTONDBLCLK:
    case WM_MOUSEWHEEL:
    case WM_MOUSEHWHEEL:
      return true;
    default:
      return false;
  }
}

static decltype(&GetForegroundWindow) original_get_foreground_window = nullptr;
static decltype(&ClipCursor) original_clip_cursor = nullptr;
static decltype(&GetAsyncKeyState) original_get_async_key_state = nullptr;
static decltype(&GetKeyboardState) original_get_keyboard_state = nullptr;
static decltype(&GetCursorPos) original_get_cursor_pos = nullptr;
static decltype(&SetCursorPos) original_set_cursor_pos = nullptr;

// The game imports PeekMessageA and GetMessageW, not their other versions.
static decltype(&PeekMessageA) original_peek_message = nullptr;
static decltype(&GetMessageW) original_get_message = nullptr;

// Where the game last read or set the cursor while in front; relaxed, since nothing is ordered against it.
static std::atomic<POINT> last_game_cursor = POINT{};
static_assert(std::atomic<POINT>::is_always_lock_free);
// Spelled out because the SDK declares XInputGetState noexcept, which is part of its type.
using XInputGetStateFunction = DWORD(WINAPI*)(DWORD user_index, XINPUT_STATE* state);
static XInputGetStateFunction original_xinput_get_state = nullptr;

static HWND WINAPI OnGetForegroundWindow() {
  if (borderless::IsFakeFullscreen() && IsGameCallInBackground(_ReturnAddress())) return game_window;
  return original_get_foreground_window();
}

static BOOL WINAPI OnClipCursor(const RECT* rect) {
  if (rect != nullptr && IsGameCallInBackground(_ReturnAddress())) return TRUE;
  return original_clip_cursor(rect);
}

static SHORT WINAPI OnGetAsyncKeyState(int key) {
  if (IsGameCallInBackground(_ReturnAddress())) {
    LogFirstDrop(&key_state_logged, "GetAsyncKeyState");
    return 0;
  }
  return original_get_async_key_state(key);
}

static BOOL WINAPI OnGetKeyboardState(BYTE* key_state) {
  const BOOL result = original_get_keyboard_state(key_state);
  if (result != FALSE && key_state != nullptr && IsGameCallInBackground(_ReturnAddress())) {
    LogFirstDrop(&keyboard_state_logged, "GetKeyboardState");
    std::fill_n(key_state, 256, BYTE{0});
  }
  return result;
}

// The cursor reads as unmoved from where the game last saw it.
static BOOL WINAPI OnGetCursorPos(POINT* point) {
  const bool is_game_call = IsGameCall(_ReturnAddress());
  if (point != nullptr && is_game_call && !is_really_active) {
    LogFirstDrop(&cursor_logged, "cursor position");
    *point = last_game_cursor.load(std::memory_order_relaxed);
    return TRUE;
  }

  const BOOL result = original_get_cursor_pos(point);
  if (result != FALSE && point != nullptr && is_game_call) {
    last_game_cursor.store(*point, std::memory_order_relaxed);
  }
  return result;
}

// Drops the game's cursor moves in the background; a game that recenters the cursor reads back the center it set.
static BOOL WINAPI OnSetCursorPos(int x, int y) {
  const bool is_game_call = IsGameCall(_ReturnAddress());
  if (is_game_call) {
    last_game_cursor.store(POINT{.x = x, .y = y}, std::memory_order_relaxed);
  }
  if (is_game_call && !is_really_active) return TRUE;
  return original_set_cursor_pos(x, y);
}

static bool IsGameInputInBackground(const MSG& msg) {
  return !is_really_active && msg.hwnd != nullptr && msg.hwnd == game_window && IsPressOrMoveMessage(msg.message);
}

// The game can act on a message as it takes it from the queue, before the window procedure sees it.
static BOOL WINAPI OnPeekMessage(MSG* msg, HWND hwnd, UINT filter_min, UINT filter_max, UINT remove) {
  const bool is_game_call = IsGameCall(_ReturnAddress());
  while (true) {
    const BOOL result = original_peek_message(msg, hwnd, filter_min, filter_max, remove);
    if (result == FALSE || msg == nullptr || !is_game_call || !IsGameInputInBackground(*msg)) return result;

    LogFirstDrop(&message_queue_logged, "message queue");
    // A peek that leaves the message in the queue would find it again, so it is taken out.
    if ((remove & PM_REMOVE) == 0) {
      MSG dropped = {};
      original_peek_message(&dropped, msg->hwnd, msg->message, msg->message, PM_REMOVE);
    }
  }
}

static BOOL WINAPI OnGetMessage(MSG* msg, HWND hwnd, UINT filter_min, UINT filter_max) {
  const bool is_game_call = IsGameCall(_ReturnAddress());
  while (true) {
    const BOOL result = original_get_message(msg, hwnd, filter_min, filter_max);
    // 0 is WM_QUIT and -1 an error; both go back to the game.
    if (result == 0 || result == -1 || msg == nullptr || !is_game_call || !IsGameInputInBackground(*msg)) {
      return result;
    }
    LogFirstDrop(&message_queue_logged, "message queue");
  }
}

// A connected controller reads as centered sticks with nothing pressed.
static DWORD WINAPI OnXInputGetState(DWORD user_index, XINPUT_STATE* state) {
  const DWORD result = original_xinput_get_state(user_index, state);
  if (result == ERROR_SUCCESS && IsGameCallInBackground(_ReturnAddress())) {
    LogFirstDrop(&xinput_logged, "XInput");
    state->Gamepad = {};
  }
  return result;
}

static const std::array USER32_EXPORTS = {
    renodx::utils::detour::Export("GetForegroundWindow", &original_get_foreground_window, &OnGetForegroundWindow),
    renodx::utils::detour::Export("ClipCursor", &original_clip_cursor, &OnClipCursor),
    renodx::utils::detour::Export("GetAsyncKeyState", &original_get_async_key_state, &OnGetAsyncKeyState),
    renodx::utils::detour::Export("GetKeyboardState", &original_get_keyboard_state, &OnGetKeyboardState),
    renodx::utils::detour::Export("GetCursorPos", &original_get_cursor_pos, &OnGetCursorPos),
    renodx::utils::detour::Export("SetCursorPos", &original_set_cursor_pos, &OnSetCursorPos),
    renodx::utils::detour::Export("PeekMessageA", &original_peek_message, &OnPeekMessage),
    renodx::utils::detour::Export("GetMessageW", &original_get_message, &OnGetMessage),
};

static const std::array XINPUT_EXPORTS = {renodx::utils::detour::Export("XInputGetState", &original_xinput_get_state, &OnXInputGetState)};

constexpr std::size_t GET_DEVICE_STATE_INDEX = 9;  // IDirectInputDevice8::GetDeviceState
constexpr std::size_t GET_DEVICE_DATA_INDEX = 10;  // IDirectInputDevice8::GetDeviceData

// The A and W interfaces share their layout; only string parameters differ, and these have none.
using GetDeviceState = HRESULT(STDMETHODCALLTYPE*)(IDirectInputDevice8W* device, DWORD size, void* data);
using GetDeviceData = HRESULT(STDMETHODCALLTYPE*)(
    IDirectInputDevice8W* device, DWORD object_size, DIDEVICEOBJECTDATA* objects, DWORD* count, DWORD flags);

struct DeviceMethods {
  GetDeviceState get_device_state = nullptr;
  GetDeviceData get_device_data = nullptr;
};

// One entry for each of the W and A interfaces, whose functions may differ.
static std::array<DeviceMethods, 2> original_device_methods = {};
static std::vector<renodx::utils::detour::Function> direct_input_hooks;

// The SDK defines these in dxguid.lib, which this add-on doesn't link.
constexpr GUID IID_DIRECT_INPUT_8W = {
    .Data1 = 0xBF798031,
    .Data2 = 0x483A,
    .Data3 = 0x4DA2,
    .Data4 = {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00},
};
constexpr GUID IID_DIRECT_INPUT_8A = {
    .Data1 = 0xBF798030,
    .Data2 = 0x483A,
    .Data3 = 0x4DA2,
    .Data4 = {0xAA, 0x99, 0x5D, 0x64, 0xED, 0x36, 0x97, 0x00},
};
constexpr GUID GUID_SYS_KEYBOARD = {
    .Data1 = 0x6F1D2B61,
    .Data2 = 0xD5A0,
    .Data3 = 0x11CF,
    .Data4 = {0xBF, 0xC7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00},
};

// DIERR_NOTACQUIRED is what DirectInput returns to a game whose foreground-only device lost the foreground.
// SLOT indexes original_device_methods; dinput.h leaves INTERFACE defined as a macro.
template <std::size_t SLOT>
static HRESULT STDMETHODCALLTYPE OnGetDeviceState(IDirectInputDevice8W* device, DWORD size, void* data) {
  if (IsGameCallInBackground(_ReturnAddress())) {
    LogFirstDrop(&direct_input_logged, "DirectInput");
    return DIERR_NOTACQUIRED;
  }
  return original_device_methods[SLOT].get_device_state(device, size, data);
}

template <std::size_t SLOT>
static HRESULT STDMETHODCALLTYPE OnGetDeviceData(
    IDirectInputDevice8W* device, DWORD object_size, DIDEVICEOBJECTDATA* objects, DWORD* count, DWORD flags) {
  const HRESULT result = original_device_methods[SLOT].get_device_data(device, object_size, objects, count, flags);
  if (!IsGameCallInBackground(_ReturnAddress())) return result;

  // Still read, so background input doesn't arrive once the game is in front.
  LogFirstDrop(&direct_input_logged, "DirectInput");
  if (count != nullptr) {
    *count = 0;
  }
  return DIERR_NOTACQUIRED;
}

static bool OnWindowMessage(
    HWND /*hwnd*/, UINT message, WPARAM wparam, LPARAM /*lparam*/, LRESULT* result, void* /*context*/) {
  if (message == WM_ACTIVATEAPP) {
    is_really_active = (wparam != FALSE);
  }

  // The cursor can cross the game's window while another has focus; a click activates the game before its button
  // message.
  if (!is_really_active && IsPressOrMoveMessage(message)) {
    LogFirstDrop(&window_message_logged, "window message");
    *result = 0;
    return true;
  }

  if (!borderless::IsFakeFullscreen()) return false;

  switch (message) {
    case WM_ACTIVATEAPP:
      if (wparam != FALSE) return false;
      break;
    case WM_ACTIVATE:
      if (LOWORD(wparam) != WA_INACTIVE) return false;
      break;
    case WM_KILLFOCUS:
      break;
    default:
      return false;
  }

  // Each of these messages is answered with zero when handled.
  *result = 0;
  return true;
}

static void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (resize || !IsGameSwapchain(swapchain)) return;

  auto* hwnd = static_cast<HWND>(swapchain->get_hwnd());
  if (game_window.exchange(hwnd) == hwnd) return;

  // WM_ACTIVATEAPP keeps the flag current once the hook is in; without the hook the game counts as active for good.
  // The seed goes by application, as the message does.
  const bool is_hooked = renodx::utils::windowing::HookSwapchainWindowProc(hwnd, &OnWindowMessage);
  DWORD foreground_process = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &foreground_process);
  is_really_active = !is_hooked || foreground_process == GetCurrentProcessId();

  std::call_once(install_once, []() {
    const auto* game_module = reinterpret_cast<const std::byte*>(GetModuleHandleW(nullptr));
    const auto* dos_header = reinterpret_cast<const IMAGE_DOS_HEADER*>(game_module);
    const auto* nt_headers = reinterpret_cast<const IMAGE_NT_HEADERS*>(game_module + dos_header->e_lfanew);
    game_module_begin = reinterpret_cast<uintptr_t>(game_module);
    game_module_size = nt_headers->OptionalHeader.SizeOfImage;

    try {
      const auto result = renodx::utils::detour::Install(GetModuleHandleW(L"user32.dll"), USER32_EXPORTS);
      if (!result.Complete()) {
        renodx::utils::log::e("hitmanwoa: hooked ", result.Active(), " of ", result.requested, " focus functions");
      }
    } catch (const std::exception& error) {
      renodx::utils::log::e("hitmanwoa: could not hook the focus functions: ", error.what());
    }

    // XInput 9.1.0 and DirectInput 8 are imports of the game, so both are already loaded and stay loaded.
    if (const HMODULE xinput = GetModuleHandleW(L"xinput9_1_0.dll"); xinput != nullptr) {
      try {
        if (!renodx::utils::detour::Install(xinput, XINPUT_EXPORTS).Complete()) {
          renodx::utils::log::e("hitmanwoa: could not hook XInputGetState");
        }
      } catch (const std::exception& error) {
        renodx::utils::log::e("hitmanwoa: could not hook XInput: ", error.what());
      }
    }

    const HMODULE dinput = GetModuleHandleW(L"dinput8.dll");
    if (dinput == nullptr) return;
    const auto create = reinterpret_cast<decltype(&DirectInput8Create)>(GetProcAddress(dinput, "DirectInput8Create"));
    if (create == nullptr) return;

    // A keyboard device made here leads to the functions keyboard and mouse devices call. With ReShade those are
    // ReShade's hooks, which other device types don't go through.
    const std::array interface_ids = {&IID_DIRECT_INPUT_8W, &IID_DIRECT_INPUT_8A};
    for (std::size_t slot = 0; slot < interface_ids.size(); ++slot) {
      IDirectInput8W* direct_input = nullptr;
      if (FAILED(create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, *interface_ids[slot],
                        reinterpret_cast<void**>(&direct_input), nullptr))) {
        continue;
      }
      IDirectInputDevice8W* keyboard = nullptr;
      if (SUCCEEDED(direct_input->CreateDevice(GUID_SYS_KEYBOARD, &keyboard, nullptr))) {
        void* const* methods = *reinterpret_cast<void* const**>(keyboard);
        original_device_methods[slot] = {
            .get_device_state = reinterpret_cast<GetDeviceState>(methods[GET_DEVICE_STATE_INDEX]),
            .get_device_data = reinterpret_cast<GetDeviceData>(methods[GET_DEVICE_DATA_INDEX]),
        };
        keyboard->Release();
      }
      direct_input->Release();
    }

    // A function both interfaces share is hooked once.
    auto& [wide, ansi] = original_device_methods;
    if (wide.get_device_state != nullptr) {
      direct_input_hooks.emplace_back(&wide.get_device_state, &OnGetDeviceState<0>);
      direct_input_hooks.emplace_back(&wide.get_device_data, &OnGetDeviceData<0>);
    }
    if (ansi.get_device_state != nullptr && ansi.get_device_state != wide.get_device_state) {
      direct_input_hooks.emplace_back(&ansi.get_device_state, &OnGetDeviceState<1>);
    }
    if (ansi.get_device_data != nullptr && ansi.get_device_data != wide.get_device_data) {
      direct_input_hooks.emplace_back(&ansi.get_device_data, &OnGetDeviceData<1>);
    }
    if (direct_input_hooks.empty()) return;

    try {
      renodx::utils::detour::Install(direct_input_hooks);
    } catch (const std::exception& error) {
      direct_input_hooks.clear();
      renodx::utils::log::e("hitmanwoa: could not hook DirectInput: ", error.what());
    }
  });
}

}  // namespace internal

static void Use(DWORD reason) {
  if (reason == DLL_PROCESS_ATTACH) {
    reshade::register_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::init_swapchain>(internal::OnInitSwapchain);
    renodx::utils::windowing::UnhookSwapchainWindowProc(internal::game_window);
    try {
      renodx::utils::detour::Uninstall(internal::USER32_EXPORTS);
      renodx::utils::detour::Uninstall(internal::XINPUT_EXPORTS);
      if (!internal::direct_input_hooks.empty()) {
        renodx::utils::detour::Uninstall(internal::direct_input_hooks);
      }
    } catch (const std::exception& error) {
      renodx::utils::log::e("hitmanwoa: could not unhook the input functions: ", error.what());
    }
  }
}

}  // namespace hitmanwoa::display::focus

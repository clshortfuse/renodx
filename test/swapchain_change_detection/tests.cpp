#include <windows.h>

#include <iostream>

#include "src/mods/swapchain_v2.hpp"

extern "C" __declspec(dllexport) bool ReShadeRegisterAddon(void*, uint32_t) {
  return true;
}

extern "C" __declspec(dllexport) void ReShadeUnregisterAddon(void*) {}

extern "C" __declspec(dllexport) void ReShadeLogMessage(void*, int, const char*) {}

int main() {
  const HINSTANCE instance = GetModuleHandleW(nullptr);
  const wchar_t* class_name = L"RenoDXSwapchainChangeDetection";
  WNDCLASSW window_class = {};
  window_class.lpfnWndProc = DefWindowProcW;
  window_class.hInstance = instance;
  window_class.lpszClassName = class_name;
  if (RegisterClassW(&window_class) == 0u && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
    return 2;
  }
  HWND window = CreateWindowExW(
      0,
      class_name,
      L"RenoDX Swapchain Change Detection",
      WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      64,
      64,
      nullptr,
      nullptr,
      instance,
      nullptr);
  if (window == nullptr) return 3;

  namespace swapchain = renodx::mods::swapchain::v2;
  swapchain::ignored_window_class_names.clear();
  swapchain::ignored_device_apis.clear();
  swapchain::target_format = reshade::api::format::r8g8b8a8_unorm;
  swapchain::use_resize_buffer = false;
  swapchain::prevent_full_screen = false;
  swapchain::force_screen_tearing = false;
  swapchain::prevent_multiple_flip_swapchains_per_window = false;

  reshade::api::swapchain_desc desc = {};
  desc.back_buffer.texture.format = reshade::api::format::r8g8b8a8_unorm;
  desc.back_buffer.usage = reshade::api::resource_usage::render_target;
  desc.back_buffer_count = 1u;
  desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD);
  swapchain::set_color_space = false;
  const bool vulkan_changed = swapchain::OnCreateSwapchain(reshade::api::device_api::vulkan, desc, window);
  bool passed = vulkan_changed && desc.back_buffer_count == 2u;
  if (!passed) {
    std::cerr << "Vulkan buffer count: count=" << desc.back_buffer_count << " changed=" << vulkan_changed << '\n';
  }

  namespace proxy = renodx::utils::device_proxy;
  proxy::use_device_proxy = true;
  swapchain::uses_bridge_output = true;
  const auto check_dxgi = [&](reshade::api::device_api api, DXGI_SWAP_EFFECT mode, DXGI_SWAP_EFFECT expected_mode) {
    reshade::api::swapchain_desc request = {};
    request.back_buffer.texture.format = reshade::api::format::r8g8b8a8_unorm;
    request.back_buffer.usage = reshade::api::resource_usage::render_target;
    request.back_buffer_count = 2u;
    request.present_mode = static_cast<uint32_t>(mode);
    request.present_flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING | DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT
                            | DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    const bool expect_change = mode != expected_mode;
    const auto expected_flags = (expect_change ? static_cast<uint32_t>(DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH) : request.present_flags);
    const bool changed = swapchain::OnCreateSwapchain(api, request, window);
    if (changed != expect_change || request.present_mode != static_cast<uint32_t>(expected_mode)
        || request.present_flags != expected_flags) {
      std::cerr << "DXGI api=" << static_cast<uint32_t>(api) << " proxy=" << proxy::is_creating_proxy_swapchain
                << " mode=" << mode << " result=" << request.present_mode << " flags=" << request.present_flags
                << " changed=" << changed << '\n';
      passed = false;
    }
  };
  check_dxgi(reshade::api::device_api::d3d11, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_SWAP_EFFECT_DISCARD);
  check_dxgi(reshade::api::device_api::d3d11, DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL, DXGI_SWAP_EFFECT_SEQUENTIAL);
  check_dxgi(reshade::api::device_api::d3d12, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_SWAP_EFFECT_FLIP_DISCARD);
  proxy::is_creating_proxy_swapchain = true;
  check_dxgi(reshade::api::device_api::d3d11, DXGI_SWAP_EFFECT_FLIP_DISCARD, DXGI_SWAP_EFFECT_FLIP_DISCARD);
  proxy::is_creating_proxy_swapchain = false;

  DestroyWindow(window);
  UnregisterClassW(class_name, instance);
  std::cerr << (passed ? "PASS\n" : "FAIL\n");
  return passed ? 0 : 1;
}
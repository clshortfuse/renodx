#pragma once

#include <Windows.h>
#include <include/reshade.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstring>

#include "../../mods/swapchain.hpp"

namespace mw2_frame_pacing {

static float fps_limit = 120.f;
static float smooth_pacing = 1.f;
static std::atomic<int> requested_limit{120};
static std::atomic<int> effective_limit{0};
static std::atomic<bool> enabled{true};

// Supplied iw4sp.exe: registration at 0x600B90 stores the integer dvar at
// 0x145B6F8. Com_Frame loads that pointer at 0x496AD9 and current at +0x10.
// These targets are specific to IW4 x86; x64 engine addresses are not used.
static void OnPresent(reshade::api::command_queue* queue,
                      reshade::api::swapchain* swapchain,
                      const reshade::api::rect*, const reshade::api::rect*,
                      uint32_t, const reshade::api::rect*) {
  if (queue == nullptr || swapchain == nullptr) return;
  auto* device = queue->get_device();
  if (device == nullptr) return;
  const auto api = device->get_api();
  if (api != reshade::api::device_api::d3d9
      && api != reshade::api::device_api::d3d11
      && api != reshade::api::device_api::d3d12) return;

  struct FrameState {
    bool verified = false;
    bool refused = false;
    int applied_limit = -1;
    int paced_limit = 0;
    double deadline = 0.0;
    double wake_error_us = 120.0;
    HANDLE timer = nullptr;
    ~FrameState() {
      if (timer != nullptr) {
        CloseHandle(timer);
      }
    }
  };
  static thread_local FrameState state;

  if (api == reshade::api::device_api::d3d9) {
    if (state.refused) return;
    auto* module = reinterpret_cast<const uint8_t*>(GetModuleHandleW(nullptr));
    if (module == nullptr) return;
    if (!state.verified) {
      const auto* dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(module);
      if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0) return;
      const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS32*>(module + dos->e_lfanew);
      constexpr std::array<uint8_t, 15> FRAME_READ = {
          0x8B, 0x15, 0xF8, 0xB6, 0x45, 0x01,
          0xD9, 0x05, 0x88, 0x29, 0x73, 0x00,
          0x8B, 0x72, 0x10};
      if (reinterpret_cast<uintptr_t>(module) != 0x400000u
          || nt->Signature != IMAGE_NT_SIGNATURE
          || nt->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
          || nt->FileHeader.TimeDateStamp != 0x4B7215E1u
          || nt->OptionalHeader.SizeOfImage != 0x02150000u
          || std::memcmp(module + 0x096AD9u, FRAME_READ.data(), FRAME_READ.size()) != 0) {
        state.refused = true;
        reshade::log::message(reshade::log::level::warning,
                              "[MW2 x86 Frame Pacing] SP build/frame-loop signature mismatch; native FPS control and smoothing disabled.");
        return;
      }
      state.verified = true;
    }

    auto* dvar = *reinterpret_cast<uint8_t* const*>(module + 0x105B6F8u);
    MEMORY_BASIC_INFORMATION memory{};
    if (dvar == nullptr || VirtualQuery(dvar, &memory, sizeof(memory)) == 0
        || memory.State != MEM_COMMIT
        || (memory.Protect & (PAGE_GUARD | PAGE_NOACCESS)) != 0
        || (memory.Protect & 0xFFu) != PAGE_READWRITE
        || reinterpret_cast<uintptr_t>(dvar) + 0x40u
               > reinterpret_cast<uintptr_t>(memory.BaseAddress) + memory.RegionSize
        || *reinterpret_cast<const char* const*>(dvar) != reinterpret_cast<const char*>(module + 0x2CFB8Cu)
        || dvar[0x0Cu] != 5u) {
      effective_limit.store(0, std::memory_order_relaxed);
      state.applied_limit = -1;
      return;
    }

    const int wanted = requested_limit.load(std::memory_order_relaxed);
    if (state.applied_limit != wanted) {
      // IW4 x86 stores integer current/latched values at +0x10/+0x20.
      InterlockedExchange(reinterpret_cast<volatile LONG*>(dvar + 0x10u), wanted);
      InterlockedExchange(reinterpret_cast<volatile LONG*>(dvar + 0x20u), wanted);
      dvar[0x0Du] = 1u;
      state.applied_limit = wanted;
      reshade::log::message(reshade::log::level::info,
                            "[MW2 x86 Frame Pacing] Applied custom native com_maxfps limit; engine limiter retained.");
    }
    effective_limit.store(*reinterpret_cast<const volatile int*>(dvar + 0x10u), std::memory_order_relaxed);
  }

  // Pace the visible proxy once; use D3D9 only when the device proxy is off.
  if ((api == reshade::api::device_api::d3d9) == renodx::mods::swapchain::use_device_proxy) return;
  const int target = effective_limit.load(std::memory_order_relaxed);
  if (!enabled.load(std::memory_order_relaxed) || target <= 0 || target > 1000) {
    state.deadline = 0.0;
    state.paced_limit = 0;
    state.wake_error_us = 120.0;
    return;
  }
  static const uint64_t frequency = [] {
    LARGE_INTEGER value{};
    return (QueryPerformanceFrequency(&value) && value.QuadPart > 0
                ? static_cast<uint64_t>(value.QuadPart)
                : uint64_t{0});
  }();
  const auto now_ticks = [] {
    LARGE_INTEGER value{};
    QueryPerformanceCounter(&value);
    return static_cast<uint64_t>(value.QuadPart);
  };
  if (frequency == 0u) return;
  const double period = static_cast<double>(frequency) / target;
  const double now = static_cast<double>(now_ticks());
  const double next = state.deadline + period;
  // Late frames pass immediately and restart the phase: no catch-up stall.
  state.deadline = (state.paced_limit != target || now >= next || next - now > period ? now : next);
  state.paced_limit = target;
  if (state.deadline <= now) return;

  if (state.timer == nullptr) {
    state.timer = CreateWaitableTimerExW(nullptr, nullptr, 0x00000002u,  // CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
                                         TIMER_MODIFY_STATE | SYNCHRONIZE);
    if (state.timer == nullptr) {
      state.timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    }
  }
  HANDLE timer = state.timer;
  const double ticks_per_us = static_cast<double>(frequency) / 1000000.0;
  for (;;) {
    const double remaining = (state.deadline - now_ticks()) / ticks_per_us;
    if (remaining <= 0.0) return;
    const double headroom = std::clamp(state.wake_error_us + 90.0, 200.0, 600.0);
    if (timer != nullptr && remaining > headroom + 100.0) {
      const double wait_us = remaining - headroom;
      LARGE_INTEGER due{};
      due.QuadPart = -static_cast<LONGLONG>(wait_us * 10.0);
      const uint64_t before = now_ticks();
      if (SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)
          && WaitForSingleObject(timer, INFINITE) == WAIT_OBJECT_0) {
        const double error = std::max(0.0, (now_ticks() - before) / ticks_per_us - wait_us);
        state.wake_error_us = std::clamp(std::max(state.wake_error_us * 0.92, error), 0.0, 510.0);
        continue;
      }
      timer = nullptr;
    }
    if (timer == nullptr && remaining > 1000.0) {
      SwitchToThread();
    } else {
      YieldProcessor();
    }
  }
}

}  // namespace mw2_frame_pacing

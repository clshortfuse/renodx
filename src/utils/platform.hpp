#pragma once

#pragma comment(lib, "version.lib")

#include <cassert>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <dxgi1_6.h>
#include <iterator>
#include <limits>
#include <memory>
#include <mutex>
#include <new>
#include <shared_mutex>
#include <shellapi.h>
#include <type_traits>
#include <utility>
#include <windows.h>
#include <intrin.h>
#include <winver.h>
#if WIN32
#include <shlobj.h>
#endif

#include <algorithm>
#include <filesystem>
#include <map>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

namespace renodx::utils::platform {

[[nodiscard]] inline std::uint64_t HighResFrequency() noexcept {
  static const std::uint64_t qpc_frequency = []() noexcept {
    LARGE_INTEGER freq = {};
    const BOOL ok = QueryPerformanceFrequency(&freq);
    assert(ok != FALSE && freq.QuadPart > 0);
    return ((ok != FALSE && freq.QuadPart > 0) ? static_cast<std::uint64_t>(freq.QuadPart) : 0ULL);
  }();
  return qpc_frequency;
}

[[nodiscard]] inline std::uint64_t HighResTicks() noexcept {
  LARGE_INTEGER counter = {};
  QueryPerformanceCounter(&counter);
  return (counter.QuadPart > 0 ? static_cast<std::uint64_t>(counter.QuadPart) : 0ULL);
}

[[nodiscard]] inline std::uint64_t HighResTicksToNs(std::uint64_t delta_ticks) noexcept {
  if (delta_ticks == 0u) return 0ULL;
  constexpr std::uint64_t nanoseconds_per_second = 1'000'000'000ULL;
#if defined(_M_X64)
  struct Scale {
    std::uint64_t mult = 0u;
    std::uint8_t shift = 0u;
  };
  static const Scale scale = []() noexcept {
    const std::uint64_t freq = HighResFrequency();
    if (freq == 0u) return Scale{};
    if ((nanoseconds_per_second % freq) == 0u) {
      return Scale{
          .mult = nanoseconds_per_second / freq,
          .shift = 0u,
      };
    }
    constexpr std::uint64_t max_u64 = (std::numeric_limits<std::uint64_t>::max)();
    const std::uint64_t rounding_bias = freq - 1ULL;
    for (std::uint32_t candidate_shift = 64u; candidate_shift >= 1u; --candidate_shift) {
      std::uint64_t high = ((candidate_shift == 64u) ? nanoseconds_per_second : (nanoseconds_per_second >> (64u - candidate_shift)));
      std::uint64_t low = ((candidate_shift == 64u) ? 0ULL : (nanoseconds_per_second << candidate_shift));
      const bool carry = (low > max_u64 - rounding_bias);
      low += rounding_bias;
      if (carry) {
        if (high == max_u64) continue;
        ++high;
      }
      if (high < freq) {
#if defined(__clang__) || defined(__GNUC__)
        std::uint64_t quotient = low;
        std::uint64_t remainder = high;
        __asm__("divq %[divisor]" : "+a"(quotient), "+d"(remainder) : [divisor] "rm"(freq) : "cc");
#else
        std::uint64_t remainder = 0u;
        const std::uint64_t quotient = _udiv128(high, low, freq, &remainder);
#endif
        return Scale{
            .mult = quotient,
            .shift = static_cast<std::uint8_t>(candidate_shift),
        };
      }
    }
    return Scale{
        .mult = (nanoseconds_per_second / freq) + 1ULL,
        .shift = 0u,
    };
  }();
  if (scale.shift == 0u) return delta_ticks * scale.mult;
  if (scale.shift == 64u) return __umulh(delta_ticks, scale.mult);
  std::uint64_t high = 0u;
  const std::uint64_t low = _umul128(delta_ticks, scale.mult, &high);
  return __shiftright128(low, high, scale.shift);
#else
  const std::uint64_t freq = HighResFrequency();
  if (freq == 0u) return 0ULL;
  return ((delta_ticks / freq) * nanoseconds_per_second) + (((delta_ticks % freq) * nanoseconds_per_second) / freq);
#endif
}

inline constexpr std::uint64_t NS_PER_NT_TIMER_TICK = 100ULL;
inline constexpr std::uint64_t DEFAULT_HIGH_RES_TIMER_TICK_NS = 500'000ULL;

[[nodiscard]] inline std::uint64_t HighResTimerResolutionNs(bool high_resolution = true) noexcept {
  using NtQueryTimerResolutionFn = LONG(NTAPI*)(PULONG, PULONG, PULONG);
  static const NtQueryTimerResolutionFn query_fn = []() noexcept -> NtQueryTimerResolutionFn {
    if (HMODULE ntdll = GetModuleHandleW(L"ntdll.dll"); ntdll != nullptr) {
      return reinterpret_cast<NtQueryTimerResolutionFn>(GetProcAddress(ntdll, "NtQueryTimerResolution"));
    }
    return nullptr;
  }();
  const auto query_100ns = [](bool use_max, std::uint64_t fallback_ns) noexcept -> std::uint64_t {
    if (query_fn != nullptr) {
      ULONG min_100ns = 0u;
      ULONG max_100ns = 0u;
      ULONG cur_100ns = 0u;
      if (query_fn(&min_100ns, &max_100ns, &cur_100ns) == 0) {
        const ULONG selected_100ns = (use_max ? max_100ns : cur_100ns);
        if (selected_100ns > 0u) return static_cast<std::uint64_t>(selected_100ns) * NS_PER_NT_TIMER_TICK;
      }
    }
    return fallback_ns;
  };
  if (high_resolution) {
    static const std::uint64_t max_resolution_ns = query_100ns(true, DEFAULT_HIGH_RES_TIMER_TICK_NS);
    return max_resolution_ns;
  }
  constexpr std::uint64_t default_legacy_timer_tick_ns = 15'625'000ULL;  // 64 Hz Windows default system tick.
  return query_100ns(false, default_legacy_timer_tick_ns);
}

enum class HighResSleepMode : std::uint8_t {
  HYBRID = 0,    // OS-tick seeded + O(1) outlier-filtered mean+3.5σ clamped to [1.2x, 3.0x] os_tick
  OS_TICK = 1,   // Fixed 2 * os_tick from NtQueryTimerResolution (zero estimator state)
  MEASURED = 2,  // Pure O(1) outlier-filtered mean+4σ (no ntdll query, clamped to [0.5 ms, 2.5 ms])
  LOW_SPIN = 3,  // 0 spin margin, 1.2 * os_tick timer floor
};

inline std::uint64_t SleepUntilHighResTicks(
    std::uint64_t deadline_ticks,
    HighResSleepMode mode = HighResSleepMode::HYBRID) noexcept {
  const std::uint64_t entry_now = HighResTicks();
  if (entry_now >= deadline_ticks) return entry_now;

  struct ThreadWaitableTimer {
    HANDLE handle = CreateWaitableTimerExW(
        nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    bool high_resolution = (handle != nullptr);
    ThreadWaitableTimer() noexcept {
      if (handle == nullptr) {
        handle = CreateWaitableTimerExW(nullptr, nullptr, 0u, TIMER_ALL_ACCESS);
      }
    }
    ~ThreadWaitableTimer() noexcept {
      if (handle != nullptr) CloseHandle(handle);
    }
    ThreadWaitableTimer(const ThreadWaitableTimer&) = delete;
    ThreadWaitableTimer& operator=(const ThreadWaitableTimer&) = delete;
  };
  static thread_local ThreadWaitableTimer tls_timer;
  assert(tls_timer.handle != nullptr);

  struct AdaptiveWakeStats {
    double mean_ns = 0.0;
    double var_ns2 = 0.0;
    std::uint64_t seeded_tick_ns = 0u;
    HighResSleepMode seeded_mode = HighResSleepMode::OS_TICK;
  };
  const auto adaptive_stats = []() noexcept -> AdaptiveWakeStats& {
    static thread_local AdaptiveWakeStats stats;
    return stats;
  };
  const auto scale_min_tick_margin = [](std::uint64_t tick_ns) noexcept {
    return (tick_ns * 6ULL) / 5ULL;  // 1.2x OS tick floor.
  };

  constexpr std::uint64_t measured_max_margin_ns = 2'500'000ULL;
  std::uint64_t spin_margin_ns = 0ULL;
  std::uint64_t min_timer_sleep_ns = 0ULL;
  switch (mode) {
    case HighResSleepMode::HYBRID: {
      constexpr double hybrid_seed_mean_ticks = 0.6;
      constexpr double hybrid_seed_stddev_ticks = 0.4;
      constexpr double hybrid_sigma_multiplier = 3.5;
      constexpr std::uint64_t hybrid_max_tick_multiplier = 3ULL;
      const std::uint64_t os_tick_ns = HighResTimerResolutionNs(tls_timer.high_resolution);
      auto& stats = adaptive_stats();
      if (stats.seeded_mode != HighResSleepMode::HYBRID || stats.seeded_tick_ns != os_tick_ns) {
        const double tick = static_cast<double>(os_tick_ns);
        stats.mean_ns = hybrid_seed_mean_ticks * tick;
        stats.var_ns2 = (hybrid_seed_stddev_ticks * tick) * (hybrid_seed_stddev_ticks * tick);
        stats.seeded_tick_ns = os_tick_ns;
        stats.seeded_mode = HighResSleepMode::HYBRID;
      }
      spin_margin_ns = std::clamp(
          static_cast<std::uint64_t>(std::llround(stats.mean_ns + (hybrid_sigma_multiplier * std::sqrt(stats.var_ns2)))),
          scale_min_tick_margin(os_tick_ns),
          hybrid_max_tick_multiplier * os_tick_ns);
      min_timer_sleep_ns = os_tick_ns;
      break;
    }
    case HighResSleepMode::OS_TICK: {
      constexpr std::uint64_t os_tick_margin_multiplier = 2ULL;
      const std::uint64_t os_tick_ns = HighResTimerResolutionNs(tls_timer.high_resolution);
      spin_margin_ns = os_tick_margin_multiplier * os_tick_ns;
      min_timer_sleep_ns = os_tick_ns;
      break;
    }
    case HighResSleepMode::MEASURED: {
      constexpr double measured_seed_mean_ns = 300'000.0;
      constexpr double measured_seed_stddev_ns = 250'000.0;
      constexpr double measured_sigma_multiplier = 4.0;
      auto& stats = adaptive_stats();
      if (stats.seeded_mode != HighResSleepMode::MEASURED) {
        stats.mean_ns = measured_seed_mean_ns;
        stats.var_ns2 = measured_seed_stddev_ns * measured_seed_stddev_ns;
        stats.seeded_tick_ns = 0u;
        stats.seeded_mode = HighResSleepMode::MEASURED;
      }
      spin_margin_ns = std::clamp(
          static_cast<std::uint64_t>(std::llround(stats.mean_ns + (measured_sigma_multiplier * std::sqrt(stats.var_ns2)))),
          DEFAULT_HIGH_RES_TIMER_TICK_NS,
          measured_max_margin_ns);
      min_timer_sleep_ns = DEFAULT_HIGH_RES_TIMER_TICK_NS;
      break;
    }
    case HighResSleepMode::LOW_SPIN: {
      spin_margin_ns = 0ULL;
      min_timer_sleep_ns = scale_min_tick_margin(HighResTimerResolutionNs(tls_timer.high_resolution));
      break;
    }
  }

  const std::uint64_t timer_threshold_ns = spin_margin_ns + min_timer_sleep_ns;
  if (tls_timer.handle != nullptr && HighResTicksToNs(deadline_ticks - entry_now) >= timer_threshold_ns) {
    for (;;) {
      const std::uint64_t loop_now = HighResTicks();
      if (loop_now >= deadline_ticks) return loop_now;
      const std::uint64_t remaining_ns = HighResTicksToNs(deadline_ticks - loop_now);
      if (remaining_ns < timer_threshold_ns) break;
      const std::uint64_t requested_ns = remaining_ns - spin_margin_ns;
      const LARGE_INTEGER due = {.QuadPart = -static_cast<LONGLONG>(requested_ns / NS_PER_NT_TIMER_TICK)};
      if (SetWaitableTimer(tls_timer.handle, &due, 0, nullptr, nullptr, FALSE) == FALSE
          || WaitForSingleObject(tls_timer.handle, INFINITE) != WAIT_OBJECT_0) {
        break;
      }
      if (mode == HighResSleepMode::HYBRID || mode == HighResSleepMode::MEASURED) {
        const std::uint64_t after_wait = HighResTicks();
        if (after_wait > loop_now) {
          const std::uint64_t actual_ns = HighResTicksToNs(after_wait - loop_now);
          const double overshoot_ns = ((actual_ns > requested_ns)
                                           ? static_cast<double>(actual_ns - requested_ns)
                                           : 0.0);
          constexpr double hybrid_outlier_tick_multiplier = 3.5;
          const double outlier_limit_ns = ((mode == HighResSleepMode::HYBRID)
                                               ? (hybrid_outlier_tick_multiplier * static_cast<double>(min_timer_sleep_ns))
                                               : static_cast<double>(measured_max_margin_ns));
          if (overshoot_ns <= outlier_limit_ns) {
            constexpr double ewma_alpha = 0.08;
            auto& stats = adaptive_stats();
            const double diff = overshoot_ns - stats.mean_ns;
            stats.mean_ns += ewma_alpha * diff;
            stats.var_ns2 = (1.0 - ewma_alpha) * (stats.var_ns2 + (ewma_alpha * diff * diff));
          }
        }
      }
    }
  }

  constexpr std::uint32_t spin_burst_pauses = 8u;
  std::uint64_t exit_ticks = HighResTicks();
  while (exit_ticks < deadline_ticks) {
    for (std::uint32_t i = 0u; i < spin_burst_pauses; ++i) {
      YieldProcessor();
    }
    exit_ticks = HighResTicks();
  }
  return exit_ticks;
}

// Direct 8-byte Win32 SRWLOCK and CONDITION_VARIABLE wrappers: avoids MSVC std::mutex's ~80-byte
// _Mtx_internal_imp_t DLL-call path and std::condition_variable_any's heap-allocated internal std::mutex.
class SharedMutex {
  SRWLOCK lock_ = SRWLOCK_INIT;

 public:
  constexpr SharedMutex() noexcept = default;
  SharedMutex(const SharedMutex&) = delete;
  SharedMutex& operator=(const SharedMutex&) = delete;

  void lock() noexcept { AcquireSRWLockExclusive(&lock_); }
  [[nodiscard]] bool try_lock() noexcept { return TryAcquireSRWLockExclusive(&lock_) != FALSE; }
  void unlock() noexcept { ReleaseSRWLockExclusive(&lock_); }

  void lock_shared() noexcept { AcquireSRWLockShared(&lock_); }
  [[nodiscard]] bool try_lock_shared() noexcept { return TryAcquireSRWLockShared(&lock_) != FALSE; }
  void unlock_shared() noexcept { ReleaseSRWLockShared(&lock_); }

  [[nodiscard]] SRWLOCK* native_handle() noexcept { return &lock_; }
};

static_assert(sizeof(SharedMutex) == sizeof(SRWLOCK));
using Mutex = SharedMutex;

class ConditionVariable {
  CONDITION_VARIABLE cv_ = CONDITION_VARIABLE_INIT;

  [[nodiscard]] static constexpr ULONG LockModeFlags(const std::unique_lock<SharedMutex>&) noexcept { return 0u; }
  [[nodiscard]] static constexpr ULONG LockModeFlags(const std::shared_lock<SharedMutex>&) noexcept {
    return CONDITION_VARIABLE_LOCKMODE_SHARED;
  }

 public:
  constexpr ConditionVariable() noexcept = default;
  ConditionVariable(const ConditionVariable&) = delete;
  ConditionVariable& operator=(const ConditionVariable&) = delete;

  void notify_one() noexcept { WakeConditionVariable(&cv_); }
  void notify_all() noexcept { WakeAllConditionVariable(&cv_); }

  template <typename Lock>
  void wait(Lock& lock) noexcept {
    assert(lock.owns_lock());
    [[maybe_unused]] const BOOL ok =
        SleepConditionVariableSRW(&cv_, lock.mutex()->native_handle(), INFINITE, LockModeFlags(lock));
    assert(ok != FALSE);
  }

  template <typename Lock, typename Predicate>
  void wait(Lock& lock, Predicate pred) {
    while (!pred()) {
      wait(lock);
    }
  }

  template <typename Lock, typename Clock, typename Duration>
  std::cv_status wait_until(Lock& lock, const std::chrono::time_point<Clock, Duration>& abs_time) noexcept {
    assert(lock.owns_lock());
    const auto now = Clock::now();
    if (abs_time <= now) return std::cv_status::timeout;
    const auto remaining = abs_time - now;
    constexpr std::int64_t max_timeout_ms = static_cast<std::int64_t>(INFINITE - 1u);
    const auto remaining_ms = (std::chrono::duration<long double, std::milli>(remaining)
                                       >= std::chrono::duration<long double, std::milli>(max_timeout_ms)
                                   ? max_timeout_ms
                                   : std::chrono::ceil<std::chrono::milliseconds>(remaining).count());
    const DWORD timeout_ms = static_cast<DWORD>(remaining_ms);
    assert(timeout_ms >= 1u);
    if (SleepConditionVariableSRW(&cv_, lock.mutex()->native_handle(), timeout_ms, LockModeFlags(lock)) != FALSE) {
      return std::cv_status::no_timeout;
    }
    assert(GetLastError() == ERROR_TIMEOUT);
    return (Clock::now() >= abs_time ? std::cv_status::timeout : std::cv_status::no_timeout);
  }

  template <typename Lock, typename Clock, typename Duration, typename Predicate>
  bool wait_until(Lock& lock, const std::chrono::time_point<Clock, Duration>& abs_time, Predicate pred) {
    while (!pred()) {
      if (wait_until(lock, abs_time) == std::cv_status::timeout) return pred();
    }
    return true;
  }

  template <typename Lock, typename Rep, typename Period>
  std::cv_status wait_for(Lock& lock, const std::chrono::duration<Rep, Period>& rel_time) noexcept {
    assert(lock.owns_lock());
    if (rel_time <= std::chrono::duration<Rep, Period>::zero()) return std::cv_status::timeout;
    const auto now = std::chrono::steady_clock::now();
    const auto max_duration = (std::chrono::steady_clock::time_point::max)() - now;
    const bool overflows = std::chrono::duration<long double, std::nano>(rel_time)
                           >= std::chrono::duration<long double, std::nano>(max_duration);
    const auto deadline = (overflows
                               ? (std::chrono::steady_clock::time_point::max)()
                               : now + std::chrono::ceil<std::chrono::steady_clock::duration>(rel_time));
    return wait_until(lock, deadline);
  }

  template <typename Lock, typename Rep, typename Period, typename Predicate>
  bool wait_for(Lock& lock, const std::chrono::duration<Rep, Period>& rel_time, Predicate pred) {
    if (pred()) return true;
    if (rel_time <= std::chrono::duration<Rep, Period>::zero()) return false;
    const auto now = std::chrono::steady_clock::now();
    const auto max_duration = (std::chrono::steady_clock::time_point::max)() - now;
    const bool overflows = std::chrono::duration<long double, std::nano>(rel_time)
                           >= std::chrono::duration<long double, std::nano>(max_duration);
    const auto deadline = (overflows
                               ? (std::chrono::steady_clock::time_point::max)()
                               : now + std::chrono::ceil<std::chrono::steady_clock::duration>(rel_time));
    return wait_until(lock, deadline, std::move(pred));
  }

  [[nodiscard]] CONDITION_VARIABLE* native_handle() noexcept { return &cv_; }
};

static_assert(sizeof(ConditionVariable) == sizeof(CONDITION_VARIABLE));

enum class WindowsSwapEffectUpgradeSetting : std::uint8_t { UNKNOWN, DISABLED, ENABLED };
enum class WindowsGameClassification : std::uint8_t { UNKNOWN, NOT_CLASSIFIED, CLASSIFIED };
enum class WindowsSwapEffectUpgradeSource : std::uint8_t { NONE, GLOBAL, APPLICATION };

struct WindowsSwapEffectUpgradePolicy {
  WindowsSwapEffectUpgradeSetting setting = WindowsSwapEffectUpgradeSetting::UNKNOWN;
  WindowsGameClassification game_classification = WindowsGameClassification::UNKNOWN;
  WindowsSwapEffectUpgradeSource source = WindowsSwapEffectUpgradeSource::NONE;
};

// Registry observations are not a documented query of effective swapchain behavior.
inline WindowsSwapEffectUpgradePolicy GetWindowsSwapEffectUpgradePolicy() {
  struct RegistryKeyDeleter {
    void operator()(HKEY key) const noexcept {
      if (key != nullptr) RegCloseKey(key);
    }
  };

  // Returns no value if the REG_SZ value cannot be read; the key remains owned by the caller.
  const auto get_registry_string = [](HKEY key, const wchar_t* value_name) -> std::optional<std::wstring> {
    DWORD byte_count = 0u;
    if (RegGetValueW(key, nullptr, value_name, RRF_RT_REG_SZ, nullptr, nullptr, &byte_count) != ERROR_SUCCESS
        || byte_count < sizeof(wchar_t)) {
      return std::nullopt;
    }
    std::wstring value(byte_count / sizeof(wchar_t), L'\0');
    DWORD buffer_bytes = static_cast<DWORD>(value.size() * sizeof(wchar_t));
    if (RegGetValueW(key, nullptr, value_name, RRF_RT_REG_SZ, nullptr, value.data(), &buffer_bytes) != ERROR_SUCCESS) {
      return std::nullopt;
    }
    while (!value.empty() && value.back() == L'\0') {
      value.pop_back();
    }
    return value;
  };

  const auto parse_setting = [](std::wstring_view preferences) {
    constexpr std::wstring_view field = L"SwapEffectUpgradeEnable=";
    size_t begin = 0u;
    while (begin <= preferences.size()) {
      const size_t separator = preferences.find(L';', begin);
      std::wstring_view token = preferences.substr(
          begin, (separator == std::wstring_view::npos ? std::wstring_view::npos : separator - begin));
      while (!token.empty() && (token.front() == L' ' || token.front() == L'\t')) {
        token.remove_prefix(1u);
      }
      while (!token.empty() && (token.back() == L' ' || token.back() == L'\t')) {
        token.remove_suffix(1u);
      }
      if (token.size() >= field.size()
          && CompareStringOrdinal(token.data(), static_cast<int>(field.size()),
                                  field.data(), static_cast<int>(field.size()), TRUE) == CSTR_EQUAL) {
        token.remove_prefix(field.size());
        if (token == L"0") return WindowsSwapEffectUpgradeSetting::DISABLED;
        if (token == L"1") return WindowsSwapEffectUpgradeSetting::ENABLED;
        return WindowsSwapEffectUpgradeSetting::UNKNOWN;
      }
      if (separator == std::wstring_view::npos) break;
      begin = separator + 1u;
    }
    return WindowsSwapEffectUpgradeSetting::UNKNOWN;
  };

  WindowsSwapEffectUpgradePolicy policy;
  std::optional<std::wstring> executable_path;
  std::vector<wchar_t> path(MAX_PATH);
  while (path.size() <= 32768u) {
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0u) break;
    if (length < path.size()) {
      executable_path.emplace(path.data(), length);
      break;
    }
    path.resize(path.size() * 2u);
  }
  HKEY raw_preferences_key = nullptr;
  if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\DirectX\\UserGpuPreferences",
                    0u, KEY_QUERY_VALUE, &raw_preferences_key) == ERROR_SUCCESS) {
    const std::unique_ptr<std::remove_pointer_t<HKEY>, RegistryKeyDeleter> preferences_key(raw_preferences_key);
    if (executable_path.has_value()) {
      const auto preferences = get_registry_string(preferences_key.get(), executable_path->c_str());
      if (preferences.has_value()) {
        policy.setting = parse_setting(*preferences);
        if (policy.setting != WindowsSwapEffectUpgradeSetting::UNKNOWN) {
          policy.source = WindowsSwapEffectUpgradeSource::APPLICATION;
        }
      }
    }
    if (policy.setting == WindowsSwapEffectUpgradeSetting::UNKNOWN) {
      const auto preferences = get_registry_string(preferences_key.get(), L"DirectXUserGlobalSettings");
      if (preferences.has_value()) {
        policy.setting = parse_setting(*preferences);
        if (policy.setting != WindowsSwapEffectUpgradeSetting::UNKNOWN) {
          policy.source = WindowsSwapEffectUpgradeSource::GLOBAL;
        }
      }
    }
  }
  if (executable_path.has_value()) {
    HKEY raw_children_key = nullptr;
    const LSTATUS open_result = RegOpenKeyExW(
        HKEY_CURRENT_USER, L"System\\GameConfigStore\\Children", 0u, KEY_READ, &raw_children_key);
    if (open_result == ERROR_SUCCESS) {
      const std::unique_ptr<std::remove_pointer_t<HKEY>, RegistryKeyDeleter> children_key(raw_children_key);
      DWORD child_count = 0u;
      DWORD maximum_child_name_length = 0u;
      if (RegQueryInfoKeyW(children_key.get(), nullptr, nullptr, nullptr, &child_count,
                           &maximum_child_name_length, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr) == ERROR_SUCCESS) {
        policy.game_classification = WindowsGameClassification::NOT_CLASSIFIED;
        std::vector<wchar_t> child_name(maximum_child_name_length + 1u);
        for (DWORD index = 0u; index < child_count; ++index) {
          DWORD child_name_length = static_cast<DWORD>(child_name.size());
          if (RegEnumKeyExW(children_key.get(), index, child_name.data(), &child_name_length,
                            nullptr, nullptr, nullptr, nullptr) != ERROR_SUCCESS) {
            policy.game_classification = WindowsGameClassification::UNKNOWN;
            continue;
          }
          HKEY raw_child_key = nullptr;
          if (RegOpenKeyExW(children_key.get(), child_name.data(), 0u, KEY_QUERY_VALUE, &raw_child_key) != ERROR_SUCCESS) {
            policy.game_classification = WindowsGameClassification::UNKNOWN;
            continue;
          }
          const std::unique_ptr<std::remove_pointer_t<HKEY>, RegistryKeyDeleter> child_key(raw_child_key);
          const auto matched_path = get_registry_string(child_key.get(), L"MatchedExeFullPath");
          if (!matched_path.has_value()) continue;
          if (CompareStringOrdinal(matched_path->data(), static_cast<int>(matched_path->size()),
                                   executable_path->data(), static_cast<int>(executable_path->size()), TRUE) == CSTR_EQUAL) {
            policy.game_classification = WindowsGameClassification::CLASSIFIED;
            break;
          }
        }
      }
    } else if (open_result == ERROR_FILE_NOT_FOUND) {
      policy.game_classification = WindowsGameClassification::NOT_CLASSIFIED;
    }
  }
  return policy;
}

// A pinned module cannot be unloaded before process exit; do not call this for temporary references.
inline bool PinModule(const void* address) {
  HMODULE module = nullptr;
  return ::GetModuleHandleExW(
             GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
             reinterpret_cast<LPCWSTR>(address), &module)
         != FALSE
         && module != nullptr;
}

template <typename T>
struct ProcessAllocator {
  using value_type = T;

  constexpr ProcessAllocator() noexcept = default;

  template <typename U>
  explicit constexpr ProcessAllocator(const ProcessAllocator<U>& other) noexcept {
    (void)other;
  }

  [[nodiscard]] T* allocate(std::size_t count) {  // NOLINT(readability-identifier-naming)
    constexpr std::size_t padding = (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT
                                        ? alignof(T) - 1 + sizeof(void*)
                                        : 0);
    if (count > ((std::numeric_limits<std::size_t>::max)() - padding) / sizeof(T)) {
      throw std::bad_array_new_length();
    }

    auto* storage = static_cast<T*>(::HeapAlloc(::GetProcessHeap(), 0, (count * sizeof(T)) + padding));
    if (storage == nullptr) {
      throw std::bad_alloc();
    }
    if constexpr (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT) {
      // Container nodes can themselves contain over-aligned parallel maps.
      const auto address = reinterpret_cast<std::uintptr_t>(storage) + sizeof(void*);
      const auto aligned_address = (address + alignof(T) - 1) & ~(static_cast<std::uintptr_t>(alignof(T)) - 1);
      reinterpret_cast<void**>(aligned_address)[-1] = storage;
      return reinterpret_cast<T*>(aligned_address);
    }
    return storage;
  }

  void deallocate(T* storage, std::size_t count) noexcept {  // NOLINT(readability-identifier-naming)
    (void)count;
    if (storage == nullptr) return;
    void* allocation = storage;
    if constexpr (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT) {
      allocation = reinterpret_cast<void**>(storage)[-1];
    }
    ::HeapFree(::GetProcessHeap(), 0, allocation);
  }
};

template <typename T, typename U>
inline bool operator==(const ProcessAllocator<T>& left, const ProcessAllocator<U>& right) noexcept {
  (void)left;
  (void)right;
  return true;
}

template <typename T, typename U>
inline bool operator!=(const ProcessAllocator<T>& left, const ProcessAllocator<U>& right) noexcept {
  (void)left;
  (void)right;
  return false;
}

template <typename T, typename... Args>
inline T* CreateSharedObject(Args&&... args) {
  constexpr std::size_t padding = (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT
                                      ? alignof(T) - 1 + sizeof(void*)
                                      : 0);
  static_assert(sizeof(T) <= (std::numeric_limits<std::size_t>::max)() - padding);
  // Keep the original heap pointer until construction succeeds, including on exceptions.
  std::unique_ptr<void, decltype([](void* allocation) {
                    ::HeapFree(::GetProcessHeap(), 0, allocation);
                  })>
      allocation(::HeapAlloc(::GetProcessHeap(), HEAP_ZERO_MEMORY, sizeof(T) + padding));
  auto* storage = static_cast<T*>(allocation.get());
  if (storage == nullptr) {
    ::OutputDebugStringA("RenoDX: shared-object process-heap allocation failed.\n");
  }
  assert(storage != nullptr);
  if (storage == nullptr) return nullptr;

  if constexpr (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT) {
    // HeapAlloc guarantees only 8-byte alignment on x86 (16 on x64).
    const auto address = reinterpret_cast<std::uintptr_t>(storage) + sizeof(void*);
    const auto aligned_address = (address + alignof(T) - 1) & ~(static_cast<std::uintptr_t>(alignof(T)) - 1);
    storage = reinterpret_cast<T*>(aligned_address);
    reinterpret_cast<void**>(storage)[-1] = allocation.get();
  }
  std::construct_at(storage, std::forward<Args>(args)...);
  allocation.release();
  return storage;
}

template <typename T>
inline void DeleteSharedObject(T* object) {
  if (object == nullptr) return;

  void* allocation = object;
  if constexpr (alignof(T) > MEMORY_ALLOCATION_ALIGNMENT) {
    allocation = reinterpret_cast<void**>(object)[-1];
  }
  object->~T();
  ::HeapFree(::GetProcessHeap(), 0, allocation);
}

template <typename T>
struct ProcessSharedSlot {
  T** value = nullptr;
  void* view = nullptr;
  void* handle = nullptr;
};

inline void FormatProcessSharedSlotName(wchar_t* buffer, size_t buffer_count, const wchar_t* kind, const GUID& guid) {
  std::swprintf(
      buffer,
      buffer_count,
      L"Local\\RenoDX.CrossAddon.%lu.%ls.%08lX%04hX%04hX%02X%02X%02X%02X%02X%02X%02X%02X",
      ::GetCurrentProcessId(),
      kind,
      guid.Data1,
      guid.Data2,
      guid.Data3,
      guid.Data4[0],
      guid.Data4[1],
      guid.Data4[2],
      guid.Data4[3],
      guid.Data4[4],
      guid.Data4[5],
      guid.Data4[6],
      guid.Data4[7]);
}

template <typename T>
inline ProcessSharedSlot<T> OpenProcessSharedSlot(const GUID& guid, auto&& initialize) {
  struct SlotStorage {
    T* value = nullptr;
  };

  wchar_t mapping_name[128] = {};
  wchar_t mutex_name[128] = {};
  FormatProcessSharedSlotName(mapping_name, std::size(mapping_name), L"Mapping", guid);
  FormatProcessSharedSlotName(mutex_name, std::size(mutex_name), L"Mutex", guid);

  auto* const mutex_handle = ::CreateMutexW(nullptr, FALSE, mutex_name);
  assert(mutex_handle != nullptr);
  if (mutex_handle == nullptr) return {};

  const auto wait_result = ::WaitForSingleObject(mutex_handle, INFINITE);
  assert(wait_result == WAIT_OBJECT_0 || wait_result == WAIT_ABANDONED);
  if (wait_result != WAIT_OBJECT_0 && wait_result != WAIT_ABANDONED) {
    ::CloseHandle(mutex_handle);
    return {};
  }

  ProcessSharedSlot<T> slot = {};
  slot.handle = ::CreateFileMappingW(
      INVALID_HANDLE_VALUE,
      nullptr,
      PAGE_READWRITE,
      0u,
      sizeof(SlotStorage),
      mapping_name);
  assert(slot.handle != nullptr);
  if (slot.handle != nullptr) {
    auto* view = static_cast<SlotStorage*>(::MapViewOfFile(
        slot.handle,
        FILE_MAP_ALL_ACCESS,
        0u,
        0u,
        sizeof(SlotStorage)));
    assert(view != nullptr);
    if (view != nullptr) {
      slot.view = view;
      slot.value = &view->value;
    } else {
      ::CloseHandle(slot.handle);
      slot.handle = nullptr;
    }
  }

  if (slot.value != nullptr) {
    std::forward<decltype(initialize)>(initialize)(*slot.value);
  }

  ::ReleaseMutex(mutex_handle);
  ::CloseHandle(mutex_handle);
  return slot;
}

static std::vector<DISPLAYCONFIG_PATH_INFO> GetPathInfos() {
  for (LONG result = ERROR_INSUFFICIENT_BUFFER;
       result == ERROR_INSUFFICIENT_BUFFER;) {
    uint32_t path_elements;
    uint32_t mode_elements;
    if (GetDisplayConfigBufferSizes(QDC_ONLY_ACTIVE_PATHS, &path_elements,
                                    &mode_elements)
        != ERROR_SUCCESS) {
      return {};
    }
    std::vector<DISPLAYCONFIG_PATH_INFO> path_infos(path_elements);
    std::vector<DISPLAYCONFIG_MODE_INFO> mode_infos(mode_elements);
    result = QueryDisplayConfig(QDC_ONLY_ACTIVE_PATHS, &path_elements,
                                path_infos.data(), &mode_elements,
                                mode_infos.data(), nullptr);
    if (result == ERROR_SUCCESS) {
      path_infos.resize(path_elements);
      return path_infos;
    }
  }
  return {};
}

static std::optional<DISPLAYCONFIG_PATH_INFO> GetPathInfo(HMONITOR monitor) {
  // Get the monitor name.
  MONITORINFOEX monitor_info = {};
  monitor_info.cbSize = sizeof(monitor_info);
  if (!GetMonitorInfo(monitor, &monitor_info)) return std::nullopt;

  // Look for a path info with a matching name.
  std::vector<DISPLAYCONFIG_PATH_INFO> path_infos = GetPathInfos();
  for (const auto& info : path_infos) {
    DISPLAYCONFIG_SOURCE_DEVICE_NAME device_name = {};
    device_name.header.type = DISPLAYCONFIG_DEVICE_INFO_GET_SOURCE_NAME;
    device_name.header.size = sizeof(device_name);
    device_name.header.adapterId = info.sourceInfo.adapterId;
    device_name.header.id = info.sourceInfo.id;
    if (DisplayConfigGetDeviceInfo(&device_name.header) != ERROR_SUCCESS) continue;
    wchar_t sz_device_wide[32];
    size_t out_size;
    if (mbstowcs_s(&out_size, sz_device_wide, monitor_info.szDevice, 32) != ERROR_SUCCESS) continue;
    if (out_size == 0) continue;
    if (wcscmp(sz_device_wide, device_name.viewGdiDeviceName) != 0) continue;

    return info;
  }
  return std::nullopt;
}

static void Launch(const std::string& location) {
#if WIN32
  ShellExecute(nullptr, "open", location.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
  std::system(location);
#endif
}

template <typename... Args>
static void LaunchURL(Args... args) {
  std::string url = (std::string(args) + ...);
#if WIN32
  SHELLEXECUTEINFO execute_info = {};
  execute_info.cbSize = sizeof(SHELLEXECUTEINFO);
  execute_info.fMask = SEE_MASK_DEFAULT;
  execute_info.lpFile = url.c_str();
  execute_info.lpVerb = "open";
  execute_info.nShow = SW_SHOWNORMAL;
  execute_info.hInstApp = nullptr;

  ShellExecuteEx(&execute_info);
#else
  std::system(url.c_str());
#endif
}

static std::filesystem::path GetCurrentWorkingPath() {
  return std::filesystem::current_path();
}

static std::map<std::string, std::string> GetEnvironmentVariables() {
  std::map<std::string, std::string> env_map;

#ifdef WIN32
  LPWCH env_strings = GetEnvironmentStringsW();
  if (env_strings == nullptr) {
    return env_map;
  }

  LPWCH p = env_strings;
  while (*p != L'\0') {
    std::wstring ws(p);
    size_t pos = ws.find(L'=');
    if (pos != std::wstring::npos) {
      env_map[std::string(ws.begin(), ws.begin() + pos)] = std::string(ws.begin() + pos + 1, ws.end());
    }
    p += ws.length() + 1;
  }

  FreeEnvironmentStringsW(env_strings);
#else
  extern char** environ;
  for (char** env = environ; *env; ++env) {
    std::string entry(*env);
    size_t pos = entry.find('=');
    if (pos != std::string::npos) {
      env_map[entry.substr(0, pos)] = entry.substr(pos + 1);
    }
  }
#endif

  return env_map;
}

static std::filesystem::path GetCurrentProcessPath() {
  TCHAR file_name[MAX_PATH + 1];
  DWORD chars_written = GetModuleFileName(nullptr, file_name, MAX_PATH + 1);
  if (chars_written != 0) {
    return file_name;
  }
  return "";
}

static bool UpdateReadOnlyAttribute(const std::filesystem::path& file_path, bool set_readonly) {
  DWORD attributes = GetFileAttributes(file_path.string().c_str());
  if (attributes == INVALID_FILE_ATTRIBUTES) {
    return false;  // File not found or error retrieving attributes
  }

  if (set_readonly) {
    attributes |= FILE_ATTRIBUTE_READONLY;  // Add read-only attribute
  } else {
    attributes &= ~FILE_ATTRIBUTE_READONLY;  // Remove read-only attribute
  }

  if (!SetFileAttributes(file_path.string().c_str(), attributes)) {
    return false;  // Failed to set attributes
  }

  return true;  // Successfully updated the read-only attribute
}

static std::string GetProductName(const std::filesystem::path& path = GetCurrentProcessPath()) {
  [[maybe_unused]] DWORD dummy{};
  const auto required_buffer_size{
      GetFileVersionInfoSizeExW(
          FILE_VER_GET_NEUTRAL, path.wstring().c_str(), std::addressof(dummy))};
  if (0 == required_buffer_size) {
    return "";
  }
  const auto p_buffer{
      std::make_unique<char[]>(
          static_cast<::std::size_t>(required_buffer_size))};
  const auto get_version_info_result{
      GetFileVersionInfoExW(
          FILE_VER_GET_NEUTRAL, path.wstring().c_str(), DWORD{}, required_buffer_size, reinterpret_cast<void*>(p_buffer.get()))};
  if (FALSE == get_version_info_result) {
    return "";
  }
  LPVOID p_value{};
  UINT value_length{};
  const auto query_result{
      VerQueryValueW(
          reinterpret_cast<void*>(p_buffer.get()),
          L"\\StringFileInfo"
          L"\\040904B0"
          L"\\ProductName",
          std::addressof(p_value), std::addressof(value_length))};
  if (
      (FALSE == query_result)
      or (nullptr == p_value)
      or ((required_buffer_size / sizeof(wchar_t)) < value_length)) {
    return "";
  }

  const std::wstring product_name{static_cast<const wchar_t*>(p_value), static_cast<::std::size_t>(value_length - 1)};  // subtract 1 to exclude the null terminator
  size_t output_size = product_name.length() + 1;                                                                       // +1 for null terminator
  auto output_string = std::make_unique<char[]>(output_size);
  size_t chars_converted = 0;
  auto ret = wcstombs_s(&chars_converted, output_string.get(), output_size, product_name.c_str(), product_name.length());

  // wide-character-string-to-multibyte-string_safe
  if (ret == S_OK && chars_converted > 0) {
    return std::string(output_string.get());
  }
  return "";
}

static bool IsToolWindow(HWND hwnd) {
  LONG_PTR ex_style = GetWindowLongPtr(hwnd, GWL_EXSTYLE);
  return (ex_style & WS_EX_TOOLWINDOW) != 0;
}

static std::string GetWindowClassName(HWND hwnd) {
  char class_name[256];
  if (GetClassName(hwnd, class_name, sizeof(class_name))) {
    return std::string(class_name);
  }
  return "";
}

static bool IsDummyWindow(HWND hwnd) {
  auto lower_case_view = GetWindowClassName(hwnd) | std::views::transform([](auto c) { return std::tolower(c); });
  return !std::ranges::search(lower_case_view, std::string("dummy")).empty();
}

static std::string GetFileVersion(const std::filesystem::path& path) {
  [[maybe_unused]] DWORD dummy{};
  const auto required_buffer_size{
      GetFileVersionInfoSizeExW(
          FILE_VER_GET_NEUTRAL, path.wstring().c_str(), std::addressof(dummy))};
  if (0 == required_buffer_size) {
    return "";
  }

  const auto p_buffer{
      std::make_unique<char[]>(
          static_cast<::std::size_t>(required_buffer_size))};
  const auto get_version_info_result{
      GetFileVersionInfoExW(
          FILE_VER_GET_NEUTRAL, path.wstring().c_str(), DWORD{}, required_buffer_size, reinterpret_cast<void*>(p_buffer.get()))};
  if (FALSE == get_version_info_result) {
    return "";
  }

  LPVOID p_value{};
  UINT value_length{};
  const auto query_result{
      VerQueryValueW(
          reinterpret_cast<void*>(p_buffer.get()),
          L"\\",
          std::addressof(p_value), std::addressof(value_length))};
  if ((FALSE == query_result) || (nullptr == p_value) || (value_length == 0)) {
    return "";
  }

  auto* fixed_file_info = static_cast<VS_FIXEDFILEINFO*>(p_value);

  if (fixed_file_info->dwSignature == 0xfeef04bd) {  // Check valid signature
    // Format version numbers
    std::string version = std::to_string(HIWORD(fixed_file_info->dwFileVersionMS)) + "." + std::to_string(LOWORD(fixed_file_info->dwFileVersionMS)) + "." + std::to_string(HIWORD(fixed_file_info->dwFileVersionLS)) + "." + std::to_string(LOWORD(fixed_file_info->dwFileVersionLS));
    return version;
  }

  return "";  // Invalid file signature
}

static void OpenExplorerToFile(const std::filesystem::path& file_path) {
#if WIN32
  PIDLIST_ABSOLUTE pidl = nullptr;
  HRESULT hr = SHParseDisplayName(file_path.wstring().c_str(), nullptr, &pidl, 0, nullptr);
  if (SUCCEEDED(hr) && (pidl != nullptr)) {
    SHOpenFolderAndSelectItems(pidl, 0, nullptr, 0);
    CoTaskMemFree(pidl);
  }
#else
  std::string command = "xdg-open " + file_path.parent_path().string();
  std::system(command.c_str());
#endif
}

static HMODULE FindModule(const std::string& module_name) {
  const auto* module_char_array = module_name.c_str();

  HMODULE module = GetModuleHandleA(module_char_array);
  if (module != nullptr) return module;

  module = LoadLibraryA(module_char_array);
  if (module != nullptr) return module;

  module = LoadLibraryExA(module_char_array, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);

  return module;
}

static bool IsModuleLoaded(const std::string& module_name) {
  const auto module_file = std::filesystem::path(module_name).filename().string();
  if (module_file.empty()) return false;

  HMODULE module = GetModuleHandleA(module_file.c_str());
  return module != nullptr;
}

}  // namespace renodx::utils::platform

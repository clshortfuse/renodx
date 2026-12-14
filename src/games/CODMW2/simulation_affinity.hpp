#pragma once

#include <Windows.h>

namespace mw2_simulation_affinity {

enum class Result {
  UNCHANGED,
  APPLIED,
  RESTORED,
  UNAVAILABLE,
  EXTERNAL_CHANGE,
  FAILED,
};

static bool SameAffinity(const GROUP_AFFINITY& first, const GROUP_AFFINITY& second) {
  return first.Group == second.Group && first.Mask == second.Mask;
}

class Override {
  HANDLE thread_ = nullptr;
  DWORD thread_id_ = 0;
  GROUP_AFFINITY original_{};
  GROUP_AFFINITY applied_{};
  bool active_ = false;
  bool external_change_ = false;

 public:
  Override() = default;
  Override(const Override&) = delete;
  Override& operator=(const Override&) = delete;
  ~Override() { Release(); }

  Result Restore() {
    if (!active_) return Result::UNCHANGED;
    if (WaitForSingleObject(thread_, 0) == WAIT_OBJECT_0) {
      active_ = false;
      return Result::UNCHANGED;
    }
    GROUP_AFFINITY current{};
    if (!GetThreadGroupAffinity(thread_, &current)) return Result::FAILED;
    // Do not overwrite a later affinity decision made by the game or the user.
    if (!SameAffinity(current, applied_)) {
      active_ = false;
      external_change_ = true;
      return Result::EXTERNAL_CHANGE;
    }
    if (!SetThreadGroupAffinity(thread_, &original_, nullptr)) return Result::FAILED;
    active_ = false;
    return Result::RESTORED;
  }

  Result Release() {
    const Result result = Restore();
    if (result == Result::FAILED) return result;
    if (thread_ != nullptr) {
      CloseHandle(thread_);
    }
    thread_ = nullptr;
    thread_id_ = 0;
    original_ = {};
    applied_ = {};
    external_change_ = false;
    return result;
  }

  Result Update(DWORD thread_id, USHORT process_group, KAFFINITY allowed, bool enabled) {
    if (!enabled) return Release();
    if (thread_id == 0 || allowed == 0) return Result::UNAVAILABLE;
    if (thread_ != nullptr
        && (thread_id_ != thread_id || WaitForSingleObject(thread_, 0) == WAIT_OBJECT_0)) {
      if (Release() == Result::FAILED) return Result::FAILED;
    }
    if (thread_ == nullptr) {
      thread_ = OpenThread(THREAD_QUERY_INFORMATION | THREAD_SET_INFORMATION | SYNCHRONIZE, FALSE, thread_id);
      if (thread_ == nullptr) return Result::FAILED;
      if (GetProcessIdOfThread(thread_) != GetCurrentProcessId()) {
        CloseHandle(thread_);
        thread_ = nullptr;
        return Result::UNAVAILABLE;
      }
      thread_id_ = thread_id;
    }
    if (external_change_) return Result::EXTERNAL_CHANGE;
    GROUP_AFFINITY current{};
    if (!GetThreadGroupAffinity(thread_, &current)) return Result::FAILED;
    if (active_) {
      if (!SameAffinity(current, applied_)) {
        active_ = false;
        external_change_ = true;
        return Result::EXTERNAL_CHANGE;
      }
      if (applied_.Group == process_group && applied_.Mask == allowed) return Result::UNCHANGED;
      if (Restore() == Result::FAILED) return Result::FAILED;
      current = original_;
    }
    // Only relax the specific CPU-0 pin seen in the trace. Existing custom or
    // already-broad masks remain untouched, and no processor group is crossed.
    if (current.Group != process_group || current.Mask != 1 || allowed == current.Mask) return Result::UNAVAILABLE;
    original_ = current;
    applied_ = {.Mask = allowed, .Group = process_group};
    if (!SetThreadGroupAffinity(thread_, &applied_, nullptr)) return Result::FAILED;
    active_ = true;
    return Result::APPLIED;
  }
};

}  // namespace mw2_simulation_affinity

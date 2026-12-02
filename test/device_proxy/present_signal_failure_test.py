"""Fault-injected unit coverage; not a real GPU or ReShade runtime test.

Compile the working-tree submission lambda and fence completion predicate against
fake boundaries. The reuse check models acquire_present_recording's matching
queue/backbuffer path; it does not execute that lambda or the destructor.
"""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
proxy = (root / 'src/utils/device_proxy.hpp').read_text(encoding='utf-8')
fence = (root / 'src/utils/gpu_fence.hpp').read_text(encoding='utf-8')
signature = '  const auto submit_present_recording = [](PresentRecording* recording) {'
begin = proxy.index(signature) + len(signature)
end = proxy.index('\n  };', begin)
submit = 'static bool SubmitPresentRecording(PresentRecording* recording) {' + proxy[begin:end] + '\n}'
begin = fence.index('  [[nodiscard]] bool IsComplete(std::uint64_t value) const')
end = fence.index('\n', begin)
complete = fence[begin:end]

fixture = r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <memory>

namespace gpu_fence {
constexpr std::uint64_t NO_SIGNAL = 0;
struct Fence {
  std::uint64_t completed = 0;
  std::uint64_t GetCompletedValue() const { return completed; }
@COMPLETE@
};
static std::uint64_t next_signal = 0;
static std::uint64_t retry_signal = 2;
static std::uint64_t QueueSignal(int*, Fence*) {
  const auto value = next_signal;
  next_signal = retry_signal;
  return value;
}
}
namespace custom_command_list {
static unsigned submissions = 0;
static bool Submit(int*, int*) { ++submissions; return true; }
}
struct PresentRecording {
  int* commands11 = nullptr;
  int* commands12 = nullptr;
  int* queue = nullptr;
  std::unique_ptr<gpu_fence::Fence> fence = std::make_unique<gpu_fence::Fence>();
  std::uint64_t retirement_value = 0;
};
namespace proxy {
namespace log { static void e(const char* message) { std::fprintf(stderr, "%s\n", message); } }
static bool disabled = false;
static void DisableProxyCreation() { disabled = true; }
@SUBMIT@
}
using proxy::SubmitPresentRecording;

int main(int argc, char**) {
  std::set_terminate([] { std::_Exit(42); });
  int queue = 0;
  int commands = 0;
  PresentRecording recording;
  recording.queue = &queue;
  recording.commands12 = &commands;

  // First verify the fixture detects normal outstanding and completed work.
  gpu_fence::next_signal = 1;
  if (!SubmitPresentRecording(&recording) || recording.fence->IsComplete(recording.retirement_value)) return 2;
  recording.fence->completed = 1;
  if (!recording.fence->IsComplete(recording.retirement_value)) return 3;

  // New work has been submitted, but no retirement point was published.
  gpu_fence::next_signal = gpu_fence::NO_SIGNAL;
  if (argc > 1) gpu_fence::retry_signal = 0;
  if (SubmitPresentRecording(&recording) || custom_command_list::submissions != 2 || !proxy::disabled) return 4;
  if (recording.fence->IsComplete(recording.retirement_value)) {
    std::fprintf(stderr, "FAIL: failed retirement signal makes submitted work appear complete (target=%llu)\n",
                 static_cast<unsigned long long>(recording.retirement_value));
    return 1;
  }
  return 0;
}
'''.replace('@SUBMIT@', submit).replace('@COMPLETE@', complete)

with tempfile.TemporaryDirectory(prefix='renodx-present-signal-') as directory:
    source = Path(directory) / 'probe.cpp'
    executable = Path(directory) / 'probe.exe'
    source.write_text(fixture, encoding='utf-8')
    subprocess.run(['clang++', '-std=c++20', str(source), '-o', str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
    failed = subprocess.run([str(executable), 'reject-retry'], capture_output=True, text=True)
    if failed.returncode != 42 or 'no GPU retirement point after retry' not in failed.stderr:
        raise SystemExit(f'Expected reported fatal retirement failure; got {failed.returncode}: {failed.stderr}')
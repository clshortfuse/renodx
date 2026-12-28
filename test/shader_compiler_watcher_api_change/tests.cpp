#include <iostream>
#include <fstream>

#include <d3dcompiler.h>

inline std::ostream& operator<<(std::ostream& stream, D3D_INCLUDE_TYPE type) {
  return stream << static_cast<int>(type);
}

#include <gtl/phmap.hpp>
#include "src/utils/shader_compiler_watcher.hpp"

extern "C" __declspec(dllexport) bool ReShadeRegisterAddon([[maybe_unused]] void* module, [[maybe_unused]] uint32_t api_version) {
  return true;
}

extern "C" __declspec(dllexport) void ReShadeUnregisterAddon([[maybe_unused]] void* module) {}

extern "C" __declspec(dllexport) void ReShadeLogMessage([[maybe_unused]] void* module, [[maybe_unused]] int level, const char* message) {
  std::cout << message << '\n';
}

int main() {
  namespace watcher = renodx::utils::shader::compiler::watcher;

  watcher::internal::shared_compile_pending.store(false);
  watcher::internal::requested_target_device_api.store(static_cast<uint32_t>(reshade::api::device_api::d3d11));
  watcher::SetTargetDeviceApi(reshade::api::device_api::vulkan);

  const bool api_changed = watcher::internal::requested_target_device_api.load()
                           == static_cast<uint32_t>(reshade::api::device_api::vulkan);
  const bool compile_queued = watcher::internal::shared_compile_pending.load();
  watcher::internal::shared_compile_pending.store(false);
  watcher::SetTargetDeviceApi(reshade::api::device_api::vulkan);
  const bool redundant_compile_queued = watcher::internal::shared_compile_pending.load();
  bool passed = api_changed && compile_queued && !redundant_compile_queued;
  const auto directory = std::filesystem::temp_directory_path()
                         / ("renodx-watcher-filter-" + std::to_string(GetCurrentProcessId()));
  std::filesystem::create_directories(directory);
  for (const auto* filename : {"0x00000001.cso", "0x00000002.cso"}) {
    std::ofstream file(directory / filename, std::ios::binary);
    file << "test bytecode";
  }
  watcher::SetLivePath(directory.string());
  watcher::SetShaderHashFilter(gtl::flat_hash_set<uint32_t>{});
  watcher::CompileSync();
  passed = passed && watcher::GetCompiledShaders().empty();
  watcher::SetShaderHashFilter(gtl::flat_hash_set<uint32_t>{1u});
  watcher::CompileSync();
  auto shaders = watcher::GetCompiledShaders();
  passed = passed && shaders.size() == 1u && shaders.contains(1u);
  // Excluded files must not enter dependency tracking, even when discovered on disk.
  passed = passed && !watcher::internal::build_metadata_cache.contains(2u);
  watcher::internal::shared_compile_pending.store(false);
  watcher::SetShaderHashFilter(gtl::flat_hash_set<uint32_t>{1u});
  passed = passed && !watcher::internal::shared_compile_pending.load();
  watcher::SetShaderHashFilter(std::nullopt);
  watcher::CompileSync();
  passed = passed && watcher::GetCompiledShaders().size() == 2u;
  watcher::SetShaderHashFilter(gtl::flat_hash_set<uint32_t>{});
  watcher::CompileSync();
  passed = passed && watcher::GetCompiledShaders().size() == 2u;
  std::filesystem::remove_all(directory);
  std::cout << (passed ? "PASS\n" : "FAIL\n")
            << "api_changed=" << api_changed << '\n'
            << "compile_queued=" << compile_queued << '\n'
            << "redundant_compile_queued=" << redundant_compile_queued << '\n';
  return passed ? 0 : 1;
}
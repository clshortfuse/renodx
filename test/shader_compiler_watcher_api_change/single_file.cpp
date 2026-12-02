#include <filesystem>
#include <fstream>
#include <iostream>

#include <d3dcompiler.h>

inline std::ostream& operator<<(std::ostream& stream, D3D_INCLUDE_TYPE type) {
  return stream << static_cast<int>(type);
}

#include "src/utils/shader_compiler_watcher.hpp"

extern "C" __declspec(dllexport) bool ReShadeRegisterAddon(void*, uint32_t) { return true; }
extern "C" __declspec(dllexport) void ReShadeUnregisterAddon(void*) {}
extern "C" __declspec(dllexport) void ReShadeLogMessage(void*, int, const char* message) { std::cout << message << '\n'; }

int main() {
  namespace watcher = renodx::utils::shader::compiler::watcher;
  using Api = reshade::api::device_api;
  const auto directory = std::filesystem::temp_directory_path() / ("renodx-single-file-" + std::to_string(GetCurrentProcessId()));
  if (!std::filesystem::create_directory(directory)) {
    std::cerr << "Fixture directory already exists: " << directory << '\n';
    return 1;
  }
  const auto shader = directory / "example_0x11111111.ps_5_x.hlsl";
  const auto control = directory / "0x22222222.cso";
  std::ofstream(shader) << "float4 main() : SV_Target { return 0.5; }";
  std::ofstream(control, std::ios::binary) << "control";
  watcher::SetLivePath(directory.string());
  watcher::CompileSync();
  const auto baseline = watcher::FlushCompiledShaders();
  const auto success = watcher::CompileShaderFile(shader, 0x33333333u, Api::d3d12);
  std::ofstream(shader) << "not valid HLSL";
  const auto failure = watcher::CompileShaderFile(shader, 0x11111111u, Api::d3d12);
  const auto after = watcher::GetCompiledShaders();
  const bool passed = baseline.size() == 2 && after.size() == 2
                      && success && success->IsCompilationOK() && success->shader_hash == 0x33333333u
                      && success->GetCompilationData() != baseline.at(0x11111111u).GetCompilationData()
                      && failure && !failure->IsCompilationOK()
                      && after.at(0x11111111u).GetCompilationData() == baseline.at(0x11111111u).GetCompilationData()
                      && after.at(0x22222222u).GetCompilationData() == baseline.at(0x22222222u).GetCompilationData()
                      && !watcher::HasChanged() && watcher::FlushCompiledShaders().empty();
  std::filesystem::remove(shader);
  std::filesystem::remove(control);
  std::filesystem::remove(directory);
  std::cout << (passed ? "PASS" : "FAIL") << ": single-file compilation and watcher cache isolation\n";
  return passed ? 0 : 1;
}

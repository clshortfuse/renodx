#pragma once

#include <algorithm>
#include <charconv>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <gtl/phmap.hpp>
#include <include/reshade.hpp>

#include <Windows.h>

#include <atomic>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <system_error>
#include <thread>
#include <unordered_map>
#include <variant>
#include <vector>
#include "./format.hpp"
#include "./hlsl_dependencies.hpp"
#include "./path.hpp"
#include "./platform.hpp"
#include "./shader_compiler_directx.hpp"
#include "./shader_compiler_vulkan.hpp"

namespace renodx::utils::shader::compiler::watcher {

using CompileRequestId = std::uint64_t;

static std::atomic_size_t custom_shaders_count = 0;

struct CustomShader {
  std::variant<std::exception, std::vector<uint8_t>> compilation;
  bool is_hlsl = false;
  bool is_glsl = false;
  bool is_slang = false;
  std::filesystem::path file_path;
  uint32_t shader_hash = 0u;
  bool removed = false;

  [[nodiscard]] bool IsCompilationOK() const {
    return std::holds_alternative<std::vector<uint8_t>>(compilation);
  }

  [[nodiscard]] std::vector<uint8_t>& GetCompilationData() {
    return std::get<std::vector<uint8_t>>(compilation);
  }

  [[nodiscard]] const std::vector<uint8_t>& GetCompilationData() const {
    return std::get<std::vector<uint8_t>>(compilation);
  }

  [[nodiscard]] std::exception& GetCompilationException() {
    return std::get<std::exception>(compilation);
  }

  [[nodiscard]] const std::exception& GetCompilationException() const {
    return std::get<std::exception>(compilation);
  }

  [[nodiscard]] std::string GetFileAlias() const {
    auto filename = file_path.filename().string();
    auto alias_before_hash = [](const std::string& base) -> std::string {
      if (auto hash_pos = base.rfind("_0x"); hash_pos != std::string::npos) {
        return base.substr(0, hash_pos);
      }
      if (base.size() == 10 && base.rfind("0x", 0) == 0) {
        return "";
      }
      return base;
    };
    if (is_hlsl) {
      static const auto CHARACTERS_TO_REMOVE_FROM_END = std::string("0x12345678.xx_x_x.hlsl").length();
      filename.erase(filename.length() - (std::min)(CHARACTERS_TO_REMOVE_FROM_END, filename.length()));
      if (filename.ends_with("_")) {
        filename.erase(filename.length() - 1);
      }
      return filename;
    }
    if (is_slang) {
      if (auto suffix_pos = filename.rfind(".slang"); suffix_pos != std::string::npos) {
        filename.erase(suffix_pos);
      }
      if (auto target_pos = filename.rfind('.'); target_pos != std::string::npos) {
        filename.erase(target_pos);
      }
      return alias_before_hash(filename);
    }
    if (is_glsl) {
      if (auto suffix_pos = filename.rfind(".glsl"); suffix_pos != std::string::npos) {
        filename.erase(suffix_pos);
      }
      if (filename.ends_with(".gl") || filename.ends_with(".vk")) {
        filename.erase(filename.size() - 3);
      }
      if (filename.ends_with(".frag") || filename.ends_with(".vert") || filename.ends_with(".comp")) {
        if (auto target_pos = filename.rfind('.'); target_pos != std::string::npos) {
          filename.erase(target_pos);
        }
      }
      return alias_before_hash(filename);
    }
    return "";
  }
};

namespace internal {

struct WorkerWakeState {
  renodx::utils::platform::Mutex mutex;
  renodx::utils::platform::ConditionVariable cv;
  std::atomic_bool worker_enabled = false;
  std::atomic_bool watcher_enabled = false;
  std::atomic<CompileRequestId> compile_request_id = 0u;
  std::atomic<CompileRequestId> compile_completed_id = 0u;
};
static WorkerWakeState worker_wake_state;
static std::atomic_bool shared_watcher_running = false;
static std::atomic_bool shared_shaders_changed = false;
static std::atomic_bool shared_compile_pending = false;
static std::optional<std::thread> worker_thread;

static renodx::utils::platform::Mutex compile_execution_mutex;
static renodx::utils::platform::SharedMutex mutex;
static std::unordered_map<uint32_t, CustomShader> custom_shaders_cache;
static std::unordered_map<uint32_t, CustomShader> pending_custom_shaders_cache;
static std::atomic_uint32_t requested_target_device_api = static_cast<uint32_t>(reshade::api::device_api::d3d11);
struct DependencyMetadata {
  std::filesystem::path path;
  bool exists = false;
  std::filesystem::file_time_type last_write_time = std::filesystem::file_time_type::min();

  bool operator==(const DependencyMetadata&) const = default;
};
struct BuildMetadata {
  std::filesystem::path file_path;
  std::vector<DependencyMetadata> dependencies;
  std::size_t defines_revision = 0u;
  reshade::api::device_api device_api = reshade::api::device_api::d3d11;
};
static std::unordered_map<uint32_t, BuildMetadata> build_metadata_cache;
static std::vector<std::pair<std::string, std::string>> shared_shader_defines;
static std::size_t shared_shader_defines_revision = 0u;
static std::string live_path;
static std::filesystem::path watched_directory;
static std::optional<gtl::flat_hash_set<uint32_t>> shader_hash_filter;

static CompileRequestId QueueCompile() {
  const auto request_id = []() {
    const std::scoped_lock wake_lock(worker_wake_state.mutex);
    const auto next_id = worker_wake_state.compile_request_id.fetch_add(1u, std::memory_order_acq_rel) + 1u;
    shared_compile_pending.store(true, std::memory_order_release);
    return next_id;
  }();
  worker_wake_state.cv.notify_one();
  return request_id;
}

static void MarkCompileCompleted(CompileRequestId request_id) {
  auto completed_id = worker_wake_state.compile_completed_id.load(std::memory_order_acquire);
  while (completed_id < request_id
         && !worker_wake_state.compile_completed_id.compare_exchange_weak(
             completed_id,
             request_id,
             std::memory_order_acq_rel,
             std::memory_order_acquire)) {
  }
}

static OVERLAPPED overlapped;
static HANDLE m_target_dir_handle = INVALID_HANDLE_VALUE;
static std::aligned_storage_t<1U << 18, std::max<size_t>(alignof(FILE_NOTIFY_EXTENDED_INFORMATION), alignof(FILE_NOTIFY_INFORMATION))> watch_buffer;

static std::filesystem::path GetEffectiveLiveDirectory() {
  if (!live_path.empty()) {
    return std::filesystem::path(live_path).lexically_normal();
  }
  return renodx::utils::path::GetLiveOutputPath().lexically_normal();
}

static std::filesystem::path NormalizePathForComparison(const std::filesystem::path& path) {
  std::error_code error_code;
  auto normalized_path = std::filesystem::weakly_canonical(path, error_code);
  if (!error_code) {
    return normalized_path;
  }

  error_code.clear();
  normalized_path = std::filesystem::absolute(path, error_code);
  if (!error_code) {
    return normalized_path.lexically_normal();
  }

  return path.lexically_normal();
}

static bool HasHexPrefix(const std::string& text, std::size_t offset) {
  return text.size() >= offset + 2u
         && text[offset] == '0'
         && (text[offset + 1u] == 'x' || text[offset + 1u] == 'X');
}

static bool AreShadersEquivalent(const CustomShader& lhs, const CustomShader& rhs) {
  if (lhs.is_hlsl != rhs.is_hlsl
      || lhs.is_glsl != rhs.is_glsl
      || lhs.is_slang != rhs.is_slang
      || lhs.file_path != rhs.file_path
      || lhs.shader_hash != rhs.shader_hash
      || lhs.removed != rhs.removed) {
    return false;
  }

  if (lhs.IsCompilationOK() != rhs.IsCompilationOK()) {
    return false;
  }

  if (lhs.IsCompilationOK()) {
    return lhs.GetCompilationData() == rhs.GetCompilationData();
  }

  return std::string(lhs.GetCompilationException().what()) == rhs.GetCompilationException().what();
}

static void QueueShaderUpdate(uint32_t shader_hash, const CustomShader& custom_shader) {
  pending_custom_shaders_cache[shader_hash] = custom_shader;
  shared_shaders_changed = true;
}

static std::vector<DependencyMetadata> CollectDependencyMetadata(
    const std::filesystem::path& entry_path,
    bool collect_include_dependencies,
    renodx::utils::shader::dependencies::CollectionCache* collection_cache = nullptr,
    std::unordered_map<std::filesystem::path, DependencyMetadata>* metadata_cache = nullptr) {
  std::vector<DependencyMetadata> dependencies;
  if (collect_include_dependencies) {
    const auto dependency_paths = renodx::utils::shader::dependencies::CollectDependencies(entry_path, collection_cache);
    for (const auto& dependency : dependency_paths) {
      if (metadata_cache != nullptr) {
        if (const auto iterator = metadata_cache->find(dependency.path); iterator != metadata_cache->end()) {
          const auto& [cached_path, cached_metadata] = *iterator;
          dependencies.push_back(cached_metadata);
          continue;
        }
      }

      auto last_write_time = std::filesystem::file_time_type::min();
      if (dependency.exists) {
        std::error_code error_code;
        last_write_time = std::filesystem::last_write_time(dependency.path, error_code);
        if (error_code) {
          last_write_time = std::filesystem::file_time_type::min();
        }
      }
      DependencyMetadata metadata = {
          .path = dependency.path,
          .exists = dependency.exists,
          .last_write_time = last_write_time,
      };
      if (metadata_cache != nullptr) {
        metadata_cache->emplace(metadata.path, metadata);
      }
      dependencies.push_back(std::move(metadata));
    }
    return dependencies;
  }

  auto normalized_path = NormalizePathForComparison(entry_path);
  dependencies.push_back(DependencyMetadata{
      .path = normalized_path,
      .exists = false,
      .last_write_time = std::filesystem::file_time_type::min(),
  });
  std::error_code error_code;
  dependencies.front().exists = std::filesystem::exists(normalized_path, error_code) && !error_code;
  if (dependencies.front().exists) {
    error_code.clear();
    dependencies.front().last_write_time = std::filesystem::last_write_time(normalized_path, error_code);
    if (error_code) {
      dependencies.front().last_write_time = std::filesystem::file_time_type::min();
    }
  }
  return dependencies;
}

struct ParsedShaderFile {
  uint32_t shader_hash = 0u;
  bool is_hlsl = false;
  bool is_glsl = false;
  bool is_slang = false;
  bool compile_glsl_to_spirv = false;
  reshade::api::device_api glsl_device_api = reshade::api::device_api::opengl;
  std::string shader_target;
};

static std::optional<ParsedShaderFile> ParseShaderFile(
    const std::filesystem::path& entry_path,
    reshade::api::device_api local_device_api) {
  auto parse_stage_target_and_hash = [](const std::filesystem::path& path, const char* suffix, std::string* out_target, std::string* out_hash) {
    const auto filename = path.filename().string();
    const auto suffix_pos = filename.rfind(suffix);
    if (suffix_pos == std::string::npos || suffix_pos == 0) return false;
    const auto before_suffix = filename.substr(0, suffix_pos);
    const auto target_dot = before_suffix.rfind('.');
    if (target_dot == std::string::npos || target_dot == 0) return false;
    *out_target = before_suffix.substr(target_dot + 1);
    const auto shader_name = before_suffix.substr(0, target_dot);
    if (shader_name.size() < 10 || shader_name.rfind("0x") != shader_name.size() - 10) return false;
    *out_hash = shader_name.substr(shader_name.size() - 8, 8);
    return true;
  };

  const bool is_hlsl = entry_path.extension().compare(".hlsl") == 0;
  const bool is_cso = entry_path.extension().compare(".cso") == 0;
  const bool is_glsl = entry_path.extension().compare(".glsl") == 0;
  const bool is_spv = entry_path.extension().compare(".spv") == 0;
  const bool is_slang = entry_path.extension().compare(".slang") == 0;
  if (!is_hlsl && !is_cso && !is_spv && !is_glsl && !is_slang) return std::nullopt;

  auto basename = entry_path.stem().string();
  std::string hash_string;
  std::string shader_target;
  bool compile_glsl_to_spirv = false;
  auto glsl_device_api = reshade::api::device_api::opengl;
  if (is_hlsl) {
    auto length = basename.length();
    if (length < strlen("0x12345678.xx_x_x")) return std::nullopt;
    const auto hash_prefix_offset = length - strlen("0x12345678.xx_x_x");
    if (!HasHexPrefix(basename, hash_prefix_offset)) return std::nullopt;
    shader_target = basename.substr(length - strlen("xx_x_x"), strlen("xx_x_x"));
    if (shader_target[2] != '_') return std::nullopt;
    if (shader_target[4] != '_') return std::nullopt;
    if (shader_target.ends_with("_x") && shader_target.find("_5_") != std::string::npos) {
      shader_target.back() = local_device_api == reshade::api::device_api::d3d12 ? '1' : '0';
    }
    hash_string = basename.substr(length - strlen("12345678.xx_x_x"), 8);
  } else if (is_slang) {
    if (!parse_stage_target_and_hash(entry_path, ".slang", &shader_target, &hash_string)) return std::nullopt;
  } else if (is_glsl) {
    const auto filename = entry_path.filename().string();
    const bool is_opengl_spirv = filename.ends_with(".gl.glsl");
    const bool is_vulkan_spirv = filename.ends_with(".vk.glsl");
    bool has_stage_suffix = false;
    if (is_opengl_spirv) {
      has_stage_suffix = parse_stage_target_and_hash(entry_path, ".gl.glsl", &shader_target, &hash_string);
      compile_glsl_to_spirv = true;
    } else if (is_vulkan_spirv) {
      has_stage_suffix = parse_stage_target_and_hash(entry_path, ".vk.glsl", &shader_target, &hash_string);
      compile_glsl_to_spirv = true;
      glsl_device_api = reshade::api::device_api::vulkan;
    } else {
      has_stage_suffix = parse_stage_target_and_hash(entry_path, ".glsl", &shader_target, &hash_string);
    }
    if (glsl_device_api != local_device_api) return std::nullopt;
    if (!has_stage_suffix) {
      if (is_opengl_spirv || is_vulkan_spirv) {
        std::stringstream s;
        s << "CompileCustomShaders(Invalid tagged GLSL file format: ";
        s << filename;
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        return std::nullopt;
      }
      if (basename.size() < 10 || !HasHexPrefix(basename, 0u)) {
        std::stringstream s;
        s << "CompileCustomShaders(Invalid file format: ";
        s << basename;
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        return std::nullopt;
      }
      hash_string = basename.substr(2, 8);
    } else if (shader_target != "frag" && shader_target != "vert" && shader_target != "comp") {
      shader_target.clear();
    }
  } else if (is_cso || is_spv) {
    // Binary files must start with 0x12345678. The rest of the basename is ignored.
    if (basename.size() < 10 || !HasHexPrefix(basename, 0u)) {
      std::stringstream s;
      s << "CompileCustomShaders(Invalid file format: ";
      s << basename;
      s << ")";
      reshade::log::message(reshade::log::level::warning, s.str().c_str());
      return std::nullopt;
    }
    hash_string = basename.substr(2, 8);
  }

  uint32_t shader_hash = 0u;
  const auto [hash_end, hash_error] = std::from_chars(
      hash_string.data(),
      hash_string.data() + hash_string.size(),
      shader_hash,
      16);
  if (hash_error != std::errc{} || hash_end != hash_string.data() + hash_string.size()) {
    std::stringstream s;
    s << "CompileCustomShaders(Invalid shader hash: ";
    s << hash_string;
    s << ", at " << entry_path;
    s << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
    return std::nullopt;
  }

  return ParsedShaderFile{
      .shader_hash = shader_hash,
      .is_hlsl = is_hlsl,
      .is_glsl = is_glsl,
      .is_slang = is_slang,
      .compile_glsl_to_spirv = compile_glsl_to_spirv,
      .glsl_device_api = glsl_device_api,
      .shader_target = std::move(shader_target),
  };
}

static CustomShader CompileShader(
    const std::filesystem::path& entry_path,
    const ParsedShaderFile& parsed,
    reshade::api::device_api local_device_api,
    const std::vector<std::pair<std::string, std::string>>& shader_defines) {
  CustomShader custom_shader = {
      .compilation = std::vector<uint8_t>{},
      .is_hlsl = parsed.is_hlsl,
      .is_glsl = parsed.is_glsl,
      .is_slang = parsed.is_slang,
      .file_path = entry_path,
      .shader_hash = parsed.shader_hash,
      .removed = false,
  };

  if (parsed.is_hlsl || parsed.is_slang || parsed.compile_glsl_to_spirv) {
    reshade::log::message(
        reshade::log::level::debug,
        std::format(
            "loadCustomShaders(Compiling file: {}, hash: 0x{:08X}, target: {})",
            entry_path.string(),
            parsed.shader_hash,
            parsed.shader_target)
            .c_str());
  }

  try {
    if (parsed.is_hlsl) {
      custom_shader.compilation = renodx::utils::shader::compiler::directx::CompileShaderFromFile(
          entry_path.c_str(),
          parsed.shader_target.c_str(),
          shader_defines);
    } else if (parsed.is_slang && local_device_api == reshade::api::device_api::vulkan) {
      const auto results = renodx::utils::shader::compiler::vulkan::CompileShadersFromFiles(
          {{
              .file_path = entry_path,
              .shader_target = parsed.shader_target,
              .shader_hash = parsed.shader_hash,
          }},
          shader_defines);
      if (results.empty()) {
        throw std::exception("Slang compiler produced no result.");
      }
      custom_shader.compilation = results.front().compilation;
    } else if (parsed.is_glsl && parsed.compile_glsl_to_spirv) {
      if (parsed.shader_target.empty()) {
        throw std::exception("Invalid GLSL shader stage. Expected frag, vert, or comp before the backend tag.");
      }
      custom_shader.compilation = renodx::utils::shader::compiler::vulkan::CompileGlslFromFile(
          entry_path.c_str(),
          parsed.shader_target.c_str(),
          parsed.glsl_device_api == reshade::api::device_api::vulkan
              ? renodx::utils::shader::compiler::vulkan::GlslTargetEnvironment::VULKAN
              : renodx::utils::shader::compiler::vulkan::GlslTargetEnvironment::OPENGL,
          shader_defines);
    } else if (parsed.is_slang) {
      throw std::exception("Slang source shaders require Vulkan API.");
    } else {
      custom_shader.compilation = utils::path::ReadBinaryFile(entry_path);
    }
  } catch (const std::exception& exception) {
    custom_shader.compilation = exception;
    reshade::log::message(
        reshade::log::level::warning,
        std::format("loadCustomShaders(Compilation failed: {}, {})", entry_path.string(), exception.what()).c_str());
  }

  return custom_shader;
}

static bool CompileCustomShaders() {
  constexpr std::size_t COMPILE_WORKER_COUNT = 4u;
  const std::scoped_lock compile_lock(compile_execution_mutex);
  struct CompileConfigSnapshot {
    std::filesystem::path directory;
    std::vector<std::pair<std::string, std::string>> shader_defines;
    std::size_t shader_defines_revision = 0u;
    std::optional<gtl::flat_hash_set<uint32_t>> shader_hash_filter = std::nullopt;
  };
  const auto config = []() {
    const std::shared_lock state_lock(mutex);
    return CompileConfigSnapshot{
        .directory = GetEffectiveLiveDirectory(),
        .shader_defines = shared_shader_defines,
        .shader_defines_revision = shared_shader_defines_revision,
        .shader_hash_filter = shader_hash_filter,
    };
  }();
  const auto local_device_api = static_cast<reshade::api::device_api>(
      requested_target_device_api.load(std::memory_order_acquire));

  struct PendingShaderCompile {
    ParsedShaderFile parsed;
    BuildMetadata build_metadata;
    std::optional<CustomShader> custom_shader = std::nullopt;
  };

  const auto refresh_started_at = std::chrono::steady_clock::now();
  reshade::log::message(
      reshade::log::level::debug,
      std::format("loadCustomShaders(Scanning directory: {})", config.directory.string()).c_str());
  gtl::flat_hash_set<uint32_t> shader_hashes_processed = {};
  std::vector<PendingShaderCompile> pending_compiles = {};
  bool has_updates = false;

  try {
    if (!std::filesystem::exists(config.directory)) {
      std::filesystem::create_directories(config.directory);
    }

    std::vector<std::filesystem::path> shader_file_paths;
    for (auto iterator = std::filesystem::recursive_directory_iterator(
             config.directory,
             std::filesystem::directory_options::skip_permission_denied);
         iterator != std::filesystem::recursive_directory_iterator();
         ++iterator) {
      const auto& entry = *iterator;
      if (entry.is_directory()) {
        const auto folder_name = entry.path().filename().string();
        if (!folder_name.empty() && folder_name.front() == '.') {
          iterator.disable_recursion_pending();
          continue;
        }
      }
      if (!entry.is_regular_file()) continue;

      const auto entry_path = NormalizePathForComparison(entry.path());

      if (!entry_path.has_stem() || !entry_path.has_extension()) continue;

      shader_file_paths.push_back(entry_path);
    }

    // Duplicate hashes are ignored after the first match, so process paths in a stable order:
    // the first path alphabetically wins.
    std::sort(shader_file_paths.begin(), shader_file_paths.end(), [](const auto& lhs, const auto& rhs) {
      return lhs.native() < rhs.native();
    });

    reshade::log::message(
        reshade::log::level::debug,
        std::format(
            "loadCustomShaders(Discovered {} file(s); checking shader metadata and dependencies.)",
            shader_file_paths.size())
            .c_str());

    renodx::utils::shader::dependencies::CollectionCache dependency_collection_cache;
    std::unordered_map<std::filesystem::path, DependencyMetadata> dependency_metadata_cache;
    for (const auto& entry_path : shader_file_paths) {
      auto parsed = ParseShaderFile(entry_path, local_device_api);
      if (!parsed.has_value()) continue;
      const auto shader_hash = parsed->shader_hash;

      if (shader_hashes_processed.contains(shader_hash)) {
        std::stringstream s;
        s << "CompileCustomShaders(Ignoring duplicate shader: ";
        s << PRINT_CRC32(shader_hash);
        s << ", at " << entry_path;
        s << ")";
        reshade::log::message(reshade::log::level::warning, s.str().c_str());
        continue;
      }
      shader_hashes_processed.emplace(shader_hash);

      if (config.shader_hash_filter.has_value() && !config.shader_hash_filter->contains(shader_hash)) continue;

      BuildMetadata next_build_metadata = {
          .file_path = entry_path,
          .dependencies = CollectDependencyMetadata(
              entry_path,
              parsed->is_hlsl || parsed->is_slang || parsed->is_glsl,
              &dependency_collection_cache,
              &dependency_metadata_cache),
          .defines_revision = config.shader_defines_revision,
          .device_api = local_device_api,
      };

      const auto previous_build_metadata = build_metadata_cache.find(shader_hash);
      bool cached_build_is_identical = false;
      if (previous_build_metadata != build_metadata_cache.end()
          && custom_shaders_cache.contains(shader_hash)) {
        const auto& [cached_hash, cached_metadata] = *previous_build_metadata;
        cached_build_is_identical = cached_metadata.file_path == next_build_metadata.file_path
                                    && cached_metadata.defines_revision == next_build_metadata.defines_revision
                                    && cached_metadata.device_api == next_build_metadata.device_api
                                    && std::ranges::equal(
                                        cached_metadata.dependencies,
                                        next_build_metadata.dependencies);
      }
      if (cached_build_is_identical) {
        continue;
      }

      pending_compiles.push_back(PendingShaderCompile{
          .parsed = std::move(*parsed),
          .build_metadata = std::move(next_build_metadata),
      });
    }

    const auto compile_worker_count = std::min(COMPILE_WORKER_COUNT, pending_compiles.size());
    const auto parsed_include_count = std::ranges::count_if(dependency_collection_cache.files, [](const auto& entry) {
      const auto& [path, file_entry] = entry;
      return file_entry.includes_parsed;
    });
    reshade::log::message(
        reshade::log::level::debug,
        std::format(
            "loadCustomShaders(Prepared {} shader compilation(s) from {} shader file(s), parsed {} unique include source(s) in {} ms; worker count: {})",
            pending_compiles.size(),
            shader_hashes_processed.size(),
            parsed_include_count,
            std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - refresh_started_at)
                .count(),
            compile_worker_count)
            .c_str());

    if (!pending_compiles.empty()) {
      const auto compilation_started_at = std::chrono::steady_clock::now();
      std::atomic_size_t next_compile_index = 0u;
      struct CompileWorkerProgress {
        std::optional<std::size_t> compile_index = std::nullopt;
        std::chrono::steady_clock::time_point started_at = {};
      };
      renodx::utils::platform::Mutex compile_progress_mutex;
      renodx::utils::platform::ConditionVariable compile_progress_cv;
      std::vector<CompileWorkerProgress> compile_worker_progress(compile_worker_count);
      std::size_t completed_compile_count = 0u;
      std::vector<std::jthread> compile_workers = {};
      compile_workers.reserve(compile_worker_count);
      for (std::size_t worker_index = 0u; worker_index < compile_worker_count; ++worker_index) {
        compile_workers.emplace_back([&pending_compiles,
                                      &config,
                                      &next_compile_index,
                                      &compile_progress_mutex,
                                      &compile_progress_cv,
                                      &compile_worker_progress,
                                      &completed_compile_count,
                                      worker_index]() {
          // Full Windows background mode can indefinitely starve CPU-intensive DXC
          // optimization while a game is active. Below-normal priority preserves
          // foreground responsiveness without suppressing compiler progress.
          SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
          for (auto compile_index = next_compile_index.fetch_add(1u, std::memory_order_relaxed);
               compile_index < pending_compiles.size();
               compile_index = next_compile_index.fetch_add(1u, std::memory_order_relaxed)) {
            auto& pending_compile = pending_compiles[compile_index];
            const auto compile_started_at = std::chrono::steady_clock::now();
            {
              const std::scoped_lock progress_lock(compile_progress_mutex);
              compile_worker_progress[worker_index] = {
                  .compile_index = compile_index,
                  .started_at = compile_started_at,
              };
            }
            try {
              pending_compile.custom_shader = CompileShader(
                  pending_compile.build_metadata.file_path,
                  pending_compile.parsed,
                  pending_compile.build_metadata.device_api,
                  config.shader_defines);
            } catch (const std::exception& exception) {
              reshade::log::message(
                  reshade::log::level::error,
                  std::format(
                      "loadCustomShaders(Worker {} threw compiling '{}': {})",
                      worker_index,
                      pending_compile.build_metadata.file_path.string(),
                      exception.what())
                      .c_str());
              pending_compile.custom_shader = CustomShader{
                  .compilation = exception,
                  .is_hlsl = pending_compile.parsed.is_hlsl,
                  .is_glsl = pending_compile.parsed.is_glsl,
                  .is_slang = pending_compile.parsed.is_slang,
                  .file_path = pending_compile.build_metadata.file_path,
                  .shader_hash = pending_compile.parsed.shader_hash,
                  .removed = false,
              };
            } catch (...) {
              reshade::log::message(
                  reshade::log::level::error,
                  std::format(
                      "loadCustomShaders(Worker {} threw unknown exception compiling '{}')",
                      worker_index,
                      pending_compile.build_metadata.file_path.string())
                      .c_str());
              pending_compile.custom_shader = CustomShader{
                  .compilation = std::exception("Unhandled shader compilation failure."),
                  .is_hlsl = pending_compile.parsed.is_hlsl,
                  .is_glsl = pending_compile.parsed.is_glsl,
                  .is_slang = pending_compile.parsed.is_slang,
                  .file_path = pending_compile.build_metadata.file_path,
                  .shader_hash = pending_compile.parsed.shader_hash,
                  .removed = false,
              };
            }

            const auto elapsed_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                                        std::chrono::steady_clock::now() - compile_started_at)
                                        .count();
            {
              const std::scoped_lock progress_lock(compile_progress_mutex);
              compile_worker_progress[worker_index].compile_index = std::nullopt;
              completed_compile_count += 1u;
            }
            compile_progress_cv.notify_one();

            const bool ok = pending_compile.custom_shader->IsCompilationOK();
            reshade::log::message(
                reshade::log::level::debug,
                std::format(
                    "loadCustomShaders(Worker {} finished file: {}, hash: 0x{:08X}, status: {}{}, duration: {} ms)",
                    worker_index,
                    pending_compile.build_metadata.file_path.string(),
                    pending_compile.parsed.shader_hash,
                    ok ? "success" : "failed",
                    ok ? std::format(", output: {} bytes", pending_compile.custom_shader->GetCompilationData().size()) : std::string{},
                    elapsed_ms)
                    .c_str());
          }
        });
      }

      {
        std::unique_lock progress_lock(compile_progress_mutex);
        while (completed_compile_count < pending_compiles.size()) {
          if (compile_progress_cv.wait_for(progress_lock, std::chrono::seconds(10), [&]() {
                return completed_compile_count == pending_compiles.size();
              })) {
            break;
          }

          const auto now = std::chrono::steady_clock::now();
          std::string message = std::format(
              "loadCustomShaders(Compilation progress: {}/{} finished; active:",
              completed_compile_count,
              pending_compiles.size());
          for (std::size_t worker_index = 0u; worker_index < compile_worker_progress.size(); ++worker_index) {
            const auto& progress = compile_worker_progress[worker_index];
            if (!progress.compile_index.has_value()) continue;
            const auto& pending_compile = pending_compiles[*progress.compile_index];
            message += std::format(
                " [worker {}: 0x{:08X}, {} ms, {}]",
                worker_index,
                pending_compile.parsed.shader_hash,
                std::chrono::duration_cast<std::chrono::milliseconds>(now - progress.started_at).count(),
                pending_compile.build_metadata.file_path.filename().string());
          }
          message += ')';
          progress_lock.unlock();
          reshade::log::message(reshade::log::level::debug, message.c_str());
          progress_lock.lock();
        }
      }
      compile_workers.clear();

      reshade::log::message(
          reshade::log::level::debug,
          std::format(
              "loadCustomShaders(Finished {} shader compilation(s) in {} ms; updating shader cache.)",
              pending_compiles.size(),
              std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::steady_clock::now() - compilation_started_at)
                  .count())
              .c_str());
    }
  } catch (const std::exception& ex) {
    reshade::log::message(reshade::log::level::error, ex.what());
    return false;
  }

  const std::scoped_lock publish_lock(mutex);
  for (auto& pending_compile : pending_compiles) {
    if (!pending_compile.custom_shader.has_value()) continue;

    const auto shader_hash = pending_compile.parsed.shader_hash;
    const auto previous_shader = custom_shaders_cache.find(shader_hash);
    bool should_queue_update = true;
    if (previous_shader != custom_shaders_cache.end()) {
      const auto& [existing_hash, existing_shader] = *previous_shader;
      should_queue_update = !AreShadersEquivalent(existing_shader, *pending_compile.custom_shader);
    }
    if (should_queue_update) {
      QueueShaderUpdate(shader_hash, *pending_compile.custom_shader);
      has_updates = true;
    }

    build_metadata_cache[shader_hash] = std::move(pending_compile.build_metadata);
    custom_shaders_cache[shader_hash] = std::move(*pending_compile.custom_shader);
  }

  for (auto iterator = build_metadata_cache.begin(); iterator != build_metadata_cache.end();) {
    const auto& [shader_hash, metadata] = *iterator;
    if (shader_hashes_processed.contains(shader_hash)) {
      ++iterator;
      continue;
    }

    iterator = build_metadata_cache.erase(iterator);
    if (auto custom_shader = custom_shaders_cache.find(shader_hash); custom_shader != custom_shaders_cache.end()) {
      auto& [removed_hash, existing_shader] = *custom_shader;
      auto removed_shader = existing_shader;
      removed_shader.removed = true;
      QueueShaderUpdate(removed_hash, removed_shader);
      custom_shaders_cache.erase(custom_shader);
      has_updates = true;
    }
  }

  custom_shaders_count = custom_shaders_cache.size();
  if (!has_updates && pending_custom_shaders_cache.empty()) {
    shared_shaders_changed = false;
  }
  return has_updates;
}

static void CALLBACK HandleEventCallback(DWORD error_code, DWORD bytes_transferred, LPOVERLAPPED overlapped) {
  if (error_code == ERROR_OPERATION_ABORTED) {
    return;
  }
  shared_watcher_running = false;
  QueueCompile();
}

static bool EnableLiveWatcher(const std::filesystem::path& directory) {
  std::filesystem::create_directories(directory);

  reshade::log::message(reshade::log::level::info, "Watching live.");

  watched_directory = NormalizePathForComparison(directory);
  m_target_dir_handle = CreateFileW(
      directory.c_str(),
      FILE_LIST_DIRECTORY,
      (FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE),
      NULL,  // NOLINT
      OPEN_EXISTING,
      (FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED),
      NULL  // NOLINT
  );
  if (m_target_dir_handle == INVALID_HANDLE_VALUE) {
    reshade::log::message(reshade::log::level::error, "ToggleLiveWatching(targetHandle: invalid)");
    return false;
  }
  {
    std::stringstream s;
    s << "ToggleLiveWatching(targetHandle: ";
    s << reinterpret_cast<uintptr_t>(m_target_dir_handle);
    s << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
  }

  memset(&watch_buffer, 0, sizeof(watch_buffer));
  overlapped = {0};
  overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);  // NOLINT
  if (overlapped.hEvent == nullptr) {
    CloseHandle(m_target_dir_handle);
    m_target_dir_handle = INVALID_HANDLE_VALUE;
    watched_directory.clear();
    std::stringstream s;
    s << "ToggleLiveWatching(CreateEvent: Failed: ";
    s << GetLastError();
    s << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    return false;
  }

  const BOOL success = ReadDirectoryChangesExW(
      m_target_dir_handle,
      &watch_buffer,
      sizeof(watch_buffer),
      TRUE,
      FILE_NOTIFY_CHANGE_FILE_NAME
          | FILE_NOTIFY_CHANGE_DIR_NAME
          | FILE_NOTIFY_CHANGE_ATTRIBUTES
          | FILE_NOTIFY_CHANGE_SIZE
          | FILE_NOTIFY_CHANGE_CREATION
          | FILE_NOTIFY_CHANGE_LAST_WRITE,
      NULL,  // NOLINT
      &overlapped,
      &HandleEventCallback,
      ReadDirectoryNotifyExtendedInformation);

  if (success == FALSE) {
    CloseHandle(m_target_dir_handle);
    m_target_dir_handle = INVALID_HANDLE_VALUE;
    CloseHandle(overlapped.hEvent);
    overlapped.hEvent = nullptr;
    watched_directory.clear();
    std::stringstream s;
    s << "ToggleLiveWatching(ReadDirectoryChangesExW: Failed: ";
    s << GetLastError();
    s << ")";
    reshade::log::message(reshade::log::level::error, s.str().c_str());
    return false;
  }
  reshade::log::message(reshade::log::level::info, "ToggleLiveWatching(ReadDirectoryChangesExW: Listening.)");
  return true;
}

static void DisableLiveWatcher(bool cancel_pending = true) {
  if (m_target_dir_handle != INVALID_HANDLE_VALUE) {
    if (cancel_pending) {
      reshade::log::message(reshade::log::level::info, "Cancelling live.");
      CancelIoEx(m_target_dir_handle, &overlapped);
    }
    CloseHandle(m_target_dir_handle);
    m_target_dir_handle = INVALID_HANDLE_VALUE;
  }
  if (overlapped.hEvent != nullptr) {
    CloseHandle(overlapped.hEvent);
    overlapped.hEvent = nullptr;
  }
  watched_directory.clear();
}

static void Watch() {
  class ThreadBackgroundMode {
   public:
    ThreadBackgroundMode() {
      enabled = SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN) != FALSE;
      if (!enabled) {
        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
      }
    }

    ~ThreadBackgroundMode() {
      if (enabled) {
        SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_END);
      }
    }

    ThreadBackgroundMode(const ThreadBackgroundMode&) = delete;
    ThreadBackgroundMode& operator=(const ThreadBackgroundMode&) = delete;

   private:
    bool enabled = false;
  };

  ThreadBackgroundMode background_mode;

  while (true) {
    {
      if (!worker_wake_state.worker_enabled) {
        DisableLiveWatcher();
        shared_watcher_running = false;
        return;
      }

      if (worker_wake_state.watcher_enabled) {
        std::filesystem::path effective_directory;
        {
          const std::shared_lock state_lock(mutex);
          effective_directory = NormalizePathForComparison(GetEffectiveLiveDirectory());
        }
        if (shared_watcher_running && effective_directory != watched_directory) {
          DisableLiveWatcher();
          shared_watcher_running = false;
        }
        if (!shared_watcher_running) {
          DisableLiveWatcher(false);
          if (EnableLiveWatcher(effective_directory)) {
            shared_watcher_running = true;
          }
        }
      } else if (shared_watcher_running || m_target_dir_handle != INVALID_HANDLE_VALUE) {
        DisableLiveWatcher();
        shared_watcher_running = false;
      }

      if (shared_compile_pending.exchange(false)) {
        const auto request_id = worker_wake_state.compile_request_id.load(std::memory_order_acquire);
        CompileCustomShaders();
        MarkCompileCompleted(request_id);
      }
    }

    if (shared_watcher_running) {
      WaitForSingleObjectEx(overlapped.hEvent, 100, TRUE);
    } else {
      std::unique_lock wake_lock(worker_wake_state.mutex);
      worker_wake_state.cv.wait(wake_lock, []() {
        return !worker_wake_state.worker_enabled
               || worker_wake_state.watcher_enabled
               || shared_compile_pending.load(std::memory_order_acquire);
      });
    }
  }
}
}  // namespace internal

static CompileRequestId Start() {
  {
    const std::scoped_lock wake_lock(internal::worker_wake_state.mutex);
    internal::worker_wake_state.worker_enabled = true;
    internal::worker_wake_state.watcher_enabled = true;
  }
  const auto request_id = internal::QueueCompile();
  if (!internal::worker_thread.has_value()) {
    internal::worker_thread = std::thread(internal::Watch);
  }
  return request_id;
}

static CompileRequestId CompileAsync() {
  {
    const std::scoped_lock wake_lock(internal::worker_wake_state.mutex);
    internal::worker_wake_state.worker_enabled = true;
    internal::worker_wake_state.watcher_enabled = false;
  }
  const auto request_id = internal::QueueCompile();
  if (!internal::worker_thread.has_value()) {
    internal::worker_thread = std::thread(internal::Watch);
  }
  return request_id;
}

static void Stop() {
  if (!internal::worker_thread.has_value()) return;
  {
    const std::scoped_lock wake_lock(internal::worker_wake_state.mutex);
    internal::worker_wake_state.worker_enabled = false;
    internal::worker_wake_state.watcher_enabled = false;
  }
  internal::worker_wake_state.cv.notify_one();
  internal::worker_thread->join();
  internal::worker_thread.reset();
}

static bool IsEnabled() {
  return internal::worker_wake_state.watcher_enabled;
}

static bool IsRunning() {
  return internal::worker_wake_state.worker_enabled;
}

// Retrieves and consumes all compiled shareds
static std::unordered_map<uint32_t, CustomShader> FlushCompiledShaders() {
  const std::scoped_lock lock(internal::mutex);
  std::unordered_map<uint32_t, CustomShader> copy = internal::pending_custom_shaders_cache;
  internal::pending_custom_shaders_cache.clear();
  internal::shared_shaders_changed = false;
  return copy;
}

static std::unordered_map<uint32_t, CustomShader> GetCompiledShaders() {
  const std::shared_lock lock(internal::mutex);
  return internal::custom_shaders_cache;
}

static std::optional<std::unordered_map<uint32_t, CustomShader>> TryGetCompiledShaders(
    CompileRequestId request_id,
    bool flush_pending) {
  if (request_id == 0u
      || internal::worker_wake_state.compile_completed_id.load(std::memory_order_acquire) < request_id) {
    return std::nullopt;
  }

  std::unique_lock lock(internal::mutex, std::try_to_lock);
  if (!lock.owns_lock()
      || internal::worker_wake_state.compile_completed_id.load(std::memory_order_acquire) < request_id) {
    return std::nullopt;
  }

  auto copy = internal::custom_shaders_cache;
  if (flush_pending) {
    internal::pending_custom_shaders_cache.clear();
    internal::shared_shaders_changed = false;
  }
  return copy;
}

static bool HasChanged() {
  return internal::shared_shaders_changed;
}

// nullopt includes all files; an empty set includes none. Existing cached replacements are retained.
static void SetShaderHashFilter(const std::optional<gtl::flat_hash_set<uint32_t>>& shader_hashes) {
  {
    const std::scoped_lock lock(internal::mutex);
    if (internal::shader_hash_filter == shader_hashes) return;
    internal::shader_hash_filter = shader_hashes;
  }
  internal::QueueCompile();
}

static bool CompileSync() {
  const auto request_id = internal::worker_wake_state.compile_request_id.fetch_add(1u, std::memory_order_acq_rel) + 1u;
  internal::shared_compile_pending.store(false, std::memory_order_release);
  const auto result = internal::CompileCustomShaders();
  internal::MarkCompileCompleted(request_id);
  return result;
}

static bool HasPendingCompile() {
  return internal::shared_compile_pending.load(std::memory_order_acquire)
         || internal::worker_wake_state.compile_completed_id.load(std::memory_order_acquire)
                < internal::worker_wake_state.compile_request_id.load(std::memory_order_acquire);
}

static bool SetTargetDeviceApi(reshade::api::device_api device_api) {
  const auto requested_device_api = static_cast<uint32_t>(device_api);
  if (internal::requested_target_device_api.exchange(requested_device_api, std::memory_order_acq_rel)
      == requested_device_api) {
    return false;
  }
  internal::QueueCompile();
  return true;
}

static void SetDeviceApi(reshade::api::device_api device_api) {
  SetTargetDeviceApi(device_api);
}

[[nodiscard]] static std::optional<CustomShader> CompileShaderFile(
    const std::filesystem::path& file_path,
    uint32_t shader_hash,
    std::optional<reshade::api::device_api> device_api = std::nullopt) {
  struct SingleFileSnapshot {
    reshade::api::device_api device_api = reshade::api::device_api::d3d11;
    std::vector<std::pair<std::string, std::string>> shader_defines;
  };
  const auto snapshot = [&]() {
    const std::shared_lock lock(internal::mutex);
    return SingleFileSnapshot{
        .device_api = device_api.value_or(static_cast<reshade::api::device_api>(
            internal::requested_target_device_api.load(std::memory_order_acquire))),
        .shader_defines = internal::shared_shader_defines,
    };
  }();
  const auto entry_path = internal::NormalizePathForComparison(file_path);
  auto parsed = internal::ParseShaderFile(entry_path, snapshot.device_api);
  if (!parsed.has_value()) return std::nullopt;
  parsed->shader_hash = shader_hash;
  return internal::CompileShader(entry_path, *parsed, snapshot.device_api, snapshot.shader_defines);
}

template <class T>
static void SetShaderDefines(const T& defines) {
  {
    const std::scoped_lock lock(internal::mutex);
    internal::shared_shader_defines.clear();
    for (const auto& pair : defines) {
      internal::shared_shader_defines.emplace_back(pair);
    }
    internal::shared_shader_defines_revision += 1u;
  }
  internal::QueueCompile();
}

static void SetShaderDefines(const std::vector<std::pair<std::string, std::string>>& defines) {
  {
    const std::scoped_lock lock(internal::mutex);
    internal::shared_shader_defines = defines;
    internal::shared_shader_defines_revision += 1u;
  }
  internal::QueueCompile();
}

static std::string GetLivePath() {
  const std::shared_lock lock(internal::mutex);
  return internal::live_path;
}

static void SetLivePath(const std::string& live_path) {
  {
    const std::scoped_lock lock(internal::mutex);
    internal::live_path.assign(live_path);
  }
  internal::QueueCompile();
}

static CompileRequestId RequestCompile() {
  return internal::QueueCompile();
}

}  // namespace renodx::utils::shader::compiler::watcher

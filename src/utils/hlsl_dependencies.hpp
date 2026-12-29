/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <string>
#include <system_error>
#include <unordered_map>
#include <utility>
#include <vector>

namespace renodx::utils::shader::dependencies {

namespace fs = std::filesystem;

struct DependencyPath {
  fs::path path;
  bool exists = false;
};

struct FileCacheEntry {
  std::set<fs::path> includes;
  bool includes_parsed = false;
  bool exists_checked = false;
  bool exists = false;
};

struct CollectionCache {
  std::unordered_map<fs::path, fs::path> normalized_paths;
  std::unordered_map<fs::path, FileCacheEntry> files;
};

inline fs::path NormalizePath(const fs::path& path, CollectionCache* cache = nullptr) {
  if (cache != nullptr) {
    if (const auto iterator = cache->normalized_paths.find(path); iterator != cache->normalized_paths.end()) {
      return iterator->second;
    }
  }

  std::error_code error_code;
  auto normalized_path = fs::weakly_canonical(path, error_code);
  if (error_code) {
    error_code.clear();
    normalized_path = fs::absolute(path, error_code);
    if (!error_code) {
      normalized_path = normalized_path.lexically_normal();
    } else {
      normalized_path = path.lexically_normal();
    }
  }

  if (cache != nullptr) {
    cache->normalized_paths.emplace(path, normalized_path);
    cache->normalized_paths.try_emplace(normalized_path, normalized_path);
  }
  return normalized_path;
}

inline bool ShouldTrackIncludeDependency(const fs::path& include_path, bool exists) {
  if (include_path.extension() == ".hpp") return false;
  if (!exists && !include_path.has_extension()) return false;
  return true;
}

inline std::set<fs::path> ParseIncludes(const fs::path& hlsl_file, CollectionCache* cache = nullptr) {
  std::set<fs::path> includes;
  std::ifstream file(hlsl_file);
  if (!file.is_open()) {
    return includes;
  }

  // Only quoted includes are local shader file dependencies. Angle includes are
  // compiler/system include lookups (for example C++ headers in shared files)
  // and should not be resolved relative to the current HLSL file.
  static const std::regex INCLUDE_REGEX(R"(^\s*#\s*include\s+"([^"]+)["])");
  std::string line;
  const auto base_dir = NormalizePath(hlsl_file, cache).parent_path();

  while (std::getline(file, line)) {
    std::smatch match;
    if (!std::regex_search(line, match, INCLUDE_REGEX)) {
      continue;
    }

    includes.insert(NormalizePath(base_dir / match[1].str(), cache));
  }

  return includes;
}

inline void CollectIncludedDependencies(
    const fs::path& hlsl_file,
    std::vector<DependencyPath>& dependencies,
    CollectionCache* cache = nullptr) {
  CollectionCache local_cache;
  if (cache == nullptr) {
    cache = &local_cache;
  }
  std::set<fs::path> visited;
  std::vector<fs::path> pending = {NormalizePath(hlsl_file, cache)};

  while (!pending.empty()) {
    auto normalized = std::move(pending.back());
    pending.pop_back();
    if (!visited.emplace(normalized).second) {
      continue;
    }

    auto& file_entry = cache->files[normalized];
    if (!file_entry.includes_parsed) {
      file_entry.includes = ParseIncludes(normalized, cache);
      file_entry.includes_parsed = true;
    }

    for (const auto& include_path : file_entry.includes) {
      auto& include_entry = cache->files[include_path];
      if (!include_entry.exists_checked) {
        std::error_code error_code;
        include_entry.exists = fs::exists(include_path, error_code) && !error_code;
        include_entry.exists_checked = true;
      }
      const bool valid_dependency = include_entry.exists;
      if (!ShouldTrackIncludeDependency(include_path, valid_dependency)) {
        continue;
      }

      dependencies.push_back(DependencyPath{
          .path = include_path,
          .exists = valid_dependency,
      });
      if (valid_dependency) {
        pending.push_back(include_path);
      }
    }
  }
}

inline std::vector<DependencyPath> CollectDependencies(
    const fs::path& hlsl_file,
    CollectionCache* cache = nullptr) {
  CollectionCache local_cache;
  if (cache == nullptr) {
    cache = &local_cache;
  }
  const auto normalized = NormalizePath(hlsl_file, cache);
  auto& file_entry = cache->files[normalized];
  if (!file_entry.exists_checked) {
    std::error_code error_code;
    file_entry.exists = fs::exists(normalized, error_code) && !error_code;
    file_entry.exists_checked = true;
  }
  std::vector<DependencyPath> dependencies = {
      DependencyPath{
          .path = normalized,
          .exists = file_entry.exists,
      },
  };

  CollectIncludedDependencies(normalized, dependencies, cache);

  std::set<fs::path> seen;
  std::vector<DependencyPath> unique_dependencies;
  unique_dependencies.reserve(dependencies.size());
  for (const auto& dependency : dependencies) {
    if (seen.emplace(dependency.path).second) {
      unique_dependencies.push_back(dependency);
    }
  }

  return unique_dependencies;
}

}  // namespace renodx::utils::shader::dependencies

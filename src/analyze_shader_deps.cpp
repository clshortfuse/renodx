/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <system_error>

#include "./utils/hlsl_dependencies.hpp"

namespace fs = std::filesystem;

int main(int argc, char* argv[]) {
  if (argc != 4 && argc != 5) {
    std::cerr << "Usage: " << argv[0] << " <input.source> <output.binary> <depfile.d> [dependency-manifest]" << '\n';
    std::cerr << "  Analyzes source #include dependencies and writes a Ninja-style .d file" << '\n';
    return 1;
  }

  const fs::path input_file = argv[1];
  const fs::path output_file = argv[2];
  const fs::path depfile_path = argv[3];

  if (!fs::exists(input_file)) {
    std::cerr << "Error: Input file does not exist: " << input_file << '\n';
    return 1;
  }

  const auto dependencies = renodx::utils::shader::dependencies::CollectDependencies(input_file);

  // Create parent directory if it doesn't exist
  const auto parent_dir = depfile_path.parent_path();
  if (!parent_dir.empty() && !fs::exists(parent_dir)) {
    try {
      fs::create_directories(parent_dir);
    } catch (const std::exception& e) {
      std::cerr << "Error: Could not create directory " << parent_dir << ": " << e.what() << '\n';
      return 1;
    }
  }

  std::ofstream depfile(depfile_path);
  if (!depfile.is_open()) {
    std::cerr << "Error: Could not write dependency file \"" << depfile_path << "\"" << '\n';
    return 1;
  }

  // Format: target: dep1 dep2 dep3 ...
  // Use forward slashes and escape spaces
  const auto escape_path = [](const fs::path& p) {
    std::string str = p.generic_string();
    // Escape spaces for Make/Ninja
    size_t pos = 0;
    while ((pos = str.find(' ', pos)) != std::string::npos) {
      str.replace(pos, 1, "\\ ");
      pos += 2;
    }
    return str;
  };

  depfile << escape_path(output_file) << ":";

  for (const auto& dep : dependencies) {
    depfile << " " << escape_path(dep.path);
  }

  depfile << '\n';
  depfile.close();
  if (!depfile) {
    std::cerr << "Error: Could not finish dependency file " << depfile_path << '\n';
    return 1;
  }

  if (argc == 5) {
    const fs::path manifest_path = argv[4];
    if (const auto manifest_parent_dir = manifest_path.parent_path(); !manifest_parent_dir.empty()) {
      std::error_code error_code;
      fs::create_directories(manifest_parent_dir, error_code);
      if (error_code) {
        std::cerr << "Error: Could not create directory " << manifest_parent_dir << ": " << error_code.message() << '\n';
        return 1;
      }
    }

    std::ofstream manifest(manifest_path, std::ios::binary | std::ios::trunc);
    if (!manifest.is_open()) {
      std::cerr << "Error: Could not write dependency manifest \"" << manifest_path << "\"" << '\n';
      return 1;
    }
    for (const auto& dep : dependencies) {
      manifest << (dep.exists ? "1\t" : "0\t") << dep.path.generic_string() << '\n';
    }
    manifest.close();
    if (!manifest) {
      std::cerr << "Error: Could not finish dependency manifest " << manifest_path << '\n';
      return 1;
    }
  }

  return 0;
}

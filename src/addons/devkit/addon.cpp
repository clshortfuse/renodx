/*
 * Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#include <d3d11.h>
#include <d3d12.h>
#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <cassert>
#include <cctype>
#include <charconv>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <exception>
#include <filesystem>
#include <format>
#include <initializer_list>
#include <memory>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include <deps/imgui/imgui.h>
#include <embed/shaders.h>
#include <include/reshade.hpp>

#include "../../utils/bitwise.hpp"
#include "../../utils/constants.hpp"
#include "../../utils/data.hpp"
#include "../../utils/date.hpp"
#include "../../utils/descriptor.hpp"
#include "../../utils/device.hpp"
#include "../../utils/device_proxy.hpp"
#include "./resource_preview.hpp"
#include "../../utils/device_upgrade.hpp"
#include "../../utils/dlss/streamline.hpp"
#include "../../utils/dlss/debug.hpp"
#include "../../utils/format.hpp"
#include "../../utils/icons.hpp"
#include "../../utils/mcp/server.hpp"
#include "../../utils/path.hpp"
#include "../../utils/pipeline.hpp"
#include "../../utils/pipeline_layout.hpp"
#include "../../utils/png.hpp"
#include "../../utils/resource_replace.hpp"
#include "../../utils/resource_upgrade.hpp"
#include "../../utils/shader.hpp"
#include "../../utils/shader_compiler_directx.hpp"
#include "../../utils/shader_compiler_vulkan.hpp"
#include "../../utils/shader_compiler_watcher.hpp"
#include "../../utils/shader_decompiler_dxc.hpp"
#include "../../utils/shader_dump.hpp"
#include "../../utils/state.hpp"
#include "../../utils/string_view.hpp"
#include "../../utils/swapchain.hpp"
#include "../../utils/swapchain_handler.hpp"
#include "../../utils/trace.hpp"
#include "./formatting.hpp"
#include "./mcp/device_selection.hpp"
#include "./mcp/device_summary.hpp"
#include "./mcp/draw_summary.hpp"
#include "./mcp/live_shaders.hpp"
#include "./mcp/resource_analysis.hpp"
#include "./mcp/resource_history.hpp"
#include "./mcp/resource_clone.hpp"
#include "./mcp/resource_view_summary.hpp"
#include "./mcp/runtime.hpp"
#include "./mcp/server_session.hpp"
#include "./mcp/shader_inspection.hpp"
#include "./mcp/shader_summary.hpp"
#include "./mcp/snapshot_graph.hpp"
#include "./mcp/snapshot_tools.hpp"
#include "./mcp/texture_replace.hpp"
#include "./mcp/virtual_input.hpp"
#include "./tools_path.hpp"

namespace {

using json = renodx::utils::mcp::json;
using ToolResult = renodx::utils::mcp::ToolResult;

namespace devkit_resource_analysis = renodx::addons::devkit::mcp::resource_analysis;
namespace devkit_resource_clone = renodx::addons::devkit::mcp::resource_clone;
namespace devkit_resource_view_summary = renodx::addons::devkit::mcp::resource_view_summary;
namespace devkit_texture_replace = renodx::addons::devkit::mcp::texture_replace;
namespace devkit_virtual_input = renodx::addons::devkit::mcp::virtual_input;
namespace devkit_device_selection = renodx::addons::devkit::mcp::device_selection;
namespace devkit_device_summary = renodx::addons::devkit::mcp::device_summary;
namespace devkit_draw_summary = renodx::addons::devkit::mcp::draw_summary;
namespace devkit_shader_inspection = renodx::addons::devkit::mcp::shader_inspection;
namespace devkit_shader_summary = renodx::addons::devkit::mcp::shader_summary;
namespace devkit_live_shaders = renodx::addons::devkit::mcp::live_shaders;
namespace devkit_snapshot_graph = renodx::addons::devkit::mcp::snapshot_graph;
namespace devkit_mcp_runtime = renodx::addons::devkit::mcp::runtime;
namespace devkit_mcp_server_session = renodx::addons::devkit::mcp::server_session;
namespace devkit_snapshot_tools = renodx::addons::devkit::mcp::snapshot_tools;
namespace devkit_tools_path = renodx::addons::devkit::tools_path;

using renodx::addons::devkit::formatting::FormatHandle;
using renodx::addons::devkit::formatting::FormatPointer;
using renodx::addons::devkit::formatting::FormatShaderHash;
using renodx::addons::devkit::formatting::NarrowAscii;
using renodx::addons::devkit::formatting::StreamToString;

void RegisterDevkitMcpTools(renodx::utils::mcp::Server& server);

inline constexpr std::wstring_view DEVKIT_MCP_PIPE_PREFIX = L"renodx-devkit-mcp";

std::atomic<reshade::api::device*> snapshot_device = nullptr;
std::atomic<reshade::api::device*> snapshot_queued_device = nullptr;
std::atomic<uint32_t> snapshot_submission_counter = 0u;
auto devkit_mcp_session = std::unique_ptr<devkit_mcp_server_session::Session>(
    new devkit_mcp_server_session::Session(devkit_mcp_server_session::Create(DEVKIT_MCP_PIPE_PREFIX)));
std::atomic<uint32_t> devkit_primary_device_api = 0u;

std::atomic_bool snapshot_trace_with_snapshot = false;
std::atomic_bool snapshot_pane_show_vertex_shaders = false;
std::atomic_bool snapshot_pane_show_pixel_shaders = true;
std::atomic_bool snapshot_pane_show_compute_shaders = true;
std::atomic_bool snapshot_pane_show_blends = true;
std::atomic_bool snapshot_pane_expand_all_nodes = true;
std::atomic_bool snapshot_pane_filter_resources_by_shader_use = true;
std::atomic_bool snapshot_pane_show_non_executed_command_lists = false;
std::atomic_bool shaders_pane_show_vertex_shaders = false;
std::atomic_bool shaders_pane_show_pixel_shaders = true;
std::atomic_bool shaders_pane_show_compute_shaders = true;

uint32_t skip_draw_count = 0;
bool capture_streamline_tags = false;

[[nodiscard]] bool SupportsSnapshotSubmissionOrder(reshade::api::device_api api) {
  return api == reshade::api::device_api::d3d12
         || api == reshade::api::device_api::vulkan;
}

void QueueSnapshotCapture(reshade::api::device* device) {
  snapshot_queued_device = device;
  if (snapshot_trace_with_snapshot.load()) {
    renodx::utils::trace::trace_scheduled_device = device;
  }
}
std::atomic_uint32_t device_data_index = 0;

struct ResourceBind {
  enum class BindType : std::uint8_t {
    SRV = 0,
    UAV = 1,
    CBV = 2,
  } type = BindType::SRV;
  uint32_t slot = 0;
  uint32_t space = 0;
};

using ShaderTextResult = std::variant<std::nullopt_t, std::exception, std::string>;

struct ShaderDetails {
  uint32_t shader_hash;
  std::vector<std::string> pipeline_tags;
  std::vector<uint8_t> shader_data;
  ShaderTextResult disassembly = std::nullopt;
  ShaderTextResult decompilation = std::nullopt;
  std::optional<renodx::utils::shader::compiler::directx::DxilProgramVersion> program_version = std::nullopt;
  std::span<const uint8_t> addon_shader;
  std::optional<renodx::utils::shader::compiler::watcher::CustomShader> disk_shader = std::nullopt;
  reshade::api::pipeline_stage shader_type = static_cast<reshade::api::pipeline_stage>(0);
  std::optional<std::vector<ResourceBind>> resource_binds = std::nullopt;
  std::string entrypoint;

  bool bypass_draw = false;

  enum class ShaderSource : std::uint8_t {
    ORIGINAL_SHADER = 0,
    ADDON_SHADER = 1,
    DISK_SHADER = 2,
  } shader_source = ShaderSource::ORIGINAL_SHADER;

  constexpr static const char* SHADER_SOURCE_NAMES[] = {
      "Original",
      "Add-on",
      "File",
  };
};

struct PendingLiveShaderRequest {
  enum class Operation : std::uint8_t {
    LOAD = 0,
    UNLOAD = 1,
    RELOAD_ONE,
  } operation = Operation::LOAD;
  uint32_t shader_hash = 0u;
  std::optional<std::string> file_path;
  std::mutex mutex;
  std::condition_variable cv;
  bool started = false;
  bool canceled = false;
  bool completed = false;
  std::optional<ToolResult> result = std::nullopt;
};

struct ResourceViewDetails {
  reshade::api::resource_view resource_view = {0};
  reshade::api::resource_view_desc resource_view_desc;
  reshade::api::resource resource = {0};
  reshade::api::resource_desc resource_desc;
  reshade::api::resource_view clone_view = {0};
  reshade::api::resource_view_desc clone_view_desc;
  reshade::api::resource clone_resource = {0};
  reshade::api::resource_desc clone_resource_desc;
  std::string resource_reflection;
  std::string resource_view_reflection;
  std::optional<renodx::utils::resource::ResourceUploadSignature> initial_upload = std::nullopt;
  std::optional<renodx::utils::resource::ResourceUploadSignature> latest_upload = std::nullopt;
  bool is_swapchain = false;
  bool is_rtv_upgraded = false;
  bool is_res_upgraded = false;
  bool is_rtv_cloned = false;
  bool is_res_cloned = false;
};

struct PipelineBindDetails {
  reshade::api::pipeline pipeline;
  reshade::api::pipeline_stage pipeline_stage;
  std::vector<uint32_t> shader_hashes;
  std::optional<std::string> name;
};

struct DrawDetails {
  enum class DrawMethods : std::uint8_t {
    PRESENT,
    DRAW,
    DRAW_INDEXED,
    DISPATCH,
    COPY,
    CLEAR_DEPTH_STENCIL,
    STREAMLINE_TAG,
  } draw_method;

  std::chrono::time_point<std::chrono::system_clock> timestamp;
  uint64_t cmd_list_handle = 0u;
  uint64_t command_queue_handle = 0u;
  uint32_t cmd_list_draw_index = 0u;
  uint64_t command_list_recording_id = 0u;
  uint64_t record_sequence = 0u;
  uint32_t submission_order = 0u;
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> srv_binds;
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> uav_binds;
  std::map<std::pair<uint32_t, uint32_t>, reshade::api::buffer_range> constants;
  std::map<uint32_t, ResourceViewDetails> render_targets;
  std::vector<PipelineBindDetails> pipeline_binds;
  std::optional<reshade::api::blend_desc> blend_desc = std::nullopt;
  std::optional<reshade::api::rasterizer_desc> rasterizer_desc = std::nullopt;
  std::optional<std::vector<ResourceBind>> resource_binds = std::nullopt;

  std::optional<ResourceViewDetails> depth_stencil;
  json depth_clear = nullptr;
  std::optional<renodx::utils::state::DepthAttachmentState> depth_state;

  reshade::api::resource copy_source = {0u};
  reshade::api::resource copy_destination = {0u};
  json copy_region = nullptr;
  json vendor_event = nullptr;

  [[nodiscard]] bool IsDraw() const {
    switch (draw_method) {
      case DrawMethods::DRAW:         return true;
      case DrawMethods::DRAW_INDEXED: return true;
      default:                        return false;
    }
  };

  [[nodiscard]] bool IsDispatch() const {
    return draw_method == DrawMethods::DISPATCH;
  };

  [[nodiscard]] bool HasUnknownSubmissionOrder() const {
    return submission_order == 0u;
  }

  [[nodiscard]] std::string DrawMethodString() const {
    switch (draw_method) {
      case DrawMethods::PRESENT:      return "Present";
      case DrawMethods::DRAW:         return "Draw";
      case DrawMethods::DRAW_INDEXED: return "DrawIndexed";
      case DrawMethods::DISPATCH:     return "Dispatch";
      case DrawMethods::COPY:         return "Copy";
      case DrawMethods::CLEAR_DEPTH_STENCIL: return "ClearDepthStencil";
      case DrawMethods::STREAMLINE_TAG: return "Streamline Resource Tags";
      default:                        return "Unknown";
    }
  }
};

struct SnapshotResourceUsage {
  int first_snapshot_index = -1;
  bool seen_srv = false;
  bool seen_uav = false;
  bool seen_rtv = false;
  bool seen_dsv = false;
  bool seen_copy = false;
};

struct SnapshotRow {
  enum class Kind : std::uint8_t {
    DRAW,
    CONSTANT_BUFFER,
    SHADER,
    SRV,
    SRV_RESOURCE,
    SRV_DIMENSIONS,
    UAV,
    UAV_RESOURCE,
    UAV_DIMENSIONS,
    RTV,
    RTV_RESOURCE,
    RTV_DIMENSIONS,
    RTV_BLEND,
    RTV_WRITE_MASK,
    COPY_SOURCE,
    COPY_DESTINATION,
  } kind = Kind::DRAW;

  std::uint8_t depth = 0;
  int parent_row_index = -1;
  int draw_index = -1;
  int id_seed = 0;
  bool is_tree = false;
  bool default_open = false;
  bool cached_open = false;
  uint32_t slot = 0;
  uint32_t space = 0;
  uint32_t rtv_index = 0;
  uint32_t shader_hash = 0;
  const DrawDetails* draw_details = nullptr;
  const reshade::api::buffer_range* buffer_range = nullptr;
  const PipelineBindDetails* pipeline_bind = nullptr;
  const ResourceViewDetails* resource_view_details = nullptr;
  reshade::api::resource resource = {0u};
};

std::atomic_uint64_t command_list_recording_sequence = 0u;

struct __declspec(uuid("2080a66c-873d-49ac-8b13-b895bb29ffa3")) CommandListData {
  // State
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> pixel_srv_binds;
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> pixel_uav_binds;
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> compute_srv_binds;
  std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails> compute_uav_binds;
  std::map<std::pair<uint32_t, uint32_t>, reshade::api::buffer_range> constants;
  std::map<uint32_t, ResourceViewDetails> render_targets;
  std::optional<reshade::api::blend_desc> blend_desc = std::nullopt;
  std::optional<reshade::api::rasterizer_desc> rasterizer_desc = std::nullopt;
  uint32_t draw_counter = 0u;
  const uint64_t recording_id = command_list_recording_sequence.fetch_add(1u, std::memory_order_relaxed) + 1u;

  // std::vector<PipelineBindDetails> pipeline_binds;
};

ResourceViewDetails GetResourceViewDetails(reshade::api::resource_view resource_view, reshade::api::device* device) {
  ResourceViewDetails details = {
      .resource_view = resource_view,
      // .resource_view_desc = device->get_resource_view_desc(resource_view),
      // .resource = device->get_resource_from_view(resource_view),
  };
  reshade::api::resource backing_resource = {0u};
  bool view_is_swap_chain = false;
  bool resource_view_destroyed = false;
  const auto found_resource_view_info = renodx::utils::resource::GetResourceViewInfo(resource_view, [&](const renodx::utils::resource::ResourceViewInfo& resource_view_info) {
    details.resource_view_desc = resource_view_info.desc;
    details.clone_view = resource_view_info.clone;
    details.clone_view_desc = resource_view_info.clone_desc;
    details.is_rtv_upgraded = resource_view_info.upgraded;
    details.is_rtv_cloned = resource_view_info.is_clone || resource_view_info.clone.handle != 0u;
    view_is_swap_chain = resource_view_info.is_swap_chain;
    backing_resource = resource_view_info.is_clone
                           ? resource_view_info.clone_resource
                           : resource_view_info.original_resource;
    resource_view_destroyed = resource_view_info.destroyed;
  });
  if (!found_resource_view_info) return details;
  auto device_api = device->get_api();

  if (!resource_view_destroyed) {
    auto resource_view_reflection = renodx::utils::trace::GetDebugName(device_api, resource_view);
    if (resource_view_reflection.has_value()) {
      details.resource_view_reflection = resource_view_reflection.value();
    }
  }

  bool resource_destroyed = false;
  const auto found_resource_info = renodx::utils::resource::GetResourceInfo(backing_resource, [&](const renodx::utils::resource::ResourceInfo& resource_info) {
    details.resource = resource_info.resource;
    details.resource_desc = resource_info.desc;
    details.clone_resource = resource_info.clone;
    details.clone_resource_desc = resource_info.clone_desc;
    details.is_res_upgraded = resource_info.upgraded;
    details.is_res_cloned = resource_info.is_clone || resource_info.clone_enabled;
    details.is_swapchain = resource_info.is_swap_chain || view_is_swap_chain;
    details.initial_upload = resource_info.initial_upload;
    details.latest_upload = resource_info.latest_upload;
    resource_destroyed = resource_info.destroyed;
  });
  if (!found_resource_info) {
    details.is_swapchain = false;
    details.is_res_upgraded = false;
    details.is_res_cloned = false;
  } else if (!resource_destroyed) {
    auto resource_reflection = renodx::utils::trace::GetDebugName(device_api, details.resource);
    if (resource_reflection.has_value()) {
      details.resource_reflection = resource_reflection.value();
    }
  }

  return details;
}

struct DepthPipelineState {
  std::optional<reshade::api::depth_stencil_desc> depth;
  std::vector<reshade::api::dynamic_state> dynamic_states;
};

struct __declspec(uuid("9c15cc99-c674-42c9-ab30-b2ef17def010")) DeviceData {
  reshade::api::device* device;
  std::unordered_map<uint32_t, ShaderDetails> shader_details;
  // std::vector<CommandListData> command_list_data;
  std::vector<DrawDetails> draw_details_list;
  uint32_t snapshot_generation = 0u;
  std::unordered_map<uint64_t, std::vector<size_t>> draw_detail_indexes_by_cmd_list;
  std::unordered_set<uint64_t> live_pipelines;
  std::unordered_map<uint64_t, std::unordered_map<reshade::api::format, reshade::api::resource_view>> preview_srvs;
  std::shared_mutex mutex;
  std::unordered_map<uint64_t, reshade::api::blend_desc> pipeline_blends;
  std::unordered_map<uint64_t, DepthPipelineState> depth_states_by_pipeline;

  reshade::api::effect_runtime* runtime = nullptr;
  std::deque<std::shared_ptr<devkit_resource_analysis::PendingRequest>> pending_resource_analysis_requests;
  std::deque<std::shared_ptr<PendingLiveShaderRequest>> pending_live_shader_requests;

  std::unordered_map<uint32_t, std::set<uint32_t>> shader_draw_indexes;
  std::unordered_map<uint64_t, SnapshotResourceUsage> resource_usage_by_handle;
  std::vector<SnapshotRow> snapshot_rows;
  uint32_t snapshot_row_layout_key = 0u;
  uint32_t snapshot_rows_generation = 0u;
  bool snapshot_rows_valid = false;
  std::unordered_map<reshade::api::swapchain*, reshade::api::swapchain_desc> swapchain_descs;
  std::unordered_map<reshade::api::swapchain*, HWND> swapchain_windows;
  reshade::api::swapchain* primary_swapchain = nullptr;
  std::optional<reshade::api::swapchain_desc> primary_swapchain_desc = std::nullopt;
  HWND primary_swapchain_hwnd = nullptr;
  bool primary_swapchain_is_flip = false;
  bool is_d3d9_ex = false;
  bool has_synced_addon_shaders = false;

  // Caller holds the device lock while appending a snapshot row.
  void AppendSnapshotRow(DrawDetails&& row) {
    const auto index = draw_details_list.size();
    row.record_sequence = index + 1u;
    if (SupportsSnapshotSubmissionOrder(device->get_api()) && row.cmd_list_handle != 0u) {
      draw_detail_indexes_by_cmd_list[row.cmd_list_handle].push_back(index);
    }
    draw_details_list.push_back(std::move(row));
    snapshot_rows_valid = false;
  }

  ShaderDetails* GetShaderDetails(uint32_t shader_hash) {
    // assert(shader_hash != 0u);
    if (auto pair = shader_details.find(shader_hash);
        pair != shader_details.end()) {
      return &pair->second;
    }

    auto [iterator, is_new] = shader_details.emplace(shader_hash, shader_hash);
    return &iterator->second;
  }
};

[[nodiscard]] std::vector<uint8_t> LoadShaderDataForShaderHash(reshade::api::device* device, uint32_t shader_hash) {
  reshade::api::pipeline pipeline = {0};

  renodx::utils::shader::GetShaderPipelineHandles(
      device, shader_hash, [&](const auto& pipeline_handles) {
        if (pipeline_handles.empty()) return;
        pipeline = {*pipeline_handles.begin()};
      });
  if (pipeline.handle == 0u) {
    throw std::runtime_error("Shader data not found.");
  }

  auto shader_data = renodx::utils::shader::GetShaderData(pipeline, shader_hash);
  if (!shader_data.has_value()) throw std::runtime_error("Invalid shader selection");
  return shader_data.value();
}

void EnsureShaderDataForShaderDetails(reshade::api::device* device, ShaderDetails* shader_details) {
  if (!shader_details->shader_data.empty()) return;

  shader_details->shader_data = LoadShaderDataForShaderHash(device, shader_details->shader_hash);
}

[[nodiscard]] ShaderTextResult BuildDisassemblyForShaderData(
    reshade::api::device* device,
    std::vector<uint8_t>& shader_data) {
  try {
    if (renodx::utils::device::IsDirectX(device)) {
      return renodx::utils::shader::compiler::directx::DisassembleShader(shader_data);
    }
    if (device->get_api() == reshade::api::device_api::opengl) {
      return std::string(shader_data.data(), shader_data.data() + shader_data.size());
    }
    if (device->get_api() == reshade::api::device_api::vulkan) {
      return renodx::utils::shader::compiler::vulkan::DisassembleSpirv(shader_data);
    }
    throw std::runtime_error("Unsupported device API.");
  } catch (const std::exception& e) {
    return e;
  }
}

struct ShaderTextSections {
  ShaderTextResult disassembly = std::nullopt;
  ShaderTextResult decompilation = std::nullopt;
};

void RunCmdDecompiler(const std::filesystem::path& cmd_decompiler_path,
                      const std::filesystem::path& input_path,
                      const std::filesystem::path& working_directory) {
  auto command_line = std::format(
      L"\"{}\" -D \"{}\"",
      cmd_decompiler_path.wstring(),
      input_path.wstring());

  STARTUPINFOW startup_info = {};
  startup_info.cb = sizeof(startup_info);
  PROCESS_INFORMATION process_info = {};

  if (CreateProcessW(
          cmd_decompiler_path.c_str(),
          command_line.data(),
          nullptr,
          nullptr,
          FALSE,
          CREATE_NO_WINDOW,
          nullptr,
          working_directory.c_str(),
          &startup_info,
          &process_info)
      == 0) {
    throw std::runtime_error(std::format("Failed to start cmd_Decompiler.exe: {}", GetLastError()));
  }

  const auto close_process_handles = [&process_info]() {
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);
  };

  if (WaitForSingleObject(process_info.hProcess, INFINITE) == WAIT_FAILED) {
    const auto error = GetLastError();
    close_process_handles();
    throw std::runtime_error(std::format("Failed to wait for cmd_Decompiler.exe: {}", error));
  }

  DWORD exit_code = 0;
  if (GetExitCodeProcess(process_info.hProcess, &exit_code) == 0) {
    const auto error = GetLastError();
    close_process_handles();
    throw std::runtime_error(std::format("Failed to read cmd_Decompiler.exe exit code: {}", error));
  }

  close_process_handles();

  if (exit_code != 0) {
    throw std::runtime_error(std::format("cmd_Decompiler.exe failed with exit code {}", exit_code));
  }
}

[[nodiscard]] std::string DecompileDxbcWithCmdDecompiler(std::vector<uint8_t>& shader_data) {
  const auto tools_path = renodx::utils::shader::compiler::directx::GetToolsPath();
  if (tools_path.empty()) {
    throw std::runtime_error("No DevKit tools directory is configured. Use devkit_set_tools_path first.");
  }

  const auto cmd_decompiler_path = tools_path / "cmd_Decompiler.exe";
  if (!renodx::utils::path::CheckExistsFile(cmd_decompiler_path)) {
    throw std::runtime_error(std::format("cmd_Decompiler.exe was not found in '{}'.", tools_path.string()));
  }

  auto output_directory = renodx::utils::path::GetOutputSubdirectory("decompile");
  std::filesystem::create_directories(output_directory);

  static std::atomic_uint32_t decompile_index = 0;
  auto input_path = output_directory / std::format(
                                        "shader_{}_{}.cso",
                                        GetCurrentProcessId(),
                                        decompile_index.fetch_add(1, std::memory_order_relaxed));
  renodx::utils::path::WriteBinaryFile(input_path, std::span(shader_data.data(), shader_data.size()));

  RunCmdDecompiler(cmd_decompiler_path, input_path, tools_path);

  auto replaced_extension_path = input_path;
  replaced_extension_path.replace_extension(".hlsl");
  auto appended_extension_path = input_path;
  appended_extension_path += ".hlsl";

  std::error_code ignored;
  for (const auto* candidate_path : {&replaced_extension_path, &appended_extension_path}) {
    if (!renodx::utils::path::CheckExistsFile(*candidate_path)) continue;
    auto output = renodx::utils::path::ReadTextFile(*candidate_path);
    std::filesystem::remove(input_path, ignored);
    std::filesystem::remove(*candidate_path, ignored);
    return output;
  }

  std::filesystem::remove(input_path, ignored);
  throw std::runtime_error("cmd_Decompiler.exe finished without producing an HLSL file.");
}

[[nodiscard]] ShaderTextSections BuildDecompilationForShaderData(
    reshade::api::device* device,
    std::vector<uint8_t>& shader_data) {
  ShaderTextSections sections = {};

  try {
    if (renodx::utils::device::IsDirectX(device)) {
      auto disassembly_string = renodx::utils::shader::compiler::directx::DisassembleShader(shader_data);
      sections.disassembly = disassembly_string;
      if (renodx::utils::shader::compiler::directx::DecodeShaderVersion(shader_data).GetMajor() < 6) {
        sections.decompilation = DecompileDxbcWithCmdDecompiler(shader_data);
      } else {
        sections.decompilation = renodx::utils::shader::decompiler::dxc::Decompiler().Decompile(
            disassembly_string,
            {
                .flatten = true,
            });
      }
      return sections;
    }
    if (device->get_api() == reshade::api::device_api::opengl) {
      auto source = std::string(shader_data.data(), shader_data.data() + shader_data.size());
      sections.disassembly = source;
      sections.decompilation = source;
      return sections;
    }
    if (device->get_api() == reshade::api::device_api::vulkan) {
      sections.disassembly = renodx::utils::shader::compiler::vulkan::DisassembleSpirv(shader_data);
      sections.decompilation = renodx::utils::shader::compiler::vulkan::DecompileSpirvToGlsl(shader_data);
      return sections;
    }
    throw std::runtime_error("Unsupported device API.");
  } catch (const std::exception& e) {
    sections.disassembly = e;
    sections.decompilation = e;
    return sections;
  }
}

bool ComputeDisassemblyForShaderDetails(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  (void)data;
  if (std::holds_alternative<std::nullopt_t>(shader_details->disassembly)) {
    try {
      // Never disassembled
      EnsureShaderDataForShaderDetails(device, shader_details);
      shader_details->disassembly = BuildDisassemblyForShaderData(device, shader_details->shader_data);
    } catch (const std::exception& e) {
      shader_details->disassembly = e;
    }
  }

  return std::holds_alternative<std::string>(shader_details->disassembly);
}

bool ComputeDecompilationForShaderDetails(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  (void)data;
  if (std::holds_alternative<std::nullopt_t>(shader_details->decompilation)) {
    try {
      EnsureShaderDataForShaderDetails(device, shader_details);

      auto sections = BuildDecompilationForShaderData(device, shader_details->shader_data);
      if (std::holds_alternative<std::nullopt_t>(shader_details->disassembly)) {
        shader_details->disassembly = sections.disassembly;
      }
      shader_details->decompilation = sections.decompilation;
    } catch (const std::exception& e) {
      if (std::holds_alternative<std::nullopt_t>(shader_details->disassembly)) {
        shader_details->disassembly = e;
      }
      shader_details->decompilation = e;
    }
  }

  return std::holds_alternative<std::string>(shader_details->decompilation);
}

std::optional<std::vector<ResourceBind>> GetResourceBindsForShaderDetails(
    reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  if (shader_details->resource_binds.has_value()) {
    return shader_details->resource_binds;
  }

  bool ok = ComputeDisassemblyForShaderDetails(device, data, shader_details);
  if (!ok) {
    return shader_details->resource_binds;
  }

  if (device->get_api() == reshade::api::device_api::vulkan) {
    struct SpirvVariable {
      std::string type_id;
      std::string storage_class;
      std::optional<uint32_t> set = std::nullopt;
      std::optional<uint32_t> binding = std::nullopt;
    };

    auto disassembly = std::get<std::string>(shader_details->disassembly);
    auto source_lines = StringViewSplitAll(disassembly, '\n');
    shader_details->resource_binds = std::vector<ResourceBind>();
    std::map<std::string, std::string> pointer_pointee_ids;
    std::map<std::string, std::string> sampled_image_type_ids;
    std::map<std::string, uint32_t> image_sampled_operands;
    std::map<std::string, std::string> type_block_decorations;
    std::map<std::string, SpirvVariable> variables;
    std::map<std::string, uint32_t> descriptor_sets;
    std::map<std::string, uint32_t> descriptor_bindings;

    auto next_token = [](std::string_view& text) -> std::string_view {
      text = StringViewTrimStart(text);
      if (text.empty()) return {};

      const auto token_end = text.find_first_of("\t\n\v\f\r ");
      if (token_end == std::string_view::npos) {
        auto token = text;
        text = {};
        return token;
      }

      auto token = text.substr(0, token_end);
      text.remove_prefix(token_end + 1u);
      return token;
    };

    for (auto line : source_lines) {
      if (const auto comment_pos = line.find(';'); comment_pos != std::string_view::npos) {
        line = line.substr(0, comment_pos);
      }

      auto rest = line;
      auto first_token = next_token(rest);
      if (first_token.empty()) continue;

      if (first_token == "OpDecorate") {
        auto id = next_token(rest);
        auto decoration = next_token(rest);
        auto value_token = next_token(rest);
        if (id.empty() || decoration.empty()) continue;

        if (decoration == "DescriptorSet") {
          uint32_t value = 0u;
          FromStringView(value_token, value);
          descriptor_sets[std::string(id)] = value;
          continue;
        }
        if (decoration == "Binding") {
          uint32_t value = 0u;
          FromStringView(value_token, value);
          descriptor_bindings[std::string(id)] = value;
          continue;
        }
        if (decoration == "Block" || decoration == "BufferBlock") {
          type_block_decorations[std::string(id)] = std::string(decoration);
          continue;
        }
        continue;
      }

      auto equals_token = next_token(rest);
      if (equals_token != "=") continue;

      auto opcode = next_token(rest);
      if (opcode == "OpVariable") {
        auto type_id = next_token(rest);
        auto storage_class = next_token(rest);
        if (type_id.empty() || storage_class.empty()) continue;

        variables[std::string(first_token)] = SpirvVariable{
            .type_id = std::string(type_id),
            .storage_class = std::string(storage_class),
        };
        continue;
      }
      if (opcode == "OpTypePointer") {
        next_token(rest);  // storage class
        auto pointee_id = next_token(rest);
        if (pointee_id.empty()) continue;

        pointer_pointee_ids[std::string(first_token)] = std::string(pointee_id);
        continue;
      }
      if (opcode == "OpTypeSampledImage") {
        auto image_type_id = next_token(rest);
        if (image_type_id.empty()) continue;

        sampled_image_type_ids[std::string(first_token)] = std::string(image_type_id);
        continue;
      }
      if (opcode == "OpTypeImage") {
        next_token(rest);  // sampled type
        next_token(rest);  // dim
        next_token(rest);  // depth
        next_token(rest);  // arrayed
        next_token(rest);  // ms
        auto sampled = next_token(rest);
        if (sampled.empty()) continue;

        uint32_t value = 0u;
        FromStringView(sampled, value);
        image_sampled_operands[std::string(first_token)] = value;
      }
    }

    for (auto& [id, variable] : variables) {
      if (auto pair = descriptor_sets.find(id); pair != descriptor_sets.end()) {
        variable.set = pair->second;
      }
      if (auto pair = descriptor_bindings.find(id); pair != descriptor_bindings.end()) {
        variable.binding = pair->second;
      }
      if (!variable.set.has_value() || !variable.binding.has_value()) continue;

      ResourceBind resource_bind = {};
      resource_bind.slot = variable.binding.value();
      resource_bind.space = variable.set.value();

      if (variable.storage_class == "StorageBuffer") {
        resource_bind.type = ResourceBind::BindType::UAV;
      } else if (variable.storage_class == "Uniform") {
        auto pointee_id = variable.type_id;
        if (auto pair = pointer_pointee_ids.find(pointee_id); pair != pointer_pointee_ids.end()) {
          pointee_id = pair->second;
        }
        const auto block_decoration_pair = type_block_decorations.find(pointee_id);
        resource_bind.type = (block_decoration_pair != type_block_decorations.end() && block_decoration_pair->second == "BufferBlock")
                                 ? ResourceBind::BindType::UAV
                                 : ResourceBind::BindType::CBV;
      } else if (variable.storage_class == "UniformConstant") {
        auto pointee_id = variable.type_id;
        if (auto pair = pointer_pointee_ids.find(pointee_id); pair != pointer_pointee_ids.end()) {
          pointee_id = pair->second;
        }
        if (auto pair = sampled_image_type_ids.find(pointee_id); pair != sampled_image_type_ids.end()) {
          pointee_id = pair->second;
        }
        const auto sampled_pair = image_sampled_operands.find(pointee_id);
        resource_bind.type = (sampled_pair != image_sampled_operands.end() && sampled_pair->second == 2u)
                                 ? ResourceBind::BindType::UAV
                                 : ResourceBind::BindType::SRV;
      } else {
        continue;
      }

      shader_details->resource_binds->push_back(resource_bind);
    }

    return shader_details->resource_binds;
  }

  // Read texture declarations from SM5 disassembly
  if (shader_details->program_version.has_value()) {
    shader_details->resource_binds = std::vector<ResourceBind>();

    if (shader_details->program_version->GetMajor() <= 3) {
      auto disassembly = std::get<std::string>(shader_details->disassembly);
      auto source_lines = StringViewSplitAll(disassembly, '\n');

      for (auto line : source_lines) {
        static const auto REGEX = std::regex(R"(^.*texldl?\s+[^,]+,\s*[^,]+,\s*s(\d+)$)");
        auto [slot] = StringViewMatch<1>(line, REGEX);
        if (slot.empty()) continue;
        ResourceBind resource_bind = {};
        FromStringView(slot, resource_bind.slot);
        shader_details->resource_binds->push_back(resource_bind);
      }
    } else if (shader_details->program_version->GetMajor() <= 5) {
      auto disassembly = std::get<std::string>(shader_details->disassembly);
      auto source_lines = StringViewSplitAll(disassembly, '\n');

      for (auto line : source_lines) {
        static const auto REGEX = std::regex(R"(^.*dcl_(?:resource_\S+|uav_\S+|constantbuffer) (?:\([^)]+\) )?(T|t|U|u|cb|CB)(\d+)(?:\.x?y?z?w?)?(?:\[[^[]+\])?(?:, \d+)?(?:, space=(\d+))?.*$)");
        auto [type, slot, space] = StringViewMatch<3>(line, REGEX);
        if (type.empty()) continue;
        assert(!slot.empty());
        ResourceBind resource_bind = {};
        if (type == "T" || type == "t") {
          resource_bind.type = ResourceBind::BindType::SRV;
        } else if (type == "U" || type == "u") {
          resource_bind.type = ResourceBind::BindType::UAV;
        } else if (type == "cb" || type == "CB") {
          resource_bind.type = ResourceBind::BindType::CBV;
        } else {
          assert(false);
          continue;
        }
        FromStringView(slot, resource_bind.slot);
        if (!space.empty()) {
          FromStringView(space, resource_bind.space);
        }
        shader_details->resource_binds->push_back(resource_bind);
      }
    } else {
      auto disassembly = std::get<std::string>(shader_details->disassembly);
      auto source_lines = StringViewSplitAll(disassembly, '\n');
      shader_details->resource_binds = std::vector<ResourceBind>();
      std::map<std::string_view, std::vector<std::string_view>> metadata_map;

      for (auto line : source_lines) {
        if (!line.starts_with("!")) continue;
        static auto regex = std::regex{R"(^(\S+) = !\{(.*)\}$)"};
        static auto values_regex = std::regex(R"(\s*([^,"]+(("[^"]*")[^,]*|)),?)");

        auto [variable_name, values_packed] = StringViewMatch<2>(line, regex);
        auto values = StringViewSplitAll(values_packed, values_regex, 1);
        auto len = values.size();
        for (int i = 0; i < len; ++i) {
          values[i] = StringViewTrim(values[i]);
        }
        metadata_map[variable_name] = values;
      }

      auto resource_list_metadata = metadata_map["!dx.resources"];

      if (!resource_list_metadata.empty()) {
        auto resource_list_reference = resource_list_metadata[0];
        auto resource_list_key = resource_list_reference;
        auto resource_list = metadata_map[resource_list_key];

        auto srv_list_key = resource_list[0];
        auto uav_list_key = resource_list[1];
        auto cbv_list_key = resource_list[2];
        // auto sampler_list_key = resource_list[3];

        if (srv_list_key != "null") {
          auto srv_list = metadata_map[srv_list_key];
          for (const auto srv_key : srv_list) {
            auto metadata = metadata_map[srv_key];
            ResourceBind resource_bind = {
                .type = ResourceBind::BindType::SRV,
            };

            FromStringView(
                renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[3])[1],
                resource_bind.space);
            FromStringView(
                renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[4])[1],
                resource_bind.slot);
            shader_details->resource_binds->push_back(resource_bind);
          }
        }

        if (uav_list_key != "null") {
          auto uav_list = metadata_map[uav_list_key];
          for (const auto uav_key : uav_list) {
            auto metadata = metadata_map[uav_key];
            ResourceBind resource_bind = {
                .type = ResourceBind::BindType::UAV,
            };

            FromStringView(renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[3])[1], resource_bind.space);
            FromStringView(renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[4])[1], resource_bind.slot);
            shader_details->resource_binds->push_back(resource_bind);
          }
        }

        if (cbv_list_key != "null") {
          auto cbv_list = metadata_map[cbv_list_key];
          for (const auto cbv_key : cbv_list) {
            auto metadata = metadata_map[cbv_key];
            ResourceBind resource_bind = {
                .type = ResourceBind::BindType::CBV,
            };

            FromStringView(renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[3])[1], resource_bind.space);
            FromStringView(renodx::utils::shader::decompiler::dxc::Metadata::ParseKeyValue(metadata[4])[1], resource_bind.slot);
            shader_details->resource_binds->push_back(resource_bind);
          }
        }
      }
    }
  }
  return shader_details->resource_binds;
}

std::string GetEntryPointForShaderDetails(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  if (!shader_details->entrypoint.empty()) {
    return shader_details->entrypoint;
  }

  bool ok = ComputeDisassemblyForShaderDetails(device, data, shader_details);
  if (!ok) {
    return shader_details->entrypoint;
  }

  if (device->get_api() == reshade::api::device_api::vulkan) {
    auto disassembly = std::get<std::string>(shader_details->disassembly);
    auto source_lines = StringViewSplitAll(disassembly, '\n');

    for (auto line : source_lines) {
      line = StringViewTrimStart(line);
      if (!line.starts_with("OpEntryPoint")) continue;

      const auto name_start = line.find('"');
      if (name_start != std::string_view::npos) {
        const auto name_end = line.find('"', name_start + 1u);
        if (name_end == std::string_view::npos) break;
        shader_details->entrypoint = line.substr(name_start + 1u, name_end - name_start - 1u);
        return shader_details->entrypoint;
      }
    }

    shader_details->entrypoint = "main";
    return shader_details->entrypoint;
  }

  if (shader_details->program_version.has_value()) {
    if (shader_details->program_version->GetMajor() <= 5) return "main";

    auto disassembly = std::get<std::string>(shader_details->disassembly);
    auto source_lines = StringViewSplitAll(disassembly, '\n');
    std::map<std::string_view, std::vector<std::string_view>> metadata_map;

    for (auto line : source_lines) {
      if (!line.starts_with("!")) continue;
      static auto regex = std::regex{R"(^(\S+) = !\{(.*)\}$)"};
      static auto values_regex = std::regex(R"(\s*([^,"]+(("[^"]*")[^,]*|)),?)");

      auto [variable_name, values_packed] = StringViewMatch<2>(line, regex);
      auto values = StringViewSplitAll(values_packed, values_regex, 1);
      auto len = values.size();
      for (int i = 0; i < len; ++i) {
        values[i] = StringViewTrim(values[i]);
      }
      metadata_map[variable_name] = values;
    }

    if (auto pair = metadata_map.find("!dx.entryPoints");
        pair != metadata_map.end() && !pair->second.empty()) {
      auto entry_points_reference = pair->second.at(0);
      auto entry_points_key = entry_points_reference;
      auto entry_points = metadata_map[entry_points_key];

      auto name = entry_points[1];
      static auto regex = std::regex{R"(^!\"?([^"]*)\"?$)"};
      auto [parsed_name] = StringViewMatch<1>(name, regex);
      if (!parsed_name.empty()) {
        shader_details->entrypoint = parsed_name;
      } else {
        shader_details->entrypoint = "main";
      }
    }
  }
  return shader_details->entrypoint;
}

// Settings
std::atomic_bool is_tracing_pipelines = false;

const uint32_t SETTING_NAV_RAIL_SIZE = 48;
const std::vector<std::pair<const char*, const char*>> SETTING_NAV_TITLES = {
    {"Snapshot", renodx::utils::icons::View(renodx::utils::icons::SEARCH)},
    {"Shaders", renodx::utils::icons::View(renodx::utils::icons::FLOPPY)},
    {"Resources", renodx::utils::icons::View(renodx::utils::icons::FILE_IMAGE)},
    {"Defines", renodx::utils::icons::View(renodx::utils::icons::PLUS)},
    {"Settings", renodx::utils::icons::View(renodx::utils::icons::COG)},
    {"Info", renodx::utils::icons::View(renodx::utils::icons::INFO_CIRCLE)},
};

bool setting_auto_dump = false;
bool setting_live_reload = false;
uint32_t setting_nav_item = 0;
uint32_t setting_device_proxy_output_mode = 2;

enum class DeviceProxyMode : std::uint8_t {
  NONE = 0u,
  CURRENT_WINDOW = 1u,
};

DeviceProxyMode setting_device_proxy_mode = DeviceProxyMode::NONE;
bool setting_device_proxy_force_dx9_ex = false;
bool setting_device_proxy_force_disable_flip = false;
bool setting_device_proxy_use_custom_shaders = false;
std::vector<std::uint8_t> setting_device_proxy_vertex_shader_blob = {};
std::vector<std::uint8_t> setting_device_proxy_pixel_shader_blob = {};
std::string setting_device_proxy_compile_error = {};
bool g_device_proxy_dx9ex_bootstrap_pending = false;
bool g_device_proxy_disable_flip_bootstrap_pending = false;

[[nodiscard]] bool IsDevkitDeviceProxyModeEnabled() {
  return setting_device_proxy_mode != DeviceProxyMode::NONE;
}

[[nodiscard]] bool IsSharedDeviceProxyActive() {
  return renodx::utils::device_proxy::shared.data != nullptr
         && renodx::utils::device_proxy::IsProxyRuntimeAccessible();
}

// Tracks pending scroll-to-shader navigation in the snapshot pane.
struct SnapshotNavigation {
  int target_draw_index = -1;
  uint32_t target_shader_hash = 0;  // 0 = draw-level nav
  uint32_t source_snapshot_rows_generation = 0u;
  int source_model_row = -1;        // snapshot_rows index of the row that was clicked
  float source_scroll_y = 0.f;      // GetScrollY() at click time

  void Clear() {
    target_draw_index = -1;
    target_shader_hash = 0;
    source_snapshot_rows_generation = 0u;
    source_model_row = -1;
    source_scroll_y = 0.f;
  }

  [[nodiscard]] bool IsPending() const { return target_draw_index >= 0; }
  [[nodiscard]] bool HasShaderTarget() const { return target_shader_hash != 0; }

  void ScrollToRow(int target_model_row, float row_height, uint32_t snapshot_rows_generation) {
    if (source_model_row >= 0
        && target_model_row >= 0
        && source_snapshot_rows_generation == snapshot_rows_generation) {
      int row_delta = target_model_row - source_model_row;
      ImGui::SetScrollY(source_scroll_y + (static_cast<float>(row_delta) * row_height));
    } else {
      ImGui::SetScrollHereY(0.5f);
    }

    Clear();
  }
} snapshot_nav;

struct SettingSelection {
  uint32_t shader_hash = 0;
  uint64_t resource_handle = 0;
  uint64_t resource_view_handle = 0;
  uint64_t constant_buffer_handle = 0;
  int shader_view = 0;
  int resource_view = 0;
  int constant_view = 0;

  bool is_pinned = false;
  bool is_current = false;
  bool is_alive = true;

  [[nodiscard]] auto GetTreeNodeFlags() const {
    return is_current ? ImGuiTreeNodeFlags_Selected : 0;
  }

  [[nodiscard]] auto GetTabItemFlags() const {
    return is_current ? ImGuiTabItemFlags_SetSelected : 0;
  }
};

std::vector<SettingSelection> setting_open_tabs;

constexpr const char* DEVICE_PROXY_VERTEX_SHADER_FILENAME = "__devkit_device_proxy_vertex.hlsl";
constexpr const char* DEVICE_PROXY_PIXEL_SHADER_FILENAME = "__devkit_device_proxy_pixel.hlsl";

struct BootTextureReplacement {
  std::filesystem::path path = {};
  std::uint32_t width = 0u;
  std::uint32_t height = 0u;
  std::vector<std::uint8_t> rgba_pixels;
};

std::shared_mutex boot_texture_cache_mutex;
std::unordered_map<std::string, BootTextureReplacement> boot_texture_cache;

inline constexpr std::string_view SUPPORTED_PNG_FORMAT_NAMES[] = {
    "r8g8b8a8_typeless",
    "r8g8b8a8_unorm",
    "r8g8b8a8_unorm_srgb",
    "r8g8b8x8_unorm",
    "r8g8b8x8_unorm_srgb",
    "b8g8r8a8_typeless",
    "b8g8r8a8_unorm",
    "b8g8r8a8_unorm_srgb",
    "b8g8r8x8_typeless",
    "b8g8r8x8_unorm",
    "b8g8r8x8_unorm_srgb",
};

[[nodiscard]] bool IsDevkitLiveLeaf(const std::filesystem::path& path) {
  if (!path.has_filename()) return false;
  const auto filename = path.filename().string();
  return _stricmp(filename.c_str(), "live") == 0;
}

std::filesystem::path GetEffectiveDevkitRootDirectory(const std::string& live_path) {
  if (live_path.empty()) {
    return renodx::utils::path::GetOutputPath().lexically_normal();
  }

  auto configured = std::filesystem::path(live_path).lexically_normal();
  if (configured.empty()) {
    return renodx::utils::path::GetOutputPath().lexically_normal();
  }

  if (IsDevkitLiveLeaf(configured) && configured.has_parent_path()) {
    return configured.parent_path().lexically_normal();
  }

  return configured;
}

std::filesystem::path GetEffectiveLiveDirectory(const std::string& live_path) {
  if (live_path.empty()) {
    return renodx::utils::path::GetLiveOutputPath().lexically_normal();
  }

  return std::filesystem::path(live_path).lexically_normal();
}

std::filesystem::path GetEffectiveBootDirectory(const std::string& live_path) {
  auto directory = GetEffectiveDevkitRootDirectory(live_path);
  directory /= "boot";
  return directory.lexically_normal();
}

void EnsureDevkitOutputDirectories(const std::string& live_path) {
  std::error_code error = {};
  std::filesystem::create_directories(GetEffectiveDevkitRootDirectory(live_path), error);
  error.clear();
  std::filesystem::create_directories(GetEffectiveLiveDirectory(live_path), error);
  error.clear();
  std::filesystem::create_directories(GetEffectiveBootDirectory(live_path), error);
  error.clear();
  std::filesystem::create_directories(renodx::utils::path::GetDumpOutputPath(), error);
}

[[nodiscard]] std::string FormatTextureReplaceCrc32(std::uint32_t crc32) {
  return std::format("0x{:08X}", crc32);
}

[[nodiscard]] const char* FormatUploadSignatureLabel(renodx::utils::resource::ResourceUploadSource source) {
  switch (source) {
    case renodx::utils::resource::ResourceUploadSource::INITIAL_DATA:
      return "Init";
    case renodx::utils::resource::ResourceUploadSource::UPDATE_TEXTURE_REGION:
      return "Last";
    case renodx::utils::resource::ResourceUploadSource::UNKNOWN:
    default:
      return "Upload";
  }
}

[[nodiscard]] std::string FormatUploadSignatureSummary(const renodx::utils::resource::ResourceUploadSignature& signature) {
  return std::format("{} {}", FormatUploadSignatureLabel(signature.source), FormatTextureReplaceCrc32(signature.crc32));
}

void RenderUploadSignatureTooltip(
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& initial_upload,
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& latest_upload) {
  ImGui::BeginTooltip();

  auto draw_signature = [](const char* header, const renodx::utils::resource::ResourceUploadSignature& signature) {
    ImGui::SeparatorText(header);
    ImGui::Text("CRC32: %s", FormatTextureReplaceCrc32(signature.crc32).c_str());
    ImGui::Text("Source: %s", renodx::utils::resource::ResourceUploadSourceName(signature.source));
    ImGui::Text("Subresource: %u", signature.subresource);
    ImGui::Text("Size: %ux%u", signature.width, signature.height);
    ImGui::Text("Row Pitch: %u", signature.row_pitch);
    ImGui::Text("Slice Pitch: %u", signature.slice_pitch);
    ImGui::Text("Bytes: %llu", static_cast<unsigned long long>(signature.source_size));
    ImGui::Text("Full Update: %s", signature.full_update ? "true" : "false");
  };

  if (initial_upload.has_value()) {
    draw_signature("Initial Upload", initial_upload.value());
  }
  if (latest_upload.has_value()) {
    const bool duplicate_of_initial =
        initial_upload.has_value()
        && latest_upload->source == initial_upload->source
        && latest_upload->subresource == initial_upload->subresource
        && latest_upload->crc32 == initial_upload->crc32
        && latest_upload->width == initial_upload->width
        && latest_upload->height == initial_upload->height
        && latest_upload->row_pitch == initial_upload->row_pitch
        && latest_upload->slice_pitch == initial_upload->slice_pitch
        && latest_upload->source_size == initial_upload->source_size
        && latest_upload->full_update == initial_upload->full_update;
    if (!duplicate_of_initial) {
      draw_signature("Latest Upload", latest_upload.value());
    }
  }

  ImGui::EndTooltip();
}

void RenderUploadSignatureCell(
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& initial_upload,
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& latest_upload) {
  if (!initial_upload.has_value() && !latest_upload.has_value()) {
    ImGui::TextDisabled("-");
    return;
  }

  ImGui::BeginGroup();
  if (initial_upload.has_value()) {
    ImGui::TextUnformatted(FormatUploadSignatureSummary(initial_upload.value()).c_str());
  }
  if (latest_upload.has_value()) {
    const bool duplicate_of_initial =
        initial_upload.has_value()
        && latest_upload->source == initial_upload->source
        && latest_upload->subresource == initial_upload->subresource
        && latest_upload->crc32 == initial_upload->crc32
        && latest_upload->width == initial_upload->width
        && latest_upload->height == initial_upload->height
        && latest_upload->row_pitch == initial_upload->row_pitch
        && latest_upload->slice_pitch == initial_upload->slice_pitch
        && latest_upload->source_size == initial_upload->source_size
        && latest_upload->full_update == initial_upload->full_update;
    if (!duplicate_of_initial) {
      ImGui::TextUnformatted(FormatUploadSignatureSummary(latest_upload.value()).c_str());
    }
  }
  ImGui::EndGroup();

  if (ImGui::IsItemHovered()) {
    RenderUploadSignatureTooltip(initial_upload, latest_upload);
  }
}

void RenderResourceUploadSignatureSection(const renodx::utils::resource::ResourceInfo* info) {
  if (info == nullptr) return;
  if (!info->initial_upload.has_value() && !info->latest_upload.has_value()) return;

  ImGui::SeparatorText("Upload CRC32");
  RenderUploadSignatureCell(info->initial_upload, info->latest_upload);
}

[[nodiscard]] std::string ToLowerAscii(std::string value) {
  std::transform(
      value.begin(),
      value.end(),
      value.begin(),
      [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
  return value;
}

[[nodiscard]] std::string BuildTextureReplacementSuffixKey(
    std::string_view format_name,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t crc32) {
  return ToLowerAscii(std::format(
      "_{}_{}x{}_{}.png",
      format_name,
      width,
      height,
      FormatTextureReplaceCrc32(crc32)));
}

[[nodiscard]] std::string BuildTextureReplacementFileName(
    std::string_view format_name,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t crc32) {
  return std::format(
      "texture{}",
      BuildTextureReplacementSuffixKey(format_name, width, height, crc32));
}

[[nodiscard]] std::filesystem::path BuildTextureReplacementPath(
    const std::filesystem::path& directory,
    std::string_view format_name,
    std::uint32_t width,
    std::uint32_t height,
    std::uint32_t crc32) {
  auto path = directory;
  path /= BuildTextureReplacementFileName(format_name, width, height, crc32);
  return path.lexically_normal();
}

[[nodiscard]] bool CanUsePngTextureReplacement(
    reshade::api::format format,
    std::uint32_t depth_or_layers) {
  return depth_or_layers == 1u
         && renodx::utils::resource::replace::IsSupportedPngFormat(format);
}

[[nodiscard]] const char* GetDefaultBootTextureReplacementBlockedReason(const reshade::api::resource_desc& desc) {
  if (desc.type != reshade::api::resource_type::texture_2d) {
    return "Only 2D textures are observed for boot/create replacement.";
  }
  if (desc.texture.width == 0u || desc.texture.height == 0u) {
    return "Texture dimensions are empty.";
  }
  if (!renodx::utils::resource::replace::IsSupportedPngFormat(desc.texture.format)) {
    return "Only RGBA8/BGRA8 PNG replacement formats are supported.";
  }
  if (desc.texture.depth_or_layers != 1u) {
    return "Only single-layer textures can be replaced from boot PNG files.";
  }
  if (desc.texture.samples != 1u) {
    return "Multisampled textures do not match the default boot/create rule.";
  }
  if (renodx::utils::bitwise::HasFlag(desc.flags, reshade::api::resource_flags::dynamic)) {
    return "Dynamic textures do not match the default boot/create rule.";
  }
  if (!renodx::utils::bitwise::HasFlag(desc.usage, reshade::api::resource_usage::shader_resource)) {
    return "The default boot/create rule requires shader-resource usage.";
  }
  if (renodx::utils::bitwise::HasFlag(desc.usage, reshade::api::resource_usage::render_target)) {
    return "The default boot/create rule skips render-target textures.";
  }
  if (renodx::utils::bitwise::HasFlag(desc.usage, reshade::api::resource_usage::depth_stencil)) {
    return "The default boot/create rule skips depth-stencil textures.";
  }
  return nullptr;
}

[[nodiscard]] bool CanUseBootTextureReplacementPath(
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& initial_upload) {
  return initial_upload.has_value()
         && CanUsePngTextureReplacement(initial_upload->format, initial_upload->depth_or_layers);
}

[[nodiscard]] std::filesystem::path BuildBootTextureReplacementPath(
    const renodx::utils::resource::ResourceUploadSignature& initial_upload) {
  return BuildTextureReplacementPath(
      GetEffectiveBootDirectory(renodx::utils::shader::compiler::watcher::GetLivePath()),
      StreamToString(initial_upload.format),
      initial_upload.width,
      initial_upload.height,
      initial_upload.crc32);
}

void RenderTextureReplaceabilityTooltip(
    const reshade::api::resource_desc& desc,
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& initial_upload) {
  ImGui::BeginTooltip();
  if (!initial_upload.has_value()) {
    ImGui::TextUnformatted("No create_resource initial_data was captured.");
    ImGui::TextWrapped("Boot/create replacement is unlikely for this texture unless it is recreated with initial_data later.");
    ImGui::EndTooltip();
    return;
  }

  const auto& upload = initial_upload.value();
  const auto* blocked_reason = GetDefaultBootTextureReplacementBlockedReason(desc);
  ImGui::TextUnformatted("create_resource initial_data was captured.");
  ImGui::Text("CRC32: %s", FormatTextureReplaceCrc32(upload.crc32).c_str());
  ImGui::Text("Size: %ux%u", upload.width, upload.height);
  ImGui::Text("Format: %s", StreamToString(upload.format).c_str());

  if (blocked_reason == nullptr) {
    ImGui::TextColored(ImVec4(0.35f, 1.f, 0.35f, 1.f), "Default boot PNG candidate.");
  } else {
    ImGui::TextColored(ImVec4(1.f, 0.75f, 0.25f, 1.f), "Has initial_data, but not a default boot PNG candidate.");
    ImGui::TextWrapped("Reason: %s", blocked_reason);
    ImGui::TextWrapped("Custom texture replacement rules may still opt into matching this resource if the provider can supply compatible data.");
  }

  if (CanUseBootTextureReplacementPath(initial_upload)) {
    const auto boot_path = BuildBootTextureReplacementPath(upload);
    ImGui::SeparatorText("Boot PNG");
    ImGui::TextUnformatted(boot_path.filename().string().c_str());
    ImGui::TextWrapped("%s", boot_path.string().c_str());
  }

  ImGui::Separator();
  ImGui::TextWrapped("Boot replacement uses files under boot/ and applies during create_resource, not live hotswap.");
  ImGui::EndTooltip();
}

void RenderTextureReplaceabilityCell(
    const reshade::api::resource_desc& desc,
    const std::optional<renodx::utils::resource::ResourceUploadSignature>& initial_upload) {
  if (!initial_upload.has_value()) {
    ImGui::TextDisabled("-");
    if (ImGui::IsItemHovered()) {
      RenderTextureReplaceabilityTooltip(desc, initial_upload);
    }
    return;
  }

  const auto* blocked_reason = GetDefaultBootTextureReplacementBlockedReason(desc);
  if (blocked_reason == nullptr) {
    ImGui::TextColored(ImVec4(0.35f, 1.f, 0.35f, 1.f), "Boot");
  } else {
    ImGui::TextColored(ImVec4(1.f, 0.75f, 0.25f, 1.f), "Init");
  }
  if (ImGui::IsItemHovered()) {
    RenderTextureReplaceabilityTooltip(desc, initial_upload);
  }
}

[[nodiscard]] bool TryParseUnsigned(std::string_view text, std::uint32_t& value) {
  if (text.empty()) return false;
  value = 0u;
  const auto* begin = text.data();
  const auto* end = text.data() + text.size();
  auto result = std::from_chars(begin, end, value, 10);
  return result.ec == std::errc() && result.ptr == end;
}

[[nodiscard]] bool TryParseCrc32(std::string_view text, std::uint32_t& value) {
  if (text.size() != 10u) return false;
  if (text[0] != '0' || (text[1] != 'x' && text[1] != 'X')) return false;
  value = 0u;
  const auto* begin = text.data() + 2;
  const auto* end = text.data() + text.size();
  auto result = std::from_chars(begin, end, value, 16);
  return result.ec == std::errc() && result.ptr == end;
}

[[nodiscard]] bool TryParseBootTextureEntryKey(
    const std::filesystem::path& path,
    std::string& key,
    std::uint32_t& width,
    std::uint32_t& height) {
  const auto extension = path.extension().string();
  if (_stricmp(extension.c_str(), ".png") != 0) return false;

  const auto stem = path.stem().string();
  const auto crc_separator = stem.rfind('_');
  if (crc_separator == std::string::npos) return false;
  const auto dims_separator = stem.rfind('_', crc_separator - 1u);
  if (dims_separator == std::string::npos) return false;

  const auto crc_token = std::string_view(stem).substr(crc_separator + 1u);
  std::uint32_t crc32 = 0u;
  if (!TryParseCrc32(crc_token, crc32)) return false;

  const auto dims_token = std::string_view(stem).substr(
      dims_separator + 1u,
      crc_separator - dims_separator - 1u);
  const auto dims_x = dims_token.find('x');
  if (dims_x == std::string_view::npos) return false;
  if (!TryParseUnsigned(dims_token.substr(0u, dims_x), width)) return false;
  if (!TryParseUnsigned(dims_token.substr(dims_x + 1u), height)) return false;

  const auto prefix_and_format = std::string_view(stem).substr(0u, dims_separator);
  for (auto format_name : SUPPORTED_PNG_FORMAT_NAMES) {
    const auto expected_suffix = std::format("_{}", format_name);
    if (prefix_and_format.size() < expected_suffix.size()) continue;
    const auto candidate = prefix_and_format.substr(prefix_and_format.size() - expected_suffix.size());
    if (_stricmp(std::string(candidate).c_str(), expected_suffix.c_str()) == 0) {
      key = BuildTextureReplacementSuffixKey(format_name, width, height, crc32);
      return true;
    }
  }

  return false;
}

[[nodiscard]] std::size_t ReloadBootTextureCache(const std::string& live_path) {
  const auto boot_directory = GetEffectiveBootDirectory(live_path);
  std::unordered_map<std::string, BootTextureReplacement> cache = {};
  std::error_code error = {};
  if (!std::filesystem::exists(boot_directory, error) || error) {
    std::unique_lock lock(boot_texture_cache_mutex);
    boot_texture_cache.clear();
    return 0u;
  }

  for (const auto& entry : std::filesystem::directory_iterator(boot_directory, error)) {
    if (error) break;
    if (!entry.is_regular_file()) continue;

    std::string key = {};
    std::uint32_t expected_width = 0u;
    std::uint32_t expected_height = 0u;
    if (!TryParseBootTextureEntryKey(entry.path(), key, expected_width, expected_height)) continue;

    std::uint32_t png_width = 0u;
    std::uint32_t png_height = 0u;
    std::vector<std::uint8_t> rgba_pixels = {};
    if (!renodx::utils::png::ReadRgba8(entry.path(), png_width, png_height, rgba_pixels)) continue;
    if (png_width != expected_width || png_height != expected_height) continue;
    if (rgba_pixels.size() != static_cast<std::size_t>(png_width) * static_cast<std::size_t>(png_height) * 4u) continue;

    cache.insert_or_assign(
        key,
        BootTextureReplacement{
            .path = entry.path(),
            .width = png_width,
            .height = png_height,
            .rgba_pixels = std::move(rgba_pixels),
        });
  }

  std::unique_lock lock(boot_texture_cache_mutex);
  boot_texture_cache = std::move(cache);
  return boot_texture_cache.size();
}

[[nodiscard]] std::size_t GetBootTextureCacheEntryCount() {
  std::shared_lock lock(boot_texture_cache_mutex);
  return boot_texture_cache.size();
}

[[nodiscard]] bool BuildReplacementDataFromRgbaPixels(
    const reshade::api::resource_desc& destination_desc,
    std::uint32_t png_width,
    std::uint32_t png_height,
    std::span<const std::uint8_t> rgba_pixels,
    renodx::utils::resource::replace::ReplacementData& replacement_data) {
  if (png_width != destination_desc.texture.width || png_height != destination_desc.texture.height) return false;
  if (rgba_pixels.size() != static_cast<std::size_t>(png_width) * static_cast<std::size_t>(png_height) * 4u) {
    return false;
  }

  replacement_data.bytes.assign(rgba_pixels.begin(), rgba_pixels.end());
  if (renodx::utils::resource::replace::IsBgraFamily(destination_desc.texture.format)) {
    for (std::size_t i = 0u; i + 3u < replacement_data.bytes.size(); i += 4u) {
      std::swap(replacement_data.bytes[i + 0u], replacement_data.bytes[i + 2u]);
    }
  }
  replacement_data.row_pitch = png_width * 4u;
  replacement_data.slice_pitch = replacement_data.row_pitch * png_height;
  return true;
}

[[nodiscard]] bool LoadBootTextureReplacement(
    [[maybe_unused]] const renodx::utils::resource::replace::ResourceReplaceRule& rule,
    const renodx::utils::resource::replace::MatchContext& context,
    const reshade::api::resource_desc& destination_desc,
    const reshade::api::subresource_data& source_data,
    renodx::utils::resource::replace::ReplacementData& replacement_data) {
  // Boot texture replacement intentionally only services create_resource + initial_data.
  // Runtime/live hotswap stays with resource clone tools so create-time replacement is deterministic.
  if (context.upload_path != renodx::utils::resource::replace::UploadPath::CREATE_RESOURCE) return false;
  if (context.dest_subresource != 0u) return false;
  if (context.update_box != nullptr) {
    const auto width = static_cast<std::uint32_t>(context.update_box->right - context.update_box->left);
    const auto height = static_cast<std::uint32_t>(context.update_box->bottom - context.update_box->top);
    const auto depth = static_cast<std::uint32_t>(context.update_box->back - context.update_box->front);
    if (width != destination_desc.texture.width
        || height != destination_desc.texture.height
        || depth != destination_desc.texture.depth_or_layers) {
      return false;
    }
  }
  if (!renodx::utils::resource::replace::IsSupportedPngFormat(destination_desc.texture.format)) return false;
  if (destination_desc.texture.depth_or_layers != 1u) return false;
  const auto signature = renodx::utils::resource::BuildUploadSignature(
      destination_desc,
      source_data,
      context.dest_subresource,
      renodx::utils::resource::ResourceUploadSource::INITIAL_DATA);
  if (!signature.has_value()) return false;
  const auto format_name = StreamToString(destination_desc.texture.format);
  const auto boot_key = BuildTextureReplacementSuffixKey(
      format_name,
      destination_desc.texture.width,
      destination_desc.texture.height,
      signature->crc32);

  std::shared_lock lock(boot_texture_cache_mutex);
  auto iterator = boot_texture_cache.find(boot_key);
  if (iterator == boot_texture_cache.end()) return false;
  return BuildReplacementDataFromRgbaPixels(
      destination_desc,
      iterator->second.width,
      iterator->second.height,
      iterator->second.rgba_pixels,
      replacement_data);
}

std::filesystem::path GetDeviceProxyShaderPath(bool vertex) {
  auto file_path = GetEffectiveLiveDirectory(renodx::utils::shader::compiler::watcher::GetLivePath());
  file_path /= vertex ? DEVICE_PROXY_VERTEX_SHADER_FILENAME : DEVICE_PROXY_PIXEL_SHADER_FILENAME;
  return file_path.lexically_normal();
}

bool CompileDeviceProxyShadersFromFiles(std::string* out_error = nullptr) {
  try {
    const auto vertex_path = GetDeviceProxyShaderPath(true);
    const auto pixel_path = GetDeviceProxyShaderPath(false);

    if (!std::filesystem::exists(vertex_path)) {
      throw std::runtime_error(
          std::string("Vertex shader file not found: ")
          + DEVICE_PROXY_VERTEX_SHADER_FILENAME
          + " (expected at "
          + vertex_path.string()
          + ")");
    }
    if (!std::filesystem::exists(pixel_path)) {
      throw std::runtime_error(
          std::string("Pixel shader file not found: ")
          + DEVICE_PROXY_PIXEL_SHADER_FILENAME
          + " (expected at "
          + pixel_path.string()
          + ")");
    }

    auto vertex_blob =
        renodx::utils::shader::compiler::directx::CompileShaderFromFile(vertex_path.c_str(), "vs_5_0");
    auto pixel_blob =
        renodx::utils::shader::compiler::directx::CompileShaderFromFile(pixel_path.c_str(), "ps_5_0");

    if (vertex_blob.empty()) {
      throw std::runtime_error("Vertex shader compilation returned empty bytecode.");
    }
    if (pixel_blob.empty()) {
      throw std::runtime_error("Pixel shader compilation returned empty bytecode.");
    }

    setting_device_proxy_vertex_shader_blob = std::move(vertex_blob);
    setting_device_proxy_pixel_shader_blob = std::move(pixel_blob);
    setting_device_proxy_compile_error.clear();

    std::stringstream s;
    s << "devkit::CompileDeviceProxyShadersFromFiles(success, vs_bytes="
      << setting_device_proxy_vertex_shader_blob.size()
      << ", ps_bytes=" << setting_device_proxy_pixel_shader_blob.size()
      << ")";
    reshade::log::message(reshade::log::level::info, s.str().c_str());
    return true;
  } catch (const std::exception& e) {
    setting_device_proxy_compile_error = e.what();
    if (out_error != nullptr) {
      *out_error = setting_device_proxy_compile_error;
    }
    std::stringstream s;
    s << "devkit::CompileDeviceProxyShadersFromFiles(failed: " << setting_device_proxy_compile_error << ")";
    reshade::log::message(reshade::log::level::warning, s.str().c_str());
    return false;
  }
}

struct DeviceProxyOutputModeConfig {
  reshade::api::format target_format = reshade::api::format::r16g16b16a16_float;
  reshade::api::color_space target_color_space = reshade::api::color_space::extended_srgb_linear;
  reshade::api::format intermediate_format = reshade::api::format::r16g16b16a16_float;
  const char* output_mode_name = "scRGB";
};

[[nodiscard]] DeviceProxyOutputModeConfig ResolveDeviceProxyOutputModeConfig() {
  DeviceProxyOutputModeConfig config = {};
  switch (setting_device_proxy_output_mode) {
    case 0:
      config.target_format = reshade::api::format::r8g8b8a8_unorm;
      config.target_color_space = reshade::api::color_space::srgb_nonlinear;
      config.intermediate_format = reshade::api::format::r8g8b8a8_unorm;
      config.output_mode_name = "sRGB";
      break;
    case 1:
      config.target_format = reshade::api::format::r10g10b10a2_unorm;
      config.target_color_space = reshade::api::color_space::hdr10_st2084;
      config.intermediate_format = reshade::api::format::r16g16b16a16_float;
      config.output_mode_name = "HDR10";
      break;
    default:
      config.target_format = reshade::api::format::r16g16b16a16_float;
      config.target_color_space = reshade::api::color_space::extended_srgb_linear;
      config.intermediate_format = reshade::api::format::r16g16b16a16_float;
      config.output_mode_name = "scRGB";
      break;
  }

  return config;
}

renodx::utils::swapchain::Handler device_proxy_handler;
std::vector<std::uint8_t> device_proxy_active_vertex_shader;
std::vector<std::uint8_t> device_proxy_active_pixel_shader;
// Serialized with output recording/reset; renderers belong to this consumer.
std::unordered_map<uint64_t,
                   std::unordered_map<reshade::api::command_queue*,
                                      std::unordered_map<reshade::api::command_list*,
                                                         std::unique_ptr<renodx::utils::swapchain::Handler>>>>
    device_proxy_renderers_by_back_buffer;
reshade::api::swapchain* device_proxy_source_swapchain = nullptr;
renodx::utils::resource::ResourceUpgradeInfo device_proxy_clone_target = {
    .new_format = reshade::api::format::r16g16b16a16_float,
    .use_resource_view_hot_swap = true,
    .usage_set = static_cast<uint32_t>(reshade::api::resource_usage::shader_resource
                                     | reshade::api::resource_usage::render_target),
    .view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA16F,
    .use_resource_view_cloning_and_upgrade = true,
};

void ResetDeviceProxyRenderers() {
  renodx::utils::swapchain::Handler::DestroyRecordings(&device_proxy_renderers_by_back_buffer);
}

void PrepareDeviceProxySwapchainSource(reshade::api::swapchain* swapchain,
                                     reshade::api::command_queue* queue = nullptr) {
  if (!renodx::utils::device_proxy::IsSelectedHostSwapchain(swapchain)
      || !renodx::utils::device_proxy::IsProxyRuntimeAccessible()
      || !renodx::utils::bitwise::HasFlag(renodx::utils::device_proxy::shared.data->device_proxy_features.load(),
                                         static_cast<uint32_t>(renodx::utils::device_proxy::DEVICE_PROXY_FEATURE_OUTPUT))
      || renodx::utils::device_proxy::IsProxyDevice(swapchain->get_device())
      || !renodx::utils::device_proxy::IsSwapchainHandlerSelected(&device_proxy_handler)) return;
  device_proxy_source_swapchain = swapchain;
  renodx::utils::swapchain::Handler::PrepareSourceClones(swapchain, queue, &device_proxy_clone_target);
}

void OnFinishDeviceProxyPresent(reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
  PrepareDeviceProxySwapchainSource(swapchain, queue);
}

bool ApplyDeviceProxySettings() {
  if (!IsDevkitDeviceProxyModeEnabled()) {
    renodx::utils::device_proxy::UnregisterSwapchainHandler(&device_proxy_handler);
    return false;
  }

  auto mode_config = ResolveDeviceProxyOutputModeConfig();
  reshade::api::format target_format = mode_config.target_format;
  reshade::api::color_space target_color_space = mode_config.target_color_space;
  reshade::api::format intermediate_format = mode_config.intermediate_format;
  const char* output_mode_name = mode_config.output_mode_name;

  renodx::utils::device_proxy::SetTargetFormat(target_format);
  renodx::utils::device_proxy::SetTargetColorSpace(target_color_space);
  renodx::utils::device_proxy::SetIntermediateFormat(intermediate_format);

  std::span<const std::uint8_t> vertex_shader = __swap_chain_proxy_vertex_shader_dx11;
  std::span<const std::uint8_t> pixel_shader = __swap_chain_proxy_pixel_shader_dx11;
  const char* shader_source = "embedded_dx11";
  bool use_compiled_bytecode = false;
  if (setting_device_proxy_use_custom_shaders) {
    if (!setting_device_proxy_vertex_shader_blob.empty()
        && !setting_device_proxy_pixel_shader_blob.empty()) {
      vertex_shader = std::span<const std::uint8_t>(
          setting_device_proxy_vertex_shader_blob.data(),
          setting_device_proxy_vertex_shader_blob.size());
      pixel_shader = std::span<const std::uint8_t>(
          setting_device_proxy_pixel_shader_blob.data(),
          setting_device_proxy_pixel_shader_blob.size());
      use_compiled_bytecode = true;
      shader_source = "custom_fxc";
    } else {
      shader_source = "embedded_dx11_fallback";
      reshade::log::message(
          reshade::log::level::warning,
          "devkit::ApplyDeviceProxySettings(custom shaders enabled but bytecode is missing, using embedded shaders)");
    }
  }

  renodx::utils::swapchain::HandlerSettings proxy_settings = {
      .vertex_shader = vertex_shader,
      .pixel_shader = pixel_shader,
      .expected_constant_buffer_index = -1,
      .expected_constant_buffer_space = 0,
      .revert_state = false,
      .shader_injection = nullptr,
      .shader_injection_size = 0u,
      .auto_device_flush = false,
  };
  device_proxy_clone_target.new_format = intermediate_format;
  switch (intermediate_format) {
    case reshade::api::format::r16g16b16a16_float:
      device_proxy_clone_target.view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA16F;
      break;
    case reshade::api::format::r8g8b8a8_unorm:
      device_proxy_clone_target.view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA8_UNORM;
      break;
    case reshade::api::format::r10g10b10a2_unorm:
      device_proxy_clone_target.view_upgrades = renodx::utils::resource::VIEW_UPGRADES_R10G10B10A2_UNORM;
      break;
    default:
      assert(false && "Unsupported DevKit intermediate format");
      return false;
  }
  device_proxy_handler.reset_renderers = ResetDeviceProxyRenderers;
  device_proxy_handler.release = [](reshade::api::command_queue* queue, reshade::api::swapchain* swapchain) {
    device_proxy_handler.ReleaseSource(queue, swapchain, &device_proxy_source_swapchain);
  };
  device_proxy_handler.source = renodx::utils::swapchain::Handler::TryGetSource;
  device_proxy_handler.output = [](reshade::api::command_list* commands,
                                   reshade::api::command_queue* queue,
                                   reshade::api::swapchain*,
                                   reshade::api::resource source,
                                   reshade::api::resource target,
                                   const renodx::utils::swapchain::HandlerRecordingCompletion& completion) {
    return device_proxy_handler.RenderOutput(&device_proxy_renderers_by_back_buffer[target.handle][queue][commands],
                                             commands, source, target, completion);
  };
  if (!renodx::utils::device_proxy::RegisterSwapchainHandler(&device_proxy_handler, true)) return false;
  // Registration retires the old renderers before replacing their bytecode.
  if (use_compiled_bytecode) {
    device_proxy_active_vertex_shader.assign(vertex_shader.begin(), vertex_shader.end());
    device_proxy_active_pixel_shader.assign(pixel_shader.begin(), pixel_shader.end());
    proxy_settings.vertex_shader = device_proxy_active_vertex_shader;
    proxy_settings.pixel_shader = device_proxy_active_pixel_shader;
  } else {
    device_proxy_active_vertex_shader.clear();
    device_proxy_active_pixel_shader.clear();
  }
  device_proxy_handler.settings = proxy_settings;

  std::stringstream s;
  s << "devkit::ApplyDeviceProxySettings(enabled="
    << (renodx::utils::device_proxy::use_device_proxy ? "true" : "false")
    << ", output_mode=" << output_mode_name
    << ", shader_source=" << shader_source
    << ", vs_bytes=" << proxy_settings.vertex_shader.size()
    << ", ps_bytes=" << proxy_settings.pixel_shader.size()
    << ", format=" << target_format
    << ", intermediate=" << intermediate_format
    << ", color_space=" << target_color_space
    << ")";
  reshade::log::message(reshade::log::level::info, s.str().c_str());
  return true;
}

void MakeSelectionCurrent(SettingSelection selection) {
  bool marked_current = false;
  for (auto& item : setting_open_tabs) {
    if (selection.shader_hash != 0u) {
      marked_current |=
          item.is_current =
              (item.shader_hash == selection.shader_hash);
    } else if (selection.resource_handle != 0u) {
      marked_current |=
          item.is_current =
              (item.resource_handle == selection.resource_handle);
    } else if (selection.constant_buffer_handle != 0u) {
      marked_current |=
          item.is_current =
              (item.constant_buffer_handle == selection.constant_buffer_handle);
    } else if (selection.resource_view_handle != 0u) {
      marked_current |=
          item.is_current =
              (item.resource_view_handle == selection.resource_view_handle);
    }
  }
  if (marked_current) return;
  for (auto& item : setting_open_tabs) {
    if (item.is_pinned) continue;

    if (
        (selection.shader_hash != 0u && item.shader_hash != 0u)
        || (selection.resource_handle != 0u && item.resource_handle != 0u)
        || (selection.resource_view_handle != 0u && item.resource_view_handle != 0u)
        || (selection.constant_buffer_handle != 0u && item.constant_buffer_handle != 0u)) {
      item.shader_hash = selection.shader_hash;
      item.resource_handle = selection.resource_handle;
      item.resource_view_handle = selection.resource_view_handle;
      item.constant_buffer_handle = selection.constant_buffer_handle;
      item.is_current = true;
      return;
    }
  }
  selection.is_current = true;
  setting_open_tabs.push_back(selection);
}

SettingSelection& GetSelection(SettingSelection& selection) {
  for (auto& item : setting_open_tabs) {
    if (std::ranges::any_of(std::vector<std::pair<uint64_t, uint64_t>>({
                                {item.shader_hash, selection.shader_hash},
                                {item.resource_handle, selection.resource_handle},
                                {item.constant_buffer_handle, selection.constant_buffer_handle},
                                {item.resource_view_handle, selection.resource_view_handle},
                            }),
                            [](auto& pair) {
                              return (pair.second != 0u) && (pair.first == pair.second);
                            })) {
      return item;
    }
  }
  return selection;
}

std::optional<std::reference_wrapper<SettingSelection>> GetCurrentSelection() {
  for (auto& item : setting_open_tabs) {
    if (item.is_current) return item;
  }
  return std::nullopt;
}

void RemoveSelection(SettingSelection& selection) {
  auto iterator = setting_open_tabs.begin();
  while (iterator != setting_open_tabs.end()) {
    if (std::ranges::any_of(std::vector<std::pair<uint64_t, uint64_t>>({
                                {iterator->shader_hash, selection.shader_hash},
                                {iterator->resource_handle, selection.resource_handle},
                                {iterator->constant_buffer_handle, selection.constant_buffer_handle},
                                {iterator->resource_view_handle, selection.resource_view_handle},
                            }),
                            [](auto& pair) {
                              return (pair.second != 0u) && (pair.first == pair.second);
                            })) {
      setting_open_tabs.erase(iterator);
      return;
    }

    ++iterator;
  }
}

void RemoveDeadSelections() {
  auto len = setting_open_tabs.size();
  for (int i = len - 1; i >= 0; --i) {
    if (!setting_open_tabs[i].is_alive) {
      setting_open_tabs.erase(setting_open_tabs.begin() + i);
    }
  }
}

renodx::utils::resource::ResourceUpgradeInfo devkit_resource_clone_target = {
    .new_format = reshade::api::format::r16g16b16a16_float,
    .use_resource_view_hot_swap = true,
    .usage_set =
        static_cast<uint32_t>(reshade::api::resource_usage::shader_resource
                              | reshade::api::resource_usage::render_target),
    .view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA16F,
    .use_resource_view_cloning_and_upgrade = true,
};

renodx::utils::resource::ResourceUpgradeInfo devkit_texture_file_clone_target = {
    .new_format = reshade::api::format::r8g8b8a8_unorm,
    .use_resource_view_hot_swap = true,
    .usage_set = static_cast<uint32_t>(reshade::api::resource_usage::shader_resource),
    .view_upgrades = renodx::utils::resource::VIEW_UPGRADES_RGBA8_UNORM,
    .use_resource_view_cloning_and_upgrade = true,
    .name = "devkit_texture_file_clone_target",
};

[[nodiscard]] renodx::utils::resource::ResourceInfo* TryGetTrackedResourceInfo(const reshade::api::resource& resource) {
  if (resource.handle == 0u) return nullptr;

  renodx::utils::resource::ResourceInfo* info = nullptr;
  renodx::utils::resource::UpdateResourceInfo(resource, [&info](renodx::utils::resource::ResourceInfo* resource_info) {
    info = resource_info;
  });
  return info;
}

[[nodiscard]] const char* GetResourceCloneToggleBlockedReason(
    reshade::api::device* device,
    const renodx::utils::resource::ResourceInfo* info,
    bool enabling,
    const renodx::utils::resource::ResourceUpgradeInfo* target = &devkit_resource_clone_target) {
  if (device == nullptr || info == nullptr) return "Resource is no longer tracked.";
  if (info->device != device) return "Resource belongs to a different device.";
  if (info->destroyed) return "Resource was destroyed.";
  if (target == nullptr) return "Clone target is not configured.";
  if (!enabling) {
    if (info->clone_target != target) {
      return "Resource is not managed by devkit clone hotswap.";
    }
    return nullptr;
  }
  if (info->is_clone) return "Resource is already a clone.";
  if (info->desc.type == reshade::api::resource_type::unknown
      || info->desc.type == reshade::api::resource_type::buffer) {
    return "Only texture resources can be clone-hotswapped.";
  }
  if (device->get_api() == reshade::api::device_api::d3d12) {
    return "DX12 per-resource clone hotswap is not supported in devkit yet.";
  }
  if (device->get_api() == reshade::api::device_api::vulkan) {
    return "Vulkan per-resource clone hotswap is not supported in devkit yet.";
  }
  if (enabling
      && info->clone_target != nullptr
      && info->clone_target != target) {
    return "Resource already uses a different clone target.";
  }
  if (target == &devkit_texture_file_clone_target) {
    if (info->desc.type != reshade::api::resource_type::texture_2d
        && info->desc.type != reshade::api::resource_type::surface) {
      return "Only 2D textures are supported for file replacement.";
    }
    if (!renodx::utils::bitwise::HasFlag(info->desc.usage, reshade::api::resource_usage::shader_resource)) {
      return "Resource does not have shader-resource usage.";
    }
    if (info->desc.texture.samples != 1u) {
      return "Multisampled textures are not supported for file replacement.";
    }
    if (info->desc.texture.depth_or_layers != 1u) {
      return "Only single-layer textures are supported for file replacement.";
    }
    if (std::max<std::uint32_t>(info->desc.texture.levels, 1u) != 1u) {
      return "Only single-mip textures are supported for file replacement.";
    }
    if (!renodx::utils::resource::replace::IsSupportedPngFormat(info->desc.texture.format)) {
      return "Only RGBA8/BGRA8 texture families are supported for file replacement.";
    }
    return nullptr;
  }
  if (!renodx::utils::bitwise::HasFlag(info->desc.usage, reshade::api::resource_usage::render_target)) {
    return "Resource does not have render-target usage.";
  }
  return nullptr;
}

[[nodiscard]] bool SetResourceCloneHotSwapState(
    reshade::api::device* device,
    const reshade::api::resource& resource,
    bool enabled,
    renodx::utils::resource::ResourceUpgradeInfo* target = &devkit_resource_clone_target) {
  bool found = false;
  bool blocked = false;
  std::string blocked_reason_text = {};
  bool changed = false;
  bool clone_enabled_before = false;
  bool clone_enabled_after = false;
  uint64_t clone_handle_before = 0u;
  uint64_t clone_handle_after = 0u;
  uintptr_t clone_target_before = 0u;
  uintptr_t clone_target_after = 0u;
  std::vector<uint64_t> resource_view_handles;

  renodx::utils::resource::UpdateResourceInfo(resource, [&](renodx::utils::resource::ResourceInfo* resource_info) {
    found = true;
    auto& info = *resource_info;
    clone_enabled_before = info.clone_enabled;
    clone_handle_before = info.clone.handle;
    clone_target_before = reinterpret_cast<uintptr_t>(info.clone_target);

    const auto* blocked_reason = GetResourceCloneToggleBlockedReason(device, &info, enabled, target);
    if (blocked_reason != nullptr) {
      blocked = true;
      blocked_reason_text = blocked_reason;
      clone_enabled_after = info.clone_enabled;
      clone_handle_after = info.clone.handle;
      clone_target_after = reinterpret_cast<uintptr_t>(info.clone_target);
      return;
    }

    if (enabled) {
      if (info.clone_target != target) {
        info.clone_target = target;
        changed = true;
      }
      const bool can_deactivate = target != nullptr && target->use_resource_view_hot_swap;
      if (!info.clone_enabled) {
        info.clone_enabled = true;
        info.clone_can_deactivate = can_deactivate;
        resource_view_handles.assign(info.resource_view_handles.begin(), info.resource_view_handles.end());
        changed = true;
      } else if (info.clone_can_deactivate != can_deactivate) {
        info.clone_can_deactivate = can_deactivate;
        resource_view_handles.assign(info.resource_view_handles.begin(), info.resource_view_handles.end());
        changed = true;
      }
    } else {
      if (info.clone_target != target) return;
      if (!info.clone_can_deactivate) return;
      if (info.clone_enabled) {
        info.clone_enabled = false;
        info.clone_can_deactivate = false;
        resource_view_handles.assign(info.resource_view_handles.begin(), info.resource_view_handles.end());
        changed = true;
      }
    }

    clone_enabled_after = info.clone_enabled;
    clone_handle_after = info.clone.handle;
    clone_target_after = reinterpret_cast<uintptr_t>(info.clone_target);
  });
  if (!resource_view_handles.empty()) {
    renodx::utils::resource::upgrade::UpdateResourceViewsCloneState(
        resource_view_handles,
        enabled,
        enabled && target != nullptr && target->use_resource_view_hot_swap);
  }

  std::stringstream s;
  s << "devkit::SetResourceCloneHotSwapState(";
  s << "target=" << (target == nullptr ? "null" : target->name.c_str());
  s << ", ";
  s << "request=" << (enabled ? "enable" : "disable");
  s << ", resource=" << PRINT_PTR(resource.handle);
  s << ", device_api=" << (device == nullptr ? -1 : static_cast<int>(device->get_api()));
  s << ", found=" << (found ? "true" : "false");
  s << ", blocked=" << (blocked ? "true" : "false");
  s << ", changed=" << (changed ? "true" : "false");
  if (found) {
    s << ", clone_target_before=" << PRINT_PTR(clone_target_before);
    s << ", clone_target_after=" << PRINT_PTR(clone_target_after);
    s << ", clone_enabled_before=" << (clone_enabled_before ? "true" : "false");
    s << ", clone_enabled_after=" << (clone_enabled_after ? "true" : "false");
    s << ", clone_handle_before=" << PRINT_PTR(clone_handle_before);
    s << ", clone_handle_after=" << PRINT_PTR(clone_handle_after);
  }
  if (blocked) {
    s << ", reason=\"" << blocked_reason_text << "\"";
  }
  s << ")";

  const auto level = [changed, blocked, found]() {
    if (changed) {
      return reshade::log::level::info;
    }
    if (blocked || !found) {
      return reshade::log::level::warning;
    }
    return reshade::log::level::debug;
  }();
  reshade::log::message(level, s.str().c_str());

  return changed;
}

[[nodiscard]] bool IsDevkitCloneManagedResource(const renodx::utils::resource::ResourceInfo* info) {
  return info != nullptr
         && !info->destroyed
         && !info->is_clone
         && info->clone_target == &devkit_resource_clone_target;
}

std::vector<std::pair<std::string, std::string>> setting_shader_defines;
bool setting_shader_defines_changed = false;
std::shared_mutex pending_created_swapchain_mutex;
std::unordered_map<HWND, reshade::api::swapchain_desc> pending_created_swapchain_descs;
thread_local std::optional<reshade::api::swapchain_desc> pending_created_swapchain_fallback_desc;

[[nodiscard]] bool IsFlipSwapchainPresentMode(uint32_t present_mode) {
  return present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)
         || present_mode == static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD);
}


[[nodiscard]] const char* GetDeviceProxyModeText(DeviceProxyMode mode) {
  switch (mode) {
    case DeviceProxyMode::CURRENT_WINDOW:
      return "Current Window";
    case DeviceProxyMode::NONE:
    default:
      return "None";
  }
}

[[nodiscard]] bool UsesFlipModelSwapchain(DeviceData* data) {
  return data != nullptr && data->primary_swapchain_is_flip;
}

bool g_device_proxy_overlay_abort_requested = false;
std::atomic_bool g_device_proxy_reenable_pending = false;

[[nodiscard]] bool PrepareDeviceProxyActivation(DeviceData* data) {
  if (UsesFlipModelSwapchain(data)) {
    reshade::log::message(reshade::log::level::warning,
                          "devkit::PrepareDeviceProxyActivation(host swapchain uses flip presentation)");
    return false;
  }
  renodx::utils::device_proxy::SetSameHwndNonFlipBootstrap(true);
  return true;
}

std::shared_mutex device_data_list_mutex;
std::vector<DeviceData*> device_data_list;

[[nodiscard]] devkit_device_summary::DeviceSummary BuildDeviceSummary(size_t index, DeviceData* device_data, bool is_selected) {
  std::shared_lock device_lock(device_data->mutex);
  auto* device = device_data->device;

  auto summary = devkit_device_summary::DeviceSummary{
      .index = index,
      .is_selected = is_selected,
      .device_handle = FormatPointer(device),
      .api = StreamToString(device->get_api()),
      .is_d3d9_ex = device_data->is_d3d9_ex,
      .tracked_shaders = device_data->shader_details.size(),
      .captured_draws = device_data->draw_details_list.size(),
      .live_pipelines = device_data->live_pipelines.size(),
      .swapchains = device_data->swapchain_descs.size(),
      .snapshot_rows = device_data->snapshot_rows.size(),
      .snapshot_rows_valid = device_data->snapshot_rows_valid,
      .resource_usage_entries = device_data->resource_usage_by_handle.size(),
      .snapshot_queued = snapshot_queued_device == device,
      .snapshot_active = snapshot_device == device,
  };

  if (device_data->primary_swapchain_desc.has_value()) {
    summary.primary_swapchain = devkit_device_summary::PrimarySwapchainSummary(
        *device_data->primary_swapchain_desc,
        device_data->primary_swapchain_is_flip,
        device_data->primary_swapchain_hwnd);
  }

  return summary;
}

[[nodiscard]] std::string ResourceBindTypeToString(ResourceBind::BindType bind_type) {
  switch (bind_type) {
    case ResourceBind::BindType::SRV: return "srv";
    case ResourceBind::BindType::UAV: return "uav";
    case ResourceBind::BindType::CBV: return "cbv";
    default:                          return "unknown";
  }
}

[[nodiscard]] bool IsResourceBindUsedByShader(
    const std::optional<std::vector<ResourceBind>>& resource_binds,
    ResourceBind::BindType bind_type,
    uint32_t slot,
    uint32_t space) {
  if (!resource_binds.has_value()) return false;
  return std::ranges::any_of(*resource_binds, [bind_type, slot, space](const ResourceBind& bind) {
    return bind.type == bind_type && bind.slot == slot && bind.space == space;
  });
}

[[nodiscard]] devkit_shader_summary::TrackedShaderSummary BuildTrackedShaderSummary(
    uint32_t shader_hash,
    const ShaderDetails& shader_details,
    bool include_resource_binds = false) {
  auto summary = devkit_shader_summary::TrackedShaderSummary{
      .hash = FormatShaderHash(shader_hash),
      .hash_value = shader_hash,
      .stage = StreamToString(shader_details.shader_type),
      .source = ShaderDetails::SHADER_SOURCE_NAMES[static_cast<size_t>(shader_details.shader_source)],
      .shader_data_size = shader_details.shader_data.size(),
      .has_addon_shader = !shader_details.addon_shader.empty(),
      .has_disk_shader = shader_details.disk_shader.has_value(),
      .bypass_draw = shader_details.bypass_draw,
      .entrypoint = shader_details.entrypoint,
      .pipeline_tags = shader_details.pipeline_tags,
  };

  if (shader_details.program_version.has_value()) {
    summary.program_version = std::format(
        "{}_{}_{}",
        shader_details.program_version->GetKindAbbr(),
        shader_details.program_version->GetMajor(),
        shader_details.program_version->GetMinor());
  }
  if (shader_details.resource_binds.has_value()) {
    summary.resource_bind_count = shader_details.resource_binds->size();
    if (include_resource_binds) {
      std::vector<devkit_draw_summary::ResourceBindSummary> resource_binds = {};
      resource_binds.reserve(shader_details.resource_binds->size());
      for (const auto& resource_bind : shader_details.resource_binds.value()) {
        resource_binds.push_back(devkit_draw_summary::ResourceBindSummary{
            .type = ResourceBindTypeToString(resource_bind.type),
            .slot = resource_bind.slot,
            .space = resource_bind.space,
        });
      }
      summary.resource_binds = std::move(resource_binds);
    }
  }
  if (shader_details.disk_shader.has_value()) {
    summary.disk_shader = devkit_shader_summary::DiskShaderSummary{
        .path = shader_details.disk_shader->file_path.string(),
        .compilation_ok = shader_details.disk_shader->IsCompilationOK(),
    };
  }

  return summary;
}

[[nodiscard]] devkit_resource_view_summary::ResourceViewSummary BuildResourceViewSummary(
    const ResourceViewDetails& resource_view_details) {
  auto summary = devkit_resource_view_summary::ResourceViewSummary{
      .resource_view_handle = FormatHandle(resource_view_details.resource_view.handle),
      .resource_view_reflection = resource_view_details.resource_view_reflection.empty()
                                      ? std::nullopt
                                      : std::optional<std::string>(resource_view_details.resource_view_reflection),
      .view = devkit_resource_view_summary::ViewSummary(resource_view_details.resource_view_desc),
      .resource_handle = resource_view_details.resource.handle == 0u
                             ? std::nullopt
                             : std::optional<std::string>(FormatHandle(resource_view_details.resource.handle)),
      .resource_reflection = resource_view_details.resource_reflection.empty()
                                 ? std::nullopt
                                 : std::optional<std::string>(resource_view_details.resource_reflection),
      .resource = devkit_resource_view_summary::ResourceSummary(resource_view_details.resource_desc),
      .mod = {
          .is_swapchain = resource_view_details.is_swapchain,
          .is_render_target_upgraded = resource_view_details.is_rtv_upgraded,
          .is_resource_upgraded = resource_view_details.is_res_upgraded,
          .is_render_target_cloned = resource_view_details.is_rtv_cloned,
          .is_resource_cloned = resource_view_details.is_res_cloned,
      },
  };

  if (resource_view_details.initial_upload.has_value() || resource_view_details.latest_upload.has_value()) {
    auto upload = devkit_resource_view_summary::UploadSummary{};
    auto make_upload_signature = [](const renodx::utils::resource::ResourceUploadSignature& signature) {
      return devkit_resource_view_summary::UploadSignatureSummary{
          .source = std::string(renodx::utils::resource::ResourceUploadSourceName(signature.source)),
          .label = FormatUploadSignatureSummary(signature),
          .subresource = signature.subresource,
          .crc32 = FormatTextureReplaceCrc32(signature.crc32),
          .crc32_value = signature.crc32,
          .format = StreamToString(signature.format),
          .format_value = static_cast<std::uint32_t>(signature.format),
          .width = signature.width,
          .height = signature.height,
          .depth_or_layers = signature.depth_or_layers,
          .row_pitch = signature.row_pitch,
          .slice_pitch = signature.slice_pitch,
          .source_size = signature.source_size,
          .full_update = signature.full_update,
      };
    };
    if (resource_view_details.initial_upload.has_value()) {
      upload.initial = make_upload_signature(resource_view_details.initial_upload.value());
    }
    if (resource_view_details.latest_upload.has_value()) {
      upload.latest = make_upload_signature(resource_view_details.latest_upload.value());
    }
    summary.upload = std::move(upload);
  }

  if (resource_view_details.resource.handle != 0u
      && resource_view_details.resource_desc.type == reshade::api::resource_type::texture_2d) {
    const bool has_initial_data = resource_view_details.initial_upload.has_value();
    const auto* blocked_reason = has_initial_data
                                     ? GetDefaultBootTextureReplacementBlockedReason(resource_view_details.resource_desc)
                                     : "No create_resource initial_data was captured.";
    auto texture_replace = devkit_resource_view_summary::TextureReplaceSummary{
        .has_initial_data = has_initial_data,
        .boot_compatible = CanUseBootTextureReplacementPath(resource_view_details.initial_upload),
        .default_rule_match = has_initial_data && blocked_reason == nullptr,
        .reason = blocked_reason == nullptr ? std::nullopt : std::optional<std::string>(blocked_reason),
    };
    if (resource_view_details.initial_upload.has_value() && texture_replace.boot_compatible) {
      const auto& initial_upload = resource_view_details.initial_upload.value();
      const auto boot_path = BuildBootTextureReplacementPath(initial_upload);
      texture_replace.boot_file_name = boot_path.filename().string();
      texture_replace.boot_path = boot_path.string();
    }
    summary.texture_replace = std::move(texture_replace);
  }

  if (resource_view_details.clone_view.handle != 0u || resource_view_details.clone_resource.handle != 0u) {
    summary.clone = devkit_resource_view_summary::CloneSummary{
        .resource_view_handle = resource_view_details.clone_view.handle == 0u
                                    ? std::nullopt
                                    : std::optional<std::string>(FormatHandle(resource_view_details.clone_view.handle)),
        .resource_handle = resource_view_details.clone_resource.handle == 0u
                               ? std::nullopt
                               : std::optional<std::string>(FormatHandle(resource_view_details.clone_resource.handle)),
        .view = devkit_resource_view_summary::ViewSummary(resource_view_details.clone_view_desc),
        .resource = devkit_resource_view_summary::ResourceSummary(resource_view_details.clone_resource_desc),
    };
  }

  return summary;
}

[[nodiscard]] devkit_draw_summary::DrawSummary BuildDrawSummary(
    size_t draw_index,
    const DrawDetails& draw_details,
    bool include_details) {
  std::set<uint32_t> shader_hashes;
  for (const auto& pipeline_bind : draw_details.pipeline_binds) {
    shader_hashes.insert(pipeline_bind.shader_hashes.begin(), pipeline_bind.shader_hashes.end());
  }

  auto draw_summary = devkit_draw_summary::DrawSummary{
      .index = draw_index,
      .method = draw_details.DrawMethodString(),
      .timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(draw_details.timestamp.time_since_epoch()).count(),
      .command_queue_handle = draw_details.command_queue_handle == 0u
                                  ? std::nullopt
                                  : std::optional<std::string>(FormatHandle(draw_details.command_queue_handle)),
      .command_list_handle = draw_details.cmd_list_handle == 0u
                                 ? std::nullopt
                                 : std::optional<std::string>(FormatHandle(draw_details.cmd_list_handle)),
      .command_list_draw_index = draw_details.cmd_list_draw_index,
      .command_list_recording_id = draw_details.command_list_recording_id,
      .record_sequence = draw_details.record_sequence,
      .vendor_event = draw_details.vendor_event,
      .submission_order = draw_details.submission_order,
      .srv_count = draw_details.srv_binds.size(),
      .uav_count = draw_details.uav_binds.size(),
      .constant_count = draw_details.constants.size(),
      .render_target_count = draw_details.render_targets.size(),
      .pipeline_count = draw_details.pipeline_binds.size(),
  };
  draw_summary.shader_hashes.reserve(shader_hashes.size());
  for (auto shader_hash : shader_hashes) {
    draw_summary.shader_hashes.push_back(FormatShaderHash(shader_hash));
  }
  if (draw_details.copy_source.handle != 0u) {
    draw_summary.copy_source_handle = FormatHandle(draw_details.copy_source.handle);
    draw_summary.copy_region = draw_details.copy_region;
  }
  if (draw_details.copy_destination.handle != 0u) {
    draw_summary.copy_destination_handle = FormatHandle(draw_details.copy_destination.handle);
  }

  if (draw_details.IsDispatch()) {
    draw_summary.active_shader_stage = StreamToString(reshade::api::pipeline_stage::compute_shader);
  } else if (draw_details.IsDraw()) {
    draw_summary.active_shader_stage = StreamToString(reshade::api::pipeline_stage::pixel_shader);
  }

  if (draw_details.depth_stencil.has_value()) {
    draw_summary.depth_stencil = BuildResourceViewSummary(*draw_details.depth_stencil);
    draw_summary.depth_clear = draw_details.depth_clear;
  }
  if (draw_details.depth_state.has_value()) {
    const auto& depth = *draw_details.depth_state;
    draw_summary.depth_state = devkit_draw_summary::DepthStateSummary{
        .depth_enable = depth.depth_enable,
        .depth_write_enable = depth.depth_write_enable,
    };
    if (depth.depth_compare_op.has_value()) {
      switch (*depth.depth_compare_op) {
        case reshade::api::compare_op::never:         draw_summary.depth_state->depth_compare_op = "never"; break;
        case reshade::api::compare_op::less:          draw_summary.depth_state->depth_compare_op = "less"; break;
        case reshade::api::compare_op::equal:         draw_summary.depth_state->depth_compare_op = "equal"; break;
        case reshade::api::compare_op::less_equal:    draw_summary.depth_state->depth_compare_op = "less_equal"; break;
        case reshade::api::compare_op::greater:       draw_summary.depth_state->depth_compare_op = "greater"; break;
        case reshade::api::compare_op::not_equal:     draw_summary.depth_state->depth_compare_op = "not_equal"; break;
        case reshade::api::compare_op::greater_equal: draw_summary.depth_state->depth_compare_op = "greater_equal"; break;
        case reshade::api::compare_op::always:        draw_summary.depth_state->depth_compare_op = "always"; break;
      }
    }
  }

  if (!include_details) {
    return draw_summary;
  }

  std::vector<devkit_draw_summary::SlotResourceBindingSummary> srv_bindings = {};
  srv_bindings.reserve(draw_details.srv_binds.size());
  for (const auto& [slot_space, resource_view_details] : draw_details.srv_binds) {
    const auto slot = slot_space.first;
    const auto space = slot_space.second;
    srv_bindings.push_back(devkit_draw_summary::SlotResourceBindingSummary{
        .slot = slot,
        .space = space,
        .used_by_active_shader =
            IsResourceBindUsedByShader(draw_details.resource_binds, ResourceBind::BindType::SRV, slot, space),
        .resource_view = BuildResourceViewSummary(resource_view_details),
    });
  }

  std::vector<devkit_draw_summary::SlotResourceBindingSummary> uav_bindings = {};
  uav_bindings.reserve(draw_details.uav_binds.size());
  for (const auto& [slot_space, resource_view_details] : draw_details.uav_binds) {
    const auto slot = slot_space.first;
    const auto space = slot_space.second;
    uav_bindings.push_back(devkit_draw_summary::SlotResourceBindingSummary{
        .slot = slot,
        .space = space,
        .used_by_active_shader =
            IsResourceBindUsedByShader(draw_details.resource_binds, ResourceBind::BindType::UAV, slot, space),
        .resource_view = BuildResourceViewSummary(resource_view_details),
    });
  }

  std::vector<devkit_draw_summary::ConstantBufferSummary> constant_buffers = {};
  constant_buffers.reserve(draw_details.constants.size());
  for (const auto& [slot_space, buffer_range] : draw_details.constants) {
    const auto slot = slot_space.first;
    const auto space = slot_space.second;
    if (buffer_range.buffer.handle == 0u) continue;
    constant_buffers.push_back(devkit_draw_summary::ConstantBufferSummary{
        .slot = slot,
        .space = space,
        .buffer_handle = FormatHandle(buffer_range.buffer.handle),
        .offset = buffer_range.offset,
        .size = buffer_range.size == UINT64_MAX ? std::nullopt : std::optional<std::uint64_t>(buffer_range.size),
        .full_range = buffer_range.size == UINT64_MAX,
        .used_by_active_shader =
            IsResourceBindUsedByShader(draw_details.resource_binds, ResourceBind::BindType::CBV, slot, space),
    });
  }

  std::vector<devkit_draw_summary::RenderTargetSummary> render_targets = {};
  render_targets.reserve(draw_details.render_targets.size());
  for (const auto& [rtv_index, resource_view_details] : draw_details.render_targets) {
    render_targets.push_back(devkit_draw_summary::RenderTargetSummary{
        .rtv_index = rtv_index,
        .resource_view = BuildResourceViewSummary(resource_view_details),
        .blend = draw_details.blend_desc.has_value()
                     ? std::optional<devkit_draw_summary::BlendAttachmentSummary>(
                           devkit_draw_summary::BlendAttachmentSummary{
                               .rtv_index = rtv_index,
                               .blend_enable = draw_details.blend_desc->blend_enable[rtv_index],
                               .logic_op_enable = draw_details.blend_desc->logic_op_enable[rtv_index],
                               .source_color_blend_factor =
                                   StreamToString(draw_details.blend_desc->source_color_blend_factor[rtv_index]),
                               .dest_color_blend_factor =
                                   StreamToString(draw_details.blend_desc->dest_color_blend_factor[rtv_index]),
                               .color_blend_op = StreamToString(draw_details.blend_desc->color_blend_op[rtv_index]),
                               .source_alpha_blend_factor =
                                   StreamToString(draw_details.blend_desc->source_alpha_blend_factor[rtv_index]),
                               .dest_alpha_blend_factor =
                                   StreamToString(draw_details.blend_desc->dest_alpha_blend_factor[rtv_index]),
                               .alpha_blend_op = StreamToString(draw_details.blend_desc->alpha_blend_op[rtv_index]),
                               .logic_op = StreamToString(draw_details.blend_desc->logic_op[rtv_index]),
                               .render_target_write_mask =
                                   static_cast<uint32_t>(draw_details.blend_desc->render_target_write_mask[rtv_index]),
                               .render_target_write_mask_hex = std::format(
                                   "0x{:X}",
                                   static_cast<uint32_t>(draw_details.blend_desc->render_target_write_mask[rtv_index])),
                           })
                     : std::nullopt,
    });
  }

  std::vector<devkit_draw_summary::PipelineBindSummary> pipelines = {};
  pipelines.reserve(draw_details.pipeline_binds.size());
  for (const auto& pipeline_bind : draw_details.pipeline_binds) {
    std::vector<std::string> shader_hashes = {};
    shader_hashes.reserve(pipeline_bind.shader_hashes.size());
    for (auto shader_hash : pipeline_bind.shader_hashes) {
      shader_hashes.push_back(FormatShaderHash(shader_hash));
    }
    pipelines.push_back(devkit_draw_summary::PipelineBindSummary{
        .pipeline_handle = FormatHandle(pipeline_bind.pipeline.handle),
        .stage = StreamToString(pipeline_bind.pipeline_stage),
        .shader_hashes = std::move(shader_hashes),
        .name = pipeline_bind.name,
    });
  }

  draw_summary.srv_bindings = std::move(srv_bindings);
  draw_summary.uav_bindings = std::move(uav_bindings);
  draw_summary.constant_buffers = std::move(constant_buffers);
  draw_summary.render_targets = std::move(render_targets);
  draw_summary.pipelines = std::move(pipelines);

  if (draw_details.resource_binds.has_value()) {
    std::vector<devkit_draw_summary::ResourceBindSummary> shader_resource_binds = {};
    shader_resource_binds.reserve(draw_details.resource_binds->size());
    for (const auto& resource_bind : draw_details.resource_binds.value()) {
      shader_resource_binds.push_back(devkit_draw_summary::ResourceBindSummary{
          .type = ResourceBindTypeToString(resource_bind.type),
          .slot = resource_bind.slot,
          .space = resource_bind.space,
      });
    }
    draw_summary.shader_resource_binds = std::move(shader_resource_binds);
  }

  if (draw_details.blend_desc.has_value()) {
    std::vector<devkit_draw_summary::BlendAttachmentSummary> attachments = {};
    attachments.reserve(draw_details.render_targets.size());
    for (const auto& [rtv_index, render_target] : draw_details.render_targets) {
      (void)render_target;
      attachments.push_back(devkit_draw_summary::BlendAttachmentSummary{
          .rtv_index = rtv_index,
          .blend_enable = draw_details.blend_desc->blend_enable[rtv_index],
          .logic_op_enable = draw_details.blend_desc->logic_op_enable[rtv_index],
          .source_color_blend_factor =
              StreamToString(draw_details.blend_desc->source_color_blend_factor[rtv_index]),
          .dest_color_blend_factor = StreamToString(draw_details.blend_desc->dest_color_blend_factor[rtv_index]),
          .color_blend_op = StreamToString(draw_details.blend_desc->color_blend_op[rtv_index]),
          .source_alpha_blend_factor =
              StreamToString(draw_details.blend_desc->source_alpha_blend_factor[rtv_index]),
          .dest_alpha_blend_factor = StreamToString(draw_details.blend_desc->dest_alpha_blend_factor[rtv_index]),
          .alpha_blend_op = StreamToString(draw_details.blend_desc->alpha_blend_op[rtv_index]),
          .logic_op = StreamToString(draw_details.blend_desc->logic_op[rtv_index]),
          .render_target_write_mask = static_cast<uint32_t>(draw_details.blend_desc->render_target_write_mask[rtv_index]),
          .render_target_write_mask_hex = std::format(
              "0x{:X}",
              static_cast<uint32_t>(draw_details.blend_desc->render_target_write_mask[rtv_index])),
      });
    }

    draw_summary.blend_state = devkit_draw_summary::BlendStateSummary{
        .alpha_to_coverage_enable = draw_details.blend_desc->alpha_to_coverage_enable,
        .blend_constant = {
            draw_details.blend_desc->blend_constant[0],
            draw_details.blend_desc->blend_constant[1],
            draw_details.blend_desc->blend_constant[2],
            draw_details.blend_desc->blend_constant[3],
        },
        .attachments = std::move(attachments),
    };
  }

  return draw_summary;
}

[[nodiscard]] auto BuildResolveDeviceIndexCallback() {
  return [](const json& arguments) -> uint32_t {
    std::shared_lock list_lock(device_data_list_mutex);
    const auto device_count = device_data_list.size();
    const auto selected_index = device_count == 0u
                                    ? 0u
                                    : std::min<uint32_t>(
                                          device_data_index.load(std::memory_order_relaxed),
                                          static_cast<uint32_t>(device_count - 1u));
    return devkit_device_selection::ResolveRequestedDeviceIndex(arguments, device_count, selected_index);
  };
}

[[nodiscard]] bool EnqueuePendingResourceAnalysisRequest(
    uint32_t device_index,
    const std::shared_ptr<devkit_resource_analysis::PendingRequest>& request) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return false;
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  device_data->pending_resource_analysis_requests.push_back(request);
  return true;
}

void CancelPendingResourceAnalysisRequest(
    uint32_t device_index,
    const std::shared_ptr<devkit_resource_analysis::PendingRequest>& request) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return;
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  std::erase(device_data->pending_resource_analysis_requests, request);
}

[[nodiscard]] bool EnqueuePendingLiveShaderRequest(
    uint32_t device_index,
    const std::shared_ptr<PendingLiveShaderRequest>& request) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return false;
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  device_data->pending_live_shader_requests.push_back(request);
  return true;
}

void CancelPendingLiveShaderRequest(
    uint32_t device_index,
    const std::shared_ptr<PendingLiveShaderRequest>& request) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return;
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  std::erase(device_data->pending_live_shader_requests, request);
}

[[nodiscard]] devkit_shader_summary::TrackedShaderSummary BuildTrackedShaderSummaryForDevice(
    uint32_t device_index,
    uint32_t shader_hash) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    throw std::runtime_error(std::format("Device #{} is not available.", device_index));
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  auto iterator = device_data->shader_details.find(shader_hash);
  if (iterator == device_data->shader_details.end()) {
    throw std::runtime_error(std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index));
  }

  auto* shader_details = &iterator->second;
  GetResourceBindsForShaderDetails(device_data->device, device_data, shader_details);
  GetEntryPointForShaderDetails(device_data->device, device_data, shader_details);

  return BuildTrackedShaderSummary(shader_hash, *shader_details, true);
}

[[nodiscard]] devkit_shader_inspection::TextSection BuildMcpShaderDisassemblySection(
    uint32_t device_index,
    uint32_t shader_hash) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::format("Device #{} is not available.", device_index),
    };
  }
  auto* device_data = device_data_list[device_index];

  std::vector<uint8_t> shader_data = {};
  {
    std::shared_lock device_lock(device_data->mutex);
    auto iterator = device_data->shader_details.find(shader_hash);
    if (iterator == device_data->shader_details.end()) {
      return devkit_shader_inspection::TextSection{
          .available = false,
          .error = std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index),
      };
    }

    auto& disassembly = iterator->second.disassembly;
    if (std::holds_alternative<std::string>(disassembly)) {
      return devkit_shader_inspection::TextSection{
          .available = true,
          .text = std::get<std::string>(disassembly),
      };
    }
    if (std::holds_alternative<std::exception>(disassembly)) {
      return devkit_shader_inspection::TextSection{
          .available = false,
          .error = std::get<std::exception>(disassembly).what(),
      };
    }

    shader_data = iterator->second.shader_data;
  }

  const auto computed_disassembly = [&]() -> ShaderTextResult {
    try {
      if (shader_data.empty()) {
        shader_data = LoadShaderDataForShaderHash(device_data->device, shader_hash);
      }
      return BuildDisassemblyForShaderData(device_data->device, shader_data);
    } catch (const std::exception& e) {
      return e;
    }
  }();

  std::unique_lock device_lock(device_data->mutex);
  auto iterator = device_data->shader_details.find(shader_hash);
  if (iterator == device_data->shader_details.end()) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index),
    };
  }

  auto* shader_details = &iterator->second;
  if (shader_details->shader_data.empty() && !shader_data.empty()) {
    shader_details->shader_data = shader_data;
  }
  if (std::holds_alternative<std::nullopt_t>(shader_details->disassembly)) {
    shader_details->disassembly = computed_disassembly;
  }
  if (std::holds_alternative<std::string>(shader_details->disassembly)) {
    return devkit_shader_inspection::TextSection{
        .available = true,
        .text = std::get<std::string>(shader_details->disassembly),
    };
  }
  if (std::holds_alternative<std::exception>(shader_details->disassembly)) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::get<std::exception>(shader_details->disassembly).what(),
    };
  }

  return devkit_shader_inspection::TextSection{
      .available = false,
      .error = "Disassembly is unavailable for this shader.",
  };
}

[[nodiscard]] devkit_shader_inspection::TextSection BuildMcpShaderDecompilationSection(
    uint32_t device_index,
    uint32_t shader_hash) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::format("Device #{} is not available.", device_index),
    };
  }
  auto* device_data = device_data_list[device_index];

  std::vector<uint8_t> shader_data = {};
  {
    std::shared_lock device_lock(device_data->mutex);
    auto iterator = device_data->shader_details.find(shader_hash);
    if (iterator == device_data->shader_details.end()) {
      return devkit_shader_inspection::TextSection{
          .available = false,
          .error = std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index),
      };
    }

    auto& decompilation = iterator->second.decompilation;
    if (std::holds_alternative<std::string>(decompilation)) {
      return devkit_shader_inspection::TextSection{
          .available = true,
          .text = std::get<std::string>(decompilation),
      };
    }
    if (std::holds_alternative<std::exception>(decompilation)) {
      return devkit_shader_inspection::TextSection{
          .available = false,
          .error = std::get<std::exception>(decompilation).what(),
      };
    }

    shader_data = iterator->second.shader_data;
  }

  const auto computed_sections = [&]() -> ShaderTextSections {
    try {
      if (shader_data.empty()) {
        shader_data = LoadShaderDataForShaderHash(device_data->device, shader_hash);
      }
      return BuildDecompilationForShaderData(device_data->device, shader_data);
    } catch (const std::exception& e) {
      ShaderTextSections sections = {};
      sections.disassembly = e;
      sections.decompilation = e;
      return sections;
    }
  }();

  std::unique_lock device_lock(device_data->mutex);
  auto iterator = device_data->shader_details.find(shader_hash);
  if (iterator == device_data->shader_details.end()) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index),
    };
  }

  auto* shader_details = &iterator->second;
  if (shader_details->shader_data.empty() && !shader_data.empty()) {
    shader_details->shader_data = shader_data;
  }
  if (std::holds_alternative<std::nullopt_t>(shader_details->disassembly)) {
    shader_details->disassembly = computed_sections.disassembly;
  }
  if (std::holds_alternative<std::nullopt_t>(shader_details->decompilation)) {
    shader_details->decompilation = computed_sections.decompilation;
  }
  if (std::holds_alternative<std::string>(shader_details->decompilation)) {
    return devkit_shader_inspection::TextSection{
        .available = true,
        .text = std::get<std::string>(shader_details->decompilation),
    };
  }
  if (std::holds_alternative<std::exception>(shader_details->decompilation)) {
    return devkit_shader_inspection::TextSection{
        .available = false,
        .error = std::get<std::exception>(shader_details->decompilation).what(),
    };
  }

  return devkit_shader_inspection::TextSection{
      .available = false,
      .error = "Decompilation is unavailable for this shader.",
  };
}

struct LoadedDiskShaderResult {
  uint32_t shader_hash = 0u;
  std::filesystem::path file_path;
  bool removed = false;
  bool compilation_ok = false;
  bool activated = false;
};

std::vector<LoadedDiskShaderResult> LoadDiskShaders(reshade::api::device* device, DeviceData* data, bool activate);
std::vector<LoadedDiskShaderResult> ApplyCompiledDiskShaders(
    reshade::api::device* device, DeviceData* data, bool activate,
    const std::unordered_map<uint32_t, renodx::utils::shader::compiler::watcher::CustomShader>& custom_shaders);

[[nodiscard]] ToolResult BuildLoadLiveShadersResult(
    uint32_t device_index,
    const std::vector<LoadedDiskShaderResult>& results) {
  json shader_results = json::array();
  size_t activated_count = 0u;
  for (const auto& result : results) {
    if (result.activated) {
      activated_count += 1u;
    }
    shader_results.push_back(devkit_draw_summary::LoadedDiskShaderSummary{
        .hash = FormatShaderHash(result.shader_hash),
        .hash_value = result.shader_hash,
        .path = result.file_path.string(),
        .removed = result.removed,
        .compilation_ok = result.compilation_ok,
        .activated = result.activated,
    });
  }

  const auto effective_directory = GetEffectiveLiveDirectory(renodx::utils::shader::compiler::watcher::GetLivePath());
  auto text = results.empty()
                  ? std::format("No live shaders were loaded from '{}'.", effective_directory.string())
                  : std::format(
                        "Loaded {} live shader file(s) from '{}' for device #{} ({} activated).",
                        results.size(),
                        effective_directory.string(),
                        device_index,
                        activated_count);

  return ToolResult{
      .text = std::move(text),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"effectiveDirectory", effective_directory.string()},
          {"loadedCount", results.size()},
          {"activatedCount", activated_count},
          {"shaders", std::move(shader_results)},
      },
  };
}

[[nodiscard]] ToolResult BuildUnloadLiveShadersResult(uint32_t device_index, size_t reset_count) {
  return ToolResult{
      .text = std::format("Removed live shader replacements from device #{}.", device_index),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"resetSourceCount", reset_count},
      },
  };
}

[[nodiscard]] ToolResult DumpTrackedShaderForMcp(
    uint32_t device_index,
    uint32_t shader_hash,
    const std::optional<std::string>& output_path) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  auto* device_data = device_data_list[device_index];

  std::unique_lock device_lock(device_data->mutex);
  auto iterator = device_data->shader_details.find(shader_hash);
  if (iterator == device_data->shader_details.end()) {
    const auto error =
        std::format("Shader {} is not tracked on device #{}.", FormatShaderHash(shader_hash), device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* shader_details = &iterator->second;

  std::filesystem::path dump_path = {};
  try {
    EnsureShaderDataForShaderDetails(device_data->device, shader_details);
    if (output_path.has_value() && !output_path->empty()) {
      dump_path = std::filesystem::path(*output_path).lexically_normal();
      if (dump_path.has_parent_path()) {
        std::filesystem::create_directories(dump_path.parent_path());
      }
      renodx::utils::path::WriteBinaryFile(dump_path, shader_details->shader_data);
    } else {
      dump_path = renodx::utils::shader::dump::GetShaderDumpPath(
          shader_hash,
          shader_details->shader_data,
          shader_details->shader_type,
          "",
          device_data->device->get_api());
      renodx::utils::shader::dump::DumpShader(
          shader_hash,
          shader_details->shader_data,
          shader_details->shader_type,
          "",
          device_data->device->get_api());
    }
  } catch (const std::exception& exception) {
    const auto error = std::string(exception.what());
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  json shader_json = BuildTrackedShaderSummary(shader_hash, *shader_details, true);
  shader_json["dumpPath"] = dump_path.string();

  return ToolResult{
      .text = std::format(
          "Dumped shader {} from device #{} to '{}'.",
          FormatShaderHash(shader_hash),
          device_index,
          dump_path.string()),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"shader", std::move(shader_json)},
          {"outputPath", dump_path.string()},
      },
  };
}

[[nodiscard]] ToolResult SetLiveShaderPathForMcp(const std::optional<std::string>& live_path) {
  if (live_path.has_value()) {
    renodx::utils::shader::compiler::watcher::SetLivePath(*live_path);
  }

  const auto configured_path = renodx::utils::shader::compiler::watcher::GetLivePath();
  const auto effective_directory = GetEffectiveLiveDirectory(configured_path);
  const auto boot_directory = GetEffectiveBootDirectory(configured_path);
  const auto dump_directory = renodx::utils::path::GetDumpOutputPath();
  EnsureDevkitOutputDirectories(configured_path);
  const auto boot_cache_entry_count = ReloadBootTextureCache(configured_path);
  if (boot_cache_entry_count > 0u) {
    renodx::utils::resource::replace::SetEnabled(true);
  }

  return ToolResult{
      .text = live_path.has_value()
                  ? std::format("Set the live shader directory to '{}'.", effective_directory.string())
                  : std::format("The live shader directory is '{}'.", effective_directory.string()),
      .structured_content = json{
          {"configuredPath", configured_path},
          {"devkitRoot", GetEffectiveDevkitRootDirectory(configured_path).string()},
          {"effectiveDirectory", effective_directory.string()},
          {"textureReplaceMode", "boot_create"},
          {"bootDirectory", boot_directory.string()},
          {"dumpDirectory", dump_directory.string()},
          {"bootCacheEntryCount", boot_cache_entry_count},
      },
  };
}

[[nodiscard]] ToolResult LoadLiveShadersForMcp(
  uint32_t device_index,
  std::optional<uint32_t> shader_hash = std::nullopt,
  const std::optional<std::string>& file_path = std::nullopt) {
  {
    std::shared_lock list_lock(device_data_list_mutex);
    if (device_index >= device_data_list.size()) {
      const auto error = std::format("Device #{} is not available.", device_index);
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }
  }

  auto request = std::make_shared<PendingLiveShaderRequest>();
  request->operation = PendingLiveShaderRequest::Operation::LOAD;
  if (shader_hash.has_value()) {
    request->operation = PendingLiveShaderRequest::Operation::RELOAD_ONE;
    request->shader_hash = *shader_hash;
    request->file_path = file_path;
  }
  if (!EnqueuePendingLiveShaderRequest(device_index, request)) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  {
    std::unique_lock request_lock(request->mutex);
    if (!request->cv.wait_for(request_lock, std::chrono::seconds(15), [&request]() { return request->completed || request->started; })) {
      request->canceled = true;
      request_lock.unlock();
      CancelPendingLiveShaderRequest(device_index, request);
      return ToolResult{
          .text = "Timed out waiting for the next present to process the live shader load request.",
          .structured_content = json{
              {"error", "Timed out waiting for the next present to process the live shader load request."},
          },
          .is_error = true,
      };
    }

    if (!request->completed) {
      request->cv.wait(request_lock, [&request]() { return request->completed; });
    }
  }

  if (!request->result.has_value()) {
    return ToolResult{
        .text = "The live shader load request completed without a result.",
        .structured_content = json{
            {"error", "The live shader load request completed without a result."},
        },
        .is_error = true,
    };
  }

  return request->result.value();
}

[[nodiscard]] ToolResult UnloadLiveShadersForMcp(uint32_t device_index) {
  {
    std::shared_lock list_lock(device_data_list_mutex);
    if (device_index >= device_data_list.size()) {
      const auto error = std::format("Device #{} is not available.", device_index);
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }
  }

  auto request = std::make_shared<PendingLiveShaderRequest>();
  request->operation = PendingLiveShaderRequest::Operation::UNLOAD;
  if (!EnqueuePendingLiveShaderRequest(device_index, request)) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  {
    std::unique_lock request_lock(request->mutex);
    if (!request->cv.wait_for(request_lock, std::chrono::seconds(15), [&request]() { return request->completed || request->started; })) {
      request->canceled = true;
      request_lock.unlock();
      CancelPendingLiveShaderRequest(device_index, request);
      return ToolResult{
          .text = "Timed out waiting for the next present to process the live shader unload request.",
          .structured_content = json{
              {"error", "Timed out waiting for the next present to process the live shader unload request."},
          },
          .is_error = true,
      };
    }

    if (!request->completed) {
      request->cv.wait(request_lock, [&request]() { return request->completed; });
    }
  }

  if (!request->result.has_value()) {
    return ToolResult{
        .text = "The live shader unload request completed without a result.",
        .structured_content = json{
            {"error", "The live shader unload request completed without a result."},
        },
        .is_error = true,
    };
  }

  return request->result.value();
}

[[nodiscard]] ToolResult SetResourceCloneForMcp(uint32_t device_index, std::uint64_t resource_handle, bool enabled) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  auto* device_data = device_data_list[device_index];

  const auto resource = reshade::api::resource{resource_handle};
  auto* info = TryGetTrackedResourceInfo(resource);
  if (info == nullptr) {
    const auto error = std::format("Resource {} is not tracked.", FormatHandle(resource_handle));
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  if (info->device != device_data->device) {
    const auto error = std::format("Resource {} belongs to a different device.", FormatHandle(resource_handle));
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto before = devkit_resource_clone::TrackedResourceSummary(*info);
  if (const auto* blocked_reason = GetResourceCloneToggleBlockedReason(device_data->device, info, enabled, &devkit_resource_clone_target); blocked_reason != nullptr) {
    return ToolResult{
        .text = blocked_reason,
        .structured_content = json{
            {"deviceIndex", device_index},
            {"requestedEnabled", enabled},
            {"before", before},
        },
        .is_error = true,
    };
  }

  const auto changed = SetResourceCloneHotSwapState(device_data->device, resource, enabled, &devkit_resource_clone_target);
  auto* updated_info = TryGetTrackedResourceInfo(resource);
  if (updated_info == nullptr) {
    const auto error = std::format("Resource {} is no longer tracked.", FormatHandle(resource_handle));
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto after = devkit_resource_clone::TrackedResourceSummary(*updated_info);
  const auto text = std::format(
      "Clone hotswap for resource {} is {} on device #{}.",
      FormatHandle(resource_handle),
      enabled ? "enabled" : "disabled",
      device_index);

  return ToolResult{
      .text = text,
      .structured_content = json{
          {"deviceIndex", device_index},
          {"requestedEnabled", enabled},
          {"changed", changed},
          {"before", before},
          {"after", after},
      },
  };
}

[[nodiscard]] ToolResult SetTextureReplaceEnabledForMcp(bool enabled) {
  renodx::utils::resource::replace::SetEnabled(enabled);
  return ToolResult{
      .text = enabled
                  ? "Enabled devkit boot/create texture replacement interception."
                  : "Disabled devkit boot/create texture replacement interception.",
      .structured_content = json{
          {"enabled", renodx::utils::resource::replace::IsEnabled()},
          {"providerConfigured", renodx::utils::resource::replace::HasProvider()},
          {"textureReplaceMode", "boot_create"},
          {"liveDirectory", GetEffectiveLiveDirectory(renodx::utils::shader::compiler::watcher::GetLivePath()).string()},
          {"bootDirectory", GetEffectiveBootDirectory(renodx::utils::shader::compiler::watcher::GetLivePath()).string()},
          {"bootCacheEntryCount", GetBootTextureCacheEntryCount()},
      },
  };
}

[[nodiscard]] ToolResult ReloadBootTextureCacheForMcp() {
  const auto configured_path = renodx::utils::shader::compiler::watcher::GetLivePath();
  const auto boot_directory = GetEffectiveBootDirectory(configured_path);
  EnsureDevkitOutputDirectories(configured_path);
  const auto boot_cache_entry_count = ReloadBootTextureCache(configured_path);
  if (boot_cache_entry_count > 0u) {
    renodx::utils::resource::replace::SetEnabled(true);
  }

  return ToolResult{
      .text = std::format(
          "Reloaded {} boot/create texture replacement(s) from '{}'.",
          boot_cache_entry_count,
          boot_directory.string()),
      .structured_content = json{
          {"enabled", renodx::utils::resource::replace::IsEnabled()},
          {"providerConfigured", renodx::utils::resource::replace::HasProvider()},
          {"textureReplaceMode", "boot_create"},
          {"liveDirectory", GetEffectiveLiveDirectory(configured_path).string()},
          {"bootDirectory", boot_directory.string()},
          {"bootCacheEntryCount", boot_cache_entry_count},
      },
  };
}

[[nodiscard]] ToolResult ReplaceTrackedResourceWithFileForMcp(
    uint32_t device_index,
    const std::optional<std::uint64_t>& resource_view_handle,
    const std::optional<std::uint64_t>& resource_handle,
    const std::filesystem::path& path) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  renodx::utils::resource::ResourceInfo* info = nullptr;
  std::optional<std::uint64_t> resolved_resource_view_handle = std::nullopt;
  if (resource_view_handle.has_value()) {
    reshade::api::resource original_resource = {0u};
    bool destroyed = false;
    reshade::api::device* view_device = nullptr;
    const auto found_view_info = renodx::utils::resource::GetResourceViewInfo(reshade::api::resource_view{resource_view_handle.value()}, [&](const renodx::utils::resource::ResourceViewInfo& view_info) {
      original_resource = view_info.original_resource;
      destroyed = view_info.destroyed;
      view_device = view_info.device;
    });
    if (!found_view_info || destroyed) {
      const auto error = std::format("resourceViewHandle {} is not currently tracked.", FormatHandle(resource_view_handle.value()));
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }
    if (view_device != device) {
      const auto* const error = "resourceViewHandle does not belong to the selected device.";
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }
    info = TryGetTrackedResourceInfo(original_resource);
    resolved_resource_view_handle = resource_view_handle;
  } else if (resource_handle.has_value()) {
    info = TryGetTrackedResourceInfo(reshade::api::resource{resource_handle.value()});
  }

  if (info == nullptr) {
    const auto* const error = "The selected resource is not currently tracked.";
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  if (info->device != device) {
    const auto* const error = "The selected resource belongs to a different device.";
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  const auto* blocked_reason = GetResourceCloneToggleBlockedReason(device, info, true, &devkit_texture_file_clone_target);
  if (blocked_reason != nullptr) {
    return ToolResult{
        .text = blocked_reason,
        .structured_content = json{{"error", blocked_reason}},
        .is_error = true,
    };
  }

  std::uint32_t png_width = 0u;
  std::uint32_t png_height = 0u;
  std::vector<std::uint8_t> rgba_pixels = {};
  if (!renodx::utils::png::ReadRgba8(path, png_width, png_height, rgba_pixels)) {
    const auto error = std::format("Failed to read PNG '{}'.", path.string());
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  if (png_width != info->desc.texture.width || png_height != info->desc.texture.height) {
    const auto error = std::format(
        "PNG dimensions {}x{} do not match resource dimensions {}x{}.",
        png_width,
        png_height,
        info->desc.texture.width,
        info->desc.texture.height);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  const auto before = devkit_resource_clone::TrackedResourceSummary(*info);
  (void)SetResourceCloneHotSwapState(device, info->resource, true, &devkit_texture_file_clone_target);
  const auto clone = renodx::utils::resource::upgrade::GetResourceClone(info->resource);
  auto* updated_info = TryGetTrackedResourceInfo(info->resource);
  if (clone.handle == 0u || updated_info == nullptr || updated_info->clone.handle == 0u) {
    const auto* const error = "Failed to create a clone resource for file replacement.";
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  reshade::api::subresource_data data = {
      .data = rgba_pixels.data(),
      .row_pitch = png_width * 4u,
      .slice_pitch = png_width * png_height * 4u,
  };
  device->update_texture_region(data, clone, 0u, nullptr);

  const auto after = devkit_resource_clone::TrackedResourceSummary(*updated_info);
  return ToolResult{
      .text = std::format(
          "Uploaded '{}' into clone {} for resource {} on device #{}.",
          path.string(),
          FormatHandle(clone.handle),
          FormatHandle(info->resource.handle),
          device_index),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"path", path.string()},
          {"resourceHandle", FormatHandle(info->resource.handle)},
          {"resourceViewHandle", resolved_resource_view_handle.has_value() ? json(FormatHandle(resolved_resource_view_handle.value())) : json(nullptr)},
          {"cloneHandle", FormatHandle(clone.handle)},
          {"before", before},
          {"after", after},
      },
  };
}

[[nodiscard]] ToolResult SetTextureReplaceRulesForMcp(
    uint32_t device_index,
    const std::vector<renodx::utils::resource::replace::ResourceReplaceRule>& rules) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  if (!renodx::utils::resource::replace::SetRules(device, std::span<const renodx::utils::resource::replace::ResourceReplaceRule>(rules))) {
    const auto error = std::format("Failed to update texture replace rules for device #{}.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }
  renodx::utils::resource::replace::ResetStats(device);
  return ToolResult{
      .text = std::format("Set {} texture replace rule(s) for device #{}.", rules.size(), device_index),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"ruleCount", rules.size()},
      },
  };
}

[[nodiscard]] ToolResult GetTextureReplaceStateForMcp(uint32_t device_index) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  const auto stats = renodx::utils::resource::replace::GetStats(device);
  const auto rules = renodx::utils::resource::replace::GetRules(device);
  const auto observations = renodx::utils::resource::replace::GetObservations(device);
  json rules_json = json::array();
  for (const auto& rule : rules) {
    rules_json.push_back(devkit_texture_replace::RuleToJson(rule));
  }

  return ToolResult{
      .text = std::format(
          "Boot/create texture replace is {} on device #{} ({} rule(s), {} observation(s), {} replacement(s) applied, {} cached boot image(s)).",
          renodx::utils::resource::replace::IsEnabled() ? "enabled" : "disabled",
          device_index,
          rules.size(),
          observations.size(),
          stats.replacements_applied,
          GetBootTextureCacheEntryCount()),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"enabled", renodx::utils::resource::replace::IsEnabled()},
          {"providerConfigured", renodx::utils::resource::replace::HasProvider()},
          {"textureReplaceMode", "boot_create"},
          {"liveDirectory", GetEffectiveLiveDirectory(renodx::utils::shader::compiler::watcher::GetLivePath()).string()},
          {"bootDirectory", GetEffectiveBootDirectory(renodx::utils::shader::compiler::watcher::GetLivePath()).string()},
          {"bootCacheEntryCount", GetBootTextureCacheEntryCount()},
          {"observationCount", observations.size()},
          {"rules", std::move(rules_json)},
          {"stats",
           {
               {"createHits", stats.create_hits},
               {"updateHits", stats.update_hits},
               {"copyTextureHits", stats.copy_texture_hits},
               {"copyBufferHits", stats.copy_buffer_hits},
               {"mapHits", stats.map_hits},
               {"replacementsApplied", stats.replacements_applied},
           }},
      },
  };
}

[[nodiscard]] ToolResult ListTextureReplaceObservationsForMcp(
    uint32_t device_index,
    std::uint32_t limit,
    std::uint32_t offset) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  const auto observations = renodx::utils::resource::replace::GetObservations(device);
  const auto safe_offset = std::min<std::size_t>(offset, observations.size());
  const auto safe_limit = std::max<std::size_t>(1u, limit);
  const auto end_index = std::min<std::size_t>(safe_offset + safe_limit, observations.size());
  const auto boot_directory = GetEffectiveBootDirectory(renodx::utils::shader::compiler::watcher::GetLivePath());

  json entries = json::array();
  for (std::size_t i = safe_offset; i < end_index; ++i) {
    const auto& item = observations[i];
    const bool can_use_boot_png = CanUsePngTextureReplacement(item.format, item.depth_or_layers);
    const auto boot_file_name = can_use_boot_png
                                    ? BuildTextureReplacementFileName(
                                          StreamToString(item.format),
                                          item.width,
                                          item.height,
                                          item.crc32)
                                    : std::string();
    const auto boot_path = can_use_boot_png
                               ? BuildTextureReplacementPath(
                                     boot_directory,
                                     StreamToString(item.format),
                                     item.width,
                                     item.height,
                                     item.crc32)
                               : std::filesystem::path();
    entries.push_back(json{
        {"index", i},
        {"uploadPath", std::string(renodx::utils::resource::replace::UploadPathName(item.upload_path))},
        {"subresource", item.subresource},
        {"crc32", std::format("0x{:08X}", item.crc32)},
        {"crc32Value", item.crc32},
        {"sourceHeap", item.has_source_heap ? json(std::string(renodx::utils::resource::replace::MemoryHeapName(item.source_heap))) : json()},
        {"sourceHeapValue", item.has_source_heap ? json(static_cast<std::uint32_t>(item.source_heap)) : json()},
        {"format", StreamToString(item.format)},
        {"formatValue", static_cast<std::uint32_t>(item.format)},
        {"width", item.width},
        {"height", item.height},
        {"depthOrLayers", item.depth_or_layers},
        {"rowPitch", item.row_pitch},
        {"slicePitch", item.slice_pitch},
        {"sourceSize", item.source_size},
        {"hitCount", item.hit_count},
        {"replacementCount", item.replacement_count},
        {"lastSourceHandle", FormatHandle(item.last_source_handle)},
        {"lastDestinationHandle", FormatHandle(item.last_destination_handle)},
        {"bootCompatible", can_use_boot_png},
        {"bootFileName", can_use_boot_png ? json(boot_file_name) : json()},
        {"bootPath", can_use_boot_png ? json(boot_path.string()) : json()},
        {"hasSample", item.has_sample},
    });
  }

  return ToolResult{
      .text = std::format(
          "Listed {} texture observation(s) for device #{} (offset {}, total {}).",
          entries.size(),
          device_index,
          safe_offset,
          observations.size()),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"total", observations.size()},
          {"offset", safe_offset},
          {"limit", safe_limit},
          {"items", std::move(entries)},
      },
  };
}

[[nodiscard]] ToolResult ClearTextureReplaceObservationsForMcp(uint32_t device_index) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  renodx::utils::resource::replace::ClearObservations(device);
  renodx::utils::resource::replace::ResetStats(device);
  return ToolResult{
      .text = std::format("Cleared texture replace observations for device #{}.", device_index),
      .structured_content = json{
          {"deviceIndex", device_index},
      },
  };
}

[[nodiscard]] ToolResult DumpTextureReplaceObservationForMcp(
    uint32_t device_index,
    std::uint32_t observation_index,
    const std::filesystem::path& output_path) {
  std::shared_lock list_lock(device_data_list_mutex);
  if (device_index >= device_data_list.size()) {
    const auto error = std::format("Device #{} is not available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  auto* device_data = device_data_list[device_index];
  auto* device = device_data->device;
  if (device == nullptr) {
    const auto error = std::format("Device #{} is no longer available.", device_index);
    return ToolResult{
        .text = error,
        .structured_content = json{{"error", error}},
        .is_error = true,
    };
  }

  std::string dump_error = {};
  auto target_path = output_path;
  std::error_code directory_error = {};
  if (!target_path.has_filename() || std::filesystem::is_directory(target_path, directory_error)) {
    const auto observations = renodx::utils::resource::replace::GetObservations(device);
    if (observation_index >= observations.size()) {
      const auto error = std::format("Observation index {} is out of range.", observation_index);
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }
    const auto& observation = observations[observation_index];
    if (!CanUsePngTextureReplacement(observation.format, observation.depth_or_layers)) {
      const auto* const error = "This observation is not compatible with boot PNG texture replacement.";
      return ToolResult{
          .text = error,
          .structured_content = json{{"error", error}},
          .is_error = true,
      };
    }

    target_path = BuildTextureReplacementPath(
        target_path,
        StreamToString(observation.format),
        observation.width,
        observation.height,
        observation.crc32);
  }

  if (!renodx::utils::resource::replace::DumpObservationToFile(
          device,
          static_cast<std::size_t>(observation_index),
          target_path,
          &dump_error)) {
    return ToolResult{
        .text = dump_error.empty() ? "Failed to dump texture observation." : dump_error,
        .structured_content = json{{"error", dump_error.empty() ? "Failed to dump texture observation." : dump_error}},
        .is_error = true,
    };
  }

  return ToolResult{
      .text = std::format(
          "Dumped texture observation #{} from device #{} to '{}'.",
          observation_index,
          device_index,
          target_path.string()),
      .structured_content = json{
          {"deviceIndex", device_index},
          {"observationIndex", observation_index},
          {"requestedOutputPath", output_path.string()},
          {"outputPath", target_path.string()},
      },
  };
}

void ProcessPendingLiveShaderRequests(
    const std::deque<std::shared_ptr<PendingLiveShaderRequest>>& requests,
    uint32_t device_index,
    DeviceData* device_data) {
  for (const auto& request : requests) {
    {
      std::scoped_lock request_lock(request->mutex);
      if (request->completed || request->canceled) {
        request->completed = true;
        request->cv.notify_all();
        continue;
      }
      request->started = true;
    }
    request->cv.notify_all();

    ToolResult result = {
        .text = "Unknown live shader request.",
        .structured_content = json{
            {"error", "Unknown live shader request."},
        },
        .is_error = true,
    };

    try {
      switch (request->operation) {
        case PendingLiveShaderRequest::Operation::LOAD: {
          setting_live_reload = false;
          std::vector<LoadedDiskShaderResult> load_results = {};
          {
            std::unique_lock device_lock(device_data->mutex);
            load_results = LoadDiskShaders(device_data->device, device_data, true);
          }
          result = BuildLoadLiveShadersResult(device_index, load_results);
          break;
        }
        case PendingLiveShaderRequest::Operation::RELOAD_ONE: {
          std::unique_lock device_lock(device_data->mutex);
          const auto iterator = device_data->shader_details.find(request->shader_hash);
          if (iterator == device_data->shader_details.end()) {
            throw std::runtime_error("The requested shader is not tracked on this device.");
          }
          std::filesystem::path file_path;
          if (request->file_path.has_value()) {
            file_path = *request->file_path;
            if (!file_path.is_absolute()) {
              throw std::runtime_error("The shader path must be absolute.");
            }
          } else if (iterator->second.disk_shader.has_value()) {
            file_path = iterator->second.disk_shader->file_path;
          } else {
            throw std::runtime_error("No disk file is associated with this shader; supply path.");
          }
          if (!std::filesystem::is_regular_file(file_path)) {
            throw std::runtime_error(std::format("Shader file '{}' does not exist.", file_path.string()));
          }
          auto compiled = renodx::utils::shader::compiler::watcher::CompileShaderFile(
            file_path, request->shader_hash, device_data->device->get_api());
          if (!compiled.has_value()) {
            throw std::runtime_error("Unsupported shader filename or target.");
          }
          if (!compiled->IsCompilationOK()) {
            throw std::runtime_error(compiled->GetCompilationException().what());
          }
          const auto results = ApplyCompiledDiskShaders(
              device_data->device, device_data, true, {{request->shader_hash, std::move(*compiled)}});
          result = BuildLoadLiveShadersResult(device_index, results);
          result.text = std::format("Reloaded shader 0x{:08X} from '{}'.", request->shader_hash, file_path.string());
          break;
        }
        case PendingLiveShaderRequest::Operation::UNLOAD: {
          size_t reset_count = 0u;
          {
            std::unique_lock device_lock(device_data->mutex);
            for (auto& [shader_hash, shader_details] : device_data->shader_details) {
              (void)shader_hash;
              if (shader_details.shader_source == ShaderDetails::ShaderSource::DISK_SHADER) {
                shader_details.shader_source = ShaderDetails::ShaderSource::ORIGINAL_SHADER;
                reset_count += 1u;
              }
            }
            renodx::utils::shader::RemoveRuntimeReplacements(device_data->device);
          }
          setting_live_reload = false;
          (void)renodx::utils::shader::compiler::watcher::CompileSync();
          result = BuildUnloadLiveShadersResult(device_index, reset_count);
          break;
        }
        default:
          break;
      }
    } catch (const std::exception& exception) {
      result = ToolResult{
          .text = exception.what(),
          .structured_content = json{
              {"error", exception.what()},
          },
          .is_error = true,
      };
    } catch (...) {
      result = ToolResult{
          .text = "Unhandled live shader request failure.",
          .structured_content = json{
              {"error", "Unhandled live shader request failure."},
          },
          .is_error = true,
      };
    }

    {
      std::scoped_lock request_lock(request->mutex);
      request->result = std::move(result);
      request->completed = true;
    }
    request->cv.notify_all();
  }
}

[[nodiscard]] devkit_snapshot_tools::ToolContext BuildSnapshotToolsContext() {
  return devkit_snapshot_tools::ToolContext{
      .get_device_count = []() {
        std::shared_lock list_lock(device_data_list_mutex);
        return device_data_list.size(); },
      .get_selected_device_index = []() { return device_data_index.load(std::memory_order_relaxed); },
      .set_selected_device_index = [](uint32_t device_index) { device_data_index.store(device_index, std::memory_order_relaxed); },
      .get_pipe_name = []() { return NarrowAscii(devkit_mcp_session->server.GetPipeName()); },
      .is_connected = []() { return devkit_mcp_session->server.IsConnected(); },
      .has_active_snapshot = []() { return snapshot_device != nullptr; },
      .has_queued_snapshot = []() { return snapshot_queued_device != nullptr; },
      .is_snapshot_active = [](uint32_t device_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) return false;
        return snapshot_device == device_data_list[device_index]->device; },
      .is_snapshot_queued = [](uint32_t device_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) return false;
        return snapshot_queued_device == device_data_list[device_index]->device; },
      .build_device_summary = [](uint32_t device_index, bool is_selected) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) {
          throw std::runtime_error(std::format("Device #{} is not available.", device_index));
        }
        return BuildDeviceSummary(device_index, device_data_list[device_index], is_selected); },
      .list_shaders = [](uint32_t device_index, const std::optional<std::string>& stage_filter) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) return std::vector<devkit_shader_summary::TrackedShaderSummary>{};
        auto* device_data = device_data_list[device_index];

        std::shared_lock device_lock(device_data->mutex);
        struct ShaderSummaryEntry {
          uint32_t shader_hash = 0u;
          devkit_shader_summary::TrackedShaderSummary payload;
        };

        std::vector<ShaderSummaryEntry> entries = {};
        entries.reserve(device_data->shader_details.size());
        for (const auto& [shader_hash, shader_details] : device_data->shader_details) {
          const auto stage_name = StreamToString(shader_details.shader_type);
          if (stage_filter.has_value() && *stage_filter != stage_name) continue;

          entries.push_back(ShaderSummaryEntry{
              .shader_hash = shader_hash,
              .payload = BuildTrackedShaderSummary(shader_hash, shader_details),
          });
        }

        std::ranges::sort(entries, [](const ShaderSummaryEntry& lhs, const ShaderSummaryEntry& rhs) {
          return lhs.shader_hash < rhs.shader_hash;
        });

        std::vector<devkit_shader_summary::TrackedShaderSummary> result;
        result.reserve(entries.size());
        for (auto& entry : entries) {
          result.push_back(entry.payload);
        }
        return result; },
      .list_draws = [](uint32_t device_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) return std::vector<devkit_draw_summary::DrawSummary>{};
        auto* device_data = device_data_list[device_index];

        std::shared_lock device_lock(device_data->mutex);
        std::vector<devkit_draw_summary::DrawSummary> draws;
        draws.reserve(device_data->draw_details_list.size());
        for (size_t index = 0; index < device_data->draw_details_list.size(); ++index) {
          draws.push_back(BuildDrawSummary(index, device_data->draw_details_list[index], false));
        }
        return draws; },
      .get_draw = [](uint32_t device_index, uint32_t draw_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) {
          throw std::runtime_error(std::format("Device #{} is not available.", device_index));
        }
        auto* device_data = device_data_list[device_index];

        std::shared_lock device_lock(device_data->mutex);
        if (draw_index >= device_data->draw_details_list.size()) {
          throw std::runtime_error(std::format("drawIndex {} is out of range.", draw_index));
        }

        return BuildDrawSummary(draw_index, device_data->draw_details_list[draw_index], true); },
      .build_snapshot_summary = [](uint32_t device_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) {
          throw std::runtime_error(std::format("Device #{} is not available.", device_index));
        }
        auto* device_data = device_data_list[device_index];

        std::shared_lock device_lock(device_data->mutex);
        auto* device = device_data->device;
        return renodx::addons::devkit::mcp::snapshot_summary::SnapshotSummary{
            .device_index = device_index,
            .snapshot_generation = device_data->snapshot_generation,
            .snapshot_queued = snapshot_queued_device == device,
            .snapshot_active = snapshot_device == device,
            .captured_draws = device_data->draw_details_list.size(),
            .tracked_shaders = device_data->shader_details.size(),
            .resource_usage_entries = device_data->resource_usage_by_handle.size(),
            .shader_usage_entries = device_data->shader_draw_indexes.size(),
            .snapshot_rows = device_data->snapshot_rows.size(),
            .snapshot_rows_valid = device_data->snapshot_rows_valid,
        }; },
      .get_resource_history = [](uint32_t device_index, uint64_t resource_handle) {
        using renodx::addons::devkit::mcp::resource_history::Event;
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) {
          throw std::runtime_error(std::format("Device #{} is not available.", device_index));
        }
        auto* data = device_data_list[device_index];
        std::shared_lock device_lock(data->mutex);
        std::vector<Event> events;
        for (std::size_t index = 0u; index < data->draw_details_list.size(); ++index) {
          const auto& draw = data->draw_details_list[index];
          std::optional<devkit_draw_summary::DrawSummary> summary;
          const auto get_summary = [&]() -> const devkit_draw_summary::DrawSummary& {
            if (!summary.has_value()) {
              summary = BuildDrawSummary(index, draw, false);
            }
            return *summary;
          };
          const auto add_event = [&](std::string binding, std::string access,
                                     const ResourceViewDetails* view, json metadata,
                                     std::optional<uint32_t> slot = std::nullopt,
                                     std::optional<uint32_t> space = std::nullopt,
                                     bool used = false) {
            const auto& row = get_summary();
            metadata["commandListHandle"] = row.command_list_handle ? json(*row.command_list_handle) : json(nullptr);
            metadata["commandQueueHandle"] = row.command_queue_handle ? json(*row.command_queue_handle) : json(nullptr);
            metadata["submissionOrder"] = draw.submission_order;
            metadata["commandListDrawIndex"] = draw.cmd_list_draw_index;
            metadata["commandListRecordingId"] = draw.command_list_recording_id;
            metadata["recordSequence"] = draw.record_sequence;
            if (view != nullptr && !metadata.contains("resourceView")) {
              metadata["resourceView"] = BuildResourceViewSummary(*view);
            }
            events.push_back({
                .draw_index = index,
                .method = row.method,
                .binding = std::move(binding),
                .access = std::move(access),
                .slot = slot,
                .space = space,
                .resource_view_handle = (view == nullptr ? std::nullopt
                                                         : std::optional<std::string>(FormatHandle(view->resource_view.handle))),
                .used_by_active_shader = used,
                .shader_hashes = row.shader_hashes,
                .metadata = std::move(metadata),
            });
          };
          for (const auto& [slot_space, view] : draw.srv_binds) {
            if (view.resource.handle != resource_handle) continue;
            const auto& [slot, space] = slot_space;
            const bool used = IsResourceBindUsedByShader(draw.resource_binds, ResourceBind::BindType::SRV, slot, space);
            if (draw.resource_binds.has_value() && !used) continue;
            add_event("SRV", "read", &view, json::object(), slot, space, used);
          }
          for (const auto& [slot_space, view] : draw.uav_binds) {
            if (view.resource.handle != resource_handle) continue;
            const auto& [slot, space] = slot_space;
            const bool used = IsResourceBindUsedByShader(draw.resource_binds, ResourceBind::BindType::UAV, slot, space);
            if (draw.resource_binds.has_value() && !used) continue;
            add_event("UAV", "readWrite", &view, json::object(), slot, space, used);
          }
          for (const auto& [slot, view] : draw.render_targets) {
            if (view.resource.handle == resource_handle) {
              add_event("RTV", "write", &view, json::object(), slot);
            }
          }
          if (draw.depth_stencil.has_value() && draw.depth_stencil->resource.handle == resource_handle) {
            const auto& row = get_summary();
            json metadata = {{"resourceView", *row.depth_stencil}};
            std::string access = "attachment";
            if (!draw.depth_clear.is_null()) {
              metadata["clear"] = draw.depth_clear;
              metadata["accessScope"] = "depthStencil";
              access = "write";
            } else if (row.depth_state.has_value()) {
              metadata["depthState"] = *row.depth_state;
              metadata["accessScope"] = "depth";
              const auto& depth = *row.depth_state;
              if (depth.depth_enable == false) {
                access = "none";
              } else if (depth.depth_enable == true && depth.depth_write_enable == false) {
                access = "read";
              } else if (depth.depth_enable == true && depth.depth_write_enable == true) {
                access = "readWrite";
              }
            }
            add_event("DSV", std::move(access), &*draw.depth_stencil, std::move(metadata));
          }
          if (draw.copy_source.handle == resource_handle) {
            add_event("CopySource", "read", nullptr, {{"destinationHandle", FormatHandle(draw.copy_destination.handle)}, {"copyRegion", draw.copy_region}});
          }
          if (draw.copy_destination.handle == resource_handle) {
            add_event("CopyDestination", "write", nullptr, {{"sourceHandle", FormatHandle(draw.copy_source.handle)}, {"copyRegion", draw.copy_region}});
          }
        }
        return events;
      },
      .build_snapshot_graph = [](uint32_t device_index, devkit_snapshot_graph::Options options) {
        std::vector<devkit_draw_summary::DrawSummary> draws;
        {
          std::shared_lock list_lock(device_data_list_mutex);
          if (device_index >= device_data_list.size()) {
            throw std::runtime_error(std::format("Device #{} is not available.", device_index));
          }
          auto* data = device_data_list[device_index];
          std::shared_lock device_lock(data->mutex);
          draws.reserve(data->draw_details_list.size());
          for (std::size_t index = 0u; index < data->draw_details_list.size(); ++index) {
            draws.push_back(BuildDrawSummary(index, data->draw_details_list[index], true));
          }
        }
        return devkit_snapshot_graph::Build(draws, options);
      },
      .queue_snapshot = [](uint32_t device_index) {
        std::shared_lock list_lock(device_data_list_mutex);
        if (device_index >= device_data_list.size()) {
          const auto error = std::format("Device #{} is not available.", device_index);
          return ToolResult{
              .text = error,
              .structured_content = json{{"error", error}},
              .is_error = true,
          };
        }
        auto* device_data = device_data_list[device_index];

        auto* device = device_data->device;
        reshade::api::device* active_snapshot_device = snapshot_device;
        if (active_snapshot_device != nullptr && active_snapshot_device != device) {
          return ToolResult{
              .text = "Another device is currently capturing a snapshot.",
              .structured_content = json{
                  {"error", "Another device is currently capturing a snapshot."},
              },
              .is_error = true,
          };
        }
        if (active_snapshot_device == device) {
          return ToolResult{
              .text = std::format("A snapshot capture is already running for device #{}.", device_index),
              .structured_content = json{
                  {"deviceIndex", device_index},
                  {"queued", false},
                  {"active", true},
              },
          };
        }

        reshade::api::device* queued_snapshot_device = snapshot_queued_device;
        if (queued_snapshot_device == device) {
          return ToolResult{
              .text = std::format("A snapshot capture is already queued for device #{}.", device_index),
              .structured_content = json{
                  {"deviceIndex", device_index},
                  {"queued", true},
                  {"active", false},
              },
          };
        }
        if (queued_snapshot_device != nullptr && queued_snapshot_device != device) {
          return ToolResult{
              .text = "Another device already has a queued snapshot request.",
              .structured_content = json{
                  {"error", "Another device already has a queued snapshot request."},
              },
              .is_error = true,
          };
        }

        QueueSnapshotCapture(device);
        return ToolResult{
            .text = snapshot_trace_with_snapshot.load()
                        ? std::format("Queued a snapshot capture and trace for device #{}.", device_index)
                        : std::format("Queued a snapshot capture for device #{}.", device_index),
            .structured_content = json{
                {"deviceIndex", device_index},
                {"queued", true},
                {"active", false},
                {"traceQueued", snapshot_trace_with_snapshot.load()},
            },
        }; },
  };
}

void RegisterDevkitMcpTools(renodx::utils::mcp::Server& server) {
  const devkit_mcp_runtime::RegistrationContext context = {
      .get_reconstruction_debug = [](const json& arguments) -> renodx::utils::mcp::ToolResult {
        std::shared_lock list_lock(device_data_list_mutex);
        const auto device_count = device_data_list.size();
        const auto selected = device_count == 0 ? 0u : std::min(device_data_index.load(), static_cast<uint32_t>(device_count - 1));
        const auto index = devkit_device_selection::ResolveRequestedDeviceIndex(arguments, device_count, selected);
        const auto providers = renodx::utils::dlss::debug::GetTaggedResourceProviders(device_data_list.at(index)->device);
        list_lock.unlock();
        json entries = json::array();
        for (const auto& provider : providers) {
          json resources = json::array();
          for (const auto& resource : provider.resources) {
            resources.push_back({{"tag", static_cast<uint32_t>(resource.tag)}, {"name", std::string(resource.name, strnlen(resource.name, sizeof(resource.name)))},
                                 {"resourceHandle", FormatHandle(resource.resource.handle)}, {"frameIndex", resource.frame_index}});
          }
          entries.push_back({{"key", provider.key}, {"publicationSequence", provider.publication_sequence}, {"resources", std::move(resources)}});
          if (provider.status) {
            const auto& status = *provider.status;
            entries.back()["status"] = {
                {"frameIndex", status.frame_index},
                {"dlaaRequested", status.dlaa_requested},
                {"dlaaCopyRecorded", status.dlaa_copy_recorded},
                {"frameGenerationRequested", status.fg_requested},
                {"frameGenerationFrameIndex", status.fg_frame_index},
                {"frameGenerationState", std::string(status.fg_state)},
                {"frameGenerationReason", std::string(status.fg_reason)},
            };
          }
        }
        return {.text = "Read reconstruction inputs for the selected device.",
                .structured_content = {{"deviceIndex", index}, {"taggedResourceProviders", std::move(entries)}}};
      },
      .build_snapshot_tools_context = BuildSnapshotToolsContext,
      .build_shader_inspection_tool_context = []() { return devkit_shader_inspection::ToolContext{
                                                         .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                         .list_shaders = BuildSnapshotToolsContext().list_shaders,
                                                         .get_shader_summary = BuildTrackedShaderSummaryForDevice,
                                                         .get_disassembly = BuildMcpShaderDisassemblySection,
                                                         .get_decompilation = BuildMcpShaderDecompilationSection,
                                                     }; },
      .build_live_shaders_tool_context = []() { return devkit_live_shaders::ToolContext{
                                                    .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                    .dump_shader = DumpTrackedShaderForMcp,
                                                    .set_live_shader_path = SetLiveShaderPathForMcp,
                                                    .load_live_shaders = [](uint32_t device_index) {
                                                      return LoadLiveShadersForMcp(device_index);
                                                    },
                                                    .unload_live_shaders = UnloadLiveShadersForMcp,
                                                    .reload_live_shader = [](uint32_t device_index, uint32_t shader_hash, const std::optional<std::string>& path) {
                                                      return LoadLiveShadersForMcp(device_index, shader_hash, path);
                                                    },
                                                }; },
      .build_analyze_resource_tool_context = []() { return devkit_resource_analysis::ToolContext{
                                                        .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                        .enqueue_request = EnqueuePendingResourceAnalysisRequest,
                                                        .cancel_request = CancelPendingResourceAnalysisRequest,
                                                    }; },
      .build_resource_clone_tool_context = []() { return devkit_resource_clone::ToolContext{
                                                      .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                      .set_resource_clone = SetResourceCloneForMcp,
                                                      .replace_resource_with_file = ReplaceTrackedResourceWithFileForMcp,
                                                  }; },
      .build_texture_replace_tool_context = []() { return devkit_texture_replace::ToolContext{
                                                       .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                       .set_enabled = SetTextureReplaceEnabledForMcp,
                                                       .reload_boot_cache = ReloadBootTextureCacheForMcp,
                                                       .set_rules = SetTextureReplaceRulesForMcp,
                                                       .get_state = GetTextureReplaceStateForMcp,
                                                       .list_observations = ListTextureReplaceObservationsForMcp,
                                                       .clear_observations = ClearTextureReplaceObservationsForMcp,
                                                       .dump_observation = DumpTextureReplaceObservationForMcp,
                                                   }; },
      .build_virtual_input_tool_context = []() { return devkit_virtual_input::ToolContext{
                                                     .resolve_device_index = BuildResolveDeviceIndexCallback(),
                                                     .get_primary_swapchain_hwnd = [](uint32_t device_index) -> HWND {
                                                       std::shared_lock list_lock(device_data_list_mutex);
                                                       if (device_index >= device_data_list.size()) return nullptr;
                                                       auto* device_data = device_data_list[device_index];
                                                       if (device_data == nullptr) return nullptr;
                                                       std::shared_lock device_lock(device_data->mutex);
                                                       return device_data->primary_swapchain_hwnd;
                                                     },
                                                 }; },
      .set_tools_path = devkit_tools_path::SetToolsPath,
  };
  server.SetConnectionClosedHandler([](std::uint64_t) { devkit_virtual_input::ClearAll(); });
  devkit_mcp_runtime::RegisterTools(server, context);
}

void EnsureDevkitMcpServerStarted() {
  devkit_mcp_server_session::EnsureStarted(
      *devkit_mcp_session,
      RegisterDevkitMcpTools,
      []() { return NarrowAscii(devkit_mcp_session->server.GetPipeName()); });
}

void OnInitDevice(reshade::api::device* device) {
  if (renodx::utils::device_proxy::IsCreatingProxyDevice()
      || renodx::utils::device_proxy::IsProxyDevice(device)) {
    return;
  }

  const auto device_api = device->get_api();
  if (devkit_primary_device_api.load(std::memory_order_acquire)
          == static_cast<uint32_t>(reshade::api::device_api::d3d9)
      && device_api != reshade::api::device_api::d3d9) {
    return;
  }
  if (device_api != reshade::api::device_api::d3d9) {
    std::shared_lock list_lock(device_data_list_mutex);
    for (auto* existing_device_data : device_data_list) {
      if (existing_device_data == nullptr || existing_device_data->device == nullptr) continue;
      if (existing_device_data->device->get_api() == reshade::api::device_api::d3d9) {
        return;
      }
    }
  }

  auto* device_data = renodx::utils::data::Create<DeviceData>(device);
  std::unique_lock lock(device_data_list_mutex);
  uint32_t unknown_api = 0u;
  devkit_primary_device_api.compare_exchange_strong(
      unknown_api,
      static_cast<uint32_t>(device_api),
      std::memory_order_acq_rel,
      std::memory_order_acquire);
  device_data->device = device;
  device_data->is_d3d9_ex = renodx::utils::device::IsD3D9ExDevice(device);
  device_data_list.emplace_back(device_data);

  if (g_device_proxy_dx9ex_bootstrap_pending && device->get_api() == reshade::api::device_api::d3d9) {
    const bool shared_proxy_was_active = IsSharedDeviceProxyActive();
    const auto proxy_control = renodx::utils::device_proxy::CopyProxyControlState();
    const bool shared_proxy_was_requested = proxy_control.use_device_proxy;
    const bool shared_proxy_remove_was_pending = proxy_control.remove_device_proxy;
    g_device_proxy_dx9ex_bootstrap_pending = false;

    if (IsDevkitDeviceProxyModeEnabled() && !shared_proxy_was_requested) {
      renodx::utils::device_proxy::SetProxyEnabled(false);
      renodx::utils::device_proxy::SetProxyRemovePending(false);
    } else if (shared_proxy_was_requested) {
      renodx::utils::device_proxy::SetProxyRemovePending(false);
      renodx::utils::device_proxy::SetProxyEnabled(true);
    }

    std::stringstream s;
    s << "devkit::OnInitDevice(Force DX9Ex bootstrap "
      << (device_data->is_d3d9_ex ? "succeeded" : "did not upgrade")
      << ", device=" << PRINT_PTR(reinterpret_cast<uintptr_t>(device))
      << ", shared_dx9ex_requested=" << (renodx::utils::device_upgrade::shared.data != nullptr && renodx::utils::device_upgrade::shared.data->dx9ex_upgrade_requested.load(std::memory_order_relaxed) ? "true" : "false")
      << ", shared_dx9ex_applied=" << (renodx::utils::device_upgrade::shared.data != nullptr && renodx::utils::device_upgrade::shared.data->dx9ex_upgrade_applied.load(std::memory_order_relaxed) ? "true" : "false")
      << ", shared_proxy_was_requested=" << (shared_proxy_was_requested ? "true" : "false")
      << ", shared_proxy_was_active=" << (shared_proxy_was_active ? "true" : "false")
      << ", shared_proxy_remove_was_pending=" << (shared_proxy_remove_was_pending ? "true" : "false")
      << ", shared_proxy_active=" << (IsSharedDeviceProxyActive() ? "true" : "false")
      << ", devkit_proxy_mode=" << GetDeviceProxyModeText(setting_device_proxy_mode)
      << ")";
    reshade::log::message(
        device_data->is_d3d9_ex ? reshade::log::level::info : reshade::log::level::warning,
        s.str().c_str());
  }
}

void OnDestroyDevice(reshade::api::device* device) {
  if (snapshot_device == device) {
    snapshot_device = nullptr;
  }
  if (snapshot_queued_device == device) {
    snapshot_queued_device = nullptr;
  }
  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return;
  std::unique_lock list_lock(device_data_list_mutex);
  std::erase(device_data_list, device_data);
  if (device_data_list.empty()) {
    devkit_primary_device_api.store(0u, std::memory_order_release);
  }
  std::unique_lock device_lock(device_data->mutex);
  renodx::utils::data::Delete<DeviceData>(device);
}

#if RESHADE_API_VERSION >= 17
bool OnCreateSwapchain(reshade::api::device_api device_api, reshade::api::swapchain_desc& desc, void* hwnd) {
#else
bool OnCreateSwapchain(reshade::api::swapchain_desc& desc, void* hwnd) {
  reshade::api::device_api device_api = reshade::api::device_api::d3d11;
#endif
  bool changed = false;
  const bool is_proxy_internal_swapchain =
      renodx::utils::device_proxy::IsCreatingProxyDevice()
      || renodx::utils::device_proxy::IsCreatingProxySwapchain();

  if (g_device_proxy_disable_flip_bootstrap_pending
      && (device_api == reshade::api::device_api::d3d10 || device_api == reshade::api::device_api::d3d11)
      && !is_proxy_internal_swapchain) {
    const auto old_present_mode = desc.present_mode;
    const auto old_present_flags = desc.present_flags;
    switch (desc.present_mode) {
      case static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL):
        desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_SEQUENTIAL);
        break;
      case static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_DISCARD):
        desc.present_mode = static_cast<uint32_t>(DXGI_SWAP_EFFECT_DISCARD);
        break;
      default:
        break;
    }

    // Non-flip swapchains cannot use ALLOW_TEARING.
    if (!IsFlipSwapchainPresentMode(desc.present_mode)) {
      desc.present_flags &= ~DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
    }
    // FRAME_LATENCY_WAITABLE_OBJECT is only valid with FLIP_SEQUENTIAL.
    if (desc.present_mode != static_cast<uint32_t>(DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL)) {
      desc.present_flags &= ~DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT;
    }

    if (old_present_mode != desc.present_mode || old_present_flags != desc.present_flags) {
      changed = true;
      std::stringstream s;
      s << "devkit::OnCreateSwapchain(Force Disable Flip applied";
      s << ", api=" << static_cast<uint32_t>(device_api);
      s << ", mode: 0x" << std::hex << old_present_mode << " => 0x" << desc.present_mode << std::dec;
      s << ", flags: 0x" << std::hex << old_present_flags << " => 0x" << desc.present_flags << std::dec;
      s << ")";
      reshade::log::message(reshade::log::level::info, s.str().c_str());
    }
  }

  if (is_proxy_internal_swapchain) return changed;

  auto* tracked_hwnd = static_cast<HWND>(hwnd);
  {
    const std::unique_lock<std::shared_mutex> lock(pending_created_swapchain_mutex);
    if (tracked_hwnd != nullptr) {
      pending_created_swapchain_descs[tracked_hwnd] = desc;
    } else {
      pending_created_swapchain_fallback_desc = desc;
    }
  }

  return changed;
}

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  auto* device = swapchain->get_device();
  if (renodx::utils::device_proxy::IsCreatingProxyDevice()
      || renodx::utils::device_proxy::IsCreatingProxySwapchain()
      || renodx::utils::device_proxy::IsProxyDevice(device)) {
    auto* hwnd = static_cast<HWND>(swapchain->get_hwnd());
    const std::unique_lock<std::shared_mutex> lock(pending_created_swapchain_mutex);
    if (hwnd != nullptr) {
      pending_created_swapchain_descs.erase(hwnd);
    } else {
      pending_created_swapchain_fallback_desc.reset();
    }
    return;
  }

  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return;

  auto* hwnd = static_cast<HWND>(swapchain->get_hwnd());
  reshade::api::swapchain_desc tracked_desc = {};
  bool used_create_desc = false;
  {
    const std::unique_lock<std::shared_mutex> lock(pending_created_swapchain_mutex);
    if (hwnd != nullptr) {
      if (auto pair = pending_created_swapchain_descs.find(hwnd); pair != pending_created_swapchain_descs.end()) {
        tracked_desc = pair->second;
        pending_created_swapchain_descs.erase(pair);
        used_create_desc = true;
      }
    }
    if (!used_create_desc && pending_created_swapchain_fallback_desc.has_value()) {
      tracked_desc = pending_created_swapchain_fallback_desc.value();
      pending_created_swapchain_fallback_desc.reset();
      used_create_desc = true;
    }
  }

  if (!used_create_desc) {
    tracked_desc.back_buffer = device->get_resource_desc(swapchain->get_current_back_buffer());
    tracked_desc.back_buffer_count = swapchain->get_back_buffer_count();
  }

  PrepareDeviceProxySwapchainSource(swapchain);
  const bool is_flip = IsFlipSwapchainPresentMode(tracked_desc.present_mode);
  const bool is_eligible = renodx::utils::swapchain::IsEligibleSwapchain(hwnd, device->get_api());
  {
    const std::unique_lock lock(device_data->mutex);
    device_data->swapchain_descs[swapchain] = tracked_desc;
    device_data->swapchain_windows[swapchain] = hwnd;
    if (is_eligible
        && (!resize || device_data->primary_swapchain == nullptr || device_data->primary_swapchain == swapchain)) {
      device_data->primary_swapchain = swapchain;
      device_data->primary_swapchain_desc = tracked_desc;
      device_data->primary_swapchain_hwnd = hwnd;
      device_data->primary_swapchain_is_flip = is_flip;
    }
  }
}

void OnDestroySwapchain(reshade::api::swapchain* swapchain, bool resize) {
  auto* device = swapchain->get_device();
  if (renodx::utils::device_proxy::IsProxyDevice(device)) return;

  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return;

  {
    const std::unique_lock<std::shared_mutex> lock(device_data->mutex);
    device_data->swapchain_descs.erase(swapchain);
    device_data->swapchain_windows.erase(swapchain);
    if (!resize && device_data->primary_swapchain == swapchain) {
      device_data->primary_swapchain = nullptr;
      device_data->primary_swapchain_desc.reset();
      device_data->primary_swapchain_hwnd = nullptr;
      device_data->primary_swapchain_is_flip = false;
    }
  }
}

void OnInitCommandList(reshade::api::command_list* cmd_list) {
  if (renodx::utils::data::Get<DeviceData>(cmd_list->get_device()) == nullptr) return;
  renodx::utils::data::Create<CommandListData>(cmd_list);
}

void OnDestroyCommandList(reshade::api::command_list* cmd_list) {
  auto* device = cmd_list->get_device();
  if (SupportsSnapshotSubmissionOrder(device->get_api())) {
    if (auto* device_data = renodx::utils::data::Get<DeviceData>(device);
        device_data != nullptr) {
      const std::unique_lock lock(device_data->mutex);
      device_data->draw_detail_indexes_by_cmd_list.erase(reinterpret_cast<uint64_t>(cmd_list));
    }
  }

  renodx::utils::data::Delete<CommandListData>(cmd_list);
}

void OnResetCommandList(reshade::api::command_list* cmd_list) {
  auto* device = cmd_list->get_device();
  if (SupportsSnapshotSubmissionOrder(device->get_api())) {
    if (auto* device_data = renodx::utils::data::Get<DeviceData>(device);
        device_data != nullptr) {
      const std::unique_lock lock(device_data->mutex);
      device_data->draw_detail_indexes_by_cmd_list.erase(reinterpret_cast<uint64_t>(cmd_list));
    }
  }

  auto* data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (data == nullptr) return;
  renodx::utils::data::Delete<CommandListData>(cmd_list);
  renodx::utils::data::Create<CommandListData>(cmd_list);
}

void OnInitPipelineTrackAddons(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects,
    reshade::api::pipeline pipeline) {
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  if (data->has_synced_addon_shaders) return;

  bool found_replacement = false;
  renodx::utils::shader::ForEachRuntimeReplacement(device, [&](uint32_t shader_hash, std::span<const uint8_t> bytecode) {
        found_replacement = true;
        auto* shader_details = data->GetShaderDetails(shader_hash);
        shader_details->addon_shader = bytecode;
        if (shader_details->shader_source != ShaderDetails::ShaderSource::DISK_SHADER) {
          shader_details->shader_source = ShaderDetails::ShaderSource::ADDON_SHADER;
        }
      });
  if (found_replacement) {
    data->has_synced_addon_shaders = true;
  }
}

void OnInitPipeline(
    reshade::api::device* device,
    reshade::api::pipeline_layout layout,
    uint32_t subobject_count,
    const reshade::api::pipeline_subobject* subobjects,
    reshade::api::pipeline pipeline) {
  if (pipeline.handle == 0u) return;

  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);
  if (layout.handle != 0u) {
    data->live_pipelines.emplace(pipeline.handle);
  }

  DepthPipelineState depth_state;

  for (const auto& subobject : std::span<const reshade::api::pipeline_subobject>(subobjects, subobject_count)) {
    switch (subobject.type) {
      case reshade::api::pipeline_subobject_type::blend_state:
        if (layout.handle != 0u) {
          data->pipeline_blends[pipeline.handle] = *static_cast<const reshade::api::blend_desc*>(subobject.data);
        }
        break;
      case reshade::api::pipeline_subobject_type::depth_stencil_state:
        depth_state.depth = *static_cast<const reshade::api::depth_stencil_desc*>(subobject.data);
        break;
      case reshade::api::pipeline_subobject_type::dynamic_pipeline_states:
        for (const auto state : std::span(static_cast<const reshade::api::dynamic_state*>(subobject.data), subobject.count)) {
          switch (state) {
            case reshade::api::dynamic_state::depth_enable:
            case reshade::api::dynamic_state::depth_write_mask:
            case reshade::api::dynamic_state::depth_func:
              depth_state.dynamic_states.push_back(state);
              break;
            default: break;
          }
        }
        break;
      default: break;
    }
  }
  if (depth_state.depth.has_value() || !depth_state.dynamic_states.empty()) {
    data->depth_states_by_pipeline.emplace(pipeline.handle, std::move(depth_state));
  }
}

void OnDestroyPipeline(
    reshade::api::device* device,
    reshade::api::pipeline pipeline) {
  if (pipeline.handle == 0u) return;
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);
  data->live_pipelines.erase(pipeline.handle);
  data->pipeline_blends.erase(pipeline.handle);
  data->depth_states_by_pipeline.erase(pipeline.handle);
}

void OnBindPipeline(
    reshade::api::command_list* cmd_list,
    reshade::api::pipeline_stage stage,
    reshade::api::pipeline pipeline) {
  if (cmd_list->get_device() != snapshot_device) return;

  auto* cmd_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (cmd_list_data == nullptr) return;
  // auto& details = cmd_list_data->GetCurrentDrawDetails();

  // PipelineBindDetails bind_details = {
  //     .pipeline = pipeline,
  //     .pipeline_stage = stage,
  // };

  auto* device = cmd_list->get_device();

  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return;

  std::vector<renodx::utils::pipeline::PipelineShaderHashEntry> shader_details;
  renodx::utils::pipeline::GetPipelineInfo(pipeline, [&](const auto& info) {
    shader_details.assign(info.shader_details.begin(), info.shader_details.end());
  });
  std::unique_lock lock(device_data->mutex);

  std::set<uint32_t> added_shaders;
  for (const auto& identity : shader_details) {
    if (!renodx::utils::bitwise::HasFlag(stage, identity.stage)) continue;

    const auto shader_hash = identity.shader_hash;
    if (shader_hash == 0u) continue;

    auto [it, inserted] = added_shaders.emplace(shader_hash);
    if (!inserted) continue;

    auto* shader_details = device_data->GetShaderDetails(shader_hash);
    if (static_cast<uint32_t>(shader_details->shader_type) != 0u) continue;
    if (!shader_details->program_version.has_value()) {
      if (shader_details->shader_data.empty()) {
        try {
          auto shader_data = renodx::utils::shader::GetShaderData(pipeline, shader_hash);
          if (!shader_data.has_value()) {
            throw std::runtime_error("Failed to get shader data");
          }
          shader_details->shader_data = shader_data.value();
        } catch (const std::exception& e) {
          reshade::log::message(reshade::log::level::error, e.what());
        }
      }
      if (renodx::utils::device::IsDirectX(device)) {
        try {
          shader_details->program_version = renodx::utils::shader::compiler::directx::DecodeShaderVersion(shader_details->shader_data);
        } catch (const std::exception& e) {
          reshade::log::message(reshade::log::level::error, e.what());
        }
      } else if (device->get_api() == reshade::api::device_api::opengl) {
        // noop
      }
    }

    if (shader_details->program_version.has_value()) {
      shader_details->shader_type = identity.stage;
      switch (shader_details->program_version->GetKind()) {
        case D3D11_SHVER_VERTEX_SHADER:
          shader_details->shader_type = reshade::api::pipeline_stage::vertex_shader;
          break;
        case D3D11_SHVER_PIXEL_SHADER:
          shader_details->shader_type = reshade::api::pipeline_stage::pixel_shader;
          break;
        case D3D11_SHVER_COMPUTE_SHADER:
          shader_details->shader_type = reshade::api::pipeline_stage::compute_shader;
          break;
        default:
          break;
      }
    } else {
      shader_details->shader_type = identity.stage;
    }
  }

  auto pair = device_data->pipeline_blends.find(pipeline.handle);
  if (pair != device_data->pipeline_blends.end()) {
    auto& blend_desc = pair->second;
    cmd_list_data->blend_desc = blend_desc;
  }
}

bool OnCopyResource(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    reshade::api::resource dest) {
  reshade::api::device* active_snapshot_device = snapshot_device;
  if (active_snapshot_device == nullptr) return false;

  auto* device = cmd_list->get_device();

  if (device == active_snapshot_device) {
    DrawDetails draw_details = {
        .draw_method = DrawDetails::DrawMethods::COPY,
        .timestamp = std::chrono::system_clock::now(),
        .cmd_list_handle = reinterpret_cast<uint64_t>(cmd_list),
        .copy_source = source,
        .copy_destination = dest,
    };
    if (auto* command_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
        command_list_data != nullptr) {
      draw_details.cmd_list_draw_index = command_list_data->draw_counter++;
      draw_details.command_list_recording_id = command_list_data->recording_id;
    }

    auto* device_data = renodx::utils::data::Get<DeviceData>(device);
    if (device_data == nullptr) return false;
    std::unique_lock lock(device_data->mutex);
    if (snapshot_trace_with_snapshot) {
      reshade::log::message(reshade::log::level::debug, std::format("Snapshot #{}", device_data->draw_details_list.size()).c_str());
    }
    device_data->AppendSnapshotRow(std::move(draw_details));
  } else {
    reshade::log::message(reshade::log::level::debug, "Foreign Copy.");
  }

  return false;
}

bool OnCopyTextureRegion(
    reshade::api::command_list* cmd_list,
    reshade::api::resource source,
    uint32_t source_subresource,
    const reshade::api::subresource_box* source_box,
    reshade::api::resource dest,
    uint32_t dest_subresource,
    const reshade::api::subresource_box* dest_box,
    reshade::api::filter_mode filter) {
  reshade::api::device* active_snapshot_device = snapshot_device;
  if (active_snapshot_device == nullptr) return false;

  auto* device = cmd_list->get_device();

  if (device == active_snapshot_device) {
    const auto describe_region = [](uint32_t subresource, const reshade::api::subresource_box* box) -> json {
      json region = {{"subresource", subresource}, {"aspect", nullptr}, {"wholeSubresource", box == nullptr}, {"box", nullptr}, {"extent", nullptr}};
      if (box != nullptr) {
        region["box"] = {{"left", box->left}, {"top", box->top}, {"front", box->front}, {"right", box->right}, {"bottom", box->bottom}, {"back", box->back}};
        region["extent"] = {
            {"width", std::max(box->right, box->left) - std::min(box->right, box->left)},
            {"height", std::max(box->bottom, box->top) - std::min(box->bottom, box->top)},
            {"depthOrLayers", std::max(box->back, box->front) - std::min(box->back, box->front)},
        };
      }
      return region;
    };
    DrawDetails draw_details = {
        .draw_method = DrawDetails::DrawMethods::COPY,
        .timestamp = std::chrono::system_clock::now(),
        .cmd_list_handle = reinterpret_cast<uint64_t>(cmd_list),
        .copy_source = source,
        .copy_destination = dest,
        .copy_region = {{"source", describe_region(source_subresource, source_box)},
                        {"destination", describe_region(dest_subresource, dest_box)},
                        {"filter", static_cast<uint32_t>(filter)}},
    };
    if (auto* command_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
        command_list_data != nullptr) {
      draw_details.cmd_list_draw_index = command_list_data->draw_counter++;
      draw_details.command_list_recording_id = command_list_data->recording_id;
    }

    auto* device_data = renodx::utils::data::Get<DeviceData>(device);
    if (device_data == nullptr) return false;
    std::unique_lock lock(device_data->mutex);
    if (snapshot_trace_with_snapshot) {
      reshade::log::message(reshade::log::level::debug, std::format("Snapshot #{}", device_data->draw_details_list.size()).c_str());
    }
    device_data->AppendSnapshotRow(std::move(draw_details));
  } else {
    reshade::log::message(reshade::log::level::debug, "Foreign Copy.");
  }

  return false;
}

void OnStreamlineTags(const renodx::utils::dlss::streamline::ResourceTagSubmission& submission) {
  auto* device = snapshot_device.load();
  if (device == nullptr || submission.v1) return;
  auto* list = renodx::utils::dlss::streamline::v2::GetReShadeCommandList(
      static_cast<sl::CommandBuffer*>(submission.command_buffer));
  if (list == nullptr || list->get_device() != device) return;
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  const std::unique_lock lock(data->mutex);
  if (snapshot_device.load() != device) return;
  auto* recording = renodx::utils::data::Get<CommandListData>(list);
  if (recording == nullptr) return;
  json tags = json::array();
  for (const auto& tag : std::span(submission.tags, submission.count)) {
    tags.push_back({{"type", tag.type}, {"resource", FormatPointer(tag.native)},
                    {"extent", {tag.extent.left, tag.extent.top, tag.extent.width, tag.extent.height}},
                    {"lifecycle", static_cast<uint32_t>(tag.lifecycle)}});
  }
  data->AppendSnapshotRow({
      .draw_method = DrawDetails::DrawMethods::STREAMLINE_TAG,
      .timestamp = std::chrono::system_clock::now(),
      .cmd_list_handle = reinterpret_cast<std::uintptr_t>(list),
      .cmd_list_draw_index = recording->draw_counter++,
      .command_list_recording_id = recording->recording_id,
      .vendor_event = {{"viewport", static_cast<uint32_t>(submission.viewport)},
                       {"frame", submission.frame_index == UINT32_MAX ? json(nullptr) : json(submission.frame_index)},
                       {"placement", "commandList"},
                       {"phase", "submitted"}, {"tags", std::move(tags)}},
  });
}

bool OnClearDepthStencilView(
    reshade::api::command_list* cmd_list, reshade::api::resource_view dsv,
    const float* depth, const uint8_t* stencil, uint32_t rect_count, const reshade::api::rect* rects) {
  auto* device = cmd_list->get_device();
  if (device != snapshot_device) return false;
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return false;
  DrawDetails draw = {
      .draw_method = DrawDetails::DrawMethods::CLEAR_DEPTH_STENCIL,
      .timestamp = std::chrono::system_clock::now(),
      .cmd_list_handle = reinterpret_cast<uint64_t>(cmd_list),
      .depth_stencil = GetResourceViewDetails(dsv, device),
      .depth_clear = {
          {"depth", depth == nullptr ? json(nullptr) : json(*depth)},
          {"stencil", stencil == nullptr ? json(nullptr) : json(*stencil)},
          {"rangeKnown", device->get_api() != reshade::api::device_api::vulkan},
          {"rectangles", json::array()},
      },
  };
  for (const auto& rect : std::span(rects, rect_count)) {
    draw.depth_clear["rectangles"].push_back({
        {"left", rect.left},
        {"top", rect.top},
        {"right", rect.right},
        {"bottom", rect.bottom},
    });
  }
  std::unique_lock lock(data->mutex);
  if (device != snapshot_device) return false;
  if (auto* command_data = renodx::utils::data::Get<CommandListData>(cmd_list); command_data != nullptr) {
    draw.cmd_list_draw_index = command_data->draw_counter++;
    draw.command_list_recording_id = command_data->recording_id;
  }
  data->AppendSnapshotRow(std::move(draw));
  return false;
}

void OnBeginRenderPassDepthHistory(
    reshade::api::command_list* cmd_list, uint32_t,
    const reshade::api::render_pass_render_target_desc*,
    const reshade::api::render_pass_depth_stencil_desc* depth_stencil) {
  if (depth_stencil == nullptr || cmd_list->get_device() != snapshot_device) return;
  const auto* depth = (depth_stencil->depth_load_op == reshade::api::render_pass_load_op::clear
                           ? &depth_stencil->clear_depth
                           : nullptr);
  const auto* stencil = (depth_stencil->stencil_load_op == reshade::api::render_pass_load_op::clear
                             ? &depth_stencil->clear_stencil
                             : nullptr);
  if (depth == nullptr && stencil == nullptr) return;
  OnClearDepthStencilView(cmd_list, depth_stencil->view, depth, stencil, 0u, nullptr);
}

void OnDestroyResource(reshade::api::device* device, reshade::api::resource resource) {
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const std::unique_lock lock(data->mutex);
  auto pair = data->preview_srvs.find(resource.handle);
  if (pair == data->preview_srvs.end()) return;
  auto srvs = pair->second;
  for (const auto& [format, srv] : srvs) {
    if (srv.handle != 0u) {
      device->destroy_resource_view(srv);
    }
  }
  data->preview_srvs.erase(pair);
}

void OnPushDescriptors(
    reshade::api::command_list* cmd_list,
    reshade::api::shader_stage stages,
    reshade::api::pipeline_layout layout,
    uint32_t layout_param,
    const reshade::api::descriptor_table_update& update) {
  if (cmd_list->get_device() != snapshot_device) return;
  auto* data = renodx::utils::data::Get<CommandListData>(cmd_list);
  if (data == nullptr) return;

  auto* device = cmd_list->get_device();
  const auto resolve_directx_slot = [=](reshade::api::descriptor_type type,
                                        uint32_t binding,
                                        uint32_t* dx_register_index,
                                        uint32_t* dx_register_space) {
    bool resolved = false;
    const bool found_layout =
        renodx::utils::pipeline_layout::GetPipelineLayoutData(
            layout,
            [&](const auto* layout_data) {
              if (layout_param >= layout_data->params.size()) return;
              const auto register_info = renodx::utils::pipeline_layout::FindDescriptorLocation(
                  layout_data->params[layout_param], device->get_api(),
                  {.binding = binding, .type = type}, 0u);
              if (register_info) {
                *dx_register_index = register_info->register_slot;
                *dx_register_space = register_info->register_space;
                resolved = true;
              }
            });
    if (!found_layout) {
      reshade::log::message(
          reshade::log::level::error,
          "Could not find pushed-descriptor pipeline layout.");
    }
    return resolved;
  };

  bool is_uav = false;
  switch (update.type) {
    case reshade::api::descriptor_type::sampler:
      return;
    case reshade::api::descriptor_type::unordered_access_view:
    case reshade::api::descriptor_type::buffer_unordered_access_view:
      is_uav = true;
      [[fallthrough]];
    case reshade::api::descriptor_type::shader_resource_view:
    case reshade::api::descriptor_type::buffer_shader_resource_view:
    case reshade::api::descriptor_type::sampler_with_resource_view:  {
      std::map<std::pair<uint32_t, uint32_t>, ResourceViewDetails>* destination = nullptr;

      if (renodx::utils::bitwise::HasFlag(stages, reshade::api::shader_stage::pixel)) {
        destination = (is_uav ? &data->pixel_uav_binds : &data->pixel_srv_binds);
      } else if (renodx::utils::bitwise::HasFlag(stages, reshade::api::shader_stage::compute)) {
        destination = (is_uav ? &data->compute_uav_binds : &data->compute_srv_binds);
      } else {
        return;
      }

      for (uint32_t i = 0; i < update.count; i++) {
        reshade::api::resource_view view = {0u};
        if (update.type == reshade::api::descriptor_type::sampler_with_resource_view) {
          view = static_cast<const reshade::api::sampler_with_resource_view*>(update.descriptors)[i].view;
        } else {
          view = static_cast<const reshade::api::resource_view*>(update.descriptors)[i];
        }

        uint32_t pair_a = 0;
        uint32_t pair_b = 0;
        switch (device->get_api()) {
          case reshade::api::device_api::d3d9:
          case reshade::api::device_api::d3d10:
          case reshade::api::device_api::d3d11:
          case reshade::api::device_api::d3d12:
            if (!resolve_directx_slot(
                    update.type,
                    update.binding + i,
                    &pair_a,
                    &pair_b)) {
              return;
            }
            break;
          case reshade::api::device_api::opengl:
          case reshade::api::device_api::vulkan:
            pair_a = update.binding;
            pair_b = update.array_offset + i;
            break;
          default:
            assert(false);
            return;
        }

        auto slot = std::pair<uint32_t, uint32_t>(pair_a, pair_b);

        if (view.handle == 0u) {
          destination->erase(slot);
        } else {
          auto detail_item = GetResourceViewDetails(view, device);
          (*destination)[slot] = detail_item;
        }
      }
      return;
    }

    case reshade::api::descriptor_type::constant_buffer: {
      for (uint32_t i = 0; i < update.count; i++) {
        uint32_t pair_a = 0u;
        uint32_t pair_b = 0u;
        switch (device->get_api()) {
          case reshade::api::device_api::d3d9:
          case reshade::api::device_api::d3d10:
          case reshade::api::device_api::d3d11:
          case reshade::api::device_api::d3d12:
            if (!resolve_directx_slot(
                    update.type,
                    update.binding + i,
                    &pair_a,
                    &pair_b)) {
              return;
            }
            break;
          case reshade::api::device_api::opengl:
            pair_a = update.binding;
            pair_b = update.array_offset + i;
            break;
          case reshade::api::device_api::vulkan: {
            bool resolved = false;
            renodx::utils::pipeline_layout::GetPipelineLayoutData(layout, [&](const auto* layout_data) {
              if (layout_param >= layout_data->params.size()) return;
              if (const auto location = renodx::utils::pipeline_layout::FindDescriptorLocation(
                      layout_data->params[layout_param], device->get_api(), update, i);
                  location.has_value()) {
                pair_a = location->binding + location->array_offset;
                pair_b = layout_param;
                resolved = true;
              }
            });
            if (!resolved) return;
            break;
          }
          default:
            return;
        }
        const auto buffer_range =
            static_cast<const reshade::api::buffer_range*>(update.descriptors)[i];
        data->constants[{pair_a, pair_b}] = buffer_range;
      }
      return;
    }

    default:
      return;
  }
}

bool OnDraw(reshade::api::command_list* cmd_list, DrawDetails::DrawMethods draw_method) {
  bool bypass_draw = false;

  auto* device = cmd_list->get_device();

  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return false;

  struct BoundShader {
    reshade::api::pipeline_stage stage;
    uint32_t shader_hash;
  };
  struct BoundShaders {
    std::vector<BoundShader> shaders;
    std::vector<PipelineBindDetails> pipelines;
  };
  std::optional<BoundShaders> bound_shaders;
  renodx::utils::state::CommandListStateCache state_cache = std::nullopt;
  const auto& get_bound_shaders = [&]() -> const BoundShaders& {
    if (bound_shaders.has_value()) return *bound_shaders;

    bound_shaders.emplace();
    std::unordered_map<uint64_t, const renodx::utils::pipeline::PipelineInfo*> pipeline_infos;
    for (const auto stage : renodx::utils::pipeline::SHADER_STAGES) {
      if (draw_method == DrawDetails::DrawMethods::DISPATCH) {
        if (stage != reshade::api::pipeline_stage::compute_shader) continue;
      } else if (stage == reshade::api::pipeline_stage::compute_shader) {
        continue;
      }

      const auto pipeline = renodx::utils::state::GetBoundShaderPipeline(cmd_list, stage, &state_cache);
      if (pipeline.handle == 0u) {
#ifndef NDEBUG
        if (device == snapshot_device
            && (stage == reshade::api::pipeline_stage::vertex_shader
                || stage == reshade::api::pipeline_stage::pixel_shader)) {
          switch (device->get_api()) {
            case reshade::api::device_api::opengl:
              // sometimes opengl can call glEnd without having drawn anything
              break;
            case reshade::api::device_api::d3d9:
              // Pixel shaders on DX9 don't need Vertex shaders because of FVF
              if (stage == reshade::api::pipeline_stage::vertex_shader) continue;
            default:
              // Must have pixel shader
              assert(stage == reshade::api::pipeline_stage::pixel_shader);
              break;
          }
        }
#endif
        continue;
      }

      const auto [it, inserted] = pipeline_infos.try_emplace(pipeline.handle, nullptr);
      if (inserted) {
        renodx::utils::pipeline::GetPipelineInfo(pipeline, [&](const auto& info) {
          it->second = &info;
        });
      }
      const auto* info = it->second;
      if (info == nullptr) continue;

      uint32_t shader_hash = 0u;
      const auto index = renodx::utils::pipeline::GetShaderStageIndex(stage);
      if (info->shader_detail_index_ready) {
        if (const auto& detail_index = info->shader_detail_by_stage[index]; detail_index.has_value()) {
          shader_hash = info->shader_details[*detail_index].shader_hash;
        }
      } else {
        for (const auto& identity : info->shader_details) {
          if (identity.stage == stage) shader_hash = identity.shader_hash;
        }
      }
      if (shader_hash == 0u) continue;

      bound_shaders->shaders.push_back({.stage = stage, .shader_hash = shader_hash});
      if (std::ranges::any_of(bound_shaders->pipelines, [&](const auto& bind) { return bind.pipeline == pipeline; })) continue;

      auto& bind = bound_shaders->pipelines.emplace_back(PipelineBindDetails{
          .pipeline = pipeline,
          .pipeline_stage = stage,
      });
      for (const auto& identity : info->shader_details) {
        if (identity.shader_hash == 0u) continue;
        if (std::ranges::find(bind.shader_hashes, identity.shader_hash) == bind.shader_hashes.end()) {
          bind.shader_hashes.push_back(identity.shader_hash);
        }
      }
    }
    return *bound_shaders;
  };

  if (device == snapshot_device) {

    auto* command_list_data = renodx::utils::data::Get<CommandListData>(cmd_list);
    if (command_list_data == nullptr) return false;
    DrawDetails draw_details = {};
    draw_details.timestamp = std::chrono::system_clock::now();
    draw_details.draw_method = draw_method;
    draw_details.cmd_list_handle = reinterpret_cast<uint64_t>(cmd_list);
    draw_details.cmd_list_draw_index = command_list_data->draw_counter++;
    draw_details.constants = command_list_data->constants;
    draw_details.command_list_recording_id = command_list_data->recording_id;
    // draw_details.pipeline_binds = command_list_data->pipeline_binds;
    if (draw_method == DrawDetails::DrawMethods::DISPATCH) {
      draw_details.srv_binds = command_list_data->compute_srv_binds;
      draw_details.uav_binds = command_list_data->compute_uav_binds;
    } else {
      draw_details.srv_binds = command_list_data->pixel_srv_binds;
      draw_details.uav_binds = command_list_data->pixel_uav_binds;
    }
    draw_details.blend_desc = command_list_data->blend_desc;

    std::unique_lock lock(device_data->mutex);
    struct CachedResourceViewDetails {
      ResourceViewDetails details = {};
      bool is_empty = false;
      bool has_empty = false;
    };
    std::unordered_map<uint64_t, CachedResourceViewDetails> resource_view_details_cache;
    resource_view_details_cache.reserve(
        draw_details.srv_binds.size()
        + draw_details.uav_binds.size()
        + command_list_data->render_targets.size()
        + 32u);
    const auto get_cached_resource_view_details = [&](reshade::api::resource_view resource_view)
        -> CachedResourceViewDetails& {
      auto [pair, inserted] = resource_view_details_cache.try_emplace(resource_view.handle);
      if (inserted) {
        pair->second.details = GetResourceViewDetails(resource_view, device);
      }
      return pair->second;
    };
    const auto is_cached_resource_view_empty = [&](CachedResourceViewDetails& cached,
                                                   reshade::api::resource_view resource_view) {
      if (!cached.has_empty) {
        cached.is_empty = renodx::utils::resource::IsResourceViewEmpty(device, resource_view);
        cached.has_empty = true;
      }
      return cached.is_empty;
    };

    const auto& active_shaders = get_bound_shaders();
    for (const auto& [stage, shader_hash] : active_shaders.shaders) {
      ShaderDetails* shader_details = nullptr;

      if (skip_draw_count != 0) {
        if (auto pair = device_data->shader_details.find(shader_hash);
            pair != device_data->shader_details.end()) {
          shader_details = &pair->second;
          if (shader_details->bypass_draw) {
            bypass_draw = true;
          }
        }
      }

      if ((draw_method == DrawDetails::DrawMethods::DISPATCH && stage == reshade::api::pipeline_stage::compute_shader)
          || (draw_details.draw_method != DrawDetails::DrawMethods::DISPATCH && stage == reshade::api::pipeline_stage::pixel_shader)) {
        if (shader_details == nullptr) {
          shader_details = device_data->GetShaderDetails(shader_hash);
        }
        if (shader_details != nullptr) {
          if (!shader_details->resource_binds.has_value()) {
            GetResourceBindsForShaderDetails(device, device_data, shader_details);
          }
          draw_details.resource_binds = shader_details->resource_binds;
        }
      }

    }
    for (const auto& pipeline_details : active_shaders.pipelines) {
      auto& captured = draw_details.pipeline_binds.emplace_back(pipeline_details);
      if (device_data->live_pipelines.contains(pipeline_details.pipeline.handle)) {
        if (const auto tag = renodx::utils::trace::GetDebugName(device->get_api(), pipeline_details.pipeline);
            tag.has_value() && !tag->empty()
            && MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, tag->data(), static_cast<int>(tag->size()), nullptr, 0) > 0) {
          captured.name = *tag;
          for (const auto hash : pipeline_details.shader_hashes) {
            auto& tags = device_data->GetShaderDetails(hash)->pipeline_tags;
            if (std::ranges::find(tags, *tag) == tags.end()) {
              tags.push_back(*tag);
            }
          }
        }
      }
    }

    const auto bound_pipeline = renodx::utils::state::GetBoundShaderPipeline(
        cmd_list,
        draw_method == DrawDetails::DrawMethods::DISPATCH
            ? reshade::api::pipeline_stage::compute_shader
            : reshade::api::pipeline_stage::pixel_shader);
    if (bound_pipeline.handle != 0u) {
      auto* pipeline_shader_details = renodx::utils::shader::GetPipelineShaderDetails(bound_pipeline);
      if (pipeline_shader_details != nullptr) {
        const auto descriptor_table_state = renodx::utils::state::CopyBoundDescriptorTables(
            cmd_list,
            draw_method == DrawDetails::DrawMethods::DISPATCH
                ? renodx::utils::state::PipelineBindPoint::COMPUTE
                : renodx::utils::state::PipelineBindPoint::GRAPHICS);
        if (!descriptor_table_state.has_value()) return false;
        const auto& bound_pipeline_layout = descriptor_table_state->layout;
        const auto& bound_descriptor_tables = descriptor_table_state->tables;
        if (bound_pipeline_layout == pipeline_shader_details->layout) {
          const bool has_reflected_resource_binds = draw_details.resource_binds.has_value() && !draw_details.resource_binds->empty();
          auto* descriptor_data = renodx::utils::data::Get<renodx::utils::descriptor::DeviceData>(device);
          if (descriptor_data == nullptr) return false;

          renodx::utils::pipeline_layout::GetPipelineLayoutData(pipeline_shader_details->layout, [&](const auto& local_layout_data) {
            const auto& info = *local_layout_data;
            auto param_count = info.params.size();

            for (auto param_index = 0; param_index < param_count; ++param_index) {
              if (param_index >= bound_descriptor_tables.size()) continue;

              const auto& param = info.params.at(param_index);
              const auto& table = bound_descriptor_tables[param_index];

              uint32_t descriptor_table_count;
              const reshade::api::descriptor_range* descriptor_table_ranges;
              switch (param.type) {
                case reshade::api::pipeline_layout_param_type::descriptor_table:
                  if (table.handle == 0u) continue;
                  descriptor_table_count = param.descriptor_table.count;
                  descriptor_table_ranges = param.descriptor_table.ranges;
                  break;
                case reshade::api::pipeline_layout_param_type::descriptor_table_with_static_samplers:
                  if (table.handle == 0u) continue;
                  descriptor_table_count = param.descriptor_table_with_static_samplers.count;
                  descriptor_table_ranges = param.descriptor_table_with_static_samplers.ranges;
                  break;
                case reshade::api::pipeline_layout_param_type::push_constants:
                case reshade::api::pipeline_layout_param_type::push_descriptors:
                case reshade::api::pipeline_layout_param_type::push_descriptors_with_ranges:
                case reshade::api::pipeline_layout_param_type::push_descriptors_with_static_samplers:
                  continue;
              }

              for (uint32_t j = 0; j < descriptor_table_count; ++j) {
                const auto& range = descriptor_table_ranges[j];

                // Skip empty ranges. Unbounded ranges can still be resolved from reflected shader binds.
                if (range.count == 0u) continue;

                switch (range.type) {
                  case reshade::api::descriptor_type::shader_resource_view:
                  case reshade::api::descriptor_type::sampler_with_resource_view:
                  case reshade::api::descriptor_type::buffer_shader_resource_view:
                  case reshade::api::descriptor_type::unordered_access_view:
                  case reshade::api::descriptor_type::buffer_unordered_access_view:
                  case reshade::api::descriptor_type::constant_buffer:
                    break;
                  default:
                    continue;
                }

                if (draw_method == DrawDetails::DrawMethods::DISPATCH
                    && !renodx::utils::bitwise::HasFlag(range.visibility, reshade::api::shader_stage::compute)) {
                  continue;
                }
                if (draw_method != DrawDetails::DrawMethods::DISPATCH
                    && !renodx::utils::bitwise::HasFlag(range.visibility, reshade::api::shader_stage::pixel)) {
                  continue;
                }

                uint32_t base_offset = 0;
                reshade::api::descriptor_heap heap = {0};
                device->get_descriptor_heap_offset(table, range.binding, 0, &heap, &base_offset);
                const std::shared_lock descriptor_lock(descriptor_data->mutex);
                auto heap_pair = descriptor_data->heaps.find(heap.handle);
                if (heap_pair == descriptor_data->heaps.end()) {
                  // Unknown heap?
                  continue;
                }
                const auto& heap_data = heap_pair->second;
                if (base_offset >= heap_data.size()) {
                  // Invalid location (may be oversized bind)
                  continue;
                }
                const auto available_descriptor_count = static_cast<uint32_t>(heap_data.size() - base_offset);
                const auto descriptor_count = range.count == UINT32_MAX
                                                  ? available_descriptor_count
                                                  : std::min<uint32_t>(range.count, available_descriptor_count);
                if (descriptor_count == 0u) continue;
                ResourceBind::BindType range_bind_type;
                switch (range.type) {
                  case reshade::api::descriptor_type::unordered_access_view:
                  case reshade::api::descriptor_type::buffer_unordered_access_view:
                    range_bind_type = ResourceBind::BindType::UAV;
                    break;
                  case reshade::api::descriptor_type::constant_buffer:
                    range_bind_type = ResourceBind::BindType::CBV;
                    break;
                  case reshade::api::descriptor_type::shader_resource_view:
                  case reshade::api::descriptor_type::sampler_with_resource_view:
                  case reshade::api::descriptor_type::buffer_shader_resource_view:
                    range_bind_type = ResourceBind::BindType::SRV;
                    break;
                  default:
                    continue;
                }

                struct CandidateDescriptorSlot {
                  uint32_t slot = 0u;
                  uint32_t space = 0u;
                  uint32_t index = 0u;
                };
                std::vector<CandidateDescriptorSlot> candidate_slots;
                const bool is_vulkan = device->get_api() == reshade::api::device_api::vulkan;
                const uint32_t range_slot = is_vulkan ? range.binding : range.dx_register_index;
                const uint32_t range_space = is_vulkan ? param_index : range.dx_register_space;
                if (has_reflected_resource_binds) {
                  candidate_slots.reserve(draw_details.resource_binds->size());
                  for (const auto& bind : *draw_details.resource_binds) {
                    if (bind.type != range_bind_type) continue;
                    if (bind.space != range_space) continue;
                    if (bind.slot < range_slot) continue;

                    const auto k = bind.slot - range_slot;
                    if (k >= descriptor_count) continue;

                    candidate_slots.push_back({
                        .slot = bind.slot,
                        .space = bind.space,
                        .index = k,
                    });
                  }
                } else {
                  static const uint32_t SNAPSHOT_DESCRIPTOR_RANGE_FALLBACK_MAX = 256u;
                  const auto fallback_count = std::min<uint32_t>(descriptor_count, SNAPSHOT_DESCRIPTOR_RANGE_FALLBACK_MAX);
                  candidate_slots.reserve(fallback_count);
                  for (uint32_t k = 0; k < fallback_count; ++k) {
                    candidate_slots.push_back({
                        .slot = range_slot + k,
                        .space = range_space,
                        .index = k,
                    });
                  }
                }

                const bool use_uav = range_bind_type == ResourceBind::BindType::UAV;

                for (const auto& candidate : candidate_slots) {
                  const auto offset = base_offset + candidate.index;
                  const auto& descriptor = heap_data[offset];
                  const auto slot = std::pair<uint32_t, uint32_t>(candidate.slot, candidate.space);

                  if (range_bind_type == ResourceBind::BindType::CBV) {
                    if (descriptor.type != reshade::api::descriptor_type::constant_buffer
                        || descriptor.buffer_range.buffer.handle == 0u) {
                      draw_details.constants.erase(slot);
                    } else {
                      draw_details.constants[slot] = descriptor.buffer_range;
                    }
                    continue;
                  }

                  if (!descriptor.HasResourceView()) {
                    if (use_uav) {
                      draw_details.uav_binds.erase(slot);
                    } else {
                      draw_details.srv_binds.erase(slot);
                    }
                    continue;
                  }

                  const auto resource_view = descriptor.resource_view;
                  if (resource_view.handle != 0u) {
                    auto& cached = get_cached_resource_view_details(resource_view);
                    if (cached.details.resource.handle != 0u || !is_cached_resource_view_empty(cached, resource_view)) {
                      if (use_uav) {
                        draw_details.uav_binds[slot] = cached.details;
                      } else {
                        draw_details.srv_binds[slot] = cached.details;
                      }
                      continue;
                    }
                  }

                  if (use_uav) {
                    draw_details.uav_binds.erase(slot);
                  } else {
                    draw_details.srv_binds.erase(slot);
                  }
                }
              }
            }
          });
        }
      }
    }

    draw_details.render_targets.clear();

    if (draw_method != DrawDetails::DrawMethods::DISPATCH) {
      const auto api = device->get_api();
      const auto pipeline = renodx::utils::state::GetBoundShaderPipeline(
          cmd_list,
          (api == reshade::api::device_api::d3d12 || api == reshade::api::device_api::vulkan
               ? reshade::api::pipeline_stage::pixel_shader
               : reshade::api::pipeline_stage::depth_stencil),
          &state_cache);
      const auto tracked_depth = device_data->depth_states_by_pipeline.find(pipeline.handle);
      auto depth = (tracked_depth != device_data->depth_states_by_pipeline.end()
                        ? renodx::utils::state::GetDepthAttachmentState(
                              cmd_list,
                              (tracked_depth->second.depth.has_value() ? &*tracked_depth->second.depth : nullptr),
                              tracked_depth->second.dynamic_states)
                        : renodx::utils::state::GetDepthAttachmentState(cmd_list));
      if (depth.view.handle != 0u) {
        draw_details.depth_stencil = get_cached_resource_view_details(depth.view).details;
        if (pipeline.handle != 0u && tracked_depth == device_data->depth_states_by_pipeline.end()) {
          depth.depth_enable.reset();
          depth.depth_write_enable.reset();
          depth.depth_compare_op.reset();
        }
        draw_details.depth_state = depth;
      }
      uint32_t rtv_index = 0u;
      for (auto render_target : renodx::utils::swapchain::GetRenderTargets(cmd_list)) {
        if (render_target.handle != 0u) {
          draw_details.render_targets[rtv_index] = get_cached_resource_view_details(render_target).details;
        }
        ++rtv_index;
      }
      if (draw_details.render_targets.empty() && !draw_details.depth_stencil.has_value()) {
        reshade::log::message(reshade::log::level::warning, "Draw with no RTVs");
      }
    }

    // device_data->command_list_data.push_back(*command_list_data);
    if (snapshot_trace_with_snapshot) {
      reshade::log::message(reshade::log::level::debug, std::format("Snapshot #{}", device_data->draw_details_list.size()).c_str());
    }
    device_data->AppendSnapshotRow(std::move(draw_details));
    // command_list_data->draw_details.clear();
  } else if (snapshot_device != nullptr) {
    reshade::log::message(reshade::log::level::debug, "Foreign Draw.");
  } else if (skip_draw_count != 0) {
    std::shared_lock lock(device_data->mutex);
    for (const auto& shader : get_bound_shaders().shaders) {
      const auto shader_hash = shader.shader_hash;
      if (auto pair = device_data->shader_details.find(shader_hash);
          pair != device_data->shader_details.end()) {
        auto* shader_details = &pair->second;
        if (shader_details->bypass_draw) {
          bypass_draw = true;
        }
      }
    }
  }

  if (!bypass_draw && renodx::utils::shader::GetReplaceOnBindPolicy() == false) {
    for (const auto& [stage, shader_hash] : get_bound_shaders().shaders) {
      bool use_file_replacement = false;
      {
        std::shared_lock lock(device_data->mutex);
        if (auto pair = device_data->shader_details.find(shader_hash);
            pair != device_data->shader_details.end()) {
          const auto& shader_details = pair->second;
          use_file_replacement = shader_details.shader_source == ShaderDetails::ShaderSource::DISK_SHADER
                                 && shader_details.addon_shader.empty();
        }
      }

      if (use_file_replacement) {
        renodx::utils::shader::ApplyBoundReplacement(cmd_list, stage);
      }
    }
  }

  return bypass_draw;
}

bool OnDraw(
    reshade::api::command_list* cmd_list,
    uint32_t vertex_count,
    uint32_t instance_count,
    uint32_t first_vertex,
    uint32_t first_instance) {
  return OnDraw(cmd_list, DrawDetails::DrawMethods::DRAW);
}

bool OnDispatch(reshade::api::command_list* cmd_list, uint32_t group_count_x, uint32_t group_count_y, uint32_t group_count_z) {
  return OnDraw(cmd_list, DrawDetails::DrawMethods::DISPATCH);
}

bool OnDrawIndexed(
    reshade::api::command_list* cmd_list,
    uint32_t index_count,
    uint32_t instance_count,
    uint32_t first_index,
    int32_t vertex_offset,
    uint32_t first_instance) {
  return OnDraw(cmd_list, DrawDetails::DrawMethods::DRAW_INDEXED);
}

bool OnDrawOrDispatchIndirect(
    reshade::api::command_list* cmd_list,
    reshade::api::indirect_command type,
    reshade::api::resource buffer,
    uint64_t offset,
    uint32_t draw_count,
    uint32_t stride) {
  bool is_dispatch = false;
  switch (type) {
    case reshade::api::indirect_command::unknown: {
      is_dispatch = renodx::utils::state::GetCurrentShaderHash(
                        cmd_list, reshade::api::pipeline_stage::compute_shader) != 0u;
      break;
    }
    case reshade::api::indirect_command::dispatch:
    case reshade::api::indirect_command::dispatch_mesh:
    case reshade::api::indirect_command::dispatch_rays:
      is_dispatch = true;
      break;
    default:
      break;
  }

  return OnDraw(cmd_list, is_dispatch ? DrawDetails::DrawMethods::DISPATCH
                                      : DrawDetails::DrawMethods::DRAW_INDEXED);
}

void DeactivateShader(reshade::api::device* device, uint32_t shader_hash) {
  renodx::utils::shader::RemoveRuntimeReplacements(device, {shader_hash});
}

void ActivateShader(reshade::api::device* device, uint32_t shader_hash, std::span<const uint8_t> shader_data) {
  renodx::utils::shader::AddRuntimeReplacement(device, shader_hash, shader_data);
}

std::vector<LoadedDiskShaderResult> LoadDiskShaders(reshade::api::device* device, DeviceData* data, bool activate) {
  std::unordered_map<uint32_t, renodx::utils::shader::compiler::watcher::CustomShader> custom_shaders;
  renodx::utils::shader::compiler::watcher::SetDeviceApi(device->get_api());
  if (setting_live_reload) {
    if (!renodx::utils::shader::compiler::watcher::HasChanged()) return {};
    custom_shaders = renodx::utils::shader::compiler::watcher::FlushCompiledShaders();
  } else {
    renodx::utils::shader::compiler::watcher::CompileSync();
    custom_shaders = renodx::utils::shader::compiler::watcher::GetCompiledShaders();
    (void)renodx::utils::shader::compiler::watcher::FlushCompiledShaders();
  }
  return ApplyCompiledDiskShaders(device, data, activate, custom_shaders);
}

std::vector<LoadedDiskShaderResult> ApplyCompiledDiskShaders(
    reshade::api::device* device, DeviceData* data, bool activate,
    const std::unordered_map<uint32_t, renodx::utils::shader::compiler::watcher::CustomShader>& custom_shaders) {
  std::vector<LoadedDiskShaderResult> results;
  results.reserve(custom_shaders.size());
  for (const auto& [shader_hash, custom_shader] : custom_shaders) {
    reshade::log::message(reshade::log::level::debug, "new shaders");
    auto* details = data->GetShaderDetails(shader_hash);
    details->disk_shader = custom_shader;

    auto result = LoadedDiskShaderResult{
        .shader_hash = shader_hash,
        .file_path = custom_shader.file_path,
        .removed = custom_shader.removed,
        .compilation_ok = custom_shader.IsCompilationOK(),
        .activated = false,
    };

    if (activate) {
      details->shader_source = ShaderDetails::ShaderSource::DISK_SHADER;
      DeactivateShader(device, shader_hash);

      if (!custom_shader.removed && custom_shader.IsCompilationOK()) {
        const auto& shader_data = details->disk_shader->GetCompilationData();
        ActivateShader(device, shader_hash, shader_data);
        result.activated = true;
      }
    }

    results.push_back(std::move(result));
  }

  return results;
}

bool RenderFileAlias(std::optional<renodx::utils::shader::compiler::watcher::CustomShader>& disk_shader) {
  if (!disk_shader.has_value()) return false;
  // Has custom shader file
  std::string file_alias = disk_shader->GetFileAlias();
  if (disk_shader->IsCompilationOK()) {
    if (file_alias.empty()) {
      ImGui::TextColored(ImVec4(0, 255, 0, 128), "Custom");
    } else {
      ImGui::TextColored(ImVec4(0, 255, 0, 255), "%s", file_alias.c_str());
    }
  } else {
    if (file_alias.empty()) {
      ImGui::TextColored(ImVec4(255, 0, 0, 128), "Custom");
    } else {
      ImGui::TextColored(ImVec4(255, 0, 0, 255), "%s", file_alias.c_str());
    }
  }
  return true;
}

void RenderMenuBar(reshade::api::device* device, DeviceData* data) {
  if (ImGui::BeginMenuBar()) {
    ImGui::PushID("##SnapshotButton");
    ImGui::BeginDisabled(snapshot_device != nullptr);
    if (ImGui::MenuItem("Snapshot")) {
      QueueSnapshotCapture(device);
    }
    ImGui::EndDisabled();
    ImGui::PopID();

    ImGui::PushID("##menu_shaders_auto_dump");
    ImGui::MenuItem("Auto Dump", "", &setting_auto_dump);
    ImGui::PopID();

    ImGui::PushID("##menu_shaders_dump");
    if (ImGui::MenuItem(std::format("Dump Shaders ({})", renodx::utils::shader::dump::GetPendingDumpCount()).c_str(), "", false, !setting_auto_dump)) {
      renodx::utils::shader::dump::DumpAllPending();
    }
    ImGui::PopID();

    ImGui::PushID("##menu_shaders_auto_load");
    ImGui::MenuItem("Live Shaders", "", &setting_live_reload);
    ImGui::PopID();

    ImGui::PushID("##menu_shaders_load");
    if (ImGui::MenuItem(std::format("Load Shaders ({})", renodx::utils::shader::compiler::watcher::custom_shaders_count.load()).c_str())) {
      setting_live_reload = false;
      LoadDiskShaders(device, data, true);
    }
    ImGui::PopID();

    ImGui::PushID("##menu_shaders_auto_load");
    if (ImGui::MenuItem(std::format("Unload Shaders", renodx::utils::shader::runtime_replacement_count.load()).c_str())) {
      setting_live_reload = false;
      renodx::utils::shader::RemoveRuntimeReplacements(device);
      renodx::utils::shader::compiler::watcher::CompileSync();
    }
    ImGui::PopID();

    ImGui::PushID("##TraceButton");
    if (ImGui::MenuItem("Trace")) {
      renodx::utils::trace::trace_scheduled_device = device;
    }
    ImGui::PopID();

    ImGui::EndMenuBar();
  }
}

void RenderNavRail(reshade::api::device* device, DeviceData* data) {
  if (ImGui::BeginChild("##NavRail", ImVec2(SETTING_NAV_RAIL_SIZE, 0))) {
    for (auto i = 0; i < SETTING_NAV_TITLES.size(); ++i) {
      auto* font = ImGui::GetFont();
      auto old_scale = font->Scale;
      auto previous_font_size = ImGui::GetFontSize();
      font->Scale *= SETTING_NAV_RAIL_SIZE / previous_font_size;
      ImGui::PushFont(font);
      auto current_font_size = ImGui::GetFontSize();

      bool selected = setting_nav_item == i;
      if (!selected) {
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
      }
      ImGui::PushID(std::format("##nav_rail_{}", i).c_str());
      if (ImGui::Button(
              SETTING_NAV_TITLES[i].second,
              ImVec2(SETTING_NAV_RAIL_SIZE, SETTING_NAV_RAIL_SIZE))) {
        setting_nav_item = i;
      }
      ImGui::PopID();
      if (!selected) {
        ImGui::PopStyleColor();
      }

      font->Scale = old_scale;
      ImGui::PopFont();

      ImGui::SetItemTooltip("%s", SETTING_NAV_TITLES[i].first);
    }
  }
  ImGui::EndChild();
}

enum CapturePaneColumns : uint8_t {
  CAPTURE_PANE_COLUMN_TYPE,
  CAPTURE_PANE_COLUMN_REF,
  CAPTURE_PANE_COLUMN_INFO,
  CAPTURE_PANE_COLUMN_REFLECTION,
  //
  CAPTURE_PANE_COLUMN_COUNT
};

void RenderCapturePane(reshade::api::device* device, DeviceData* data) {
  static ImGuiTreeNodeFlags tree_node_flags = ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_SpanFullWidth;
  if (ImGui::BeginTable(
          "##SnapshotTree",
          CAPTURE_PANE_COLUMN_COUNT,
          ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuterH | ImGuiTableFlags_Resizable | ImGuiTableFlags_Hideable
              | ImGuiTableFlags_NoBordersInBody | ImGuiTableFlags_ScrollY,
          ImVec2(-4, -4))) {
    const auto char_width = ImGui::CalcTextSize("0").x;
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthFixed, char_width * 16.0f);
    ImGui::TableSetupColumn("Ref", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthFixed, char_width * 18.0f);
    ImGui::TableSetupColumn("Info", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthFixed, char_width * 24.0f);
    ImGui::TableSetupColumn("Reflection", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthStretch, -1.f);
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    // Row height must include CellPadding.y on both sides. Using the wrong
    // value causes the ImGuiListClipper to underreport total content height,
    // clipping the bottom rows and miscalculating scroll-to-row offsets.
    const float snapshot_row_height = ImGui::GetFrameHeight() + (ImGui::GetStyle().CellPadding.y * 2.0f);
    const uint32_t snapshot_row_layout_key =
        (snapshot_pane_show_vertex_shaders ? 1u << 0u : 0u)
        | (snapshot_pane_show_pixel_shaders ? 1u << 1u : 0u)
        | (snapshot_pane_show_compute_shaders ? 1u << 2u : 0u)
        | (snapshot_pane_filter_resources_by_shader_use ? 1u << 3u : 0u)
        | (snapshot_pane_expand_all_nodes ? 1u << 4u : 0u)
        | (snapshot_pane_show_non_executed_command_lists ? 1u << 5u : 0u);

    int current_model_row = -1;

    // Called from render_draw_row after the tree node. For draw-level nav,
    // scrolls here. For shader-level nav, defers to focus_pending_shader.
    const auto focus_pending_draw = [&](int draw_index) {
      if (draw_index == snapshot_nav.target_draw_index) {
        if (snapshot_nav.HasShaderTarget()) return;

        ImGui::SetItemDefaultFocus();
        snapshot_nav.ScrollToRow(current_model_row, snapshot_row_height, data->snapshot_rows_generation);
      }
    };

    // Called from render_shader_row. Matches on draw index + shader hash
    // to scroll to the exact shader row, not just the parent draw.
    const auto focus_pending_shader = [&](const SnapshotRow& row) {
      if (snapshot_nav.HasShaderTarget()
          && row.draw_index == snapshot_nav.target_draw_index
          && row.shader_hash == snapshot_nav.target_shader_hash) {
        snapshot_nav.ScrollToRow(current_model_row, snapshot_row_height, data->snapshot_rows_generation);
      }
    };

    const auto render_draw_row = [&](const SnapshotRow& row, bool& next_tree_open) {
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto flags = tree_node_flags;
        if (row.default_open) {
          flags |= ImGuiTreeNodeFlags_DefaultOpen;
        }
        ImGui::PushID(row.id_seed);
        next_tree_open = ImGui::TreeNodeEx("", flags, "%s", row.draw_details->DrawMethodString().c_str());
        focus_pending_draw(row.draw_index);
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("%03d", row.draw_index);
      }
    };

    const auto render_constant_buffer_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.constant_buffer_handle = row.buffer_range->buffer.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, (row.space == 0u) ? "CB%d" : "CB%d,space%d", row.slot, row.space);
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
          selection.is_pinned = true;
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.buffer_range->buffer.handle);
      }

      if ((ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION))) {
        // auto tag = renodx::utils::trace::GetDebugName(device->get_api(), buffer_range.buffer.handle);
        // if (tag.has_value()) {
        //   ImGui::TextUnformatted(tag->c_str());
        // }
      }
    };

    const auto render_shader_row = [&](const SnapshotRow& row) {
      auto* shader_details = data->GetShaderDetails(row.shader_hash);
      std::optional<std::string> pipeline_tag;
      renodx::utils::shader::UpdatePipelineShaderDetails(row.pipeline_bind->pipeline, [&](auto& pipeline_details) {
        if (!pipeline_details.tag.has_value()) {
          pipeline_details.tag.emplace();
          if (data->live_pipelines.contains(row.pipeline_bind->pipeline.handle)) {
            auto result = renodx::utils::trace::GetDebugName(device->get_api(), row.pipeline_bind->pipeline);
            if (result.has_value()) {
              pipeline_details.tag.emplace(result->begin(), result->end());
            }
          }
        }
        if (pipeline_details.tag.has_value() && !pipeline_details.tag->empty()) {
          pipeline_tag.emplace(pipeline_details.tag->begin(), pipeline_details.tag->end());
        }
  });

      SettingSelection search = {.shader_hash = row.shader_hash};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::AlignTextToFramePadding();
        ImGui::Text("0x%08X", row.shader_hash);
        auto set_pair = data->shader_draw_indexes.find(row.shader_hash);
        if (set_pair != data->shader_draw_indexes.end()) {
          const auto& set = set_pair->second;
          auto it = set.find(static_cast<uint32_t>(row.draw_index));
          if (it != set.end() && set.size() > 1) {
            const auto& style = ImGui::GetStyle();
            const float text_baseline_offset = style.FramePadding.y;
            int new_index = -1;

            auto prev_it = it;
            const bool has_prev = it != set.begin();
            if (has_prev) {
              --prev_it;
            }

            auto next_it = it;
            ++next_it;
            const bool has_next = next_it != set.end();

            const auto render_nav_button = [&](const char* id, bool disabled, int target_index) {
              ImGui::SameLine(0.0f, style.ItemInnerSpacing.x);
              ImGui::BeginDisabled(disabled);
              const float original_cursor_y = ImGui::GetCursorPosY();
              const float text_line_height = ImGui::GetTextLineHeight();
              const float nav_button_size = text_line_height;
              const ImVec2 nav_button_dimensions(nav_button_size, nav_button_size);
              const float icon_box_size = nav_button_size * 0.5f;
              const float target_icon_size = std::max(1.0f, icon_box_size - 2.0f);
              const float icon_button_padding = std::max(0.0f, (nav_button_size - icon_box_size) * 0.5f);
              const float icon_text_align_y = std::min(1.0f, 0.5f + (2.0f / nav_button_size));
              auto* font = ImGui::GetFont();
              const float current_scaled_font_size = ImGui::GetFontSize();
              const float current_base_font_size = style.FontSizeBase;
              const float target_icon_base_size =
                  (current_scaled_font_size > 0.0f)
                      ? (current_base_font_size * target_icon_size) / current_scaled_font_size
                      : current_base_font_size;
              const float button_cursor_y = original_cursor_y + text_baseline_offset + ((text_line_height - nav_button_size) * 0.5f);
              ImGui::PushFont(font, target_icon_base_size);
              ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(icon_button_padding, icon_button_padding));
              ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, nav_button_size * 0.5f);
              ImGui::PushStyleVar(ImGuiStyleVar_ButtonTextAlign, ImVec2(0.5f, icon_text_align_y));
              ImGui::SetCursorPosY(button_cursor_y);
              const char* label = std::string_view(id) == "##prev"
                                      ? renodx::utils::icons::View(renodx::utils::icons::CHEVRON_LEFT)
                                      : renodx::utils::icons::View(renodx::utils::icons::CHEVRON_RIGHT);
              if (ImGui::Button(label, nav_button_dimensions)) {
                new_index = target_index;
              }
              ImGui::SetCursorPosY(original_cursor_y);
              ImGui::PopStyleVar(3);
              ImGui::PopFont();
              ImGui::EndDisabled();
            };

            ImGui::PushID(row.id_seed);
            render_nav_button("##prev", !has_prev, has_prev ? *prev_it : -1);
            render_nav_button("##next", !has_next, has_next ? *next_it : -1);
            ImGui::PopID();

            if (new_index != -1) {
              snapshot_nav.target_draw_index = new_index;
              snapshot_nav.target_shader_hash = row.shader_hash;
              snapshot_nav.source_snapshot_rows_generation = data->snapshot_rows_generation;
              snapshot_nav.source_model_row = current_model_row;
              snapshot_nav.source_scroll_y = ImGui::GetScrollY();

              MakeSelectionCurrent(selection);
            }
          }
        }
      }

      auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                          | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                          | selection.GetTreeNodeFlags();

      // Fallback to subobject
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        ImGui::PushID(row.id_seed);
        if (shader_details->program_version.has_value()) {
          ImGui::TreeNodeEx("", bullet_flags, "%s_%d_%d",
                            shader_details->program_version->GetKindAbbr(),
                            shader_details->program_version->GetMajor(),
                            shader_details->program_version->GetMinor());
        } else {
          std::stringstream s;
          s << shader_details->shader_type;
          ImGui::TreeNodeEx("", bullet_flags, "%s", s.str().c_str());
        }
        ImGui::PopID();
        if (!snapshot_nav.IsPending()) {
          if (ImGui::IsItemClicked()) {
            MakeSelectionCurrent(selection);
            ImGui::SetItemDefaultFocus();
          }
          if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            selection.is_pinned = true;
          }
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        RenderFileAlias(shader_details->disk_shader);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)) {
        auto entrypoint = GetEntryPointForShaderDetails(device, data, shader_details);
        if (!entrypoint.empty() && entrypoint != "main") {
          ImGui::TextUnformatted(entrypoint.c_str());
        } else if (pipeline_tag.has_value()) {
          ImGui::TextUnformatted(pipeline_tag->c_str());
        }
      }

      focus_pending_shader(row);
    };

    const auto render_srv_row = [&](const SnapshotRow& row, bool& next_tree_open) {
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        ImGui::PushID(row.id_seed);
        next_tree_open = ImGui::TreeNodeEx(
            "",
            tree_node_flags | ImGuiTreeNodeFlags_DefaultOpen,
            (row.space == 0u) ? "T%d" : "T%d,space%d", row.slot, row.space);
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource_view.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;
        s << row.resource_view_details->resource_view_desc.format;
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_view_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_view_reflection.c_str());
      }
    };

    const auto render_srv_resource_row = [&](const SnapshotRow& row) {
      SettingSelection search = {
          .resource_handle = row.resource_view_details->resource.handle,
          .resource_view_handle = row.resource_view_details->resource_view.handle,
      };
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Resource");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          selection.resource_view_handle = search.resource_view_handle;
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;

        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::buffer) {
          s << "Buffer (" << row.resource_view_details->resource_desc.buffer.size << " bytes)";
        } else {
          s << row.resource_view_details->resource_desc.texture.format;
        }
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_reflection.c_str());
      }
    };

    const auto render_srv_dimensions_row = [&](const SnapshotRow& row) {
      SettingSelection search = {
          .resource_handle = row.resource_view_details->resource.handle,
          .resource_view_handle = row.resource_view_details->resource_view.handle,
      };
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Dimensions");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          selection.resource_view_handle = search.resource_view_handle;
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::texture_3d) {
          ImGui::Text("%dx%dx%d", row.resource_view_details->resource_desc.texture.width, row.resource_view_details->resource_desc.texture.height, row.resource_view_details->resource_desc.texture.depth_or_layers);
        } else {
          ImGui::Text("%dx%d", row.resource_view_details->resource_desc.texture.width, row.resource_view_details->resource_desc.texture.height);
        }
      }
    };

    const auto render_uav_row = [&](const SnapshotRow& row, bool& next_tree_open) {
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        ImGui::PushID(row.id_seed);
        next_tree_open = ImGui::TreeNodeEx(
            "",
            tree_node_flags | ImGuiTreeNodeFlags_DefaultOpen,
            (row.space == 0u) ? "UAV%d" : "UAV%d,space%d", row.slot, row.space);
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource_view.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;
        s << row.resource_view_details->resource_view_desc.format;
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_view_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_view_reflection.c_str());
      }
    };

    const auto render_uav_resource_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Resource");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;
        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::buffer) {
          s << "Buffer (" << row.resource_view_details->resource_desc.buffer.size << " bytes)";
        } else {
          s << row.resource_view_details->resource_desc.texture.format;
        }
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_reflection.c_str());
      }
    };

    const auto render_uav_dimensions_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Dimensions");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::texture_3d) {
          ImGui::Text(
              "%dx%dx%d",
              row.resource_view_details->resource_desc.texture.width,
              row.resource_view_details->resource_desc.texture.height,
              row.resource_view_details->resource_desc.texture.depth_or_layers);
        } else {
          ImGui::Text(
              "%dx%d",
              row.resource_view_details->resource_desc.texture.width,
              row.resource_view_details->resource_desc.texture.height);
        }
      }
    };

    const auto render_rtv_row = [&](const SnapshotRow& row, bool& next_tree_open) {
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        ImGui::PushID(row.id_seed);
        next_tree_open = ImGui::TreeNodeEx(
            "",
            tree_node_flags | ImGuiTreeNodeFlags_DefaultOpen,
            "RTV%d",
            row.rtv_index);
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource_view.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;
        s << row.resource_view_details->resource_view_desc.format;
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_rtv_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_view_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_view_reflection.c_str());
      }
    };

    const auto render_rtv_resource_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Resource");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::stringstream s;
        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::buffer) {
          s << "Buffer (" << row.resource_view_details->resource_desc.buffer.size << " bytes)";
        } else {
          s << row.resource_view_details->resource_desc.texture.format;
        }
        if (row.resource_view_details->is_swapchain) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_upgraded) {
          ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
        } else if (row.resource_view_details->is_res_cloned) {
          ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REFLECTION)
          && !row.resource_view_details->resource_reflection.empty()) {
        ImGui::TextUnformatted(row.resource_view_details->resource_reflection.c_str());
      }
    };

    const auto render_rtv_dimensions_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Dimensions");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource_view_details->resource.handle);
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        if (row.resource_view_details->resource_desc.type == reshade::api::resource_type::texture_3d) {
          ImGui::Text("%dx%dx%d",
                      row.resource_view_details->resource_desc.texture.width,
                      row.resource_view_details->resource_desc.texture.height,
                      row.resource_view_details->resource_desc.texture.depth_or_layers);
        } else {
          ImGui::Text("%dx%d",
                      row.resource_view_details->resource_desc.texture.width,
                      row.resource_view_details->resource_desc.texture.height);
        }
      }
    };

    const auto render_rtv_blend_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);

      const auto& blend_desc = row.draw_details->blend_desc.value();

      const auto& alpha_to_coverage_enable = blend_desc.alpha_to_coverage_enable;
      const auto& blend_enable = blend_desc.blend_enable[row.rtv_index];
      const auto& logic_op_enable = blend_desc.logic_op_enable[row.rtv_index];
      const auto& source_color_blend_factor = blend_desc.source_color_blend_factor[row.rtv_index];
      const auto& dest_color_blend_factor = blend_desc.dest_color_blend_factor[row.rtv_index];
      const auto& color_blend_op = blend_desc.color_blend_op[row.rtv_index];
      const auto& source_alpha_blend_factor = blend_desc.source_alpha_blend_factor[row.rtv_index];
      const auto& dest_alpha_blend_factor = blend_desc.dest_alpha_blend_factor[row.rtv_index];
      const auto& alpha_blend_op = blend_desc.alpha_blend_op[row.rtv_index];
      const auto& blend_constant = blend_desc.blend_constant;
      const auto& logic_op = blend_desc.logic_op[row.rtv_index];
      const auto& render_target_write_mask = blend_desc.render_target_write_mask[row.rtv_index];

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Blend");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      static const std::vector<std::pair<std::string, reshade::api::blend_desc>> KNOWN_BLENDS = {
          // Porter-Duff Modes: https://graphics.pixar.com/library/Compositing/paper.pdf
          // https://developer.android.com/reference/android/graphics/PorterDuff.Mode
          {"CLEAR", reshade::api::blend_desc{
                        .source_color_blend_factor = {reshade::api::blend_factor::zero},
                        .dest_color_blend_factor = {reshade::api::blend_factor::zero},
                        .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                        .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                    }},
          {"SRC", reshade::api::blend_desc{
                      .source_color_blend_factor = {reshade::api::blend_factor::one},
                      .dest_color_blend_factor = {reshade::api::blend_factor::zero},
                      .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                      .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                  }},
          {"DST", reshade::api::blend_desc{
                      .source_color_blend_factor = {reshade::api::blend_factor::zero},
                      .dest_color_blend_factor = {reshade::api::blend_factor::one},
                      .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                      .dest_alpha_blend_factor = {reshade::api::blend_factor::one},
                  }},
          {"SRC_OVER", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                       }},
          {"DST_OVER", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one},
                       }},
          {"SRC_IN", reshade::api::blend_desc{
                         .source_color_blend_factor = {reshade::api::blend_factor::dest_alpha},
                         .dest_color_blend_factor = {reshade::api::blend_factor::zero},
                         .source_alpha_blend_factor = {reshade::api::blend_factor::dest_alpha},
                         .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                     }},
          {"DEST_IN", reshade::api::blend_desc{
                          .source_color_blend_factor = {reshade::api::blend_factor::zero},
                          .dest_color_blend_factor = {reshade::api::blend_factor::source_alpha},
                          .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                          .dest_alpha_blend_factor = {reshade::api::blend_factor::source_alpha},
                      }},
          {"SRC_OUT", reshade::api::blend_desc{
                          .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                          .dest_color_blend_factor = {reshade::api::blend_factor::zero},
                          .source_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                          .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                      }},
          {"DEST_OUT", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                       }},
          {"SRC_ATOP", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::dest_alpha},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                       }},

          {"SRC_ATOP", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::source_alpha},
                       }},

          {"DST_ATOP", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::source_alpha},
                       }},

          {"XOR", reshade::api::blend_desc{
                      .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                      .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                      .source_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                      .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                  }},

          {"PLUS", reshade::api::blend_desc{
                       .source_color_blend_factor = {reshade::api::blend_factor::one},
                       .dest_color_blend_factor = {reshade::api::blend_factor::one},
                       .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                       .dest_alpha_blend_factor = {reshade::api::blend_factor::one},
                   }},
          // Alternate
          {"SRC_ATOP", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one},
                       }},

          // Alternate
          {"DST_ATOP", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                           .dest_color_blend_factor = {reshade::api::blend_factor::source_alpha},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                       }},

          // Custom
          {"SRC_ADD", reshade::api::blend_desc{
                          .source_color_blend_factor = {reshade::api::blend_factor::one},
                          .dest_color_blend_factor = {reshade::api::blend_factor::one},
                          .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                          .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                      }},
          {"SRC_ADD_SAT", reshade::api::blend_desc{
                              .source_color_blend_factor = {reshade::api::blend_factor::one},
                              .dest_color_blend_factor = {reshade::api::blend_factor::one},
                              .source_alpha_blend_factor = {reshade::api::blend_factor::source_alpha_saturate},
                              .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                          }},
          {"DEST_ADD", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::one},
                           .dest_color_blend_factor = {reshade::api::blend_factor::one},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::one},
                       }},
          {"SRC_ADD_SAT", reshade::api::blend_desc{
                              .source_color_blend_factor = {reshade::api::blend_factor::one},
                              .dest_color_blend_factor = {reshade::api::blend_factor::one},
                              .source_alpha_blend_factor = {reshade::api::blend_factor::source_alpha_saturate},
                              .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                          }},
          {"MULTIPLY", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::dest_color},
                           .dest_color_blend_factor = {reshade::api::blend_factor::zero},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::dest_alpha},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::zero},
                       }},

          {"MULTIPLY", reshade::api::blend_desc{
                           .source_color_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_color_blend_factor = {reshade::api::blend_factor::source_color},
                           .source_alpha_blend_factor = {reshade::api::blend_factor::zero},
                           .dest_alpha_blend_factor = {reshade::api::blend_factor::dest_alpha},
                       }},

          {"SCREEN", reshade::api::blend_desc{
                         .source_color_blend_factor = {reshade::api::blend_factor::one},
                         .dest_color_blend_factor = {reshade::api::blend_factor::one_minus_source_color},
                         .source_alpha_blend_factor = {reshade::api::blend_factor::one},
                         .dest_alpha_blend_factor = {reshade::api::blend_factor::one_minus_dest_alpha},
                     }},
      };

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::string details = "Unknown";
        for (const auto& [name, known_blend] : KNOWN_BLENDS) {
          if (known_blend.color_blend_op[0] == color_blend_op
              && known_blend.alpha_blend_op[0] == alpha_blend_op
              && known_blend.source_color_blend_factor[0] == source_color_blend_factor
              && known_blend.dest_color_blend_factor[0] == dest_color_blend_factor
              && known_blend.source_alpha_blend_factor[0] == source_alpha_blend_factor
              && known_blend.dest_alpha_blend_factor[0] == dest_alpha_blend_factor) {
            details = name;
            break;
          }
        }

        // Unknown?
        // (sc * 0) + (1 - sc)* dc = dc - sc * dc;
        // (sa * 0) + (1 - sa)* da = d - s * d;

        if (alpha_to_coverage_enable) {
          details += " | Alpha to Coverage";
        }
        if (logic_op_enable) {
          details += " | Logic Op";
        }
        ImGui::TextUnformatted(details.c_str());
        if (ImGui::IsItemHovered()) {
          std::stringstream tooltip;
          tooltip << "Matched Label: " << details << "\n";
          tooltip << "BlendEnable: " << (blend_enable ? "true" : "false") << "\n";
          tooltip << "ColorOp: " << color_blend_op << "\n";
          tooltip << "SrcColor: " << source_color_blend_factor << "\n";
          tooltip << "DstColor: " << dest_color_blend_factor << "\n";
          tooltip << "AlphaOp: " << alpha_blend_op << "\n";
          tooltip << "SrcAlpha: " << source_alpha_blend_factor << "\n";
          tooltip << "DstAlpha: " << dest_alpha_blend_factor << "\n";
          tooltip << "WriteMask: 0x" << std::hex << static_cast<uint32_t>(render_target_write_mask) << std::dec << "\n";
          tooltip << "AlphaToCoverage: " << (alpha_to_coverage_enable ? "true" : "false") << "\n";
          tooltip << "LogicOpEnable: " << (logic_op_enable ? "true" : "false") << "\n";
          tooltip << "LogicOp: " << logic_op << "\n";
          tooltip << "BlendConst: ("
                  << blend_constant[0] << ", "
                  << blend_constant[1] << ", "
                  << blend_constant[2] << ", "
                  << blend_constant[3] << ")";
          ImGui::SetItemTooltip("%s", tooltip.str().c_str());
        }
      }
    };

    const auto render_rtv_write_mask_row = [&](const SnapshotRow& row) {
      const auto& blend_desc = row.draw_details->blend_desc.value();
      SettingSelection search = {.resource_handle = row.resource_view_details->resource.handle};
      auto& selection = GetSelection(search);
      const auto& render_target_write_mask = blend_desc.render_target_write_mask[row.rtv_index];

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Write Mask");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        std::string details;
        if ((render_target_write_mask & 0x1) != 0) {
          details += "R";
        }
        if ((render_target_write_mask & 0x2) != 0) {
          details += "G";
        }
        if ((render_target_write_mask & 0x4) != 0) {
          details += "B";
        }
        if ((render_target_write_mask & 0x8) != 0) {
          details += "A";
        }

        if (details.empty()) {
          details = "(none)";
        }

        ImGui::TextUnformatted(details.c_str());
      }
    };

    const auto render_copy_source_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Source");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource.handle);
      }
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        reshade::api::resource_desc desc = {};
        bool is_swap_chain = false;
        bool upgraded = false;
        bool has_clone = false;
        const auto found_info = renodx::utils::resource::GetResourceInfo(row.resource, [&](const renodx::utils::resource::ResourceInfo& info) {
          desc = info.desc;
          is_swap_chain = info.is_swap_chain;
          upgraded = info.upgraded;
          has_clone = info.clone.handle != 0u;
        });
        if (found_info) {
          std::stringstream s;
          if (desc.type == reshade::api::resource_type::buffer) {
            s << "Buffer (" << desc.buffer.size << " bytes)";
          } else {
            s << desc.texture.format;
          }
          if (is_swap_chain) {
            ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
          } else if (upgraded) {
            ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
          } else if (has_clone) {
            ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
          } else {
            ImGui::TextUnformatted(s.str().c_str());
          }
        }
      }
    };

    const auto render_copy_destination_row = [&](const SnapshotRow& row) {
      SettingSelection search = {.resource_handle = row.resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_TYPE)) {
        auto bullet_flags = tree_node_flags | ImGuiTreeNodeFlags_Leaf
                            | ImGuiTreeNodeFlags_Bullet | ImGuiTreeNodeFlags_NoTreePushOnOpen
                            | selection.GetTreeNodeFlags();
        ImGui::PushID(row.id_seed);
        ImGui::TreeNodeEx("", bullet_flags, "Destination");
        ImGui::PopID();
        if (ImGui::IsItemClicked()) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
      }
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_REF)) {
        ImGui::Text("0x%016llX", row.resource.handle);
      }
      if (ImGui::TableSetColumnIndex(CAPTURE_PANE_COLUMN_INFO)) {
        reshade::api::resource_desc desc = {};
        bool is_swap_chain = false;
        bool upgraded = false;
        bool has_clone = false;
        const auto found_info = renodx::utils::resource::GetResourceInfo(row.resource, [&](const renodx::utils::resource::ResourceInfo& info) {
          desc = info.desc;
          is_swap_chain = info.is_swap_chain;
          upgraded = info.upgraded;
          has_clone = info.clone.handle != 0u;
        });
        if (found_info) {
          std::stringstream s;
          if (desc.type == reshade::api::resource_type::buffer) {
            s << "Buffer (" << desc.buffer.size << " bytes)";
          } else {
            s << desc.texture.format;
          }
          if (is_swap_chain) {
            ImGui::TextColored(ImVec4(0.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
          } else if (upgraded) {
            ImGui::TextColored(ImVec4(0.f, 1.f, 1.f, 1.f), "%s", s.str().c_str());
          } else if (has_clone) {
            ImGui::TextColored(ImVec4(1.f, 1.f, 0.f, 1.f), "%s", s.str().c_str());
          } else {
            ImGui::TextUnformatted(s.str().c_str());
          }
        }
      }
    };

    bool snapshot_layout_dirty = false;
    std::vector<int> collapsed_tree_rows;
    const auto render_capture_pane_rows = [&](int display_start, int display_end) -> int {
      int rendered_row_count = 0;
      std::vector<int> current_tree_stack;
      std::vector<bool> current_tree_stack_manual;

      const auto pop_snapshot_tree = [&](bool manual_push) {
        if (manual_push) {
          ImGui::Unindent();
          ImGui::PopID();
        } else {
          ImGui::TreePop();
        }
      };

      const auto push_snapshot_tree = [&](const SnapshotRow& row) {
        ImGui::PushID(row.id_seed);
        ImGui::Indent();
      };

      const auto get_ancestor_chain = [&](int row_model_index) {
        std::vector<int> chain;
        int parent_row_index = data->snapshot_rows[static_cast<size_t>(row_model_index)].parent_row_index;
        while (parent_row_index >= 0) {
          chain.push_back(parent_row_index);
          parent_row_index = data->snapshot_rows[static_cast<size_t>(parent_row_index)].parent_row_index;
        }
        std::reverse(chain.begin(), chain.end());
        return chain;
      };

      const auto has_collapsed_ancestor = [&](const std::vector<int>& chain) {
        for (const auto ancestor_row_index : chain) {
          if (std::ranges::find(collapsed_tree_rows, ancestor_row_index) != collapsed_tree_rows.end()) {
            return true;
          }
        }
        return false;
      };

      const auto sync_snapshot_tree_stack = [&](const std::vector<int>& target_chain) {
        size_t common_prefix = 0u;
        while (common_prefix < current_tree_stack.size()
               && common_prefix < target_chain.size()
               && current_tree_stack[common_prefix] == target_chain[common_prefix]) {
          ++common_prefix;
        }
        while (current_tree_stack.size() > common_prefix) {
          pop_snapshot_tree(current_tree_stack_manual.back());
          current_tree_stack.pop_back();
          current_tree_stack_manual.pop_back();
        }
        for (size_t i = common_prefix; i < target_chain.size(); ++i) {
          const auto& ancestor_row = data->snapshot_rows[static_cast<size_t>(target_chain[i])];
          push_snapshot_tree(ancestor_row);
          current_tree_stack.push_back(target_chain[i]);
          current_tree_stack_manual.push_back(true);
        }
      };

      for (int row_model_index = display_start; row_model_index < display_end; ++row_model_index) {
        const auto& row = data->snapshot_rows[static_cast<size_t>(row_model_index)];
        const auto ancestor_chain = get_ancestor_chain(row_model_index);
        if (has_collapsed_ancestor(ancestor_chain)) {
          continue;
        }

        sync_snapshot_tree_stack(ancestor_chain);
        ImGui::TableNextRow(ImGuiTableRowFlags_None, snapshot_row_height);
        ++rendered_row_count;
        current_model_row = row_model_index;

        bool next_tree_open = false;

        switch (row.kind) {
          case SnapshotRow::Kind::DRAW: {
            render_draw_row(row, next_tree_open);
            break;
          }
          case SnapshotRow::Kind::CONSTANT_BUFFER: {
            render_constant_buffer_row(row);
            break;
          }
          case SnapshotRow::Kind::SHADER: {
            render_shader_row(row);
            break;
          }
          case SnapshotRow::Kind::SRV: {
            render_srv_row(row, next_tree_open);
            break;
          }
          case SnapshotRow::Kind::SRV_RESOURCE: {
            render_srv_resource_row(row);
            break;
          }
          case SnapshotRow::Kind::SRV_DIMENSIONS: {
            render_srv_dimensions_row(row);
            break;
          }
          case SnapshotRow::Kind::UAV: {
            render_uav_row(row, next_tree_open);
            break;
          }
          case SnapshotRow::Kind::UAV_RESOURCE: {
            render_uav_resource_row(row);
            break;
          }
          case SnapshotRow::Kind::UAV_DIMENSIONS: {
            render_uav_dimensions_row(row);
            break;
          }
          case SnapshotRow::Kind::RTV: {
            render_rtv_row(row, next_tree_open);
            break;
          }
          case SnapshotRow::Kind::RTV_RESOURCE: {
            render_rtv_resource_row(row);
            break;
          }
          case SnapshotRow::Kind::RTV_DIMENSIONS: {
            render_rtv_dimensions_row(row);
            break;
          }
          case SnapshotRow::Kind::RTV_BLEND: {
            render_rtv_blend_row(row);
            break;
          }

          case SnapshotRow::Kind::RTV_WRITE_MASK: {
            render_rtv_write_mask_row(row);
            break;
          }
          case SnapshotRow::Kind::COPY_SOURCE: {
            render_copy_source_row(row);
            break;
          }
          case SnapshotRow::Kind::COPY_DESTINATION: {
            render_copy_destination_row(row);
            break;
          }
        }

        if (row.is_tree) {
          if (next_tree_open != row.cached_open) {
            snapshot_layout_dirty = true;
            if (!next_tree_open) {
              collapsed_tree_rows.push_back(row_model_index);
            }
          }
          if (next_tree_open) {
            current_tree_stack.push_back(row_model_index);
            current_tree_stack_manual.push_back(false);
          }
        }
      }

      while (!current_tree_stack.empty()) {
        pop_snapshot_tree(current_tree_stack_manual.back());
        current_tree_stack.pop_back();
        current_tree_stack_manual.pop_back();
      }

      return rendered_row_count;
    };
    const auto rebuild_snapshot_rows = [&]() {
      const auto get_tree_node_open_state = [&](int id_seed, bool default_open) {
        ImGui::PushID(id_seed);
        const ImGuiID state_id = ImGui::GetID("");
        ImGui::PopID();
        return ImGui::GetStateStorage()->GetInt(state_id, default_open ? 1 : 0) != 0;
      };

      data->snapshot_rows.clear();
      data->snapshot_rows.reserve(data->draw_details_list.size() * 8u);

      int row_index = 0x2000;
      const auto append_row = [&](SnapshotRow row) {
        data->snapshot_rows.push_back(row);
        return static_cast<int>(data->snapshot_rows.size()) - 1;
      };
      const auto append_shader_rows = [&](const DrawDetails& draw_details, int draw_index, int draw_row_index, int& row_index) {
        for (const auto& pipeline_bind : draw_details.pipeline_binds) {
          for (const auto& shader_hash : pipeline_bind.shader_hashes) {
            auto* shader_details = data->GetShaderDetails(shader_hash);
            switch (shader_details->shader_type) {
              case reshade::api::pipeline_stage::vertex_shader:
                if (!snapshot_pane_show_vertex_shaders) continue;
                break;
              case reshade::api::pipeline_stage::pixel_shader:
                if (!snapshot_pane_show_pixel_shaders) continue;
                break;
              case reshade::api::pipeline_stage::compute_shader:
                if (!snapshot_pane_show_compute_shaders) continue;
                break;
              default:
                break;
            }

            ++row_index;
            append_row({
                .kind = SnapshotRow::Kind::SHADER,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = row_index,
                .shader_hash = shader_hash,
                .draw_details = &draw_details,
                .pipeline_bind = &pipeline_bind,
            });
          }
        }
      };

      for (int draw_index = 0; draw_index < static_cast<int>(data->draw_details_list.size()); ++draw_index) {
        const auto& draw_details = data->draw_details_list[static_cast<size_t>(draw_index)];
        if (SupportsSnapshotSubmissionOrder(device->get_api())
            && !snapshot_pane_show_non_executed_command_lists
            && draw_details.HasUnknownSubmissionOrder()) {
          continue;
        }
        const bool draw_node_open = get_tree_node_open_state(draw_index, snapshot_pane_expand_all_nodes);
        const int draw_row_index = append_row({
            .kind = SnapshotRow::Kind::DRAW,
            .depth = 0,
            .parent_row_index = -1,
            .draw_index = draw_index,
            .id_seed = draw_index,
            .is_tree = true,
            .default_open = snapshot_pane_expand_all_nodes,
            .cached_open = draw_node_open,
            .draw_details = &draw_details,
        });

        if (draw_node_open) {
          for (const auto& [slot_space, buffer_range] : draw_details.constants) {
            const auto& slot = slot_space.first;
            const auto& space = slot_space.second;
            if (buffer_range.buffer.handle == 0u) continue;
            if (snapshot_pane_filter_resources_by_shader_use && draw_details.resource_binds.has_value()) {
              if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
                    return bind.type == ResourceBind::BindType::CBV && bind.slot == slot && bind.space == space;
                  })) {
                continue;
              }
            }
            ++row_index;
            append_row({
                .kind = SnapshotRow::Kind::CONSTANT_BUFFER,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = row_index,
                .slot = slot,
                .space = space,
                .draw_details = &draw_details,
                .buffer_range = &buffer_range,
            });
          }

          append_shader_rows(draw_details, draw_index, draw_row_index, row_index);

          for (const auto& [slot_space, resource_view_details] : draw_details.srv_binds) {
            const auto& slot = slot_space.first;
            const auto& space = slot_space.second;
            if (snapshot_pane_filter_resources_by_shader_use && draw_details.resource_binds.has_value()) {
              if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
                    return bind.type == ResourceBind::BindType::SRV && bind.slot == slot && bind.space == space;
                  })) {
                continue;
              }
            }

            ++row_index;
            const int srv_id_seed = row_index;
            const bool srv_node_open = get_tree_node_open_state(srv_id_seed, true);
            const int srv_row_index = append_row({
                .kind = SnapshotRow::Kind::SRV,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = srv_id_seed,
                .is_tree = true,
                .default_open = true,
                .cached_open = srv_node_open,
                .slot = slot,
                .space = space,
                .draw_details = &draw_details,
                .resource_view_details = &resource_view_details,
            });

            ++row_index;
            if (srv_node_open) {
              append_row({
                  .kind = SnapshotRow::Kind::SRV_RESOURCE,
                  .depth = 2,
                  .parent_row_index = srv_row_index,
                  .draw_index = draw_index,
                  .id_seed = row_index,
                  .draw_details = &draw_details,
                  .resource_view_details = &resource_view_details,
              });

              if (resource_view_details.resource_desc.texture.format != reshade::api::format::unknown) {
                ++row_index;
                append_row({
                    .kind = SnapshotRow::Kind::SRV_DIMENSIONS,
                    .depth = 2,
                    .parent_row_index = srv_row_index,
                    .draw_index = draw_index,
                    .id_seed = row_index,
                    .draw_details = &draw_details,
                    .resource_view_details = &resource_view_details,
                });
              }
            }
          }

          for (const auto& [slot_space, resource_view_details] : draw_details.uav_binds) {
            const auto& slot = slot_space.first;
            const auto& space = slot_space.second;
            if (snapshot_pane_filter_resources_by_shader_use && draw_details.resource_binds.has_value()) {
              if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
                    return bind.type == ResourceBind::BindType::UAV && bind.slot == slot && bind.space == space;
                  })) {
                continue;
              }
            }

            ++row_index;
            const int uav_id_seed = row_index;
            const bool uav_node_open = get_tree_node_open_state(uav_id_seed, true);
            const int uav_row_index = append_row({
                .kind = SnapshotRow::Kind::UAV,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = uav_id_seed,
                .is_tree = true,
                .default_open = true,
                .cached_open = uav_node_open,
                .slot = slot,
                .space = space,
                .draw_details = &draw_details,
                .resource_view_details = &resource_view_details,
            });

            ++row_index;
            if (uav_node_open) {
              append_row({
                  .kind = SnapshotRow::Kind::UAV_RESOURCE,
                  .depth = 2,
                  .parent_row_index = uav_row_index,
                  .draw_index = draw_index,
                  .id_seed = row_index,
                  .draw_details = &draw_details,
                  .resource_view_details = &resource_view_details,
              });

              if (resource_view_details.resource_desc.texture.format != reshade::api::format::unknown) {
                ++row_index;
                append_row({
                    .kind = SnapshotRow::Kind::UAV_DIMENSIONS,
                    .depth = 2,
                    .parent_row_index = uav_row_index,
                    .draw_index = draw_index,
                    .id_seed = row_index,
                    .draw_details = &draw_details,
                    .resource_view_details = &resource_view_details,
                });
              }
            }
          }
          for (const auto& [rtv_index, render_target] : draw_details.render_targets) {
            ++row_index;
            const int rtv_id_seed = row_index;
            const bool rtv_node_open = get_tree_node_open_state(rtv_id_seed, true);
            const int rtv_row_index = append_row({
                .kind = SnapshotRow::Kind::RTV,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = rtv_id_seed,
                .is_tree = true,
                .default_open = true,
                .cached_open = rtv_node_open,
                .rtv_index = rtv_index,
                .draw_details = &draw_details,
                .resource_view_details = &render_target,
            });

            ++row_index;
            if (rtv_node_open) {
              append_row({
                  .kind = SnapshotRow::Kind::RTV_RESOURCE,
                  .depth = 2,
                  .parent_row_index = rtv_row_index,
                  .draw_index = draw_index,
                  .id_seed = row_index,
                  .rtv_index = rtv_index,
                  .draw_details = &draw_details,
                  .resource_view_details = &render_target,
              });

              if (render_target.resource_desc.texture.format != reshade::api::format::unknown) {
                ++row_index;
                append_row({
                    .kind = SnapshotRow::Kind::RTV_DIMENSIONS,
                    .depth = 2,
                    .parent_row_index = rtv_row_index,
                    .draw_index = draw_index,
                    .id_seed = row_index,
                    .rtv_index = rtv_index,
                    .draw_details = &draw_details,
                    .resource_view_details = &render_target,
                });
              }

              if (draw_details.blend_desc.has_value()) {
                const auto& blend_desc = draw_details.blend_desc.value();
                if (blend_desc.blend_enable[rtv_index]) {
                  ++row_index;
                  append_row({
                      .kind = SnapshotRow::Kind::RTV_BLEND,
                      .depth = 2,
                      .parent_row_index = rtv_row_index,
                      .draw_index = draw_index,
                      .id_seed = row_index,
                      .rtv_index = rtv_index,
                      .draw_details = &draw_details,
                      .resource_view_details = &render_target,
                  });
                }

                if (blend_desc.render_target_write_mask[rtv_index] != 0xF) {
                  ++row_index;
                  append_row({
                      .kind = SnapshotRow::Kind::RTV_WRITE_MASK,
                      .depth = 2,
                      .parent_row_index = rtv_row_index,
                      .draw_index = draw_index,
                      .id_seed = row_index,
                      .rtv_index = rtv_index,
                      .draw_details = &draw_details,
                      .resource_view_details = &render_target,
                  });
                }
              }
            }
          }

          if (draw_details.copy_source.handle != 0u) {
            ++row_index;
            append_row({
                .kind = SnapshotRow::Kind::COPY_SOURCE,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = row_index,
                .draw_details = &draw_details,
                .resource = draw_details.copy_source,
            });
          }

          if (draw_details.copy_destination.handle != 0u) {
            ++row_index;
            append_row({
                .kind = SnapshotRow::Kind::COPY_DESTINATION,
                .depth = 1,
                .parent_row_index = draw_row_index,
                .draw_index = draw_index,
                .id_seed = row_index,
                .draw_details = &draw_details,
                .resource = draw_details.copy_destination,
            });
          }
        }

        ++row_index;
      }

      data->snapshot_row_layout_key = snapshot_row_layout_key;
      ++data->snapshot_rows_generation;
      data->snapshot_rows_valid = true;
    };

    // Shader rows only exist in the model when their parent draw's tree is
    // open. Force the target draw open so rebuild_snapshot_rows includes the
    // shader children we need to scroll to.
    if (snapshot_nav.IsPending() && snapshot_nav.HasShaderTarget()) {
      const int draw_count = static_cast<int>(data->draw_details_list.size());
      if (snapshot_nav.target_draw_index >= 0 && snapshot_nav.target_draw_index < draw_count) {
        ImGui::PushID(snapshot_nav.target_draw_index);
        ImGui::GetStateStorage()->SetInt(ImGui::GetID(""), 1);
        ImGui::PopID();
        data->snapshot_rows_valid = false;
      } else {
        snapshot_nav.Clear();
      }
    }
    if (!data->snapshot_rows_valid || data->snapshot_row_layout_key != snapshot_row_layout_key) {
      rebuild_snapshot_rows();
    }
    int rendered_row_count = 0;
    {
      ImGuiListClipper clipper;
      clipper.Begin(static_cast<int>(data->snapshot_rows.size()), snapshot_row_height);
      if (snapshot_nav.IsPending()) {
        int draw_row_idx = -1;
        int shader_row_idx = -1;

        for (int i = 0; i < static_cast<int>(data->snapshot_rows.size()); ++i) {
          const auto& r = data->snapshot_rows[static_cast<size_t>(i)];

          if (draw_row_idx < 0
              && r.kind == SnapshotRow::Kind::DRAW
              && r.draw_index == snapshot_nav.target_draw_index) {
            draw_row_idx = i;
          }

          if (snapshot_nav.HasShaderTarget()
              && r.kind == SnapshotRow::Kind::SHADER
              && r.draw_index == snapshot_nav.target_draw_index
              && r.shader_hash == snapshot_nav.target_shader_hash) {
            shader_row_idx = i;
          }

          if (draw_row_idx >= 0 && (snapshot_nav.target_shader_hash == 0 || shader_row_idx >= 0)) break;
        }

        if (draw_row_idx < 0) {
          snapshot_nav = {};
        } else {
          // If we searched and the shader row doesn't exist, fall back to
          // draw-level scroll.
          if (snapshot_nav.HasShaderTarget() && shader_row_idx < 0) {
            snapshot_nav.target_shader_hash = 0;
          }

          clipper.IncludeItemByIndex(draw_row_idx);
          if (shader_row_idx >= 0) clipper.IncludeItemByIndex(shader_row_idx);
        }
      }
      while (clipper.Step()) {
        rendered_row_count += render_capture_pane_rows(
            clipper.DisplayStart,
            clipper.DisplayEnd);
      }
    }

    if (rendered_row_count == 0 && !data->snapshot_rows.empty()) {
      rendered_row_count = render_capture_pane_rows(
          0,
          static_cast<int>(data->snapshot_rows.size()));
    }

    if (snapshot_layout_dirty) {
      data->snapshot_rows_valid = false;
    }

    ImGui::EndTable();
  }  // namespace
}

// Creates a selectable with the given label that jumps to the specified snapshot index
inline void CreateDrawIndexLink(const std::string& label, int draw_index, const ImVec4* color = nullptr) {
  if (color != nullptr) {
    ImGui::PushStyleColor(ImGuiCol_Text, *color);
  }
  if (ImGui::TextLink(label.c_str())) {
    setting_nav_item = 0;
    snapshot_nav.Clear();
    snapshot_nav.target_draw_index = draw_index;
  }
  if (color != nullptr) {
    ImGui::PopStyleColor();
  }
}

enum ShaderPaneColumns : uint8_t {
  SHADER_PANE_COLUMN_HASH,
  SHADER_PANE_COLUMN_TYPE,
  SHADER_PANE_COLUMN_ALIAS,
  SHADER_PANE_COLUMN_SOURCE,
  SHADER_PANE_COLUMN_SNAPSHOT,
  SHADER_PANE_COLUMN_OPTIONS,
  //
  SHADER_PANE_COLUMN_COUNT
};

void RenderShadersPane(reshade::api::device* device, DeviceData* data) {
  static ImGuiTreeNodeFlags tree_node_flags = ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_SpanFullWidth;

  if (ImGui::BeginTable(
          "##ShadersPaneTable",
          SHADER_PANE_COLUMN_COUNT,
          ImGuiTableFlags_BordersInner | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY
              | ImGuiTableFlags_Sortable | ImGuiTableFlags_SortMulti | ImGuiTableFlags_Hideable,
          ImVec2(0, 0))) {
    const auto char_width = ImGui::CalcTextSize("0").x;
    ImGui::TableSetupColumn("Hash", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthFixed, char_width * 10.f);
    ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthFixed, char_width * 6.0f);
    ImGui::TableSetupColumn("Alias", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthStretch, -1.f);
    ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthFixed, (char_width * 8.f) + 20.f);
    ImGui::TableSetupColumn("Snapshot", ImGuiTableColumnFlags_None | ImGuiTableColumnFlags_WidthFixed, char_width * 3.f);
    ImGui::TableSetupColumn("Options", ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthFixed, 2.f * ((char_width * 4.f) + (ImGui::GetStyle().FramePadding.x * 2) + 8.f));
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    int cell_index_id = 0x10000;
    int current_snapshot_index = 0;

    std::unordered_set<uint32_t> drawn_hashes;

    auto draw_row = [&](ShaderDetails* shader_details, int snapshot_index = -1) {
      if (drawn_hashes.contains(shader_details->shader_hash)) return;
      switch (shader_details->shader_type) {
        case reshade::api::pipeline_stage::vertex_shader:
          if (!shaders_pane_show_vertex_shaders) return;
          break;
        case reshade::api::pipeline_stage::pixel_shader:
          if (!shaders_pane_show_pixel_shaders) return;
          break;
        case reshade::api::pipeline_stage::compute_shader:
          if (!shaders_pane_show_compute_shaders) return;
          break;
        default:
          break;
      }
      SettingSelection search = {.shader_hash = shader_details->shader_hash};
      auto& selection = GetSelection(search);

      // Undocumented ImGui Combo height
      const auto combo_height = ImGui::GetTextLineHeightWithSpacing();
      ImGui::TableNextRow(ImGuiTableRowFlags_None, combo_height);
      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_HASH)) {
        ImGui::PushID(cell_index_id++);

        // ImGui full size (0,0) applies to text not row
        // ImGui borders are always present, just transparent
        const auto row_border_size = 1;
        const auto selectable_height = combo_height + (2 * row_border_size);

        ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0, 0.5f));
        if (ImGui::Selectable(
                std::format("0x{:08x}", shader_details->shader_hash).c_str(),
                selection.is_current,
                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                ImVec2(0, selectable_height))) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
        ImGui::PopStyleVar();
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_ALIAS)) {
        ImGui::PushID(cell_index_id++);
        ImGui::AlignTextToFramePadding();
        if (!RenderFileAlias(shader_details->disk_shader)) {
          auto entrypoint = GetEntryPointForShaderDetails(device, data, shader_details);
          if (!entrypoint.empty() && entrypoint != "main") {
            ImGui::TextUnformatted(entrypoint.c_str());
          }
        }
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_TYPE)) {
        ImGui::PushID(cell_index_id++);
        if (shader_details->program_version.has_value()) {
          ImGui::Text("%s_%d_%d",
                      shader_details->program_version->GetKindAbbr(),
                      shader_details->program_version->GetMajor(),
                      shader_details->program_version->GetMinor());
        } else {
          bool drawn = false;
          switch (device->get_api()) {
            case reshade::api::device_api::opengl:
            case reshade::api::device_api::vulkan:
              switch (shader_details->shader_type) {
                case reshade::api::pipeline_stage::pixel_shader:
                  ImGui::Text("frag");
                  drawn = true;
                  break;
                case reshade::api::pipeline_stage::vertex_shader:
                  ImGui::Text("vert");
                  drawn = true;
                  break;
                case reshade::api::pipeline_stage::compute_shader:
                  ImGui::Text("comp");
                  drawn = true;
                  break;
                default:
                  break;
              }
              break;
            default:
              break;
          }
          if (!drawn) {
            std::stringstream s;
            s << shader_details->shader_type;
            ImGui::TextUnformatted(s.str().c_str());
          }
        }
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_SOURCE)) {  // Source
        ImGui::PushID(cell_index_id++);
        ImGui::SetNextItemWidth(ImGui::GetColumnWidth(2));
        if (shader_details->shader_source == ShaderDetails::ShaderSource::ORIGINAL_SHADER
            && shader_details->addon_shader.empty() && !shader_details->disk_shader.has_value()) {
          ImGui::TextDisabled("%s", ShaderDetails::SHADER_SOURCE_NAMES[0]);
        } else {
          if (ImGui::BeginCombo(
                  "",
                  ShaderDetails::SHADER_SOURCE_NAMES[static_cast<int>(shader_details->shader_source)],
                  ImGuiComboFlags_None)) {
            for (int i = 0; i < IM_ARRAYSIZE(ShaderDetails::SHADER_SOURCE_NAMES); ++i) {
              const bool is_selected = (i == static_cast<int>(shader_details->shader_source));

              ImGui::BeginDisabled(
                  (i == 1 && shader_details->addon_shader.empty())
                  || (i == 2 && (!shader_details->disk_shader.has_value() || !shader_details->disk_shader->IsCompilationOK())));
              if (ImGui::Selectable(ShaderDetails::SHADER_SOURCE_NAMES[i], is_selected)) {
                shader_details->shader_source = static_cast<ShaderDetails::ShaderSource>(i);
                DeactivateShader(device, shader_details->shader_hash);
                if (i == 1) {
                  ActivateShader(device, shader_details->shader_hash, shader_details->addon_shader);
                } else if (i == 2) {
                  const auto& shader_data = shader_details->disk_shader->GetCompilationData();
                  ActivateShader(device, shader_details->shader_hash, shader_data);
                }
              }
              if (is_selected) {
                ImGui::SetItemDefaultFocus();
              }
              ImGui::EndDisabled();
            }
            ImGui::EndCombo();
          };
        }

        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_SNAPSHOT)) {  // Snapshot
        ImGui::PushID(cell_index_id++);
        if (snapshot_index != -1) {
          CreateDrawIndexLink(std::format("{:03}", snapshot_index), snapshot_index);
        }
        ImGui::PopID();
      }

      if (ImGui::TableSetColumnIndex(SHADER_PANE_COLUMN_OPTIONS)) {  // Options
        ImGui::PushID(cell_index_id++);

        auto color_vec4 = ImGui::GetStyleColorVec4(ImGuiCol_Button);
        if (shader_details->bypass_draw) {
          color_vec4 = {.5, .5, .5, color_vec4.w};
        }
        ImGui::PushStyleColor(ImGuiCol_Button, color_vec4);

        float text_size = std::max({
                              ImGui::CalcTextSize("Draw").x,
                              ImGui::CalcTextSize("More").x,
                          })
                          + (ImGui::GetStyle().FramePadding.x * 2);
        if (ImGui::Button("Draw", {text_size, 0})) {
          shader_details->bypass_draw = !shader_details->bypass_draw;
          skip_draw_count += shader_details->bypass_draw ? +1 : -1;
        }
        ImGui::PopStyleColor();

        ImGui::SameLine();

        if (ImGui::Button("More", {text_size, 0})) {
          ImGui::OpenPopup("###ShaderDetailsPopup");
        }
        if (ImGui::BeginPopup("###ShaderDetailsPopup")) {
          if (ImGui::Selectable("Copy Hash")) {
            ImGui::SetClipboardText(std::format("0x{:08X}", shader_details->shader_hash).c_str());
          }

          if (ImGui::Selectable("Dump Binary")) {
            renodx::utils::shader::dump::DumpShader(
                shader_details->shader_hash,
                shader_details->shader_data,
                shader_details->shader_type,
                "",
                device->get_api());
          }

          if (ImGui::Selectable("Locate Binary")) {
            auto dump_path = renodx::utils::shader::dump::GetShaderDumpPath(
                shader_details->shader_hash,
                shader_details->shader_data,
                shader_details->shader_type,
                "",
                device->get_api());
            renodx::utils::platform::OpenExplorerToFile(dump_path);
          }

          ImGui::BeginDisabled(!shader_details->disk_shader.has_value() || shader_details->disk_shader->file_path.empty());
          if (ImGui::Selectable("Edit Source")) {
            ShellExecute(nullptr, "open", shader_details->disk_shader->file_path.string().c_str(), nullptr, nullptr, SW_SHOW);
          }
          if (ImGui::Selectable("Locate Source")) {
            renodx::utils::platform::OpenExplorerToFile(shader_details->disk_shader->file_path);
          }
          ImGui::EndDisabled();

          ImGui::EndPopup();
        }

        ImGui::PopID();
      }
      drawn_hashes.emplace(shader_details->shader_hash);
    };

    for (auto& draw_details : data->draw_details_list) {
      for (const auto& pipeline_bind : draw_details.pipeline_binds) {
        for (const auto& shader_hash : pipeline_bind.shader_hashes) {
          if (shader_hash == 0u) continue;
          auto* shader_details = data->GetShaderDetails(shader_hash);
          draw_row(shader_details, current_snapshot_index);
        }
      }
      current_snapshot_index++;
    }

    for (auto& [shader_hash, shader_details] : data->shader_details) {
      draw_row(&shader_details);
    }

    ImGui::EndTable();
  }  // ShadersPaneTable
}

enum TexturePaneColumns : uint8_t {
  TEXTURE_PANE_COLUMN_HASH,
  TEXTURE_PANE_COLUMN_TYPE,
  TEXTURE_PANE_COLUMN_ALIAS,
  TEXTURE_PANE_COLUMN_SOURCE,
  TEXTURE_PANE_COLUMN_SNAPSHOT,
  TEXTURE_PANE_COLUMN_OPTIONS,
  //
  TEXTURE_PANE_COLUMN_COUNT
};

void RenderResourcesPane(reshade::api::device* device, DeviceData* data) {
  if (device == nullptr) return;
  const std::unordered_map<uint64_t, SnapshotResourceUsage>* usage_by_resource = nullptr;
  if (data != nullptr) {
    usage_by_resource = &data->resource_usage_by_handle;
  }

  const bool api_blocked =
      device->get_api() == reshade::api::device_api::d3d12
      || device->get_api() == reshade::api::device_api::vulkan;
  if (api_blocked) {
    ImGui::TextDisabled("Enable/Disable is blocked for this API (DX12/Vulkan).");
  }

  struct ResourceRow {
    reshade::api::resource resource = {0u};
    reshade::api::resource_desc desc;
    bool enabled = false;
    bool has_clone = false;
    bool is_swapchain = false;
    bool upgraded = false;
    int snapshot_index = -1;
    bool seen_srv = false;
    bool seen_uav = false;
    bool seen_rtv = false;
    bool seen_dsv = false;
    bool seen_copy = false;
    bool can_enable = false;
    std::string blocked_reason;
    std::string reflection;
    std::optional<renodx::utils::resource::ResourceUploadSignature> initial_upload = std::nullopt;
    std::optional<renodx::utils::resource::ResourceUploadSignature> latest_upload = std::nullopt;
  };

  std::vector<ResourceRow> rows;
  renodx::utils::resource::ForEachResourceInfo([&](const auto& info) {
    if (info.device != device) return;
    if (info.destroyed || info.is_clone) return;
    if (info.desc.type == reshade::api::resource_type::unknown
        || info.desc.type == reshade::api::resource_type::buffer) {
      return;
    }

    const bool managed = IsDevkitCloneManagedResource(&info);
    const bool enabled = managed && info.clone_enabled;
    const bool has_clone = info.clone.handle != 0u;
    const SnapshotResourceUsage* usage = nullptr;
    if (usage_by_resource != nullptr) {
      if (const auto usage_it = usage_by_resource->find(info.resource.handle);
          usage_it != usage_by_resource->end()) {
        usage = &usage_it->second;
      }
    }
    const bool seen_srv = usage != nullptr && usage->seen_srv;
    const bool seen_uav = usage != nullptr && usage->seen_uav;
    const bool seen_rtv = usage != nullptr && usage->seen_rtv;
    const int snapshot_index = usage != nullptr ? usage->first_snapshot_index : -1;
    const bool is_snapshot_resource = usage != nullptr;
    const bool is_cloned_resource = has_clone || enabled;

    // Only show resources that are part of the captured snapshot activity,
    // or resources that are currently cloned/clone-enabled.
    if (!is_snapshot_resource && !is_cloned_resource) return;

    ResourceRow row = {
        .resource = info.resource,
        .desc = info.desc,
        .enabled = enabled,
        .has_clone = has_clone,
        .is_swapchain = info.is_swap_chain,
        .upgraded = info.upgraded,
        .snapshot_index = snapshot_index,
        .seen_srv = seen_srv,
        .seen_uav = seen_uav,
        .seen_rtv = seen_rtv,
        .seen_dsv = usage != nullptr && usage->seen_dsv,
        .seen_copy = usage != nullptr && usage->seen_copy,
    };

    if (auto reflection = renodx::utils::trace::GetDebugName(device->get_api(), info.resource);
        reflection.has_value()) {
      row.reflection = reflection.value();
    }

    if (const auto* reason = GetResourceCloneToggleBlockedReason(device, &info, true);
        reason == nullptr) {
      row.can_enable = true;
    } else {
      row.can_enable = false;
      row.blocked_reason = reason;
    }

    row.initial_upload = info.initial_upload;
    row.latest_upload = info.latest_upload;

    rows.push_back(std::move(row));
  });

  std::ranges::sort(rows, [](const auto& lhs, const auto& rhs) {
    const bool lhs_has_snapshot = lhs.snapshot_index >= 0;
    const bool rhs_has_snapshot = rhs.snapshot_index >= 0;
    if (lhs_has_snapshot != rhs_has_snapshot) return lhs_has_snapshot > rhs_has_snapshot;
    if (lhs.snapshot_index != rhs.snapshot_index) return lhs.snapshot_index < rhs.snapshot_index;
    return lhs.resource.handle < rhs.resource.handle;
  });

  const auto active_count = std::ranges::count_if(rows, [](const auto& row) {
    return row.enabled;
  });

  ImGui::Text(
      "Active: %zu  Visible: %zu",
      active_count,
      rows.size());

  if (rows.empty()) {
    ImGui::TextDisabled("No snapshot or cloned resources.");
    return;
  }

  if (!ImGui::BeginTable(
          "##ResourceHotSwapTable",
          9,
          ImGuiTableFlags_BordersInner | ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuterH
              | ImGuiTableFlags_Resizable | ImGuiTableFlags_NoBordersInBody | ImGuiTableFlags_ScrollY
              | ImGuiTableFlags_Hideable,
          ImVec2(-4, -4))) {
    return;
  }

  const auto char_width = ImGui::CalcTextSize("0").x;
  ImGui::TableSetupColumn("Resource", ImGuiTableColumnFlags_WidthFixed, char_width * 18.f);
  ImGui::TableSetupColumn("Info", ImGuiTableColumnFlags_WidthFixed, char_width * 18.f);
  ImGui::TableSetupColumn("Dimensions", ImGuiTableColumnFlags_WidthFixed, char_width * 16.f);
  ImGui::TableSetupColumn("Upload", ImGuiTableColumnFlags_WidthFixed, char_width * 18.f);
  ImGui::TableSetupColumn("Replace", ImGuiTableColumnFlags_WidthFixed, char_width * 8.f);
  ImGui::TableSetupColumn("Seen", ImGuiTableColumnFlags_WidthFixed, char_width * 10.f);
  ImGui::TableSetupColumn("Snapshot", ImGuiTableColumnFlags_WidthFixed, char_width * 8.f);
  ImGui::TableSetupColumn("Reflection", ImGuiTableColumnFlags_WidthStretch, -1.f);
  ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, char_width * 20.f);
  ImGui::TableSetupScrollFreeze(0, 1);
  ImGui::TableHeadersRow();

  ImGuiListClipper clipper;
  clipper.Begin(static_cast<int>(rows.size()));
  while (clipper.Step()) {
    for (int row_index = clipper.DisplayStart; row_index < clipper.DisplayEnd; ++row_index) {
      const auto& row = rows[static_cast<size_t>(row_index)];
      ImGui::PushID(static_cast<int>(row.resource.handle));
      ImGui::TableNextRow();
      SettingSelection search = {.resource_handle = row.resource.handle};
      auto& selection = GetSelection(search);

      if (ImGui::TableSetColumnIndex(0)) {
        const auto selectable_height = ImGui::GetTextLineHeightWithSpacing() + 2.f;
        ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.f, 0.5f));
        if (ImGui::Selectable(
                std::format("0x{:016X}", row.resource.handle).c_str(),
                selection.is_current,
                ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap,
                ImVec2(0.f, selectable_height))) {
          MakeSelectionCurrent(selection);
          ImGui::SetItemDefaultFocus();
        }
        ImGui::PopStyleVar();
      }
      if (ImGui::TableSetColumnIndex(1)) {
        std::stringstream s;
        s << row.desc.texture.format;
        const ImVec4 swapchain_color = ImVec4(0.f, 1.f, 0.f, 1.f);
        const ImVec4 upgraded_color = ImVec4(0.f, 1.f, 1.f, 1.f);
        const ImVec4 cloned_color = ImVec4(1.f, 1.f, 0.f, 1.f);
        if (row.is_swapchain) {
          ImGui::TextColored(swapchain_color, "%s", s.str().c_str());
        } else if (row.upgraded) {
          ImGui::TextColored(upgraded_color, "%s", s.str().c_str());
        } else if (row.enabled) {
          ImGui::TextColored(cloned_color, "%s", s.str().c_str());
        } else {
          ImGui::TextUnformatted(s.str().c_str());
        }
      }
      if (ImGui::TableSetColumnIndex(2)) {
        if (row.desc.type == reshade::api::resource_type::texture_3d) {
          ImGui::Text("%dx%dx%d",
                      row.desc.texture.width,
                      row.desc.texture.height,
                      row.desc.texture.depth_or_layers);
        } else {
          ImGui::Text("%dx%d", row.desc.texture.width, row.desc.texture.height);
        }
      }
      if (ImGui::TableSetColumnIndex(3)) {
        RenderUploadSignatureCell(row.initial_upload, row.latest_upload);
      }
      if (ImGui::TableSetColumnIndex(4)) {
        RenderTextureReplaceabilityCell(row.desc, row.initial_upload);
      }
      if (ImGui::TableSetColumnIndex(5)) {
        std::stringstream seen;
        if (row.seen_rtv) seen << "RTV ";
        if (row.seen_dsv) seen << "DSV ";
        if (row.seen_copy) seen << "Copy ";
        if (row.seen_srv) seen << "SRV ";
        if (row.seen_uav) seen << "UAV";
        if (seen.str().empty()) {
          ImGui::TextDisabled("-");
        } else {
          ImGui::TextUnformatted(seen.str().c_str());
        }
      }
      if (ImGui::TableSetColumnIndex(6)) {
        if (row.snapshot_index >= 0) {
          const ImVec4 swapchain_color = ImVec4(0.f, 1.f, 0.f, 1.f);
          const ImVec4 upgraded_color = ImVec4(0.f, 1.f, 1.f, 1.f);
          const ImVec4 cloned_color = ImVec4(1.f, 1.f, 0.f, 1.f);
          const ImVec4* link_color = nullptr;
          if (row.is_swapchain) {
            link_color = &swapchain_color;
          } else if (row.upgraded) {
            link_color = &upgraded_color;
          } else if (row.enabled) {
            link_color = &cloned_color;
          }
          CreateDrawIndexLink(std::format("{:03}", row.snapshot_index), row.snapshot_index, link_color);
        } else {
          ImGui::TextDisabled("-");
        }
      }
      if (ImGui::TableSetColumnIndex(7)) {
        if (!row.reflection.empty()) {
          ImGui::TextUnformatted(row.reflection.c_str());
        }
      }
      if (ImGui::TableSetColumnIndex(8)) {
        const bool can_toggle_clone = row.enabled || (!api_blocked && row.can_enable);
        auto color_vec4 = ImGui::GetStyleColorVec4(ImGuiCol_Button);
        if (!row.enabled) {
          color_vec4 = {0.5f, 0.5f, 0.5f, color_vec4.w};
        }
        ImGui::BeginDisabled(!can_toggle_clone);
        ImGui::PushStyleColor(ImGuiCol_Button, color_vec4);
        if (ImGui::Button("Clone")) {
          (void)SetResourceCloneHotSwapState(device, row.resource, !row.enabled);
        }
        ImGui::PopStyleColor();
        ImGui::EndDisabled();
        if (!can_toggle_clone && ImGui::IsItemHovered()) {
          if (api_blocked) {
            ImGui::SetItemTooltip("Enable/Disable is blocked for this API (DX12/Vulkan).");
          } else if (!row.blocked_reason.empty()) {
            ImGui::SetItemTooltip("%s", row.blocked_reason.c_str());
          }
        }
      }

      ImGui::PopID();
    }
  }

  ImGui::EndTable();
}

void RenderShaderDefinesPane(reshade::api::device* device, DeviceData* data) {
  static ImGuiTreeNodeFlags tree_node_flags = ImGuiTreeNodeFlags_SpanAllColumns | ImGuiTreeNodeFlags_SpanFullWidth;
  if (ImGui::BeginTable(
          "##ShaderDefinesTable",
          3,
          ImGuiTableFlags_BordersInner | ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuterH
              | ImGuiTableFlags_Resizable
              | ImGuiTableFlags_NoBordersInBody | ImGuiTableFlags_ScrollY,
          ImVec2(-4, -4))) {
    ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_NoHide);
    ImGui::TableSetupColumn("Value", ImGuiTableColumnFlags_NoHide);
    ImGui::TableSetupColumn("Options", ImGuiTableColumnFlags_NoHide);
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableHeadersRow();

    int row_index = 0;
    int cell_index_id = 0x8000;
    static std::vector<size_t> shader_define_remove_indexes;

    for (auto& [key, value] : setting_shader_defines) {
      ImGui::TableNextRow();
      ImGui::TableNextColumn();
      ImGui::PushID(cell_index_id++);
      char temp_key[128] = "";
      key.copy(temp_key, 128);
      ImGui::SetNextItemWidth(-FLT_MIN);
      if (ImGui::InputText("", temp_key, 128, ImGuiInputTextFlags_CharsNoBlank)) {
        key.assign(temp_key);
        setting_shader_defines_changed = true;
      }
      ImGui::PopID();

      ImGui::TableNextColumn();
      ImGui::PushID(cell_index_id++);
      char temp_value[128] = "";
      value.copy(temp_value, 128);
      ImGui::SetNextItemWidth(-FLT_MIN);
      if (ImGui::InputText("", temp_value, 128, ImGuiInputTextFlags_CharsNoBlank)) {
        value.assign(temp_value);
        setting_shader_defines_changed = true;
      }
      ImGui::PopID();

      ImGui::TableNextColumn();
      ImGui::PushID(cell_index_id++);
      if (ImGui::Button("Remove")) {
        setting_shader_defines_changed = true;
        shader_define_remove_indexes.push_back(row_index);
      }
      ImGui::PopID();
      row_index++;
    }
    while (shader_define_remove_indexes.size() != 0) {
      auto remove_index = shader_define_remove_indexes.rbegin()[0];
      setting_shader_defines.erase(setting_shader_defines.begin() + remove_index);
      shader_define_remove_indexes.pop_back();
    }

    ImGui::TableNextRow();
    ImGui::BeginDisabled();
    ImGui::TableNextColumn();
    ImGui::PushID(cell_index_id++);
    ImGui::SetNextItemWidth(-FLT_MIN);
    char temp_key[128] = "";
    ImGui::InputText("", temp_key, 128, ImGuiInputTextFlags_CharsNoBlank);
    ImGui::PopID();

    ImGui::TableNextColumn();
    ImGui::PushID(cell_index_id++);
    char temp_value[128] = "";
    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputText("", temp_value, 128, ImGuiInputTextFlags_CharsNoBlank);
    ImGui::PopID();
    ImGui::EndDisabled();

    ImGui::TableNextColumn();
    ImGui::PushID(cell_index_id++);
    if (ImGui::Button("Add")) {
      setting_shader_defines.emplace_back();
    }
    ImGui::PopID();

    ImGui::EndTable();
  }  // ShaderDefinesTable
}

template <typename T = bool>
void DrawSettingBoolCheckbox(const char* label, const char* key, T* value) {
  bool temp = *value;
  ImGui::PushID(key);
  if (ImGui::Checkbox(label, &temp)) {
    *value = temp;
    reshade::set_config_value(nullptr, "renodx-dev", key, temp);
  }
  ImGui::PopID();
}

template <typename T = uint32_t>
void DrawSettingUint32Textbox(const char* label, const char* key, T* value) {
  char temp[32] = "";
  uint32_t temp_value = *value;
  std::format("{}", temp_value).copy(temp, 32);

  ImGui::PushID(key);
  if (ImGui::InputText(label, temp, 32, ImGuiInputTextFlags_CharsDecimal)) {
    std::string temp_string = temp;
    auto pos = temp_string.find_last_not_of("\t\n\v\f\r ");
    if (pos != std::string_view::npos) {
      temp_string = {temp_string.data(), temp_string.data() + pos + 1};
    }

    if (temp_string.empty()) {
      temp_value = 0;
    } else {
      std::from_chars(temp_string.data(), temp_string.data() + temp_string.size(), temp_value);
    }
    *value = temp_value;
    reshade::set_config_value(nullptr, "renodx-dev", key, temp_value);
  }
  ImGui::PopID();
}

[[nodiscard]] bool BeginSettingsSection(const char* label, bool default_open = true) {
  ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_SpanFullWidth;
  if (default_open) {
    flags |= ImGuiTreeNodeFlags_DefaultOpen;
  }

  const bool open = ImGui::TreeNodeEx(label, flags);
  if (open) {
    ImGui::Unindent();
  }
  return open;
}

void EndSettingsSection() {
  ImGui::Indent();
  ImGui::TreePop();
}

struct SettingsDeviceOption {
  uint32_t index = 0u;
  DeviceData* device_data = nullptr;
  std::string label;
};

[[nodiscard]] DeviceData* RenderSettingsPane(
    reshade::api::device* device,
    DeviceData* data,
    const std::vector<SettingsDeviceOption>& device_options,
    uint32_t selected_device_index) {
  DeviceData* pending_selected_device_data = nullptr;
  if (BeginSettingsSection("Snapshot")) {
    DrawSettingBoolCheckbox("Trace With Snapshot", "SnapshotTraceWithSnapshot", &snapshot_trace_with_snapshot);
    DrawSettingBoolCheckbox("Show Vertex Shaders", "SnapshotPaneShowVertexShaders", &snapshot_pane_show_vertex_shaders);
    DrawSettingBoolCheckbox("Show Pixel Shaders", "SnapshotPaneShowPixelShaders", &snapshot_pane_show_pixel_shaders);
    DrawSettingBoolCheckbox("Show Compute Shaders", "SnapshotPaneShowComputeShaders", &snapshot_pane_show_compute_shaders);
    DrawSettingBoolCheckbox("Show Non-Executed Command Lists", "SnapshotPaneShowNonExecutedCommandLists", &snapshot_pane_show_non_executed_command_lists);
    DrawSettingBoolCheckbox("Expand All Nodes", "SnapshotPaneExpandAllNodes", &snapshot_pane_expand_all_nodes);
    DrawSettingBoolCheckbox("Filter Resources by Shader Use", "SnapshotPaneFilterResourcesByShaderUse", &snapshot_pane_filter_resources_by_shader_use);
    DrawSettingBoolCheckbox("Show Blends", "SnapshotPaneShowBlends", &snapshot_pane_show_blends);
    static std::string current_item;
    bool found_current_item = false;
    for (const auto& option : device_options) {
      if (selected_device_index == option.index) {
        current_item = option.label;
        found_current_item = true;
        break;
      }
    }
    if (!found_current_item) {
      current_item.clear();
    }

    if (!current_item.empty() && ImGui::BeginCombo("Select Device", current_item.c_str())) {
      for (const auto& option : device_options) {
        bool is_selected = (current_item == option.label);
        if (ImGui::Selectable(option.label.c_str(), is_selected)) {
          current_item = option.label;
          device_data_index = option.index;
          pending_selected_device_data = option.device_data;
        }
        if (is_selected) {
          ImGui::SetItemDefaultFocus();
        }
      }
      ImGui::EndCombo();
    }

    EndSettingsSection();
  }

  if (BeginSettingsSection("Shaders")) {
    auto tools_path_status = devkit_tools_path::GetStatus();
    char tools_temp[256] = "";
    std::snprintf(tools_temp, sizeof(tools_temp), "%s", tools_path_status.configured_path.string().c_str());

    if (ImGui::InputText("Tools Path", tools_temp, 256)) {
      auto temp_string = devkit_tools_path::TrimTrailingWhitespace(tools_temp);
      renodx::utils::shader::compiler::directx::SetToolsPath(temp_string);
      renodx::utils::shader::compiler::vulkan::SetToolsPath(temp_string);
      reshade::set_config_value(nullptr, "renodx-dev", "ToolsPath", temp_string.c_str());
      tools_path_status = devkit_tools_path::GetStatus();
    }

    char temp[256] = "";
    std::snprintf(temp, sizeof(temp), "%s", renodx::utils::shader::compiler::watcher::GetLivePath().c_str());

    if (ImGui::InputText("Live Path", temp, 256)) {
      auto temp_string = devkit_tools_path::TrimTrailingWhitespace(temp);
      renodx::utils::shader::compiler::watcher::SetLivePath(temp_string);
      reshade::set_config_value(nullptr, "renodx-dev", "LivePath", temp_string.c_str());
      EnsureDevkitOutputDirectories(temp_string);
      const auto boot_cache_entry_count = ReloadBootTextureCache(temp_string);
      if (boot_cache_entry_count > 0u) {
        renodx::utils::resource::replace::SetEnabled(true);
      }
    }

    const auto configured_live_path = renodx::utils::shader::compiler::watcher::GetLivePath();
    const auto boot_directory = GetEffectiveBootDirectory(configured_live_path);
    ImGui::Text("Boot Texture Cache: %llu", static_cast<unsigned long long>(GetBootTextureCacheEntryCount()));
    if (ImGui::IsItemHovered()) {
      ImGui::BeginTooltip();
      ImGui::TextUnformatted("Create-time texture replacements are loaded from:");
      ImGui::TextUnformatted(boot_directory.string().c_str());
      ImGui::EndTooltip();
    }
    if (ImGui::Button("Reload Boot Texture Cache")) {
      EnsureDevkitOutputDirectories(configured_live_path);
      const auto boot_cache_entry_count = ReloadBootTextureCache(configured_live_path);
      if (boot_cache_entry_count > 0u) {
        renodx::utils::resource::replace::SetEnabled(true);
      }
    }

    DrawSettingBoolCheckbox("Show Vertex Shaders", "ShadersPaneShowVertexShaders", &shaders_pane_show_vertex_shaders);
    DrawSettingBoolCheckbox("Show Pixel Shaders", "ShadersPaneShowPixelShaders", &shaders_pane_show_pixel_shaders);
    DrawSettingBoolCheckbox("Show Compute Shaders", "ShadersPaneShowComputeShaders", &shaders_pane_show_compute_shaders);

    EndSettingsSection();
  }

  if (BeginSettingsSection("Trace")) {
    DrawSettingBoolCheckbox("Trace All", "TraceAll", &renodx::utils::trace::trace_all);
    DrawSettingBoolCheckbox("Trace Pipeline Creation", "TracePipelineCreation", &renodx::utils::trace::trace_pipeline_creation);
    DrawSettingBoolCheckbox("Trace Descriptor Tables", "TraceDescriptorTables", &renodx::utils::descriptor::trace_descriptor_tables);
    DrawSettingBoolCheckbox("Trace Constant Buffers", "TraceConstantBuffers", &renodx::utils::constants::capture_constant_buffers);
    DrawSettingUint32Textbox("Trace Initial Frame Count", "TraceInitialFrameCount", &renodx::utils::trace::trace_initial_frame_count);

    EndSettingsSection();
  }

  if (BeginSettingsSection("Other")) {
    std::atomic_ref fps_limit(renodx::utils::swapchain::fps_limit);
    float target_fps = fps_limit.load(std::memory_order_relaxed);
    if (ImGui::InputFloat("FPS Limit", &target_fps, 0.f, 0.f, "%.3f")) {
      fps_limit.store(target_fps, std::memory_order_relaxed);
      reshade::set_config_value(nullptr, "renodx-dev", "FPSLimit", target_fps);
    }

    EndSettingsSection();
  }

  if (BeginSettingsSection("Device Proxy")) {
    bool changed = false;
    const bool is_d3d9_device = device != nullptr && device->get_api() == reshade::api::device_api::d3d9;
    const bool is_d3d9_ex = !is_d3d9_device || (data != nullptr && data->is_d3d9_ex);
    const bool dx9_proxy_controls_blocked = is_d3d9_device && !is_d3d9_ex;

    ImGui::SeparatorText("Compatibility");
    {
      bool force_dx9_ex = setting_device_proxy_force_dx9_ex;
      if (ImGui::Checkbox("Force DX9Ex (boot)", &force_dx9_ex)) {
        setting_device_proxy_force_dx9_ex = force_dx9_ex;
        reshade::set_config_value(
            nullptr,
            "renodx-dev",
            "SwapChainDeviceProxyForceDX9Ex",
            setting_device_proxy_force_dx9_ex);
        if (setting_device_proxy_force_dx9_ex) {
          reshade::log::message(
              reshade::log::level::info,
              "devkit::RenderDeviceProxySettings(Force DX9Ex enabled; restart required)");
        }
      }
      bool force_disable_flip = setting_device_proxy_force_disable_flip;
      if (ImGui::Checkbox("Force Disable Flip (boot)", &force_disable_flip)) {
        setting_device_proxy_force_disable_flip = force_disable_flip;
        reshade::set_config_value(
            nullptr,
            "renodx-dev",
            "SwapChainDeviceProxyForceDisableFlip",
            setting_device_proxy_force_disable_flip);
        reshade::log::message(
            reshade::log::level::info,
            setting_device_proxy_force_disable_flip
                ? "devkit::RenderDeviceProxySettings(Force Disable Flip enabled; restart required)"
                : "devkit::RenderDeviceProxySettings(Force Disable Flip disabled; restart required)");
      }
      if (is_d3d9_device) {
        ImGui::Text("D3D9Ex: %s", is_d3d9_ex ? "Yes" : "No");
        if (!is_d3d9_ex) {
          ImGui::TextColored(
              ImVec4(1.f, 0.45f, 0.25f, 1.f),
              "Device Proxy controls are unavailable on D3D9 (non-Ex).");
          ImGui::TextUnformatted("Enable Force DX9Ex and restart the game.");
        }
      }
    }

    if (dx9_proxy_controls_blocked) {
      ImGui::BeginDisabled();
    }
    const auto end_proxy_section = [&]() {
      if (dx9_proxy_controls_blocked) {
        ImGui::EndDisabled();
      }
      EndSettingsSection();
    };

    ImGui::SeparatorText("Mode");
    {
      const bool shared_proxy_active = IsSharedDeviceProxyActive();
      const bool is_enabled = IsDevkitDeviceProxyModeEnabled() && shared_proxy_active;
      const bool route_forced = UsesFlipModelSwapchain(data);
      const bool lock_mode_dropdown = (is_enabled || g_device_proxy_reenable_pending);

      DeviceProxyMode ui_mode = setting_device_proxy_mode;

      if (lock_mode_dropdown) {
        ImGui::BeginDisabled();
      }

      int mode_index = static_cast<int>(ui_mode);
      if (ImGui::BeginCombo("Proxy Mode", GetDeviceProxyModeText(ui_mode))) {
        if (ImGui::Selectable(
                GetDeviceProxyModeText(DeviceProxyMode::NONE),
                mode_index == static_cast<int>(DeviceProxyMode::NONE))) {
          mode_index = static_cast<int>(DeviceProxyMode::NONE);
        }

        if (route_forced) {
          ImGui::BeginDisabled();
        }
        if (ImGui::Selectable(
                GetDeviceProxyModeText(DeviceProxyMode::CURRENT_WINDOW),
                mode_index == static_cast<int>(DeviceProxyMode::CURRENT_WINDOW))) {
          mode_index = static_cast<int>(DeviceProxyMode::CURRENT_WINDOW);
        }
        if (route_forced && ImGui::IsItemHovered()) {
          ImGui::SetItemTooltip("Unavailable on flip swapchains.");
        }
        if (route_forced) {
          ImGui::EndDisabled();
        }

        ImGui::EndCombo();
      }

      if (shared_proxy_active && !IsDevkitDeviceProxyModeEnabled()) {
        ImGui::TextUnformatted("External device proxy is active.");
      }

      if (lock_mode_dropdown) {
        if (ImGui::IsItemHovered()) {
          ImGui::SetItemTooltip("Current Window is locked this session.");
        }
        ImGui::EndDisabled();
      }

      const auto selected_mode =
          static_cast<DeviceProxyMode>(std::clamp(mode_index, 0, 1));

      if (selected_mode != ui_mode) {
        setting_device_proxy_mode = selected_mode;

        if (selected_mode == DeviceProxyMode::NONE) {
          renodx::utils::device_proxy::UnregisterSwapchainHandler(&device_proxy_handler);
          if (is_enabled) {
            renodx::utils::device_proxy::SetProxyRemovePending(true);
            g_device_proxy_reenable_pending = false;
            g_device_proxy_overlay_abort_requested = true;
            reshade::log::message(
                reshade::log::level::info,
                "devkit::RenderDeviceProxySettings(queued proxy teardown: reason=mode changed to None)");
            end_proxy_section();
            return pending_selected_device_data;
          }
          changed = true;
        } else {
          if (selected_mode == DeviceProxyMode::CURRENT_WINDOW && route_forced) {
            reshade::log::message(
                reshade::log::level::warning,
                "devkit::RenderDeviceProxySettings(rejected Current Window mode: host swapchain is flip)");
            setting_device_proxy_mode = DeviceProxyMode::NONE;
            changed = true;
            end_proxy_section();
            return pending_selected_device_data;
          }


          if (renodx::utils::device_proxy::CopyProxyControlState().remove_device_proxy) {
            g_device_proxy_reenable_pending = true;
            reshade::log::message(
                reshade::log::level::info,
                "devkit::RenderDeviceProxySettings(enable requested while teardown pending; deferring re-enable)");
            changed = true;
            end_proxy_section();
            return pending_selected_device_data;
          }

          if (!PrepareDeviceProxyActivation(data) || !ApplyDeviceProxySettings()) {
            renodx::utils::device_proxy::SetProxyRemovePending(false);
            renodx::utils::device_proxy::SetProxyEnabled(false);
            g_device_proxy_reenable_pending = false;
            setting_device_proxy_mode = DeviceProxyMode::NONE;
            changed = true;
            end_proxy_section();
            return pending_selected_device_data;
          }

          if (device != nullptr
              && device->get_api() == reshade::api::device_api::d3d9
              && data != nullptr
              && data->runtime != nullptr) {
            (void)data->runtime->open_overlay(false, reshade::api::input_source::none);
          }

          renodx::utils::device_proxy::SetProxyRemovePending(false);
          renodx::utils::device_proxy::SetProxyEnabled(true);
          g_device_proxy_reenable_pending = false;
        }
      }
    }

    ImGui::SeparatorText("Output");
    {
      int index = static_cast<int>(setting_device_proxy_output_mode);
      const char* labels[] = {"sRGB", "HDR10", "scRGB"};
      if (ImGui::Combo("Output Mode", &index, labels, IM_ARRAYSIZE(labels))) {
        setting_device_proxy_output_mode = static_cast<uint32_t>(std::clamp(index, 0, 2));
        reshade::set_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyOutputMode", setting_device_proxy_output_mode);
        changed = true;
      }
    }

    ImGui::SeparatorText("Shaders");
    {
      bool use_custom = setting_device_proxy_use_custom_shaders;
      if (ImGui::Checkbox("Use Custom FXC Shaders", &use_custom)) {
        setting_device_proxy_use_custom_shaders = use_custom;
        reshade::set_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyUseCustomShaders", use_custom);
        changed = true;
      }
    }
    {
      ImGui::TextUnformatted("Custom proxy shaders load from Live Path when present:");
      ImGui::BulletText("%s", DEVICE_PROXY_VERTEX_SHADER_FILENAME);
      ImGui::BulletText("%s", DEVICE_PROXY_PIXEL_SHADER_FILENAME);
    }
    if (ImGui::Button("Compile FXC Shaders")) {
      if (CompileDeviceProxyShadersFromFiles() && setting_device_proxy_use_custom_shaders) {
        changed = true;
      }
    }
    ImGui::SameLine();
    if (ImGui::Button("Compile + Apply")) {
      if (CompileDeviceProxyShadersFromFiles()) {
        changed = true;
      }
    }
    if (setting_device_proxy_use_custom_shaders && !setting_device_proxy_compile_error.empty()) {
      ImGui::TextColored(
          ImVec4(1.f, 0.25f, 0.25f, 1.f),
          "Compile Error: %s",
          setting_device_proxy_compile_error.c_str());
    } else if (setting_device_proxy_use_custom_shaders
               && !setting_device_proxy_vertex_shader_blob.empty()
               && !setting_device_proxy_pixel_shader_blob.empty()) {
      ImGui::Text(
          "Custom shader bytecode ready (vs=%zu, ps=%zu)",
          setting_device_proxy_vertex_shader_blob.size(),
          setting_device_proxy_pixel_shader_blob.size());
    } else {
      ImGui::TextUnformatted("Using embedded proxy shaders.");
    }

    if (changed && !g_device_proxy_reenable_pending) {
      if (IsDevkitDeviceProxyModeEnabled() && IsSharedDeviceProxyActive()) {
        renodx::utils::device_proxy::SetProxyRemovePending(true);
        g_device_proxy_reenable_pending = true;
      } else {
        ApplyDeviceProxySettings();
      }
    }

    end_proxy_section();
  }

  if (g_device_proxy_overlay_abort_requested) return pending_selected_device_data;

  return pending_selected_device_data;
}

void RenderInfoPane(reshade::api::device* device, DeviceData* data) {
  if (BeginSettingsSection("Overview")) {
    std::size_t tracked_descriptor_heap_count = 0u;
    std::size_t tracked_descriptor_slot_count = 0u;
    std::size_t tracked_descriptor_capacity = 0u;
    std::size_t tracked_descriptor_ram_bytes = 0u;
    if (device != nullptr) {
      if (auto* descriptor_data = renodx::utils::data::Get<renodx::utils::descriptor::DeviceData>(device);
          descriptor_data != nullptr) {
        const std::shared_lock descriptor_lock(descriptor_data->mutex);
        tracked_descriptor_heap_count = descriptor_data->heaps.size();
        for (const auto& [heap_handle, heap_data] : descriptor_data->heaps) {
          (void)heap_handle;
          tracked_descriptor_slot_count += heap_data.size();
          tracked_descriptor_capacity += heap_data.capacity();
        }
        tracked_descriptor_ram_bytes =
            tracked_descriptor_capacity * sizeof(renodx::utils::descriptor::DescriptorHeapSlot);
      }
    }

    if (device != nullptr) {
      ImGui::Text(
          "Device: %p (%d)",
          device,
          static_cast<int>(device->get_api()));
    } else {
      ImGui::TextUnformatted("Device: not selected");
    }

    if (data != nullptr) {
      ImGui::Text("Captured Draws: %zu", data->draw_details_list.size());
      ImGui::Text("Tracked Shaders: %zu", data->shader_details.size());
      ImGui::Text("Tracked Pipelines: %zu", data->live_pipelines.size());
    }
    ImGui::Text(
        "Tracked Descriptor Heaps: %zu heaps, %zu slots, ~%.2f MiB",
        tracked_descriptor_heap_count,
        tracked_descriptor_slot_count,
        static_cast<double>(tracked_descriptor_ram_bytes) / (1024.0 * 1024.0));

    ImGui::Text("%s", (std::string("Build: ") + __DATE__ + " " + renodx::utils::date::ISO_DATE_TIME).c_str());
    EndSettingsSection();
  }

  if (BeginSettingsSection("MCP")) {
    const auto pipe_name = NarrowAscii(devkit_mcp_session->server.GetPipeName());
    const reshade::api::device* active_snapshot_device = snapshot_device;
    const reshade::api::device* queued_snapshot_device = snapshot_queued_device;

    ImGui::Text("Server: %s", devkit_mcp_session->server.IsRunning() ? "Running" : "Stopped");
    ImGui::Text("Client: %s", devkit_mcp_session->server.IsConnected() ? "Connected" : "Waiting");
    ImGui::Text("Pipe: %s", pipe_name.empty() ? "<unset>" : pipe_name.c_str());
    ImGui::Text("Registered Tools: %zu", devkit_mcp_session->server.GetToolCount());

    if (device != nullptr) {
      ImGui::Text("Selected Device: %p", device);
    } else {
      ImGui::TextUnformatted("Selected Device: not selected");
    }

    ImGui::Text(
        "Snapshot State: %s%s",
        active_snapshot_device == nullptr ? "Idle" : "Capturing",
        queued_snapshot_device == nullptr ? "" : " (queued)");

    EndSettingsSection();
  }

  if (BeginSettingsSection("Swapchain Proxy")) {
    const auto proxy_control = renodx::utils::device_proxy::CopyProxyControlState();
    const bool proxy_teardown_pending = proxy_control.remove_device_proxy;
    const bool proxy_enabled = proxy_control.use_device_proxy && !proxy_teardown_pending;
    const auto output_mode = ResolveDeviceProxyOutputModeConfig();
    const char* proxy_state = "Disabled";
    if (proxy_teardown_pending) {
      proxy_state = "Tearing Down";
    } else if (proxy_enabled) {
      proxy_state = "Enabled";
    }
    const bool dx9ex_upgrade_applied =
        renodx::utils::device_upgrade::shared.data->dx9ex_upgrade_applied.load(std::memory_order_relaxed);
    const bool dx9ex_upgrade_requested =
        renodx::utils::device_upgrade::shared.data->dx9ex_upgrade_requested.load(std::memory_order_relaxed);
    const char* dx9ex_upgrade_state = "Inactive";
    if (dx9ex_upgrade_applied) {
      dx9ex_upgrade_state = "Applied";
    } else if (dx9ex_upgrade_requested) {
      dx9ex_upgrade_state = "Requested";
    }

    ImGui::Text("State: %s", proxy_state);
    ImGui::Text("DX9Ex Upgrade: %s", dx9ex_upgrade_state);
    ImGui::Text("Output: %s", output_mode.output_mode_name);

    if (data != nullptr && data->primary_swapchain_desc.has_value()) {
      const auto& primary_desc = data->primary_swapchain_desc.value();
      ImGui::Text(
          "Primary Swapchain: mode=0x%X (%s), size=%ux%u, hwnd=%p",
          primary_desc.present_mode,
          data->primary_swapchain_is_flip ? "flip" : "non-flip/unknown",
          primary_desc.back_buffer.texture.width,
          primary_desc.back_buffer.texture.height,
          data->primary_swapchain_hwnd);
    } else {
      ImGui::TextUnformatted("Primary Swapchain: not tracked yet");
    }

    ImGui::Text(
        "Proxy Device: %s",
        renodx::utils::device_proxy::proxy_device_reshade == nullptr ? "Not created" : "Ready");
    ImGui::Text(
        "Proxy Swapchain: %s",
        renodx::utils::device_proxy::proxy_swap_chain == nullptr ? "Not created" : "Ready");

    EndSettingsSection();
  }
}

void RenderShaderViewDisassembly(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  std::string disassembly_string;
  bool ok = ComputeDisassemblyForShaderDetails(device, data, shader_details);

  if (ok) {
    disassembly_string.assign(std::get<std::string>(shader_details->disassembly));
  } else {
    disassembly_string.assign(std::get<std::exception>(shader_details->disassembly).what());
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(192, 0, 0, 255));
  }

  ImGui::InputTextMultiline(
      "##disassemblyCode",
      const_cast<char*>(disassembly_string.c_str()),
      disassembly_string.length(),
      ImVec2(-4, -4),
      ImGuiInputTextFlags_ReadOnly);
  if (!ok) {
    ImGui::PopStyleColor();
  }
}

void RenderShaderViewLive(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  std::string live_string;
  bool failed = false;
  if (shader_details->disk_shader.has_value()) {
    if (!shader_details->disk_shader->IsCompilationOK()) {
      live_string = shader_details->disk_shader->GetCompilationException().what();
    } else if (shader_details->disk_shader->is_hlsl
               || shader_details->disk_shader->is_glsl
               || shader_details->disk_shader->is_slang) {
      try {
        live_string = renodx::utils::path::ReadTextFile(shader_details->disk_shader->file_path);
      } catch (std::exception& e) {
        live_string = e.what();
        failed = true;
      }
    }
  }
  if (failed) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(192, 0, 0, 255));
  }
  ImGui::InputTextMultiline(
      std::format("##shader_view_live_0x{:08x}", shader_details->shader_hash).c_str(),
      const_cast<char*>(live_string.c_str()),
      live_string.length() + 1,
      ImVec2(-4, -4),
      ImGuiInputTextFlags_ReadOnly);
  if (failed) {
    ImGui::PopStyleColor();
  }
}

void RenderShaderViewDecompilation(reshade::api::device* device, DeviceData* data, ShaderDetails* shader_details) {
  std::string decompilation_string;
  bool failed = !ComputeDecompilationForShaderDetails(device, data, shader_details);

  if (std::holds_alternative<std::exception>(shader_details->decompilation)) {
    decompilation_string.assign(std::get<std::exception>(shader_details->decompilation).what());
    failed = true;
  } else if (std::holds_alternative<std::string>(shader_details->decompilation)) {
    decompilation_string.assign(std::get<std::string>(shader_details->decompilation));
  }

  if (failed) {
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(192, 0, 0, 255));
  }
  ImGui::InputTextMultiline(
      "##decompilationCode",
      const_cast<char*>(decompilation_string.c_str()),
      decompilation_string.length() + 1,
      ImVec2(-4, -4),
      ImGuiInputTextFlags_ReadOnly);
  if (failed) {
    ImGui::PopStyleColor();
  }
}

// Returns false selection is to be removed
void RenderShaderView(reshade::api::device* device, DeviceData* data, SettingSelection& selection) {
  ImGui::PushID(std::format("##shader_view_tab_0x{:08x}", selection.shader_hash).c_str());
  auto style = ImGui::GetStyleColorVec4(ImGuiCol_Text);
  if (!selection.is_pinned) {
    style.w *= 0.5f;
  } else if (selection.is_current) {
  }
  ImGui::PushStyleColor(ImGuiCol_Text, style);
  bool open = ImGui::BeginTabItem(
      std::format("0x{:08x}", selection.shader_hash).c_str(),
      &selection.is_alive,
      selection.GetTabItemFlags());

  ImGui::PopStyleColor();
  ImGui::PopID();

  if (ImGui::IsItemClicked()) {
    MakeSelectionCurrent(selection);
  }
  if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
    selection.is_pinned = true;
  }

  if (open) {
    if (ImGui::BeginChild(
            std::format("##shader_view_tab_child_0x{:08x}", selection.shader_hash).c_str(),
            ImVec2(0, 0))) {
      auto* shader_details = data->GetShaderDetails(selection.shader_hash);

      switch (selection.shader_view) {
        case 0:
          RenderShaderViewDisassembly(device, data, shader_details);
          break;
        case 1:
          RenderShaderViewLive(device, data, shader_details);
          break;
        case 2:
          RenderShaderViewDecompilation(device, data, shader_details);
        default:
          break;
      }
    }
    ImGui::EndChild();
    ImGui::EndTabItem();
  }
}
void RenderResourceViewHistory(reshade::api::device* device, DeviceData* data, reshade::api::resource resource) {
  auto current_snapshot_index = 0;
  for (auto& draw_details : data->draw_details_list) {
    for (auto& [slot_space, resource_view_details] : draw_details.srv_binds) {
      const auto& slot = slot_space.first;
      const auto& space = slot_space.second;
      if (resource_view_details.resource.handle != resource.handle) continue;
      if (draw_details.resource_binds.has_value()) {
        if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
              return bind.type == ResourceBind::BindType::SRV && bind.slot == slot && bind.space == space;
            })) {
          continue;
        }
      }
      if (space == 0) {
        CreateDrawIndexLink(
            std::format("Snapshot {:03d}", current_snapshot_index),
            current_snapshot_index);
        ImGui::SameLine();
        ImGui::Text(": T%d", slot);
      } else {
        CreateDrawIndexLink(
            std::format("Snapshot {:03d}", current_snapshot_index),
            current_snapshot_index);
        ImGui::SameLine();
        ImGui::Text(": T%d,space%d", slot, space);
      }
    }
    for (const auto& [slot_space, resource_view_details] : draw_details.uav_binds) {
      const auto& slot = slot_space.first;
      const auto& space = slot_space.second;
      if (resource_view_details.resource.handle != resource.handle) continue;
      if (draw_details.resource_binds.has_value()) {
        if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
              return bind.type == ResourceBind::BindType::UAV && bind.slot == slot && bind.space == space;
            })) {
          continue;
        }
      }
      if (space == 0) {
        CreateDrawIndexLink(
            std::format("Snapshot {:03d}", current_snapshot_index),
            current_snapshot_index);
        ImGui::SameLine();
        ImGui::Text(": U%d", slot);
      } else {
        CreateDrawIndexLink(
            std::format("Snapshot {:03d}", current_snapshot_index, slot, space),
            current_snapshot_index);
        ImGui::SameLine();
        ImGui::Text(": U%d,space%d", slot, space);
      }
    }
    for (const auto& [slot, resource_view_details] : draw_details.render_targets) {
      if (resource_view_details.resource.handle != resource.handle) continue;
      CreateDrawIndexLink(
          std::format("Snapshot {:03d}", current_snapshot_index, slot),
          current_snapshot_index);
      ImGui::SameLine();
      ImGui::Text(": RTV%d", slot);
    }
    if (draw_details.copy_source == resource.handle) {
      CreateDrawIndexLink(
          std::format("Snapshot {:03d}", current_snapshot_index),
          current_snapshot_index);
      ImGui::SameLine();
      ImGui::Text(": Copy Source");
    }
    if (draw_details.copy_destination == resource.handle) {
      CreateDrawIndexLink(
          std::format("Snapshot {:03d}", current_snapshot_index),
          current_snapshot_index);
      ImGui::SameLine();
      ImGui::Text(": Copy Destination");
    }

    current_snapshot_index++;
  }
}

void RenderResourceViewPreview(reshade::api::effect_runtime* runtime, reshade::api::device* device, DeviceData* data, reshade::api::resource resource) {
  reshade::api::resource clone = {0u};
  reshade::api::resource_desc desc = {};
  bool destroyed = false;
  const auto found_info = renodx::utils::resource::GetResourceInfo(resource, [&](const renodx::utils::resource::ResourceInfo& info) {
    clone = info.clone;
    desc = info.desc;
    destroyed = info.destroyed;
  });
  if (!found_info || destroyed) return;
  if (desc.type == reshade::api::resource_type::buffer) return;

  if (clone.handle != 0u) {
    RenderResourceViewPreview(runtime, device, data, clone);
    return;
  }

  reshade::api::format format = reshade::api::format_to_default_typed(desc.texture.format);
  switch (desc.texture.format) {
    case reshade::api::format::b10g10r10a2_typeless:
      format = reshade::api::format::b10g10r10a2_unorm;
      break;
    case reshade::api::format::r8g8b8a8_typeless:
      format = reshade::api::format::r8g8b8a8_unorm;
      break;
    case reshade::api::format::r16g16b16a16_typeless:
      format = reshade::api::format::r16g16b16a16_float;
      break;
    default:
      break;
  }
  if (format == reshade::api::format::unknown) {
    return;
  }
  bool is_valid = (desc.type == reshade::api::resource_type::texture_2d
                   || desc.type == reshade::api::resource_type::surface);
  if (!is_valid) return;

  if (runtime->get_device() != device) {
    const auto* proxy = renodx::utils::device_proxy::shared.data;
    if ((device->get_api() != reshade::api::device_api::d3d11
         && device->get_api() != reshade::api::device_api::opengl && !data->is_d3d9_ex)
        || runtime->get_device()->get_api() != reshade::api::device_api::d3d12
        || proxy == nullptr || proxy->proxy_reshade_device.load(std::memory_order_acquire) != runtime->get_device()) {
      ImGui::TextDisabled("Preview unavailable on this device.");
      return;
    }
    if (desc.type != reshade::api::resource_type::texture_2d || desc.texture.samples != 1
        || desc.texture.depth_or_layers != 1 || !devkit_resource_preview::IsSupportedFormat(device->get_api(), desc.texture.format)) {
      ImGui::TextDisabled("Preview unavailable for this texture.");
      return;
    }
    const std::unique_lock lock(devkit_resource_preview::mutex);
    auto& preview = devkit_resource_preview::previews[{device, resource.handle}];
    if (preview.source_destroyed) return;
    if (preview.destination_queue == nullptr) {
      preview.destination_queue = runtime->get_command_queue();
    }
    if (preview.destination_queue != runtime->get_command_queue()) {
      ImGui::TextDisabled("Preview in use on another queue.");
      return;
    }
    preview.requested = true;
    if (preview.ready && preview.transport.proxy_device == runtime->get_device()) {
      const float width = std::min(ImGui::GetContentRegionAvail().x, static_cast<float>(desc.texture.width));
      ImGui::Image(preview.view.handle, ImVec2(width, width * desc.texture.height / desc.texture.width));
    } else {
      ImGui::TextDisabled("Waiting for source preview.");
    }
    return;
  }

  auto srvs = data->preview_srvs[resource.handle];

  reshade::api::resource_view srv = {0};
  auto pair = srvs.find(format);
  if (pair == srvs.end()) {
    if (!device->create_resource_view(
        resource,
        reshade::api::resource_usage::shader_resource,
        reshade::api::resource_view_desc(format),
        &srv)) {
      ImGui::TextDisabled("Preview unavailable for this texture.");
      return;
    }
    srvs[format] = srv;
  } else {
    if (destroyed) {
      device->destroy_resource_view(srv);
      srvs.erase(pair);
      return;
    }
    srv = pair->second;
  }

  auto available_size = ImGui::GetContentRegionAvail();
  auto output_size = ImVec2(
      static_cast<float>(desc.texture.width),
      static_cast<float>(desc.texture.height));
  auto x_overage = output_size.x - available_size.x;
  auto y_overage = output_size.y - available_size.y;
  auto scale = 1.f;
  if (x_overage > y_overage) {
    if (x_overage > 0) {
      scale = available_size.x / output_size.x;
    }
  } else if (y_overage > 0) {
    scale = available_size.y / output_size.y;
  }

  output_size.x *= scale;
  output_size.y *= scale;

  ImGui::Image(srv.handle, output_size, ImVec2(0, 0), ImVec2(1, 1));
}

void RenderResourceCloneHotSwapControls(reshade::api::device* device, const reshade::api::resource& resource) {
  auto* info = TryGetTrackedResourceInfo(resource);
  const auto* blocked_enable_reason = GetResourceCloneToggleBlockedReason(device, info, true);
  const bool is_managed = IsDevkitCloneManagedResource(info);
  const bool is_enabled = is_managed && info->clone_enabled;

  if (is_enabled) {
    ImGui::Text("Clone HotSwap: Enabled");
  } else if (is_managed) {
    ImGui::Text("Clone HotSwap: Disabled");
  } else {
    ImGui::Text("Clone HotSwap: Not Enabled");
  }

  if (is_enabled) {
    if (ImGui::Button("Disable Clone HotSwap")) {
      (void)SetResourceCloneHotSwapState(device, resource, false);
    }
  } else {
    ImGui::BeginDisabled(blocked_enable_reason != nullptr);
    if (ImGui::Button("Enable Clone HotSwap")) {
      (void)SetResourceCloneHotSwapState(device, resource, true);
    }
    ImGui::EndDisabled();
  }

  if (blocked_enable_reason != nullptr && !is_enabled) {
    ImGui::TextDisabled("%s", blocked_enable_reason);
  }
}

struct __declspec(uuid("13261223-1425-409a-a3e9-60835d7500c0")) DiagnosticPanel {
  int mode = 0;
  float depth_range[2] = {0.f, 1.f};
  float motion_scale[2] = {1.f, 1.f};
  float motion_maximum = 64.f;
  reshade::api::device* source_device = nullptr;
  uint64_t source_view = 0;
  std::shared_ptr<devkit_resource_analysis::PendingRequest> pending;
  reshade::api::resource texture = {};
  reshade::api::resource_view view = {};
  ImVec2 size = {};
  std::string error;

  void ReleaseImage(reshade::api::effect_runtime* runtime) {
    if (texture.handle == 0u) return;
    runtime->get_command_queue()->wait_idle();
    if (view.handle != 0u) {
      runtime->get_device()->destroy_resource_view(view);
    }
    runtime->get_device()->destroy_resource(texture);
    view = {};
    texture = {};
  }
};

void OnDestroyDiagnosticPanel(reshade::api::effect_runtime* runtime) {
  if (auto* panel = renodx::utils::data::Get<DiagnosticPanel>(runtime)) {
    panel->ReleaseImage(runtime);
    renodx::utils::data::Delete(runtime, panel);
  }
}

// Returns false selection is to be removed
void RenderResourceView(reshade::api::effect_runtime* runtime, reshade::api::device* device, DeviceData* data, SettingSelection& selection) {
  ImGui::PushID(std::format("##resource_view_view_tab_0x{:08x}", selection.resource_view_handle).c_str());
  auto style = ImGui::GetStyleColorVec4(ImGuiCol_Text);
  if (!selection.is_pinned) {
    style.w *= 0.5f;
  } else if (selection.is_current) {
  }
  ImGui::PushStyleColor(ImGuiCol_Text, style);
  bool open = ImGui::BeginTabItem(
      std::format("0x{:08x}", selection.resource_handle).c_str(),
      &selection.is_alive,
      selection.GetTabItemFlags());

  ImGui::PopStyleColor();
  ImGui::PopID();

  if (ImGui::IsItemClicked()) {
    MakeSelectionCurrent(selection);
  }
  if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
    selection.is_pinned = true;
  }

  if (open) {
    if (ImGui::BeginChild(
            std::format("##resource_view_tab_child_0x{:08x}", selection.resource_handle).c_str(),
            ImVec2(0, 0))) {
      reshade::api::resource resource = {selection.resource_handle};
      auto* info = TryGetTrackedResourceInfo(resource);
      RenderResourceCloneHotSwapControls(device, resource);
      RenderResourceUploadSignatureSection(info);
      ImGui::Separator();
      switch (selection.resource_view) {
        case 0:
          RenderResourceViewHistory(device, data, resource);
          break;
        case 1:
          RenderResourceViewPreview(runtime, device, data, resource);
          break;
        case 2: {
          if (selection.resource_view_handle == 0u) {
            ImGui::TextDisabled("Select a captured resource view.");
            break;
          }
          DiagnosticPanel* panel = nullptr;
          renodx::utils::data::CreateOrGet(runtime, panel);
          ImGui::Combo("Display", &panel->mode, "Depth\0Motion direction\0Motion magnitude\0");
          if (panel->mode == 0) {
            ImGui::InputFloat2("Depth range", panel->depth_range);
          } else {
            ImGui::InputFloat2("Motion scale", panel->motion_scale);
            ImGui::InputFloat("Full magnitude", &panel->motion_maximum);
          }
          if (ImGui::Button("Capture")) {
            panel->ReleaseImage(runtime);
            panel->pending.reset();
            panel->error.clear();
            panel->source_device = device;
            panel->source_view = selection.resource_view_handle;
            if (panel->mode == 0 && !(std::isfinite(panel->depth_range[0]) && std::isfinite(panel->depth_range[1]) && panel->depth_range[1] > panel->depth_range[0])) {
              panel->error = "Enter a finite, increasing depth range.";
            } else if (panel->mode != 0 && !(std::isfinite(panel->motion_scale[0]) && std::isfinite(panel->motion_scale[1]) && std::isfinite(panel->motion_maximum) && panel->motion_maximum > 0.f)) {
              panel->error = "Enter finite motion scales and a positive maximum.";
            } else {
              panel->pending = std::make_shared<devkit_resource_analysis::PendingRequest>();
              panel->pending->resource_view = {selection.resource_view_handle};
              auto& options = panel->pending->diagnostic.emplace();
              if (panel->mode == 0) {
                options.minimum = panel->depth_range[0];
                options.maximum = panel->depth_range[1];
              } else {
                options.display = (panel->mode == 1 ? devkit_resource_analysis::DiagnosticDisplay::MOTION_DIRECTION : devkit_resource_analysis::DiagnosticDisplay::MOTION_MAGNITUDE);
                options.maximum = panel->motion_maximum;
                options.motion_scale_x = panel->motion_scale[0];
                options.motion_scale_y = panel->motion_scale[1];
              }
              panel->pending->captured_preview.emplace();
              data->pending_resource_analysis_requests.push_back(panel->pending);
            }
          }
          if (panel->source_device != device || panel->source_view != selection.resource_view_handle) break;
          if (const auto request = panel->pending) {
            const std::unique_lock lock(request->mutex);
            if (!request->completed) {
              ImGui::TextDisabled("Waiting for capture.");
              break;
            }
            if (request->result->is_error) {
              panel->error = request->result->text;
            } else {
              auto& pixels = *request->captured_preview;
              const reshade::api::subresource_data upload = {.data = pixels.rgba.data(), .row_pitch = pixels.width * 4u, .slice_pitch = pixels.width * pixels.height * 4u};
              auto* destination = runtime->get_device();
              constexpr auto format = reshade::api::format::r8g8b8a8_unorm;
              constexpr auto usage = reshade::api::resource_usage::shader_resource;
              if (destination->create_resource(reshade::api::resource_desc(pixels.width, pixels.height, 1, 1, format, 1, reshade::api::memory_heap::gpu_only, usage), &upload, usage, &panel->texture)
                  && destination->create_resource_view(panel->texture, usage, reshade::api::resource_view_desc(format), &panel->view)) {
                panel->size = {static_cast<float>(pixels.width), static_cast<float>(pixels.height)};
              } else {
                panel->error = "Could not create the preview texture or view.";
                reshade::log::message(reshade::log::level::error, panel->error.c_str());
                panel->ReleaseImage(runtime);
              }
            }
            panel->pending.reset();
          }
          if (!panel->error.empty()) {
            ImGui::TextWrapped("%s", panel->error.c_str());
          }
          if (panel->view.handle != 0u) {
            const float width = std::min(ImGui::GetContentRegionAvail().x, panel->size.x);
            ImGui::Image(panel->view.handle, {width, width * panel->size.y / panel->size.x});
          }
          break;
        }
        default:
          break;
      }
    }
    ImGui::EndChild();
    ImGui::EndTabItem();
  }
}

void RenderConstantBufferViewPreview(reshade::api::device* device, DeviceData* data, uint64_t constant_buffer_handle) {
  auto details = device->get_resource_desc({constant_buffer_handle});

  if (details.type == reshade::api::resource_type::buffer) {
    auto data = renodx::utils::constants::GetResourceCache(device, {constant_buffer_handle});
    if (data.empty()) {
      data = renodx::utils::constants::GetResourceHistory(device, {constant_buffer_handle});
    }

    auto len = data.size() / sizeof(float);
    std::span<float> float_view = {
        reinterpret_cast<float*>(data.data()),
        reinterpret_cast<float*>(data.data()) + len};
    std::span<uint32_t> uint32_view = {
        reinterpret_cast<uint32_t*>(data.data()),
        reinterpret_cast<uint32_t*>(data.data()) + len};
    std::span<int32_t> int32_view = {
        reinterpret_cast<int32_t*>(data.data()),
        reinterpret_cast<int32_t*>(data.data()) + len};

    if (ImGui::BeginTable(
            std::format("##constant_buffer_view_tab_child_table_0x{:08x}", constant_buffer_handle).c_str(),
            5,
            ImGuiTableFlags_BordersInner | ImGuiTableFlags_BordersV | ImGuiTableFlags_BordersOuterH
                | ImGuiTableFlags_Resizable
                | ImGuiTableFlags_NoBordersInBody | ImGuiTableFlags_ScrollY,
            ImVec2(-4, -4))) {
      ImGui::TableSetupColumn("Position", ImGuiTableColumnFlags_NoHide);
      ImGui::TableSetupColumn("float", ImGuiTableColumnFlags_NoHide);
      ImGui::TableSetupColumn("uint32", ImGuiTableColumnFlags_NoHide);
      ImGui::TableSetupColumn("int32", ImGuiTableColumnFlags_NoHide);
      ImGui::TableSetupColumn("Offset", ImGuiTableColumnFlags_NoHide);
      ImGui::TableSetupScrollFreeze(0, 1);
      ImGui::TableHeadersRow();

      int row_index = 0;
      int cell_index_id = 0x6000;

      for (auto i = 0; i < len; ++i) {
        ImGui::TableNextRow();

        if (ImGui::TableNextColumn()) {
          ImGui::PushID(cell_index_id++);
          ImGui::TextUnformatted(std::format("[{}].{}", i / 4u, "xyzw"[i % 4]).c_str());
          ImGui::PopID();
        }

        if (ImGui::TableNextColumn()) {
          ImGui::TextUnformatted(std::format("{}", float_view[i]).c_str());
          ImGui::PushID(cell_index_id++);
          ImGui::PopID();
        }

        if (ImGui::TableNextColumn()) {
          ImGui::TextUnformatted(std::format("{}", uint32_view[i]).c_str());
          ImGui::PushID(cell_index_id++);
          ImGui::PopID();
        }

        if (ImGui::TableNextColumn()) {
          ImGui::PushID(cell_index_id++);
          ImGui::TextUnformatted(std::format("{}", int32_view[i]).c_str());
          ImGui::PopID();
        }

        if (ImGui::TableNextColumn()) {
          ImGui::PushID(cell_index_id++);
          ImGui::TextUnformatted(std::format("{}", i).c_str());
          ImGui::PopID();
        }

        row_index++;
      }

      ImGui::EndTable();
    }
  }
}

void RenderConstantBufferViewHistory(reshade::api::device* device, DeviceData* data, uint64_t constant_buffer_handle) {
  auto current_snapshot_index = 0;
  for (auto& draw_details : data->draw_details_list) {
    for (const auto& [slot_space, buffer_range] : draw_details.constants) {
      const auto& slot = slot_space.first;
      const auto& space = slot_space.second;
      if (buffer_range.buffer.handle != constant_buffer_handle) continue;
      if (draw_details.resource_binds.has_value()) {
        if (std::ranges::none_of(*draw_details.resource_binds, [&slot, &space](const ResourceBind& bind) {
              return bind.type == ResourceBind::BindType::CBV && bind.slot == slot && bind.space == space;
            })) {
          continue;
        }
      }
      if (space == 0) {
        ImGui::Text("Snapshot %03d: C%d", current_snapshot_index, slot);
      } else {
        ImGui::Text("Snapshot %03d: C%d,space%d", current_snapshot_index, slot, space);
      }
    }
    if (draw_details.copy_source == constant_buffer_handle) {
      ImGui::Text("Snapshot %03d: Copy Source", current_snapshot_index);
    }
    if (draw_details.copy_destination == constant_buffer_handle) {
      ImGui::Text("Snapshot %03d: Copy Destination", current_snapshot_index);
    }
    current_snapshot_index++;
  }
}

void RenderConstantBufferView(reshade::api::device* device, DeviceData* data, SettingSelection& selection) {
  ImGui::PushID(std::format("##constant_buffer_view_tab_0x{:08x}", selection.constant_buffer_handle).c_str());
  auto style = ImGui::GetStyleColorVec4(ImGuiCol_Text);
  if (!selection.is_pinned) {
    style.w *= 0.5f;
  } else if (selection.is_current) {
  }
  ImGui::PushStyleColor(ImGuiCol_Text, style);
  bool open = ImGui::BeginTabItem(
      std::format("0x{:08x}", selection.constant_buffer_handle).c_str(),
      &selection.is_alive,
      selection.GetTabItemFlags());

  ImGui::PopStyleColor();
  ImGui::PopID();

  if (ImGui::IsItemClicked()) {
    MakeSelectionCurrent(selection);
  }
  if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
    selection.is_pinned = true;
  }

  if (open) {
    if (ImGui::BeginChild(
            std::format("##constant_buffer_view_tab_child_0x{:08x}", selection.constant_buffer_handle).c_str(),
            ImVec2(0, 0))) {
      switch (selection.constant_view) {
        case 0:
          RenderConstantBufferViewHistory(device, data, selection.constant_buffer_handle);
          break;
        case 1:
          RenderConstantBufferViewPreview(device, data, selection.constant_buffer_handle);
        default:
          break;
      }
    }
    ImGui::EndChild();
    ImGui::EndTabItem();
  }
}

void InitializeUserSettings() {
  float target_fps;
  if (reshade::get_config_value(nullptr, "renodx-dev", "FPSLimit", target_fps)) {
    std::atomic_ref(renodx::utils::swapchain::fps_limit).store(target_fps, std::memory_order_relaxed);
  }
  {
    char temp[256] = "";
    size_t size = 256;
    if (reshade::get_config_value(nullptr, "renodx-dev", "ToolsPath", temp, &size)) {
      const auto tools_path = devkit_tools_path::TrimTrailingWhitespace(std::string(temp));
      renodx::utils::shader::compiler::directx::SetToolsPath(tools_path);
      renodx::utils::shader::compiler::vulkan::SetToolsPath(tools_path);
    }
  }
  {
    char temp[256] = "";
    size_t size = 256;
    if (reshade::get_config_value(nullptr, "renodx-dev", "LivePath", temp, &size)) {
      auto temp_string = devkit_tools_path::TrimTrailingWhitespace(std::string(temp));
      renodx::utils::shader::compiler::watcher::SetLivePath(temp_string);
    }
  }
  EnsureDevkitOutputDirectories(renodx::utils::shader::compiler::watcher::GetLivePath());
  const auto boot_cache_entry_count = ReloadBootTextureCache(renodx::utils::shader::compiler::watcher::GetLivePath());
  if (boot_cache_entry_count > 0u) {
    reshade::log::message(
        reshade::log::level::info,
        std::format(
            "devkit::InitializeUserSettings(Loaded {} boot texture replacement(s))",
            boot_cache_entry_count)
            .c_str());
  }

  for (const auto& [key, value] : std::vector<std::pair<const char*, std::atomic_bool*>>({
           {"TraceAll", &renodx::utils::trace::trace_all},
           {"TracePipelineCreation", &renodx::utils::trace::trace_pipeline_creation},
           {"TraceDescriptorTables", &renodx::utils::descriptor::trace_descriptor_tables},
           {"TraceConstantBuffers", &renodx::utils::constants::capture_constant_buffers},
           {"SnapshotTraceWithSnapshot", &snapshot_trace_with_snapshot},
           {"SnapshotPaneShowVertexShaders", &snapshot_pane_show_vertex_shaders},
           {"SnapshotPaneShowPixelShaders", &snapshot_pane_show_pixel_shaders},
           {"SnapshotPaneShowComputeShaders", &snapshot_pane_show_compute_shaders},
           {"SnapshotPaneShowBlends", &snapshot_pane_show_blends},
           {"SnapshotPaneExpandAllNodes", &snapshot_pane_expand_all_nodes},
           {"SnapshotPaneFilterResourcesByShaderUse", &snapshot_pane_filter_resources_by_shader_use},
           {"SnapshotPaneShowNonExecutedCommandLists", &snapshot_pane_show_non_executed_command_lists},
           {"ShadersPaneShowVertexShaders", &shaders_pane_show_vertex_shaders},
           {"ShadersPaneShowPixelShaders", &shaders_pane_show_pixel_shaders},
           {"ShadersPaneShowComputeShaders", &shaders_pane_show_compute_shaders},
       })) {
    bool temp = *value;
    if (reshade::get_config_value(nullptr, "renodx-dev", key, temp)) {
      *value = temp;
    }
  }
  for (const auto& [key, value] : std::vector<std::pair<const char*, bool*>>({
           {"SwapChainDeviceProxyForceDX9Ex", &setting_device_proxy_force_dx9_ex},
           {"SwapChainDeviceProxyForceDisableFlip", &setting_device_proxy_force_disable_flip},
           {"SwapChainDeviceProxyUseCustomShaders", &setting_device_proxy_use_custom_shaders},
       })) {
    bool temp = *value;
    if (reshade::get_config_value(nullptr, "renodx-dev", key, temp)) {
      *value = temp;
    }
  }
  for (const auto& [key, value] : std::vector<std::pair<const char*, std::atomic_uint32_t*>>({
           {"TraceInitialFrameCount", &renodx::utils::trace::trace_initial_frame_count},
       })) {
    uint32_t temp = *value;
    if (reshade::get_config_value(nullptr, "renodx-dev", key, temp)) {
      *value = temp;
    }
  }
  {
    bool reset_persisted_mode = false;
    uint32_t temp = 0u;
    if (reshade::get_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyMode", temp)
        && (temp == 1u || temp == 2u)) {
      reshade::set_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyMode", 0u);
      reset_persisted_mode = true;
    }

    setting_device_proxy_mode = DeviceProxyMode::NONE;
    if (reset_persisted_mode) {
      reshade::log::message(
          reshade::log::level::info,
          "devkit::InitializeUserSettings(Device Proxy mode reset to None for this launch)");
    }
  }
  {
    uint32_t temp = setting_device_proxy_output_mode;
    bool has_mode = reshade::get_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyOutputMode", temp);
    if (has_mode) {
      setting_device_proxy_output_mode = (temp > 2u) ? 2u : temp;
    } else {
      uint32_t legacy_format = 0u;
      uint32_t legacy_color_space = 0u;
      const bool has_legacy_format =
          reshade::get_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyTargetFormat", legacy_format);
      const bool has_legacy_color_space =
          reshade::get_config_value(nullptr, "renodx-dev", "SwapChainDeviceProxyTargetColorSpace", legacy_color_space);
      if (has_legacy_format || has_legacy_color_space) {
        if (legacy_format == 1u || legacy_color_space == 1u) {
          setting_device_proxy_output_mode = 1u;  // HDR10
        } else {
          setting_device_proxy_output_mode = 2u;  // scRGB
        }
        reshade::set_config_value(
            nullptr,
            "renodx-dev",
            "SwapChainDeviceProxyOutputMode",
            setting_device_proxy_output_mode);
      }
    }
  }
  if (setting_device_proxy_use_custom_shaders) {
    (void)CompileDeviceProxyShadersFromFiles();
  }
  if (setting_device_proxy_force_dx9_ex) {
    renodx::utils::device_upgrade::use_dx9ex_upgrade = true;
    g_device_proxy_dx9ex_bootstrap_pending = true;
    reshade::log::message(
        reshade::log::level::info,
        "devkit::InitializeUserSettings(Force DX9Ex bootstrap armed for this launch)");
  }
  if (setting_device_proxy_force_disable_flip) {
    g_device_proxy_disable_flip_bootstrap_pending = true;
    reshade::log::message(
        reshade::log::level::info,
        "devkit::InitializeUserSettings(Force Disable Flip bootstrap armed for this launch)");
  }
  ApplyDeviceProxySettings();
}

// @see https://pthom.github.io/imgui_manual_online/manual/imgui_manual.html
void OnRegisterOverlay(reshade::api::effect_runtime* runtime) {
  DeviceData* data = nullptr;
  std::vector<SettingsDeviceOption> device_options = {};
  std::unique_lock<std::shared_mutex> data_lock;
  uint32_t selected_device_index = 0u;
  {
    std::shared_lock list_lock(device_data_list_mutex);
    const auto size = device_data_list.size();
    selected_device_index = size == 0
                                ? 0u
                                : std::min<uint32_t>(
                                      device_data_index.load(std::memory_order_relaxed),
                                      static_cast<uint32_t>(size - 1u));
    device_options.reserve(size);

    for (auto i = 0; i < size; ++i) {
      auto* device_data = device_data_list.at(i);
      if (device_data->device == nullptr) {
        assert(device_data->device != nullptr);
        continue;
      }
      std::stringstream s;
      s << PRINT_PTR(reinterpret_cast<uint64_t>(device_data->device));
      s << " (" << device_data->device->get_api() << ")";
      device_options.push_back(SettingsDeviceOption{
          .index = static_cast<uint32_t>(i),
          .device_data = device_data,
          .label = s.str(),
      });
      if (i == selected_device_index) {
        data = device_data;
      }
    }

    if (data != nullptr) {
      data_lock = std::unique_lock(data->mutex);
    }
  }
  // auto* data = renodx::utils::data::Get<DeviceData>(device);

  // Runtime may be on a separate device
  if (data == nullptr) return;

  auto* device = data->device;

  if (data->runtime == nullptr) {
    data->runtime = runtime;
  }

  static auto setting_side_sheet_width = 96.f;

  const auto x_height = ImGui::CalcTextSize("x").y;

  ImGui::SetNextWindowSizeConstraints(
      {SETTING_NAV_RAIL_SIZE + 128 + 128 + 96,
       (2 * x_height) + (SETTING_NAV_RAIL_SIZE * static_cast<float>(SETTING_NAV_TITLES.size()))},
      {FLT_MAX, FLT_MAX});

  if (ImGui::BeginChild("DevKit", ImVec2(0, 0), ImGuiChildFlags_None, ImGuiWindowFlags_MenuBar)) {
    RenderMenuBar(device, data);

    RenderNavRail(device, data);

    ImGui::SameLine();

    auto size_remaining = ImGui::GetContentRegionAvail().x;

    ImGui::SetNextWindowSizeConstraints({128.f, 0}, {size_remaining - 8 - 128 - setting_side_sheet_width, FLT_MAX});
    if (ImGui::BeginChild("##LayoutList", ImVec2(0, 0), ImGuiChildFlags_ResizeX)) {
      switch (setting_nav_item) {
        case 0:
          RenderCapturePane(device, data);
          break;
        case 1:
          RenderShadersPane(device, data);
          break;
        case 2:
          RenderResourcesPane(device, data);
          break;
        case 3:
          RenderShaderDefinesPane(device, data);
          break;
        case 4:
          RenderSettingsPane(device, data, device_options, selected_device_index);
          break;
        case 5:
          RenderInfoPane(device, data);
          break;
        default:
          break;
      }
    }
    ImGui::EndChild();

    if (g_device_proxy_overlay_abort_requested) {
      g_device_proxy_overlay_abort_requested = false;
      ImGui::EndChild();
      return;
    }

    ImGui::SameLine();

    size_remaining = ImGui::GetContentRegionAvail().x;
    ImGui::SetNextWindowSizeConstraints({size_remaining - 4 - setting_side_sheet_width, 0}, {size_remaining - 96, FLT_MAX});
    if (ImGui::BeginChild("##Details", {0, 0}, ImGuiChildFlags_ResizeX)) {
      if (!setting_open_tabs.empty()) {
        if (ImGui::BeginTabBar("##SelectedTabs", ImGuiTabBarFlags_Reorderable | ImGuiTabBarFlags_FittingPolicyScroll)) {
          for (auto& selection : setting_open_tabs) {
            if (selection.shader_hash != 0u) {
              RenderShaderView(device, data, selection);
            } else if (selection.resource_handle != 0u) {
              RenderResourceView(runtime, device, data, selection);
            } else if (selection.constant_buffer_handle != 0u) {
              RenderConstantBufferView(device, data, selection);
            }
          }
          RemoveDeadSelections();
          ImGui::EndTabBar();
        }
      }
    }
    ImGui::EndChild();
    ImGui::SameLine();

    size_remaining = ImGui::GetContentRegionAvail().x;
    ImGui::SetNextWindowSizeConstraints({96, 0}, {FLT_MAX, FLT_MAX});
    if (ImGui::BeginChild("##SideSheet", {0, 0}, ImGuiChildFlags_AutoResizeX)) {
      auto selection = GetCurrentSelection();
      if (selection.has_value()) {
        if (selection->get().shader_hash != 0u) {
          ImGui::RadioButton("Disassembly", &selection->get().shader_view, 0);
          ImGui::RadioButton("Live Shader", &selection->get().shader_view, 1);
          ImGui::RadioButton("Decompilation", &selection->get().shader_view, 2);
        } else if (selection->get().resource_handle != 0u) {
          ImGui::RadioButton("History", &selection->get().resource_view, 0);
          ImGui::RadioButton("Preview", &selection->get().resource_view, 1);
          if (selection->get().resource_view_handle != 0u) {
            ImGui::RadioButton("Diagnostic", &selection->get().resource_view, 2);
          }
        } else if (selection->get().constant_buffer_handle != 0u) {
          ImGui::RadioButton("History", &selection->get().constant_view, 0);
          ImGui::RadioButton("Preview", &selection->get().constant_view, 1);
        }
      }
      setting_side_sheet_width = ImGui::CalcItemWidth();
    }
    ImGui::EndChild();

  }
  ImGui::EndChild();
}

void OnExecuteCommandList(
    reshade::api::command_queue* queue,
    reshade::api::command_list* cmd_list) {
  if (snapshot_device == nullptr) return;

  auto* device = cmd_list->get_device();
  if (device != snapshot_device) return;
  if (!SupportsSnapshotSubmissionOrder(device->get_api())) return;

  auto* device_data = renodx::utils::data::Get<DeviceData>(device);
  if (device_data == nullptr) return;

  const uint32_t order = snapshot_submission_counter.fetch_add(1u, std::memory_order_relaxed) + 1u;
  const uint64_t cmd_handle = reinterpret_cast<uint64_t>(cmd_list);

  std::unique_lock lock(device_data->mutex);
  const auto index_pair = device_data->draw_detail_indexes_by_cmd_list.find(cmd_handle);
  if (index_pair == device_data->draw_detail_indexes_by_cmd_list.end()) return;

  for (const auto draw_index : index_pair->second) {
    if (draw_index >= device_data->draw_details_list.size()) continue;
    auto& draw = device_data->draw_details_list[draw_index];
    if (draw.submission_order == 0u) {
      draw.submission_order = order;
      draw.command_queue_handle = reinterpret_cast<uint64_t>(queue);
    }
  }
  device_data->draw_detail_indexes_by_cmd_list.erase(index_pair);
}

void OnPresent(
    reshade::api::command_queue* queue,
    reshade::api::swapchain* swapchain,
    const reshade::api::rect* source_rect,
    const reshade::api::rect* dest_rect,
    uint32_t dirty_rect_count,
    const reshade::api::rect* dirty_rects) {
  auto* device = swapchain->get_device();
  if (renodx::utils::device_proxy::IsProxyDevice(device)) return;

  DeviceData* data = renodx::utils::data::Get<DeviceData>(device);
  if (data == nullptr) return;
  const auto get_data = [&]() -> DeviceData* {
    return data;
  };

  EnsureDevkitMcpServerStarted();
  devkit_virtual_input::TickExpired();

  if (auto* device_data = get_data(); device_data != nullptr) {
    uint32_t device_index = 0u;
    {
      std::shared_lock list_lock(device_data_list_mutex);
      if (auto iterator = std::find(device_data_list.begin(), device_data_list.end(), device_data);
          iterator != device_data_list.end()) {
        device_index = static_cast<uint32_t>(std::distance(device_data_list.begin(), iterator));
      }
    }
    std::deque<std::shared_ptr<devkit_resource_analysis::PendingRequest>> pending_requests;
    {
      std::unique_lock device_lock(device_data->mutex);
      pending_requests.swap(device_data->pending_resource_analysis_requests);
    }
    devkit_resource_analysis::ProcessPendingRequests(
        pending_requests,
        device_index,
        device_data->device,
        queue,
        devkit_resource_analysis::ProcessingContext{
            .format_handle = [](uint64_t value) { return FormatHandle(value); },
            .format_format = [](reshade::api::format format) { return StreamToString(format); },
            .build_resource_view_summary = [](reshade::api::resource_view resource_view, reshade::api::device* device) { return BuildResourceViewSummary(GetResourceViewDetails(resource_view, device)); },
        });

    std::deque<std::shared_ptr<PendingLiveShaderRequest>> pending_live_shader_requests;
    {
      std::unique_lock device_lock(device_data->mutex);
      pending_live_shader_requests.swap(device_data->pending_live_shader_requests);
    }
    ProcessPendingLiveShaderRequests(
        pending_live_shader_requests,
        device_index,
        device_data);
  }


  if (setting_shader_defines_changed) {
    renodx::utils::shader::compiler::watcher::SetShaderDefines(setting_shader_defines);
    renodx::utils::shader::compiler::watcher::RequestCompile();
    setting_shader_defines_changed = false;
  }

  if (g_device_proxy_reenable_pending.load(std::memory_order_acquire)) {
    const auto proxy_control = renodx::utils::device_proxy::CopyProxyControlState();
    const auto* const proxy_data = renodx::utils::device_proxy::shared.data;
    const auto* const selected_host = (proxy_data == nullptr
        ? nullptr
        : proxy_data->selected_host_swapchain.load(std::memory_order_acquire));
    if (!proxy_control.remove_device_proxy && !proxy_control.use_device_proxy
        && (selected_host == nullptr || selected_host == swapchain)
        && g_device_proxy_reenable_pending.exchange(false, std::memory_order_acq_rel)) {
      if (PrepareDeviceProxyActivation(get_data()) && ApplyDeviceProxySettings()) {
        renodx::utils::device_proxy::SetProxyRemovePending(false);
        renodx::utils::device_proxy::SetProxyEnabled(true);
      } else {
        setting_device_proxy_mode = DeviceProxyMode::NONE;
        renodx::utils::device_proxy::UnregisterSwapchainHandler(&device_proxy_handler);
        reshade::log::message(
            reshade::log::level::error,
            "devkit::OnPresent(failed to re-enable device proxy after output mode change)");
      }
    }
  }

  if (setting_live_reload) {
    if (!renodx::utils::shader::compiler::watcher::IsEnabled()) {
      renodx::utils::shader::compiler::watcher::Start();
    }
    auto* device_data = get_data();
    if (device_data == nullptr) return;
    std::unique_lock lock(device_data->mutex);
    LoadDiskShaders(device, device_data, true);
  } else {
    if (renodx::utils::shader::compiler::watcher::IsEnabled()) {
      renodx::utils::shader::compiler::watcher::Stop();
    }
  }

  if (setting_auto_dump) {
    renodx::utils::shader::dump::DumpAllPending();
  }

  reshade::api::device* active_snapshot_device = snapshot_device;
  if (active_snapshot_device == nullptr) {
    if (snapshot_queued_device == device) {
      auto* device_data = get_data();
      std::unique_lock lock(device_data->mutex);
      device_data->draw_details_list.clear();
      ++device_data->snapshot_generation;
      device_data->draw_detail_indexes_by_cmd_list.clear();
      device_data->resource_usage_by_handle.clear();
      device_data->snapshot_rows.clear();
      device_data->snapshot_row_layout_key = 0u;
      ++device_data->snapshot_rows_generation;
      device_data->snapshot_rows_valid = false;
      snapshot_submission_counter.store(0u, std::memory_order_relaxed);
      snapshot_device = device;
      snapshot_queued_device = nullptr;
    }
  } else if (device == active_snapshot_device) {
    snapshot_device = nullptr;
    auto* device_data = get_data();
    std::unique_lock lock(device_data->mutex);
    // Equal submissions retain the order in which snapshot rows were recorded.
    std::ranges::stable_sort(device_data->draw_details_list, [](const DrawDetails& left, const DrawDetails& right) {
      if (left.submission_order == 0u) return false;
      if (right.submission_order == 0u) return true;
      return left.submission_order < right.submission_order;
    });

    device_data->draw_detail_indexes_by_cmd_list.clear();
    device_data->shader_draw_indexes.clear();
    device_data->resource_usage_by_handle.clear();
    for (auto i = 0; i < device_data->draw_details_list.size(); ++i) {
      const auto& draw_details = device_data->draw_details_list[i];
      const auto update_resource_usage = [&](reshade::api::resource resource, bool SnapshotResourceUsage::* usage_flag) {
        if (resource.handle == 0u) return;
        auto& usage = device_data->resource_usage_by_handle[resource.handle];
        usage.*usage_flag = true;
        if (usage.first_snapshot_index == -1) {
          usage.first_snapshot_index = i;
        }
      };
      for (const auto& pipeline_bind : draw_details.pipeline_binds) {
        for (const auto& shader_hash : pipeline_bind.shader_hashes) {
          device_data->shader_draw_indexes[shader_hash].insert(i);
        }
      }
      for (const auto& [slot_space, resource_view_details] : draw_details.srv_binds) {
        (void)slot_space;
        update_resource_usage(resource_view_details.resource, &SnapshotResourceUsage::seen_srv);
      }
      for (const auto& [slot_space, resource_view_details] : draw_details.uav_binds) {
        (void)slot_space;
        update_resource_usage(resource_view_details.resource, &SnapshotResourceUsage::seen_uav);
      }
      for (const auto& [slot, resource_view_details] : draw_details.render_targets) {
        (void)slot;
        update_resource_usage(resource_view_details.resource, &SnapshotResourceUsage::seen_rtv);
      }
      if (draw_details.depth_stencil.has_value()) {
        update_resource_usage(draw_details.depth_stencil->resource, &SnapshotResourceUsage::seen_dsv);
      }
      update_resource_usage(draw_details.copy_source, &SnapshotResourceUsage::seen_copy);
      update_resource_usage(draw_details.copy_destination, &SnapshotResourceUsage::seen_copy);
    }
    device_data->snapshot_rows.clear();
    device_data->snapshot_row_layout_key = 0u;
    device_data->snapshot_rows_valid = false;
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX DevKit";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX DevKit Module";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  if (fdw_reason == DLL_PROCESS_DETACH && lpv_reserved != nullptr) {
    // Windows has terminated IPC workers. Do not wait for them in the session destructor.
    devkit_mcp_session.release();
    return TRUE;
  }
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
      renodx::utils::dlss::debug::UseTaggedResources(fdw_reason);

      // while (IsDebuggerPresent() == 0) Sleep(100);

      if (!initialized) {
        renodx::utils::shader::use_replace_async = true;
        InitializeUserSettings();
        initialized = true;
      }

      renodx::utils::shader::use_shader_cache = true;
      renodx::utils::trace::Use(fdw_reason);
      renodx::utils::constants::Use(fdw_reason);
      renodx::utils::descriptor::Use(fdw_reason);
      renodx::utils::state::use_pipeline_tracking = true;
      renodx::utils::state::use_descriptor_tables = true;
      renodx::utils::state::use_render_target_tracking = true;
      renodx::utils::state::use_dynamic_state_tracking = true;
      renodx::utils::state::Use(fdw_reason);
      renodx::utils::pipeline_layout::Use(fdw_reason);
      renodx::utils::shader::Use(fdw_reason);
      renodx::utils::shader::dump::Use(fdw_reason);
      renodx::utils::swapchain::Use(fdw_reason);
      renodx::utils::device_upgrade::Use(fdw_reason);
      // DevKit can enable its shader/clone output policy after attachment.
      renodx::utils::resource::upgrade::use_resource_cloning = true;
      renodx::utils::device_proxy::Use(fdw_reason);
      renodx::utils::resource::replace::Use(fdw_reason);
      renodx::utils::device_proxy::RegisterBeforeDestroyCallback(devkit_resource_preview::OnBeforeProxyDestroy);
      reshade::register_event<reshade::addon_event::present>(devkit_resource_preview::OnSourcePresent);
      reshade::register_event<reshade::addon_event::reshade_present>(devkit_resource_preview::OnRuntimePresent);
      reshade::register_event<reshade::addon_event::destroy_effect_runtime>(devkit_resource_preview::OnDestroyRuntime);
      reshade::register_event<reshade::addon_event::destroy_resource>(devkit_resource_preview::OnDestroySourceResource);
      reshade::register_event<reshade::addon_event::destroy_device>(devkit_resource_preview::OnDestroySourceDevice);
      renodx::utils::resource::replace::SetEnabled(true);
      renodx::utils::resource::replace::SetProvider(LoadBootTextureReplacement);
      renodx::utils::resource::Use(fdw_reason);

      reshade::get_config_value(nullptr, "renodx-dev", "HookNVNGXAndStreamline", capture_streamline_tags);
      if (capture_streamline_tags) {
        namespace sl_hooks = renodx::utils::dlss::streamline;
        if (!sl_hooks::Use(fdw_reason, {.load_missing_modules = false, .wrap_outer_swapchains = false,
                                       .use_dlssg_feature_hooks = false, .query_resource_tag_info = false})) {
          reshade::log::message(reshade::log::level::warning, "DevKit: Streamline tag hooks not ready at attach.");
        }
        sl_hooks::RegisterOnResourceTagObservationCallback(OnStreamlineTags);
      }
      reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::register_event<reshade::addon_event::init_command_list>(OnInitCommandList);
      reshade::register_event<reshade::addon_event::destroy_command_list>(OnDestroyCommandList);
      reshade::register_event<reshade::addon_event::reset_command_list>(OnResetCommandList);
      reshade::register_event<reshade::addon_event::init_pipeline>(OnInitPipelineTrackAddons);
      reshade::register_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
      reshade::register_event<reshade::addon_event::bind_pipeline>(OnBindPipeline);
      reshade::register_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
      reshade::register_event<reshade::addon_event::copy_resource>(OnCopyResource);
      reshade::register_event<reshade::addon_event::clear_depth_stencil_view>(OnClearDepthStencilView);
      reshade::register_event<reshade::addon_event::begin_render_pass>(OnBeginRenderPassDepthHistory);
      reshade::register_event<reshade::addon_event::copy_texture_region>(OnCopyTextureRegion);
      reshade::register_event<reshade::addon_event::destroy_resource>(OnDestroyResource);

      reshade::register_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      reshade::register_event<reshade::addon_event::draw>(OnDraw);
      reshade::register_event<reshade::addon_event::draw_indexed>(OnDrawIndexed);
      reshade::register_event<reshade::addon_event::draw_or_dispatch_indirect>(OnDrawOrDispatchIndirect);
      reshade::register_event<reshade::addon_event::dispatch>(OnDispatch);
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      reshade::register_event<reshade::addon_event::execute_command_list>(OnExecuteCommandList);
      reshade::register_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::register_event<reshade::addon_event::finish_present>(OnFinishDeviceProxyPresent);
      reshade::register_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);

      reshade::register_overlay("RenoDX DevKit", OnRegisterOverlay);
      reshade::register_event<reshade::addon_event::destroy_effect_runtime>(OnDestroyDiagnosticPanel);

      break;
    case DLL_PROCESS_DETACH:
      if (capture_streamline_tags) {
        namespace sl_hooks = renodx::utils::dlss::streamline;
        sl_hooks::UnregisterOnResourceTagObservationCallback(OnStreamlineTags);
        if (!sl_hooks::Use(fdw_reason)) {
          reshade::log::message(reshade::log::level::error, "DevKit: Streamline tag hook detach failed.");
        }
      }
      reshade::unregister_event<reshade::addon_event::finish_present>(OnFinishDeviceProxyPresent);
      renodx::utils::device_proxy::UnregisterBeforeDestroyCallback(devkit_resource_preview::OnBeforeProxyDestroy);
      reshade::unregister_event<reshade::addon_event::present>(devkit_resource_preview::OnSourcePresent);
      reshade::unregister_event<reshade::addon_event::reshade_present>(devkit_resource_preview::OnRuntimePresent);
      reshade::unregister_event<reshade::addon_event::destroy_effect_runtime>(devkit_resource_preview::OnDestroyRuntime);
      reshade::unregister_event<reshade::addon_event::destroy_resource>(devkit_resource_preview::OnDestroySourceResource);
      reshade::unregister_event<reshade::addon_event::destroy_device>(devkit_resource_preview::OnDestroySourceDevice);
      renodx::utils::device_proxy::UnregisterSwapchainHandler(&device_proxy_handler);
      devkit_mcp_server_session::Stop(*devkit_mcp_session);
      devkit_virtual_input::Shutdown();

      renodx::utils::trace::Use(fdw_reason);
      renodx::utils::constants::Use(fdw_reason);
      renodx::utils::descriptor::Use(fdw_reason);
      renodx::utils::state::Use(fdw_reason);
      renodx::utils::pipeline_layout::Use(fdw_reason);
      renodx::utils::shader::Use(fdw_reason);
      renodx::utils::shader::dump::Use(fdw_reason);
      renodx::utils::swapchain::Use(fdw_reason);
      renodx::utils::device_upgrade::Use(fdw_reason);
      renodx::utils::device_proxy::Use(fdw_reason);
      renodx::utils::resource::upgrade::Use(fdw_reason);
      renodx::utils::resource::replace::Use(fdw_reason);
      renodx::utils::resource::replace::SetProvider({});
      renodx::utils::resource::Use(fdw_reason);

      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      reshade::unregister_event<reshade::addon_event::init_command_list>(OnInitCommandList);
      reshade::unregister_event<reshade::addon_event::destroy_command_list>(OnDestroyCommandList);
      reshade::unregister_event<reshade::addon_event::reset_command_list>(OnResetCommandList);
      reshade::unregister_event<reshade::addon_event::init_pipeline>(OnInitPipeline);
      reshade::unregister_event<reshade::addon_event::bind_pipeline>(OnBindPipeline);
      reshade::unregister_event<reshade::addon_event::destroy_pipeline>(OnDestroyPipeline);
      reshade::unregister_event<reshade::addon_event::copy_resource>(OnCopyResource);
      reshade::unregister_event<reshade::addon_event::clear_depth_stencil_view>(OnClearDepthStencilView);
      reshade::unregister_event<reshade::addon_event::begin_render_pass>(OnBeginRenderPassDepthHistory);
      reshade::unregister_event<reshade::addon_event::copy_texture_region>(OnCopyTextureRegion);
      reshade::unregister_event<reshade::addon_event::destroy_resource>(OnDestroyResource);
      reshade::unregister_event<reshade::addon_event::create_swapchain>(OnCreateSwapchain);
      reshade::unregister_event<reshade::addon_event::dispatch>(OnDispatch);
      reshade::unregister_event<reshade::addon_event::execute_command_list>(OnExecuteCommandList);
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_event<reshade::addon_event::destroy_swapchain>(OnDestroySwapchain);
      reshade::unregister_event<reshade::addon_event::push_descriptors>(OnPushDescriptors);
      reshade::unregister_event<reshade::addon_event::draw>(OnDraw);
      reshade::unregister_event<reshade::addon_event::draw_indexed>(OnDrawIndexed);
      reshade::unregister_event<reshade::addon_event::draw_or_dispatch_indirect>(OnDrawOrDispatchIndirect);
      reshade::unregister_overlay("RenoDX DevKit", OnRegisterOverlay);
      reshade::unregister_event<reshade::addon_event::destroy_effect_runtime>(OnDestroyDiagnosticPanel);

      break;
  }

  // renodx::utils::resource::Use(fdw_reason);

  // ResourceWatcher::Use(fdwReason);

  if (fdw_reason == DLL_PROCESS_DETACH) {
    renodx::utils::dlss::debug::UseTaggedResources(fdw_reason);
    reshade::unregister_addon(h_module);
  }

  return TRUE;
}

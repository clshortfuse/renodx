/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "../../../utils/mcp/types.hpp"
#include "./draw_summary.hpp"

namespace renodx::addons::devkit::mcp::snapshot_graph {

struct Options {
  bool include_unused_bindings = false;
  bool include_read_only_resources = false;
};

struct Result {
  std::string mermaid;
  std::size_t draw_nodes = 0u;
  std::size_t shader_nodes = 0u;
  std::size_t resource_nodes = 0u;
  std::size_t edges = 0u;
  std::size_t command_list_nodes = 0u;
};

// NOLINTNEXTLINE(readability-identifier-naming)
inline void to_json(renodx::utils::mcp::json& j, const Result& value) {
  j = {
      {"format", "mermaid"},
      {"mermaid", value.mermaid},
      {"commandListNodes", value.command_list_nodes},
      {"drawNodes", value.draw_nodes},
      {"shaderNodes", value.shader_nodes},
      {"resourceNodes", value.resource_nodes},
      {"edges", value.edges},
  };
}

enum class EdgeKind : std::uint8_t {
  SHADER,
  SRV,
  UAV,
  RTV,
  COPY,
  DSV,
  RECORDING,
  COUNT,
};

[[nodiscard]] inline Result Build(
    const std::vector<draw_summary::DrawSummary>& draws,
    Options options = {}) {
  const auto escape_label = [](std::string_view value) {
    std::string escaped;
    escaped.reserve(value.size());
    for (const char character : value) {
      switch (character) {
        case '&':  escaped += "&amp;"; break;
        case '<':  escaped += "&lt;"; break;
        case '>':  escaped += "&gt;"; break;
        case '"':  escaped += "&quot;"; break;
        case '\r': break;
        case '\n': escaped += "<br/>"; break;
        default:   escaped.push_back(character); break;
      }
    }
    return escaped;
  };

  const auto node_id_for = [](std::string_view prefix, std::string_view identity) {
    std::string result(prefix);
    result.push_back('_');
    for (const char character : identity) {
      const auto unsigned_character = static_cast<unsigned char>(character);
      if ((unsigned_character >= 'a' && unsigned_character <= 'z')
          || (unsigned_character >= 'A' && unsigned_character <= 'Z')
          || (unsigned_character >= '0' && unsigned_character <= '9')) {
        result.push_back(character);
      } else {
        result.push_back('_');
      }
    }
    return result;
  };

  const auto resource_identity = [](
                                     const resource_view_summary::ResourceViewSummary& resource_view) {
    return resource_view.resource_handle.value_or(resource_view.resource_view_handle);
  };

  std::ostringstream nodes;
  std::ostringstream edges;
  std::set<std::string> shader_node_ids;
  std::set<std::string> recording_node_ids;
  std::set<std::string> resource_node_ids;
  std::set<std::string> emitted_edges;
  std::array<std::vector<std::size_t>, static_cast<std::size_t>(EdgeKind::COUNT)> edge_indexes_by_kind;
  Result result;
  std::set<std::string> written_resource_identities;
  for (const auto& draw : draws) {
    if (draw.uav_bindings.has_value()) {
      for (const auto& binding : draw.uav_bindings.value()) {
        if (options.include_unused_bindings || !draw.shader_resource_binds.has_value() || binding.used_by_active_shader) {
          written_resource_identities.insert(resource_identity(binding.resource_view));
        }
      }
    }
    if (draw.render_targets.has_value()) {
      for (const auto& render_target : draw.render_targets.value()) {
        written_resource_identities.insert(resource_identity(render_target.resource_view));
      }
    }
    if (draw.copy_destination_handle.has_value()) {
      written_resource_identities.insert(draw.copy_destination_handle.value());
    }
    if (draw.depth_stencil.has_value()
        && ((!draw.depth_clear.is_null())
            || (draw.depth_state.has_value() && draw.depth_state->depth_enable == true
                && draw.depth_state->depth_write_enable == true))) {
      written_resource_identities.insert(resource_identity(*draw.depth_stencil));
    }
  }

  const auto append_edge = [&](const std::string& edge, EdgeKind kind) {
    if (!emitted_edges.insert(edge).second) return;
    edges << "    " << edge << '\n';
    edge_indexes_by_kind[static_cast<std::size_t>(kind)].push_back(result.edges);
    ++result.edges;
  };

  const auto append_resource = [&](const resource_view_summary::ResourceViewSummary& resource_view) {
    const auto identity = resource_identity(resource_view);
    const auto node_id = node_id_for("resource", identity);
    if (resource_node_ids.insert(node_id).second) {
      std::string label;
      if (resource_view.resource_reflection.has_value() && !resource_view.resource_reflection->empty()) {
        label = *resource_view.resource_reflection;
        label += "\n";
      }
      label += identity;
      if (resource_view.resource.width.has_value() && resource_view.resource.height.has_value()) {
        label += std::format(
            "\n{}x{}",
            resource_view.resource.width.value(),
            resource_view.resource.height.value());
      }
      if (resource_view.resource.format.has_value()) {
        label += " ";
        label += *resource_view.resource.format;
      }
      nodes << "    " << node_id << "[(\"" << escape_label(label) << "\")]\n";
    }
    return node_id;
  };

  for (const auto& draw : draws) {
    const auto draw_node_id = std::format("draw_{}", draw.index);
    nodes << "    " << draw_node_id << "[\"#" << draw.index << " "
          << escape_label(draw.method) << "\"]\n";
    ++result.draw_nodes;

    if (draw.command_list_handle && draw.command_list_recording_id != 0u) {
      const auto& handle = *draw.command_list_handle;
      const auto recording = draw.command_list_recording_id;
      const auto node_id = std::format("recording_{}_{}", handle, recording);
      if (recording_node_ids.insert(node_id).second) {
        nodes << std::format("    {}[\"Command list {}<br/>Recording {}\"]\n", node_id, handle, recording);
      }
      append_edge(std::format("{} --> {}", node_id, draw_node_id), EdgeKind::RECORDING);
    }

    if (draw.pipelines.has_value()) {
      for (const auto& pipeline : draw.pipelines.value()) {
        for (const auto& shader_hash : pipeline.shader_hashes) {
          const auto shader_node_id = node_id_for("shader", shader_hash);
          if (shader_node_ids.insert(shader_node_id).second) {
            nodes << "    " << shader_node_id << "{{\""
                  << escape_label(shader_hash) << "<br/>"
                  << escape_label(
                         pipeline.shader_hashes.size() > 1u
                             ? std::string_view("graphics_pipeline")
                             : std::string_view(pipeline.stage))
                  << "\"}}\n";
          }
          append_edge(std::format(
                          "{} -.-> {}",
                          shader_node_id,
                          draw_node_id),
                      EdgeKind::SHADER);
        }
      }
    }

    if (draw.srv_bindings.has_value()) {
      for (const auto& binding : draw.srv_bindings.value()) {
        if (!options.include_unused_bindings
            && draw.shader_resource_binds.has_value()
            && !binding.used_by_active_shader) {
          continue;
        }
        if (!options.include_read_only_resources
            && !written_resource_identities.contains(resource_identity(binding.resource_view))) {
          continue;
        }
        append_edge(std::format(
                        "{} --> {}",
                        append_resource(binding.resource_view),
                        draw_node_id),
                    EdgeKind::SRV);
      }
    }

    if (draw.uav_bindings.has_value()) {
      for (const auto& binding : draw.uav_bindings.value()) {
        if (!options.include_unused_bindings
            && draw.shader_resource_binds.has_value()
            && !binding.used_by_active_shader) {
          continue;
        }
        append_edge(std::format(
                        "{} <--> {}",
                        append_resource(binding.resource_view),
                        draw_node_id),
                    EdgeKind::UAV);
      }
    }

    if (draw.render_targets.has_value()) {
      for (const auto& render_target : draw.render_targets.value()) {
        append_edge(std::format(
                        "{} --> {}",
                        draw_node_id,
                        append_resource(render_target.resource_view)),
                    EdgeKind::RTV);
      }
    }

    if (draw.depth_stencil.has_value()) {
      const auto resource_node_id = append_resource(*draw.depth_stencil);
      if (!draw.depth_clear.is_null()) {
        append_edge(std::format("{} --> {}", draw_node_id, resource_node_id), EdgeKind::DSV);
      } else {
        std::string_view relation = "---";
        if (draw.depth_state.has_value() && draw.depth_state->depth_enable == true) {
          if (draw.depth_state->depth_write_enable == true) {
            relation = "<-->";
          } else if (draw.depth_state->depth_write_enable == false) {
            relation = "-->";
          }
        }
        append_edge(std::format("{} {} {}", resource_node_id, relation, draw_node_id), EdgeKind::DSV);
      }
    }

    if (draw.copy_source_handle.has_value()) {
      const auto resource_node_id = node_id_for("resource", draw.copy_source_handle.value());
      if (resource_node_ids.insert(resource_node_id).second) {
        nodes << "    " << resource_node_id << "[(\""
              << escape_label(draw.copy_source_handle.value()) << "\")]\n";
      }
      append_edge(std::format("{} --> {}", resource_node_id, draw_node_id), EdgeKind::COPY);
    }
    if (draw.copy_destination_handle.has_value()) {
      const auto resource_node_id = node_id_for("resource", draw.copy_destination_handle.value());
      if (resource_node_ids.insert(resource_node_id).second) {
        nodes << "    " << resource_node_id << "[(\""
              << escape_label(draw.copy_destination_handle.value()) << "\")]\n";
      }
      append_edge(std::format("{} --> {}", draw_node_id, resource_node_id), EdgeKind::COPY);
    }
  }

  result.shader_nodes = shader_node_ids.size();
  result.command_list_nodes = recording_node_ids.size();
  result.resource_nodes = resource_node_ids.size();
  result.mermaid = "flowchart LR\n" + nodes.str() + edges.str();
  constexpr std::array<std::string_view, static_cast<std::size_t>(EdgeKind::COUNT)> edge_styles = {
      "stroke:#c8a2ff,stroke-width:1.5px",
      "stroke:#60a5fa,stroke-width:2px",
      "stroke:#c084fc,stroke-width:2px",
      "stroke:#fb923c,stroke-width:2px",
      "stroke:#4ade80,stroke-width:2px",
      "stroke:#2dd4bf,stroke-width:2px",
      "stroke:#94a3b8,stroke-width:1px",
  };
  for (std::size_t kind = 0u; kind < edge_indexes_by_kind.size(); ++kind) {
    if (edge_indexes_by_kind[kind].empty()) continue;
    result.mermaid += "    linkStyle ";
    for (std::size_t index = 0u; index < edge_indexes_by_kind[kind].size(); ++index) {
      if (index != 0u) {
        result.mermaid.push_back(',');
      }
      result.mermaid += std::to_string(edge_indexes_by_kind[kind][index]);
    }
    result.mermaid += " " + std::string(edge_styles[kind]) + "\n";
  }
  result.mermaid +=
      "    classDef shader fill:#4c3a69,stroke:#c8a2ff,color:#ffffff\n"
      "    classDef draw fill:#1f4e5f,stroke:#75d5e8,color:#ffffff\n"
      "    classDef resource fill:#563c2d,stroke:#ffbd7a,color:#ffffff\n";
  const auto append_class = [&](const std::set<std::string>& ids, std::string_view name) {
    if (ids.empty()) return;
    result.mermaid += "    class ";
    for (const auto& id : ids) {
      if (id != *ids.begin()) {
        result.mermaid.push_back(',');
      }
      result.mermaid += id;
    }
    result.mermaid += std::format(" {}\n", name);
  };
  append_class(shader_node_ids, "shader");
  if (!draws.empty()) {
    result.mermaid += "    class ";
    for (std::size_t index = 0u; index < draws.size(); ++index) {
      if (index != 0u) {
        result.mermaid.push_back(',');
      }
      result.mermaid += std::format("draw_{}", draws[index].index);
    }
    result.mermaid += " draw\n";
  }
  append_class(resource_node_ids, "resource");
  return result;
}

}  // namespace renodx::addons::devkit::mcp::snapshot_graph

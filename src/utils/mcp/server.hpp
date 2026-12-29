/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../ipc/ipc.hpp"
#include "../json_rpc.hpp"
#include "../platform.hpp"
#include "./protocol.hpp"
#include "./types.hpp"

namespace renodx::utils::mcp {

struct ServerConfig {
  std::wstring pipe_name = L"renodx-mcp";
  std::string server_name = "renodx-mcp";
  std::string server_title = "RenoDX MCP";
  std::string server_version = "0.1.0";
  std::string instructions;
  std::uint32_t transport_max_instances = 4u;
  std::optional<std::wstring> transport_security_descriptor_sddl = std::wstring(utils::ipc::DEFAULT_LOCAL_PIPE_RW_SECURITY_DESCRIPTOR_SDDL);
  std::function<void(std::string_view)> transport_log_handler;
};

class Server {
 public:
  explicit Server(const ServerConfig& server_config = {})
      : config(server_config) {}
  Server(const Server&) = delete;
  Server& operator=(const Server&) = delete;
  using ConnectionClosedHandler = std::function<void(std::uint64_t connection_id)>;
  using RequestCancelledHandler = std::function<void(std::uint64_t connection_id, const json& request_id)>;

  bool Start() {
    if (config.pipe_name.empty()) return false;

    Stop();
    {
      std::scoped_lock lock(session_state_mutex);
      session_states.clear();
    }

    return transport_server.Start(utils::ipc::ServerConfig{
                                      .pipe_name = config.pipe_name,
                                      .max_instances = config.transport_max_instances,
                                      .security_descriptor_sddl = config.transport_security_descriptor_sddl,
                                      .log_handler = config.transport_log_handler,
                                  },
                                  [this](const utils::ipc::Message& message, utils::ipc::Server& transport) {
                                    HandleTransportMessage(message, transport);
                                  },
                                  [this](std::uint64_t connection_id, utils::ipc::Server&) {
                                    ClearSessionState(connection_id);

                                    ConnectionClosedHandler handler;
                                    {
                                      const std::shared_lock lock(connection_closed_handler_mutex);
                                      handler = connection_closed_handler;
                                    }
                                    if (handler) handler(connection_id);
                                  });
  }

  void Stop() {
    {
      std::scoped_lock lock(session_state_mutex);
      session_states.clear();
    }
    transport_server.Stop();
    const std::unique_lock lock(deferred_workers_mutex);
    deferred_workers.clear();
  }

  [[nodiscard]] bool IsRunning() const {
    return transport_server.IsRunning();
  }

  [[nodiscard]] bool IsConnected() const {
    return transport_server.IsConnected();
  }

  [[nodiscard]] std::wstring GetPipeName() const {
    return transport_server.GetPipeName();
  }

  [[nodiscard]] const ServerConfig& GetConfig() const {
    return config;
  }

  [[nodiscard]] static std::uint64_t GetCurrentConnectionId() {
    return current_connection_id;
  }

  [[nodiscard]] static std::optional<json> GetCurrentRequestId() {
    return current_request_id;
  }

  [[nodiscard]] static bool IsCurrentRequestCancelled() {
    return current_request_cancelled != nullptr
           && current_request_cancelled->load(std::memory_order_acquire);
  }

  void SetConnectionClosedHandler(ConnectionClosedHandler handler) {
    const std::unique_lock lock(connection_closed_handler_mutex);
    connection_closed_handler = std::move(handler);
  }

  void SetRequestCancelledHandler(RequestCancelledHandler handler) {
    const std::unique_lock lock(request_cancelled_handler_mutex);
    request_cancelled_handler = std::move(handler);
  }

  [[nodiscard]] size_t GetToolCount() const {
    std::scoped_lock lock(tools_mutex);
    return tools.size();
  }

  bool RegisterTool(const Tool& tool) {
    if (tool.name.empty() || !tool.handler) return false;

    std::scoped_lock lock(tools_mutex);
    tools[tool.name] = tool;
    return true;
  }

  void ClearTools() {
    std::scoped_lock lock(tools_mutex);
    tools.clear();
  }

 private:
  struct SessionState {
    bool initialized = false;
  };

  struct ToolRecord {
    std::string name;
    std::string title;
    std::string description;
    InputSchema input_schema;
    ToolAnnotations annotations;
    bool deferred_response = false;
    std::function<ToolResult(const json& arguments)> handler;
  };

  struct DeferredRequestState {
    std::atomic_bool cancelled = false;
  };

  static json ParsePayload(std::span<const std::uint8_t> payload) {
    const auto payload_string = utils::ipc::PayloadToString(payload);
    if (payload_string.empty()) return {};
    return json::parse(payload_string, nullptr, false);
  }

  static utils::ipc::Payload EncodePayload(const json& value) {
    return utils::ipc::ToPayload(value.dump());
  }

  [[nodiscard]] std::vector<ToolRecord> CopyTools() const {
    std::vector<ToolRecord> records;
    {
      std::scoped_lock lock(tools_mutex);
      records.reserve(tools.size());
      for (const auto& [name, tool] : tools) {
        records.push_back(ToolRecord{
            .name = name,
            .title = tool.title,
            .description = tool.description,
            .input_schema = tool.input_schema,
            .annotations = tool.annotations,
            .deferred_response = tool.deferred_response,
            .handler = tool.handler,
        });
      }
    }

    std::ranges::sort(records, [](const ToolRecord& lhs, const ToolRecord& rhs) {
      return lhs.name < rhs.name;
    });
    return records;
  }

  [[nodiscard]] std::optional<ToolRecord> FindTool(std::string_view name) const {
    std::scoped_lock lock(tools_mutex);
    if (auto iterator = tools.find(std::string(name)); iterator != tools.end()) {
      return ToolRecord{
          .name = iterator->first,
          .title = iterator->second.title,
          .description = iterator->second.description,
          .input_schema = iterator->second.input_schema,
          .annotations = iterator->second.annotations,
          .deferred_response = iterator->second.deferred_response,
          .handler = iterator->second.handler,
      };
    }
    return std::nullopt;
  }

  void SetSessionInitialized(std::uint64_t connection_id, bool initialized) {
    if (connection_id == 0u) return;

    std::scoped_lock lock(session_state_mutex);
    session_states[connection_id].initialized = initialized;
  }

  void ClearSessionState(std::uint64_t connection_id) {
    if (connection_id == 0u) return;

    std::scoped_lock lock(session_state_mutex);
    session_states.erase(connection_id);
  }

  [[nodiscard]] bool IsSessionInitialized(std::uint64_t connection_id) const {
    if (connection_id == 0u) return false;

    std::scoped_lock lock(session_state_mutex);
    if (auto iterator = session_states.find(connection_id); iterator != session_states.end()) {
      return iterator->second.initialized;
    }
    return false;
  }

  json HandleInitialize(const json& id, const json& params, std::uint64_t connection_id) {
    if (const auto error_response = ValidateInitializeRequest(id, params); error_response.has_value()) {
      return error_response.value();
    }

    SetSessionInitialized(connection_id, true);
    return renodx::utils::json_rpc::SuccessResponseMessage{
        .id = id,
        .result = InitializeResult{
            .protocol_version = NegotiateProtocolVersionFromInitializeParams(params),
            .server_info = {
                .name = config.server_name,
                .title = config.server_title,
                .version = config.server_version,
            },
            .instructions = config.instructions,
        },
    };
  }

  json HandleToolsList(const json& id) const {
    json tool_list = json::array();
    for (const auto& tool : CopyTools()) {
      tool_list.push_back(ToolDescriptor{
          .name = tool.name,
          .metadata = {
              .title = tool.title,
              .description = tool.description,
              .input_schema = tool.input_schema,
              .annotations = tool.annotations,
          },
      });
    }

    return renodx::utils::json_rpc::SuccessResponseMessage{
        .id = id,
        .result = json{
            {"tools", tool_list},
        },
    };
  }

  json HandleToolsCall(const json& id, const json& params) const {
    if (!params.is_object()) {
      return renodx::utils::json_rpc::ErrorResponseMessage{
          .id = id,
          .error = renodx::utils::json_rpc::ErrorObject{
              .code = renodx::utils::json_rpc::INVALID_PARAMS,
              .message = "tools/call params must be an object",
          },
      };
    }
    if (!params.contains("name") || !params["name"].is_string()) {
      return renodx::utils::json_rpc::ErrorResponseMessage{
          .id = id,
          .error = renodx::utils::json_rpc::ErrorObject{
              .code = renodx::utils::json_rpc::INVALID_PARAMS,
              .message = "tools/call requires a string tool name",
          },
      };
    }

    auto tool_name = params["name"].get<std::string>();
    auto tool = FindTool(tool_name);
    if (!tool.has_value()) {
      return renodx::utils::json_rpc::ErrorResponseMessage{
          .id = id,
          .error = renodx::utils::json_rpc::ErrorObject{
              .code = renodx::utils::json_rpc::INVALID_PARAMS,
              .message = "Unknown tool",
              .data = json{
                  {"tool", tool_name},
              },
          },
      };
    }

    json arguments = json::object();
    if (params.contains("arguments")) {
      arguments = params["arguments"];
      if (!arguments.is_object()) {
        return renodx::utils::json_rpc::ErrorResponseMessage{
            .id = id,
            .error = renodx::utils::json_rpc::ErrorObject{
                .code = renodx::utils::json_rpc::INVALID_PARAMS,
                .message = "tools/call arguments must be an object",
                .data = json{
                    {"tool", tool_name},
                },
            },
        };
      }
    }

    try {
      auto tool_result = tool->handler(arguments);
      return renodx::utils::json_rpc::SuccessResponseMessage{
          .id = id,
          .result = ToolCallResponse{
              .text = tool_result.text,
              .structured_content = tool_result.structured_content,
              .is_error = tool_result.is_error,
          },
      };
    } catch (const std::exception& exception) {
      return renodx::utils::json_rpc::SuccessResponseMessage{
          .id = id,
          .result = ToolCallResponse{
              .text = exception.what(),
              .structured_content = json{
                  {"tool", tool_name},
                  {"error", exception.what()},
              },
              .is_error = true,
          },
      };
    } catch (...) {
      return renodx::utils::json_rpc::SuccessResponseMessage{
          .id = id,
          .result = ToolCallResponse{
              .text = "Tool call threw an unknown exception.",
              .structured_content = json{
                  {"tool", tool_name},
                  {"error", "Tool call threw an unknown exception."},
              },
              .is_error = true,
          },
      };
    }
  }

  std::optional<json> HandleRequestObject(const json& request, bool expect_response, std::uint64_t connection_id) {
    const auto parsed_request = renodx::utils::json_rpc::ParseRequestObject(
        request,
        "MCP messages must be JSON objects",
        "MCP requests must include a string method");
    if (!parsed_request.request.has_value()) {
      return expect_response && parsed_request.error_response.has_value()
                 ? std::optional(parsed_request.error_response.value())
                 : std::nullopt;
    }

    const auto& parsed = parsed_request.request.value();
    const auto& method = parsed.method;
    const auto& params = parsed.params;

    if (method == NOTIFICATION_INITIALIZED) {
      return std::nullopt;
    }

    if (method == NOTIFICATION_CANCELLED) {
      if (IsSessionInitialized(connection_id) && params.is_object() && params.contains("requestId")) {
        const auto& request_id = params["requestId"];
        if (request_id.is_string() || request_id.is_number_integer() || request_id.is_number_unsigned()) {
          std::shared_ptr<DeferredRequestState> state;
          {
            const std::shared_lock lock(deferred_requests_mutex);
            if (const auto connection_iterator = deferred_requests.find(connection_id);
                connection_iterator != deferred_requests.end()) {
              if (const auto request_iterator = connection_iterator->second.find(request_id.dump());
                  request_iterator != connection_iterator->second.end()) {
                state = request_iterator->second;
              }
            }
          }
          if (state != nullptr) {
            state->cancelled.store(true, std::memory_order_release);

            RequestCancelledHandler handler;
            {
              const std::shared_lock lock(request_cancelled_handler_mutex);
              handler = request_cancelled_handler;
            }
            if (handler) handler(connection_id, request_id);
          }
        }
      }
      return std::nullopt;
    }

    const bool should_respond = expect_response && parsed.ExpectsResponse();
    if (!should_respond) {
      return std::nullopt;
    }

    const auto& id = parsed.id.value();

    if (method == METHOD_INITIALIZE) {
      return HandleInitialize(id, params, connection_id);
    }

    if (method == METHOD_PING) {
      return renodx::utils::json_rpc::SuccessResponseMessage{
          .id = id,
          .result = json::object(),
      };
    }

    if (!IsSessionInitialized(connection_id)) {
      return renodx::utils::json_rpc::ErrorResponseMessage{
          .id = id,
          .error = renodx::utils::json_rpc::ErrorObject{
              .code = SESSION_NOT_INITIALIZED,
              .message = "MCP session is not initialized",
          },
      };
    }

    if (method == METHOD_TOOLS_LIST) {
      return HandleToolsList(id);
    }

    if (method == METHOD_TOOLS_CALL) {
      const auto previous_connection_id = current_connection_id;
      const auto previous_request_id = current_request_id;
      current_connection_id = connection_id;
      current_request_id = id;
      auto response = HandleToolsCall(id, params);
      current_connection_id = previous_connection_id;
      current_request_id = previous_request_id;
      return response;
    }

    return renodx::utils::json_rpc::ErrorResponseMessage{
        .id = id,
        .error = renodx::utils::json_rpc::ErrorObject{
            .code = renodx::utils::json_rpc::METHOD_NOT_FOUND,
            .message = "Method not found",
            .data = json{
                {"method", method},
            },
        },
    };
  }

  void HandleTransportMessage(const utils::ipc::Message& message, utils::ipc::Server& transport) {
    if (message.kind == utils::ipc::MessageKind::RESPONSE) return;

    const bool expect_response = message.kind == utils::ipc::MessageKind::REQUEST;
    if (message.name != TRANSPORT_MESSAGE_NAME) {
      if (expect_response) {
        const auto error = renodx::utils::json_rpc::ErrorResponseMessage{
            .id = nullptr,
            .error = renodx::utils::json_rpc::ErrorObject{
                .code = renodx::utils::json_rpc::INVALID_REQUEST,
                .message = "Unsupported transport message",
                .data = json{
                    {"name", message.name},
                },
            },
        };
        transport.SendResponse(message, EncodePayload(error), message.name);
      }
      return;
    }

    auto request = ParsePayload(message.payload);
    if (request.is_discarded()) {
      if (expect_response) {
        transport.SendResponse(
            message,
            EncodePayload(renodx::utils::json_rpc::ErrorResponseMessage{
                .id = nullptr,
                .error = renodx::utils::json_rpc::ErrorObject{
                    .code = renodx::utils::json_rpc::PARSE_ERROR,
                    .message = "Failed to parse MCP JSON payload",
                },
            }),
            message.name);
      }
      return;
    }

    if (expect_response
        && request.is_object()
        && request.value("method", std::string{}) == METHOD_TOOLS_CALL
        && request.contains("params")
        && request["params"].is_object()
        && request["params"].contains("name")
        && request["params"]["name"].is_string()) {
      const auto tool = FindTool(request["params"]["name"].get<std::string>());
      if (tool.has_value() && tool->deferred_response) {
        const auto request_id = request["id"];
        const auto request_key = request_id.dump();
        auto state = std::make_shared<DeferredRequestState>();
        {
          const std::unique_lock lock(deferred_requests_mutex);
          deferred_requests[message.connection_id][request_key] = state;
        }
        const std::unique_lock lock(deferred_workers_mutex);
        deferred_workers.emplace_back([this, message, request = std::move(request), request_key, state]() {
          const auto* previous_request_cancelled = current_request_cancelled;
          current_request_cancelled = &state->cancelled;
          auto response = HandleRequestObject(request, true, message.connection_id);
          current_request_cancelled = previous_request_cancelled;

          bool cancelled = state->cancelled.load(std::memory_order_acquire);
          {
            const std::unique_lock request_lock(deferred_requests_mutex);
            if (auto connection_iterator = deferred_requests.find(message.connection_id);
                connection_iterator != deferred_requests.end()) {
              connection_iterator->second.erase(request_key);
              if (connection_iterator->second.empty()) {
                deferred_requests.erase(connection_iterator);
              }
            }
          }
          if (!cancelled && response.has_value()) {
            transport_server.SendResponse(message, EncodePayload(response.value()), message.name);
          }
        });
        return;
      }
    }

    auto response = HandleRequestObject(request, expect_response, message.connection_id);
    if (expect_response && response.has_value()) {
      transport.SendResponse(message, EncodePayload(response.value()), message.name);
    }
  }

  ServerConfig config;
  inline static thread_local std::uint64_t current_connection_id = 0u;
  inline static thread_local std::optional<json> current_request_id = std::nullopt;
  inline static thread_local const std::atomic_bool* current_request_cancelled = nullptr;
  utils::ipc::Server transport_server;
  mutable platform::Mutex tools_mutex;
  mutable platform::Mutex session_state_mutex;
  mutable platform::SharedMutex connection_closed_handler_mutex;
  mutable platform::SharedMutex request_cancelled_handler_mutex;
  mutable platform::SharedMutex deferred_requests_mutex;
  mutable platform::SharedMutex deferred_workers_mutex;
  std::unordered_map<std::string, Tool> tools;
  std::unordered_map<std::uint64_t, SessionState> session_states;
  std::unordered_map<std::uint64_t, std::unordered_map<std::string, std::shared_ptr<DeferredRequestState>>> deferred_requests;
  ConnectionClosedHandler connection_closed_handler;
  RequestCancelledHandler request_cancelled_handler;
  std::vector<std::jthread> deferred_workers;
};

}  // namespace renodx::utils::mcp

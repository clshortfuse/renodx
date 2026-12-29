/*
 * Copyright (C) 2026 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../platform.hpp"

namespace renodx::utils::ipc {

using Payload = std::vector<uint8_t>;
inline constexpr std::uint32_t DEFAULT_PIPE_BUFFER_SIZE = 64u * 1024u;
inline constexpr std::uint32_t DEFAULT_MAX_MESSAGE_SIZE = 4u * 1024u * 1024u;
inline constexpr std::uint32_t MAX_IO_OPERATION_SIZE = 16u * 1024u;
// DACL:
// - SYSTEM: full access
// - Built-in Administrators: full access
// - Everyone: generic read/write
// Remote clients are still rejected by the pipe creation flags.
inline constexpr std::wstring_view DEFAULT_LOCAL_PIPE_RW_SECURITY_DESCRIPTOR_SDDL =
    L"D:(A;;GA;;;SY)(A;;GA;;;BA)(A;;GRGW;;;WD)";

enum class MessageKind : std::uint8_t {
  REQUEST = 0,
  RESPONSE = 1,
  EVENT = 2,
};

struct Message {
  MessageKind kind = MessageKind::REQUEST;
  std::uint64_t id = 0;
  std::string name;
  Payload payload;
  std::uint64_t connection_id = 0u;
};

inline Payload ToPayload(std::span<const std::uint8_t> bytes) {
  return {bytes.begin(), bytes.end()};
}

inline Payload ToPayload(std::string_view text) {
  return {reinterpret_cast<const std::uint8_t*>(text.data()), reinterpret_cast<const std::uint8_t*>(text.data() + text.size())};
}

inline std::string PayloadToString(std::span<const std::uint8_t> bytes) {
  return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

inline Message MakeMessage(
    MessageKind kind,
    std::uint64_t id,
    std::string_view name,
    std::span<const std::uint8_t> payload = {}) {
  return Message{
      .kind = kind,
      .id = id,
      .name = std::string(name),
      .payload = ToPayload(payload),
  };
}

inline Message MakeRequest(std::uint64_t id, std::string_view name, std::span<const std::uint8_t> payload = {}) {
  return MakeMessage(MessageKind::REQUEST, id, name, payload);
}

inline Message MakeResponse(std::uint64_t id, std::string_view name, std::span<const std::uint8_t> payload = {}) {
  return MakeMessage(MessageKind::RESPONSE, id, name, payload);
}

inline Message MakeEvent(std::string_view name, std::span<const std::uint8_t> payload = {}) {
  return MakeMessage(MessageKind::EVENT, 0, name, payload);
}

struct ServerConfig {
  std::wstring pipe_name;
  std::uint32_t input_buffer_size = DEFAULT_PIPE_BUFFER_SIZE;
  std::uint32_t output_buffer_size = DEFAULT_PIPE_BUFFER_SIZE;
  std::uint32_t max_message_size = DEFAULT_MAX_MESSAGE_SIZE;
  std::uint32_t max_instances = 1u;
  std::optional<std::wstring> security_descriptor_sddl = std::wstring(DEFAULT_LOCAL_PIPE_RW_SECURITY_DESCRIPTOR_SDDL);
  // Called on the transport thread; keep the callback thread-safe.
  std::function<void(std::string_view)> log_handler;
};

class Server;
using MessageHandler = std::function<void(const Message&, Server&)>;
using ConnectionClosedHandler = std::function<void(std::uint64_t, Server&)>;

namespace internal {

template <typename Function>
[[nodiscard]] inline Function LoadModuleProc(std::wstring_view module_name, const char* proc_name) {
  auto module = GetModuleHandleW(module_name.data());
  if (module == nullptr) {
    module = LoadLibraryW(module_name.data());
  }
  if (module == nullptr) {
    return nullptr;
  }

  return reinterpret_cast<Function>(GetProcAddress(module, proc_name));
}

constexpr std::uint32_t FRAME_MAGIC = 0x49584452u;  // RDXI
constexpr std::uint16_t FRAME_VERSION = 1u;

struct FrameHeader {
  std::uint32_t magic = FRAME_MAGIC;
  std::uint16_t version = FRAME_VERSION;
  std::uint8_t kind = 0u;
  std::uint8_t reserved = 0u;
  std::uint64_t id = 0u;
  std::uint32_t name_size = 0u;
  std::uint32_t payload_size = 0u;
};

static_assert(sizeof(FrameHeader) == 24u);

inline std::wstring ToWide(std::string_view text) {
  if (text.empty()) return {};

  auto required = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0);
  if (required <= 0) return {};

  std::wstring wide(required, L'\0');
  required = MultiByteToWideChar(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), wide.data(), static_cast<int>(wide.size()));
  if (required <= 0) return {};
  return wide;
}

inline std::string ToNarrow(std::wstring_view text) {
  if (text.empty()) return {};

  auto required = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
  if (required <= 0) return {};

  std::string narrow(required, '\0');
  required = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), narrow.data(), static_cast<int>(narrow.size()), nullptr, nullptr);
  if (required <= 0) return {};
  return narrow;
}

inline std::string FormatSystemMessage(DWORD error) {
  if (error == ERROR_SUCCESS) return {};

  wchar_t* buffer = nullptr;
  const auto flags = FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS;
  const auto length = FormatMessageW(
      flags,
      nullptr,
      error,
      0,
      reinterpret_cast<LPWSTR>(&buffer),
      0,
      nullptr);
  if (length == 0 || buffer == nullptr) {
    return {};
  }

  std::wstring_view message(buffer, length);
  while (!message.empty()) {
    const auto tail = message.back();
    if (tail != L'\r' && tail != L'\n' && tail != L' ') break;
    message.remove_suffix(1);
  }

  auto result = ToNarrow(message);
  LocalFree(buffer);
  return result;
}

template <typename... Args>
inline void DebugLog(Args&&... args) {
  std::ostringstream stream;
  (stream << ... << std::forward<Args>(args));
  auto message = stream.str();
  message.push_back('\n');
  OutputDebugStringA(message.c_str());
}

inline std::wstring NormalizePipeName(std::wstring_view pipe_name) {
  static constexpr auto PIPE_PREFIX = std::wstring_view(LR"(\\.\pipe\)");
  if (pipe_name.empty()) return {};
  if (pipe_name.starts_with(PIPE_PREFIX)) return std::wstring(pipe_name);
  return std::wstring(PIPE_PREFIX) + std::wstring(pipe_name);
}

inline std::wstring NormalizePipeName(std::string_view pipe_name) {
  return NormalizePipeName(ToWide(pipe_name));
}

// Query the token, not package identity: packaged full-trust games remain Win32.
// Empty SID means a normal Win32 token. Failures must not silently select Win32.
inline bool GetCurrentAppContainerSid(std::wstring& sid) {
  using OpenTokenFn = BOOL(WINAPI*)(HANDLE, DWORD, PHANDLE);
  using GetTokenInfoFn = BOOL(WINAPI*)(HANDLE, TOKEN_INFORMATION_CLASS, LPVOID, DWORD, PDWORD);
  using ConvertSidFn = BOOL(WINAPI*)(PSID, LPWSTR*);
  const auto open_token = LoadModuleProc<OpenTokenFn>(L"advapi32.dll", "OpenProcessToken");
  const auto get_token_info = LoadModuleProc<GetTokenInfoFn>(L"advapi32.dll", "GetTokenInformation");
  const auto convert_sid = LoadModuleProc<ConvertSidFn>(L"advapi32.dll", "ConvertSidToStringSidW");
  if (!open_token || !get_token_info || !convert_sid) {
    SetLastError(ERROR_PROC_NOT_FOUND);
    return false;
  }
  HANDLE token = nullptr;
  if (!open_token(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
  DWORD is_app_container = 0, size = 0;
  auto result = get_token_info(token, TokenIsAppContainer, &is_app_container, sizeof(is_app_container), &size);
  auto error = result ? ERROR_SUCCESS : GetLastError();
  sid.clear();
  if (result && is_app_container) {
    get_token_info(token, TokenAppContainerSid, nullptr, 0, &size);
    std::vector<uint8_t> buffer(size);
    result = get_token_info(token, TokenAppContainerSid, buffer.data(), size, &size);
    error = result ? ERROR_SUCCESS : GetLastError();
    if (result) {
      auto* info = reinterpret_cast<TOKEN_APPCONTAINER_INFORMATION*>(buffer.data());
      LPWSTR text = nullptr;
      result = convert_sid(info->TokenAppContainer, &text);
      error = result ? ERROR_SUCCESS : GetLastError();
      if (result) {
        sid = text;
        LocalFree(text);
      }
    }
  }
  CloseHandle(token);
  SetLastError(error);
  return result != FALSE;
}

inline void CloseHandleIfValid(HANDLE& handle) {
  if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
    CloseHandle(handle);
  }
  handle = INVALID_HANDLE_VALUE;
}

class PipeConnection {
 public:
  explicit PipeConnection(HANDLE pipe_handle, bool is_server_end = false)
      : pipe(pipe_handle), server_end(is_server_end) {}

  PipeConnection(const PipeConnection&) = delete;
  PipeConnection& operator=(const PipeConnection&) = delete;

  ~PipeConnection() {
    BeginClose();
    CloseHandleIfValid(pipe);
  }

  void BeginClose() {
    std::scoped_lock lock(operation_start_mutex);
    if (closing) return;

    closing = true;
    if (pipe == INVALID_HANDLE_VALUE) return;

    CancelIoEx(pipe, nullptr);
    if (server_end) {
      DisconnectNamedPipe(pipe);
    }
  }

  void CancelPendingIo() {
    std::scoped_lock lock(operation_start_mutex);
    if (pipe != INVALID_HANDLE_VALUE) {
      CancelIoEx(pipe, nullptr);
    }
  }

  bool ExecuteOverlappedIo(
      void* data,
      DWORD size,
      bool write,
      DWORD* transferred) {
    OVERLAPPED operation = {};
    operation.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (operation.hEvent == nullptr) return false;

    BOOL started = FALSE;
    DWORD error = ERROR_OPERATION_ABORTED;
    {
      std::scoped_lock lock(operation_start_mutex);
      if (!closing && pipe != INVALID_HANDLE_VALUE) {
        started = write
                      ? WriteFile(pipe, data, size, nullptr, &operation)
                      : ReadFile(pipe, data, size, nullptr, &operation);
        error = started != FALSE ? ERROR_SUCCESS : GetLastError();
      }
    }

    bool succeeded = started != FALSE || error == ERROR_IO_PENDING;
    if (succeeded) {
      succeeded = GetOverlappedResult(pipe, &operation, transferred, TRUE) != FALSE;
      error = succeeded ? ERROR_SUCCESS : GetLastError();
    }

    CloseHandle(operation.hEvent);
    if (!succeeded) SetLastError(error);
    return succeeded;
  }

 private:
  HANDLE pipe = INVALID_HANDLE_VALUE;
  bool server_end = false;
  bool closing = false;
  platform::Mutex operation_start_mutex;
};

inline bool WriteExact(PipeConnection& pipe, const void* data, std::size_t size) {
  auto remaining = size;
  const auto* cursor = static_cast<const std::uint8_t*>(data);

  while (remaining > 0u) {
    DWORD written = 0u;
    const auto operation_size = static_cast<DWORD>(std::min<std::size_t>(remaining, MAX_IO_OPERATION_SIZE));
    if (!pipe.ExecuteOverlappedIo(const_cast<std::uint8_t*>(cursor), operation_size, true, &written)) {
      return false;
    }
    if (written == 0u) return false;
    remaining -= written;
    cursor += written;
  }

  return true;
}

inline bool ReadExact(PipeConnection& pipe, void* data, std::size_t size) {
  auto remaining = size;
  auto* cursor = static_cast<std::uint8_t*>(data);

  while (remaining > 0u) {
    DWORD read = 0u;
    const auto operation_size = static_cast<DWORD>(std::min<std::size_t>(remaining, MAX_IO_OPERATION_SIZE));
    if (!pipe.ExecuteOverlappedIo(cursor, operation_size, false, &read)) {
      return false;
    }
    if (read == 0u) return false;
    remaining -= read;
    cursor += read;
  }

  return true;
}

inline bool SendMessage(PipeConnection& pipe, const Message& message) {
  auto name_size = message.name.size();
  auto payload_size = message.payload.size();
  if (name_size > UINT32_MAX || payload_size > UINT32_MAX) return false;

  auto header = FrameHeader{
      .magic = FRAME_MAGIC,
      .version = FRAME_VERSION,
      .kind = static_cast<std::uint8_t>(message.kind),
      .reserved = 0u,
      .id = message.id,
      .name_size = static_cast<std::uint32_t>(name_size),
      .payload_size = static_cast<std::uint32_t>(payload_size),
  };

  if (!WriteExact(pipe, &header, sizeof(header))) return false;
  if (name_size != 0u && !WriteExact(pipe, message.name.data(), name_size)) return false;
  if (payload_size != 0u && !WriteExact(pipe, message.payload.data(), payload_size)) return false;

  return true;
}

inline bool ReceiveMessage(PipeConnection& pipe, Message& message, std::uint32_t max_message_size) {
  FrameHeader header = {};
  if (!ReadExact(pipe, &header, sizeof(header))) return false;

  if (header.magic != FRAME_MAGIC || header.version != FRAME_VERSION) return false;
  if (header.kind > static_cast<std::uint8_t>(MessageKind::EVENT)) return false;

  const auto total_size = static_cast<std::uint64_t>(header.name_size) + static_cast<std::uint64_t>(header.payload_size);
  if (total_size > max_message_size) return false;

  message.kind = static_cast<MessageKind>(header.kind);
  message.id = header.id;
  message.name.assign(header.name_size, '\0');
  message.payload.assign(header.payload_size, 0u);

  if (header.name_size != 0u && !ReadExact(pipe, message.name.data(), header.name_size)) return false;
  if (header.payload_size != 0u && !ReadExact(pipe, message.payload.data(), header.payload_size)) return false;

  return true;
}

struct SecurityAttributesStorage {
  using ConvertSecurityDescriptorFn = BOOL(WINAPI*)(LPCWSTR, DWORD, PSECURITY_DESCRIPTOR*, PULONG);

  SECURITY_ATTRIBUTES attributes = {
      .nLength = sizeof(SECURITY_ATTRIBUTES),
      .lpSecurityDescriptor = nullptr,
      .bInheritHandle = FALSE,
  };
  PSECURITY_DESCRIPTOR security_descriptor = nullptr;

  SecurityAttributesStorage() = default;
  SecurityAttributesStorage(const SecurityAttributesStorage&) = delete;
  SecurityAttributesStorage& operator=(const SecurityAttributesStorage&) = delete;

  ~SecurityAttributesStorage() {
    if (security_descriptor != nullptr) {
      LocalFree(security_descriptor);
    }
  }

  bool Initialize(std::wstring_view security_descriptor_sddl) {
    if (security_descriptor_sddl.empty()) {
      return true;
    }

    constexpr DWORD SDDL_REVISION_1_VALUE = 1u;
    static const auto convert_security_descriptor =
        LoadModuleProc<ConvertSecurityDescriptorFn>(L"advapi32.dll", "ConvertStringSecurityDescriptorToSecurityDescriptorW");
    if (convert_security_descriptor == nullptr) {
      SetLastError(ERROR_PROC_NOT_FOUND);
      return false;
    }

    if (convert_security_descriptor(
            security_descriptor_sddl.data(),
            SDDL_REVISION_1_VALUE,
            &security_descriptor,
            nullptr)
        == FALSE) {
      return false;
    }

    attributes.lpSecurityDescriptor = security_descriptor;
    return true;
  }

  [[nodiscard]] SECURITY_ATTRIBUTES* Get() {
    return security_descriptor == nullptr ? nullptr : &attributes;
  }
};

}  // namespace internal

// NOLINTBEGIN(readability-identifier-naming)
class Server {
 private:
  struct ConnectionState {
    ConnectionState(std::uint64_t connection_id, HANDLE pipe_handle)
        : id(connection_id), pipe(pipe_handle, true) {}

    std::uint64_t id;
    internal::PipeConnection pipe;
    mutable platform::Mutex write_mutex;
  };

 public:
  Server() = default;
  Server(const Server&) = delete;
  Server& operator=(const Server&) = delete;

  ~Server() {
    Stop();
  }

  bool Start(const ServerConfig& config, MessageHandler handler, ConnectionClosedHandler connection_closed_handler = {}) {
    if (config.pipe_name.empty()) return false;
    if (worker_thread_.joinable()) return false;
    if (config.max_instances == 0u) return false;
    if (config.max_instances > PIPE_UNLIMITED_INSTANCES && config.max_instances != PIPE_UNLIMITED_INSTANCES) return false;

    pipe_name_ = internal::NormalizePipeName(config.pipe_name);
    input_buffer_size_ = config.input_buffer_size;
    output_buffer_size_ = config.output_buffer_size;
    max_message_size_ = config.max_message_size;
    max_instances_ = config.max_instances;
    security_descriptor_sddl_ = config.security_descriptor_sddl;
    log_handler_ = config.log_handler;
    std::wstring app_container_sid;
    if (!internal::GetCurrentAppContainerSid(app_container_sid)) {
      LogFailure("GetTokenInformation(AppContainer)", GetLastError());
      return false;
    }
    if (!app_container_sid.empty()) {
      const std::wstring prefix = LR"(\\.\pipe\)";
      const auto suffix = pipe_name_.substr(prefix.size());
      if (_wcsnicmp(suffix.c_str(), L"LOCAL\\", 6) != 0) {
        pipe_name_ = prefix + L"LOCAL\\" + suffix;
      }
      // Restricted-token access checks need the specific package SID as well as
      // the existing desktop ACL. GA includes FILE_CREATE_PIPE_INSTANCE, needed
      // when the listener creates its next instance after accepting a client.
      // Leave caller-supplied ACLs (including a null/default DACL) untouched.
      if (security_descriptor_sddl_ == DEFAULT_LOCAL_PIPE_RW_SECURITY_DESCRIPTOR_SDDL) {
        auto& sddl = *security_descriptor_sddl_;
        const auto sacl = sddl.find(L"S:");
        sddl.insert(sacl == std::wstring::npos ? sddl.size() : sacl,
                    L"(A;;GA;;;" + app_container_sid + L")");
      }
    }
    handler_ = std::move(handler);
    connection_closed_handler_ = std::move(connection_closed_handler);
    stop_requested_ = false;
    running_ = false;
    startup_complete_ = false;
    connection_count_ = 0u;
    next_connection_id_ = 1u;
    worker_thread_ = std::thread(&Server::Run, this);
    // Start succeeds only after the first CreateNamedPipe has succeeded.
    std::unique_lock lock(state_mutex_);
    state_condition_.wait(lock, [this]() { return startup_complete_; });
    const bool started = running_;
    lock.unlock();
    if (!started) worker_thread_.join();
    return started;
  }

  bool Start(std::wstring_view pipe_name, MessageHandler handler) {
    return Start(std::wstring_view(pipe_name), std::move(handler), {});
  }

  bool Start(std::wstring_view pipe_name, MessageHandler handler, ConnectionClosedHandler connection_closed_handler) {
    return Start(ServerConfig{.pipe_name = std::wstring(pipe_name)}, std::move(handler), std::move(connection_closed_handler));
  }

  bool Start(std::string_view pipe_name, MessageHandler handler) {
    return Start(std::string_view(pipe_name), std::move(handler), {});
  }

  bool Start(std::string_view pipe_name, MessageHandler handler, ConnectionClosedHandler connection_closed_handler) {
    return Start(ServerConfig{.pipe_name = internal::ToWide(pipe_name)}, std::move(handler), std::move(connection_closed_handler));
  }

  void Stop() {
    stop_requested_ = true;
    state_condition_.notify_all();

    std::vector<std::shared_ptr<ConnectionState>> connections;
    {
      std::scoped_lock lock(state_mutex_);
      if (listener_pipe_ != INVALID_HANDLE_VALUE) {
        CancelIoEx(listener_pipe_, nullptr);
      }
      connections.reserve(connections_.size());
      for (const auto& [connection_id, connection] : connections_) {
        connections.push_back(connection);
      }
    }

    for (const auto& connection : connections) {
      connection->pipe.BeginClose();
    }

    if (worker_thread_.joinable()) {
      worker_thread_.join();
    }

    {
      std::unique_lock lock(state_mutex_);
      state_condition_.wait(lock, [this]() {
        return connections_.empty();
      });
      listener_pipe_ = INVALID_HANDLE_VALUE;
    }

    handler_ = {};
    connection_closed_handler_ = {};
    running_ = false;
    connection_count_ = 0u;
  }

  [[nodiscard]] bool IsRunning() const {
    return running_;
  }

  [[nodiscard]] bool IsConnected() const {
    return connection_count_.load(std::memory_order_acquire) != 0u;
  }

  [[nodiscard]] std::wstring GetPipeName() const {
    return pipe_name_;
  }

  bool Send(const Message& message) {
    if (message.connection_id != 0u) {
      return SendToConnection(message.connection_id, message);
    }

    if (message.kind == MessageKind::EVENT) {
      return Broadcast(message);
    }

    std::shared_ptr<ConnectionState> connection;
    {
      std::scoped_lock lock(state_mutex_);
      if (connections_.size() != 1u) return false;
      connection = connections_.begin()->second;
    }

    return SendToConnection(connection, message);
  }

  bool SendResponse(std::uint64_t id, std::string_view name, std::span<const std::uint8_t> payload = {}) {
    return Send(MakeResponse(id, name, payload));
  }

  bool SendResponse(const Message& request, std::span<const std::uint8_t> payload, std::string_view name = {}) {
    auto response_name = name.empty() ? std::string_view(request.name) : name;
    auto response = MakeResponse(request.id, response_name, payload);
    response.connection_id = request.connection_id;
    return Send(response);
  }

  bool SendEvent(std::string_view name, std::span<const std::uint8_t> payload = {}) {
    return Broadcast(MakeEvent(name, payload));
  }

 private:
  void LogFailure(std::string_view operation, DWORD error) {
    std::ostringstream stream;
    stream << "ipc::Server(" << operation << " failed, pipe="
           << internal::ToNarrow(pipe_name_) << ", GetLastError=" << error
           << ": " << internal::FormatSystemMessage(error) << ")";
    const auto message = stream.str();
    internal::DebugLog(message);
    if (log_handler_) log_handler_(message);
  }

  void CompleteStartup(bool success) {
    {
      std::scoped_lock lock(state_mutex_);
      if (startup_complete_) return;
      running_ = success;
      startup_complete_ = true;
    }
    state_condition_.notify_all();
  }

  void Run() {
    internal::SecurityAttributesStorage security_attributes = {};
    if (security_descriptor_sddl_.has_value() && !security_attributes.Initialize(security_descriptor_sddl_.value())) {
      LogFailure("ConvertStringSecurityDescriptorToSecurityDescriptorW", GetLastError());
      CompleteStartup(false);
      return;
    }

    while (!stop_requested_) {
      {
        std::unique_lock lock(state_mutex_);
        state_condition_.wait(lock, [this]() {
          return stop_requested_ || connections_.size() < max_instances_;
        });
        if (stop_requested_) {
          break;
        }
      }

      HANDLE pipe = CreateNamedPipeW(
          pipe_name_.c_str(),
          PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED,
          PIPE_TYPE_BYTE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS,
          max_instances_,
          output_buffer_size_,
          input_buffer_size_,
          0,
          security_attributes.Get());

      if (pipe == INVALID_HANDLE_VALUE) {
        LogFailure("CreateNamedPipeW", GetLastError());
        break;
      }

      CompleteStartup(true);

      OVERLAPPED connect_operation = {};
      connect_operation.hEvent = CreateEventW(nullptr, TRUE, FALSE, nullptr);
      bool connected = false;
      DWORD connect_error = connect_operation.hEvent != nullptr ? ERROR_OPERATION_ABORTED : GetLastError();
      if (connect_operation.hEvent != nullptr) {
        {
          std::scoped_lock lock(state_mutex_);
          if (!stop_requested_) {
            listener_pipe_ = pipe;
            connected = ConnectNamedPipe(pipe, &connect_operation) != FALSE;
            connect_error = connected ? ERROR_SUCCESS : GetLastError();
          }
        }
        if (!connected && connect_error == ERROR_IO_PENDING) {
          DWORD transferred = 0u;
          connected = GetOverlappedResult(pipe, &connect_operation, &transferred, TRUE) != FALSE;
          connect_error = connected ? ERROR_SUCCESS : GetLastError();
        } else if (connect_error == ERROR_PIPE_CONNECTED) {
          connected = true;
        }
        CloseHandle(connect_operation.hEvent);
      }
      {
        std::scoped_lock lock(state_mutex_);
        if (listener_pipe_ == pipe) {
          listener_pipe_ = INVALID_HANDLE_VALUE;
        }
      }
      if (!connected) {
        if (connect_error != ERROR_OPERATION_ABORTED) {
          LogFailure("ConnectNamedPipe", connect_error);
        }
        internal::CloseHandleIfValid(pipe);
        if (stop_requested_) break;
        // A persistent connect failure must not spin creating pipes. A client
        // that disconnects before accept is transient and may be retried.
        if (connect_error == ERROR_NO_DATA) continue;
        break;
      }

      if (stop_requested_) {
        DisconnectNamedPipe(pipe);
        internal::CloseHandleIfValid(pipe);
        break;
      }

      auto connection = std::make_shared<ConnectionState>(
          next_connection_id_.fetch_add(1u, std::memory_order_relaxed),
          pipe);
      {
        std::scoped_lock lock(state_mutex_);
        connections_[connection->id] = connection;
        connection_count_.store(connections_.size(), std::memory_order_release);
      }

      std::thread(&Server::RunConnection, this, connection).detach();
    }

    HANDLE listener_pipe = INVALID_HANDLE_VALUE;
    {
      std::scoped_lock lock(state_mutex_);
      listener_pipe = listener_pipe_;
      listener_pipe_ = INVALID_HANDLE_VALUE;
    }
    internal::CloseHandleIfValid(listener_pipe);
    CompleteStartup(false);
    running_ = false;
  }

  void RunConnection(const std::shared_ptr<ConnectionState>& connection) {
    while (!stop_requested_) {
      Message message = {};
      if (!internal::ReceiveMessage(connection->pipe, message, max_message_size_)) {
        auto error = GetLastError();
        if (!stop_requested_
            && error != ERROR_BROKEN_PIPE
            && error != ERROR_PIPE_NOT_CONNECTED
            && error != ERROR_OPERATION_ABORTED) {
          internal::DebugLog("ipc::Server(Receive failed, error=", error, ")");
        }
        break;
      }

      message.connection_id = connection->id;
      if (handler_) {
        try {
          handler_(message, *this);
        } catch (const std::exception& exception) {
          internal::DebugLog("ipc::Server(handler threw: ", exception.what(), ")");
          break;
        } catch (...) {
          internal::DebugLog("ipc::Server(handler threw an unknown exception)");
          break;
        }
      }
    }

    RemoveConnection(connection->id);
  }

  void RemoveConnection(std::uint64_t connection_id) {
    std::shared_ptr<ConnectionState> connection;
    {
      std::scoped_lock lock(state_mutex_);
      if (auto it = connections_.find(connection_id); it != connections_.end()) {
        connection = std::move(it->second);
        connections_.erase(it);
      }
      connection_count_.store(connections_.size(), std::memory_order_release);
    }
    state_condition_.notify_all();

    if (connection != nullptr && connection_closed_handler_) {
      try {
        connection_closed_handler_(connection_id, *this);
      } catch (const std::exception& exception) {
        internal::DebugLog("ipc::Server(connection closed handler threw: ", exception.what(), ")");
      } catch (...) {
        internal::DebugLog("ipc::Server(connection closed handler threw an unknown exception)");
      }
    }

    CloseConnection(connection);
  }

  static void CloseConnection(const std::shared_ptr<ConnectionState>& connection) {
    if (connection == nullptr) return;
    connection->pipe.BeginClose();
  }

  bool SendToConnection(std::uint64_t connection_id, const Message& message) {
    std::shared_ptr<ConnectionState> connection;
    {
      std::scoped_lock lock(state_mutex_);
      if (auto it = connections_.find(connection_id); it != connections_.end()) {
        connection = it->second;
      }
    }

    return SendToConnection(connection, message);
  }

  static bool SendToConnection(const std::shared_ptr<ConnectionState>& connection, const Message& message) {
    if (connection == nullptr) return false;

    std::scoped_lock write_lock(connection->write_mutex);
    return internal::SendMessage(connection->pipe, message);
  }

  bool Broadcast(const Message& message) {
    std::vector<std::shared_ptr<ConnectionState>> connections;
    {
      std::scoped_lock lock(state_mutex_);
      connections.reserve(connections_.size());
      for (const auto& [connection_id, connection] : connections_) {
        connections.push_back(connection);
      }
    }

    bool sent = false;
    for (const auto& connection : connections) {
      sent = SendToConnection(connection, message) || sent;
    }

    return sent;
  }

  std::wstring pipe_name_;
  std::uint32_t input_buffer_size_ = DEFAULT_PIPE_BUFFER_SIZE;
  std::uint32_t output_buffer_size_ = DEFAULT_PIPE_BUFFER_SIZE;
  std::uint32_t max_message_size_ = DEFAULT_MAX_MESSAGE_SIZE;
  std::uint32_t max_instances_ = 1u;
  std::optional<std::wstring> security_descriptor_sddl_;
  std::function<void(std::string_view)> log_handler_;
  bool startup_complete_ = false;  // guarded by state_mutex_
  MessageHandler handler_;
  ConnectionClosedHandler connection_closed_handler_;
  std::thread worker_thread_;
  std::atomic_bool stop_requested_ = false;
  std::atomic_bool running_ = false;
  std::atomic_size_t connection_count_ = 0u;
  std::atomic<std::uint64_t> next_connection_id_ = 1u;
  mutable platform::Mutex state_mutex_;
  platform::ConditionVariable state_condition_;
  HANDLE listener_pipe_ = INVALID_HANDLE_VALUE;
  std::unordered_map<std::uint64_t, std::shared_ptr<ConnectionState>> connections_;
};

class Client {
 public:
  Client() = default;
  Client(const Client&) = delete;
  Client& operator=(const Client&) = delete;

  ~Client() {
    Disconnect();
  }

  bool Connect(std::wstring_view pipe_name, std::uint32_t wait_ms = 0u) {
    return ConnectNormalized(internal::NormalizePipeName(pipe_name), wait_ms);
  }

  bool Connect(std::string_view pipe_name, std::uint32_t wait_ms = 0u) {
    return ConnectNormalized(internal::NormalizePipeName(pipe_name), wait_ms);
  }

  void Disconnect() {
    std::shared_ptr<internal::PipeConnection> connection;
    {
      std::scoped_lock lock(state_mutex_);
      connection = std::move(connection_);
      pipe_name_.clear();
    }
    if (connection != nullptr) {
      connection->BeginClose();
    }
  }

  [[nodiscard]] bool IsConnected() const {
    std::scoped_lock lock(state_mutex_);
    return connection_ != nullptr;
  }

  [[nodiscard]] std::wstring GetPipeName() const {
    std::scoped_lock lock(state_mutex_);
    return pipe_name_;
  }

  [[nodiscard]] std::optional<DWORD> GetLastErrorCode() const {
    std::scoped_lock lock(state_mutex_);
    return last_error_code_;
  }

  [[nodiscard]] std::string GetLastErrorMessage() const {
    std::scoped_lock lock(state_mutex_);
    return last_error_message_;
  }

  void CancelPendingIo() {
    auto connection = GetConnection();
    if (connection != nullptr) {
      connection->CancelPendingIo();
    }
  }

  bool Send(const Message& message) {
    std::scoped_lock send_lock(send_mutex_);
    auto connection = GetConnection();
    if (connection == nullptr) return false;
    if (internal::SendMessage(*connection, message)) return true;

    const auto error = GetLastError();
    CloseFailedConnection(connection, error);
    return false;
  }

  bool SendRequest(std::uint64_t id, std::string_view name, std::span<const std::uint8_t> payload = {}) {
    return Send(MakeRequest(id, name, payload));
  }

  bool SendResponse(std::uint64_t id, std::string_view name, std::span<const std::uint8_t> payload = {}) {
    return Send(MakeResponse(id, name, payload));
  }

  bool SendEvent(std::string_view name, std::span<const std::uint8_t> payload = {}) {
    return Send(MakeEvent(name, payload));
  }

  std::optional<Message> Receive(std::uint32_t max_message_size = DEFAULT_MAX_MESSAGE_SIZE) {
    std::scoped_lock receive_lock(receive_mutex_);
    return ReceiveLocked(max_message_size);
  }

  bool Request(const Message& request, Message& response, std::uint32_t max_message_size = DEFAULT_MAX_MESSAGE_SIZE) {
    if (request.kind != MessageKind::REQUEST) return false;
    std::scoped_lock receive_lock(receive_mutex_);
    if (!Send(request)) return false;

    auto received = ReceiveLocked(max_message_size);
    if (!received.has_value()) return false;
    if (received->kind != MessageKind::RESPONSE) return false;
    if (received->id != request.id) return false;

    response = std::move(received.value());
    return true;
  }

 private:
  bool ConnectNormalized(std::wstring normalized_pipe_name, std::uint32_t wait_ms) {
    Disconnect();
    if (normalized_pipe_name.empty()) return false;

    HANDLE pipe = CreateFileW(
        normalized_pipe_name.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        0,
        nullptr,
        OPEN_EXISTING,
        FILE_FLAG_OVERLAPPED,
        nullptr);

    auto last_error = pipe == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;

    if (pipe == INVALID_HANDLE_VALUE && last_error == ERROR_PIPE_BUSY && wait_ms != 0u) {
      if (WaitNamedPipeW(normalized_pipe_name.c_str(), wait_ms) != FALSE) {
        pipe = CreateFileW(
            normalized_pipe_name.c_str(),
            GENERIC_READ | GENERIC_WRITE,
            0,
            nullptr,
            OPEN_EXISTING,
            FILE_FLAG_OVERLAPPED,
            nullptr);
        last_error = pipe == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS;
      } else {
        last_error = GetLastError();
      }
    }

    if (pipe == INVALID_HANDLE_VALUE) {
      std::scoped_lock lock(state_mutex_);
      pipe_name_.clear();
      SetLastErrorLocked(last_error);
      return false;
    }

    auto connection = std::make_shared<internal::PipeConnection>(pipe);
    std::shared_ptr<internal::PipeConnection> previous_connection;
    {
      std::scoped_lock lock(state_mutex_);
      previous_connection = std::exchange(connection_, std::move(connection));
      pipe_name_ = std::move(normalized_pipe_name);
      ClearLastErrorLocked();
    }
    if (previous_connection != nullptr) {
      previous_connection->BeginClose();
    }
    return true;
  }

  [[nodiscard]] std::shared_ptr<internal::PipeConnection> GetConnection() const {
    std::scoped_lock lock(state_mutex_);
    return connection_;
  }

  std::optional<Message> ReceiveLocked(std::uint32_t max_message_size) {
    auto connection = GetConnection();
    if (connection == nullptr) return std::nullopt;

    Message message = {};
    if (internal::ReceiveMessage(*connection, message, max_message_size)) {
      return message;
    }

    auto error = GetLastError();
    if (error == ERROR_SUCCESS) {
      error = ERROR_INVALID_DATA;
    }
    CloseFailedConnection(connection, error);
    return std::nullopt;
  }

  void CloseFailedConnection(
      const std::shared_ptr<internal::PipeConnection>& failed_connection,
      DWORD error) {
    std::shared_ptr<internal::PipeConnection> connection;
    {
      std::scoped_lock lock(state_mutex_);
      if (connection_ != failed_connection) return;

      SetLastErrorLocked(error);
      connection = std::move(connection_);
      pipe_name_.clear();
    }
    connection->BeginClose();
  }

  void ClearLastErrorLocked() {
    last_error_code_.reset();
    last_error_message_.clear();
  }

  void SetLastErrorLocked(DWORD error) {
    last_error_code_ = error;
    last_error_message_ = internal::FormatSystemMessage(error);
  }

  mutable platform::Mutex state_mutex_;
  platform::Mutex receive_mutex_;
  platform::Mutex send_mutex_;
  std::shared_ptr<internal::PipeConnection> connection_;
  std::wstring pipe_name_;
  std::optional<DWORD> last_error_code_;
  std::string last_error_message_;
};
// NOLINTEND(readability-identifier-naming)

}  // namespace renodx::utils::ipc

#pragma once

#include <Windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <deque>
#include <iomanip>
#include <mutex>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include "./mwr_dvar_names.hpp"

namespace mwr_console {

constexpr char CONFIG_SECTION[] = "MWR Console";
constexpr uintptr_t ADD_TEXT_RVA = 0x3764A0;
constexpr uintptr_t COMMAND_HEAD_RVA = 0xB490038;
constexpr uintptr_t COMMAND_BUFFER_RVA = 0xB49A098;
constexpr uintptr_t DVAR_COUNT_RVA = 0xC90E550;
constexpr uintptr_t DVAR_POOL_RVA = 0xC90E560;
constexpr size_t MAX_COMMAND_LENGTH = 2047;
constexpr size_t MAX_STARTUP_COMMANDS = 64;
constexpr std::array<uint8_t, 25> ADD_TEXT_SIGNATURE = {
    0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x20, 0x8B, 0xF9, 0x48,
    0x8B, 0xDA, 0xB9, 0x8C, 0x00, 0x00, 0x00, 0xE8, 0xB7, 0x6A, 0x0B, 0x00,
};
constexpr std::array<uint8_t, 12> COMMAND_REGISTRATION_SIGNATURE = {
    0x48, 0x89, 0x5C, 0x24, 0x08, 0x4C, 0x8B, 0x15, 0xEC, 0x95, 0x11, 0x0B,
};

struct CommandNode {
  uintptr_t next;
  uintptr_t name;
  uintptr_t function;
};
struct CommandBuffer {
  uintptr_t data;
  int maximum;
  int used;
};
static_assert(sizeof(CommandNode) == 24);
static_assert(sizeof(CommandBuffer) == 16);

struct alignas(8) NativeDvar {
  uint32_t hash;
  uint32_t flags;
  uint8_t type;
  std::array<uint8_t, 7> padding;
  std::array<uint8_t, 16> current, latched, reset, domain, tail;
};
static_assert(sizeof(NativeDvar) == 96);

struct Variable {
  uint32_t hash = 0;
  uint32_t flags = 0;
  std::string name;
  std::string current;
  std::string latched;
  std::string reset;
  std::string domain;
};

struct StartupCommand {
  std::string text;
  bool enabled = true;
};

using AddText = void (*)(int local_client, const char* text);

struct State {
  std::shared_mutex mutex;
  bool ready = false;
  bool config_loaded = false;
  bool startup_enabled = false;
  bool startup_armed = false;
  bool startup_sent = false;
  int startup_delay = 3;
  uintptr_t base = 0;
  ULONGLONG ready_since = 0;
  ULONGLONG next_probe = 0;
  std::string status = "Waiting for MWR's command system.";
  std::vector<std::string> commands;
  std::vector<Variable> variables;
  std::vector<std::string> history;
  std::vector<std::string> messages;
  std::vector<StartupCommand> startup;
  std::deque<std::string> pending;
};
static State state;

struct Frontend {
  std::array<char, MAX_COMMAND_LENGTH + 1> input{};
  std::array<char, MAX_COMMAND_LENGTH + 1> startup_input{};
  std::array<char, 256> filter{};
  int history_position = -1;
  int editing_startup = -1;
  int browser = 0;
  ULONGLONG next_refresh = 0;
};
static Frontend frontend;

static bool PassFilter(const char* text, const char* query) {
  if (query == nullptr || query[0] == '\0') return true;
  if (text == nullptr) return false;
  const size_t query_len = std::strlen(query);
  for (const char* p = text; *p != '\0'; ++p) {
    if (_strnicmp(p, query, query_len) == 0) return true;
  }
  return false;
}

static bool ReadMemory(uintptr_t address, void* destination, size_t size) {
  SIZE_T copied = 0;
  return address != 0
         && ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address),
                              destination, size, &copied)
         && copied == size;
}

static bool ReadName(uintptr_t address, std::string* name) {
  std::array<char, 256> text{};
  if (!ReadMemory(address, text.data(), text.size())) {
    for (size_t i = 0; i < text.size(); ++i) {
      if (!ReadMemory(address + i, &text[i], 1)) return false;
      if (text[i] == 0) break;
    }
  }
  const auto end = std::find(text.begin(), text.end(), '\0');
  if (end == text.begin() || end == text.end()) return false;
  if (!std::all_of(text.begin(), end, [](unsigned char ch) { return ch >= 33 && ch <= 126; })) return false;
  name->assign(text.begin(), end);
  return true;
}

static std::string Normalize(std::string text) {
  const auto first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return {};
  text = text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
  if (text.front() == '/' || text.front() == '\\') {
    text.erase(0, 1);
  }
  if (text.empty() || text.size() > MAX_COMMAND_LENGTH
      || text.find_first_of("\r\n") != std::string::npos
      || text.find('\0') != std::string::npos) {
    return {};
  }
  return text;
}

static void Record(std::string message) {
  std::unique_lock lock(state.mutex);
  state.messages.push_back(std::move(message));
  if (state.messages.size() > 128) {
    state.messages.erase(state.messages.begin());
  }
}

static void LoadConfigs() {
  bool enabled = false;
  int delay = 3;
  int count = 0;
  reshade::get_config_value(nullptr, CONFIG_SECTION, "RunAtLaunch", enabled);
  reshade::get_config_value(nullptr, CONFIG_SECTION, "DelaySeconds", delay);
  reshade::get_config_value(nullptr, CONFIG_SECTION, "CommandCount", count);
  count = std::clamp(count, 0, static_cast<int>(MAX_STARTUP_COMMANDS));

  std::vector<StartupCommand> entries;
  for (int i = 0; i < count; ++i) {
    const std::string cmd_key = "Command_" + std::to_string(i);
    const std::string flag_key = "Enabled_" + std::to_string(i);
    std::array<char, MAX_COMMAND_LENGTH + 1> buf{};
    size_t buf_size = buf.size();
    if (!reshade::get_config_value(nullptr, CONFIG_SECTION, cmd_key.c_str(), buf.data(), &buf_size)) continue;
    auto text = Normalize(std::string(buf.data()));
    if (text.empty()) continue;
    bool entry_enabled = true;
    reshade::get_config_value(nullptr, CONFIG_SECTION, flag_key.c_str(), entry_enabled);
    entries.push_back({.text = std::move(text), .enabled = entry_enabled});
  }

  std::unique_lock lock(state.mutex);
  if (!state.config_loaded) {
    state.startup_armed = enabled;
  }
  state.config_loaded = true;
  state.startup_enabled = enabled;
  state.startup_delay = std::clamp(delay, 0, 30);
  state.startup = std::move(entries);
}

static void SaveConfigs() {
  std::vector<StartupCommand> entries;
  bool run = false;
  int delay = 3;
  {
    std::shared_lock lock(state.mutex);
    run = state.startup_enabled;
    delay = state.startup_delay;
    entries = state.startup;
  }
  reshade::set_config_value(nullptr, CONFIG_SECTION, "RunAtLaunch", run);
  reshade::set_config_value(nullptr, CONFIG_SECTION, "DelaySeconds", delay);
  reshade::set_config_value(nullptr, CONFIG_SECTION, "CommandCount", static_cast<int>(entries.size()));
  for (size_t i = 0; i < entries.size(); ++i) {
    const std::string cmd_key = "Command_" + std::to_string(i);
    const std::string flag_key = "Enabled_" + std::to_string(i);
    reshade::set_config_value(nullptr, CONFIG_SECTION, cmd_key.c_str(), entries[i].text.c_str());
    reshade::set_config_value(nullptr, CONFIG_SECTION, flag_key.c_str(), entries[i].enabled);
  }
}

static void RefreshCommands() {
  uintptr_t base = 0;
  {
    std::shared_lock lock(state.mutex);
    if (!state.ready) return;
    base = state.base;
  }
  uintptr_t current = 0;
  std::unordered_set<uintptr_t> visited;
  std::vector<std::string> commands;
  bool complete = ReadMemory(base + COMMAND_HEAD_RVA, &current, sizeof(current));
  while (complete && current != 0) {
    if (visited.size() >= 16384 || !visited.insert(current).second) {
      complete = false;
      break;
    }
    CommandNode node{};
    std::string name;
    if (!ReadMemory(current, &node, sizeof(node)) || !ReadName(node.name, &name)) {
      complete = false;
      break;
    }
    commands.push_back(std::move(name));
    current = node.next;
  }
  if (!complete) {
    Record("Command list changed or could not be read. Refresh when the game is idle.");
    return;
  }
  std::sort(commands.begin(), commands.end(),
            [](const auto& a, const auto& b) { return _stricmp(a.c_str(), b.c_str()) < 0; });
  commands.erase(std::unique(commands.begin(), commands.end(),
                             [](const auto& a, const auto& b) { return _stricmp(a.c_str(), b.c_str()) == 0; }),
                 commands.end());
  const auto count = commands.size();
  {
    std::unique_lock lock(state.mutex);
    state.commands = std::move(commands);
  }
  Record("Read " + std::to_string(count) + " registered engine commands.");
}

static std::string HashName(uint32_t hash) {
  std::ostringstream text;
  text << "0x" << std::uppercase << std::hex << std::setfill('0') << std::setw(8) << hash;
  return text.str();
}

static void RefreshVariables() {
  uintptr_t base = 0;
  {
    std::shared_lock lock(state.mutex);
    if (!state.ready) return;
    base = state.base;
  }
  int count = 0;
  if (!ReadMemory(base + DVAR_COUNT_RVA, &count, sizeof(count)) || count <= 0 || count > 16384) return;
  std::vector<NativeDvar> pool(count);
  if (!ReadMemory(base + DVAR_POOL_RVA, pool.data(), pool.size() * sizeof(NativeDvar))) return;

  std::vector<Variable> variables;
  for (const auto& entry : pool) {
    if (entry.type > 9) continue;
    const auto known = std::lower_bound(
        MWRConsole::KNOWN_DVAR_NAMES.begin(),
        MWRConsole::KNOWN_DVAR_NAMES.end(),
        entry.hash,
        [](const MWRConsole::KnownDvarName& name, uint32_t hash) { return name.hash < hash; });
    Variable variable{.hash = entry.hash, .flags = entry.flags};
    variable.name = (known != MWRConsole::KNOWN_DVAR_NAMES.end() && known->hash == entry.hash)
                        ? known->name
                        : HashName(entry.hash);

    const auto format = [&](const std::array<uint8_t, 16>& bytes) {
      int integer = 0;
      uintptr_t pointer = 0;
      std::array<float, 4> components{};
      memcpy(&integer, bytes.data(), sizeof(integer));
      memcpy(&pointer, bytes.data(), sizeof(pointer));
      memcpy(components.data(), bytes.data(), bytes.size());
      std::ostringstream text;
      text << std::setprecision(7);
      switch (entry.type) {
        case 0:
          return std::string(bytes[0] ? "1" : "0");
        case 5:
          return std::to_string(integer);
        case 6: {
          int choices = 0;
          uintptr_t names = 0;
          uintptr_t name_ptr = 0;
          memcpy(&choices, entry.domain.data(), sizeof(choices));
          memcpy(&names, entry.domain.data() + 8, sizeof(names));
          std::string value;
          if (integer >= 0 && integer < choices && choices <= 4096
              && ReadMemory(names + sizeof(uintptr_t) * integer, &name_ptr, sizeof(name_ptr))
              && ReadName(name_ptr, &value)) {
            return value;
          }
          return std::to_string(integer);
        }
        case 7: {
          std::string value;
          for (size_t i = 0; i < 1024; ++i) {
            char ch = 0;
            if (!ReadMemory(pointer + i, &ch, 1)) return std::string("<unavailable>");
            if (ch == 0) return value;
            value += (static_cast<unsigned char>(ch) >= 32 ? ch : ' ');
          }
          return value + "...";
        }
        case 8:
          for (size_t i = 0; i < 4; ++i) {
            if (i != 0) text << ' ';
            text << unsigned(bytes[i]);
          }
          break;
        default: {
          const int size = (entry.type == 1) ? 1 : ((entry.type == 9) ? 3 : entry.type);
          for (int i = 0; i < size; ++i) {
            if (i != 0) text << ' ';
            if (std::isfinite(components[i])) {
              text << components[i];
            } else {
              text << "<nonfinite>";
            }
          }
          break;
        }
      }
      return text.str();
    };

    variable.current = format(entry.current);
    variable.latched = format(entry.latched);
    variable.reset = format(entry.reset);
    if (entry.type == 5) {
      std::array<int, 2> range{};
      memcpy(range.data(), entry.domain.data(), sizeof(range));
      variable.domain = std::to_string(range[0]) + " .. " + std::to_string(range[1]);
    } else if (entry.type == 1 || (entry.type >= 2 && entry.type <= 4) || entry.type == 9) {
      std::array<float, 2> range{};
      memcpy(range.data(), entry.domain.data(), sizeof(range));
      std::ostringstream text;
      text << range[0] << " .. " << range[1];
      variable.domain = text.str();
    } else if (entry.type == 0) {
      variable.domain = "0 or 1";
    }
    if ((entry.flags & 1) != 0) variable.domain += " [saved]";
    if ((entry.flags & 2) != 0) variable.domain += " [latched: applies on restart]";
    if ((entry.flags & 4) != 0) variable.domain += " [cheat protected]";
    if ((entry.flags & 0x800) != 0) variable.domain += " [write protected]";
    if ((entry.flags & 0x2000) != 0) variable.domain += " [read only]";
    variables.push_back(std::move(variable));
  }
  std::sort(variables.begin(), variables.end(),
            [](const Variable& a, const Variable& b) { return _stricmp(a.name.c_str(), b.name.c_str()) < 0; });
  std::unique_lock lock(state.mutex);
  state.variables = std::move(variables);
}

static void Initialize() {
  const auto now = GetTickCount64();
  {
    std::unique_lock lock(state.mutex);
    if (state.ready || now < state.next_probe) return;
    state.next_probe = now + 2000;
  }
  const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  std::array<wchar_t, 32768> path{};
  const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
  const auto* filename = wcsrchr(path.data(), L'\\');
  IMAGE_DOS_HEADER dos{};
  IMAGE_NT_HEADERS64 nt{};
  bool valid = length != 0 && length < path.size() && filename != nullptr
               && _wcsicmp(filename + 1, L"h1_sp64_ship.exe") == 0
               && ReadMemory(base, &dos, sizeof(dos)) && dos.e_magic == IMAGE_DOS_SIGNATURE
               && dos.e_lfanew > 0 && dos.e_lfanew < 1024 * 1024
               && ReadMemory(base + dos.e_lfanew, &nt, sizeof(nt)) && nt.Signature == IMAGE_NT_SIGNATURE
               && nt.FileHeader.Machine == IMAGE_FILE_MACHINE_AMD64
               && nt.FileHeader.TimeDateStamp == 0x5D374DBA
               && nt.OptionalHeader.SizeOfImage == 0x12654800;
  std::array<uint8_t, ADD_TEXT_SIGNATURE.size()> add{};
  std::array<uint8_t, COMMAND_REGISTRATION_SIGNATURE.size()> registration{};
  CommandBuffer buffer{};
  uintptr_t head = 0;
  CommandNode first{};
  std::string name;
  valid = valid
          && ReadMemory(base + ADD_TEXT_RVA, add.data(), add.size()) && add == ADD_TEXT_SIGNATURE
          && ReadMemory(base + 0x376A40, registration.data(), registration.size())
          && registration == COMMAND_REGISTRATION_SIGNATURE
          && ReadMemory(base + COMMAND_BUFFER_RVA, &buffer, sizeof(buffer)) && buffer.data != 0
          && buffer.maximum >= 4096 && buffer.maximum <= 4 * 1024 * 1024
          && buffer.used >= 0 && buffer.used < buffer.maximum
          && ReadMemory(base + COMMAND_HEAD_RVA, &head, sizeof(head))
          && ReadMemory(head, &first, sizeof(first))
          && ReadName(first.name, &name);
  {
    std::unique_lock lock(state.mutex);
    state.ready = valid;
    state.status = valid
                       ? "Verified MWR single-player command system."
                       : "This executable or its command system is not verified yet. Submission is disabled.";
    if (valid) {
      state.base = base;
      state.ready_since = now;
    }
  }
  if (valid) {
    reshade::log::message(reshade::log::level::info, "[MWR Console] Verified SP Cbuf_AddText and command registry.");
    RefreshCommands();
    RefreshVariables();
  }
}

static void QueueCommand(std::string text, bool remember = true) {
  text = Normalize(std::move(text));
  if (text.empty()) {
    Record("Enter a single command of at most 2047 characters.");
    return;
  }
  std::unique_lock lock(state.mutex);
  if (!state.ready || state.pending.size() >= MAX_STARTUP_COMMANDS) {
    lock.unlock();
    Record("Command system unavailable or submission queue full.");
    return;
  }
  state.pending.push_back(text);
  if (remember) {
    if (state.history.empty() || state.history.back() != text) {
      state.history.push_back(std::move(text));
    }
    if (state.history.size() > 64) {
      state.history.erase(state.history.begin());
    }
  }
}

static void OnPresent() {
  Initialize();
  std::deque<std::string> pending;
  uintptr_t base = 0;
  bool startup = false;
  {
    std::unique_lock lock(state.mutex);
    if (!state.ready) return;
    if (state.config_loaded && state.startup_armed && state.startup_enabled && !state.startup_sent
        && !state.commands.empty()
        && GetTickCount64() - state.ready_since >= static_cast<ULONGLONG>(state.startup_delay) * 1000) {
      state.startup_sent = true;
      for (const auto& entry : state.startup) {
        if (entry.enabled) {
          state.pending.push_back(entry.text);
        }
      }
      startup = true;
    }
    base = state.base;
    pending.swap(state.pending);
  }
  if (startup) {
    Record("Submitting enabled startup commands once for this game launch.");
  }
  for (const auto& command : pending) {
    RefreshVariables();
    std::string native_command = command;
    size_t begin = 0;
    size_t end = command.find_first_of(" \t");
    const std::string verb = command.substr(0, end);
    const bool set = (_stricmp(verb.c_str(), "set") == 0 || _stricmp(verb.c_str(), "seta") == 0);
    if (set && end != std::string::npos) {
      begin = command.find_first_not_of(" \t", end);
      end = (begin == std::string::npos) ? begin : command.find_first_of(" \t", begin);
    }
    if (begin != std::string::npos) {
      const std::string name = command.substr(begin, (end == std::string::npos) ? end : (end - begin));
      const size_t value = (end == std::string::npos) ? end : command.find_first_not_of(" \t", end);
      std::shared_lock lock(state.mutex);
      const auto variable = std::find_if(state.variables.begin(), state.variables.end(), [&](const Variable& entry) {
        return _stricmp(entry.name.c_str(), name.c_str()) == 0
               || _stricmp(HashName(entry.hash).c_str(), name.c_str()) == 0;
      });
      if (variable != state.variables.end()) {
        if (!set && value == std::string::npos) {
          const auto message = variable->name + " = " + variable->current + " | default: " + variable->reset
                               + " | latched: " + variable->latched + " | " + variable->domain;
          lock.unlock();
          Record(message);
          continue;
        }
        if (value != std::string::npos) {
          native_command = (set ? verb : "set") + " " + HashName(variable->hash) + " " + command.substr(value);
        }
      }
    }
    std::array<uint8_t, ADD_TEXT_SIGNATURE.size()> signature{};
    CommandBuffer buffer{};
    if (!ReadMemory(base + ADD_TEXT_RVA, signature.data(), signature.size()) || signature != ADD_TEXT_SIGNATURE
        || !ReadMemory(base + COMMAND_BUFFER_RVA, &buffer, sizeof(buffer)) || buffer.data == 0
        || buffer.used < 0 || buffer.maximum <= 0
        || static_cast<size_t>(buffer.used) + native_command.size() + 1 >= static_cast<size_t>(buffer.maximum)) {
      Record("Not submitted (native buffer unavailable/full): " + command);
      continue;
    }
    const auto text = native_command + "\n";
    reinterpret_cast<AddText>(base + ADD_TEXT_RVA)(0, text.c_str());
    Record("Submitted: " + command);
  }
}

static int InputCallback(ImGuiInputTextCallbackData* data) {
  std::vector<std::string> values;
  {
    std::shared_lock lock(state.mutex);
    values = (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) ? state.history : state.commands;
    if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
      for (const auto& variable : state.variables) {
        values.push_back(variable.name);
      }
    }
  }
  std::string text;
  if (data->EventFlag == ImGuiInputTextFlags_CallbackHistory) {
    if (data->EventKey == ImGuiKey_UpArrow) {
      frontend.history_position = (frontend.history_position < 0)
                                      ? (static_cast<int>(values.size()) - 1)
                                      : (std::max)(0, frontend.history_position - 1);
    } else if (frontend.history_position >= 0 && ++frontend.history_position >= static_cast<int>(values.size())) {
      frontend.history_position = -1;
    }
    if (frontend.history_position >= 0 && frontend.history_position < static_cast<int>(values.size())) {
      text = values[frontend.history_position];
    }
  } else if (data->EventFlag == ImGuiInputTextFlags_CallbackCompletion) {
    const std::string prefix(data->Buf, data->CursorPos);
    if (prefix.empty() || prefix.find_first_of(" \t") != std::string::npos) return 0;
    for (const auto& name : values) {
      if (_strnicmp(name.c_str(), prefix.c_str(), prefix.size()) != 0) continue;
      if (!text.empty()) return 0;
      text = name + " ";
    }
    if (text.empty()) return 0;
  }
  const size_t max_copy = (data->BufSize > 0) ? static_cast<size_t>(data->BufSize - 1) : 0;
  const size_t copy_len = (std::min)(text.size(), max_copy);
  if (copy_len > 0) {
    std::memcpy(data->Buf, text.data(), copy_len);
  }
  if (data->BufSize > 0) {
    data->Buf[copy_len] = '\0';
  }
  data->BufTextLen = static_cast<int>(copy_len);
  data->CursorPos = static_cast<int>(copy_len);
  data->SelectionStart = data->CursorPos;
  data->SelectionEnd = data->CursorPos;
  data->BufDirty = true;
  return 0;
}

static void Draw() {
  if (!ImGui::CollapsingHeader("MWR Console")) return;
  if (GetTickCount64() >= frontend.next_refresh) {
    frontend.next_refresh = GetTickCount64() + 1000;
    RefreshVariables();
  }
  bool ready = false;
  bool enabled = false;
  bool startup_sent = false;
  int delay = 3;
  std::string status;
  std::vector<std::string> commands;
  std::vector<std::string> messages;
  std::vector<Variable> variables;
  std::vector<StartupCommand> startup;
  {
    std::shared_lock lock(state.mutex);
    ready = state.ready;
    enabled = state.startup_enabled;
    delay = state.startup_delay;
    startup_sent = state.startup_sent;
    status = state.status;
    commands = state.commands;
    messages = state.messages;
    startup = state.startup;
    variables = state.variables;
  }
  ImGui::TextWrapped("%s", status.c_str());
  ImGui::TextDisabled("Tab completes a unique command; Up/Down recalls history.");
  ImGui::BeginDisabled(!ready);
  const bool enter = ImGui::InputText(
      "Command",
      frontend.input.data(),
      frontend.input.size(),
      ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_CallbackCompletion | ImGuiInputTextFlags_CallbackHistory,
      InputCallback);
  ImGui::SameLine();
  const bool run = ImGui::Button("Run##MWR");
  if ((enter || run) && frontend.input[0] != 0) {
    QueueCommand(frontend.input.data());
    frontend.input.fill(0);
    frontend.history_position = -1;
  }
  if (ImGui::Button("Refresh list")) {
    RefreshCommands();
    RefreshVariables();
  }
  ImGui::SameLine();
  if (ImGui::Button("Copy command list")) {
    std::string list;
    for (const auto& command : commands) {
      list += command + "\n";
    }
    for (const auto& variable : variables) {
      list += variable.name + " = " + variable.current + " | " + variable.domain + "\n";
    }
    ImGui::SetClipboardText(list.c_str());
  }
  ImGui::EndDisabled();
  ImGui::Text("Registered commands: %zu | Variables: %zu", commands.size(), variables.size());
  ImGui::TextWrapped(
      "Type a variable name to read it, or name value to change it (for example, com_maxfps 144). "
      "Protected and latched settings follow the game's rules.");
  ImGui::Combo("Browse", &frontend.browser, "All\0Commands\0Variables\0");
  ImGui::InputText("Search", frontend.filter.data(), frontend.filter.size());
  std::vector<const std::string*> filtered;
  if (frontend.browser != 2) {
    for (const auto& command : commands) {
      if (PassFilter(command.c_str(), frontend.filter.data())) {
        filtered.push_back(&command);
      }
    }
  }
  std::vector<const Variable*> filtered_variables;
  if (frontend.browser != 1) {
    for (const auto& variable : variables) {
      if (PassFilter(variable.name.c_str(), frontend.filter.data())) {
        filtered_variables.push_back(&variable);
      }
    }
  }
  if (ImGui::BeginChild("MWRCommands", ImVec2(0, 150), ImGuiChildFlags_Borders)) {
    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(filtered.size() + filtered_variables.size()));
    while (clipper.Step()) {
      for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
        if (i < static_cast<int>(filtered.size())) {
          if (ImGui::Selectable(filtered[i]->c_str())) {
            strncpy_s(frontend.input.data(), frontend.input.size(), filtered[i]->c_str(), _TRUNCATE);
          }
        } else {
          const auto& variable = *filtered_variables[i - filtered.size()];
          if (ImGui::Selectable((variable.name + " = " + variable.current + "###" + variable.name).c_str())) {
            strncpy_s(frontend.input.data(), frontend.input.size(), variable.name.c_str(), _TRUNCATE);
          }
          if (ImGui::IsItemHovered()) {
            ImGui::SetTooltip("Default: %s\nLatched: %s\n%s\nHash: %s",
                              variable.reset.c_str(),
                              variable.latched.c_str(),
                              variable.domain.c_str(),
                              HashName(variable.hash).c_str());
          }
        }
      }
    }
  }
  ImGui::EndChild();

  if (ImGui::TreeNode("Saved startup commands")) {
    bool save = false;
    if (ImGui::Checkbox("Run enabled commands on next launch", &enabled)) {
      std::unique_lock lock(state.mutex);
      state.startup_enabled = enabled;
      state.startup_armed = false;
      save = true;
    }
    if (ImGui::SliderInt("Launch delay (seconds)", &delay, 0, 30)) {
      std::unique_lock lock(state.mutex);
      state.startup_delay = delay;
      save = true;
    }
    ImGui::TextWrapped(
        "Runs once after the command system is ready, not on every mission restart. "
        "Enabling this now arms the next launch. Submitted commands still follow the game's own rules.");
    if (startup_sent) {
      ImGui::TextDisabled("Startup commands were submitted this launch.");
    }
    ImGui::InputText("Saved command", frontend.startup_input.data(), frontend.startup_input.size());
    const bool editing = frontend.editing_startup >= 0 && frontend.editing_startup < static_cast<int>(startup.size());
    if (ImGui::Button(editing ? "Update saved command" : "Add saved command")) {
      auto text = Normalize(frontend.startup_input.data());
      if (!text.empty()) {
        std::unique_lock lock(state.mutex);
        if (editing && frontend.editing_startup < static_cast<int>(state.startup.size())) {
          state.startup[frontend.editing_startup].text = std::move(text);
        } else if (state.startup.size() < MAX_STARTUP_COMMANDS) {
          state.startup.push_back({.text = std::move(text), .enabled = true});
        }
        save = true;
        frontend.startup_input.fill(0);
        frontend.editing_startup = -1;
      }
    }
    ImGui::SameLine();
    ImGui::BeginDisabled(!ready);
    if (ImGui::Button("Run enabled now")) {
      for (const auto& entry : startup) {
        if (entry.enabled) {
          QueueCommand(entry.text, false);
        }
      }
    }
    ImGui::EndDisabled();
    for (size_t i = 0; i < startup.size(); ++i) {
      ImGui::PushID(static_cast<int>(i));
      if (ImGui::Checkbox("##Enabled", &startup[i].enabled)) {
        std::unique_lock lock(state.mutex);
        if (i < state.startup.size()) {
          state.startup[i].enabled = startup[i].enabled;
        }
        save = true;
      }
      ImGui::SameLine();
      ImGui::TextUnformatted(startup[i].text.c_str());
      ImGui::SameLine();
      if (ImGui::SmallButton("Edit")) {
        strncpy_s(frontend.startup_input.data(), frontend.startup_input.size(), startup[i].text.c_str(), _TRUNCATE);
        frontend.editing_startup = static_cast<int>(i);
      }
      ImGui::SameLine();
      if (ImGui::SmallButton("Remove")) {
        {
          std::unique_lock lock(state.mutex);
          if (i < state.startup.size()) {
            state.startup.erase(state.startup.begin() + static_cast<ptrdiff_t>(i));
          }
        }
        frontend.editing_startup = -1;
        save = true;
        ImGui::PopID();
        break;
      }
      ImGui::PopID();
    }
    if (save) {
      SaveConfigs();
    }
    ImGui::TreePop();
  }
  ImGui::TextDisabled("Variable values are read live; other native game print output is not captured.");
  if (ImGui::BeginChild("MWRSubmissionLog", ImVec2(0, 110), ImGuiChildFlags_Borders)) {
    for (const auto& message : messages) {
      ImGui::TextUnformatted(message.c_str());
    }
  }
  ImGui::EndChild();
}

}  // namespace mwr_console

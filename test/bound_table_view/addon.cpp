#define DEBUG_LEVEL_0

#include <fstream>

#include "src/utils/state.hpp"

namespace {

bool OnDispatch(reshade::api::command_list* list, uint32_t, uint32_t, uint32_t) {
  constexpr auto stage = reshade::api::shader_stage::compute;
  constexpr auto type = reshade::api::descriptor_type::texture_shader_resource_view;
  const auto view = renodx::utils::state::GetBoundResourceView(list, stage, type, 2, 3);
  const auto absent = renodx::utils::state::GetBoundResourceView(list, stage, type, 2, 4);
  auto* device = list->get_device();
  const auto resource = view.handle != 0 ? device->get_resource_from_view(view) : reshade::api::resource{};
  std::ofstream("bound-table-results.txt", std::ios::app)
      << (resource.handle != 0 ? device->get_resource_desc(resource).texture.width : 0) << ' ' << absent.handle << '\n';
  return false;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason == DLL_PROCESS_ATTACH) {
    if (!reshade::register_addon(module)) return FALSE;
    renodx::utils::descriptor::trace_descriptor_tables = true;
    renodx::utils::descriptor::Use(reason);
    renodx::utils::state::use_descriptor_tables = true;
    renodx::utils::state::Use(reason);
    reshade::register_event<reshade::addon_event::dispatch>(OnDispatch);
  } else if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::dispatch>(OnDispatch);
    renodx::utils::state::Use(reason);
    renodx::utils::descriptor::Use(reason);
    reshade::unregister_addon(module);
  }
  return TRUE;
}

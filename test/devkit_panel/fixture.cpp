#define DllMain DevkitEntry
#include "../../src/addons/devkit/addon.cpp"
#undef DllMain

#include <d3d11.h>
#include <wrl/client.h>

#include <cstring>
#include <fstream>

namespace {
const imgui_function_table* original_ui;
ImTextureID drawn;
int captures = 0;
int observed = 0;

void FixtureImage(ImTextureRef ref, const ImVec2& size, const ImVec2& uv0, const ImVec2& uv1) {
  drawn = ref.GetTexID();
  original_ui->Image(ref, size, uv0, uv1);
}

bool FixtureButton(const char* label, const ImVec2& size) {
  const bool pressed = original_ui->Button(label, size);
  if (captures == observed && std::strcmp(label, "Capture") == 0) {
    ++captures;
    return true;
  }
  return pressed;
}

void PanelFrame(reshade::api::effect_runtime* runtime) {
  if (observed == 4) return;
  uint64_t depth, motion;
  if (!(std::ifstream("handles.txt") >> depth >> motion)) return;
  auto* device = runtime->get_device();
  auto* data = renodx::utils::data::Get<DeviceData>(device);
  const auto selected = (observed < 2 ? depth : motion);
  SettingSelection selection{.resource_handle = device->get_resource_from_view({selected}).handle,
                             .resource_view_handle = selected, .resource_view = 2};
  DiagnosticPanel* panel = nullptr;
  renodx::utils::data::CreateOrGet(runtime, panel);
  panel->depth_range[0] = -2.f;
  panel->depth_range[1] = (observed == 0 ? 6.f : 2.f);
  panel->mode = (observed < 2 ? 0 : observed - 1);
  panel->motion_scale[0] = -1.f;
  panel->motion_scale[1] = 0.f;
  panel->motion_maximum = (observed == 2 ? 2.f : 4.f);
  original_ui = imgui_function_table_instance();
  static auto fixture_ui = *original_ui;
  fixture_ui.Button = FixtureButton;
  fixture_ui.Image = FixtureImage;
  drawn = 0;
  imgui_function_table_instance() = &fixture_ui;
  ImGui::SetNextWindowSize({650, 600});
  ImGui::SetNextWindowPos({0, 0});
  ImGui::Begin("Fixture");
  if (ImGui::BeginTabBar("tabs")) {
    const std::unique_lock lock(data->mutex);
    RenderResourceView(runtime, device, data, selection);
    ImGui::EndTabBar();
  }
  ImGui::End();
  imgui_function_table_instance() = original_ui;
  if (captures != observed + 1 || panel->pending) return;
  auto fail = [](const char* message) { std::ofstream("done.txt") << message; };
  if (!drawn || drawn != panel->view.handle) return fail("panel did not submit its preview SRV");
  auto* srv = reinterpret_cast<ID3D11ShaderResourceView*>(static_cast<uintptr_t>(drawn));
  Microsoft::WRL::ComPtr<ID3D11Resource> source;
  srv->GetResource(&source);
  Microsoft::WRL::ComPtr<ID3D11Texture2D> texture, copy;
  if (FAILED(source.As(&texture))) return fail("submitted SRV was not a texture");
  D3D11_TEXTURE2D_DESC desc;
  texture->GetDesc(&desc);
  if (desc.Width != 2 || desc.Height != 2 || desc.Format != DXGI_FORMAT_R8G8B8A8_UNORM) return fail("unexpected preview format");
  desc.BindFlags = 0;
  desc.Usage = D3D11_USAGE_STAGING;
  desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
  desc.MiscFlags = 0;
  Microsoft::WRL::ComPtr<ID3D11Device> native;
  texture->GetDevice(&native);
  if (FAILED(native->CreateTexture2D(&desc, nullptr, &copy))) return fail("staging texture creation failed");
  Microsoft::WRL::ComPtr<ID3D11DeviceContext> ctx;
  native->GetImmediateContext(&ctx);
  ctx->CopyResource(copy.Get(), texture.Get());
  D3D11_MAPPED_SUBRESOURCE map;
  if (FAILED(ctx->Map(copy.Get(), 0, D3D11_MAP_READ, 0, &map))) return fail("preview readback failed");
  std::ofstream pixels("pixels.bin", std::ios::binary | std::ios::app);
  for (unsigned row = 0; row < 2; ++row) {
    pixels.write(static_cast<const char*>(map.pData) + row * map.RowPitch, 8);
  }
  ctx->Unmap(copy.Get(), 0);
  if (++observed == 4) std::ofstream{"done.txt"};
}

void AfterDestroy(reshade::api::effect_runtime* runtime) {
  std::ofstream("cleanup.txt") << (renodx::utils::data::Get<DiagnosticPanel>(runtime) == nullptr);
}
}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
  if (reason == DLL_PROCESS_DETACH) {
    reshade::unregister_event<reshade::addon_event::reshade_overlay>(PanelFrame);
    reshade::unregister_event<reshade::addon_event::destroy_effect_runtime>(AfterDestroy);
  }
  if (!DevkitEntry(module, reason, reserved)) return FALSE;
  if (reason == DLL_PROCESS_ATTACH) {
    reshade::register_event<reshade::addon_event::reshade_overlay>(PanelFrame);
    reshade::register_event<reshade::addon_event::destroy_effect_runtime>(AfterDestroy);
  }
  return TRUE;
}

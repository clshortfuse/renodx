#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <limits>

int main() {
  const HWND window = CreateWindowW(L"STATIC", L"DevKit panel test", WS_OVERLAPPEDWINDOW,
                                    0, 0, 128, 128, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
  if (!window) return 1;
  DXGI_SWAP_CHAIN_DESC swap_desc = {
      .BufferDesc = {.Width = 128, .Height = 128, .Format = DXGI_FORMAT_R8G8B8A8_UNORM},
      .SampleDesc = {.Count = 1}, .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
      .BufferCount = 2, .OutputWindow = window, .Windowed = TRUE};
  Microsoft::WRL::ComPtr<ID3D11Device> device;
  Microsoft::WRL::ComPtr<IDXGISwapChain> swap_chain;
  if (FAILED(D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                           D3D11_SDK_VERSION, &swap_desc, &swap_chain, &device, nullptr, nullptr))) {
    std::fputs("D3D11 swap chain creation failed\n", stderr);
    return 2;
  }
  const float depth[] = {-2.f, 2.f, std::numeric_limits<float>::infinity(), 0.f};
  const uint16_t motion[] = {0xc000, 0x3800, 0x4000, 0xc400, 0x7c00, 0, 0, 0};
  Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> views[2];
  std::ofstream handles("handles.txt");
  for (int i = 0; i < 2; ++i) {
    const D3D11_TEXTURE2D_DESC desc = {.Width = 2, .Height = 2, .MipLevels = 1, .ArraySize = 1,
        .Format = (i == 0 ? DXGI_FORMAT_R32_FLOAT : DXGI_FORMAT_R16G16_FLOAT), .SampleDesc = {.Count = 1},
        .Usage = D3D11_USAGE_DEFAULT, .BindFlags = D3D11_BIND_SHADER_RESOURCE};
    const D3D11_SUBRESOURCE_DATA initial = {.pSysMem = (i == 0 ? static_cast<const void*>(depth) : motion), .SysMemPitch = 8};
    Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
    if (FAILED(device->CreateTexture2D(&desc, &initial, &texture)) ||
        FAILED(device->CreateShaderResourceView(texture.Get(), nullptr, &views[i]))) return 3;
    handles << reinterpret_cast<uintptr_t>(views[i].Get()) << ' ';
  }
  handles.close();
  if (!handles) return 4;
  for (int frame = 0; frame < 2000; ++frame) {
    if (FAILED(swap_chain->Present(0, 0))) return 5;
    if (GetFileAttributesW(L"done.txt") != INVALID_FILE_ATTRIBUTES) return 0;
    Sleep(10);
  }
  std::fputs("Timed out waiting for four panel captures\n", stderr);
  return 6;
}

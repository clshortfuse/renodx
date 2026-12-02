#include <windows.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <array>
#include <cassert>
#include <cstdint>
#include <fstream>

#ifdef NDEBUG
#error This regression fixture requires runtime assertions.
#endif

using Microsoft::WRL::ComPtr;

int main() {
  WNDCLASSW wc{.lpfnWndProc = DefWindowProcW, .hInstance = GetModuleHandleW(nullptr), .lpszClassName = L"SnapshotOrderProbe"};
  assert(RegisterClassW(&wc));
  auto hwnd = CreateWindowW(wc.lpszClassName, L"Snapshot order probe", WS_OVERLAPPEDWINDOW, 0, 0, 256, 256, nullptr, nullptr, wc.hInstance, nullptr);
  assert(hwnd);
  ShowWindow(hwnd, SW_SHOWNOACTIVATE);
  ComPtr<IDXGIFactory4> factory;
  assert(SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))));
  ComPtr<ID3D12Device> device;
  assert(SUCCEEDED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))));
  ComPtr<ID3D12CommandQueue> queue;
  const D3D12_COMMAND_QUEUE_DESC queue_desc{.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
  assert(SUCCEEDED(device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue))));
  ComPtr<ID3D12CommandQueue> secondary_queue;
  assert(SUCCEEDED(device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&secondary_queue))));
  const DXGI_SWAP_CHAIN_DESC1 swap_desc{
      .Width = 128, .Height = 128, .Format = DXGI_FORMAT_R8G8B8A8_UNORM,
      .SampleDesc = {1, 0}, .BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT,
      .BufferCount = 2, .SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD};
  ComPtr<IDXGISwapChain1> swapchain;
  assert(SUCCEEDED(factory->CreateSwapChainForHwnd(queue.Get(), hwnd, &swap_desc, nullptr, nullptr, &swapchain)));
  assert(SUCCEEDED(swapchain->Present(0, 0)));
  std::ofstream("ready.txt") << "ready\n";
  auto wait_for_file = [](const wchar_t* name) {
    for (unsigned attempt = 0; attempt < 600; ++attempt) {
      if (GetFileAttributesW(name) != INVALID_FILE_ATTRIBUTES) return true;
      MSG message{};
      while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
      }
      Sleep(50);
    }
    return false;
  };
  assert(wait_for_file(L"capture.txt"));
  assert(SUCCEEDED(swapchain->Present(0, 0)));
  std::ofstream("active.txt") << 1;
  assert(wait_for_file(L"finish.txt"));

  const D3D12_RESOURCE_DESC buffer_desc{
      .Dimension = D3D12_RESOURCE_DIMENSION_BUFFER, .Width = 256, .Height = 1,
      .DepthOrArraySize = 1, .MipLevels = 1, .SampleDesc = {1, 0}, .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR};
  const D3D12_HEAP_PROPERTIES upload_properties{.Type = D3D12_HEAP_TYPE_UPLOAD, .CreationNodeMask = 1, .VisibleNodeMask = 1};
  const D3D12_HEAP_PROPERTIES readback_properties{.Type = D3D12_HEAP_TYPE_READBACK, .CreationNodeMask = 1, .VisibleNodeMask = 1};
  std::array<ComPtr<ID3D12Resource>, 6> sources, targets;
  for (unsigned index = 0; index < targets.size(); ++index) {
    assert(SUCCEEDED(device->CreateCommittedResource(&upload_properties, D3D12_HEAP_FLAG_NONE, &buffer_desc,
        D3D12_RESOURCE_STATE_GENERIC_READ, nullptr, IID_PPV_ARGS(&sources[index]))));
    assert(SUCCEEDED(device->CreateCommittedResource(&readback_properties, D3D12_HEAP_FLAG_NONE, &buffer_desc,
        D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&targets[index]))));
    void* bytes = nullptr;
    const D3D12_RANGE no_read{};
    assert(SUCCEEDED(sources[index]->Map(0, &no_read, &bytes)));
    *static_cast<std::uint32_t*>(bytes) = 1234u + index;
    sources[index]->Unmap(0, nullptr);
  }
  std::array<ComPtr<ID3D12CommandAllocator>, 3> allocators;
  std::array<ComPtr<ID3D12GraphicsCommandList>, 3> lists;
  for (unsigned index = 0; index < lists.size(); ++index) {
    assert(SUCCEEDED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocators[index]))));
    assert(SUCCEEDED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators[index].Get(), nullptr, IID_PPV_ARGS(&lists[index]))));
  }
  constexpr std::array list_indexes{0u, 2u, 0u, 2u, 1u};
  for (unsigned index = 0; index < list_indexes.size(); ++index) {
    lists[list_indexes[index]]->CopyResource(targets[index].Get(), sources[index].Get());
  }
  assert(SUCCEEDED(lists[2]->Close()));
  assert(SUCCEEDED(allocators[2]->Reset()));
  assert(SUCCEEDED(lists[2]->Reset(allocators[2].Get(), nullptr)));
  lists[2]->CopyResource(targets[5].Get(), sources[5].Get());
  for (const auto& list : lists) {
    assert(SUCCEEDED(list->Close()));
  }
  ComPtr<ID3D12Fence> fence;
  assert(SUCCEEDED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))));
  ID3D12CommandList* const first[] = {lists[1].Get()};
  secondary_queue->ExecuteCommandLists(1, first);
  assert(SUCCEEDED(secondary_queue->Signal(fence.Get(), 1)));
  assert(SUCCEEDED(queue->Wait(fence.Get(), 1)));
  ID3D12CommandList* const second[] = {lists[0].Get()};
  queue->ExecuteCommandLists(1, second);
  const auto fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  assert(fence_event);
  assert(SUCCEEDED(fence->SetEventOnCompletion(2, fence_event)));
  assert(SUCCEEDED(queue->Signal(fence.Get(), 2)));
  assert(WaitForSingleObject(fence_event, 10000) == WAIT_OBJECT_0);
  CloseHandle(fence_event);
  for (const auto index : {4u, 0u, 2u}) {
    void* bytes = nullptr;
    const D3D12_RANGE read{0, sizeof(std::uint32_t)};
    assert(SUCCEEDED(targets[index]->Map(0, &read, &bytes)));
    assert(*static_cast<const std::uint32_t*>(bytes) == 1234u + index);
    const D3D12_RANGE no_write{};
    targets[index]->Unmap(0, &no_write);
  }
  assert(SUCCEEDED(swapchain->Present(0, 0)));
  {
    std::ofstream out("captures.txt");
    for (const auto index : {4u, 0u, 2u, 1u, 3u, 5u}) {
      out << std::hex << reinterpret_cast<std::uintptr_t>(targets[index].Get()) << '\n';
    }
  }
  assert(wait_for_file(L"done.txt"));
}

#include <d3d12.h>
#include <d3d12sdklayers.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <wrl/client.h>
#include <array>
#include <iostream>
#include <vector>
#include "common.hpp"

using Microsoft::WRL::ComPtr;
namespace transfer = renodx::test::resource_upgrade_transfer;

int main() {
  char mode[128] = {};
  GetEnvironmentVariableA("RENODX_TRANSFER_FORMAT", mode, sizeof(mode));
  const bool explicit_clone = std::string(mode) == "barrier-control";
  ComPtr<ID3D12Debug> debug;
  if (FAILED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug))))
    return transfer::Finish(false, "D3D12 debug layer required");
  debug->EnableDebugLayer();
  ComPtr<ID3D12Debug1> debug1;
  if (FAILED(debug.As(&debug1))) return transfer::Finish(false, "GPU validation required");
  debug1->SetEnableGPUBasedValidation(TRUE);
  ComPtr<IDXGIFactory4> factory;
  ComPtr<ID3D12Device> device;
  if (FAILED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))
      || FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
    return transfer::Finish(false, "device creation failed");
  ComPtr<ID3D12InfoQueue> messages;
  if (FAILED(device.As(&messages))) return transfer::Finish(false, "info queue required");
  auto get_clone = reinterpret_cast<uint64_t (*)(uint64_t)>(GetProcAddress(
      GetModuleHandleW(L"resource_upgrade_barrier_addon.addon64"), "GetTestClone"));
  if (get_clone == nullptr) return transfer::Finish(false, "fixture export missing");

  D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT};
  D3D12_RESOURCE_DESC desc = {};
  desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  desc.Width = 4; desc.Height = 4; desc.DepthOrArraySize = 1; desc.MipLevels = 1;
  desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM; desc.SampleDesc.Count = 1;
  desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  ComPtr<ID3D12Resource> texture;
  if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
      D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&texture))))
    return transfer::Finish(false, "texture creation failed");
  ComPtr<ID3D12DescriptorHeap> rtv;
  D3D12_DESCRIPTOR_HEAP_DESC hd = {.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV, .NumDescriptors = 1};
  if (FAILED(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&rtv)))) return transfer::Finish(false, "RTV heap failed");
  device->CreateRenderTargetView(texture.Get(), nullptr, rtv->GetCPUDescriptorHandleForHeapStart());
  auto* clone = reinterpret_cast<ID3D12Resource*>(get_clone(reinterpret_cast<uint64_t>(texture.Get())));
  if (clone == nullptr || clone == texture.Get()) return transfer::Finish(false, "distinct descriptor clone missing");

  ComPtr<ID3D12DescriptorHeap> srv;
  hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  if (FAILED(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srv)))) return transfer::Finish(false, "SRV heap failed");
  device->CreateShaderResourceView(texture.Get(), nullptr, srv->GetCPUDescriptorHandleForHeapStart());
  desc = {}; desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER; desc.Width = 256;
  desc.Height = 1; desc.DepthOrArraySize = 1; desc.MipLevels = 1; desc.SampleDesc.Count = 1;
  desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR; desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
  ComPtr<ID3D12Resource> output, readback;
  if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
      D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&output)))) return transfer::Finish(false, "output failed");
  heap.Type = D3D12_HEAP_TYPE_READBACK; desc.Flags = D3D12_RESOURCE_FLAG_NONE;
  if (FAILED(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc,
      D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&readback)))) return transfer::Finish(false, "readback failed");

  D3D12_DESCRIPTOR_RANGE range = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0};
  D3D12_ROOT_PARAMETER params[2] = {};
  params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  params[0].DescriptorTable = {1, &range};
  params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
  params[1].Descriptor = {0, 0};
  D3D12_ROOT_SIGNATURE_DESC root_desc = {2, params, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE};
  ComPtr<ID3DBlob> blob, error, shader;
  ComPtr<ID3D12RootSignature> root;
  const char source[] = "Texture2D<float4> t:register(t0); RWStructuredBuffer<float4> o:register(u0); [numthreads(1,1,1)] void main(){o[0]=t.Load(int3(0,0,0));}";
  if (FAILED(D3D12SerializeRootSignature(&root_desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error))
      || FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&root)))
      || FAILED(D3DCompile(source, sizeof(source), nullptr, nullptr, nullptr, "main", "cs_5_0", 0, 0, &shader, &error)))
    return transfer::Finish(false, "shader/root creation failed");
  D3D12_COMPUTE_PIPELINE_STATE_DESC ps = {};
  ps.pRootSignature = root.Get(); ps.CS = {shader->GetBufferPointer(), shader->GetBufferSize()};
  ComPtr<ID3D12PipelineState> pipeline;
  ComPtr<ID3D12CommandQueue> queue;
  ComPtr<ID3D12CommandAllocator> allocator;
  ComPtr<ID3D12GraphicsCommandList> list;
  D3D12_COMMAND_QUEUE_DESC qd = {};
  if (FAILED(device->CreateComputePipelineState(&ps, IID_PPV_ARGS(&pipeline)))
      || FAILED(device->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)))
      || FAILED(device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&allocator)))
      || FAILED(device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocator.Get(), pipeline.Get(), IID_PPV_ARGS(&list))))
    return transfer::Finish(false, "execution creation failed");
  messages->ClearStoredMessages();
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  barrier.Transition = {texture.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                        D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_RENDER_TARGET};
  list->ResourceBarrier(1, &barrier);
  if (explicit_clone) { barrier.Transition.pResource = clone; list->ResourceBarrier(1, &barrier); }
  const float red[4] = {1, 0, 0, 1};
  list->ClearRenderTargetView(rtv->GetCPUDescriptorHandleForHeapStart(), red, 0, nullptr);
  barrier.Transition.pResource = texture.Get();
  barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
  barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
  list->ResourceBarrier(1, &barrier);
  if (explicit_clone) { barrier.Transition.pResource = clone; list->ResourceBarrier(1, &barrier); }
  ID3D12DescriptorHeap* heaps[] = {srv.Get()};
  list->SetDescriptorHeaps(1, heaps); list->SetComputeRootSignature(root.Get());
  list->SetComputeRootDescriptorTable(0, srv->GetGPUDescriptorHandleForHeapStart());
  list->SetComputeRootUnorderedAccessView(1, output->GetGPUVirtualAddress());
  list->Dispatch(1, 1, 1);
  barrier.Transition = {output.Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                        D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE};
  list->ResourceBarrier(1, &barrier);
  list->CopyBufferRegion(readback.Get(), 0, output.Get(), 0, 16);
  if (FAILED(list->Close())) return transfer::Finish(false, "Close failed: invalid recorded state");
  ID3D12CommandList* lists[] = {list.Get()}; queue->ExecuteCommandLists(1, lists);
  ComPtr<ID3D12Fence> fence;
  if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)))) return transfer::Finish(false, "fence failed");
  HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  if (!event || FAILED(queue->Signal(fence.Get(), 1)) || FAILED(fence->SetEventOnCompletion(1, event))
      || WaitForSingleObject(event, 15000) != WAIT_OBJECT_0) return transfer::Finish(false, "retirement failed");
  CloseHandle(event);
  bool invalid = false;
  for (UINT64 i = 0; i < messages->GetNumStoredMessages(); ++i) {
    SIZE_T size = 0; messages->GetMessage(i, nullptr, &size);
    std::vector<unsigned char> bytes(size);
    auto* message = reinterpret_cast<D3D12_MESSAGE*>(bytes.data());
    if (SUCCEEDED(messages->GetMessage(i, message, &size)) && message->Severity <= D3D12_MESSAGE_SEVERITY_ERROR) {
      std::cout << message->pDescription << '\n'; invalid = true;
    }
  }
  float* pixel = nullptr;
  if (FAILED(readback->Map(0, nullptr, reinterpret_cast<void**>(&pixel)))) return transfer::Finish(false, "Map failed");
  const bool red_readback = pixel[0] == 1 && pixel[1] == 0 && pixel[2] == 0 && pixel[3] == 1;
  readback->Unmap(0, nullptr);
  std::cout << "distinct_clone=1 explicit_clone_barriers=" << explicit_clone << " red_readback=" << red_readback << " validation_errors=" << invalid << '\n';
  return transfer::Finish(!invalid && red_readback, "descriptor clone clear -> compute sample -> GPU readback");
}
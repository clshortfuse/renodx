#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <array>
#include <cstdio>

using Microsoft::WRL::ComPtr;

int main() {
  ComPtr<IDXGIFactory4> factory;
  ComPtr<ID3D12Device> device;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
      FAILED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) return 1;

  D3D12_DESCRIPTOR_RANGE range = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 2, 3, 1};
  D3D12_ROOT_PARAMETER params[2] = {};
  params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  params[0].DescriptorTable = {1, &range};
  params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;
  D3D12_ROOT_SIGNATURE_DESC signature_desc = {2, params};
  ComPtr<ID3DBlob> blob, errors;
  ComPtr<ID3D12RootSignature> signature;
  if (FAILED(D3D12SerializeRootSignature(&signature_desc, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &errors)) ||
      FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(&signature)))) return 2;

  constexpr char source[] = "Texture2D<float> tex : register(t2, space3); RWByteAddressBuffer dst : register(u0);"
                            "[numthreads(1,1,1)] void main(){uint w,h; tex.GetDimensions(w,h); dst.Store(0,w);}";
  if (FAILED(D3DCompile(source, sizeof(source) - 1, nullptr, nullptr, nullptr, "main", "cs_5_1", 0, 0,
                        blob.ReleaseAndGetAddressOf(), errors.ReleaseAndGetAddressOf()))) return 3;
  D3D12_COMPUTE_PIPELINE_STATE_DESC pso_desc = {};
  pso_desc.pRootSignature = signature.Get();
  pso_desc.CS = {blob->GetBufferPointer(), blob->GetBufferSize()};
  ComPtr<ID3D12PipelineState> pso;
  if (FAILED(device->CreateComputePipelineState(&pso_desc, IID_PPV_ARGS(&pso)))) return 4;

  D3D12_DESCRIPTOR_HEAP_DESC heap_desc = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE};
  ComPtr<ID3D12DescriptorHeap> heap;
  if (FAILED(device->CreateDescriptorHeap(&heap_desc, IID_PPV_ARGS(&heap)))) return 5;
  const UINT stride = device->GetDescriptorHandleIncrementSize(heap_desc.Type);
  D3D12_HEAP_PROPERTIES props = {.Type = D3D12_HEAP_TYPE_DEFAULT, .CreationNodeMask = 1, .VisibleNodeMask = 1};
  constexpr std::array<UINT, 2> widths = {13, 29};
  std::array<ComPtr<ID3D12Resource>, 2> textures;
  for (UINT i = 0; i < widths.size(); ++i) {
    D3D12_RESOURCE_DESC desc = {.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D, .Width = widths[i], .Height = 1,
                                .DepthOrArraySize = 1, .MipLevels = 1, .Format = DXGI_FORMAT_R32_FLOAT, .SampleDesc = {1, 0}};
    if (FAILED(device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                                               nullptr, IID_PPV_ARGS(&textures[i])))) return 6;
    auto cpu = heap->GetCPUDescriptorHandleForHeapStart();
    cpu.ptr += (2 * i + 1) * stride;
    device->CreateShaderResourceView(textures[i].Get(), nullptr, cpu);
  }
  constexpr UINT result_stride = D3D12_RAW_UAV_SRV_BYTE_ALIGNMENT;
  D3D12_RESOURCE_DESC buffer = {.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER, .Width = 2 * result_stride, .Height = 1, .DepthOrArraySize = 1,
                                .MipLevels = 1, .SampleDesc = {1, 0}, .Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR,
                                .Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS};
  ComPtr<ID3D12Resource> result, readback;
  if (FAILED(device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                                             nullptr, IID_PPV_ARGS(&result)))) return 7;
  props.Type = D3D12_HEAP_TYPE_READBACK;
  buffer.Flags = D3D12_RESOURCE_FLAG_NONE;
  if (FAILED(device->CreateCommittedResource(&props, D3D12_HEAP_FLAG_NONE, &buffer, D3D12_RESOURCE_STATE_COPY_DEST,
                                             nullptr, IID_PPV_ARGS(&readback)))) return 8;
  D3D12_COMMAND_QUEUE_DESC queue_desc = {};
  ComPtr<ID3D12CommandQueue> queue;
  ComPtr<ID3D12CommandAllocator> allocator;
  ComPtr<ID3D12GraphicsCommandList> list;
  if (FAILED(device->CreateCommandQueue(&queue_desc, IID_PPV_ARGS(&queue))) ||
      FAILED(device->CreateCommandAllocator(queue_desc.Type, IID_PPV_ARGS(&allocator))) ||
      FAILED(device->CreateCommandList(0, queue_desc.Type, allocator.Get(), pso.Get(), IID_PPV_ARGS(&list)))) return 9;
  list->SetComputeRootSignature(signature.Get());
  ID3D12DescriptorHeap* heaps[] = {heap.Get()};
  list->SetDescriptorHeaps(1, heaps);
  for (UINT i = 0; i < widths.size(); ++i) {
    auto gpu = heap->GetGPUDescriptorHandleForHeapStart();
    gpu.ptr += 2 * i * stride;
    list->SetComputeRootDescriptorTable(0, gpu);
    list->SetComputeRootUnorderedAccessView(1, result->GetGPUVirtualAddress() + i * result_stride);
    list->Dispatch(1, 1, 1);
  }
  D3D12_RESOURCE_BARRIER barrier = {};
  barrier.Transition = {result.Get(), 0, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE};
  list->ResourceBarrier(1, &barrier);
  list->CopyResource(readback.Get(), result.Get());
  if (FAILED(list->Close())) return 10;
  ID3D12CommandList* lists[] = {list.Get()};
  queue->ExecuteCommandLists(1, lists);
  ComPtr<ID3D12Fence> fence;
  if (FAILED(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence))) ||
      FAILED(queue->Signal(fence.Get(), 1)) || FAILED(fence->SetEventOnCompletion(1, nullptr))) return 11;
  void* mapped = nullptr;
  if (FAILED(readback->Map(0, nullptr, &mapped))) return 12;
  const auto* values = static_cast<const UINT*>(mapped);
  const UINT second = values[result_stride / sizeof(UINT)];
  std::printf("GPU texture widths: %u, %u\n", values[0], second);
  const bool passed = values[0] == widths[0] && second == widths[1];
  readback->Unmap(0, nullptr);
  return passed ? 0 : 13;
}

#pragma once

#include <d3d12.h>
#include <d3d9.h>
#include <d3d11.h>
#include <d3d12compatibility.h>
#include <array>
#include <chrono>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <utility>
#include <nvsdk_ngx_helpers.h>
#include <wrl/client.h>

#include "../../utils/dlss/d3d12_reconstruction.hpp"
#include "../../utils/dlss/frame_generation.hpp"
#include "./shared.h"

namespace hatintime {

struct ReconstructionRecording {
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
  Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commands;
  Microsoft::WRL::ComPtr<ID3D12Fence> fence;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> root;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> depth_pipeline;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> descriptors;
  renodx::utils::dlss::nvngx_host::D3D12Reconstruction dlaa;
  Microsoft::WRL::ComPtr<ID3D12Device> device;
  NVSDK_NGX_Result availability = NVSDK_NGX_Result_FAIL_NotInitialized;
  struct SharedTexture {
    Microsoft::WRL::ComPtr<IDirect3DTexture9> host;
    Microsoft::WRL::ComPtr<ID3D12Resource> modern;
  };
  struct FrameResources {
    IDirect3DDevice9* host_device = nullptr;  // Borrowed while the D3D9 frame resources are alive.
    SharedTexture color, motion, copyback;
    Microsoft::WRL::ComPtr<ID3D12Resource> depth, output;
    Microsoft::WRL::ComPtr<IDirect3DTexture9> resolved;
    Microsoft::WRL::ComPtr<IDirect3DQuery9> ready;
    UINT width = 0, height = 0;
    UINT scene_width = 0, scene_height = 0;
  } frame;
  UINT64 submitted = 0;
  std::optional<uint64_t> captured_frame, last_resolved_frame;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> fg_pipeline, opacity_pipeline;
  struct Slot {
    Microsoft::WRL::ComPtr<ID3D12Resource> depth, motion, hudless, opacity;
    bool opacity_ready = false;
    std::optional<uint32_t> retained_frame;
    renodx::utils::dlss::frame_generation::InputCompletion completion;
  };
  std::array<Slot, 3> slots;
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> presenting_queue;
  size_t next_slot = 0;
  Slot* pending = nullptr;
  reshade::api::device* output_device = nullptr;
  renodx::utils::dlss::temporal::FrameState pending_temporal;

  [[nodiscard]] bool TryShutdown() {
    output_device = nullptr;
    pending = nullptr;
    captured_frame.reset();
    Microsoft::WRL::ComPtr<ID3D12Fence> marker;
    for (const auto& slot : slots) {
      if (!slot.retained_frame) continue;
      const auto& receipt = slot.completion;
      auto* reader = receipt.fence.Get();
      auto target = receipt.value;
      HRESULT hr = S_OK;
      if (!reader) {
        // D3D12 DLSS-G blocks the presenting queue behind its readers. One marker
        // covers all prior Presents for which no SDK receipt was delivered.
        if (marker) continue;
        hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&marker));
        reader = marker.Get();
        target = 1;
        if (SUCCEEDED(hr)) hr = presenting_queue->Signal(reader, target);
      }
      if (SUCCEEDED(hr) && reader->GetCompletedValue() < target) {
        const auto event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!event) {
          hr = HRESULT_FROM_WIN32(GetLastError());
        } else {
          hr = reader->SetEventOnCompletion(target, event);
          if (SUCCEEDED(hr)) {
            const auto wait = WaitForSingleObject(event, 2000);
            if (wait != WAIT_OBJECT_0) hr = HRESULT_FROM_WIN32(wait == WAIT_FAILED ? GetLastError() : wait);
          }
          CloseHandle(event);
        }
      }
      if (FAILED(hr)) {
        if (FAILED(device->GetDeviceRemovedReason())) break;
        renodx::utils::log::e("Hat FG: presentation drain failed for frame ", *slot.retained_frame, " hr=", hr);
        return false;
      }
    }
    const auto result = dlaa.Shutdown();
    if (NVSDK_NGX_FAILED(result)) {
      renodx::utils::log::e("Hat DLAA: NGX shutdown failed: ", static_cast<unsigned int>(result));
    }
    return true;
  }

  ReconstructionRecording() = default;
  ReconstructionRecording(const ReconstructionRecording&) = delete;
  ReconstructionRecording& operator=(const ReconstructionRecording&) = delete;

  [[nodiscard]] HRESULT CaptureFrame(IDirect3DDevice9* host, IDirect3DSurface9* color,
      IDirect3DSurface9* motion, const D3DSURFACE_DESC& scene_desc, UINT width, UINT height, D3D12_SHADER_BYTECODE depth_shader,
      renodx::utils::dlss::nvngx_host::RenderPreset preset, uint64_t frame_index,
      float jitter_x, float jitter_y, bool reset, NVSDK_NGX_Result* evaluation) {
    reset |= !last_resolved_frame || frame_index == 0 || frame_index - 1 != *last_resolved_frame;
    last_resolved_frame.reset();
    captured_frame.reset();
    // A null result requests temporal inputs only. NGX failure must not discard them.
    if (evaluation) *evaluation = availability;
    if (!host || !color || !motion || !width || !height) return E_INVALIDARG;
    const bool reconstruct = evaluation && NVSDK_NGX_SUCCEED(availability);
    if (reconstruct) *evaluation = NVSDK_NGX_Result_FAIL_NotInitialized;
    if (submitted) {
      const auto completed = fence->GetCompletedValue();
      if (completed == UINT64_MAX) return DXGI_ERROR_DEVICE_REMOVED;
      if (completed < submitted) return DXGI_ERROR_WAS_STILL_DRAWING;
    }
    if (frame.host_device != host || frame.width != width || frame.height != height
        || frame.scene_width != scene_desc.Width || frame.scene_height != scene_desc.Height
        || (reconstruct && !frame.resolved)) {
      FrameResources next;
      Microsoft::WRL::ComPtr<ID3D12CompatibilityDevice> compat;
      HRESULT hr = device.As(&compat);
      if (FAILED(hr)) return hr;
      const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT, .CreationNodeMask = 1, .VisibleNodeMask = 1};
      D3D12_RESOURCE_DESC desc = {.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D, .Width = width,
          .Height = height, .DepthOrArraySize = 1, .MipLevels = 1, .Format = DXGI_FORMAT_R16G16B16A16_FLOAT,
          .SampleDesc = {1, 0}, .Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET};
      const D3D11_RESOURCE_FLAGS flags = {.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE,
          .MiscFlags = D3D11_RESOURCE_MISC_SHARED};
      for (auto* pair : {&next.color, &next.motion, &next.copyback}) {
        if (pair == &next.copyback && !reconstruct) continue;
        hr = compat->CreateSharedResource(&heap, D3D12_HEAP_FLAG_SHARED, &desc, D3D12_RESOURCE_STATE_COMMON,
            nullptr, &flags, D3D12_COMPATIBILITY_SHARED_FLAG_NON_NT_HANDLE, nullptr, nullptr, IID_PPV_ARGS(&pair->modern));
        if (FAILED(hr)) return hr;
        HANDLE handle = nullptr;
        hr = compat->ReflectSharedProperties(pair->modern.Get(), D3D12_REFLECT_SHARED_PROPERTY_NON_NT_SHARED_HANDLE, &handle, sizeof(handle));
        if (FAILED(hr)) return hr;
        if (!handle) return E_HANDLE;
        hr = host->CreateTexture(width, height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &pair->host, &handle);
        if (FAILED(hr)) return hr;
      }
      desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
      if (reconstruct) {
        hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&next.output));
        if (FAILED(hr)) return hr;
        hr = host->CreateTexture(scene_desc.Width, scene_desc.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &next.resolved, nullptr);
        if (FAILED(hr)) return hr;
      }
      desc.Format = DXGI_FORMAT_R32_FLOAT;
      hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&next.depth));
      if (FAILED(hr)) return hr;
      hr = host->CreateQuery(D3DQUERYTYPE_EVENT, &next.ready);
      if (FAILED(hr)) return hr;
      next.width = width;
      next.height = height;
      next.scene_width = scene_desc.Width;
      next.scene_height = scene_desc.Height;
      next.host_device = host;
      frame = std::move(next);
      reset = true;
    }
    const RECT active{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    const auto copy = [host](IDirect3DSurface9* source, const RECT* region, IDirect3DTexture9* target) {
      Microsoft::WRL::ComPtr<IDirect3DSurface9> surface;
      HRESULT hr = target->GetSurfaceLevel(0, &surface);
      return FAILED(hr) ? hr : host->StretchRect(source, region, surface.Get(), nullptr, D3DTEXF_NONE);
    };
    HRESULT hr = copy(color, &active, frame.color.host.Get());
    if (FAILED(hr)) return hr;
    hr = copy(motion, &active, frame.motion.host.Get());
    if (FAILED(hr)) return hr;
    if (reconstruct && (width != scene_desc.Width || height != scene_desc.Height)) {
      hr = copy(color, nullptr, frame.resolved.Get());
      if (FAILED(hr)) return hr;
    }
    hr = WaitForHost();
    if (FAILED(hr)) return hr;
    hr = Begin(depth_shader);
    if (FAILED(hr)) return hr;
    constexpr auto readable = D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
    Transition(frame.color.modern.Get(), D3D12_RESOURCE_STATE_COMMON, readable);
    Transition(frame.depth.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    auto descriptor = descriptors->GetCPUDescriptorHandleForHeapStart();
    device->CreateShaderResourceView(frame.color.modern.Get(), nullptr, descriptor);
    const auto stride = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    descriptor.ptr += stride;
    device->CreateShaderResourceView(frame.motion.modern.Get(), nullptr, descriptor);
    descriptor.ptr += stride;
    device->CreateUnorderedAccessView(frame.depth.Get(), nullptr, nullptr, descriptor);
    descriptor.ptr += stride;
    device->CreateUnorderedAccessView(frame.depth.Get(), nullptr, nullptr, descriptor);
    commands->SetDescriptorHeaps(1, descriptors.GetAddressOf());
    commands->SetComputeRootSignature(root.Get());
    commands->SetPipelineState(depth_pipeline.Get());
    commands->SetComputeRootDescriptorTable(0, descriptors->GetGPUDescriptorHandleForHeapStart());
    commands->Dispatch((width + 7u) / 8u, (height + 7u) / 8u, 1);
    if (reconstruct) {
      *evaluation = dlaa.TryPrepare(commands.Get(), width, height, frame.color.modern->GetDesc().Format, preset);
    }
    if (reconstruct && NVSDK_NGX_SUCCEED(*evaluation)) {
      Transition(frame.depth.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, readable);
      Transition(frame.motion.modern.Get(), D3D12_RESOURCE_STATE_COMMON, readable);
      *evaluation = dlaa.TryEvaluate(commands.Get(), frame.color.modern.Get(), frame.depth.Get(), frame.motion.modern.Get(),
                                     frame.output.Get(), jitter_x, jitter_y, 1.f, reset);
      Transition(frame.motion.modern.Get(), readable, D3D12_RESOURCE_STATE_COMMON);
      Transition(frame.depth.Get(), readable, D3D12_RESOURCE_STATE_COMMON);
    } else {
      Transition(frame.depth.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COMMON);
    }
    Transition(frame.color.modern.Get(), readable, D3D12_RESOURCE_STATE_COMMON);
    if (reconstruct && NVSDK_NGX_SUCCEED(*evaluation)) {
      Transition(frame.output.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
      Transition(frame.copyback.modern.Get(), D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
      commands->CopyResource(frame.copyback.modern.Get(), frame.output.Get());
      Transition(frame.copyback.modern.Get(), D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COMMON);
      Transition(frame.output.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    }
    hr = SubmitAndWait();
    if (FAILED(hr)) return hr;
    captured_frame = frame_index;
    if (!reconstruct || NVSDK_NGX_FAILED(*evaluation)) return S_FALSE;
    Microsoft::WRL::ComPtr<IDirect3DSurface9> source, destination;
    hr = frame.copyback.host->GetSurfaceLevel(0, &source);
    if (FAILED(hr)) return hr;
    hr = frame.resolved->GetSurfaceLevel(0, &destination);
    if (FAILED(hr)) return hr;
    hr = host->StretchRect(source.Get(), nullptr, destination.Get(), &active, D3DTEXF_NONE);
    if (SUCCEEDED(hr)) last_resolved_frame = frame_index;
    return hr;
  }

  [[nodiscard]] HRESULT WaitForHost() {
    HRESULT hr = frame.ready->Issue(D3DISSUE_END);
    if (FAILED(hr)) return hr;
    // Give the input copies half a 60 Hz frame; otherwise keep the game draw.
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);
    while ((hr = frame.ready->GetData(nullptr, 0, D3DGETDATA_FLUSH)) == S_FALSE) {
      if (std::chrono::steady_clock::now() >= deadline) return HRESULT_FROM_WIN32(WAIT_TIMEOUT);
      SwitchToThread();
    }
    return hr;
  }

  [[nodiscard]] HRESULT SubmitAndWait() {
    HRESULT hr = commands->Close();
    if (FAILED(hr)) return hr;
    ID3D12CommandList* lists[] = {commands.Get()};
    queue->ExecuteCommandLists(1, lists);
    hr = queue->Signal(fence.Get(), ++submitted);
    if (FAILED(hr)) return hr;
    hr = fence->SetEventOnCompletion(submitted, nullptr);
    if (FAILED(hr)) return hr;
    const auto completed = fence->GetCompletedValue();
    if (completed == UINT64_MAX) return DXGI_ERROR_DEVICE_REMOVED;
    if (completed < submitted) return E_UNEXPECTED;
    return S_OK;
  }

  void Transition(ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    const D3D12_RESOURCE_BARRIER barrier = {
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after}};
    commands->ResourceBarrier(1, &barrier);
  }

  [[nodiscard]] HRESULT CaptureHudless(IDirect3DDevice9* host, const renodx::utils::dlss::temporal::FrameState& temporal,
                                       const ShaderInjectData& injection, D3D12_SHADER_BYTECODE shader) {
    if (host != frame.host_device || captured_frame != temporal.frame_index) return S_FALSE;
    captured_frame.reset();
    Slot* selected = nullptr;
    for (size_t offset = 0; offset < slots.size(); ++offset) {
      const size_t index = (next_slot + offset) % slots.size();
      auto& slot = slots[index];
      if (slot.retained_frame) {
        if (!slot.completion.fence) continue;
        const auto completed = slot.completion.fence->GetCompletedValue();
        if (completed == UINT64_MAX) return DXGI_ERROR_DEVICE_REMOVED;
        if (completed < slot.completion.value) continue;
        slot.retained_frame.reset();
        slot.completion = {};
      }
      selected = &slot;
      next_slot = (index + 1) % slots.size();
      break;
    }
    if (!selected) return S_FALSE;
    auto& slot = *selected;
    Microsoft::WRL::ComPtr<IDirect3DSurface9> source, destination;
    HRESULT hr = host->GetRenderTarget(0, &source);
    if (FAILED(hr)) return hr;
    D3DSURFACE_DESC desc{};
    hr = source->GetDesc(&desc);
    if (FAILED(hr)) return hr;
    if (desc.Width != frame.width || desc.Height != frame.height || desc.Format != D3DFMT_A16B16G16R16F) return S_FALSE;
    // The motion pass retired all reads of the shared scene texture. Reuse it before the first HUD draw.
    hr = frame.color.host->GetSurfaceLevel(0, &destination);
    if (FAILED(hr)) return hr;
    hr = host->StretchRect(source.Get(), nullptr, destination.Get(), nullptr, D3DTEXF_NONE);
    if (FAILED(hr)) return hr;
    hr = WaitForHost();
    if (FAILED(hr)) return hr;
    if (!fg_pipeline) {
      const D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline = {.pRootSignature = root.Get(), .CS = shader};
      hr = device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(&fg_pipeline));
      if (FAILED(hr)) return hr;
    }
    if (!slot.hudless || slot.hudless->GetDesc().Width != frame.width || slot.hudless->GetDesc().Height != frame.height) {
      Slot next;
      const D3D12_HEAP_PROPERTIES heap = {.Type = D3D12_HEAP_TYPE_DEFAULT, .CreationNodeMask = 1, .VisibleNodeMask = 1};
      auto texture = frame.depth->GetDesc();
      const auto create = [&](DXGI_FORMAT target_format, ID3D12Resource** target) {
        texture.Format = target_format;
        return device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &texture, D3D12_RESOURCE_STATE_COMMON,
                                                nullptr, IID_PPV_ARGS(target));
      };
      hr = create(DXGI_FORMAT_R32_FLOAT, &next.depth);
      if (FAILED(hr)) return hr;
      hr = create(DXGI_FORMAT_R16G16_FLOAT, &next.motion);
      if (FAILED(hr)) return hr;
      hr = create(DXGI_FORMAT_R10G10B10A2_UNORM, &next.hudless);
      if (FAILED(hr)) return hr;
      slot = std::move(next);
    }
    hr = Begin({});
    if (FAILED(hr)) return hr;
    constexpr auto common = D3D12_RESOURCE_STATE_COMMON;
    constexpr auto readable = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
    constexpr auto writable = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    Transition(frame.depth.Get(), common, D3D12_RESOURCE_STATE_COPY_SOURCE);
    Transition(slot.depth.Get(), common, D3D12_RESOURCE_STATE_COPY_DEST);
    commands->CopyResource(slot.depth.Get(), frame.depth.Get());
    Transition(slot.depth.Get(), D3D12_RESOURCE_STATE_COPY_DEST, common);
    Transition(frame.depth.Get(), D3D12_RESOURCE_STATE_COPY_SOURCE, common);
    auto descriptor = descriptors->GetCPUDescriptorHandleForHeapStart();
    const auto stride = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    for (auto* input : {frame.color.modern.Get(), frame.motion.modern.Get()}) {
      Transition(input, common, readable);
      device->CreateShaderResourceView(input, nullptr, descriptor);
      descriptor.ptr += stride;
    }
    for (auto* output : {slot.hudless.Get(), slot.motion.Get()}) {
      Transition(output, common, writable);
      device->CreateUnorderedAccessView(output, nullptr, nullptr, descriptor);
      descriptor.ptr += stride;
    }
    commands->SetDescriptorHeaps(1, descriptors.GetAddressOf());
    commands->SetComputeRootSignature(root.Get());
    commands->SetPipelineState(fg_pipeline.Get());
    commands->SetComputeRootDescriptorTable(0, descriptors->GetGPUDescriptorHandleForHeapStart());
    commands->SetComputeRoot32BitConstants(1, sizeof(injection) / sizeof(float), &injection, 0);
    commands->Dispatch((frame.width + 7u) / 8u, (frame.height + 7u) / 8u, 1);
    Transition(slot.motion.Get(), writable, common);
    Transition(slot.hudless.Get(), writable, common);
    Transition(frame.motion.modern.Get(), readable, common);
    Transition(frame.color.modern.Get(), readable, common);
    hr = SubmitAndWait();
    if (FAILED(hr)) return hr;
    slot.opacity_ready = false;
    pending_temporal = temporal;
    pending = selected;
    return S_OK;
  }

  [[nodiscard]] NVSDK_NGX_Result Initialize(ID3D12Device* source, const wchar_t* data_path) {
    if (device) return device.Get() == source ? availability : NVSDK_NGX_Result_FAIL_InvalidParameter;
    device = source;
    availability = dlaa.TryInitialize(source, "fe7504e1-1c36-4db2-b6e7-f4dc77696c91", "UE3-HatInTime", data_path);
    return availability;
  }

  [[nodiscard]] HRESULT Begin(D3D12_SHADER_BYTECODE depth_shader) {
    if (!commands) {
      const D3D12_DESCRIPTOR_RANGE ranges[] = {
          {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 2, 0, 0, 0},
          {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 2, 0, 0, 2}};
      const D3D12_ROOT_PARAMETER parameters[] = {
          {.ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE, .DescriptorTable = {2, ranges}},
          {.ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS, .Constants = {13, 50, sizeof(ShaderInjectData) / sizeof(float)}}};
      const D3D12_ROOT_SIGNATURE_DESC signature = {.NumParameters = 2, .pParameters = parameters};
      Microsoft::WRL::ComPtr<ID3DBlob> blob;
      HRESULT hr = D3D12SerializeRootSignature(&signature, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr);
      if (FAILED(hr)) return hr;
      hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(root.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      const D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline = {.pRootSignature = root.Get(), .CS = depth_shader};
      hr = device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(depth_pipeline.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      const D3D12_DESCRIPTOR_HEAP_DESC heap = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 4, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE};
      hr = device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(descriptors.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      const D3D12_COMMAND_QUEUE_DESC desc = {.Type = D3D12_COMMAND_LIST_TYPE_DIRECT};
      hr = device->CreateCommandQueue(&desc, IID_PPV_ARGS(queue.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      hr = device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      hr = device->CreateCommandAllocator(desc.Type, IID_PPV_ARGS(allocator.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      return device->CreateCommandList(0, desc.Type, allocator.Get(), nullptr, IID_PPV_ARGS(&commands));
    }
    const auto completed = fence->GetCompletedValue();
    if (completed == UINT64_MAX) return DXGI_ERROR_DEVICE_REMOVED;
    if (completed < submitted) return DXGI_ERROR_WAS_STILL_DRAWING;
    const HRESULT hr = allocator->Reset();
    if (FAILED(hr)) return hr;
    return commands->Reset(allocator.Get(), nullptr);
  }
};

}  // namespace hatintime

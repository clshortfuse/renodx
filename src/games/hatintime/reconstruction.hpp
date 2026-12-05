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

namespace hatintime {

struct ReconstructionRecording {
  Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
  Microsoft::WRL::ComPtr<ID3D12CommandAllocator> allocator;
  Microsoft::WRL::ComPtr<ID3D12GraphicsCommandList> commands;
  Microsoft::WRL::ComPtr<ID3D12Fence> fence;
  Microsoft::WRL::ComPtr<ID3D12RootSignature> depth_root;
  Microsoft::WRL::ComPtr<ID3D12PipelineState> depth_pipeline;
  Microsoft::WRL::ComPtr<ID3D12DescriptorHeap> depth_descriptors;
  NVSDK_NGX_Handle* feature = nullptr;
  Microsoft::WRL::ComPtr<ID3D12Device> device;
  NVSDK_NGX_Parameter* parameters = nullptr;
  NVSDK_NGX_Result availability = NVSDK_NGX_Result_FAIL_NotInitialized;
  bool initialized = false;
  unsigned int feature_width = 0, feature_height = 0, feature_model = 0;
  DXGI_FORMAT feature_format = DXGI_FORMAT_UNKNOWN;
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
  std::optional<uint64_t> last_resolved_frame;

  ReconstructionRecording() = default;
  ReconstructionRecording(const ReconstructionRecording&) = delete;
  ReconstructionRecording& operator=(const ReconstructionRecording&) = delete;

  [[nodiscard]] HRESULT EvaluateFrame(IDirect3DDevice9* host, IDirect3DSurface9* color,
      IDirect3DSurface9* motion, const D3DSURFACE_DESC& scene_desc, UINT width, UINT height, D3D12_SHADER_BYTECODE depth_shader,
      unsigned int model_index, uint64_t frame_index, float jitter_x, float jitter_y, bool reset, NVSDK_NGX_Result* evaluation) {
    constexpr std::array models = {NVSDK_NGX_DLSS_Hint_Render_Preset_Default, NVSDK_NGX_DLSS_Hint_Render_Preset_J,
                                   NVSDK_NGX_DLSS_Hint_Render_Preset_K, NVSDK_NGX_DLSS_Hint_Render_Preset_L, NVSDK_NGX_DLSS_Hint_Render_Preset_M};
    reset |= !last_resolved_frame || frame_index == 0 || frame_index - 1 != *last_resolved_frame;
    last_resolved_frame.reset();
    if (!evaluation) return E_POINTER;
    *evaluation = availability;
    if (NVSDK_NGX_FAILED(availability)) return E_FAIL;
    *evaluation = NVSDK_NGX_Result_FAIL_InvalidParameter;
    if (!host || !color || !motion || !width || !height || model_index >= models.size()) return E_INVALIDARG;
    *evaluation = NVSDK_NGX_Result_FAIL_NotInitialized;
    if (submitted) {
      const auto completed = fence->GetCompletedValue();
      if (completed == UINT64_MAX) return DXGI_ERROR_DEVICE_REMOVED;
      if (completed < submitted) return DXGI_ERROR_WAS_STILL_DRAWING;
    }
    if (frame.host_device != host || frame.width != width || frame.height != height
        || frame.scene_width != scene_desc.Width || frame.scene_height != scene_desc.Height) {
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
      hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&next.output));
      if (FAILED(hr)) return hr;
      desc.Format = DXGI_FORMAT_R32_FLOAT;
      hr = device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr, IID_PPV_ARGS(&next.depth));
      if (FAILED(hr)) return hr;
      hr = host->CreateTexture(scene_desc.Width, scene_desc.Height, 1, D3DUSAGE_RENDERTARGET, D3DFMT_A16B16G16R16F, D3DPOOL_DEFAULT, &next.resolved, nullptr);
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
    if (width != scene_desc.Width || height != scene_desc.Height) {
      hr = copy(color, nullptr, frame.resolved.Get());
      if (FAILED(hr)) return hr;
    }
    hr = frame.ready->Issue(D3DISSUE_END);
    if (FAILED(hr)) return hr;
    // Give the input copies half a 60 Hz frame; otherwise keep the game draw.
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(8);
    while ((hr = frame.ready->GetData(nullptr, 0, D3DGETDATA_FLUSH)) == S_FALSE) {
      if (std::chrono::steady_clock::now() >= deadline) return HRESULT_FROM_WIN32(WAIT_TIMEOUT);
      SwitchToThread();
    }
    if (FAILED(hr)) return hr;
    hr = Begin(depth_shader);
    if (FAILED(hr)) return hr;
    *evaluation = RecordDlaa(models[model_index], frame.color.modern.Get(), frame.depth.Get(), frame.motion.modern.Get(),
        frame.output.Get(), frame.copyback.modern.Get(), width, height, jitter_x, jitter_y, reset);
    hr = SubmitAndResolve(*evaluation, host, frame.copyback.host.Get(), frame.resolved.Get(), active);
    if (SUCCEEDED(hr)) last_resolved_frame = frame_index;
    return hr;
  }

  [[nodiscard]] NVSDK_NGX_Result Initialize(ID3D12Device* source, const wchar_t* data_path) {
    if (device) return device.Get() == source ? availability : NVSDK_NGX_Result_FAIL_InvalidParameter;
    device = source;
    availability = NVSDK_NGX_D3D12_Init_with_ProjectID("fe7504e1-1c36-4db2-b6e7-f4dc77696c91",
        NVSDK_NGX_ENGINE_TYPE_CUSTOM, "UE3-HatInTime", data_path, source);
    if (NVSDK_NGX_FAILED(availability)) return availability;
    initialized = true;
    availability = NVSDK_NGX_D3D12_GetCapabilityParameters(&parameters);
    if (NVSDK_NGX_FAILED(availability)) return availability;
    int supported = 0;
    availability = parameters->Get(NVSDK_NGX_Parameter_SuperSampling_Available, &supported);
    if (NVSDK_NGX_SUCCEED(availability) && !supported) availability = NVSDK_NGX_Result_FAIL_FeatureNotSupported;
    return availability;
  }

  // Retirement must be established before destroying this device-scoped owner.
  [[nodiscard]] NVSDK_NGX_Result Shutdown() {
    auto result = ReleaseFeature();
    if (NVSDK_NGX_FAILED(result)) return result;
    if (parameters) {
      result = NVSDK_NGX_D3D12_DestroyParameters(parameters);
      if (NVSDK_NGX_FAILED(result)) return result;
      parameters = nullptr;
    }
    if (initialized) {
      result = NVSDK_NGX_D3D12_Shutdown1(device.Get());
      if (NVSDK_NGX_FAILED(result)) return result;
      initialized = false;
    }
    return result;
  }

  [[nodiscard]] NVSDK_NGX_Result ReleaseFeature() {
    if (!feature) return NVSDK_NGX_Result_Success;
    const auto result = NVSDK_NGX_D3D12_ReleaseFeature(feature);
    if (NVSDK_NGX_SUCCEED(result)) feature = nullptr;
    return result;
  }

  [[nodiscard]] HRESULT Begin(D3D12_SHADER_BYTECODE depth_shader) {
    if (!commands) {
      const D3D12_DESCRIPTOR_RANGE ranges[] = {
          {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0},
          {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, 1}};
      const D3D12_ROOT_PARAMETER table = {
          .ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE,
          .DescriptorTable = {2, ranges}, .ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL};
      const D3D12_ROOT_SIGNATURE_DESC signature = {.NumParameters = 1, .pParameters = &table};
      Microsoft::WRL::ComPtr<ID3DBlob> blob;
      HRESULT hr = D3D12SerializeRootSignature(&signature, D3D_ROOT_SIGNATURE_VERSION_1, &blob, nullptr);
      if (FAILED(hr)) return hr;
      hr = device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(), IID_PPV_ARGS(depth_root.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      const D3D12_COMPUTE_PIPELINE_STATE_DESC pipeline = {.pRootSignature = depth_root.Get(), .CS = depth_shader};
      hr = device->CreateComputePipelineState(&pipeline, IID_PPV_ARGS(depth_pipeline.ReleaseAndGetAddressOf()));
      if (FAILED(hr)) return hr;
      const D3D12_DESCRIPTOR_HEAP_DESC heap = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, 2, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE};
      hr = device->CreateDescriptorHeap(&heap, IID_PPV_ARGS(depth_descriptors.ReleaseAndGetAddressOf()));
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

  [[nodiscard]] HRESULT SubmitAndResolve(NVSDK_NGX_Result evaluation, IDirect3DDevice9* host,
                                        IDirect3DTexture9* shared, IDirect3DTexture9* resolved, const RECT& active) {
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
    if (NVSDK_NGX_FAILED(evaluation)) return E_FAIL;
    Microsoft::WRL::ComPtr<IDirect3DSurface9> source, destination;
    hr = shared->GetSurfaceLevel(0, &source);
    if (FAILED(hr)) return hr;
    hr = resolved->GetSurfaceLevel(0, &destination);
    if (FAILED(hr)) return hr;
    return host->StretchRect(source.Get(), nullptr, destination.Get(), &active, D3DTEXF_NONE);
  }

  [[nodiscard]] NVSDK_NGX_Result RecordDlaa(
    unsigned int model,
    ID3D12Resource* color, ID3D12Resource* depth, ID3D12Resource* pixel_motion,
    ID3D12Resource* output, ID3D12Resource* shared_output,
    unsigned int width, unsigned int height, float jitter_x, float jitter_y, bool reset) {
  const auto format = color->GetDesc().Format;
  if (!feature || width != feature_width || height != feature_height || model != feature_model || format != feature_format) {
    auto result = ReleaseFeature();
    if (NVSDK_NGX_FAILED(result)) return result;
    NVSDK_NGX_DLSS_Create_Params config = {};
    config.Feature.InWidth = config.Feature.InTargetWidth = width;
    config.Feature.InHeight = config.Feature.InTargetHeight = height;
    config.Feature.InPerfQualityValue = NVSDK_NGX_PerfQuality_Value_DLAA;
    config.InFeatureCreateFlags = NVSDK_NGX_DLSS_Feature_Flags_IsHDR
                                | NVSDK_NGX_DLSS_Feature_Flags_AutoExposure
                                | NVSDK_NGX_DLSS_Feature_Flags_DepthInverted;
    parameters->Set(NVSDK_NGX_Parameter_DLSS_Hint_Render_Preset_DLAA, model);
    result = NGX_D3D12_CREATE_DLSS_EXT(commands.Get(), 1, 1, &feature, parameters, &config);
    if (NVSDK_NGX_FAILED(result)) return result;
    feature_width = width;
    feature_height = height;
    feature_model = model;
    feature_format = format;
    reset = true;
  }
  const auto transition = [this](ID3D12Resource* resource, D3D12_RESOURCE_STATES before, D3D12_RESOURCE_STATES after) {
    const D3D12_RESOURCE_BARRIER barrier = {
        .Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION,
        .Transition = {resource, D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES, before, after}};
    commands->ResourceBarrier(1, &barrier);
  };
  constexpr auto readable = D3D12_RESOURCE_STATE_ALL_SHADER_RESOURCE;
  transition(color, D3D12_RESOURCE_STATE_COMMON, readable);
  transition(pixel_motion, D3D12_RESOURCE_STATE_COMMON, readable);
  auto descriptor = depth_descriptors->GetCPUDescriptorHandleForHeapStart();
  device->CreateShaderResourceView(color, nullptr, descriptor);
  descriptor.ptr += device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  device->CreateUnorderedAccessView(depth, nullptr, nullptr, descriptor);
  commands->SetDescriptorHeaps(1, depth_descriptors.GetAddressOf());
  commands->SetComputeRootSignature(depth_root.Get());
  commands->SetPipelineState(depth_pipeline.Get());
  // One table: the shared color SRV (t0), followed by the private depth UAV (u0).
  commands->SetComputeRootDescriptorTable(0, depth_descriptors->GetGPUDescriptorHandleForHeapStart());
  commands->Dispatch((width + 7u) / 8u, (height + 7u) / 8u, 1);
  transition(depth, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, readable);
  NVSDK_NGX_D3D12_DLSS_Eval_Params eval = {};
  eval.Feature.pInColor = color;
  eval.Feature.pInOutput = output;
  eval.pInDepth = depth;
  eval.pInMotionVectors = pixel_motion;
  eval.InRenderSubrectDimensions = {width, height};
  eval.InJitterOffsetX = jitter_x;
  eval.InJitterOffsetY = jitter_y;
  eval.InMVScaleX = 1.f;
  eval.InMVScaleY = 1.f;
  eval.InPreExposure = 1.f;
  eval.InExposureScale = 1.f;
  eval.InReset = reset;
  const auto result = NGX_D3D12_EVALUATE_DLSS_EXT(commands.Get(), feature, parameters, &eval);
  if (NVSDK_NGX_SUCCEED(result)) {
    transition(output, D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_SOURCE);
    transition(shared_output, D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
    commands->CopyResource(shared_output, output);
    transition(shared_output, D3D12_RESOURCE_STATE_COPY_DEST, D3D12_RESOURCE_STATE_COMMON);
    transition(output, D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
  }
  transition(depth, readable, D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
  transition(pixel_motion, readable, D3D12_RESOURCE_STATE_COMMON);
  transition(color, readable, D3D12_RESOURCE_STATE_COMMON);
  return result;
  }
};

}  // namespace hatintime

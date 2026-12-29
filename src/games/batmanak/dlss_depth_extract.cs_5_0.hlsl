Texture2D<float> source_depth : register(t0);
RWTexture2D<float> output_depth : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 dispatch_thread_id : SV_DispatchThreadID) {
  uint width;
  uint height;
  output_depth.GetDimensions(width, height);
  if (dispatch_thread_id.x >= width || dispatch_thread_id.y >= height) return;

  // CUSTOM: Preserve Batman's forward device-depth value in a format that can
  // be shared from native D3D11 to the addon-owned D3D12 proxy.
  output_depth[dispatch_thread_id.xy] =
      source_depth.Load(int3(dispatch_thread_id.xy, 0));
}

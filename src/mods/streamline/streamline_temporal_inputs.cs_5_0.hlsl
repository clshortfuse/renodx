// Temporal and color/UI inputs can have different raster orientations.
Texture2D<float> native_depth : register(t0);
Texture2D<float2> native_motion : register(t1);
Texture2D<float4> coverage_source : register(t2);
Texture2D<float4> hudless_source : register(t3);
RWTexture2D<float> device_depth : register(u0);
RWTexture2D<float2> pixel_motion : register(u1);
RWTexture2D<float> coverage_output : register(u2);
RWTexture2D<float4> hudless_output : register(u3);
cbuffer InputConstants : register(b0) {
  float2 motion_scale;
  uint reflect_y;
  uint has_coverage;
  uint reflect_color_y;
};

[numthreads(8, 8, 1)]
void main(uint3 thread_id : SV_DispatchThreadID) {
  uint width, height;
  device_depth.GetDimensions(width, height);
  if (thread_id.x >= width || thread_id.y >= height) return;
  uint2 pixel = uint2(thread_id.x, reflect_y != 0u ? height - 1u - thread_id.y : thread_id.y);
  device_depth[thread_id.xy] = native_depth[pixel];
  pixel_motion[thread_id.xy] = native_motion[pixel] * motion_scale;
  uint2 color_pixel = uint2(thread_id.x, reflect_color_y != 0u ? height - 1u - thread_id.y : thread_id.y);
  if (has_coverage != 0u) {
    coverage_output[thread_id.xy] = saturate(coverage_source[color_pixel].a);
  }
  hudless_output[thread_id.xy] = hudless_source[color_pixel];
}

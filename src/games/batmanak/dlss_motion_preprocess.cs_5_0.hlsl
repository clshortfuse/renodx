cbuffer MotionConstants : register(b0) {
  uint2 render_size;
  float2 jitter_pixels;
};

Texture2D<float2> source_motion : register(t0);
RWTexture2D<float2> output_motion : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 dispatch_thread_id : SV_DispatchThreadID) {
  if (any(dispatch_thread_id.xy >= render_size)) return;

  const float2 native_motion = source_motion.Load(int3(dispatch_thread_id.xy, 0));
  // Exact zero marks pixels where Batman did not write velocity.
  output_motion[dispatch_thread_id.xy] = any(native_motion != 0.f)
      ? native_motion * float2(render_size) + jitter_pixels
      : float2(0.f, 0.f);
}

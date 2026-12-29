Texture2D<float> adaptation_divisor : register(t0);
RWTexture2D<float> exposure_scale : register(u0);

[numthreads(1, 1, 1)]
void main(uint3 dispatch_thread_id : SV_DispatchThreadID) {
  const float divisor = adaptation_divisor.Load(int3(0, 0, 0));
  // The destination is R16_FLOAT; keep a zero or tiny divisor from producing infinity.
  exposure_scale[dispatch_thread_id.xy] = rcp(max(divisor, 1.f / 65504.f));
}

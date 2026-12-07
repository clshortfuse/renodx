Texture2D<float4> coverage : register(t0);
RWTexture2D<float> ui_alpha : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 thread_id : SV_DispatchThreadID) {
  uint width, height;
  ui_alpha.GetDimensions(width, height);
  if (thread_id.x >= width || thread_id.y >= height) return;
  float alpha = coverage.Load(int3(thread_id.xy, 0)).a;
#ifdef RENODX_UI_RETAINED_BACKGROUND
  alpha = 1.f - alpha;
#endif
  ui_alpha[thread_id.xy] = alpha;
}

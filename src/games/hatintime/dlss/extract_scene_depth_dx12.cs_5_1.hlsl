Texture2D<float4> scene_color : register(t0);
RWTexture2D<float> device_depth : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID) {
  uint2 extent;
  device_depth.GetDimensions(extent.x, extent.y);
  if (all(id.xy < extent)) {
    device_depth[id.xy] = scene_color.Load(int3(id.xy, 0)).a;
  }
}

Texture2D<float4> ngx_output : register(t0);
Texture2D<float4> vanilla_taa_output : register(t1);
RWTexture2D<float4> composed_output : register(u0);

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID) {
  uint2 size;
  composed_output.GetDimensions(size.x, size.y);
  if (any(id.xy >= size)) return;

  composed_output[id.xy] = float4(ngx_output[id.xy].rgb, vanilla_taa_output[id.xy].a);
}

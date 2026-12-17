#include "../shared.h"

Texture2D<float4> hudless : register(t0);
Texture2D<float4> dense_motion : register(t1);
RWTexture2D<float4> encoded : register(u0);
RWTexture2D<float2> motion : register(u1);

[numthreads(8, 8, 1)]
void main(uint3 id : SV_DispatchThreadID) {
  uint2 extent;
  encoded.GetDimensions(extent.x, extent.y);
  if (any(id.xy >= extent)) return;
  encoded[id.xy] = renodx::draw::SwapChainPass(hudless.Load(int3(id.xy, 0)));
  motion[id.xy] = dense_motion.Load(int3(id.xy, 0)).xy;
}

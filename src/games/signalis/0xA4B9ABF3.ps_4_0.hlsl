#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);




void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : COLOR0,
  float2 v2 : TEXCOORD0,
  float4 v3 : TEXCOORD1,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2;

  r0.xy = v3.xy / v3.ww;
  r0.xy = float2(1.0,1.0) + r0.xy;
  r0.x = 0.5 * r0.x;
  r0.z = -r0.y * 0.5 + 1.0;
  r0.xyzw = t1.Sample(s1_s, r0.xz).xyzw;
  r1.xyzw = t0.Sample(s0_s, v2.xy).xyzw;
  r2.xyz = r1.xyz * v1.xyz + float3(-0.5,-0.5,-0.5);
  r1.xyzw = v1.xyzw * r1.xyzw;
  r2.xyz = r2.xyz * float3(2.0,2.0,2.0) + r0.xyz;
  r0.xyz = r1.xyz * float3(2.0,2.0,2.0) + r0.xyz;
  r0.xyz = float3(-1.0,-1.0,-1.0) + r0.xyz;
  r1.xyz = asfloat(cmp(float3(0.5,0.5,0.5) < r1.xyz) ? ~0u : 0u);
  o0.w = saturate(r1.w);
  o0.xyz = max(0.f, asfloatbits(asuint(r1.xyz) ? asuint(r2.xyz) : asuint(r0.xyz)));
}

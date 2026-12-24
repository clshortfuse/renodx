Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb0 : register(b0)
{
  float4 cb0[13];
}




void main(
  float4 v0 : SV_POSITION0,
  float2 in_v1_xy : TEXCOORD0,
  float2 in_v1_zw : TEXCOORD1,
  float2 in_v2_xy : TEXCOORD2,
  float2 in_v2_zw : TEXCOORD3,
  out float4 o0 : SV_Target0)
{
  float4 v1 = 0;
  v1.xy = in_v1_xy;
  v1.zw = in_v1_zw;
  float4 v2 = 0;
  v2.xy = in_v2_xy;
  v2.zw = in_v2_zw;
  float4 r0,r1,r2;

  r0.xyzw = t0.Sample(s1_s, v1.xy).xyzw;
  r1.xyzw = t1.Sample(s0_s, v1.zw).xyzw;
  r0.xyz = r1.zxy * r0.xxx;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r0.xyz);
  r1.xyz = r0.xyz * float3(0.305306017,0.305306017,0.305306017) + float3(0.682171106,0.682171106,0.682171106);
  r1.xyz = r0.xyz * r1.xyz + float3(0.0125228781,0.0125228781,0.0125228781);
  r0.xyz = r1.xyz * r0.xyz;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r0.xyz);
  r0.xyz = cb0[12].www * r0.xyz;
  r0.xyz = r0.xyz * float3(5.55555582,5.55555582,5.55555582) + float3(0.0479959995,0.0479959995,0.0479959995);
  r0.xyz = log2(r0.xyz);
  r0.xyz = saturate(r0.xyz * float3(0.0734997839,0.0734997839,0.0734997839) + float3(0.386036009,0.386036009,0.386036009));
  r0.yzw = cb0[12].zzz * r0.xyz;
  r1.xy = float2(0.5,0.5) * cb0[12].xy;
  r1.yz = r0.zw * cb0[12].xy + r1.xy;
  r0.y = floor(r0.y);
  r1.x = r0.y * cb0[12].y + r1.y;
  r0.x = r0.x * cb0[12].z + -r0.y;
  r2.x = cb0[12].y;
  r2.y = 0.0;
  r0.yz = r2.xy + r1.xz;
  r1.xyzw = t2.Sample(s2_s, r1.xz).xyzw;
  r2.xyzw = t2.Sample(s2_s, r0.yz).xyzw;
  r0.yzw = r2.xyz + -r1.xyz;
  r0.xyz = saturate(r0.xxx * r0.yzw + r1.xyz);
  r0.xyz = log2(r0.xyz);
  r0.xyz = float3(0.416666657,0.416666657,0.416666657) * r0.xyz;
  r0.xyz = exp2(r0.xyz);
  r0.xyz = r0.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  o0.xyz = max(float3(0.0,0.0,0.0), r0.xyz);
  o0.w = 1.0;
}

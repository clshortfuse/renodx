#define cmp
#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s6_s : register(s6);

SamplerState s5_s : register(s5);

SamplerState s4_s : register(s4);

SamplerState s3_s : register(s3);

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
  float4 r0,r1,r2,r3;

  r0.xyzw = float4(1.0,1.0,-1.0,0.0) * cb0[10].xyxy;
  r1.xyzw = -r0.xywy * cb0[11].xxxx + v2.zwzw;
  r2.xyzw = t2.Sample(s4_s, r1.xy).xyzw;
  r1.xyzw = t2.Sample(s4_s, r1.zw).xyzw;
  r1.xyz = r1.zxy * float3(2.0,2.0,2.0) + r2.zxy;
  r2.xy = -r0.zy * cb0[11].xx + v2.zw;
  r2.xyzw = t2.Sample(s4_s, r2.xy).xyzw;
  r1.xyz = r2.zxy + r1.xyz;
  r2.xyzw = r0.zwxw * cb0[11].xxxx + v2.zwzw;
  r3.xyzw = t2.Sample(s4_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s4_s, r2.zw).xyzw;
  r1.xyz = r3.zxy * float3(2.0,2.0,2.0) + r1.xyz;
  r3.xyzw = t2.Sample(s4_s, v2.zw).xyzw;
  r1.xyz = r3.zxy * float3(4.0,4.0,4.0) + r1.xyz;
  r1.xyz = r2.zxy * float3(2.0,2.0,2.0) + r1.xyz;
  r2.xyzw = r0.zywy * cb0[11].xxxx + v2.zwzw;
  r0.xy = r0.xy * cb0[11].xx + v2.zw;
  r0.xyzw = t2.Sample(s4_s, r0.xy).xyzw;
  r3.xyzw = t2.Sample(s4_s, r2.xy).xyzw;
  r2.xyzw = t2.Sample(s4_s, r2.zw).xyzw;
  r1.xyz = r3.zxy + r1.xyz;
  r1.xyz = r2.zxy * float3(2.0,2.0,2.0) + r1.xyz;
  r0.xyz = r1.xyz + r0.zxy;
  r0.xyz = cb0[11].yyy * r0.xyz;
  r0.xyz = float3(0.0625,0.0625,0.0625) * r0.xyz;
  r1.xyzw = t0.Sample(s3_s, v1.xy).xyzw;
  r2.xyzw = t1.Sample(s0_s, v1.zw).xyzw;
  r1.xyz = r2.zxy * r1.xxx;
  r1.xyz = ((asuint(r1.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r1.xyz);
  r2.xyz = r1.xyz * float3(0.305306017,0.305306017,0.305306017) + float3(0.682171106,0.682171106,0.682171106);
  r2.xyz = r1.xyz * r2.xyz + float3(0.0125228781,0.0125228781,0.0125228781);
  r1.xyz = r1.xyz * r2.xyz + r0.xyz;
  r2.xyzw = t3.Sample(s5_s, v2.xy).xyzw;
  r2.xyz = cb0[11].zzz * r2.zxy;
  r0.xyz = r0.xyz * r2.xyz + r1.xyz;
  r0.xyz = ((asuint(r0.xyz) & 0x7FFFFFFFu) >= 0x7F800000u) ? 0.f : max(0.f, r0.xyz);
  r0.xyz = cb0[12].www * r0.xyz;
  r0.xyz = r0.xyz * float3(5.55555582,5.55555582,5.55555582) + float3(0.0479959995,0.0479959995,0.0479959995);
  r0.xyz = log2(r0.xyz);
  r0.xyz = saturate(r0.xyz * float3(0.0734997839,0.0734997839,0.0734997839) + float3(0.386036009,0.386036009,0.386036009));
  r0.yzw = cb0[12].zzz * r0.xyz;
  r0.y = floor(r0.y);
  r0.x = r0.x * cb0[12].z + -r0.y;
  r1.xy = float2(0.5,0.5) * cb0[12].xy;
  r1.yz = r0.zw * cb0[12].xy + r1.xy;
  r1.x = r0.y * cb0[12].y + r1.y;
  r2.x = cb0[12].y;
  r2.y = 0.0;
  r0.yz = r2.xy + r1.xz;
  r1.xyzw = t4.Sample(s6_s, r1.xz).xyzw;
  r2.xyzw = t4.Sample(s6_s, r0.yz).xyzw;
  r0.yzw = r2.xyz + -r1.xyz;
  r0.xyz = saturate(r0.xxx * r0.yzw + r1.xyz);
  r0.xyz = log2(r0.xyz);
  r0.xyz = float3(0.416666657,0.416666657,0.416666657) * r0.xyz;
  r0.xyz = exp2(r0.xyz);
  r0.xyz = r0.xyz * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  r0.xyz = max(float3(0.0,0.0,0.0), r0.xyz);
  r1.xy = v1.xy * cb0[5].xy + cb0[5].zw;
  r1.xyzw = t5.Sample(s1_s, r1.xy).xyzw;
  r1.xyz = r1.xyz * r0.xyz;
  r1.xyz = cb0[4].yyy * r1.xyz;
  r0.w = dot(r0.xyz, float3(0.212599993,0.715200007,0.0722000003));
  r0.w = sqrt(r0.w);
  r0.w = cb0[4].x * -r0.w + 1.0;
  r0.xyz = r1.xyz * r0.www + r0.xyz;
  r1.xy = v1.xy * cb0[6].xy + cb0[6].zw;
  r1.xyzw = t6.Sample(s2_s, r1.xy).xyzw;
  r0.w = r1.w * 2.0 + -1.0;
  r1.x = asfloat(cmp(0.0 < r0.w) ? ~0u : 0u);
  r1.y = asfloat(cmp(r0.w < 0.0) ? ~0u : 0u);
  r0.w = 1.0 + -abs(r0.w);
  r0.w = sqrt(r0.w);
  r0.w = 1.0 + -r0.w;
  r1.x = asfloatbits(-asint(r1.x) + asint(r1.y));
  r1.x = asint(r1.x);
  r0.w = r1.x * r0.w;
  o0.xyz = r0.www * float3(0.00392156886,0.00392156886,0.00392156886) + r0.xyz;
  o0.w = 1.0;
}

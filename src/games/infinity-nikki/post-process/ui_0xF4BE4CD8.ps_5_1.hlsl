// ---- Created with 3Dmigoto v1.4.1 on Tue Nov 10 21:32:47 2026
Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture2D<float4> t1 : register(t1);

Texture2D<float4> t0 : register(t0);

SamplerState s3_s : register(s3);

SamplerState s2_s : register(s2);

SamplerState s1_s : register(s1);

SamplerState s0_s : register(s0);

cbuffer cb2 : register(b2)
{
  float4 cb2[15];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[151];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[1];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_POSITION0,
  float4 v1 : COLOR0,
  float4 v2 : COLOR1,
  float4 v3 : ORIGINAL_POSITION0,
  float4 v4 : TEXCOORD0,
  float4 v5 : TEXCOORD1,
  out float4 o0 : SV_Target0,
  out float o1 : SV_Target1)
{
  float4 r0,r1,r2,r3,r4;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xy = v5.xy * v5.zw + float2(-0.5,-0.5);
  r1.x = dot(cb2[13].zw, r0.xy);
  r0.z = -2 * r1.x;
  r1.y = dot(cb2[13].xy, r0.xy);
  r1.zw = r1.xy + r1.xy;
  r2.xy = cmp(r1.xy < float2(0,0));
  r0.w = cmp(-0 < r1.x);
  r1.x = max(abs(r1.w), abs(r0.z));
  r1.y = min(abs(r1.w), abs(r0.z));
  r0.z = cmp(abs(r0.z) < abs(r1.w));
  r1.x = r1.y / r1.x;
  r1.y = r1.x * r1.x;
  r2.z = r1.y * 0.0872929022 + -0.301894993;
  r1.y = r2.z * r1.y + 1;
  r2.z = r1.y * r1.x;
  r1.x = -r1.y * r1.x + 1.57079637;
  r0.z = r0.z ? r1.x : r2.z;
  r1.x = 3.14159274 + -r0.z;
  r0.z = r0.w ? r1.x : r0.z;
  r0.w = max(abs(r1.z), abs(r1.w));
  r1.x = min(abs(r1.z), abs(r1.w));
  r1.y = cmp(abs(r1.z) < abs(r1.w));
  r0.w = r1.x / r0.w;
  r1.x = r0.w * r0.w;
  r1.z = r1.x * 0.0872929022 + -0.301894993;
  r1.x = r1.z * r1.x + 1;
  r1.z = r1.x * r0.w;
  r0.w = -r1.x * r0.w + 1.57079637;
  r0.w = r1.y ? r0.w : r1.z;
  r1.x = 3.14159274 + -r0.w;
  r0.w = r2.x ? r1.x : r0.w;
  r0.zw = r2.yy ? -r0.zw : r0.zw;
  r0.w = 0.318309158 * abs(r0.w);
  r0.z = abs(r0.z) * r0.w;
  r0.z = 0.318309158 * r0.z;
  r0.z = min(1, r0.z);
  r0.w = cb2[12].y + -cb2[12].z;
  r0.w = cb2[12].x * r0.w + cb2[12].z;
  r0.z = r0.z + -r0.w;
  r0.w = 1 / cb2[12].w;
  r0.z = saturate(r0.z * r0.w);
  r0.w = r0.z * -2 + 3;
  r0.z = r0.z * r0.z;
  r0.z = r0.w * r0.z;
  r1.x = dot(r0.xy, cb2[7].zw);
  r1.y = dot(r0.xy, cb2[8].xy);
  r0.xy = float2(0.5,0.5) + r1.xy;
  r0.xy = cb2[8].zw * r0.xy;
  r0.w = 0.000125000006 * cb1[150].y;
  r1.x = cmp(r0.w >= -r0.w);
  r0.w = frac(abs(r0.w));
  r0.w = r1.x ? r0.w : -r0.w;
  r0.w = 8000 * r0.w;
  r1.x = cb2[6].w * r0.w;
  r0.xy = r1.xx * cb2[7].xy + r0.xy;
  r1.xyzw = t2.Sample(s2_s, r0.xy).xyzw;
  r2.xyzw = log2(r1.xyzw);
  r1.xyzw = cmp(float4(2.98023295e-08,2.98023295e-08,2.98023295e-08,2.98023295e-08) >= r1.xyzw);
  r0.x = cb2[11].w * r2.w;
  r2.xyz = cb2[9].xxx * r2.xyz;
  r2.xyz = exp2(r2.xyz);
  r1.xyz = r1.xyz ? float3(0,0,0) : r2.xyz;
  r1.xyz = cb2[9].yyy * r1.xyz;
  r1.xyz = cb2[10].xyz * r1.xyz;
  r0.x = exp2(r0.x);
  r0.x = r0.x * r0.z;
  r0.x = r1.w ? 0 : r0.x;
  r0.x = -cb2[14].x + r0.x;
  r0.yz = v5.xy * v5.zw;
  r0.y = t3.Sample(s3_s, r0.yz).x;
  r0.x = r0.x * r0.y;
  r0.x = saturate(v1.w * r0.x);
  r0.y = cb2[3].y * r0.w;
  r0.z = cb2[0].x * r0.w;
  r2.xy = v5.xy * v5.zw + cb2[1].xy;
  r2.xy = float2(-0.5,-0.5) + r2.xy;
  r3.x = dot(r2.xy, cb2[4].xy);
  r3.y = dot(r2.xy, cb2[4].zw);
  r2.zw = float2(0.5,0.5) + r3.xy;
  r2.zw = cb2[5].xy * r2.zw;
  r0.yw = r0.yy * cb2[3].zw + r2.zw;
  r3.xyz = t1.Sample(s1_s, r0.yw).xyz;
  r3.xyz = cb2[5].zzz * r3.xyz;
  r4.x = dot(r2.xy, cb2[1].zw);
  r4.y = dot(r2.xy, cb2[2].xy);
  r0.yw = float2(0.5,0.5) + r4.xy;
  r0.yw = cb2[2].zw * r0.yw;
  r0.yz = r0.zz * cb2[0].yz + r0.yw;
  r0.yzw = t0.Sample(s0_s, r0.yz).xyz;
  r0.yzw = r0.yzw * cb2[3].xxx + r3.xyz;
  r0.yzw = cb2[6].xyz * r0.yzw;
  r0.yzw = r0.yzw * r1.xyz;
  r1.xyz = v1.xyz * r0.yzw;
  r0.yzw = -v1.xyz * r0.yzw + cb2[11].xyz;
  r0.yzw = cb2[10].www * r0.yzw + r1.xyz;
  r0.yzw = max(float3(0,0,0), r0.yzw);
  r0.xyz = r0.yzw * r0.xxx;
  r0.xyz = v1.xyz * r0.xyz;
  r1.xyz = r0.xyz * v1.www + float3(-0.25,-0.25,-0.25);
  r0.xyz = v1.www * r0.xyz;
  r1.xyz = saturate(r1.xyz * cb0[0].www + float3(0.25,0.25,0.25));
  r2.xy = cmp(cb0[0].wy != float2(1,1));
  r0.xyz = r2.xxx ? r1.xyz : r0.xyz;
  r1.xyz = log2(r0.xyz);
  r1.xyz = cb0[0].xxx * r1.xyz;
  r2.xzw = float3(0.416666657,0.416666657,0.416666657) * r1.xyz;
  r1.xyz = exp2(r1.xyz);
  r2.xzw = exp2(r2.xzw);
  r2.xzw = r2.xzw * float3(1.05499995,1.05499995,1.05499995) + float3(-0.0549999997,-0.0549999997,-0.0549999997);
  r3.xyz = float3(12.9200001,12.9200001,12.9200001) * r1.xyz;
  r1.xyz = cmp(r1.xyz >= float3(0.00313066994,0.00313066994,0.00313066994));
  r1.xyz = r1.xyz ? r2.xzw : r3.xyz;
  o0.xyz = r2.yyy ? r1.xyz : r0.xyz;
  o0.w = 0;
  o1.x = 0;
  // annoying uncapped UI element.
  o0.xyz = saturate(o0.xyz);
  return;
}
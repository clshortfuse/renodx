#include "../common.hlsli"

#define asfloatbits(value) asfloat((asuint(value) * 3u) * 0xaaaaaaabu)

Texture2D<uint4> t7 : register(t7);

Texture2D<float4> t6 : register(t6);

Texture2D<float4> t5 : register(t5);

Texture2D<float4> t4 : register(t4);

Texture2D<float4> t3 : register(t3);

Texture2D<float4> t2 : register(t2);

Texture3D<float4> t1 : register(t1);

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
  float4 cb0[19];
}




void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  float2 v2 : TEXCOORD1,
  out float4 o0 : SV_Target0,
  out uint2 out_o1_xy : SV_Target1)
{
  float4 o1 = 0;
  float4 r2,r3,r4;
  uint4 r0,r1;

  r0.xyzw = (uint4)(asint(cb0[0].xxxx) & int4(8,64,128,32));
  if (r0.x != 0) {
    r1.xy = asuint((float2)(float2(-0.5,-0.5) + v2.xy));
    r1.zw = asuint((float2)(cb0[4].zw * asfloat(r1.xy)));
    r1.zw = asuint((float2)(asfloat(r1.zw) * asfloat(r1.zw)));
    r0.x = asuint((float)(asfloat(r1.z) + asfloat(r1.w)));
    r1.z = (uint)(asint(cb0[0].x) & 16);
    if (r1.z != 0) {
      r1.z = asuint((float)(asfloat(r0.x) * cb0[2].x + 1.0));
      r1.z = asuint((float)(cb0[2].z * asfloat(r1.z)));
    } else {
      r1.w = asuint((float)(sqrt(asfloat(r0.x))));
      r1.w = asuint((float)(cb0[2].y * asfloat(r1.w) + cb0[2].x));
      r0.x = asuint((float)(asfloat(r0.x) * asfloat(r1.w) + 1.0));
      r1.z = asuint((float)(cb0[2].z * asfloat(r0.x)));
    }
    r1.xy = asuint((float2)(asfloat(r1.xy) * asfloat(r1.zz) + float2(0.5,0.5)));
  } else {
    r1.xy = asuint((float2)(v2.xy));
  }
  if (r0.y != 0) {
    r2.xyz = t2.Sample(s2_s, asfloat(r1.xy)).xyz;
    r0.xy = asuint((float2)(r2.xy * cb0[3].xy + cb0[3].zw));
    r1.xy = asuint((float2)(asfloat(r1.xy) + asfloat(r0.xy)));
    r0.x = asuint((float)(r2.z * r2.z));
    r0.x = asuint((float)(asfloat(r0.x) * cb0[2].w + 1.0));
    r0.x = asuint((float)(log2(asfloat(r0.x))));
  } else {
    r0.x = asuint((float)(0.0));
  }
  r2.xyz = t0.SampleLevel(s0_s, asfloat(r1.xy), asfloat(r0.x)).xyz;
  r2.xyz = max(float3(0.0,0.0,0.0), r2.xyz);
  {
    uint4 _dimsU = 0;
    t7.GetDimensions(0, _dimsU.x, _dimsU.y, _dimsU.w);
    r1.zw = (uint2)(_dimsU.xy);
  }
  r1.zw = asuint((float2)(r1.zw));
  r1.zw = asuint((float2)(asfloat(r1.xy) * asfloat(r1.zw)));
  r1.zw = asuint((float2)(floor(asfloat(r1.zw))));
  r3.xy = asfloatbits((uint2)asfloat(r1.zw));
  r3.zw = float2(0.0,0.0);
  r1.zw = (uint2)(t7.Load(asint(r3.xyw)).xy);
  if (r0.z != 0) {
    r3.xyzw = float4(-0.5,-0.5,-0.5,-0.5) + asfloat(r1.xyxy);
    r3.xyzw = r3.xyzw + r3.xyzw;
    r3.xyzw = r3.xyzw * cb0[13].xyzw + float4(0.5,0.5,0.5,0.5);
    r2.x = t0.SampleLevel(s0_s, r3.xy, asfloat(r0.x)).x;
    r2.y = t0.SampleLevel(s0_s, r3.zw, asfloat(r0.x)).y;
  }
  if (r0.w != 0) {
    r3.xyzw = t5.Sample(s5_s, asfloat(r1.xy)).xyzw;
    r0.xyw = asuint((float3)(r3.xyz * r3.xyz));
    r3.x = cb0[4].x * r3.w;
    if (r0.z != 0) {
      r4.xyzw = float4(-0.5,-0.5,-0.5,-0.5) + asfloat(r1.xyxy);
      r4.xyzw = r4.xyzw + r4.xyzw;
      r4.xyzw = r4.xyzw * cb0[13].xyzw + float4(0.5,0.5,0.5,0.5);
      r3.yz = t5.Sample(s5_s, r4.xy).xw;
      r0.z = asuint((float)(r3.y * r3.y));
      r3.y = cb0[4].x * r3.z;
      r3.zw = t5.Sample(s5_s, r4.zw).yw;
      r3.z = r3.z * r3.z;
      r3.w = cb0[4].x * r3.w;
      r0.z = asuint((float)(asfloat(r0.z) * cb0[4].y + -r2.x));
      r2.x = r3.y * asfloat(r0.z) + r2.x;
      r0.z = asuint((float)(r3.z * cb0[4].y + -r2.y));
      r2.y = r3.w * asfloat(r0.z) + r2.y;
      r0.z = asuint((float)(asfloat(r0.w) * cb0[4].y + -r2.z));
      r2.z = r3.x * asfloat(r0.z) + r2.z;
    } else {
      r2.w = r2.z;
      r0.xyz = asuint((float3)(asfloat(r0.xyw) * cb0[4].yyy + -r2.xyw));
      r2.xyz = r3.xxx * asfloat(r0.xyz) + r2.xyw;
    }
  }
  r0.xyzw = (uint4)(asint(cb0[0].xxxx) & int4(256,512,2,1));
  if (r0.x != 0) {
    r3.xyz = t3.Sample(s3_s, asfloat(r1.xy)).xyz;
    r3.xyz = cb0[5].xyz * r3.xyz;
    r0.x = (uint)(asint(cb0[0].x) & 1024);
    if (r0.x != 0) {
      r4.xyz = t6.Sample(s6_s, asfloat(r1.xy)).xyz;
      r4.xyz = saturate(r4.xyz);
      r4.xyz = log2(r4.xyz);
      r4.xyz = cb0[16].xyz * r4.xyz;
      r4.xyz = exp2(r4.xyz);
      r4.xyz = r4.xyz * cb0[17].xyz + cb0[18].xyz;
      r3.xyz = r4.xyz * r3.xyz;
    }
    r2.xyz = r3.xyz + r2.xyz;
  }
  r2.xyz = -cb0[7].xyz + r2.xyz;
  r2.xyz = cb0[6].xyz * r2.xyz + cb0[7].xyz;
  if (r0.y != 0) {
    r0.xy = asuint((float2)(cb0[12].xy + v2.xy));
    r0.xy = asuint((float2)(cb0[10].xy * asfloat(r0.xy)));
    r0.x = asuint((float)(dot(asfloat(r0.xy), asfloat(r0.xy))));
    r0.x = asuint((float)(saturate(-asfloat(r0.x) * cb0[11].w + 1.0)));
    r0.x = asuint((float)(log2(asfloat(r0.x))));
    r0.x = asuint((float)(cb0[10].z * asfloat(r0.x)));
    r0.x = asuint((float)(exp2(asfloat(r0.x))));
    r2.xyz = r2.xyz * asfloat(r0.xxx);
  }
  if (r0.z != 0 && CUSTOM_GRAIN_STRENGTH > 0.f) {
    r0.xy = asuint((float2)(v2.xy * cb0[8].xy + cb0[8].zw));
    r0.xyz = asuint((float3)(t4.Sample(s4_s, asfloat(r0.xy)).xyz));
    r1.xy = (uint2)(asint(cb0[0].xx) & int2(8192,2048));
    if (r1.x != 0) {
      r1.x = asuint((float)(dot(asfloat(r0.xyz), float3(0.212599993,0.715200007,0.0722000003))));
      r3.xyz = -asfloat(r1.xxx) + asfloat(r0.xyz);
      r3.xyz = cb0[14].www * r3.xyz + asfloat(r1.xxx);
    } else {
      r3.xyz = asfloat(r0.xxx);
    }
    r0.xyz = asuint((float3)(float3(-0.5,-0.5,-0.5) + r3.xyz));
    if (r1.y != 0) {
      r1.x = asuint((float)(dot(r2.xyz, float3(0.212599993,0.715200007,0.0722000003))));
      r1.x = asuint((float)(cb0[1].x * asfloat(r1.x)));
      r1.x = (uint)(f32tof16(asfloat(r1.x)));
      r1.x = asuint((float)(r1.x));
      r1.x = asuint((float)(asfloat(r1.x) * cb0[1].y + -cb0[15].x));
      r3.xy = cb0[15].yw + -cb0[15].xz;
      r1.y = asuint((float)(0.00100000005 + r3.x));
      r1.x = asuint((float)(saturate(asfloat(r1.x) / asfloat(r1.y))));
      r1.x = asuint((float)(asfloat(r1.x) * r3.y + cb0[15].z));
      r3.xyz = cb0[9].xyz * asfloat(r1.xxx);
    } else {
      r3.xyz = cb0[9].xyz;
    }
    r4.xyz = cb0[1].xxx * r2.xyz;
    r4.xyz = asfloatbits(f32tof16(r4.xyz));
    r4.xyz = asuint(r4.xyz);
    r0.xyz = asuint((float3)(r3.xyz * asfloat(r0.xyz) * CUSTOM_GRAIN_STRENGTH));
    r0.xyz = asuint((float3)(saturate(r4.xyz * cb0[1].yyy + asfloat(r0.xyz))));
    r0.xyz = asuint((float3)(cb0[1].www * asfloat(r0.xyz)));
    r0.xyz = (uint3)((uint3)asfloat(r0.xyz));
    r0.xyz = asuint((float3)(f16tof32(r0.xyz)));
    r2.xyz = cb0[1].zzz * asfloat(r0.xyz);
  }
  if (r0.w != 0) {
    r0.x = asuint((float)(dot(float3(0.295775771,0.623078883,0.0811608657), r2.xyz)));
    r0.y = asuint((float)(dot(float3(0.156185895,0.727243543,0.116516791), r2.xyz)));
    r0.z = asuint((float)(dot(float3(0.0351171643,0.156598315,0.808349252), r2.xyz)));
    r0.xyz = asuint((float3)(cb0[14].xyz * asfloat(r0.xyz)));
    r2.x = dot(float3(6.17299318,-5.32050371,0.147119075), asfloat(r0.xyz));
    r2.y = dot(float3(-1.32386422,2.5601418,-0.236103922), asfloat(r0.xyz));
    r2.z = dot(float3(-0.0117062014,-0.264827281,1.27643752), asfloat(r0.xyz));
  }
  r0.xyz = asuint((float3)(max(float3(0.0,0.0,0.0), r2.xyz)));
  r1.xy = (uint2)(asint(cb0[0].xx) & int2(4,4096));
  if (r1.x != 0) {
    r2.xyz = cb0[1].xxx * asfloat(r0.xyz);
    r2.xyz = asfloatbits(f32tof16(r2.xyz));
    r2.xyz = asuint(r2.xyz);
    r2.xyz = cb0[1].yyy * r2.xyz;
    r2.xyz = r2.xyz * float3(0.96875,0.96875,0.96875) + float3(0.015625,0.015625,0.015625);
    r0.xyz = asuint((float3)(t1.SampleLevel(s1_s, r2.xyz, 0.0).xyz));
  }
  if (r1.y != 0) {
    r1.x = asuint((float)(dot(asfloat(r0.xyz), float3(0.212599993,0.715200007,0.0722000003))));
    r1.x = asuint((float)(cb0[1].x * asfloat(r1.x)));
    r1.x = (uint)(f32tof16(asfloat(r1.x)));
    r1.x = asuint((float)(r1.x));
    r0.w = asuint((float)(cb0[1].y * asfloat(r1.x)));
  } else {
    r0.w = asuint((float)(1.0));
  }
  o0.xyzw = asfloat(r0.xyzw);
  o1.xy = asfloat(r1.zw);
  out_o1_xy = asuint(o1.xy);
}

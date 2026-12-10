// ---- Created with 3Dmigoto v1.3.16 on Fri Jul 31 20:11:30 2026
Texture2D<float4> t0 : register(t0);

SamplerState s0_s : register(s0);

cbuffer cb1 : register(b1)
{
  float4 cb1[7];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[6];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : TEXCOORD2,
  float4 v1 : TEXCOORD1,
  float4 v2 : SV_POSITION0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5,r6;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.yw = float2(0,0);
  r1.x = 1 / cb1[6].x;
  r1.x = cb0[5].x * r1.x;
  r2.xyzw = float4(0.5,-20,-21,-19) * r1.xxxx;
  r0.xz = r2.yw;
  r1.y = 1 / cb0[2].y;
  r1.zw = float2(-0.5,-0.5) + v1.yx;
  r3.xy = r1.wz * r1.wz;
  r3.x = cb0[2].z * r3.x;
  r1.y = r3.y * r3.x + r1.y;
  r1.y = cb0[2].y * r1.y;
  r3.xy = r1.wz * r1.yy + float2(0.5,0.5);
  r1.yz = r1.zw * r1.yy;
  r1.yz = r1.yz * r1.yz;
  r2.yw = float2(0,0);
  r2.xy = r3.xy + -r2.xy;
  r2.zw = r2.xy + r2.zw;
  r3.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r0.xyzw = r2.xyxy + r0.xyzw;
  r4.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r0.xyzw = t0.Sample(s0_s, r0.zw).xyzw;
  r0.w = 0.274399996 * r4.y;
  r0.w = r4.x * 0.587000012 + -r0.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r4.y;
  r0.w = r4.x * 0.114 + -r0.w;
  r5.y = r4.z * 0.311399996 + r0.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r4.xyzw = float4(-0.000271305995,-0.000271305995,-4.99790003e-005,-0.000271305995) * r5.xyzw;
  r0.w = 0.274399996 * r3.y;
  r0.w = r3.x * 0.587000012 + -r0.w;
  r5.xw = -r3.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r3.y;
  r0.w = r3.x * 0.114 + -r0.w;
  r5.y = r3.z * 0.311399996 + r0.w;
  r5.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r3.xyzw = r5.xyzw * float4(-0.000118846998,-0.000118846998,-1.20200002e-005,-0.000118846998) + r4.xyzw;
  r0.w = 0.274399996 * r0.y;
  r0.w = r0.x * 0.587000012 + -r0.w;
  r4.xw = -r0.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r0.y;
  r0.w = r0.x * 0.114 + -r0.w;
  r4.y = r0.z * 0.311399996 + r0.w;
  r4.z = dot(r0.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(-0.000502642011,-0.000502642011,-0.000113939997,-0.000502642011) + r3.xyzw;
  r3.yw = float2(0,0);
  r4.xyzw = float4(-16,-18,-15,-17) * r1.xxxx;
  r3.xz = r4.yw;
  r3.xyzw = r3.xyzw + r2.xyxy;
  r5.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r5.y;
  r1.w = r5.x * 0.587000012 + -r1.w;
  r6.xw = -r5.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r5.y;
  r1.w = r5.x * 0.114 + -r1.w;
  r6.y = r5.z * 0.311399996 + r1.w;
  r6.z = dot(r5.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r6.xyzw * float4(-0.00093083299,-0.00093083299,-0.000122149999,-0.00093083299) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r5.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r5.y = r3.z * 0.311399996 + r1.w;
  r5.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(-0.00145101303,-0.00145101303,-5.61200022e-006,-0.00145101303) + r0.xyzw;
  r4.yw = float2(0,0);
  r3.xyzw = r4.xyzw + r2.xyxy;
  r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(-0.00206474401,-0.00206474401,0.000170515996,-0.00206474401) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(-0.00270043197,-0.00270043197,0.000237198998,-0.00270043197) + r0.xyzw;
  r3.yw = float2(0,0);
  r4.xyzw = float4(-12,-14,-11,-13) * r1.xxxx;
  r3.xz = r4.yw;
  r3.xyzw = r3.xyzw + r2.xyxy;
  r5.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r5.y;
  r1.w = r5.x * 0.587000012 + -r1.w;
  r6.xw = -r5.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r5.y;
  r1.w = r5.x * 0.114 + -r1.w;
  r6.y = r5.z * 0.311399996 + r1.w;
  r6.z = dot(r5.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r6.xyzw * float4(-0.0032412759,-0.0032412759,0.00016964,-0.0032412759) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r5.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r5.y = r3.z * 0.311399996 + r1.w;
  r5.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(-0.00352494791,-0.00352494791,0.000285688002,-0.00352494791) + r0.xyzw;
  r4.yw = float2(0,0);
  r3.xyzw = r4.xyzw + r2.xyxy;
  r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(-0.00335028395,-0.00335028395,0.00098457397,-0.00335028395) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(-0.0024917291,-0.0024917291,0.00201868289,-0.0024917291) + r0.xyzw;
  r3.yw = float2(0,0);
  r4.xyzw = float4(-8,-10,-7,-9) * r1.xxxx;
  r3.xz = r4.yw;
  r3.xyzw = r3.xyzw + r2.xyxy;
  r5.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r5.y;
  r1.w = r5.x * 0.587000012 + -r1.w;
  r6.xw = -r5.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r5.y;
  r1.w = r5.x * 0.114 + -r1.w;
  r6.y = r5.z * 0.311399996 + r1.w;
  r6.z = dot(r5.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r6.xyzw * float4(-0.000721148972,-0.000721148972,0.00200227508,-0.000721148972) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r5.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r5.y = r3.z * 0.311399996 + r1.w;
  r5.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.00216465909,0.00216465909,-0.000909882016,0.00216465909) + r0.xyzw;
  r4.yw = float2(0,0);
  r3.xyzw = r4.xyzw + r2.xyxy;
  r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.00631363504,0.00631363504,-0.00704908092,0.00631363504) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.011789103,0.011789103,-0.0132228602,0.011789103) + r0.xyzw;
  r3.yw = float2(0,0);
  r4.xyzw = float4(-4,-6,-3,-5) * r1.xxxx;
  r3.xz = r4.yw;
  r3.xyzw = r3.xyzw + r2.xyxy;
  r5.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r5.y;
  r1.w = r5.x * 0.587000012 + -r1.w;
  r6.xw = -r5.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r5.y;
  r1.w = r5.x * 0.114 + -r1.w;
  r6.y = r5.z * 0.311399996 + r1.w;
  r6.z = dot(r5.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r6.xyzw * float4(0.0185456593,0.0185456593,-0.0126069309,0.0185456593) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r5.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r5.y = r3.z * 0.311399996 + r1.w;
  r5.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0264143962,0.0264143962,0.00246085995,0.0264143962) + r0.xyzw;
  r4.yw = float2(0,0);
  r3.xyzw = r4.xyzw + r2.xyxy;
  r4.xyzw = t0.Sample(s0_s, r3.xy).xyzw;
  r3.xyzw = t0.Sample(s0_s, r3.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0351007096,0.0351007096,0.0358682238,0.0351007096) + r0.xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0441965684,0.0441965684,0.0840164497,0.0441965684) + r0.xyzw;
  r3.x = -2 * r1.x;
  r3.z = -r1.x;
  r3.yw = float2(0,0);
  r1.xw = r3.xy + r2.xy;
  r2.zw = r3.zw + r2.xy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r4.xyzw = t0.Sample(s0_s, r1.xw).xyzw;
  r1.x = 0.274399996 * r4.y;
  r1.x = r4.x * 0.587000012 + -r1.x;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.xx;
  r1.x = 0.32159999 * r4.y;
  r1.x = r4.x * 0.114 + -r1.x;
  r5.y = r4.z * 0.311399996 + r1.x;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0532072037,0.0532072037,0.135563493,0.0532072037) + r0.xyzw;
  r1.x = 0.274399996 * r2.y;
  r1.x = r2.x * 0.587000012 + -r1.x;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.xx;
  r1.x = 0.32159999 * r2.y;
  r1.x = r2.x * 0.114 + -r1.x;
  r4.y = r2.z * 0.311399996 + r1.x;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0615902767,0.0615902767,0.175261274,0.0615902767) + r0.xyzw;
  r1.x = 0.274399996 * r3.y;
  r1.x = r3.x * 0.587000012 + -r1.x;
  r2.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.xx;
  r1.x = 0.32159999 * r3.y;
  r1.x = r3.x * 0.114 + -r1.x;
  r2.y = r3.z * 0.311399996 + r1.x;
  r2.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r2.xyzw * float4(0.068803601,0.068803601,0.0840164497,0.068803601) + r0.xyzw;
  r1.xw = float2(2.04514503,3.25991344) * r0.zw;
  r1.x = r1.x + r1.w;
  r2.x = r0.y * 3.25991344 + r1.x;
  r0.xw = float2(0.886696517,2.11046815) * r0.xw;
  r0.x = r0.z * 1.95515859 + -r0.x;
  r0.z = r0.z * 1.27003503 + -r0.w;
  r2.z = r0.y * 5.55684853 + r0.z;
  r2.y = -r0.y * 3.60546398 + r0.x;
  r0.x = cb0[3].x * cb0[2].x;
  r0.y = 5 * r0.x;
  r0.y = cos(r0.y);
  r0.x = r0.y * 5 + r0.x;
  r0.x = sin(r0.x);
  r0.x = r0.x * 0.100000001 + 2.5;
  r0.xy = -r1.yz * r0.xx + float2(1,1);
  r0.x = r0.x * r0.y;
  r0.x = log2(r0.x);
  r0.x = cb0[2].w * r0.x;
  r0.x = exp2(r0.x);
  o0.xyz = r2.xyz * r0.xxx;
  o0.w = 1;

  // NTSC luma/chroma filter. The negative kernel lobes ring below zero at edges,
  // and chroma, filtered wider than luma, spills into dark neighbours with
  // negative channels (red spill: R > 0, G and B < 0). UNORM clamped those to 0;
  // float targets keep them and darken everything blurred or blended after this
  // pass. Clamp only the black side so over-range highlights still pass.
  o0.xyz = max(0.f, o0.xyz);
  return;
}

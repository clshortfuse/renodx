// ---- Created with 3Dmigoto v1.3.16 on Fri Jul 31 20:11:27 2026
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
  float4 r0,r1,r2,r3,r4,r5;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.yw = float2(0,0);
  r1.x = 1 / cb0[2].y;
  r1.yz = float2(-0.5,-0.5) + v1.xy;
  r2.xy = r1.yz * r1.yz;
  r1.w = cb0[2].z * r2.x;
  r1.x = r2.y * r1.w + r1.x;
  r1.x = cb0[2].y * r1.x;
  r1.xy = r1.yz * r1.xx + float2(0.5,0.5);
  r2.yw = float2(0,0);
  r1.z = 1 / cb1[6].x;
  r1.z = cb0[5].x * r1.z;
  r3.xyzw = float4(0.5,-21,-20,-19) * r1.zzzz;
  r2.xz = r3.xy;
  r0.xz = r3.zw;
  r1.xy = -r2.xy + r1.xy;
  r2.xy = r1.xy + r2.zw;
  r2.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r0.xyzw = r1.xyxy + r0.xyzw;
  r3.xyzw = t0.Sample(s0_s, r0.xy).xyzw;
  r0.xyzw = t0.Sample(s0_s, r0.zw).xyzw;
  r0.w = 0.274399996 * r3.y;
  r0.w = r3.x * 0.587000012 + -r0.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r3.y;
  r0.w = r3.x * 0.114 + -r0.w;
  r4.y = r3.z * 0.311399996 + r0.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r3.xyzw = float4(0.00238160603,0.00238160603,-0.000226705,0.00238160603) * r4.xyzw;
  r0.w = 0.274399996 * r2.y;
  r0.w = r2.x * 0.587000012 + -r0.w;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r2.y;
  r0.w = r2.x * 0.114 + -r0.w;
  r4.y = r2.z * 0.311399996 + r0.w;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r2.xyzw = r4.xyzw * float4(0.00184556202,0.00184556202,0.000134710994,0.00184556202) + r3.xyzw;
  r0.w = 0.274399996 * r0.y;
  r0.w = r0.x * 0.587000012 + -r0.w;
  r3.xw = -r0.zz * float2(0.522899985,0.522899985) + r0.ww;
  r0.w = 0.32159999 * r0.y;
  r0.w = r0.x * 0.114 + -r0.w;
  r3.y = r0.z * 0.311399996 + r0.w;
  r3.z = dot(r0.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r3.xyzw * float4(0.00304017705,0.00304017705,-0.000777987996,0.00304017705) + r2.xyzw;
  r2.yw = float2(0,0);
  r3.xyzw = float4(-16,-18,-15,-17) * r1.zzzz;
  r2.xz = r3.yw;
  r2.xyzw = r2.xyzw + r1.xyxy;
  r4.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.00383897591,0.00383897591,-0.000997808995,0.00383897591) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r4.y = r2.z * 0.311399996 + r1.w;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.00479534082,0.00479534082,-0.000522802002,0.00479534082) + r0.xyzw;
  r3.yw = float2(0,0);
  r2.xyzw = r3.xyzw + r1.xyxy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.00592531217,0.00592531217,0.000344691012,0.00592531217) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r3.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r3.y = r2.z * 0.311399996 + r1.w;
  r3.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r3.xyzw * float4(0.00724253384,0.00724253384,0.000768930011,0.00724253384) + r0.xyzw;
  r2.yw = float2(0,0);
  r3.xyzw = float4(-12,-14,-11,-13) * r1.zzzz;
  r2.xz = r3.yw;
  r2.xyzw = r2.xyzw + r1.xyxy;
  r4.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0087570427,0.0087570427,0.00027559101,0.0087570427) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r4.y = r2.z * 0.311399996 + r1.w;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0104739871,0.0104739871,-0.000373434013,0.0104739871) + r0.xyzw;
  r3.yw = float2(0,0);
  r2.xyzw = r3.xyzw + r1.xyxy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0123923654,0.0123923654,0.000522796006,0.0123923654) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r3.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r3.y = r2.z * 0.311399996 + r1.w;
  r3.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r3.xyzw * float4(0.014503872,0.014503872,0.00381381693,0.014503872) + r0.xyzw;
  r2.yw = float2(0,0);
  r3.xyzw = float4(-8,-10,-7,-9) * r1.zzzz;
  r2.xz = r3.yw;
  r2.xyzw = r2.xyzw + r1.xyxy;
  r4.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0167919565,0.0167919565,0.007502825,0.0167919565) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r4.y = r2.z * 0.311399996 + r1.w;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0192311946,0.0192311946,0.00678600091,0.0192311946) + r0.xyzw;
  r3.yw = float2(0,0);
  r2.xyzw = r3.xyzw + r1.xyxy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0217870697,0.0217870697,-0.00263672601,0.0217870697) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r3.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r3.y = r2.z * 0.311399996 + r1.w;
  r3.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r3.xyzw * float4(0.0244162511,0.0244162511,-0.0194611829,0.0244162511) + r0.xyzw;
  r2.yw = float2(0,0);
  r3.xyzw = float4(-4,-6,-3,-5) * r1.zzzz;
  r2.xz = r3.yw;
  r2.xyzw = r2.xyzw + r1.xyxy;
  r4.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r4.y;
  r1.w = r4.x * 0.587000012 + -r1.w;
  r5.xw = -r4.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r4.y;
  r1.w = r4.x * 0.114 + -r1.w;
  r5.y = r4.z * 0.311399996 + r1.w;
  r5.z = dot(r4.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r5.xyzw * float4(0.0270674136,0.0270674136,-0.0337924808,0.0270674136) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r4.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r4.y = r2.z * 0.311399996 + r1.w;
  r4.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0296826139,0.0296826139,-0.0299219713,0.0296826139) + r0.xyzw;
  r3.yw = float2(0,0);
  r2.xyzw = r3.xyzw + r1.xyxy;
  r3.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.zw).xyzw;
  r1.w = 0.274399996 * r3.y;
  r1.w = r3.x * 0.587000012 + -r1.w;
  r4.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r3.y;
  r1.w = r3.x * 0.114 + -r1.w;
  r4.y = r3.z * 0.311399996 + r1.w;
  r4.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0321992002,0.0321992002,0.00503255194,0.0321992002) + r0.xyzw;
  r1.w = 0.274399996 * r2.y;
  r1.w = r2.x * 0.587000012 + -r1.w;
  r3.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r2.y;
  r1.w = r2.x * 0.114 + -r1.w;
  r3.y = r2.z * 0.311399996 + r1.w;
  r3.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r3.xyzw * float4(0.0345521979,0.0345521979,0.0712264627,0.0345521979) + r0.xyzw;
  r2.x = -2 * r1.z;
  r2.z = -r1.z;
  r2.yw = float2(0,0);
  r1.zw = r2.xy + r1.xy;
  r2.xy = r2.zw + r1.xy;
  r3.xyzw = t0.Sample(s0_s, r1.xy).xyzw;
  r2.xyzw = t0.Sample(s0_s, r2.xy).xyzw;
  r1.xyzw = t0.Sample(s0_s, r1.zw).xyzw;
  r1.w = 0.274399996 * r1.y;
  r1.w = r1.x * 0.587000012 + -r1.w;
  r4.xw = -r1.zz * float2(0.522899985,0.522899985) + r1.ww;
  r1.w = 0.32159999 * r1.y;
  r1.w = r1.x * 0.114 + -r1.w;
  r4.y = r1.z * 0.311399996 + r1.w;
  r4.z = dot(r1.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r4.xyzw * float4(0.0366770066,0.0366770066,0.151755914,0.0366770066) + r0.xyzw;
  r1.x = 0.274399996 * r2.y;
  r1.x = r2.x * 0.587000012 + -r1.x;
  r1.xw = -r2.zz * float2(0.522899985,0.522899985) + r1.xx;
  r2.w = 0.32159999 * r2.y;
  r2.w = r2.x * 0.114 + -r2.w;
  r1.y = r2.z * 0.311399996 + r2.w;
  r1.z = dot(r2.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r1.xyzw * float4(0.0385123156,0.0385123156,0.218166471,0.0385123156) + r0.xyzw;
  r1.x = 0.274399996 * r3.y;
  r1.x = r3.x * 0.587000012 + -r1.x;
  r1.xw = -r3.zz * float2(0.522899985,0.522899985) + r1.xx;
  r2.x = 0.32159999 * r3.y;
  r2.x = r3.x * 0.114 + -r2.x;
  r1.y = r3.z * 0.311399996 + r2.x;
  r1.z = dot(r3.xyz, float3(0.298900008,0.595899999,0.211500004));
  r0.xyzw = r1.xyzw * float4(0.0400030427,0.0400030427,0.0712264627,0.0400030427) + r0.xyzw;
  r1.xy = float2(2.22793484,2.52450657) * r0.zw;
  r1.x = r1.x + r1.y;
  o0.x = r0.y * 2.52450657 + r1.x;
  r0.xw = float2(0.686665833,1.63436556) * r0.xw;
  r0.x = r0.z * 2.1299057 + -r0.x;
  r0.z = r0.z * 1.38354754 + -r0.w;
  o0.z = r0.y * 4.30327368 + r0.z;
  o0.y = -r0.y * 2.79210424 + r0.x;
  o0.w = 1;

  // NTSC luma/chroma filter. The negative kernel lobes ring below zero at edges,
  // and chroma, filtered wider than luma, spills into dark neighbours with
  // negative channels (red spill: R > 0, G and B < 0). UNORM clamped those to 0;
  // float targets keep them and darken everything blurred or blended after this
  // pass. Clamp only the black side so over-range highlights still pass.
  o0.xyz = max(0.f, o0.xyz);
  return;
}

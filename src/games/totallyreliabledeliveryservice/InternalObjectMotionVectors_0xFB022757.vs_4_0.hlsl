// ---- Created with 3Dmigoto v1.3.16 on Fri Nov 27 10:12:55 2026
cbuffer cb2 : register(b2)
{
  float4 cb2[21];
}

cbuffer cb1 : register(b1)
{
  float4 cb1[4];
}

cbuffer cb0 : register(b0)
{
  float4 cb0[15];
}




// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : POSITION0,
  float3 v1 : TEXCOORD4,
  out float4 o0 : TEXCOORD0,
  out float4 o1 : TEXCOORD1,
  out float4 o2 : SV_POSITION0)
{
  float4 r0,r1,r2;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.xyzw = cb1[1].xyzw * v0.yyyy;
  r0.xyzw = cb1[0].xyzw * v0.xxxx + r0.xyzw;
  r0.xyzw = cb1[2].xyzw * v0.zzzz + r0.xyzw;
  r1.xyzw = cb1[3].xyzw * v0.wwww + r0.xyzw;
  r0.xyzw = cb1[3].xyzw + r0.xyzw;
  r2.xyzw = cb0[3].xyzw * r1.yyyy;
  r2.xyzw = cb0[2].xyzw * r1.xxxx + r2.xyzw;
  r2.xyzw = cb0[4].xyzw * r1.zzzz + r2.xyzw;
  o0.xyzw = cb0[5].xyzw * r1.wwww + r2.xyzw;
  r1.xyz = v1.xyz;
  r1.w = 1;
  r1.xyzw = asuint(cb0[14].xxxx) ? r1.xyzw : v0.xyzw;
  // CUSTOM: These turbine blade meshes repeat every 120 degrees about local Z.
  // Match their scene pivots and adjust only the vertex used for previous clip position.
  static const float3 turbine_pivots[] = {
    float3(162.991, -0.760, -442.729), float3(50.791, 6.120, -214.629),
    float3(107.426, -0.028, -244.466), float3(-540.119, 56.460, -595.100),
    float3(-676.296, 56.507, -522.843), float3(-636.819, 57.390, -668.150),
    float3(-695.619, 61.850, -766.200), float3(-410.299, 58.840, -632.060),
  };
  if (asuint(cb0[14].x) == 0 && asuint(cb0[14].y) == 0
      && all(abs(cb1[3].xyz - cb0[13].xyz) < 0.01)
      && all(abs(cb1[2].xyz - cb0[12].xyz) < 0.001)) {
    bool is_turbine = false;
    [unroll] for (uint i = 0; i < 8; ++i) {
      is_turbine = is_turbine || all(abs(cb1[3].xyz - turbine_pivots[i]) < 0.01);
    }
    if (is_turbine) {
      float3 current_x = normalize(cb1[0].xyz);
      float cos_delta = dot(current_x, normalize(cb0[10].xyz));
      float sin_delta = dot(current_x, normalize(cb0[11].xyz));
      if (cos_delta < 0.5) {
        float sin_wrap = sin_delta < 0.0 ? -0.8660254 : 0.8660254;
        r1.xy = float2(-0.5 * r1.x - sin_wrap * r1.y, sin_wrap * r1.x - 0.5 * r1.y);
      }
    }
  }
  // CUSTOM END
  r2.xyzw = cb0[11].xyzw * r1.yyyy;
  r2.xyzw = cb0[10].xyzw * r1.xxxx + r2.xyzw;
  r2.xyzw = cb0[12].xyzw * r1.zzzz + r2.xyzw;
  r1.xyzw = cb0[13].xyzw * r1.wwww + r2.xyzw;
  r2.xyzw = cb0[7].xyzw * r1.yyyy;
  r2.xyzw = cb0[6].xyzw * r1.xxxx + r2.xyzw;
  r2.xyzw = cb0[8].xyzw * r1.zzzz + r2.xyzw;
  o1.xyzw = cb0[9].xyzw * r1.wwww + r2.xyzw;
  r1.xyzw = cb2[18].xyzw * r0.yyyy;
  r1.xyzw = cb2[17].xyzw * r0.xxxx + r1.xyzw;
  r1.xyzw = cb2[19].xyzw * r0.zzzz + r1.xyzw;
  r0.xyzw = cb2[20].xyzw * r0.wwww + r1.xyzw;
  o2.z = -cb0[14].z * r0.w + r0.z;
  o2.xyw = r0.xyw;
  return;
}
#include "./shared.h"

float4 PackedParameters : register(c0);
float4 MinZ_MaxZRatio : register(c2);
float4 MinMaxBlurClamp : register(c8);
float4 BloomTintAndScreenBlendThreshold : register(c9);
float4 ImageAdjustments2 : register(c10);
float4 ImageAdjustments3 : register(c11);
float4 HalfResMaskRect : register(c12);
float4 DOFKernelSize : register(c13);
sampler SceneColorTexture : register(s0);
sampler FilterColor1Texture : register(s1);
sampler BokehDOFLayerTexture : register(s2);
sampler2D ColorGradingLUT : register(s3);
sampler LowResPostProcessBuffer : register(s4);

struct PS_IN {
  float4 texcoord : TEXCOORD;
  float4 texcoord1 : TEXCOORD1;
};

half4 main(PS_IN i) : COLOR {
  half4 oh;

  float4 r0;
  float4 r1;
  float4 r2;
  float4 r3;

  half4 r0h;
  half4 r1h;
  half4 r2h;
  half4 r3h;

  float4 c1 = float4(5, -0.00100000005, 1000, 65503);
  float4 c3 = float4(1, 0, 4, 0.5);
  float4 c4 = float4(0.300000012, 0.589999974, 0.109999999, -3);
  float4 c5 = float4(10000, 0.454545468, 15, 0.0625);
  float4 c6 = float4(14.9998999, 0.05859375, 0.9375, 0);
  float4 c7 = float4(0.001953125, 0.03125, 0.064453125, 0);
  float4 c14 = float4(0.298999995, 0.587000012, 0.114, 0);

  r0.x = 1 - MinZ_MaxZRatio.y;                                         // add r0.x, r0.x, -c2.y
  r1 = float4(1, 1, 0, 0) * i.texcoord1.xyxx;                          // mul r1, c3.xxyy, v1.xyxx
  r1h = tex2Dlod(SceneColorTexture, r1);                               // texldl_pp r1, r1, s0
  r0.x = -r0.x + r1h.w;                                                // add r0.x, -r0.x, r1.w
  r0.x = rcp(r0.x);                                                    // rcp r0.x, r0.x
  r2h.x = PackedParameters.x;                                          // mov_pp r2.x, c0.x
  r0h.x = mad(-MinZ_MaxZRatio.x, r0.x, -r2h.x);                        // mad_pp r0.x, -c2.x, r0.x, -r2.x
  r0h.y = saturate(abs(r0h.x) * PackedParameters.y);                   // mul_sat_pp r0.y, r0_abs.x, c0.y
  r0h.x = (r0h.x >= 0) ? MinMaxBlurClamp.y : MinMaxBlurClamp.x;       // cmp_pp r0.x, r0.x, c8.y, c8.x
  r1h.w = pow(r0h.y, PackedParameters.z);                              // pow_pp r1.w, r0.y, c0.z
  r2h.x = min(r1h.w, r0h.x);                                          // min_pp r2.x, r1.w, r0.x
  r0h.x = max(PackedParameters.w, r2h.x);                              // max_pp r0.x, c0.w, r2.x
  r0.x = saturate(r0h.x * 5);                                         // mul_sat r0.x, r0.x, c1.x
  r0.x = 1 - r0.x;                                                     // add r0.x, -r0.x, c3.x
  r0.yz = max(i.texcoord1.zw, HalfResMaskRect.xy);                     // max r0.yz, v1.xzww, c12.xxyw
  r2.xy = min(HalfResMaskRect.zw, r0.yz);                              // min r2.xy, c12.zwzw, r0.yzzw
  r3h = tex2D(LowResPostProcessBuffer, r2.xy);                         // texld_pp r3, r2, s4
  r0.yzw = mad(r3h.xyz, -4, r1h.xyz);                                  // mad r0.yzw, r3.xxyz, -c3.z, r1.xxyz
  r1.xyz = r3h.xyz * 4;                                                // mul r1.xyz, r3, c3.z
  r0h.yzw = mad(r3h.w, r0.yzw, r1.xyz);                               // mad_pp r0.yzw, r3.w, r0, r1.xxyz
  r1.xy = r2.xy * float2(0.5, 1) + float2(0.5, 0);                    // mad r1.xy, r2, c3.wxzw, c3.wyzw
  r1.zw = r2.xy * float2(0.5, 1);                                     // mul r1.zw, r2.xyxy, c3.xywx
  r2 = tex2D(BokehDOFLayerTexture, r1.zw);                             // texld r2, r1.zwzw, s2
  r1 = tex2D(BokehDOFLayerTexture, r1.xy);                             // texld r1, r1, s2
  r3.x = r1.w - 0.00100000005;                                        // add r3.x, r1.w, c1.y
  r3.y = rcp(r1.w);                                                    // rcp r3.y, r1.w
  r3.x = (r3.x >= 0) ? r3.y : 1000;                                   // cmp r3.x, r3.x, r3.y, c1.z
  r1.xyz = mad(r1.xyz, r3.x, -r0h.yzw);                               // mad r1.xyz, r1, r3.x, -r0.yzww
  r1.w = saturate(r1.w * DOFKernelSize.y);                             // mul_sat r1.w, r1.w, c13.y
  r1.xyz = mad(r1.w, r1.xyz, r0h.yzw);                                // mad r1.xyz, r1.w, r1, r0.yzww
  r3.xyz = r0h.yzw - r1.xyz;                                          // add r3.xyz, r0.yzww, -r1
  r1.w = 0;                                                            // mov r1.w, c3.y
  r3.w = 1;                                                            // mov r3.w, c3.x
  r1 = mad(r0.x, r3, r1);                                             // mad r1, r0.x, r3, r1
  r0.x = r2.w - 0.00100000005;                                        // add r0.x, r2.w, c1.y
  r3.x = rcp(r2.w);                                                    // rcp r3.x, r2.w
  r0.x = (r0.x >= 0) ? r3.x : 1000;                                   // cmp r0.x, r0.x, r3.x, c1.z
  r3.xyz = r2.xyz * r0.x;                                             // mul r3.xyz, r0.x, r2
  r0.x = saturate(r2.w * DOFKernelSize.y);                             // mul_sat r0.x, r2.w, c13.y
  r3.w = 0;                                                            // mov r3.w, c3.y
  r2 = lerp(r1, r3, r0.x);                                            // lrp r2, r0.x, r3, r1
  r1h.xyz = lerp(r2.xyz, r0h.yzw, r2.w);                              // lrp_pp r1.xyz, r2.w, r0.yzww, r2
  r0h.xyz = min(r1h.xyz, 65503.0h);                                   // min_pp r0.xyz, r1, c1.w
  r0h.w = dot(r0h.xyz, c4.xyz);                                       // dp3_pp r0.w, r0, c4
  r0h.w *= -3;                                                         // mul_pp r0.w, r0.w, c4.w
  r0h.w = exp2(r0h.w);                                                 // exp_pp r0.w, r0.w
  r0h.w = saturate(r0h.w * BloomTintAndScreenBlendThreshold.w);       // mul_sat_pp r0.w, r0.w, c9.w
  r1 = tex2D(FilterColor1Texture, i.texcoord.zw);                      // texld r1, v0.zwzw, s1
  r1.xyz *= BloomTintAndScreenBlendThreshold.xyz;                     // mul r1.xyz, r1, c9
  r1h.xyz = r1.xyz * 4;                                                // mul_pp r1.xyz, r1, c3.z
  r0h.xyz = mad(r1h.xyz, r0h.w, r0h.xyz);                             // mad_pp r0.xyz, r1, r0.w, r0

  r1h = r0h.zzxy - ImageAdjustments2.z;                                // add_pp r1, r0.zzxy, -c10.z
  r1h = saturate(r1h * 10000);                                        // mul_sat_pp r1, r1, c5.x
  r2h.xyz = r0h.xyz + ImageAdjustments2.x;                             // add_pp r2.xyz, r0, c10.x
  r3.z = rcp(abs(r2h.x));                                              // rcp r3.z, r2_abs.x
  r3.w = rcp(abs(r2h.y));                                              // rcp r3.w, r2_abs.y
  r3.xy = rcp(abs(r2h.zz));                                            // rcp r3.xy, r2_abs.z
  r2h = r0h.zzxy * r3;                                                 // mul_pp r2, r0.zzxy, r3

  r0h.xyz *= ImageAdjustments2.w;                                      // mul_pp r0.xyz, r0, c10.w

  r3.x = log2(r0h.x);                                                  // log r3.x, r0.x
  r3.y = log2(r0h.y);                                                  // log r3.y, r0.y
  r3.z = log2(r0h.z);                                                  // log r3.z, r0.z
  r0.xyz = r3.xyz * 0.454545468;                                      // mul r0.xyz, r3, c5.y
  r3h.z = exp2(r0.x);                                                  // exp_pp r3.z, r0.x
  r3h.w = exp2(r0.y);                                                  // exp_pp r3.w, r0.y
  r3h.xy = exp2(r0.zz);                                                // exp_pp r3.xy, r0.z
  r0h = r2h.yyzw * ImageAdjustments2.y - r3h.yyzw;                    // mad_pp r0, r2.yyzw, c10.y, -r3.yyzw
  r0h = mad(r1h, r0h, r3h);                                           // mad_pp r0, r1, r0, r3
  r1 = r2h * ImageAdjustments2.y - r0h.yyzw;                           // mad r1, r2, c10.y, -r0.yyzw
  r0h = saturate(ImageAdjustments3.x * r1 + r0h);                     // mad_sat_pp r0, c11.x, r1, r0

  r1.xyw = (r0h.xwzz * float4(14.9998999, 0.9375, 0.9375, 0.05859375)).xyw;  // mul r1.xyw, r0.xwzz, c6.xzzy
  r0.x = frac(r1.x);                                                    // frc r0.x, r1.x
  r0.x = -r0.x + r1.x;                                                  // add r0.x, -r0.x, r1.x
  r1.x = mad(r0.x, 0.0625, r1.w);                                      // mad r1.x, r0.x, c5.w, r1.w
  r0.x = mad(r0h.y, 15, -r0.x);                                       // mad r0.x, r0.y, c5.z, -r0.x
  r1 = r1.xyxy + float4(0.001953125, 0.03125, 0.064453125, 0.03125);   // add r1, r1.xyxy, c7.xyzy
  r2h = tex2D(ColorGradingLUT, r1.xy);                                 // texld_pp r2, r1, s3
  r1h = tex2D(ColorGradingLUT, r1.zw);                                 // texld_pp r1, r1.zwzw, s3
  r3h.xyz = lerp(r2h.xyz, r1h.xyz, r0.x);                              // lrp_pp r3.xyz, r0.x, r1, r2
  oh.w = dot(r3h.xyz, c14.xyz);                                        // dp3_pp oC0.w, r3, c14
  oh.xyz = r3h.xyz;                                                     // mov_pp oC0.xyz, r3

  // CUSTOM: start from the vanilla LUT code values. The intermediate pass
  // applies the selected display transfer and scene/UI scale before HUD draws.
  oh.rgb = renodx::draw::RenderIntermediatePass(renodx::color::srgb::DecodeSafe(oh.rgb));

  return oh;
}

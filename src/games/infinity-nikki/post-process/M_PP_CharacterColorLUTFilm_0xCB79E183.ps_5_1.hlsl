// =============================================================
// Variant: Fragment_FPostProcessMaterialPS_FLocalVertexFactory_PERM0_8FEA537B
// Stage: Fragment
// ShaderIndex: 7394
// PermutationId: 0
// ShaderHash: 8FEA537BDD369C461E18F61DD986AA45359A367B
// ShaderType: FPostProcessMaterialPS
// VertexFactoryType: FLocalVertexFactory
// =============================================================
#include "./postfx.hlsli"

cbuffer type_Globals : register(b0, space0)
{
    float4 _Globals_Stripped_0[11] : packoffset(c0);
};

cbuffer type_View : register(b1, space0)
{
    float4 View_Stripped_0[140] : packoffset(c0);
};

cbuffer type_MaterialCollectionAA623B954FA531F223A804844C48496E : register(b2, space0)
{
    float4 MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[14u] : packoffset(c0);
};

cbuffer type_Material : register(b3, space0)
{
    float B_LUTIntensity : packoffset(c0);
    float UseSecondLut : packoffset(c0.y);
    float B_Middle_Point_rcp : packoffset(c0.z);
    float B_New_Middle_Value : packoffset(c0.w);
    float B_New_Black_Value_min_B_New_Middle_Value : packoffset(c1);
    float B_Middle_Point_rcp_one_minus : packoffset(c1.y);
    float B_New_White_Value : packoffset(c1.z);
    float C_LUTIntensity : packoffset(c1.w);
    float C_Middle_Point_rcp : packoffset(c2);
    float C_New_Middle_Value : packoffset(c2.y);
    float C_New_Black_Value_min_C_New_Middle_Value : packoffset(c2.z);
    float C_Middle_Point_rcp_one_minus : packoffset(c2.w);
    float C_New_White_Value : packoffset(c3);
    float SelectionColor_w : packoffset(c3.y);
    float Material_Unmapped_at_56 : packoffset(c3.z);
    float Material_Unmapped_at_60 : packoffset(c3.w);
    float3 SelectionColor_xyz : packoffset(c4);
    float RefractionDepthBias : packoffset(c4.w);
};

Texture2D<float4> FPostProcessMaterialPS_T0 : register(t0, space0);
Texture2D<float4> FPostProcessMaterialPS_T1 : register(t1, space0);
Texture2D<uint4> SceneTexturesStruct_CustomStencilTexture : register(t2, space0);
Texture2D<float4> FPostProcessMaterialPS_T3 : register(t3, space0);
Texture2D<float4> FPostProcessMaterialPS_T4 : register(t4, space0);
Texture2D<float4> FPostProcessMaterialPS_T5 : register(t5, space0);
Texture2D<float4> FPostProcessMaterialPS_T6 : register(t6, space0);
Texture2D<float4> FPostProcessMaterialPS_T7 : register(t7, space0);
SamplerState sampler_LinearClamp : register(s0, space0);
SamplerState sampler_LinearRepeat : register(s1, space0);
SamplerState sampler_LinearMirror : register(s2, space0);
SamplerState sampler_LinearMirrorOnce : register(s3, space0);
SamplerState sampler_PointClamp : register(s4, space0);
SamplerState sampler_PointRepeat : register(s5, space0);

static float4 gl_FragCoord;
static float4 SV_Target;

struct SPIRV_Cross_Input
{
    float4 gl_FragCoord : SV_Position;
};

struct SPIRV_Cross_Output
{
    float4 SV_Target : SV_Target0;
};

float _64(uint _63)
{
    return float(uint(_63));
}

float _70(uint _69)
{
    return float(int(_69));
}

float _77(float3 _75, float3 _76)
{
    precise float _81 = _75.x * _76.x;
    return mad(_75.z, _76.z, mad(_75.y, _76.y, _81));
}

void frag_main()
{
    uint4 _95 = asuint(_Globals_Stripped_0[10u]);
    float _112 = (gl_FragCoord.x - _64(_95.x)) * asfloat(_95.z);
    float _113 = (gl_FragCoord.y - _64(_95.y)) * asfloat(_95.w);
    uint4 _117 = asuint(View_Stripped_0[136u]);
    uint4 _125 = asuint(View_Stripped_0[135u]);
    uint4 _134 = asuint(_Globals_Stripped_0[5u]);
    float4 _152 = FPostProcessMaterialPS_T7.Sample(sampler_PointRepeat, float2(mad(_112, asfloat(_134.z), asfloat(_134.x)), mad(_113, asfloat(_134.w), asfloat(_134.y))));

    _152.xyz = ScaleSceneInverse(_152.xyz);
    float3 unclamped = _152.xyz;
    _152.xyz = saturate(ToneMapMaxCLL(unclamped));

    float _154 = _152.x;
    float _155 = _152.y;
    float _156 = _152.z;
    uint4 _162 = asuint(View_Stripped_0[139u]);
    float _167 = mad(_112, asfloat(_117.x), asfloat(_125.x)) * asfloat(_162.z);
    float _168 = mad(_113, asfloat(_117.y), asfloat(_125.y)) * asfloat(_162.w);
    float4 _173 = FPostProcessMaterialPS_T1.SampleLevel(sampler_LinearClamp, float2(_167, _168), 0.0f);
    float _175 = _173.x;
    float _185 = asfloat(asuint(View_Stripped_0[66u].z));
    float _191 = -asfloat(asuint(View_Stripped_0[66u].w));
    float _197 = asfloat(asuint(View_Stripped_0[66u].x));
    float _202 = asfloat(asuint(View_Stripped_0[66u].y));
    float4 _209 = FPostProcessMaterialPS_T0.SampleLevel(sampler_LinearClamp, float2(_167, _168), 0.0f);
    float _211 = _209.x;
    float _228 = ((1.0f / mad(_175, _185, _191)) + mad(_175, _197, _202)) - ((1.0f / mad(_211, _185, _191)) + mad(_211, _197, _202));
    bool _237 = (abs(_228 - 20.0f) > 9.9999997473787516355514526367188e-06f) && (!(_228 >= 20.0f));
    float _249 = min(_64(SceneTexturesStruct_CustomStencilTexture.Load(int3(uint2(uint(_167 * asfloat(_162.x)), uint(_168 * asfloat(_162.y))), 0u)).y), 1.0f);
    float _250 = _156 * 63.0f;
    float _252 = floor(_250);
    float _255 = floor(_252 * 0.125f);
    float _259 = ceil(_250);
    float _260 = frac(_250);
    float _262 = floor(_259 * 0.125f);
    float _265 = mad(_154, 0.123046882450580596923828125f, 0.0009765625f);
    float _268 = mad(_155, 0.123046882450580596923828125f, 0.0009765625f);
    float _269 = mad(mad(-_255, 8.0f, _252), 0.125f, _265);
    float _270 = mad(_255, 0.125f, _268);
    float _271 = mad(mad(-_262, 8.0f, _259), 0.125f, _265);
    float _272 = mad(_262, 0.125f, _268);
    float4 _277 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_271, _272));
    float4 _285 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_269, _270));
    float _287 = _285.x;
    float _288 = _285.y;
    float _289 = _285.z;
    float4 _310 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_271, _272));
    float4 _317 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_269, _270));
    float _319 = _317.x;
    float _320 = _317.y;
    float _321 = _317.z;
    float _333 = mad(C_LUTIntensity, mad(_260, _310.x - _319, _319) - _154, _154);
    float _334 = mad(C_LUTIntensity, mad(_260, _310.y - _320, _320) - _155, _155);
    float _335 = mad(C_LUTIntensity, mad(_260, _310.z - _321, _321) - _156, _156);
    float _344 = mad((mad(C_LUTIntensity, mad(_260, _277.x - _287, _287) - _154, _154) - _333) * UseSecondLut, 0.5f, _333);
    float _346 = mad((mad(C_LUTIntensity, mad(_260, _277.y - _288, _288) - _155, _155) - _334) * UseSecondLut, 0.5f, _334);
    float _347 = mad((mad(C_LUTIntensity, mad(_260, _277.z - _289, _289) - _156, _156) - _335) * UseSecondLut, 0.5f, _335);
    float _357 = clamp(_344 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _358 = clamp(_346 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _359 = clamp(_347 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _374 = C_New_Middle_Value - C_New_White_Value;
    float _380 = C_New_Middle_Value - C_New_Black_Value_min_C_New_Middle_Value;
    float _381 = mad(_357, _380, C_New_Black_Value_min_C_New_Middle_Value);
    float _382 = mad(_358, _380, C_New_Black_Value_min_C_New_Middle_Value);
    float _383 = mad(_359, _380, C_New_Black_Value_min_C_New_Middle_Value);
    float4 _399 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_271, _272));
    float4 _406 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_269, _270));
    float _408 = _406.x;
    float _409 = _406.y;
    float _410 = _406.z;
    float4 _430 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_271, _272));
    float4 _437 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_269, _270));
    float _439 = _437.x;
    float _440 = _437.y;
    float _441 = _437.z;
    float _453 = mad(B_LUTIntensity, mad(_260, _430.x - _439, _439) - _154, _154);
    float _454 = mad(B_LUTIntensity, mad(_260, _430.y - _440, _440) - _155, _155);
    float _455 = mad(B_LUTIntensity, mad(_260, _430.z - _441, _441) - _156, _156);
    float _462 = mad((mad(B_LUTIntensity, mad(_260, _399.x - _408, _408) - _154, _154) - _453) * UseSecondLut, 0.5f, _453);
    float _463 = mad((mad(B_LUTIntensity, mad(_260, _399.y - _409, _409) - _155, _155) - _454) * UseSecondLut, 0.5f, _454);
    float _464 = mad((mad(B_LUTIntensity, mad(_260, _399.z - _410, _410) - _156, _156) - _455) * UseSecondLut, 0.5f, _455);
    float _471 = clamp(_462 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _472 = clamp(_463 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _473 = clamp(_464 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _497 = B_New_Middle_Value - B_New_Black_Value_min_B_New_Middle_Value;
    float _498 = B_New_Middle_Value - B_New_White_Value;
    float _502 = mad(_471, _497, B_New_Black_Value_min_B_New_Middle_Value);
    float _503 = mad(_472, _497, B_New_Black_Value_min_B_New_Middle_Value);
    float _504 = mad(_473, _497, B_New_Black_Value_min_B_New_Middle_Value);
    float _511 = clamp(mad(floor(_471), mad(clamp((1.0f - _462) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _498, B_New_White_Value) - _502, _502), 0.0f, 1.0f);
    float _512 = clamp(mad(floor(_472), mad(clamp((1.0f - _463) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _498, B_New_White_Value) - _503, _503), 0.0f, 1.0f);
    float _513 = clamp(mad(floor(_473), mad(clamp((1.0f - _464) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _498, B_New_White_Value) - _504, _504), 0.0f, 1.0f);
    float _530 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[13u].z));
    float _531 = mad(_530, (_237 ? mad(clamp(mad(floor(_357), mad(clamp((1.0f - _344) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _374, C_New_White_Value) - _381, _381), 0.0f, 1.0f) - _511, _249, _511) : _511) - _154, _154);
    float _532 = mad(_530, (_237 ? mad(clamp(mad(floor(_358), mad(clamp((1.0f - _346) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _374, C_New_White_Value) - _382, _382), 0.0f, 1.0f) - _512, _249, _512) : _512) - _155, _155);
    float _533 = mad(_530, (_237 ? mad(clamp(mad(floor(_359), mad(clamp((1.0f - _347) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _374, C_New_White_Value) - _383, _383), 0.0f, 1.0f) - _513, _249, _513) : _513) - _156, _156);
    float _542 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[9u].y));
    float _553 = max(mad(mad(min(_531, min(_533, _532)) - max(max(_533, _532), _531), _70(((_542 < 0.0f) ? 4294967295u : 0u) + uint(_542 > 0.0f)), 1.0f), _542, 1.0f), 0.0f);
    float _555 = _77(float3(_531, _532, _533), float3(0.21265600621700286865234375f, 0.715157985687255859375f, 0.072186000645160675048828125f));
    float _563 = mad(_553, _531 - _555, _555);
    float _564 = mad(_553, _532 - _555, _555);
    float _565 = mad(_553, _533 - _555, _555);


    SV_Target.x = max(mad(SelectionColor_w, SelectionColor_xyz.x - _563, _563), 0.0f);
    SV_Target.y = max(mad(SelectionColor_w, SelectionColor_xyz.y - _564, _564), 0.0f);
    SV_Target.z = max(mad(SelectionColor_w, SelectionColor_xyz.z - _565, _565), 0.0f);
    SV_Target.w = 1.0f;
    SV_Target.xyz = renodx::tonemap::UpgradeToneMap(
        unclamped,
        saturate(ToneMapMaxCLL(unclamped)),
        SV_Target.xyz,
        1.f);
    SV_Target.xyz = ScaleScene(SV_Target.xyz);
}

SPIRV_Cross_Output main(SPIRV_Cross_Input stage_input)
{
    gl_FragCoord = stage_input.gl_FragCoord;
    gl_FragCoord.w = 1.0 / gl_FragCoord.w;
    frag_main();
    SPIRV_Cross_Output stage_output;
    stage_output.SV_Target = SV_Target;
    return stage_output;
}

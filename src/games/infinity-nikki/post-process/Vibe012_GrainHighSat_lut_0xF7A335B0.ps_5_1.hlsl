// =============================================================
// Variant: Fragment_FPostProcessMaterialPS_FLocalVertexFactory_PERM0_A66D564D
// Stage: Fragment
// ShaderIndex: 14189
// PermutationId: 0
// ShaderHash: A66D564D3F9EF97356394C574A11467F7F20EBDD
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
Texture2D<float4> FPostProcessMaterialPS_T8 : register(t8, space0);
Texture2D<float4> FPostProcessMaterialPS_T9 : register(t9, space0);
SamplerState sampler_LinearClamp : register(s0, space0);
SamplerState sampler_LinearRepeat : register(s1, space0);
SamplerState sampler_LinearMirror : register(s2, space0);
SamplerState sampler_LinearMirrorOnce : register(s3, space0);
SamplerState sampler_PointClamp : register(s4, space0);
SamplerState sampler_PointRepeat : register(s5, space0);
SamplerState sampler_PointMirror : register(s6, space0);
SamplerState sampler_PointMirrorOnce : register(s7, space0);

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

float _68(uint _67)
{
    return float(uint(_67));
}

float _74(uint _73)
{
    return float(int(_73));
}

float _81(float3 _79, float3 _80)
{
    precise float _85 = _79.x * _80.x;
    return mad(_79.z, _80.z, mad(_79.y, _80.y, _85));
}

void frag_main()
{
    uint4 _99 = asuint(_Globals_Stripped_0[10u]);
    float _116 = (gl_FragCoord.x - _68(_99.x)) * asfloat(_99.z);
    float _117 = (gl_FragCoord.y - _68(_99.y)) * asfloat(_99.w);
    uint4 _120 = asuint(_Globals_Stripped_0[5u]);
    uint4 _134 = asuint(View_Stripped_0[136u]);
    uint4 _142 = asuint(View_Stripped_0[135u]);
    uint4 _152 = asuint(View_Stripped_0[139u]);
    float _157 = mad(_116, asfloat(_134.x), asfloat(_142.x)) * asfloat(_152.z);
    float _158 = mad(_117, asfloat(_134.y), asfloat(_142.y)) * asfloat(_152.w);
    float4 _166 = FPostProcessMaterialPS_T9.Sample(sampler_PointMirrorOnce, float2(mad(_116, asfloat(_120.z), asfloat(_120.x)), mad(_117, asfloat(_120.w), asfloat(_120.y))));

    _166.xyz = ScaleSceneInverse(_166.xyz);
    float3 unclamped = _166.xyz;
    _166.xyz = saturate(ToneMapMaxCLL(unclamped));

    float _168 = _166.x;
    float _169 = _166.y;
    float _170 = _166.z;
    float _173 = _170 * 63.0f;
    float _175 = floor(_173);
    float _178 = floor(_175 * 0.125f);
    float _182 = ceil(_173);
    float _183 = frac(_173);
    float _185 = floor(_182 * 0.125f);
    float _188 = mad(_168, 0.123046882450580596923828125f, 0.0009765625f);
    float _191 = mad(_169, 0.123046882450580596923828125f, 0.0009765625f);
    float _192 = mad(mad(-_178, 8.0f, _175), 0.125f, _188);
    float _193 = mad(_178, 0.125f, _191);
    float _194 = mad(mad(-_185, 8.0f, _182), 0.125f, _188);
    float _195 = mad(_185, 0.125f, _191);
    float4 _200 = FPostProcessMaterialPS_T7.Sample(sampler_PointRepeat, float2(_194, _195));
    float4 _208 = FPostProcessMaterialPS_T7.Sample(sampler_PointRepeat, float2(_192, _193));
    float _210 = _208.x;
    float _211 = _208.y;
    float _212 = _208.z;
    float4 _234 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_194, _195));
    float4 _241 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_192, _193));
    float _243 = _241.x;
    float _244 = _241.y;
    float _245 = _241.z;
    float _257 = mad(C_LUTIntensity, mad(_183, _234.x - _243, _243) - _168, _168);
    float _258 = mad(C_LUTIntensity, mad(_183, _234.y - _244, _244) - _169, _169);
    float _259 = mad(C_LUTIntensity, mad(_183, _234.z - _245, _245) - _170, _170);
    float _268 = mad((mad(C_LUTIntensity, mad(_183, _200.x - _210, _210) - _168, _168) - _257) * UseSecondLut, 0.5f, _257);
    float _270 = mad((mad(C_LUTIntensity, mad(_183, _200.y - _211, _211) - _169, _169) - _258) * UseSecondLut, 0.5f, _258);
    float _271 = mad((mad(C_LUTIntensity, mad(_183, _200.z - _212, _212) - _170, _170) - _259) * UseSecondLut, 0.5f, _259);
    float4 _275 = FPostProcessMaterialPS_T8.Sample(sampler_PointMirror, float2(_194, _195));
    float4 _282 = FPostProcessMaterialPS_T8.Sample(sampler_PointMirror, float2(_192, _193));
    float _284 = _282.x;
    float _285 = _282.y;
    float _286 = _282.z;
    float _306 = mad(mad(B_LUTIntensity, mad(_183, _275.x - _284, _284) - _168, _168) - _268, 0.5f, _268);
    float _307 = mad(mad(B_LUTIntensity, mad(_183, _275.y - _285, _285) - _169, _169) - _270, 0.5f, _270);
    float _308 = mad(mad(B_LUTIntensity, mad(_183, _275.z - _286, _286) - _170, _170) - _271, 0.5f, _271);
    float _319 = clamp(_306 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _320 = clamp(_307 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _321 = clamp(_308 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _336 = C_New_Middle_Value - C_New_White_Value;
    float _342 = C_New_Middle_Value - C_New_Black_Value_min_C_New_Middle_Value;
    float _343 = mad(_319, _342, C_New_Black_Value_min_C_New_Middle_Value);
    float _344 = mad(_320, _342, C_New_Black_Value_min_C_New_Middle_Value);
    float _345 = mad(_321, _342, C_New_Black_Value_min_C_New_Middle_Value);
    float4 _361 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_194, _195));
    float4 _368 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_192, _193));
    float _370 = _368.x;
    float _371 = _368.y;
    float _372 = _368.z;
    float4 _390 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_194, _195));
    float4 _397 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_192, _193));
    float _399 = _397.x;
    float _400 = _397.y;
    float _401 = _397.z;
    float _413 = mad(B_LUTIntensity, mad(_183, _390.x - _399, _399) - _168, _168);
    float _414 = mad(B_LUTIntensity, mad(_183, _390.y - _400, _400) - _169, _169);
    float _415 = mad(B_LUTIntensity, mad(_183, _390.z - _401, _401) - _170, _170);
    float _422 = mad((mad(B_LUTIntensity, mad(_183, _361.x - _370, _370) - _168, _168) - _413) * UseSecondLut, 0.5f, _413);
    float _423 = mad((mad(B_LUTIntensity, mad(_183, _361.y - _371, _371) - _169, _169) - _414) * UseSecondLut, 0.5f, _414);
    float _424 = mad((mad(B_LUTIntensity, mad(_183, _361.z - _372, _372) - _170, _170) - _415) * UseSecondLut, 0.5f, _415);
    float4 _428 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_194, _195));
    float4 _435 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_192, _193));
    float _437 = _435.x;
    float _438 = _435.y;
    float _439 = _435.z;
    float _457 = mad(mad(B_LUTIntensity, mad(_183, _428.x - _437, _437) - _168, _168) - _422, 0.5f, _422);
    float _458 = mad(mad(B_LUTIntensity, mad(_183, _428.y - _438, _438) - _169, _169) - _423, 0.5f, _423);
    float _459 = mad(mad(B_LUTIntensity, mad(_183, _428.z - _439, _439) - _170, _170) - _424, 0.5f, _424);
    float _466 = clamp(_457 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _467 = clamp(_458 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _468 = clamp(_459 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _492 = B_New_Middle_Value - B_New_Black_Value_min_B_New_Middle_Value;
    float _493 = B_New_Middle_Value - B_New_White_Value;
    float _497 = mad(_466, _492, B_New_Black_Value_min_B_New_Middle_Value);
    float _498 = mad(_467, _492, B_New_Black_Value_min_B_New_Middle_Value);
    float _499 = mad(_468, _492, B_New_Black_Value_min_B_New_Middle_Value);
    float _506 = clamp(mad(floor(_466), mad(clamp((1.0f - _457) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _493, B_New_White_Value) - _497, _497), 0.0f, 1.0f);
    float _507 = clamp(mad(floor(_467), mad(clamp((1.0f - _458) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _493, B_New_White_Value) - _498, _498), 0.0f, 1.0f);
    float _508 = clamp(mad(floor(_468), mad(clamp((1.0f - _459) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _493, B_New_White_Value) - _499, _499), 0.0f, 1.0f);
    float4 _516 = FPostProcessMaterialPS_T1.SampleLevel(sampler_LinearClamp, float2(_157, _158), 0.0f);
    float _518 = _516.x;
    float _527 = asfloat(asuint(View_Stripped_0[66u].z));
    float _533 = -asfloat(asuint(View_Stripped_0[66u].w));
    float _539 = asfloat(asuint(View_Stripped_0[66u].x));
    float _544 = asfloat(asuint(View_Stripped_0[66u].y));
    float4 _550 = FPostProcessMaterialPS_T0.SampleLevel(sampler_LinearClamp, float2(_157, _158), 0.0f);
    float _552 = _550.x;
    float _569 = ((1.0f / mad(_518, _527, _533)) + mad(_518, _539, _544)) - ((1.0f / mad(_552, _527, _533)) + mad(_552, _539, _544));
    bool _578 = (!(_569 >= 20.0f)) && (abs(_569 - 20.0f) > 9.9999997473787516355514526367188e-06f);
    float _590 = min(_68(SceneTexturesStruct_CustomStencilTexture.Load(int3(uint2(uint(_157 * asfloat(_152.x)), uint(_158 * asfloat(_152.y))), 0u)).y), 1.0f);
    float _604 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[13u].z));
    float _605 = mad(_604, (_578 ? mad(clamp(mad(floor(_319), mad(clamp((1.0f - _306) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _336, C_New_White_Value) - _343, _343), 0.0f, 1.0f) - _506, _590, _506) : _506) - _168, _168);
    float _606 = mad(_604, (_578 ? mad(clamp(mad(floor(_320), mad(clamp((1.0f - _307) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _336, C_New_White_Value) - _344, _344), 0.0f, 1.0f) - _507, _590, _507) : _507) - _169, _169);
    float _607 = mad(_604, (_578 ? mad(clamp(mad(floor(_321), mad(clamp((1.0f - _308) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _336, C_New_White_Value) - _345, _345), 0.0f, 1.0f) - _508, _590, _508) : _508) - _170, _170);
    float _616 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[9u].y));
    float _627 = max(mad(mad(min(_605, min(_607, _606)) - max(max(_607, _606), _605), _74(((_616 < 0.0f) ? 4294967295u : 0u) + uint(_616 > 0.0f)), 1.0f), _616, 1.0f), 0.0f);
    float _629 = _81(float3(_605, _606, _607), float3(0.21265600621700286865234375f, 0.715157985687255859375f, 0.072186000645160675048828125f));
    float _637 = mad(_627, _605 - _629, _629);
    float _638 = mad(_627, _606 - _629, _629);
    float _639 = mad(_627, _607 - _629, _629);
    SV_Target.x = max(mad(SelectionColor_w, SelectionColor_xyz.x - _637, _637), 0.0f);
    SV_Target.y = max(mad(SelectionColor_w, SelectionColor_xyz.y - _638, _638), 0.0f);
    SV_Target.z = max(mad(SelectionColor_w, SelectionColor_xyz.z - _639, _639), 0.0f);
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

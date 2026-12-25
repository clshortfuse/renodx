// =============================================================
// Variant: Fragment_FPostProcessMaterialPS_FLocalVertexFactory_PERM4_D780EA42
// Stage: Fragment
// ShaderIndex: 7396
// PermutationId: 4
// ShaderHash: D780EA421C3E12479A05E5317884A3B7CFF16AA4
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
    uint4 _101 = asuint(_Globals_Stripped_0[4u]);
    precise float _106 = gl_FragCoord.x * asfloat(_101.w);
    precise float _107 = gl_FragCoord.y * asfloat(_101.z);
    precise float _108 = _106 - 0.5f;
    precise float _110 = _107 - 0.5f;
    uint4 _113 = asuint(_Globals_Stripped_0[0u]);
    precise float _118 = _108 * asfloat(_113.x);
    precise float _119 = _108 * asfloat(_113.y);
    uint4 _122 = asuint(_Globals_Stripped_0[1u]);
    precise float _127 = _110 * asfloat(_122.x);
    precise float _128 = _110 * asfloat(_122.y);
    precise float _129 = _127 + _118;
    precise float _130 = _128 + _119;
    uint4 _134 = asuint(_Globals_Stripped_0[2u]);
    precise float _139 = asfloat(_134.x) * 0.0f;
    precise float _141 = asfloat(_134.y) * 0.0f;
    precise float _142 = _139 + _129;
    precise float _143 = _141 + _130;
    uint4 _147 = asuint(_Globals_Stripped_0[3u]);
    precise float _152 = _142 + asfloat(_147.x);
    precise float _153 = _143 + asfloat(_147.y);
    precise float _154 = _152 + 0.5f;
    precise float _155 = _153 + 0.5f;
    precise float _160 = _154 * asfloat(_101.x);
    precise float _161 = _155 * asfloat(_101.y);
    uint4 _165 = asuint(_Globals_Stripped_0[10u]);
    precise float _170 = _160 - _64(_165.x);
    precise float _171 = _161 - _64(_165.y);
    precise float _176 = _170 * asfloat(_165.z);
    precise float _177 = _171 * asfloat(_165.w);
    uint4 _181 = asuint(View_Stripped_0[136u]);
    precise float _186 = _176 * asfloat(_181.x);
    precise float _187 = _177 * asfloat(_181.y);
    uint4 _190 = asuint(_Globals_Stripped_0[5u]);
    float4 _207 = FPostProcessMaterialPS_T7.Sample(sampler_PointRepeat, float2(mad(_176, asfloat(_190.z), asfloat(_190.x)), mad(_177, asfloat(_190.w), asfloat(_190.y))));

    _207.xyz = ScaleSceneInverse(_207.xyz);
    float3 unclamped = _207.xyz;
    _207.xyz = saturate(ToneMapMaxCLL(unclamped));

    float _209 = _207.x;
    float _210 = _207.y;
    float _211 = _207.z;
    uint4 _217 = asuint(View_Stripped_0[135u]);
    precise float _222 = _186 + asfloat(_217.x);
    precise float _223 = _187 + asfloat(_217.y);
    uint4 _227 = asuint(View_Stripped_0[139u]);
    precise float _232 = _222 * asfloat(_227.z);
    precise float _233 = _223 * asfloat(_227.w);
    float4 _238 = FPostProcessMaterialPS_T1.SampleLevel(sampler_LinearClamp, float2(_232, _233), 0.0f);
    float _240 = _238.x;
    float _254 = asfloat(asuint(View_Stripped_0[66u].x));
    float _255 = asfloat(asuint(View_Stripped_0[66u].z));
    precise float _256 = _240 * _254;
    precise float _257 = _240 * _255;
    float _262 = asfloat(asuint(View_Stripped_0[66u].w));
    precise float _263 = _257 - _262;
    float _268 = asfloat(asuint(View_Stripped_0[66u].y));
    precise float _269 = _256 + _268;
    precise float _270 = 1.0f / _263;
    precise float _272 = _270 + _269;
    float4 _275 = FPostProcessMaterialPS_T0.SampleLevel(sampler_LinearClamp, float2(_232, _233), 0.0f);
    float _277 = _275.x;
    precise float _290 = _277 * _254;
    precise float _291 = _277 * _255;
    precise float _292 = _291 - _262;
    precise float _293 = _290 + _268;
    precise float _294 = 1.0f / _292;
    precise float _295 = _294 + _293;
    precise float _296 = _272 - _295;
    precise float _297 = _296 - 20.0f;
    bool _305 = (abs(_297) > 9.9999997473787516355514526367188e-06f) && (!(_296 >= 20.0f));
    float _317 = min(_64(SceneTexturesStruct_CustomStencilTexture.Load(int3(uint2(uint(_232 * asfloat(_227.x)), uint(_233 * asfloat(_227.y))), 0u)).y), 1.0f);
    float _318 = mad(_209, 0.123046882450580596923828125f, 0.0009765625f);
    float _321 = mad(_210, 0.123046882450580596923828125f, 0.0009765625f);
    float _322 = _211 * 63.0f;
    float _324 = floor(_322);
    float _327 = floor(_324 * 0.125f);
    float _331 = ceil(_322);
    float _332 = frac(_322);
    float _334 = floor(_331 * 0.125f);
    float _337 = mad(mad(-_327, 8.0f, _324), 0.125f, _318);
    float _338 = mad(_327, 0.125f, _321);
    float _339 = mad(mad(-_334, 8.0f, _331), 0.125f, _318);
    float _340 = mad(_334, 0.125f, _321);
    float4 _345 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_339, _340));
    float4 _353 = FPostProcessMaterialPS_T6.Sample(sampler_PointClamp, float2(_337, _338));
    float _355 = _353.x;
    float _356 = _353.y;
    float _357 = _353.z;
    float4 _378 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_339, _340));
    float4 _385 = FPostProcessMaterialPS_T5.Sample(sampler_LinearMirrorOnce, float2(_337, _338));
    float _387 = _385.x;
    float _388 = _385.y;
    float _389 = _385.z;
    float _401 = mad(C_LUTIntensity, mad(_332, _378.x - _387, _387) - _209, _209);
    float _402 = mad(C_LUTIntensity, mad(_332, _378.y - _388, _388) - _210, _210);
    float _403 = mad(C_LUTIntensity, mad(_332, _378.z - _389, _389) - _211, _211);
    float _412 = mad(UseSecondLut, (mad(C_LUTIntensity, mad(_332, _345.x - _355, _355) - _209, _209) - _401) * 0.5f, _401);
    float _413 = mad(UseSecondLut, (mad(C_LUTIntensity, mad(_332, _345.y - _356, _356) - _210, _210) - _402) * 0.5f, _402);
    float _414 = mad(UseSecondLut, (mad(C_LUTIntensity, mad(_332, _345.z - _357, _357) - _211, _211) - _403) * 0.5f, _403);
    float _424 = clamp(_412 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _425 = clamp(_413 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _426 = clamp(_414 * C_Middle_Point_rcp, 0.0f, 1.0f);
    float _441 = C_New_Middle_Value - C_New_White_Value;
    float _447 = C_New_Middle_Value - C_New_Black_Value_min_C_New_Middle_Value;
    float _448 = mad(_424, _447, C_New_Black_Value_min_C_New_Middle_Value);
    float _449 = mad(_425, _447, C_New_Black_Value_min_C_New_Middle_Value);
    float _450 = mad(_426, _447, C_New_Black_Value_min_C_New_Middle_Value);
    float4 _466 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_339, _340));
    float4 _473 = FPostProcessMaterialPS_T4.Sample(sampler_LinearMirror, float2(_337, _338));
    float _475 = _473.x;
    float _476 = _473.y;
    float _477 = _473.z;
    float4 _497 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_339, _340));
    float4 _504 = FPostProcessMaterialPS_T3.Sample(sampler_LinearRepeat, float2(_337, _338));
    float _506 = _504.x;
    float _507 = _504.y;
    float _508 = _504.z;
    float _520 = mad(B_LUTIntensity, mad(_332, _497.x - _506, _506) - _209, _209);
    float _521 = mad(B_LUTIntensity, mad(_332, _497.y - _507, _507) - _210, _210);
    float _522 = mad(B_LUTIntensity, mad(_332, _497.z - _508, _508) - _211, _211);
    float _529 = mad(UseSecondLut, (mad(B_LUTIntensity, mad(_332, _466.x - _475, _475) - _209, _209) - _520) * 0.5f, _520);
    float _530 = mad(UseSecondLut, (mad(B_LUTIntensity, mad(_332, _466.y - _476, _476) - _210, _210) - _521) * 0.5f, _521);
    float _531 = mad(UseSecondLut, (mad(B_LUTIntensity, mad(_332, _466.z - _477, _477) - _211, _211) - _522) * 0.5f, _522);
    float _537 = clamp(_529 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _538 = clamp(_530 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _539 = clamp(_531 * B_Middle_Point_rcp, 0.0f, 1.0f);
    float _561 = B_New_Middle_Value - B_New_Black_Value_min_B_New_Middle_Value;
    float _562 = B_New_Middle_Value - B_New_White_Value;
    float _566 = mad(_537, _561, B_New_Black_Value_min_B_New_Middle_Value);
    float _567 = mad(_538, _561, B_New_Black_Value_min_B_New_Middle_Value);
    float _568 = mad(_539, _561, B_New_Black_Value_min_B_New_Middle_Value);
    float _575 = clamp(mad(floor(_537), mad(clamp((1.0f - _529) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _562, B_New_White_Value) - _566, _566), 0.0f, 1.0f);
    float _576 = clamp(mad(floor(_538), mad(clamp((1.0f - _530) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _562, B_New_White_Value) - _567, _567), 0.0f, 1.0f);
    float _577 = clamp(mad(floor(_539), mad(clamp((1.0f - _531) * B_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _562, B_New_White_Value) - _568, _568), 0.0f, 1.0f);
    float _594 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[13u].z));
    float _595 = mad(_594, (_305 ? mad(clamp(mad(floor(_424), mad(clamp((1.0f - _412) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _441, C_New_White_Value) - _448, _448), 0.0f, 1.0f) - _575, _317, _575) : _575) - _209, _209);
    float _596 = mad(_594, (_305 ? mad(clamp(mad(floor(_425), mad(clamp((1.0f - _413) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _441, C_New_White_Value) - _449, _449), 0.0f, 1.0f) - _576, _317, _576) : _576) - _210, _210);
    float _597 = mad(_594, (_305 ? mad(clamp(mad(floor(_426), mad(clamp((1.0f - _414) * C_Middle_Point_rcp_one_minus, 0.0f, 1.0f), _441, C_New_White_Value) - _450, _450), 0.0f, 1.0f) - _577, _317, _577) : _577) - _211, _211);
    float _606 = asfloat(asuint(MaterialCollectionAA623B954FA531F223A804844C48496E_Stripped_0[9u].y));
    float _617 = max(mad(mad(min(_595, min(_597, _596)) - max(max(_597, _596), _595), _70(((_606 < 0.0f) ? 4294967295u : 0u) + uint(_606 > 0.0f)), 1.0f), _606, 1.0f), 0.0f);
    float _619 = _77(float3(_595, _596, _597), float3(0.21265600621700286865234375f, 0.715157985687255859375f, 0.072186000645160675048828125f));
    float _627 = mad(_617, _595 - _619, _619);
    float _628 = mad(_617, _596 - _619, _619);
    float _629 = mad(_617, _597 - _619, _619);
    SV_Target.x = max(mad(SelectionColor_w, SelectionColor_xyz.x - _627, _627), 0.0f);
    SV_Target.y = max(mad(SelectionColor_w, SelectionColor_xyz.y - _628, _628), 0.0f);
    SV_Target.z = max(mad(SelectionColor_w, SelectionColor_xyz.z - _629, _629), 0.0f);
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

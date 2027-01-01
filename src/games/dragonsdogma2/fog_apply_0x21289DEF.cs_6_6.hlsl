#include "./shared.h"

Texture2D<float> ReadonlyDepth : register(t0);

Texture2D<float4> ModifiedGBufferSRV : register(t1);

Texture2D<float4> BaseColorMetallicSRV : register(t2);

Texture2D<float4> NormalXNormalYRoughnessMiscSRV : register(t3);

Texture2D<float3> AmbientBRDF : register(t4);

Texture3D<float4> AerialPerspectiveTexture : register(t5);

Texture3D<float4> VolumetricFogTexture : register(t6);

Texture2D<float4> VolumetricParticleTexture : register(t7);

Texture2D<float4> ReflectionView : register(t8);

Texture2D<float3> HDRImage : register(t9);

Texture2D<uint> GISSRV : register(t10);

Texture2D<float> ReflectionAlpha : register(t11);

RWTexture2D<float3> HDRImageUAV : register(u0);

cbuffer SceneInfo : register(b0) {
  row_major float4x4 viewProjMat : packoffset(c000.x);
  row_major float3x4 transposeViewMat : packoffset(c004.x);
  row_major float3x4 transposeViewInvMat : packoffset(c007.x);
  float4 projElement[2] : packoffset(c010.x);
  float4 projInvElements[2] : packoffset(c012.x);
  row_major float4x4 viewProjInvMat : packoffset(c014.x);
  row_major float4x4 prevViewProjMat : packoffset(c018.x);
  float3 ZToLinear : packoffset(c022.x);
  float subdivisionLevel : packoffset(c022.w);
  float2 screenSize : packoffset(c023.x);
  float2 screenInverseSize : packoffset(c023.z);
  float2 cullingHelper : packoffset(c024.x);
  float cameraNearPlane : packoffset(c024.z);
  float cameraFarPlane : packoffset(c024.w);
  float4 viewFrustum[8] : packoffset(c025.x);
  float4 clipplane : packoffset(c033.x);
  float2 vrsVelocityThreshold : packoffset(c034.x);
  uint GPUVisibleMask : packoffset(c034.z);
  uint resolutionRatioPacked : packoffset(c034.w);
  float3 worldOffset : packoffset(c035.x);
  uint sceneInfoMisc : packoffset(c035.w);
  uint4 rayTracingParams : packoffset(c036.x);
  float4 sceneExtendedData : packoffset(c037.x);
  float2 projectionSpaceJitterOffset : packoffset(c038.x);
  uint blueNoiseJitterIndex : packoffset(c038.z);
  float tessellationParam : packoffset(c038.w);
  uint sceneInfoAdditionalFlags : packoffset(c039.x);
};

cbuffer EnvironmentInfo : register(b1) {
  uint timeMillisecond : packoffset(c000.x);
  uint frameCount : packoffset(c000.y);
  uint isOddFrame : packoffset(c000.z);
  uint reserveEnvironmentInfo : packoffset(c000.w);
  float breakingPBRSpecularIntensity : packoffset(c001.x);
  float breakingPBRIBLReflectanceBias : packoffset(c001.y);
  float breakingPBRIBLIntensity : packoffset(c001.z);
  float breakingPBRCubemapReflectionScale : packoffset(c001.w);
  uint vrsTier2Enable : packoffset(c002.x);
  uint dynamicTextureTableNullBlackHandle : packoffset(c002.y);
  uint prevTimeMillisecond : packoffset(c002.z);
  uint bindlessMaterialMaxNum : packoffset(c002.w);
  float rtLightRadius : packoffset(c003.x);
  float accurateVelocityDistanceSq : packoffset(c003.y);
  float EnvironmentInfoReserved1 : packoffset(c003.z);
  float EnvironmentInfoReserved2 : packoffset(c003.w);
  float4 userGlobalParams[32] : packoffset(c004.x);
  uint4 dynamicTextureTableHandles[256] : packoffset(c036.x);
  uint4 bakedResourceSharedTablesHandles[32] : packoffset(c292.x);
};

cbuffer CheckerBoardInfo : register(b2) {
  float2 cbr : packoffset(c000.x);
  float cbr_scale : packoffset(c000.z);
  float cbr_using : packoffset(c000.w);
  float2 cbr_padding : packoffset(c001.x);
  float cbr_mipmapReadjustRatio : packoffset(c001.z);
  int cbr_mipmapReadjustable : packoffset(c001.w);
};

cbuffer FFX_SSSR_Constants : register(b3) {
  uint2 g_buffer_dimensions : packoffset(c000.x);
  float2 g_inv_buffer_dimensions : packoffset(c000.z);
  float g_temporal_stability_factor : packoffset(c001.x);
  float g_depth_buffer_thickness : packoffset(c001.y);
  float g_roughness_threshold : packoffset(c001.z);
  float g_temporal_variance_threshold : packoffset(c001.w);
  uint g_frame_index : packoffset(c002.x);
  uint g_max_traversal_intersections : packoffset(c002.y);
  uint g_min_traversal_occupancy : packoffset(c002.z);
  uint g_most_detailed_mip : packoffset(c002.w);
  uint g_samples_per_quad : packoffset(c003.x);
  uint g_temporal_variance_guided_tracing_enabled : packoffset(c003.y);
  uint g_vignetting_enabled : packoffset(c003.z);
  float g_max_ray_length : packoffset(c003.w);
  float g_secondary_ray_offset : packoffset(c004.x);
  float g_fade_border_roughness : packoffset(c004.y);
  uint g_reserve_0 : packoffset(c004.z);
  uint g_reserve_1 : packoffset(c004.w);
};

cbuffer VolumetricParams : register(b4) {
  float3 SunColor : packoffset(c000.x);
  uint NumIntegrationSteps : packoffset(c000.w);
  float MieScatteringCoefficient : packoffset(c001.x);
  float MieExtinctionCoefficient : packoffset(c001.y);
  float MieMeanCosine : packoffset(c001.z);
  float MieScaleHeight : packoffset(c001.w);
  float3 RayleighScatteringCoefficient : packoffset(c002.x);
  float RayleighScaleHeight : packoffset(c002.w);
  float3 OzoneAbsorptionCoefficient : packoffset(c003.x);
  float PlanetRadius : packoffset(c003.w);
  float AerialPerspectiveStartDepth : packoffset(c004.x);
  float AtmosphereBlendTextureAlphaScale : packoffset(c004.y);
  float PrecomputationLerpWeight : packoffset(c004.z);
  float OuterAtmosphereRadius : packoffset(c004.w);
  float3 SunDirection : packoffset(c005.x);
  float CosSunAngularRadius : packoffset(c005.w);
  float4 AtmosphereFrustumRays[4] : packoffset(c006.x);
  uint3 AerialPerspectiveTextureSize : packoffset(c010.x);
  float DistanceScale : packoffset(c010.w);
  float3 InvAerialPerspectiveTextureSize : packoffset(c011.x);
  float AtmosphereLerpWeight : packoffset(c011.w);
  float4 AtmosphereDepthEncodingParams : packoffset(c012.x);
  float4 AtmosphereDepthDecodingParams : packoffset(c013.x);
  float3 AtmosphereBlendTextureColor : packoffset(c014.x);
  float CosViewZenithAngleOffset : packoffset(c014.w);
  float3 ZenithDirection : packoffset(c015.x);
  float HorizonAngle : packoffset(c015.w);
  float Height : packoffset(c016.x);
  float TexcoordForHeight : packoffset(c016.y);
  float CosSunZenithAngle : packoffset(c016.z);
  float TexcoordForCosSunZenithAngle : packoffset(c016.w);
  float3 CameraPosition : packoffset(c017.x);
  uint AtmosphereFlags : packoffset(c017.w);
  float3 AtmospherePad : packoffset(c018.x);
  float AerialPerspectiveIntensity : packoffset(c018.w);
  uint2 CloudscapePad : packoffset(c019.x);
  float CloudscapeShadowBoostMultiplier : packoffset(c019.z);
  uint CloudscapeShadowMapIDPlus1 : packoffset(c019.w);
  row_major float4x4 CloudscapeShadowVPMatrix : packoffset(c020.x);
  float4 FrustumCornerRays[4] : packoffset(c024.x);
  float4 DepthEncodingParams : packoffset(c028.x);
  float4 DepthDecodingParams : packoffset(c029.x);
  uint3 FrustumVolumeTextureSize : packoffset(c030.x);
  uint FrustumVolumeFlags : packoffset(c030.w);
  float3 InvFrustumVolumeTextureSize : packoffset(c031.x);
  float VFogCullingDistance : packoffset(c031.w);
  float2 VFogSampleOffset : packoffset(c032.x);
  float2 FrustumVolumePadding2 : packoffset(c032.z);
  uint FogParamsFlags : packoffset(c033.x);
  uint FogParamsHeightFogAlbedo : packoffset(c033.y);
  float FogParamsHeightFogDensity : packoffset(c033.z);
  float FogParamsHeightFogEccentricity : packoffset(c033.w);
  uint FogParamsHeightFogEmissiveColor : packoffset(c034.x);
  float FogParamsHeightFogEmissiveIntensity : packoffset(c034.y);
  float FogParamsHeightFogAttenuationByHeight : packoffset(c034.z);
  float FogParamsHeightFogReferenceAltitude : packoffset(c034.w);
  float2 FogParamsHeightFogPadding : packoffset(c035.x);
  float FogParamsHeightFogCutoffDistance : packoffset(c035.z);
  float FogParamsHeightFogTransitionFactor : packoffset(c035.w);
  float4 FogParamsHeightFogIntegratedHermiteCoefs : packoffset(c036.x);
  float4 FogParamsHeightFogIntegratedHermiteCoefsA : packoffset(c037.x);
  float3 FogParamsHeightFogIntegratedHermiteCoefsB : packoffset(c038.x);
  float FogParamsHeightFogIntegratedHermiteCoefsD : packoffset(c038.w);
  float2 FogParamsHeightFogIntegratedHermiteCoefsC : packoffset(c039.x);
  float2 FogParamsHeightFogHermiteCurveRange : packoffset(c039.z);
  float2 FogParamsHeightFogHermiteCurveMadd : packoffset(c040.x);
  float2 FogParamsHeightFogDensityOfCurveStartEnd : packoffset(c040.z);
  float4 FogParamsHeightFogIntegratedHermiteCoefsAForTaylor[3] : packoffset(c041.x);
  float3 FogParamsHeightFogCommonCoefsForTaylor : packoffset(c044.x);
  float FogParamsPadding : packoffset(c044.w);
};

cbuffer VolumetricParticleInjection : register(b5) {
  float3 vpiContribution : packoffset(c000.x);
  float vpiTransmittance : packoffset(c000.w);
  uint vpiEnable : packoffset(c001.x);
  float vpiAsymmetryParameter : packoffset(c001.y);
  float vpiCompositionRate : packoffset(c001.z);
  uint vpiReserved : packoffset(c001.w);
};

cbuffer FogParam : register(b6) {
  float3 fogInscatteringColor : packoffset(c000.x);
  float fogDensity : packoffset(c000.w);
  float fogHeightFalloff : packoffset(c001.x);
  float fogMaxOpacity : packoffset(c001.y);
  float fogStartDistance : packoffset(c001.z);
  float fogHeightStartDistance : packoffset(c001.w);
  float3 fogBlendInscatteringColor : packoffset(c002.x);
  float fogBlendEndDistance : packoffset(c002.w);
  float fogBlendInvRange : packoffset(c003.x);
  float fogSkyMaxOpacity : packoffset(c003.y);
  float fogSkyHeightFalloff : packoffset(c003.z);
  float fogSkyHeightStartDistance : packoffset(c003.w);
  float3 FMTInscatteringColor : packoffset(c004.x);
  float FMTDensity : packoffset(c004.w);
  float FMTHeightFalloff : packoffset(c005.x);
  float FMTMaxOpacity : packoffset(c005.y);
  float FMTStartDistance : packoffset(c005.z);
  float FMTHeightStartDistance : packoffset(c005.w);
  float3 maskPlanePos1 : packoffset(c006.x);
  float maskPlaneBlendRate : packoffset(c006.w);
  float3 maskPlanePos2 : packoffset(c007.x);
  float maskDistanceFalloff : packoffset(c007.w);
  float FMTMaxDistance : packoffset(c008.x);
  float FSSunMaskDetectSize : packoffset(c008.y);
  float FSBlendRate : packoffset(c008.z);
  float FSRayleigh : packoffset(c008.w);
  float3 FSSunScreenPos : packoffset(c009.x);
  float FSMie : packoffset(c009.w);
  float3 FSBetaR : packoffset(c010.x);
  float FSAsymmetryFactor : packoffset(c010.w);
  float3 FSBetaM : packoffset(c011.x);
  float FSAspectRatio : packoffset(c011.w);
  float2 FogReserved : packoffset(c012.x);
  float FSFovArFactor : packoffset(c012.z);
  float FSRcpSunMaskDistance : packoffset(c012.w);
};

SamplerState BilinearClamp : register(s5, space32);

[numthreads(64, 1, 1)]
void main(
  uint3 SV_DispatchThreadID : SV_DispatchThreadID,
  uint3 SV_GroupID : SV_GroupID,
  uint3 SV_GroupThreadID : SV_GroupThreadID,
  uint SV_GroupIndex : SV_GroupIndex
) {
  uint _31 = (uint)(SV_GroupID.x) << 3;
  uint _32 = (uint)(SV_GroupID.y) << 3;
  int _33 = (uint)(SV_GroupIndex) >> 2;
  int _34 = (uint)(SV_GroupIndex) & 1;
  int _35 = _33 & 6;
  int _36 = _35 | _34;
  int _37 = (uint)(SV_GroupIndex) >> 1;
  int _38 = _37 & 3;
  int _39 = (uint)(SV_GroupIndex) >> 3;
  int _40 = _39 & 4;
  int _41 = _38 | _40;
  int _42 = _36 | _31;
  int _43 = _41 | _32;
  float3 _45 = HDRImage.Load(int3(_42, _43, 0));
  float _50 = ReadonlyDepth.Load(int3(_42, _43, 0));
  float _52 = float((uint)_42);
  float _53 = float((uint)_43);
  bool _56 = !(cbr_using == 0.0f);
  float _68;
  float _158;
  float _159;
  float _160;
  float _161;
  float _222;
  float _223;
  float _243;
  half _244;
  float _268;
  float _269;
  float _276;
  float _277;
  float _278;
  float _331;
  float _332;
  float _333;
  float _429;
  float _430;
  float _431;
  float _432;
  float _461;
  float _475;
  float _476;
  float _477;
  float _478;
  float _573;
  float _574;
  float _600;
  float _601;
  float _602;
  float _603;
  float _612;
  float _613;
  float _614;
  float _615;
  if (_56) {
    int _59 = int(_53);
    uint _62 = (int)(isOddFrame) + _59;
    int _63 = _62 & 1;
    float _64 = float((uint)_63);
    float _65 = _64 * 0.5f;
    float _66 = _65 + 0.25f;
    _68 = _66;
  } else {
    _68 = 0.5f;
  }
  float _69 = _52 + _68;
  float _70 = _53 + 0.5f;
  float _74 = _69 * 2.0f;
  float _75 = _74 * screenInverseSize.x;
  float _76 = screenInverseSize.y * _70;
  float _77 = _76 * 2.0f;
  float _78 = _75 + -1.0f;
  float _79 = 1.0f - _77;
  float _100 = _78 * (viewProjInvMat[0].x);
  float _101 = mad(_79, (viewProjInvMat[1].x), _100);
  float _102 = mad(_50.x, (viewProjInvMat[2].x), _101);
  float _103 = _102 + (viewProjInvMat[3].x);
  float _104 = _78 * (viewProjInvMat[0].y);
  float _105 = mad(_79, (viewProjInvMat[1].y), _104);
  float _106 = mad(_50.x, (viewProjInvMat[2].y), _105);
  float _107 = _106 + (viewProjInvMat[3].y);
  float _108 = _78 * (viewProjInvMat[0].z);
  float _109 = mad(_79, (viewProjInvMat[1].z), _108);
  float _110 = mad(_50.x, (viewProjInvMat[2].z), _109);
  float _111 = _110 + (viewProjInvMat[3].z);
  float _112 = _78 * (viewProjInvMat[0].w);
  float _113 = mad(_79, (viewProjInvMat[1].w), _112);
  float _114 = mad(_50.x, (viewProjInvMat[2].w), _113);
  float _115 = _114 + (viewProjInvMat[3].w);
  float _116 = 1.0f / _115;
  float _117 = _116 * _103;
  float _118 = _116 * _107;
  float _119 = _116 * _111;
  float _126 = _117 - (transposeViewInvMat[0].w);
  float _127 = _118 - (transposeViewInvMat[1].w);
  float _128 = _119 - (transposeViewInvMat[2].w);
  float _129 = dot(float3(_126, _127, _128), float3(_126, _127, _128));
  float _130 = rsqrt(_129);
  float _131 = _130 * _126;
  float _132 = _130 * _127;
  float _133 = _128 * _130;
  bool _134 = (_50.x > 0.0f);
  if (_134) {
    float _136 = _52 + 0.5f;
    float _137 = screenInverseSize.x * _136;
    float _140 = ReflectionAlpha.SampleLevel(BilinearClamp, float2(_137, _76), 0.0f);
    bool _142 = (_140.x > 0.0f);
    float4 _144 = NormalXNormalYRoughnessMiscSRV.Load(int3(_42, _43, 0));
    bool _148 = (_144.z < g_roughness_threshold);
    bool _149 = _142 && _148;
    if (_149) {
      float4 _152 = ReflectionView.SampleLevel(BilinearClamp, float2(_137, _76), 0.0f);
      float _156 = _140.x * 10.0f;
      _158 = _156;
      _159 = _152.x;
      _160 = _152.y;
      _161 = _152.z;
    } else {
      _158 = 0.0f;
      _159 = 0.0f;
      _160 = 0.0f;
      _161 = 0.0f;
    }
    uint _163 = GISSRV.Load(int3(_42, _43, 0));
    uint _165 = _163.x << 4;
    int _166 = _165 & 32752;
    float _167 = f16tof32(_166);
    int _168 = (uint)((int)(_163.x)) >> 7;
    int _169 = _168 & 32752;
    float _170 = f16tof32(_169);
    int _171 = (uint)((int)(_163.x)) >> 22;
    int _172 = _171 << 5;
    float _173 = f16tof32(_172);
    float _174 = saturate(_158);
    float _175 = _174 * 2.0f;
    float _176 = 3.0f - _175;
    float _177 = _174 * _174;
    float _178 = _177 * _176;
    float _179 = _159 - _167;
    float _180 = _160 - _170;
    float _181 = _161 - _173;
    float _182 = _178 * _179;
    float _183 = _178 * _180;
    float _184 = _178 * _181;
    float _185 = _182 + _167;
    float _186 = _183 + _170;
    float _187 = _184 + _173;
    float4 _189 = BaseColorMetallicSRV.Load(int3(_42, _43, 0));
    float4 _198 = ModifiedGBufferSRV.Load(int3(_42, _43, 0));
    float _203 = max(0.009999999776482582f, _144.z);
    float _204 = _144.x * 2.0f;
    float _205 = _144.y * 2.0f;
    float _206 = _204 + -1.0f;
    float _207 = _205 + -1.0f;
    float _208 = abs(_206);
    float _209 = 1.0f - _208;
    float _210 = abs(_207);
    float _211 = _209 - _210;
    bool _212 = (_211 < 0.0f);
    if (_212) {
      float _214 = 1.0f - _210;
      bool _215 = (_206 >= 0.0f);
      float _216 = -0.0f - _214;
      float _217 = select(_215, _214, _216);
      bool _218 = (_207 >= 0.0f);
      float _219 = -0.0f - _209;
      float _220 = select(_218, _209, _219);
      _222 = _217;
      _223 = _220;
    } else {
      _222 = _206;
      _223 = _207;
    }
    float _224 = dot(float3(_222, _223, _211), float3(_222, _223, _211));
    float _225 = rsqrt(_224);
    float _226 = _225 * _222;
    float _227 = _225 * _223;
    float _228 = _225 * _211;
    bool _229 = (_144.w > 0.6666659712791443f);
    if (_229) {
      float _231 = min(0.07999999821186066f, _189.w);
      half _232 = half(_189.w);
      _243 = _231;
      _244 = _232;
    } else {
      float _234 = _189.w * 15.9375f;
      float _235 = -0.0f - _234;
      bool _236 = (_234 >= _235);
      float _237 = abs(_234);
      float _238 = frac(_237);
      float _239 = -0.0f - _238;
      float _240 = select(_236, _238, _239);
      float _241 = _240 * 0.09066667407751083f;
      _243 = _241;
      _244 = 0.0h;
    }
    float _245 = _198.w * 3.0999999046325684f;
    float _246 = floor(_245);
    bool _247 = (_246 == 2.0f);
    float _248 = select(_247, _198.z, _203);
    if (_247) {
      float _250 = _198.x * 2.0f;
      float _251 = _198.y * 2.0f;
      float _252 = _250 + -1.0f;
      float _253 = _251 + -1.0f;
      float _254 = abs(_252);
      float _255 = 1.0f - _254;
      float _256 = abs(_253);
      float _257 = _255 - _256;
      bool _258 = (_257 < 0.0f);
      if (_258) {
        float _260 = 1.0f - _256;
        bool _261 = (_252 >= 0.0f);
        float _262 = -0.0f - _260;
        float _263 = select(_261, _260, _262);
        bool _264 = (_253 >= 0.0f);
        float _265 = -0.0f - _255;
        float _266 = select(_264, _255, _265);
        _268 = _263;
        _269 = _266;
      } else {
        _268 = _252;
        _269 = _253;
      }
      float _270 = dot(float3(_268, _269, _257), float3(_268, _269, _257));
      float _271 = rsqrt(_270);
      float _272 = _271 * _268;
      float _273 = _271 * _269;
      float _274 = _271 * _257;
      _276 = _272;
      _277 = _274;
      _278 = _273;
    } else {
      _276 = _226;
      _277 = _228;
      _278 = _227;
    }
    half _279 = half(_243);
    half _280 = half(_189.x);
    half _281 = half(_189.y);
    half _282 = half(_189.z);
    half _283 = _244 * _280;
    half _284 = _244 * _281;
    half _285 = _244 * _282;
    half _286 = max(_279, _283);
    half _287 = max(_279, _284);
    half _288 = max(_279, _285);
    float _289 = float(_286);
    float _290 = float(_287);
    float _291 = float(_288);
    float _292 = dot(float3(_131, _132, _133), float3(_276, _277, _278));
    float _293 = -0.0f - _292;
    float _294 = saturate(_293);
    float3 _296 = AmbientBRDF.SampleLevel(BilinearClamp, float2(_294, _248), 0.0f);
    float _299 = _296.x * _289;
    float _300 = _296.x * _290;
    float _301 = _296.x * _291;
    float _302 = dot(float3(_289, _290, _291), float3(0.33000001311302185f, 0.33000001311302185f, 0.33000001311302185f));
    float _303 = _302 * 50.0f;
    float _304 = saturate(_303);
    float _305 = _304 * _296.y;
    float _306 = _305 + _299;
    float _307 = _305 + _300;
    float _308 = _305 + _301;
    float _309 = saturate(_306);
    float _310 = saturate(_307);
    float _311 = saturate(_308);
    float _312 = _296.x + _296.y;
    float _313 = 1.0f / _312;
    float _314 = _313 + -1.0f;
    float _315 = _314 * _289;
    float _316 = _314 * _290;
    float _317 = _314 * _291;
    float _318 = _315 + 1.0f;
    float _319 = _316 + 1.0f;
    float _320 = _317 + 1.0f;
    float _321 = _309 * _185;
    float _322 = _321 * _318;
    float _323 = _310 * _186;
    float _324 = _323 * _319;
    float _325 = _311 * _187;
    float _326 = _325 * _320;
    float _327 = _322 + _45.x;
    float _328 = _324 + _45.y;
    float _329 = _326 + _45.z;
    _331 = _327;
    _332 = _328;
    _333 = _329;
  } else {
    _331 = _45.x;
    _332 = _45.y;
    _333 = _45.z;
  }
  int _336 = FrustumVolumeFlags & 1;
  bool _337 = (_336 == 0);
  if (!_337) {
    float _355 = (viewProjMat[0].x) * _117;
    float _356 = mad(_118, (viewProjMat[1].x), _355);
    float _357 = mad(_119, (viewProjMat[2].x), _356);
    float _358 = _357 + (viewProjMat[3].x);
    float _359 = (viewProjMat[0].y) * _117;
    float _360 = mad(_118, (viewProjMat[1].y), _359);
    float _361 = mad(_119, (viewProjMat[2].y), _360);
    float _362 = _361 + (viewProjMat[3].y);
    float _363 = (viewProjMat[0].w) * _117;
    float _364 = mad(_118, (viewProjMat[1].w), _363);
    float _365 = mad(_119, (viewProjMat[2].w), _364);
    float _366 = _365 + (viewProjMat[3].w);
    float _367 = _358 / _366;
    float _368 = _362 / _366;
    float _369 = _367 * 0.5f;
    float _370 = _368 * 0.5f;
    float _371 = _369 + 0.5f;
    float _372 = 0.5f - _370;
    float _377 = _126 * _126;
    float _378 = _127 * _127;
    float _379 = _378 + _377;
    float _380 = _128 * _128;
    float _381 = _379 + _380;
    float _382 = sqrt(_381);
    float _383 = _382 - DepthEncodingParams.y;
    float _384 = max(_383, 0.0f);
    float _385 = log2(_384);
    float _386 = _385 * DepthEncodingParams.z;
    float _387 = _386 + DepthEncodingParams.x;
    float _391 = VFogSampleOffset.x + _371;
    float _392 = VFogSampleOffset.y + _372;
    float4 _395 = VolumetricFogTexture.SampleLevel(BilinearClamp, float3(_391, _392, _387), 0.0f);
    bool _402 = (vpiEnable == 0);
    if (!_402) {
      float4 _405 = VolumetricParticleTexture.SampleLevel(BilinearClamp, float2(_371, _372), 0.0f);
      float _409 = dot(float3(_395.x, _395.y, _395.z), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
      float _410 = _409 * 0.5f;
      float _411 = _395.x - _410;
      float _412 = _395.y - _410;
      float _413 = _395.z - _410;
      float _414 = _411 * _405.x;
      float _415 = _412 * _405.y;
      float _416 = _413 * _405.z;
      float _419 = _414 * vpiCompositionRate;
      float _420 = _415 * vpiCompositionRate;
      float _421 = _416 * vpiCompositionRate;
      float _422 = _419 + _395.x;
      float _423 = _420 + _395.y;
      float _424 = _421 + _395.z;
      float _425 = max(0.0f, _422);
      float _426 = max(0.0f, _423);
      float _427 = max(0.0f, _424);
      _429 = _395.w;
      _430 = _425;
      _431 = _426;
      _432 = _427;
    } else {
      _429 = _395.w;
      _430 = _395.x;
      _431 = _395.y;
      _432 = _395.z;
    }
  } else {
    _429 = 1.0f;
    _430 = 0.0f;
    _431 = 0.0f;
    _432 = 0.0f;
  }
  bool _436 = (fogMaxOpacity > 0.0f);
  if (_436) {
    float _439 = abs(_132);
    bool _440 = (_439 < 9.999999747378752e-05f);
    float _441 = select(_440, 9.999999747378752e-05f, _132);
    float _442 = _130 * _129;
    float _444 = _442 - fogStartDistance;
    float _445 = max(0.0f, _444);
    float _446 = _118 - fogHeightStartDistance;
    float _447 = max(0.0f, _446);
    float _450 = fogDensity * _445;
    float _451 = _450 * _441;
    float _452 = -0.0f - _451;
    float _453 = abs(_452);
    bool _454 = (_453 > 9.999999747378752e-06f);
    if (_454) {
      float _456 = _451 * -1.4426950216293335f;
      float _457 = exp2(_456);
      float _458 = 1.0f - _457;
      float _459 = _458 / _441;
      _461 = _459;
    } else {
      _461 = _450;
    }
    float _462 = fogHeightFalloff * -1.4426950216293335f;
    float _463 = _462 * _447;
    float _464 = exp2(_463);
    float _465 = _464 * _461;
    // CUSTOM: Scale distant height-fog opacity and inscattering brightness (1 = vanilla)
    float custom_haze_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
    float custom_haze_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
    float _466 = saturate(min(fogMaxOpacity, _465) * custom_haze_density);
    float _470 = _466 * fogInscatteringColor.x * custom_haze_brightness;
    float _471 = _466 * fogInscatteringColor.y * custom_haze_brightness;
    float _472 = _466 * fogInscatteringColor.z * custom_haze_brightness;
    float _473 = 1.0f - _466;
    _475 = _470;
    _476 = _471;
    _477 = _472;
    _478 = _473;
  } else {
    _475 = 0.0f;
    _476 = 0.0f;
    _477 = 0.0f;
    _478 = 1.0f;
  }
  float _479 = _475 + _430;
  float _480 = _476 + _431;
  float _481 = _477 + _432;
  float _482 = _478 * _429;
  int _485 = AtmosphereFlags & 2;
  bool _486 = (_485 == 0);
  if (!_486) {
    float _490 = _117 * 0.0010000000474974513f;
    float _491 = _119 * 0.0010000000474974513f;
    float _494 = PlanetRadius + _118;
    float _495 = _494 * 0.0010000000474974513f;
    float _496 = _490 * _490;
    float _497 = _495 * _495;
    float _498 = _491 * _491;
    float _499 = _498 + _496;
    float _500 = _499 + _497;
    float _501 = sqrt(_500);
    float _504 = OuterAtmosphereRadius * 0.0010000000474974513f;
    bool _505 = !(_501 >= _504);
    bool _506 = !(_50.x == 0.0f);
    bool _507 = _506 && _505;
    if (_507) {
      float _513 = _117 - CameraPosition.x;
      float _514 = _118 - CameraPosition.y;
      float _515 = _119 - CameraPosition.z;
      float _516 = _513 * _513;
      float _517 = _514 * _514;
      float _518 = _516 + _517;
      float _519 = _515 * _515;
      float _520 = _518 + _519;
      float _521 = sqrt(_520);
      float _538 = (viewProjMat[0].x) * _117;
      float _539 = mad(_118, (viewProjMat[1].x), _538);
      float _540 = mad(_119, (viewProjMat[2].x), _539);
      float _541 = _540 + (viewProjMat[3].x);
      float _542 = (viewProjMat[0].y) * _117;
      float _543 = mad(_118, (viewProjMat[1].y), _542);
      float _544 = mad(_119, (viewProjMat[2].y), _543);
      float _545 = _544 + (viewProjMat[3].y);
      float _546 = (viewProjMat[0].w) * _117;
      float _547 = mad(_118, (viewProjMat[1].w), _546);
      float _548 = mad(_119, (viewProjMat[2].w), _547);
      float _549 = _548 + (viewProjMat[3].w);
      float _550 = _541 / _549;
      float _551 = _545 / _549;
      float _552 = _550 * 0.5f;
      float _553 = _551 * 0.5f;
      float _554 = _552 + 0.5f;
      float _555 = 0.5f - _553;
      float _556 = _521 * 0.0010000000474974513f;
      float _558 = _556 - AerialPerspectiveStartDepth;
      bool _559 = !(_558 <= 0.0f);
      if (_559) {
        float _563 = AtmosphereLerpWeight * _558;
        float _564 = saturate(_563);
        float _565 = OuterAtmosphereRadius - PlanetRadius;
        float _566 = 31999.998046875f / _565;
        float _567 = _566 * _556;
        bool _568 = (_567 < 0.5f);
        if (_568) {
          float _570 = _567 * 2.0f;
          float _571 = saturate(_570);
          _573 = 0.5f;
          _574 = _571;
        } else {
          _573 = _567;
          _574 = 1.0f;
        }
        float _575 = _573 * 0.03125f;
        float _576 = sqrt(_575);
        float _577 = _574 * _564;
        float4 _580 = AerialPerspectiveTexture.SampleLevel(BilinearClamp, float3(_554, _555, _576), 0.0f);
        // CUSTOM: Scale distant mountain aerial perspective density and brightness (1 = vanilla)
        float custom_ap_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
        float custom_ap_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
        float _585 = saturate(_580.w * _577 * custom_ap_density);
        float _590 = _577 * AerialPerspectiveIntensity * custom_ap_density * custom_ap_brightness;
        float _591 = _580.x * _590;
        float _592 = _591 * SunColor.x;
        float _593 = _580.y * _590;
        float _594 = _593 * SunColor.y;
        float _595 = _580.z * _590;
        float _596 = _595 * SunColor.z;
        float _597 = 1.0f - _585;
        float _598 = saturate(_597);
        _600 = _592;
        _601 = _594;
        _602 = _596;
        _603 = _598;
      } else {
        _600 = 0.0f;
        _601 = 0.0f;
        _602 = 0.0f;
        _603 = 1.0f;
      }
    } else {
      _600 = 0.0f;
      _601 = 0.0f;
      _602 = 0.0f;
      _603 = 1.0f;
    }
    float _604 = _600 * _482;
    float _605 = _601 * _482;
    float _606 = _602 * _482;
    float _607 = _604 + _479;
    float _608 = _605 + _480;
    float _609 = _606 + _481;
    float _610 = _603 * _482;
    _612 = _610;
    _613 = _607;
    _614 = _608;
    _615 = _609;
  } else {
    _612 = _482;
    _613 = _479;
    _614 = _480;
    _615 = _481;
  }
  float _616 = _612 * _331;
  float _617 = _612 * _332;
  float _618 = _612 * _333;
  float _619 = _613 + _616;
  float _620 = _614 + _617;
  float _621 = _615 + _618;
  HDRImageUAV[int2(_42, _43)] = float3(_619, _620, _621);
}

#include "./shared.h"

Texture2D<float> ReadonlyDepth : register(t0);

Texture2D<float4> ModifiedGBufferSRV : register(t1);

Texture2D<float4> BaseColorMetallicSRV : register(t2);

Texture2D<float4> NormalXNormalYRoughnessMiscSRV : register(t3);

Texture2D<float3> AmbientBRDF : register(t4);

Texture3D<float4> AerialPerspectiveTexture : register(t5);

Texture3D<float4> VolumetricFogTexture : register(t6);

Texture2D<float4> VolumetricParticleTexture : register(t7);

Texture2D<float4> VisibleSRV : register(t8);

Texture2D<float4> ReflectionView : register(t9);

Texture2D<float3> HDRImage : register(t10);

Texture2D<uint> GISSRV : register(t11);

Texture2D<float3> PreSSR : register(t12);

Texture2D<float> ReflectionAlpha : register(t13);

RWTexture2D<float3> HDRImageUAV : register(u0);

RWTexture2D<float4> RWReflectionTarget : register(u1);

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
  uint _34 = (uint)(SV_GroupID.x) << 3;
  uint _35 = (uint)(SV_GroupID.y) << 3;
  int _36 = (uint)(SV_GroupIndex) >> 2;
  int _37 = (uint)(SV_GroupIndex) & 1;
  int _38 = _36 & 6;
  int _39 = _38 | _37;
  int _40 = (uint)(SV_GroupIndex) >> 1;
  int _41 = _40 & 3;
  int _42 = (uint)(SV_GroupIndex) >> 3;
  int _43 = _42 & 4;
  int _44 = _41 | _43;
  int _45 = _39 | _34;
  int _46 = _44 | _35;
  float3 _48 = HDRImage.Load(int3(_45, _46, 0));
  float4 _53 = VisibleSRV.Load(int3(_45, _46, 0));
  bool _55 = (_53.y > 0.0f);
  float _57 = ReadonlyDepth.Load(int3(_45, _46, 0));
  float _59 = float((uint)_45);
  float _60 = float((uint)_46);
  bool _63 = !(cbr_using == 0.0f);
  float _75;
  bool _159;
  float _168;
  float _169;
  float _170;
  float _171;
  float _246;
  float _247;
  float _267;
  half _268;
  float _292;
  float _293;
  float _300;
  float _301;
  float _302;
  float _352;
  float _353;
  float _354;
  float _359;
  float _360;
  float _361;
  float _466;
  float _467;
  float _468;
  float _469;
  float _510;
  float _524;
  float _525;
  float _526;
  float _527;
  float _622;
  float _623;
  float _649;
  float _650;
  float _651;
  float _652;
  float _661;
  float _662;
  float _663;
  float _664;
  if (_63) {
    int _66 = int(_60);
    uint _69 = (int)(isOddFrame) + _66;
    int _70 = _69 & 1;
    float _71 = float((uint)_70);
    float _72 = _71 * 0.5f;
    float _73 = _72 + 0.25f;
    _75 = _73;
  } else {
    _75 = 0.5f;
  }
  float _76 = _59 + _75;
  float _77 = _60 + 0.5f;
  float _81 = _76 * 2.0f;
  float _82 = _81 * screenInverseSize.x;
  float _83 = screenInverseSize.y * _77;
  float _84 = _83 * 2.0f;
  float _85 = _82 + -1.0f;
  float _86 = 1.0f - _84;
  float _107 = _85 * (viewProjInvMat[0].x);
  float _108 = mad(_86, (viewProjInvMat[1].x), _107);
  float _109 = mad(_57.x, (viewProjInvMat[2].x), _108);
  float _110 = _109 + (viewProjInvMat[3].x);
  float _111 = _85 * (viewProjInvMat[0].y);
  float _112 = mad(_86, (viewProjInvMat[1].y), _111);
  float _113 = mad(_57.x, (viewProjInvMat[2].y), _112);
  float _114 = _113 + (viewProjInvMat[3].y);
  float _115 = _85 * (viewProjInvMat[0].z);
  float _116 = mad(_86, (viewProjInvMat[1].z), _115);
  float _117 = mad(_57.x, (viewProjInvMat[2].z), _116);
  float _118 = _117 + (viewProjInvMat[3].z);
  float _119 = _85 * (viewProjInvMat[0].w);
  float _120 = mad(_86, (viewProjInvMat[1].w), _119);
  float _121 = mad(_57.x, (viewProjInvMat[2].w), _120);
  float _122 = _121 + (viewProjInvMat[3].w);
  float _123 = 1.0f / _122;
  float _124 = _123 * _110;
  float _125 = _123 * _114;
  float _126 = _123 * _118;
  float _133 = _124 - (transposeViewInvMat[0].w);
  float _134 = _125 - (transposeViewInvMat[1].w);
  float _135 = _126 - (transposeViewInvMat[2].w);
  float _136 = dot(float3(_133, _134, _135), float3(_133, _134, _135));
  float _137 = rsqrt(_136);
  float _138 = _137 * _133;
  float _139 = _137 * _134;
  float _140 = _135 * _137;
  bool _141 = (_57.x > 0.0f);
  bool _142 = _55 || _141;
  if (_142) {
    float _144 = _59 + 0.5f;
    float _145 = screenInverseSize.x * _144;
    float _148 = ReflectionAlpha.SampleLevel(BilinearClamp, float2(_145, _83), 0.0f);
    bool _150 = (_148.x > 0.0f);
    if (!_55) {
      float4 _153 = NormalXNormalYRoughnessMiscSRV.Load(int3(_45, _46, 0));
      bool _157 = (_153.z < g_roughness_threshold);
      _159 = _157;
    } else {
      _159 = true;
    }
    bool _160 = _150 && _159;
    if (_160) {
      float4 _163 = ReflectionView.SampleLevel(BilinearClamp, float2(_145, _83), 0.0f);
      _168 = _148.x;
      _169 = _163.x;
      _170 = _163.y;
      _171 = _163.z;
    } else {
      _168 = 0.0f;
      _169 = 0.0f;
      _170 = 0.0f;
      _171 = 0.0f;
    }
    if (_55) {
      int _173 = (uint)(_45) >> 1;
      int _174 = (uint)(_46) >> 1;
      float3 _176 = PreSSR.Load(int3(_173, _174, 0));
      RWReflectionTarget[int2(_45, _46)] = float4(_169, _170, _171, _168);
      _352 = _176.x;
      _353 = _176.y;
      _354 = _176.z;
    } else {
      uint _183 = GISSRV.Load(int3(_45, _46, 0));
      uint _185 = _183.x << 4;
      int _186 = _185 & 32752;
      float _187 = f16tof32(_186);
      int _188 = (uint)((int)(_183.x)) >> 7;
      int _189 = _188 & 32752;
      float _190 = f16tof32(_189);
      int _191 = (uint)((int)(_183.x)) >> 22;
      int _192 = _191 << 5;
      float _193 = f16tof32(_192);
      float _194 = _168 * 10.0f;
      float _195 = saturate(_194);
      float _196 = _195 * 2.0f;
      float _197 = 3.0f - _196;
      float _198 = _195 * _195;
      float _199 = _198 * _197;
      float _200 = _169 - _187;
      float _201 = _170 - _190;
      float _202 = _171 - _193;
      float _203 = _199 * _200;
      float _204 = _199 * _201;
      float _205 = _199 * _202;
      float _206 = _203 + _187;
      float _207 = _204 + _190;
      float _208 = _205 + _193;
      float4 _210 = BaseColorMetallicSRV.Load(int3(_45, _46, 0));
      float4 _216 = NormalXNormalYRoughnessMiscSRV.Load(int3(_45, _46, 0));
      float4 _222 = ModifiedGBufferSRV.Load(int3(_45, _46, 0));
      float _227 = max(0.009999999776482582f, _216.z);
      float _228 = _216.x * 2.0f;
      float _229 = _216.y * 2.0f;
      float _230 = _228 + -1.0f;
      float _231 = _229 + -1.0f;
      float _232 = abs(_230);
      float _233 = 1.0f - _232;
      float _234 = abs(_231);
      float _235 = _233 - _234;
      bool _236 = (_235 < 0.0f);
      if (_236) {
        float _238 = 1.0f - _234;
        bool _239 = (_230 >= 0.0f);
        float _240 = -0.0f - _238;
        float _241 = select(_239, _238, _240);
        bool _242 = (_231 >= 0.0f);
        float _243 = -0.0f - _233;
        float _244 = select(_242, _233, _243);
        _246 = _241;
        _247 = _244;
      } else {
        _246 = _230;
        _247 = _231;
      }
      float _248 = dot(float3(_246, _247, _235), float3(_246, _247, _235));
      float _249 = rsqrt(_248);
      float _250 = _249 * _246;
      float _251 = _249 * _247;
      float _252 = _249 * _235;
      bool _253 = (_216.w > 0.6666659712791443f);
      if (_253) {
        float _255 = min(0.07999999821186066f, _210.w);
        half _256 = half(_210.w);
        _267 = _255;
        _268 = _256;
      } else {
        float _258 = _210.w * 15.9375f;
        float _259 = -0.0f - _258;
        bool _260 = (_258 >= _259);
        float _261 = abs(_258);
        float _262 = frac(_261);
        float _263 = -0.0f - _262;
        float _264 = select(_260, _262, _263);
        float _265 = _264 * 0.09066667407751083f;
        _267 = _265;
        _268 = 0.0h;
      }
      float _269 = _222.w * 3.0999999046325684f;
      float _270 = floor(_269);
      bool _271 = (_270 == 2.0f);
      float _272 = select(_271, _222.z, _227);
      if (_271) {
        float _274 = _222.x * 2.0f;
        float _275 = _222.y * 2.0f;
        float _276 = _274 + -1.0f;
        float _277 = _275 + -1.0f;
        float _278 = abs(_276);
        float _279 = 1.0f - _278;
        float _280 = abs(_277);
        float _281 = _279 - _280;
        bool _282 = (_281 < 0.0f);
        if (_282) {
          float _284 = 1.0f - _280;
          bool _285 = (_276 >= 0.0f);
          float _286 = -0.0f - _284;
          float _287 = select(_285, _284, _286);
          bool _288 = (_277 >= 0.0f);
          float _289 = -0.0f - _279;
          float _290 = select(_288, _279, _289);
          _292 = _287;
          _293 = _290;
        } else {
          _292 = _276;
          _293 = _277;
        }
        float _294 = dot(float3(_292, _293, _281), float3(_292, _293, _281));
        float _295 = rsqrt(_294);
        float _296 = _295 * _292;
        float _297 = _295 * _293;
        float _298 = _295 * _281;
        _300 = _296;
        _301 = _298;
        _302 = _297;
      } else {
        _300 = _250;
        _301 = _252;
        _302 = _251;
      }
      half _303 = half(_267);
      half _304 = half(_210.x);
      half _305 = half(_210.y);
      half _306 = half(_210.z);
      half _307 = _268 * _304;
      half _308 = _268 * _305;
      half _309 = _268 * _306;
      half _310 = max(_303, _307);
      half _311 = max(_303, _308);
      half _312 = max(_303, _309);
      float _313 = float(_310);
      float _314 = float(_311);
      float _315 = float(_312);
      float _316 = dot(float3(_138, _139, _140), float3(_300, _301, _302));
      float _317 = -0.0f - _316;
      float _318 = saturate(_317);
      float3 _320 = AmbientBRDF.SampleLevel(BilinearClamp, float2(_318, _272), 0.0f);
      float _323 = _320.x * _313;
      float _324 = _320.x * _314;
      float _325 = _320.x * _315;
      float _326 = dot(float3(_313, _314, _315), float3(0.33000001311302185f, 0.33000001311302185f, 0.33000001311302185f));
      float _327 = _326 * 50.0f;
      float _328 = saturate(_327);
      float _329 = _328 * _320.y;
      float _330 = _329 + _323;
      float _331 = _329 + _324;
      float _332 = _329 + _325;
      float _333 = saturate(_330);
      float _334 = saturate(_331);
      float _335 = saturate(_332);
      float _336 = _320.x + _320.y;
      float _337 = 1.0f / _336;
      float _338 = _337 + -1.0f;
      float _339 = _338 * _313;
      float _340 = _338 * _314;
      float _341 = _338 * _315;
      float _342 = _339 + 1.0f;
      float _343 = _340 + 1.0f;
      float _344 = _341 + 1.0f;
      float _345 = _333 * _206;
      float _346 = _345 * _342;
      float _347 = _334 * _207;
      float _348 = _347 * _343;
      float _349 = _335 * _208;
      float _350 = _349 * _344;
      _352 = _346;
      _353 = _348;
      _354 = _350;
    }
    float _355 = _352 + _48.x;
    float _356 = _353 + _48.y;
    float _357 = _354 + _48.z;
    _359 = _355;
    _360 = _356;
    _361 = _357;
  } else {
    _359 = _48.x;
    _360 = _48.y;
    _361 = _48.z;
  }
  int _364 = FrustumVolumeFlags & 1;
  bool _365 = (_364 == 0);
  if (!_365) {
    float _383 = (viewProjMat[0].x) * _124;
    float _384 = mad(_125, (viewProjMat[1].x), _383);
    float _385 = mad(_126, (viewProjMat[2].x), _384);
    float _386 = _385 + (viewProjMat[3].x);
    float _387 = (viewProjMat[0].y) * _124;
    float _388 = mad(_125, (viewProjMat[1].y), _387);
    float _389 = mad(_126, (viewProjMat[2].y), _388);
    float _390 = _389 + (viewProjMat[3].y);
    float _391 = (viewProjMat[0].w) * _124;
    float _392 = mad(_125, (viewProjMat[1].w), _391);
    float _393 = mad(_126, (viewProjMat[2].w), _392);
    float _394 = _393 + (viewProjMat[3].w);
    float _395 = _386 / _394;
    float _396 = _390 / _394;
    float _397 = _395 * 0.5f;
    float _398 = _396 * 0.5f;
    float _399 = _397 + 0.5f;
    float _400 = 0.5f - _398;
    float _407 = _124 - (transposeViewInvMat[0].w);
    float _408 = _125 - (transposeViewInvMat[1].w);
    float _409 = _126 - (transposeViewInvMat[2].w);
    float _414 = _407 * _407;
    float _415 = _408 * _408;
    float _416 = _415 + _414;
    float _417 = _409 * _409;
    float _418 = _416 + _417;
    float _419 = sqrt(_418);
    float _420 = _419 - DepthEncodingParams.y;
    float _421 = max(_420, 0.0f);
    float _422 = log2(_421);
    float _423 = _422 * DepthEncodingParams.z;
    float _424 = _423 + DepthEncodingParams.x;
    float _428 = VFogSampleOffset.x + _399;
    float _429 = VFogSampleOffset.y + _400;
    float4 _432 = VolumetricFogTexture.SampleLevel(BilinearClamp, float3(_428, _429, _424), 0.0f);
    bool _439 = (vpiEnable == 0);
    if (!_439) {
      float4 _442 = VolumetricParticleTexture.SampleLevel(BilinearClamp, float2(_399, _400), 0.0f);
      float _446 = dot(float3(_432.x, _432.y, _432.z), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
      float _447 = _446 * 0.5f;
      float _448 = _432.x - _447;
      float _449 = _432.y - _447;
      float _450 = _432.z - _447;
      float _451 = _448 * _442.x;
      float _452 = _449 * _442.y;
      float _453 = _450 * _442.z;
      float _456 = _451 * vpiCompositionRate;
      float _457 = _452 * vpiCompositionRate;
      float _458 = _453 * vpiCompositionRate;
      float _459 = _456 + _432.x;
      float _460 = _457 + _432.y;
      float _461 = _458 + _432.z;
      float _462 = max(0.0f, _459);
      float _463 = max(0.0f, _460);
      float _464 = max(0.0f, _461);
      _466 = _432.w;
      _467 = _462;
      _468 = _463;
      _469 = _464;
    } else {
      _466 = _432.w;
      _467 = _432.x;
      _468 = _432.y;
      _469 = _432.z;
    }
  } else {
    _466 = 1.0f;
    _467 = 0.0f;
    _468 = 0.0f;
    _469 = 0.0f;
  }
  bool _473 = (fogMaxOpacity > 0.0f);
  if (_473) {
    float _482 = _124 - (transposeViewInvMat[0].w);
    float _483 = _125 - (transposeViewInvMat[1].w);
    float _484 = _126 - (transposeViewInvMat[2].w);
    float _485 = dot(float3(_482, _483, _484), float3(_482, _483, _484));
    float _486 = rsqrt(_485);
    float _487 = _486 * _483;
    float _488 = abs(_487);
    bool _489 = (_488 < 9.999999747378752e-05f);
    float _490 = select(_489, 9.999999747378752e-05f, _487);
    float _491 = _486 * _485;
    float _493 = _491 - fogStartDistance;
    float _494 = max(0.0f, _493);
    float _495 = _125 - fogHeightStartDistance;
    float _496 = max(0.0f, _495);
    float _499 = fogDensity * _494;
    float _500 = _499 * _490;
    float _501 = -0.0f - _500;
    float _502 = abs(_501);
    bool _503 = (_502 > 9.999999747378752e-06f);
    if (_503) {
      float _505 = _500 * -1.4426950216293335f;
      float _506 = exp2(_505);
      float _507 = 1.0f - _506;
      float _508 = _507 / _490;
      _510 = _508;
    } else {
      _510 = _499;
    }
    float _511 = fogHeightFalloff * -1.4426950216293335f;
    float _512 = _511 * _496;
    float _513 = exp2(_512);
    float _514 = _513 * _510;
    // CUSTOM: Scale distant height-fog opacity and inscattering brightness (1 = vanilla)
    float custom_haze_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
    float custom_haze_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
    float _515 = saturate(min(fogMaxOpacity, _514) * custom_haze_density);
    float _519 = _515 * fogInscatteringColor.x * custom_haze_brightness;
    float _520 = _515 * fogInscatteringColor.y * custom_haze_brightness;
    float _521 = _515 * fogInscatteringColor.z * custom_haze_brightness;
    float _522 = 1.0f - _515;
    _524 = _519;
    _525 = _520;
    _526 = _521;
    _527 = _522;
  } else {
    _524 = 0.0f;
    _525 = 0.0f;
    _526 = 0.0f;
    _527 = 1.0f;
  }
  float _528 = _524 + _467;
  float _529 = _525 + _468;
  float _530 = _526 + _469;
  float _531 = _527 * _466;
  int _534 = AtmosphereFlags & 2;
  bool _535 = (_534 == 0);
  if (!_535) {
    float _539 = _124 * 0.0010000000474974513f;
    float _540 = _126 * 0.0010000000474974513f;
    float _543 = PlanetRadius + _125;
    float _544 = _543 * 0.0010000000474974513f;
    float _545 = _539 * _539;
    float _546 = _544 * _544;
    float _547 = _540 * _540;
    float _548 = _547 + _545;
    float _549 = _548 + _546;
    float _550 = sqrt(_549);
    float _553 = OuterAtmosphereRadius * 0.0010000000474974513f;
    bool _554 = !(_550 >= _553);
    bool _555 = !(_57.x == 0.0f);
    bool _556 = _555 && _554;
    if (_556) {
      float _562 = _124 - CameraPosition.x;
      float _563 = _125 - CameraPosition.y;
      float _564 = _126 - CameraPosition.z;
      float _565 = _562 * _562;
      float _566 = _563 * _563;
      float _567 = _565 + _566;
      float _568 = _564 * _564;
      float _569 = _567 + _568;
      float _570 = sqrt(_569);
      float _587 = (viewProjMat[0].x) * _124;
      float _588 = mad(_125, (viewProjMat[1].x), _587);
      float _589 = mad(_126, (viewProjMat[2].x), _588);
      float _590 = _589 + (viewProjMat[3].x);
      float _591 = (viewProjMat[0].y) * _124;
      float _592 = mad(_125, (viewProjMat[1].y), _591);
      float _593 = mad(_126, (viewProjMat[2].y), _592);
      float _594 = _593 + (viewProjMat[3].y);
      float _595 = (viewProjMat[0].w) * _124;
      float _596 = mad(_125, (viewProjMat[1].w), _595);
      float _597 = mad(_126, (viewProjMat[2].w), _596);
      float _598 = _597 + (viewProjMat[3].w);
      float _599 = _590 / _598;
      float _600 = _594 / _598;
      float _601 = _599 * 0.5f;
      float _602 = _600 * 0.5f;
      float _603 = _601 + 0.5f;
      float _604 = 0.5f - _602;
      float _605 = _570 * 0.0010000000474974513f;
      float _607 = _605 - AerialPerspectiveStartDepth;
      bool _608 = !(_607 <= 0.0f);
      if (_608) {
        float _612 = AtmosphereLerpWeight * _607;
        float _613 = saturate(_612);
        float _614 = OuterAtmosphereRadius - PlanetRadius;
        float _615 = 31999.998046875f / _614;
        float _616 = _615 * _605;
        bool _617 = (_616 < 0.5f);
        if (_617) {
          float _619 = _616 * 2.0f;
          float _620 = saturate(_619);
          _622 = 0.5f;
          _623 = _620;
        } else {
          _622 = _616;
          _623 = 1.0f;
        }
        float _624 = _622 * 0.03125f;
        float _625 = sqrt(_624);
        float _626 = _623 * _613;
        float4 _629 = AerialPerspectiveTexture.SampleLevel(BilinearClamp, float3(_603, _604, _625), 0.0f);
        // CUSTOM: Scale distant mountain aerial perspective density and brightness (1 = vanilla)
        float custom_ap_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
        float custom_ap_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
        float _634 = saturate(_629.w * _626 * custom_ap_density);
        float _639 = _626 * AerialPerspectiveIntensity * custom_ap_density * custom_ap_brightness;
        float _640 = _629.x * _639;
        float _641 = _640 * SunColor.x;
        float _642 = _629.y * _639;
        float _643 = _642 * SunColor.y;
        float _644 = _629.z * _639;
        float _645 = _644 * SunColor.z;
        float _646 = 1.0f - _634;
        float _647 = saturate(_646);
        _649 = _641;
        _650 = _643;
        _651 = _645;
        _652 = _647;
      } else {
        _649 = 0.0f;
        _650 = 0.0f;
        _651 = 0.0f;
        _652 = 1.0f;
      }
    } else {
      _649 = 0.0f;
      _650 = 0.0f;
      _651 = 0.0f;
      _652 = 1.0f;
    }
    float _653 = _649 * _531;
    float _654 = _650 * _531;
    float _655 = _651 * _531;
    float _656 = _653 + _528;
    float _657 = _654 + _529;
    float _658 = _655 + _530;
    float _659 = _652 * _531;
    _661 = _659;
    _662 = _656;
    _663 = _657;
    _664 = _658;
  } else {
    _661 = _531;
    _662 = _528;
    _663 = _529;
    _664 = _530;
  }
  float _665 = _661 * _359;
  float _666 = _661 * _360;
  float _667 = _661 * _361;
  float _668 = _662 + _665;
  float _669 = _663 + _666;
  float _670 = _664 + _667;
  HDRImageUAV[int2(_45, _46)] = float3(_668, _669, _670);
}

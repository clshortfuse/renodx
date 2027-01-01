#include "./shared.h"

Texture2D<float> ReadonlyDepth : register(t0);

Texture3D<float4> AerialPerspectiveTexture : register(t1);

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

cbuffer AtmosphereInfo_CB : register(b1) {
  float3 absorptionExtinction : packoffset(c000.x);
  float distanceScale : packoffset(c000.w);
  float3 rayleighScattering : packoffset(c001.x);
  float miePhaseFunctionG : packoffset(c001.w);
  float3 mieScattering : packoffset(c002.x);
  float bottomRadius : packoffset(c002.w);
  float3 mieExtinction : packoffset(c003.x);
  float topRadius : packoffset(c003.w);
  float3 mieAbsorption : packoffset(c004.x);
  float _pad0 : packoffset(c004.w);
  float3 groundAlbedo : packoffset(c005.x);
  float _pad1 : packoffset(c005.w);
  float4 rayleighDensity[3] : packoffset(c006.x);
  float4 mieDensity[3] : packoffset(c009.x);
  float4 absorptionDensity[3] : packoffset(c012.x);
  float2 rayMarchMinMaxSPP : packoffset(c015.x);
  float2 _pad2 : packoffset(c015.z);
};

cbuffer NoncalcInfo_CB : register(b2) {
  float3 sunColor : packoffset(c000.x);
  float cosSunAngularRadius : packoffset(c000.w);
  float3 fakeSunColor : packoffset(c001.x);
  float yOffset : packoffset(c001.w);
  float3 cameraPosition : packoffset(c002.x);
  float sunLuminanceCB : packoffset(c002.w);
  float3 iblGroundAlbedo : packoffset(c003.x);
  float _pad4 : packoffset(c003.w);
};

cbuffer VolumetricParams : register(b3) {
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

SamplerState BilinearClamp : register(s5, space32);

float4 main(
  noperspective float4 SV_Position : SV_Position,
  linear float2 TEXCOORD : TEXCOORD
) : SV_Target {
  float4 SV_Target;
  float _24 = (transposeViewInvMat[0].w) * 0.0010000000474974513f;
  float _25 = (transposeViewInvMat[2].w) * 0.0010000000474974513f;
  float _26 = (transposeViewInvMat[1].w) * 0.0010000000474974513f;
  float _29 = _26 + bottomRadius;
  float _30 = _29 + yOffset;
  float _31 = bottomRadius + 0.10000000149011612f;
  float _32 = max(_30, _31);
  float _33 = _24 * _24;
  float _34 = _25 * _25;
  float _35 = _34 + _33;
  float _36 = _32 * _32;
  float _37 = _35 + _36;
  float _38 = sqrt(_37);
  uint _39 = uint(SV_Position.x);
  uint _40 = uint(SV_Position.y);
  float _42 = ReadonlyDepth.Load(int3(_39, _40, 0));
  float _44 = 1.0f - _42.x;
  bool _45 = (_38 < topRadius);
  bool _46 = (_44 == 1.0f);
  bool _47 = _45 && _46;
  float _179;
  float _180;
  float _206;
  float _207;
  float _208;
  float _209;
  float _212;
  float _213;
  float _214;
  float _215;
  if (!_47) {
    float _51 = TEXCOORD.x * 2.0f;
    float _52 = TEXCOORD.y * 2.0f;
    float _53 = _51 + -1.0f;
    float _54 = 1.0f - _52;
    float _75 = (viewProjInvMat[0].x) * _53;
    float _76 = mad(_54, (viewProjInvMat[1].x), _75);
    float _77 = mad(_42.x, (viewProjInvMat[2].x), _76);
    float _78 = _77 + (viewProjInvMat[3].x);
    float _79 = (viewProjInvMat[0].y) * _53;
    float _80 = mad(_54, (viewProjInvMat[1].y), _79);
    float _81 = mad(_42.x, (viewProjInvMat[2].y), _80);
    float _82 = _81 + (viewProjInvMat[3].y);
    float _83 = (viewProjInvMat[0].z) * _53;
    float _84 = mad(_54, (viewProjInvMat[1].z), _83);
    float _85 = mad(_42.x, (viewProjInvMat[2].z), _84);
    float _86 = _85 + (viewProjInvMat[3].z);
    float _87 = (viewProjInvMat[0].w) * _53;
    float _88 = mad(_54, (viewProjInvMat[1].w), _87);
    float _89 = mad(_42.x, (viewProjInvMat[2].w), _88);
    float _90 = _89 + (viewProjInvMat[3].w);
    float _91 = _78 / _90;
    float _92 = _82 / _90;
    float _93 = _86 / _90;
    float _96 = _91 * 0.0010000000474974513f;
    float _97 = _93 * 0.0010000000474974513f;
    float _100 = PlanetRadius + _92;
    float _101 = _100 * 0.0010000000474974513f;
    float _102 = _96 * _96;
    float _103 = _101 * _101;
    float _104 = _97 * _97;
    float _105 = _104 + _102;
    float _106 = _105 + _103;
    float _107 = sqrt(_106);
    float _110 = OuterAtmosphereRadius * 0.0010000000474974513f;
    bool _111 = !(_107 >= _110);
    bool _112 = !(_42.x == 0.0f);
    bool _113 = _112 && _111;
    if (_113) {
      float _119 = _91 - CameraPosition.x;
      float _120 = _92 - CameraPosition.y;
      float _121 = _93 - CameraPosition.z;
      float _122 = _119 * _119;
      float _123 = _120 * _120;
      float _124 = _122 + _123;
      float _125 = _121 * _121;
      float _126 = _124 + _125;
      float _127 = sqrt(_126);
      float _144 = (viewProjMat[0].x) * _91;
      float _145 = mad(_92, (viewProjMat[1].x), _144);
      float _146 = mad(_93, (viewProjMat[2].x), _145);
      float _147 = _146 + (viewProjMat[3].x);
      float _148 = (viewProjMat[0].y) * _91;
      float _149 = mad(_92, (viewProjMat[1].y), _148);
      float _150 = mad(_93, (viewProjMat[2].y), _149);
      float _151 = _150 + (viewProjMat[3].y);
      float _152 = (viewProjMat[0].w) * _91;
      float _153 = mad(_92, (viewProjMat[1].w), _152);
      float _154 = mad(_93, (viewProjMat[2].w), _153);
      float _155 = _154 + (viewProjMat[3].w);
      float _156 = _147 / _155;
      float _157 = _151 / _155;
      float _158 = _156 * 0.5f;
      float _159 = _157 * 0.5f;
      float _160 = _158 + 0.5f;
      float _161 = 0.5f - _159;
      float _162 = _127 * 0.0010000000474974513f;
      float _164 = _162 - AerialPerspectiveStartDepth;
      bool _165 = !(_164 <= 0.0f);
      if (_165) {
        float _169 = AtmosphereLerpWeight * _164;
        float _170 = saturate(_169);
        float _171 = OuterAtmosphereRadius - PlanetRadius;
        float _172 = 31999.998046875f / _171;
        float _173 = _172 * _162;
        bool _174 = (_173 < 0.5f);
        if (_174) {
          float _176 = _173 * 2.0f;
          float _177 = saturate(_176);
          _179 = 0.5f;
          _180 = _177;
        } else {
          _179 = _173;
          _180 = 1.0f;
        }
        float _181 = _179 * 0.03125f;
        float _182 = sqrt(_181);
        float _183 = _180 * _170;
        float4 _186 = AerialPerspectiveTexture.SampleLevel(BilinearClamp, float3(_160, _161, _182), 0.0f);
        // CUSTOM: Scale distant mountain aerial perspective density and brightness (1 = vanilla)
        float custom_ap_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
        float custom_ap_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
        float _191 = saturate(_186.w * _183 * custom_ap_density);
        float _196 = _183 * AerialPerspectiveIntensity * custom_ap_density * custom_ap_brightness;
        float _197 = _186.x * _196;
        float _198 = _197 * SunColor.x;
        float _199 = _186.y * _196;
        float _200 = _199 * SunColor.y;
        float _201 = _186.z * _196;
        float _202 = _201 * SunColor.z;
        float _203 = 1.0f - _191;
        float _204 = saturate(_203);
        _206 = _198;
        _207 = _200;
        _208 = _202;
        _209 = _204;
      } else {
        _206 = 0.0f;
        _207 = 0.0f;
        _208 = 0.0f;
        _209 = 1.0f;
      }
    } else {
      _206 = 0.0f;
      _207 = 0.0f;
      _208 = 0.0f;
      _209 = 1.0f;
    }
    float _210 = 1.0f - _209;
    _212 = _206;
    _213 = _207;
    _214 = _208;
    _215 = _210;
  } else {
    _212 = 0.0f;
    _213 = 0.0f;
    _214 = 0.0f;
    _215 = 0.0f;
  }
  SV_Target.x = _212;
  SV_Target.y = _213;
  SV_Target.z = _214;
  SV_Target.w = _215;
  return SV_Target;
}

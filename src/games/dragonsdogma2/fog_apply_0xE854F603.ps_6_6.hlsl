#include "./shared.h"

Texture2D<float> ReadonlyDepth : register(t0);

Texture3D<float4> AerialPerspectiveTexture : register(t1);

Texture3D<float4> VolumetricFogTexture : register(t2);

Texture2D<float4> VolumetricParticleTexture : register(t3);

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

cbuffer VolumetricParams : register(b1) {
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

cbuffer VolumetricParticleInjection : register(b2) {
  float3 vpiContribution : packoffset(c000.x);
  float vpiTransmittance : packoffset(c000.w);
  uint vpiEnable : packoffset(c001.x);
  float vpiAsymmetryParameter : packoffset(c001.y);
  float vpiCompositionRate : packoffset(c001.z);
  uint vpiReserved : packoffset(c001.w);
};

SamplerState BilinearClamp : register(s5, space32);

float4 main(
  noperspective float4 SV_Position : SV_Position,
  linear float2 TEXCOORD : TEXCOORD
) : SV_Target {
  float4 SV_Target;
  uint _14 = uint(SV_Position.x);
  uint _15 = uint(SV_Position.y);
  float _17 = ReadonlyDepth.Load(int3(_14, _15, 0));
  float _39 = float((uint)_14);
  float _40 = float((uint)_15);
  float _44 = _39 * 2.0f;
  float _45 = _44 * screenInverseSize.x;
  float _46 = _40 * 2.0f;
  float _47 = _46 * screenInverseSize.y;
  float _48 = _45 + -1.0f;
  float _49 = 1.0f - _47;
  float _50 = _48 * (viewProjInvMat[0].x);
  float _51 = mad(_49, (viewProjInvMat[1].x), _50);
  float _52 = mad(_17.x, (viewProjInvMat[2].x), _51);
  float _53 = _52 + (viewProjInvMat[3].x);
  float _54 = _48 * (viewProjInvMat[0].y);
  float _55 = mad(_49, (viewProjInvMat[1].y), _54);
  float _56 = mad(_17.x, (viewProjInvMat[2].y), _55);
  float _57 = _56 + (viewProjInvMat[3].y);
  float _58 = _48 * (viewProjInvMat[0].z);
  float _59 = mad(_49, (viewProjInvMat[1].z), _58);
  float _60 = mad(_17.x, (viewProjInvMat[2].z), _59);
  float _61 = _60 + (viewProjInvMat[3].z);
  float _62 = _48 * (viewProjInvMat[0].w);
  float _63 = mad(_49, (viewProjInvMat[1].w), _62);
  float _64 = mad(_17.x, (viewProjInvMat[2].w), _63);
  float _65 = _64 + (viewProjInvMat[3].w);
  float _66 = _53 / _65;
  float _67 = _57 / _65;
  float _68 = _61 / _65;
  int _69 = int(SV_Position.x);
  int _70 = int(SV_Position.y);
  float _71 = ReadonlyDepth.Load(int3(_69, _70, 0));
  int _75 = FrustumVolumeFlags & 1;
  bool _76 = (_75 == 0);
  float _177;
  float _178;
  float _179;
  float _180;
  float _271;
  float _272;
  float _298;
  float _299;
  float _300;
  float _301;
  float _310;
  float _311;
  float _312;
  float _313;
  if (!_76) {
    float _94 = (viewProjMat[0].x) * _66;
    float _95 = mad(_67, (viewProjMat[1].x), _94);
    float _96 = mad(_68, (viewProjMat[2].x), _95);
    float _97 = _96 + (viewProjMat[3].x);
    float _98 = (viewProjMat[0].y) * _66;
    float _99 = mad(_67, (viewProjMat[1].y), _98);
    float _100 = mad(_68, (viewProjMat[2].y), _99);
    float _101 = _100 + (viewProjMat[3].y);
    float _102 = (viewProjMat[0].w) * _66;
    float _103 = mad(_67, (viewProjMat[1].w), _102);
    float _104 = mad(_68, (viewProjMat[2].w), _103);
    float _105 = _104 + (viewProjMat[3].w);
    float _106 = _97 / _105;
    float _107 = _101 / _105;
    float _108 = _106 * 0.5f;
    float _109 = _107 * 0.5f;
    float _110 = _108 + 0.5f;
    float _111 = 0.5f - _109;
    float _118 = _66 - (transposeViewInvMat[0].w);
    float _119 = _67 - (transposeViewInvMat[1].w);
    float _120 = _68 - (transposeViewInvMat[2].w);
    float _125 = _118 * _118;
    float _126 = _119 * _119;
    float _127 = _126 + _125;
    float _128 = _120 * _120;
    float _129 = _127 + _128;
    float _130 = sqrt(_129);
    float _131 = _130 - DepthEncodingParams.y;
    float _132 = max(_131, 0.0f);
    float _133 = log2(_132);
    float _134 = _133 * DepthEncodingParams.z;
    float _135 = _134 + DepthEncodingParams.x;
    float _139 = VFogSampleOffset.x + _110;
    float _140 = VFogSampleOffset.y + _111;
    float4 _143 = VolumetricFogTexture.SampleLevel(BilinearClamp, float3(_139, _140, _135), 0.0f);
    bool _150 = (vpiEnable == 0);
    if (!_150) {
      float4 _153 = VolumetricParticleTexture.SampleLevel(BilinearClamp, float2(_110, _111), 0.0f);
      float _157 = dot(float3(_143.x, _143.y, _143.z), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
      float _158 = _157 * 0.5f;
      float _159 = _143.x - _158;
      float _160 = _143.y - _158;
      float _161 = _143.z - _158;
      float _162 = _159 * _153.x;
      float _163 = _160 * _153.y;
      float _164 = _161 * _153.z;
      float _167 = _162 * vpiCompositionRate;
      float _168 = _163 * vpiCompositionRate;
      float _169 = _164 * vpiCompositionRate;
      float _170 = _167 + _143.x;
      float _171 = _168 + _143.y;
      float _172 = _169 + _143.z;
      float _173 = max(0.0f, _170);
      float _174 = max(0.0f, _171);
      float _175 = max(0.0f, _172);
      _177 = _173;
      _178 = _174;
      _179 = _175;
      _180 = _143.w;
    } else {
      _177 = _143.x;
      _178 = _143.y;
      _179 = _143.z;
      _180 = _143.w;
    }
  } else {
    _177 = 0.0f;
    _178 = 0.0f;
    _179 = 0.0f;
    _180 = 1.0f;
  }
  int _183 = AtmosphereFlags & 2;
  bool _184 = (_183 == 0);
  if (!_184) {
    float _188 = _66 * 0.0010000000474974513f;
    float _189 = _68 * 0.0010000000474974513f;
    float _192 = PlanetRadius + _67;
    float _193 = _192 * 0.0010000000474974513f;
    float _194 = _188 * _188;
    float _195 = _193 * _193;
    float _196 = _189 * _189;
    float _197 = _196 + _194;
    float _198 = _197 + _195;
    float _199 = sqrt(_198);
    float _202 = OuterAtmosphereRadius * 0.0010000000474974513f;
    bool _203 = !(_199 >= _202);
    bool _204 = !(_71.x == 0.0f);
    bool _205 = _204 && _203;
    if (_205) {
      float _211 = _66 - CameraPosition.x;
      float _212 = _67 - CameraPosition.y;
      float _213 = _68 - CameraPosition.z;
      float _214 = _211 * _211;
      float _215 = _212 * _212;
      float _216 = _214 + _215;
      float _217 = _213 * _213;
      float _218 = _216 + _217;
      float _219 = sqrt(_218);
      float _236 = (viewProjMat[0].x) * _66;
      float _237 = mad(_67, (viewProjMat[1].x), _236);
      float _238 = mad(_68, (viewProjMat[2].x), _237);
      float _239 = _238 + (viewProjMat[3].x);
      float _240 = (viewProjMat[0].y) * _66;
      float _241 = mad(_67, (viewProjMat[1].y), _240);
      float _242 = mad(_68, (viewProjMat[2].y), _241);
      float _243 = _242 + (viewProjMat[3].y);
      float _244 = (viewProjMat[0].w) * _66;
      float _245 = mad(_67, (viewProjMat[1].w), _244);
      float _246 = mad(_68, (viewProjMat[2].w), _245);
      float _247 = _246 + (viewProjMat[3].w);
      float _248 = _239 / _247;
      float _249 = _243 / _247;
      float _250 = _248 * 0.5f;
      float _251 = _249 * 0.5f;
      float _252 = _250 + 0.5f;
      float _253 = 0.5f - _251;
      float _254 = _219 * 0.0010000000474974513f;
      float _256 = _254 - AerialPerspectiveStartDepth;
      bool _257 = !(_256 <= 0.0f);
      if (_257) {
        float _261 = AtmosphereLerpWeight * _256;
        float _262 = saturate(_261);
        float _263 = OuterAtmosphereRadius - PlanetRadius;
        float _264 = 31999.998046875f / _263;
        float _265 = _264 * _254;
        bool _266 = (_265 < 0.5f);
        if (_266) {
          float _268 = _265 * 2.0f;
          float _269 = saturate(_268);
          _271 = _269;
          _272 = 0.5f;
        } else {
          _271 = 1.0f;
          _272 = _265;
        }
        float _273 = _272 * 0.03125f;
        float _274 = sqrt(_273);
        float _275 = _271 * _262;
        float4 _278 = AerialPerspectiveTexture.SampleLevel(BilinearClamp, float3(_252, _253, _274), 0.0f);
        // CUSTOM: Scale distant mountain aerial perspective density and brightness (1 = vanilla)
        float custom_ap_density = max(CUSTOM_DISTANT_HAZE_DENSITY, 0.0f);
        float custom_ap_brightness = max(CUSTOM_DISTANT_HAZE_BRIGHTNESS, 0.0f);
        float _283 = saturate(_278.w * _275 * custom_ap_density);
        float _288 = _275 * AerialPerspectiveIntensity * custom_ap_density * custom_ap_brightness;
        float _289 = _278.x * _288;
        float _290 = _289 * SunColor.x;
        float _291 = _278.y * _288;
        float _292 = _291 * SunColor.y;
        float _293 = _278.z * _288;
        float _294 = _293 * SunColor.z;
        float _295 = 1.0f - _283;
        float _296 = saturate(_295);
        _298 = _290;
        _299 = _292;
        _300 = _294;
        _301 = _296;
      } else {
        _298 = 0.0f;
        _299 = 0.0f;
        _300 = 0.0f;
        _301 = 1.0f;
      }
    } else {
      _298 = 0.0f;
      _299 = 0.0f;
      _300 = 0.0f;
      _301 = 1.0f;
    }
    float _302 = _298 * _180;
    float _303 = _299 * _180;
    float _304 = _300 * _180;
    float _305 = _302 + _177;
    float _306 = _303 + _178;
    float _307 = _304 + _179;
    float _308 = _301 * _180;
    _310 = _305;
    _311 = _306;
    _312 = _307;
    _313 = _308;
  } else {
    _310 = _177;
    _311 = _178;
    _312 = _179;
    _313 = _180;
  }
  SV_Target.x = _310;
  SV_Target.y = _311;
  SV_Target.z = _312;
  SV_Target.w = _313;
  return SV_Target;
}

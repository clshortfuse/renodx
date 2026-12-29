// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: SDR output, pixel shader.
// Vanilla, with the black floor fix only.
#include "./colorcorrectall.hlsli"

cbuffer cb0 : register(b0) {
  float cb0_012w : packoffset(c012.w);  // PostVibrance
  float cb0_013x : packoffset(c013.x);  // PostSaturation
  float cb0_013y : packoffset(c013.y);  // PostContrast
  float cb0_013z : packoffset(c013.z);  // PostBlackLevel
  float cb0_014x : packoffset(c014.x);  // OverlayColor.x
  float cb0_014y : packoffset(c014.y);  // OverlayColor.y
  float cb0_014z : packoffset(c014.z);  // OverlayColor.z
  float cb0_014w : packoffset(c014.w);  // OverlayColor.w
  float cb0_015x : packoffset(c015.x);  // ColorScale.x
  float cb0_015y : packoffset(c015.y);  // ColorScale.y
  float cb0_015z : packoffset(c015.z);  // ColorScale.z
  float cb0_016x : packoffset(c016.x);  // ColorSaturation.x
  float cb0_016y : packoffset(c016.y);  // ColorSaturation.y
  float cb0_016z : packoffset(c016.z);  // ColorSaturation.z
  float cb0_016w : packoffset(c016.w);  // ColorSaturation.w
  float cb0_017x : packoffset(c017.x);  // ColorContrast.x
  float cb0_017y : packoffset(c017.y);  // ColorContrast.y
  float cb0_017z : packoffset(c017.z);  // ColorContrast.z
  float cb0_017w : packoffset(c017.w);  // ColorContrast.w
  float cb0_018x : packoffset(c018.x);  // ColorGamma.x
  float cb0_018y : packoffset(c018.y);  // ColorGamma.y
  float cb0_018z : packoffset(c018.z);  // ColorGamma.z
  float cb0_018w : packoffset(c018.w);  // ColorGamma.w
  float cb0_019x : packoffset(c019.x);  // ColorGain.x
  float cb0_019y : packoffset(c019.y);  // ColorGain.y
  float cb0_019z : packoffset(c019.z);  // ColorGain.z
  float cb0_019w : packoffset(c019.w);  // ColorGain.w
  float cb0_020x : packoffset(c020.x);  // ColorOffset.x
  float cb0_020y : packoffset(c020.y);  // ColorOffset.y
  float cb0_020z : packoffset(c020.z);  // ColorOffset.z
  float cb0_020w : packoffset(c020.w);  // ColorOffset.w
  float cb0_021x : packoffset(c021.x);  // ColorSaturationShadows.x
  float cb0_021y : packoffset(c021.y);  // ColorSaturationShadows.y
  float cb0_021z : packoffset(c021.z);  // ColorSaturationShadows.z
  float cb0_021w : packoffset(c021.w);  // ColorSaturationShadows.w
  float cb0_022x : packoffset(c022.x);  // ColorContrastShadows.x
  float cb0_022y : packoffset(c022.y);  // ColorContrastShadows.y
  float cb0_022z : packoffset(c022.z);  // ColorContrastShadows.z
  float cb0_022w : packoffset(c022.w);  // ColorContrastShadows.w
  float cb0_023x : packoffset(c023.x);  // ColorGammaShadows.x
  float cb0_023y : packoffset(c023.y);  // ColorGammaShadows.y
  float cb0_023z : packoffset(c023.z);  // ColorGammaShadows.z
  float cb0_023w : packoffset(c023.w);  // ColorGammaShadows.w
  float cb0_024x : packoffset(c024.x);  // ColorGainShadows.x
  float cb0_024y : packoffset(c024.y);  // ColorGainShadows.y
  float cb0_024z : packoffset(c024.z);  // ColorGainShadows.z
  float cb0_024w : packoffset(c024.w);  // ColorGainShadows.w
  float cb0_025x : packoffset(c025.x);  // ColorOffsetShadows.x
  float cb0_025y : packoffset(c025.y);  // ColorOffsetShadows.y
  float cb0_025z : packoffset(c025.z);  // ColorOffsetShadows.z
  float cb0_025w : packoffset(c025.w);  // ColorOffsetShadows.w
  float cb0_026x : packoffset(c026.x);  // ColorSaturationMidtones.x
  float cb0_026y : packoffset(c026.y);  // ColorSaturationMidtones.y
  float cb0_026z : packoffset(c026.z);  // ColorSaturationMidtones.z
  float cb0_026w : packoffset(c026.w);  // ColorSaturationMidtones.w
  float cb0_027x : packoffset(c027.x);  // ColorContrastMidtones.x
  float cb0_027y : packoffset(c027.y);  // ColorContrastMidtones.y
  float cb0_027z : packoffset(c027.z);  // ColorContrastMidtones.z
  float cb0_027w : packoffset(c027.w);  // ColorContrastMidtones.w
  float cb0_028x : packoffset(c028.x);  // ColorGammaMidtones.x
  float cb0_028y : packoffset(c028.y);  // ColorGammaMidtones.y
  float cb0_028z : packoffset(c028.z);  // ColorGammaMidtones.z
  float cb0_028w : packoffset(c028.w);  // ColorGammaMidtones.w
  float cb0_029x : packoffset(c029.x);  // ColorGainMidtones.x
  float cb0_029y : packoffset(c029.y);  // ColorGainMidtones.y
  float cb0_029z : packoffset(c029.z);  // ColorGainMidtones.z
  float cb0_029w : packoffset(c029.w);  // ColorGainMidtones.w
  float cb0_030x : packoffset(c030.x);  // ColorOffsetMidtones.x
  float cb0_030y : packoffset(c030.y);  // ColorOffsetMidtones.y
  float cb0_030z : packoffset(c030.z);  // ColorOffsetMidtones.z
  float cb0_030w : packoffset(c030.w);  // ColorOffsetMidtones.w
  float cb0_031x : packoffset(c031.x);  // ColorSaturationHighlights.x
  float cb0_031y : packoffset(c031.y);  // ColorSaturationHighlights.y
  float cb0_031z : packoffset(c031.z);  // ColorSaturationHighlights.z
  float cb0_031w : packoffset(c031.w);  // ColorSaturationHighlights.w
  float cb0_032x : packoffset(c032.x);  // ColorContrastHighlights.x
  float cb0_032y : packoffset(c032.y);  // ColorContrastHighlights.y
  float cb0_032z : packoffset(c032.z);  // ColorContrastHighlights.z
  float cb0_032w : packoffset(c032.w);  // ColorContrastHighlights.w
  float cb0_033x : packoffset(c033.x);  // ColorGammaHighlights.x
  float cb0_033y : packoffset(c033.y);  // ColorGammaHighlights.y
  float cb0_033z : packoffset(c033.z);  // ColorGammaHighlights.z
  float cb0_033w : packoffset(c033.w);  // ColorGammaHighlights.w
  float cb0_034x : packoffset(c034.x);  // ColorGainHighlights.x
  float cb0_034y : packoffset(c034.y);  // ColorGainHighlights.y
  float cb0_034z : packoffset(c034.z);  // ColorGainHighlights.z
  float cb0_034w : packoffset(c034.w);  // ColorGainHighlights.w
  float cb0_035x : packoffset(c035.x);  // ColorOffsetHighlights.x
  float cb0_035y : packoffset(c035.y);  // ColorOffsetHighlights.y
  float cb0_035z : packoffset(c035.z);  // ColorOffsetHighlights.z
  float cb0_035w : packoffset(c035.w);  // ColorOffsetHighlights.w
  float cb0_036x : packoffset(c036.x);  // LUTSize
  float cb0_036w : packoffset(c036.w);  // ColorCorrectionShadowsMax
  float cb0_037x : packoffset(c037.x);  // ColorCorrectionHighlightsMin
  float cb0_037y : packoffset(c037.y);  // ColorCorrectionHighlightsMax
  float cb0_037z : packoffset(c037.z);  // BlueCorrection
  float cb0_037w : packoffset(c037.w);  // ExpandGamut
  float cb0_038x : packoffset(c038.x);  // ToneCurveAmount
  float cb0_038y : packoffset(c038.y);  // FilmSlope
  float cb0_038z : packoffset(c038.z);  // FilmToe
  float cb0_038w : packoffset(c038.w);  // FilmShoulder
  float cb0_039x : packoffset(c039.x);  // FilmBlackClip
  float cb0_039y : packoffset(c039.y);  // FilmWhiteClip
  float cb0_040x : packoffset(c040.x);  // MappingPolynomial.x
  float cb0_040y : packoffset(c040.y);  // MappingPolynomial.y
  float cb0_040z : packoffset(c040.z);  // MappingPolynomial.z
  float cb0_041y : packoffset(c041.y);  // InverseGamma.y
  int cb0_042x : packoffset(c042.x);  // OutputGamut
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);  // WorkingColorSpace.ToXYZ
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);  // WorkingColorSpace.FromXYZ
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);  // WorkingColorSpace.ToAP1
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);  // WorkingColorSpace.FromAP1
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);  // WorkingColorSpace.ToAP0
  int WorkingColorSpace_320 : packoffset(c020.x);  // WorkingColorSpace.bIsSRGB
};

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position,
  nointerpolation uint SV_RenderTargetArrayIndex : SV_RenderTargetArrayIndex
) : SV_Target {
  float4 SV_Target;
  float _10 = 0.5f / cb0_036x;
  float _11 = TEXCOORD.x - _10;
  float _12 = TEXCOORD.y - _10;
  float _13 = cb0_036x * _11;
  float _14 = cb0_036x * _12;
  float _15 = cb0_036x + -1.0f;
  float _16 = _13 / _15;
  float _17 = _14 / _15;
  float _18 = float((uint)(int)(SV_RenderTargetArrayIndex));
  float _19 = _18 / _15;
  bool _22 = (cb0_042x == 1);
  float _39;
  float _40;
  float _41;
  float _42;
  float _43;
  float _44;
  float _45;
  float _46;
  float _47;
  float _564;
  float _597;
  float _611;
  float _675;
  float _919;
  float _920;
  float _921;
  float _937;
  float _938;
  float _939;
  float _975;
  float _976;
  float _977;
  float _1001;
  float _1002;
  float _1003;
  float _1014;
  float _1025;
  float _1036;
  if (!_22) {
    bool _24 = (cb0_042x == 2);
    if (!_24) {
      bool _26 = (cb0_042x == 3);
      if (!_26) {
        bool _28 = (cb0_042x == 4);
        float _29 = select(_28, 1.0f, 1.705051064491272f);
        float _30 = select(_28, 0.0f, -0.6217921376228333f);
        float _31 = select(_28, 0.0f, -0.0832589864730835f);
        float _32 = select(_28, 0.0f, -0.13025647401809692f);
        float _33 = select(_28, 1.0f, 1.140804648399353f);
        float _34 = select(_28, 0.0f, -0.010548308491706848f);
        float _35 = select(_28, 0.0f, -0.024003351107239723f);
        float _36 = select(_28, 0.0f, -0.1289689838886261f);
        float _37 = select(_28, 1.0f, 1.1529725790023804f);
        _39 = _29;
        _40 = _30;
        _41 = _31;
        _42 = _32;
        _43 = _33;
        _44 = _34;
        _45 = _35;
        _46 = _36;
        _47 = _37;
      } else {
        _39 = 0.6954522132873535f;
        _40 = 0.14067870378494263f;
        _41 = 0.16386906802654266f;
        _42 = 0.044794563204050064f;
        _43 = 0.8596711158752441f;
        _44 = 0.0955343171954155f;
        _45 = -0.005525882821530104f;
        _46 = 0.004025210160762072f;
        _47 = 1.0015007257461548f;
      }
    } else {
      _39 = 1.0258246660232544f;
      _40 = -0.020053181797266006f;
      _41 = -0.005771636962890625f;
      _42 = -0.002234415616840124f;
      _43 = 1.0045864582061768f;
      _44 = -0.002352118492126465f;
      _45 = -0.005013350863009691f;
      _46 = -0.025290070101618767f;
      _47 = 1.0303035974502563f;
    }
  } else {
    _39 = 1.3792141675949097f;
    _40 = -0.30886411666870117f;
    _41 = -0.0703500509262085f;
    _42 = -0.06933490186929703f;
    _43 = 1.08229660987854f;
    _44 = -0.012961871922016144f;
    _45 = -0.0021590073592960835f;
    _46 = -0.0454593189060688f;
    _47 = 1.0476183891296387f;
  }
  float _48 = _16 + -0.4340175986289978f;
  float _49 = _17 + -0.4340175986289978f;
  float _50 = _19 + -0.4340175986289978f;
  float _51 = _48 * 14.0f;
  float _52 = _49 * 14.0f;
  float _53 = _50 * 14.0f;
  float _54 = exp2(_51);
  float _55 = exp2(_52);
  float _56 = exp2(_53);
  float _57 = _54 * 0.18000000715255737f;
  float _58 = _55 * 0.18000000715255737f;
  float _59 = _56 * 0.18000000715255737f;
  float _60 = _57 + -0.002667719265446067f;
  float _61 = _58 + -0.002667719265446067f;
  float _62 = _59 + -0.002667719265446067f;
  float _75 = (WorkingColorSpace_128[0].x) * _60;
  float _76 = mad((WorkingColorSpace_128[0].y), _61, _75);
  float _77 = mad((WorkingColorSpace_128[0].z), _62, _76);
  float _78 = (WorkingColorSpace_128[1].x) * _60;
  float _79 = mad((WorkingColorSpace_128[1].y), _61, _78);
  float _80 = mad((WorkingColorSpace_128[1].z), _62, _79);
  float _81 = (WorkingColorSpace_128[2].x) * _60;
  float _82 = mad((WorkingColorSpace_128[2].y), _61, _81);
  float _83 = mad((WorkingColorSpace_128[2].z), _62, _82);
  float _84 = dot(float3(_77, _80, _83), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _85 = _77 / _84;
  float _86 = _80 / _84;
  float _87 = _83 / _84;
  float _88 = _85 + -1.0f;
  float _89 = _86 + -1.0f;
  float _90 = _87 + -1.0f;
  float _91 = dot(float3(_88, _89, _90), float3(_88, _89, _90));
  float _92 = _91 * -4.0f;
  float _93 = exp2(_92);
  float _94 = 1.0f - _93;
  float _97 = _84 * _84;
  float _98 = _97 * -4.0f;
  float _99 = _98 * cb0_037w;
  float _100 = exp2(_99);
  float _101 = 1.0f - _100;
  float _102 = _101 * _94;
  float _103 = _77 * 1.3704125881195068f;
  float _104 = mad(-0.3292922377586365f, _80, _103);
  float _105 = mad(-0.06368321925401688f, _83, _104);
  float _106 = _77 * -0.08343357592821121f;
  float _107 = mad(1.0970927476882935f, _80, _106);
  float _108 = mad(-0.010861365124583244f, _83, _107);
  float _109 = _77 * -0.02579331398010254f;
  float _110 = mad(-0.09862580895423889f, _80, _109);
  float _111 = mad(1.2036951780319214f, _83, _110);
  float _112 = _105 - _77;
  float _113 = _108 - _80;
  float _114 = _111 - _83;
  float _115 = _112 * _102;
  float _116 = _113 * _102;
  float _117 = _114 * _102;
  float _118 = _115 + _77;
  float _119 = _116 + _80;
  float _120 = _117 + _83;
  float _121 = dot(float3(_118, _119, _120), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _132 = cb0_020x + cb0_025x;
  float _133 = cb0_020y + cb0_025y;
  float _134 = cb0_020z + cb0_025z;
  float _135 = cb0_020w + cb0_025w;
  float _146 = cb0_019x * cb0_024x;
  float _147 = cb0_019y * cb0_024y;
  float _148 = cb0_019z * cb0_024z;
  float _149 = cb0_019w * cb0_024w;
  float _160 = cb0_018x * cb0_023x;
  float _161 = cb0_018y * cb0_023y;
  float _162 = cb0_018z * cb0_023z;
  float _163 = cb0_018w * cb0_023w;
  float _174 = cb0_017x * cb0_022x;
  float _175 = cb0_017y * cb0_022y;
  float _176 = cb0_017z * cb0_022z;
  float _177 = cb0_017w * cb0_022w;
  float _188 = cb0_016x * cb0_021x;
  float _189 = cb0_016y * cb0_021y;
  float _190 = cb0_016z * cb0_021z;
  float _191 = cb0_016w * cb0_021w;
  float _192 = _188 * _191;
  float _193 = _189 * _191;
  float _194 = _190 * _191;
  float _195 = _118 - _121;
  float _196 = _119 - _121;
  float _197 = _120 - _121;
  float _198 = _192 * _195;
  float _199 = _193 * _196;
  float _200 = _194 * _197;
  float _201 = _198 + _121;
  float _202 = _199 + _121;
  float _203 = _200 + _121;
  float _204 = max(0.0f, _201);
  float _205 = max(0.0f, _202);
  float _206 = max(0.0f, _203);
  float _207 = _174 * _177;
  float _208 = _175 * _177;
  float _209 = _176 * _177;
  float _210 = _204 * 5.55555534362793f;
  float _211 = _205 * 5.55555534362793f;
  float _212 = _206 * 5.55555534362793f;
  float _213 = log2(_210);
  float _214 = log2(_211);
  float _215 = log2(_212);
  float _216 = _207 * _213;
  float _217 = _208 * _214;
  float _218 = _209 * _215;
  float _219 = exp2(_216);
  float _220 = exp2(_217);
  float _221 = exp2(_218);
  float _222 = _219 * 0.18000000715255737f;
  float _223 = _220 * 0.18000000715255737f;
  float _224 = _221 * 0.18000000715255737f;
  float _225 = _160 * _163;
  float _226 = _161 * _163;
  float _227 = _162 * _163;
  float _228 = 1.0f / _225;
  float _229 = 1.0f / _226;
  float _230 = 1.0f / _227;
  float _231 = log2(_222);
  float _232 = log2(_223);
  float _233 = log2(_224);
  float _234 = _231 * _228;
  float _235 = _232 * _229;
  float _236 = _233 * _230;
  float _237 = exp2(_234);
  float _238 = exp2(_235);
  float _239 = exp2(_236);
  float _240 = _146 * _149;
  float _241 = _147 * _149;
  float _242 = _148 * _149;
  float _243 = _240 * _237;
  float _244 = _241 * _238;
  float _245 = _242 * _239;
  float _246 = _132 + _135;
  float _247 = _133 + _135;
  float _248 = _134 + _135;
  float _249 = _246 + _243;
  float _250 = _247 + _244;
  float _251 = _248 + _245;
  float _253 = _121 / cb0_036w;
  float _254 = saturate(_253);
  float _255 = _254 * 2.0f;
  float _256 = 3.0f - _255;
  float _257 = _254 * _254;
  float _258 = _257 * _256;
  float _259 = 1.0f - _258;
  float _265 = cb0_020x + cb0_035x;
  float _266 = cb0_020y + cb0_035y;
  float _267 = cb0_020z + cb0_035z;
  float _268 = cb0_020w + cb0_035w;
  float _274 = cb0_019x * cb0_034x;
  float _275 = cb0_019y * cb0_034y;
  float _276 = cb0_019z * cb0_034z;
  float _277 = cb0_019w * cb0_034w;
  float _283 = cb0_018x * cb0_033x;
  float _284 = cb0_018y * cb0_033y;
  float _285 = cb0_018z * cb0_033z;
  float _286 = cb0_018w * cb0_033w;
  float _292 = cb0_017x * cb0_032x;
  float _293 = cb0_017y * cb0_032y;
  float _294 = cb0_017z * cb0_032z;
  float _295 = cb0_017w * cb0_032w;
  float _301 = cb0_016x * cb0_031x;
  float _302 = cb0_016y * cb0_031y;
  float _303 = cb0_016z * cb0_031z;
  float _304 = cb0_016w * cb0_031w;
  float _305 = _301 * _304;
  float _306 = _302 * _304;
  float _307 = _303 * _304;
  float _308 = _305 * _195;
  float _309 = _306 * _196;
  float _310 = _307 * _197;
  float _311 = _308 + _121;
  float _312 = _309 + _121;
  float _313 = _310 + _121;
  float _314 = max(0.0f, _311);
  float _315 = max(0.0f, _312);
  float _316 = max(0.0f, _313);
  float _317 = _292 * _295;
  float _318 = _293 * _295;
  float _319 = _294 * _295;
  float _320 = _314 * 5.55555534362793f;
  float _321 = _315 * 5.55555534362793f;
  float _322 = _316 * 5.55555534362793f;
  float _323 = log2(_320);
  float _324 = log2(_321);
  float _325 = log2(_322);
  float _326 = _317 * _323;
  float _327 = _318 * _324;
  float _328 = _319 * _325;
  float _329 = exp2(_326);
  float _330 = exp2(_327);
  float _331 = exp2(_328);
  float _332 = _329 * 0.18000000715255737f;
  float _333 = _330 * 0.18000000715255737f;
  float _334 = _331 * 0.18000000715255737f;
  float _335 = _283 * _286;
  float _336 = _284 * _286;
  float _337 = _285 * _286;
  float _338 = 1.0f / _335;
  float _339 = 1.0f / _336;
  float _340 = 1.0f / _337;
  float _341 = log2(_332);
  float _342 = log2(_333);
  float _343 = log2(_334);
  float _344 = _341 * _338;
  float _345 = _342 * _339;
  float _346 = _343 * _340;
  float _347 = exp2(_344);
  float _348 = exp2(_345);
  float _349 = exp2(_346);
  float _350 = _274 * _277;
  float _351 = _275 * _277;
  float _352 = _276 * _277;
  float _353 = _350 * _347;
  float _354 = _351 * _348;
  float _355 = _352 * _349;
  float _356 = _265 + _268;
  float _357 = _266 + _268;
  float _358 = _267 + _268;
  float _359 = _356 + _353;
  float _360 = _357 + _354;
  float _361 = _358 + _355;
  float _364 = cb0_037y - cb0_037x;
  float _365 = _121 - cb0_037x;
  float _366 = _365 / _364;
  float _367 = saturate(_366);
  float _368 = _367 * 2.0f;
  float _369 = 3.0f - _368;
  float _370 = _367 * _367;
  float _371 = _370 * _369;
  float _377 = cb0_020x + cb0_030x;
  float _378 = cb0_020y + cb0_030y;
  float _379 = cb0_020z + cb0_030z;
  float _380 = cb0_020w + cb0_030w;
  float _386 = cb0_019x * cb0_029x;
  float _387 = cb0_019y * cb0_029y;
  float _388 = cb0_019z * cb0_029z;
  float _389 = cb0_019w * cb0_029w;
  float _395 = cb0_018x * cb0_028x;
  float _396 = cb0_018y * cb0_028y;
  float _397 = cb0_018z * cb0_028z;
  float _398 = cb0_018w * cb0_028w;
  float _404 = cb0_017x * cb0_027x;
  float _405 = cb0_017y * cb0_027y;
  float _406 = cb0_017z * cb0_027z;
  float _407 = cb0_017w * cb0_027w;
  float _413 = cb0_016x * cb0_026x;
  float _414 = cb0_016y * cb0_026y;
  float _415 = cb0_016z * cb0_026z;
  float _416 = cb0_016w * cb0_026w;
  float _417 = _413 * _416;
  float _418 = _414 * _416;
  float _419 = _415 * _416;
  float _420 = _417 * _195;
  float _421 = _418 * _196;
  float _422 = _419 * _197;
  float _423 = _420 + _121;
  float _424 = _421 + _121;
  float _425 = _422 + _121;
  float _426 = max(0.0f, _423);
  float _427 = max(0.0f, _424);
  float _428 = max(0.0f, _425);
  float _429 = _404 * _407;
  float _430 = _405 * _407;
  float _431 = _406 * _407;
  float _432 = _426 * 5.55555534362793f;
  float _433 = _427 * 5.55555534362793f;
  float _434 = _428 * 5.55555534362793f;
  float _435 = log2(_432);
  float _436 = log2(_433);
  float _437 = log2(_434);
  float _438 = _429 * _435;
  float _439 = _430 * _436;
  float _440 = _431 * _437;
  float _441 = exp2(_438);
  float _442 = exp2(_439);
  float _443 = exp2(_440);
  float _444 = _441 * 0.18000000715255737f;
  float _445 = _442 * 0.18000000715255737f;
  float _446 = _443 * 0.18000000715255737f;
  float _447 = _395 * _398;
  float _448 = _396 * _398;
  float _449 = _397 * _398;
  float _450 = 1.0f / _447;
  float _451 = 1.0f / _448;
  float _452 = 1.0f / _449;
  float _453 = log2(_444);
  float _454 = log2(_445);
  float _455 = log2(_446);
  float _456 = _453 * _450;
  float _457 = _454 * _451;
  float _458 = _455 * _452;
  float _459 = exp2(_456);
  float _460 = exp2(_457);
  float _461 = exp2(_458);
  float _462 = _386 * _389;
  float _463 = _387 * _389;
  float _464 = _388 * _389;
  float _465 = _462 * _459;
  float _466 = _463 * _460;
  float _467 = _464 * _461;
  float _468 = _377 + _380;
  float _469 = _378 + _380;
  float _470 = _379 + _380;
  float _471 = _468 + _465;
  float _472 = _469 + _466;
  float _473 = _470 + _467;
  float _474 = _258 - _371;
  float _475 = _259 * _249;
  float _476 = _259 * _250;
  float _477 = _259 * _251;
  float _478 = _471 * _474;
  float _479 = _472 * _474;
  float _480 = _473 * _474;
  float _481 = _371 * _359;
  float _482 = _371 * _360;
  float _483 = _371 * _361;
  float _484 = _481 + _475;
  float _485 = _484 + _478;
  float _486 = _482 + _476;
  float _487 = _486 + _479;
  float _488 = _483 + _477;
  float _489 = _488 + _480;

  // CUSTOM: black floor fix. Computes ColorCorrectAll again from the color after ExpandGamut and replaces the vanilla result.
  if (SHADOW_COLOR_OFFSET_FIX_TYPE != 0.f) {
    unrealengine::lutbuilder::Config custom_config = unrealengine::lutbuilder::config::Create();
    custom_config.color_correction.global.saturation = float4(cb0_016x, cb0_016y, cb0_016z, cb0_016w);
    custom_config.color_correction.global.contrast = float4(cb0_017x, cb0_017y, cb0_017z, cb0_017w);
    custom_config.color_correction.global.gamma = float4(cb0_018x, cb0_018y, cb0_018z, cb0_018w);
    custom_config.color_correction.global.gain = float4(cb0_019x, cb0_019y, cb0_019z, cb0_019w);
    custom_config.color_correction.global.offset = float4(cb0_020x, cb0_020y, cb0_020z, cb0_020w);
    custom_config.color_correction.shadows.saturation = float4(cb0_021x, cb0_021y, cb0_021z, cb0_021w);
    custom_config.color_correction.shadows.contrast = float4(cb0_022x, cb0_022y, cb0_022z, cb0_022w);
    custom_config.color_correction.shadows.gamma = float4(cb0_023x, cb0_023y, cb0_023z, cb0_023w);
    custom_config.color_correction.shadows.gain = float4(cb0_024x, cb0_024y, cb0_024z, cb0_024w);
    custom_config.color_correction.shadows.offset = float4(cb0_025x, cb0_025y, cb0_025z, cb0_025w);
    custom_config.color_correction.midtones.saturation = float4(cb0_026x, cb0_026y, cb0_026z, cb0_026w);
    custom_config.color_correction.midtones.contrast = float4(cb0_027x, cb0_027y, cb0_027z, cb0_027w);
    custom_config.color_correction.midtones.gamma = float4(cb0_028x, cb0_028y, cb0_028z, cb0_028w);
    custom_config.color_correction.midtones.gain = float4(cb0_029x, cb0_029y, cb0_029z, cb0_029w);
    custom_config.color_correction.midtones.offset = float4(cb0_030x, cb0_030y, cb0_030z, cb0_030w);
    custom_config.color_correction.highlights.saturation = float4(cb0_031x, cb0_031y, cb0_031z, cb0_031w);
    custom_config.color_correction.highlights.contrast = float4(cb0_032x, cb0_032y, cb0_032z, cb0_032w);
    custom_config.color_correction.highlights.gamma = float4(cb0_033x, cb0_033y, cb0_033z, cb0_033w);
    custom_config.color_correction.highlights.gain = float4(cb0_034x, cb0_034y, cb0_034z, cb0_034w);
    custom_config.color_correction.highlights.offset = float4(cb0_035x, cb0_035y, cb0_035z, cb0_035w);
    custom_config.color_correction.shadows_max = cb0_036w;
    custom_config.color_correction.highlights_min = cb0_037x;
    custom_config.color_correction.highlights_max = cb0_037y;
    float3 fixed_color = unrealengine::lutbuilder::ColorCorrectAllFixed(float3(_118, _119, _120), custom_config.color_correction);
    _485 = fixed_color.x;
    _487 = fixed_color.y;
    _489 = fixed_color.z;
  }

  float _491 = _485 * 0.9386394023895264f;
  float _492 = mad(-4.540197551250458e-09f, _487, _491);
  float _493 = mad(0.061360642313957214f, _489, _492);
  float _494 = _485 * 6.775371730327606e-08f;
  float _495 = mad(0.8307942152023315f, _487, _494);
  float _496 = mad(0.169205904006958f, _489, _495);
  float _497 = _485 * -9.313225746154785e-10f;
  float _498 = mad(-2.3283064365386963e-10f, _487, _497);
  float _499 = _493 - _485;
  float _500 = _496 - _487;
  float _501 = _499 * cb0_037z;
  float _502 = _500 * cb0_037z;
  float _503 = _498 * cb0_037z;
  float _504 = _501 + _485;
  float _505 = _502 + _487;
  float _506 = _503 + _489;
  float _507 = _504 * 0.6954522132873535f;
  float _508 = mad(0.14067868888378143f, _505, _507);
  float _509 = mad(0.16386905312538147f, _506, _508);
  float _510 = _504 * 0.044794581830501556f;
  float _511 = mad(0.8596711158752441f, _505, _510);
  float _512 = mad(0.0955343246459961f, _506, _511);
  float _513 = _504 * -0.005525882821530104f;
  float _514 = mad(0.004025210160762072f, _505, _513);
  float _515 = mad(1.0015007257461548f, _506, _514);
  float _516 = min(_509, _512);
  float _517 = min(_516, _515);
  float _518 = max(_509, _512);
  float _519 = max(_518, _515);
  float _520 = max(_519, 1.000000013351432e-10f);
  float _521 = max(_517, 1.000000013351432e-10f);
  float _522 = _520 - _521;
  float _523 = max(_519, 0.009999999776482582f);
  float _524 = _522 / _523;
  float _525 = _515 - _512;
  float _526 = _525 * _515;
  float _527 = _512 - _509;
  float _528 = _527 * _512;
  float _529 = _526 + _528;
  float _530 = _509 - _515;
  float _531 = _530 * _509;
  float _532 = _529 + _531;
  float _533 = sqrt(_532);
  float _534 = _533 * 1.75f;
  float _535 = _512 + _509;
  float _536 = _535 + _515;
  float _537 = _536 + _534;
  float _538 = _537 * 0.3333333432674408f;
  float _539 = _524 + -0.4000000059604645f;
  float _540 = _539 * 5.0f;
  float _541 = _539 * 2.5f;
  float _542 = abs(_541);
  float _543 = 1.0f - _542;
  float _544 = max(_543, 0.0f);
  bool _545 = (_540 > 0.0f);
  bool _546 = (_540 < 0.0f);
  int _547 = (int)(uint)(_545);
  int _548 = (int)(uint)(_546);
  int _549 = _547 - _548;
  float _550 = float((int)(_549));
  float _551 = _544 * _544;
  float _552 = 1.0f - _551;
  float _553 = _550 * _552;
  float _554 = _553 + 1.0f;
  float _555 = _554 * 0.02500000037252903f;
  bool _556 = !(_538 <= 0.0533333346247673f);
  if (_556) {
    bool _558 = !(_538 >= 0.1599999964237213f);
    if (_558) {
      float _560 = 0.23999999463558197f / _537;
      float _561 = _560 + -0.5f;
      float _562 = _561 * _555;
      _564 = _562;
    } else {
      _564 = 0.0f;
    }
  } else {
    _564 = _555;
  }
  float _565 = _564 + 1.0f;
  float _566 = _565 * _509;
  float _567 = _565 * _512;
  float _568 = _565 * _515;
  bool _569 = (_566 == _567);
  bool _570 = (_567 == _568);
  bool _571 = _569 && _570;
  if (!_571) {
    float _573 = _566 * 2.0f;
    float _574 = _573 - _567;
    float _575 = _574 - _568;
    float _576 = _512 - _515;
    float _577 = _576 * 1.7320507764816284f;
    float _578 = _577 * _565;
    float _579 = _578 / _575;
    float _580 = atan(_579);
    float _581 = _580 + 3.1415927410125732f;
    float _582 = _580 + -3.1415927410125732f;
    bool _583 = (_575 < 0.0f);
    bool _584 = (_575 == 0.0f);
    bool _585 = (_578 >= 0.0f);
    bool _586 = (_578 < 0.0f);
    bool _587 = _585 && _583;
    float _588 = select(_587, _581, _580);
    bool _589 = _586 && _583;
    float _590 = select(_589, _582, _588);
    bool _591 = _586 && _584;
    bool _592 = _585 && _584;
    float _593 = _590 * 57.2957763671875f;
    float _594 = select(_591, -90.0f, _593);
    float _595 = select(_592, 90.0f, _594);
    _597 = _595;
  } else {
    _597 = 0.0f;
  }
  bool _598 = (_597 < 0.0f);
  float _599 = _597 + 360.0f;
  float _600 = select(_598, _599, _597);
  float _601 = max(_600, 0.0f);
  float _602 = min(_601, 360.0f);
  bool _603 = (_602 < -180.0f);
  if (_603) {
    float _605 = _602 + 360.0f;
    _611 = _605;
  } else {
    bool _607 = (_602 > 180.0f);
    if (_607) {
      float _609 = _602 + -360.0f;
      _611 = _609;
    } else {
      _611 = _602;
    }
  }
  float _612 = _611 * 0.014814814552664757f;
  float _613 = abs(_612);
  float _614 = 1.0f - _613;
  float _615 = saturate(_614);
  float _616 = _615 * 2.0f;
  float _617 = 3.0f - _616;
  float _618 = _615 * _615;
  float _619 = _618 * _617;
  float _620 = 0.029999999329447746f - _566;
  float _621 = _524 * 0.18000000715255737f;
  float _622 = _621 * _620;
  float _623 = _619 * _619;
  float _624 = _623 * _622;
  float _625 = _624 + _566;
  float _626 = _625 * 1.4514392614364624f;
  float _627 = mad(-0.2365107536315918f, _567, _626);
  float _628 = mad(-0.21492856740951538f, _568, _627);
  float _629 = _625 * -0.07655377686023712f;
  float _630 = mad(1.17622971534729f, _567, _629);
  float _631 = mad(-0.09967592358589172f, _568, _630);
  float _632 = _625 * 0.008316148072481155f;
  float _633 = mad(-0.006032449658960104f, _567, _632);
  float _634 = mad(0.9977163076400757f, _568, _633);
  float _635 = max(0.0f, _628);
  float _636 = max(0.0f, _631);
  float _637 = max(0.0f, _634);
  float _638 = dot(float3(_635, _636, _637), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _639 = _635 - _638;
  float _640 = _636 - _638;
  float _641 = _637 - _638;
  float _642 = _639 * 0.9599999785423279f;
  float _643 = _640 * 0.9599999785423279f;
  float _644 = _641 * 0.9599999785423279f;
  float _645 = _642 + _638;
  float _646 = _643 + _638;
  float _647 = _644 + _638;
  float _650 = cb0_039x + 1.0f;
  float _653 = _650 - cb0_038z;
  float _655 = cb0_039y + 1.0f;
  float _657 = _655 - cb0_038w;
  bool _658 = (cb0_038z > 0.800000011920929f);
  if (_658) {
    float _661 = 0.8199999928474426f - cb0_038z;
    float _662 = _661 / cb0_038y;
    float _663 = _662 + -0.7447274923324585f;
    _675 = _663;
  } else {
    float _665 = cb0_039x + 0.18000000715255737f;
    float _666 = _665 / _653;
    float _667 = 2.0f - _666;
    float _668 = _666 / _667;
    float _669 = log2(_668);
    float _670 = _669 * 0.3465735912322998f;
    float _671 = _653 / cb0_038y;
    float _672 = _670 * _671;
    float _673 = -0.7447274923324585f - _672;
    _675 = _673;
  }
  float _676 = 1.0f - cb0_038z;
  float _677 = _676 / cb0_038y;
  float _678 = _677 - _675;
  float _679 = cb0_038w / cb0_038y;
  float _680 = _679 - _678;
  float _681 = log2(_645);
  float _682 = log2(_646);
  float _683 = log2(_647);
  float _684 = _681 * 0.3010300099849701f;
  float _685 = _682 * 0.3010300099849701f;
  float _686 = _683 * 0.3010300099849701f;
  float _687 = _684 + _678;
  float _688 = _685 + _678;
  float _689 = _686 + _678;
  float _690 = cb0_038y * _687;
  float _691 = cb0_038y * _688;
  float _692 = cb0_038y * _689;
  float _693 = _653 * 2.0f;
  float _694 = cb0_038y * -2.0f;
  float _695 = _694 / _653;
  float _696 = _684 - _675;
  float _697 = _685 - _675;
  float _698 = _686 - _675;
  float _699 = _696 * 1.4426950216293335f;
  float _700 = _699 * _695;
  float _701 = _697 * 1.4426950216293335f;
  float _702 = _701 * _695;
  float _703 = _698 * 1.4426950216293335f;
  float _704 = _703 * _695;
  float _705 = exp2(_700);
  float _706 = exp2(_702);
  float _707 = exp2(_704);
  float _708 = _705 + 1.0f;
  float _709 = _706 + 1.0f;
  float _710 = _707 + 1.0f;
  float _711 = _693 / _708;
  float _712 = _693 / _709;
  float _713 = _693 / _710;
  float _714 = _711 - cb0_039x;
  float _715 = _712 - cb0_039x;
  float _716 = _713 - cb0_039x;
  float _717 = _657 * 2.0f;
  float _718 = cb0_038y * 2.0f;
  float _719 = _718 / _657;
  float _720 = _684 - _680;
  float _721 = _685 - _680;
  float _722 = _686 - _680;
  float _723 = _720 * 1.4426950216293335f;
  float _724 = _723 * _719;
  float _725 = _721 * 1.4426950216293335f;
  float _726 = _725 * _719;
  float _727 = _722 * 1.4426950216293335f;
  float _728 = _727 * _719;
  float _729 = exp2(_724);
  float _730 = exp2(_726);
  float _731 = exp2(_728);
  float _732 = _729 + 1.0f;
  float _733 = _730 + 1.0f;
  float _734 = _731 + 1.0f;
  float _735 = _717 / _732;
  float _736 = _717 / _733;
  float _737 = _717 / _734;
  float _738 = _655 - _735;
  float _739 = _655 - _736;
  float _740 = _655 - _737;
  bool _741 = (_684 < _675);
  bool _742 = (_685 < _675);
  bool _743 = (_686 < _675);
  float _744 = select(_741, _714, _690);
  float _745 = select(_742, _715, _691);
  float _746 = select(_743, _716, _692);
  bool _747 = (_684 > _680);
  bool _748 = (_685 > _680);
  bool _749 = (_686 > _680);
  float _750 = select(_747, _738, _690);
  float _751 = select(_748, _739, _691);
  float _752 = select(_749, _740, _692);
  float _753 = _680 - _675;
  float _754 = _696 / _753;
  float _755 = _697 / _753;
  float _756 = _698 / _753;
  float _757 = saturate(_754);
  float _758 = saturate(_755);
  float _759 = saturate(_756);
  bool _760 = (_680 < _675);
  float _761 = 1.0f - _757;
  float _762 = 1.0f - _758;
  float _763 = 1.0f - _759;
  float _764 = select(_760, _761, _757);
  float _765 = select(_760, _762, _758);
  float _766 = select(_760, _763, _759);
  float _767 = _764 * 2.0f;
  float _768 = _765 * 2.0f;
  float _769 = _766 * 2.0f;
  float _770 = 3.0f - _767;
  float _771 = 3.0f - _768;
  float _772 = 3.0f - _769;
  float _773 = _750 - _744;
  float _774 = _751 - _745;
  float _775 = _752 - _746;
  float _776 = _764 * _764;
  float _777 = _776 * _773;
  float _778 = _777 * _770;
  float _779 = _765 * _765;
  float _780 = _779 * _774;
  float _781 = _780 * _771;
  float _782 = _766 * _766;
  float _783 = _782 * _775;
  float _784 = _783 * _772;
  float _785 = _778 + _744;
  float _786 = _781 + _745;
  float _787 = _784 + _746;
  float _788 = dot(float3(_785, _786, _787), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _789 = _785 - _788;
  float _790 = _786 - _788;
  float _791 = _787 - _788;
  float _792 = _789 * 0.9300000071525574f;
  float _793 = _790 * 0.9300000071525574f;
  float _794 = _791 * 0.9300000071525574f;
  float _795 = _792 + _788;
  float _796 = _793 + _788;
  float _797 = _794 + _788;
  float _798 = max(0.0f, _795);
  float _799 = max(0.0f, _796);
  float _800 = max(0.0f, _797);
  float _802 = _798 - _504;
  float _803 = _799 - _505;
  float _804 = _800 - _506;
  float _805 = cb0_038x * _802;
  float _806 = cb0_038x * _803;
  float _807 = cb0_038x * _804;
  float _808 = _805 + _504;
  float _809 = _806 + _505;
  float _810 = _807 + _506;
  float _811 = _808 * 1.065374732017517f;
  float _812 = mad(1.451815478503704e-06f, _809, _811);
  float _813 = mad(-0.06537103652954102f, _810, _812);
  float _814 = _808 * -2.57161445915699e-07f;
  float _815 = mad(1.2036634683609009f, _809, _814);
  float _816 = mad(-0.20366770029067993f, _810, _815);
  float _817 = _808 * 1.862645149230957e-08f;
  float _818 = mad(2.0954757928848267e-08f, _809, _817);
  float _819 = mad(0.9999996423721313f, _810, _818);
  float _820 = _813 - _808;
  float _821 = _816 - _809;
  float _822 = _819 - _810;
  float _823 = _820 * cb0_037z;
  float _824 = _821 * cb0_037z;
  float _825 = _822 * cb0_037z;
  float _826 = _823 + _808;
  float _827 = _824 + _809;
  float _828 = _825 + _810;
  float _841 = (WorkingColorSpace_192[0].x) * _826;
  float _842 = mad((WorkingColorSpace_192[0].y), _827, _841);
  float _843 = mad((WorkingColorSpace_192[0].z), _828, _842);
  float _844 = (WorkingColorSpace_192[1].x) * _826;
  float _845 = mad((WorkingColorSpace_192[1].y), _827, _844);
  float _846 = mad((WorkingColorSpace_192[1].z), _828, _845);
  float _847 = (WorkingColorSpace_192[2].x) * _826;
  float _848 = mad((WorkingColorSpace_192[2].y), _827, _847);
  float _849 = mad((WorkingColorSpace_192[2].z), _828, _848);
  float _850 = max(0.0f, _843);
  float _851 = max(0.0f, _846);
  float _852 = max(0.0f, _849);
  float _855 = cb0_040x * _850;
  float _856 = cb0_040x * _851;
  float _857 = cb0_040x * _852;
  float _860 = cb0_040y + _855;
  float _861 = _860 * _850;
  float _862 = _861 + cb0_040z;
  float _863 = cb0_040y + _856;
  float _864 = _863 * _851;
  float _865 = _864 + cb0_040z;
  float _866 = cb0_040y + _857;
  float _867 = _866 * _852;
  float _868 = _867 + cb0_040z;
  float _878 = cb0_015x * _862;
  float _879 = cb0_015y * _865;
  float _880 = cb0_015z * _868;
  float _881 = cb0_014x - _878;
  float _882 = cb0_014y - _879;
  float _883 = cb0_014z - _880;
  float _884 = _881 * cb0_014w;
  float _885 = _882 * cb0_014w;
  float _886 = _883 * cb0_014w;
  float _887 = _884 + _878;
  float _888 = _885 + _879;
  float _889 = _886 + _880;
  float _892 = max(0.0f, _887);
  float _893 = max(0.0f, _888);
  float _894 = max(0.0f, _889);
  float _895 = log2(_892);
  float _896 = log2(_893);
  float _897 = log2(_894);
  float _898 = _895 * cb0_041y;
  float _899 = _896 * cb0_041y;
  float _900 = _897 * cb0_041y;
  float _901 = exp2(_898);
  float _902 = exp2(_899);
  float _903 = exp2(_900);
  bool _910 = !(cb0_013z == 0.0f);
  if (_910) {
    float _912 = _901 - cb0_013z;
    float _913 = _902 - cb0_013z;
    float _914 = _903 - cb0_013z;
    float _915 = max(0.0f, _912);
    float _916 = max(0.0f, _913);
    float _917 = max(0.0f, _914);
    _919 = _915;
    _920 = _916;
    _921 = _917;
  } else {
    _919 = _901;
    _920 = _902;
    _921 = _903;
  }
  bool _922 = !(cb0_013y == 1.0f);
  if (_922) {
    float _924 = _919 + -0.18000000715255737f;
    float _925 = _920 + -0.18000000715255737f;
    float _926 = _921 + -0.18000000715255737f;
    float _927 = _924 * cb0_013y;
    float _928 = _925 * cb0_013y;
    float _929 = _926 * cb0_013y;
    float _930 = _927 + 0.18000000715255737f;
    float _931 = _928 + 0.18000000715255737f;
    float _932 = _929 + 0.18000000715255737f;
    float _933 = max(0.0f, _930);
    float _934 = max(0.0f, _931);
    float _935 = max(0.0f, _932);
    _937 = _933;
    _938 = _934;
    _939 = _935;
  } else {
    _937 = _919;
    _938 = _920;
    _939 = _921;
  }
  float _940 = dot(float3(_937, _938, _939), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _941 = _937 - _940;
  float _942 = _938 - _940;
  float _943 = _939 - _940;
  float _944 = _941 * cb0_013x;
  float _945 = _942 * cb0_013x;
  float _946 = _943 * cb0_013x;
  float _947 = _944 + _940;
  float _948 = _945 + _940;
  float _949 = _946 + _940;
  bool _950 = !(cb0_012w == 0.0f);
  if (_950) {
    float _952 = max(_948, _949);
    float _953 = max(_947, _952);
    float _954 = min(_948, _949);
    float _955 = min(_947, _954);
    float _956 = _953 - _955;
    float _957 = saturate(_956);
    bool _958 = (cb0_012w > 0.0f);
    bool _959 = (cb0_012w < 0.0f);
    int _960 = (int)(uint)(_958);
    int _961 = (int)(uint)(_959);
    int _962 = _960 - _961;
    float _963 = float((int)(_962));
    float _964 = _957 * _963;
    float _965 = 1.0f - _964;
    float _966 = _965 * cb0_012w;
    float _967 = _966 + 1.0f;
    float _968 = _967 * _944;
    float _969 = _967 * _945;
    float _970 = _967 * _946;
    float _971 = _968 + _940;
    float _972 = _969 + _940;
    float _973 = _970 + _940;
    _975 = _971;
    _976 = _972;
    _977 = _973;
  } else {
    _975 = _947;
    _976 = _948;
    _977 = _949;
  }
  bool _980 = (WorkingColorSpace_320 == 0);
  if (_980) {
    float _982 = (WorkingColorSpace_128[0].x) * _975;
    float _983 = mad((WorkingColorSpace_128[0].y), _976, _982);
    float _984 = mad((WorkingColorSpace_128[0].z), _977, _983);
    float _985 = (WorkingColorSpace_128[1].x) * _975;
    float _986 = mad((WorkingColorSpace_128[1].y), _976, _985);
    float _987 = mad((WorkingColorSpace_128[1].z), _977, _986);
    float _988 = (WorkingColorSpace_128[2].x) * _975;
    float _989 = mad((WorkingColorSpace_128[2].y), _976, _988);
    float _990 = mad((WorkingColorSpace_128[2].z), _977, _989);
    float _991 = _984 * _39;
    float _992 = mad(_40, _987, _991);
    float _993 = mad(_41, _990, _992);
    float _994 = _984 * _42;
    float _995 = mad(_43, _987, _994);
    float _996 = mad(_44, _990, _995);
    float _997 = _984 * _45;
    float _998 = mad(_46, _987, _997);
    float _999 = mad(_47, _990, _998);
    _1001 = _993;
    _1002 = _996;
    _1003 = _999;
  } else {
    _1001 = _975;
    _1002 = _976;
    _1003 = _977;
  }
  bool _1004 = (_1001 < 0.0031306699384003878f);
  if (_1004) {
    float _1006 = _1001 * 12.920000076293945f;
    _1014 = _1006;
  } else {
    float _1008 = log2(_1001);
    float _1009 = _1008 * 0.4166666567325592f;
    float _1010 = exp2(_1009);
    float _1011 = _1010 * 1.0549999475479126f;
    float _1012 = _1011 + -0.054999999701976776f;
    _1014 = _1012;
  }
  bool _1015 = (_1002 < 0.0031306699384003878f);
  if (_1015) {
    float _1017 = _1002 * 12.920000076293945f;
    _1025 = _1017;
  } else {
    float _1019 = log2(_1002);
    float _1020 = _1019 * 0.4166666567325592f;
    float _1021 = exp2(_1020);
    float _1022 = _1021 * 1.0549999475479126f;
    float _1023 = _1022 + -0.054999999701976776f;
    _1025 = _1023;
  }
  bool _1026 = (_1003 < 0.0031306699384003878f);
  if (_1026) {
    float _1028 = _1003 * 12.920000076293945f;
    _1036 = _1028;
  } else {
    float _1030 = log2(_1003);
    float _1031 = _1030 * 0.4166666567325592f;
    float _1032 = exp2(_1031);
    float _1033 = _1032 * 1.0549999475479126f;
    float _1034 = _1033 + -0.054999999701976776f;
    _1036 = _1034;
  }
  float _1037 = _1014 * 0.9523810148239136f;
  float _1038 = _1025 * 0.9523810148239136f;
  float _1039 = _1036 * 0.9523810148239136f;
  SV_Target.x = _1037;
  SV_Target.y = _1038;
  SV_Target.z = _1039;
  SV_Target.w = 0.0f;
  return SV_Target;
}

// Cronos: The New Dawn (buildid 27089355), PostProcessCombineLUTs without grading LUTs: SDR output, white balance.
// Vanilla, with the black floor fix only.
#include "./colorcorrectall.hlsli"

RWTexture3D<float4> u0 : register(u0);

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
  float cb0_036y : packoffset(c036.y);  // WhiteTemp
  float cb0_036z : packoffset(c036.z);  // WhiteTint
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
  int cb0_039w : packoffset(c039.w);  // bIsTemperatureWhiteBalance
  float cb0_040x : packoffset(c040.x);  // MappingPolynomial.x
  float cb0_040y : packoffset(c040.y);  // MappingPolynomial.y
  float cb0_040z : packoffset(c040.z);  // MappingPolynomial.z
  float cb0_041y : packoffset(c041.y);  // InverseGamma.y
  int cb0_042x : packoffset(c042.x);  // OutputGamut
  float cb0_043x : packoffset(c043.x);  // OutputExtentInverse.x
  float cb0_043y : packoffset(c043.y);  // OutputExtentInverse.y
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);  // WorkingColorSpace.ToXYZ
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);  // WorkingColorSpace.FromXYZ
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);  // WorkingColorSpace.ToAP1
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);  // WorkingColorSpace.FromAP1
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);  // WorkingColorSpace.ToAP0
  int WorkingColorSpace_320 : packoffset(c020.x);  // WorkingColorSpace.bIsSRGB
};

[numthreads(8, 8, 8)]
void main(
  uint3 SV_DispatchThreadID : SV_DispatchThreadID,
  uint3 SV_GroupID : SV_GroupID,
  uint3 SV_GroupThreadID : SV_GroupThreadID,
  uint SV_GroupIndex : SV_GroupIndex
) {
  float _9 = float((uint)SV_DispatchThreadID.x);
  float _10 = float((uint)SV_DispatchThreadID.y);
  float _11 = _9 + 0.5f;
  float _12 = _10 + 0.5f;
  float _16 = cb0_043x * _11;
  float _17 = cb0_043y * _12;
  float _20 = 0.5f / cb0_036x;
  float _21 = _16 - _20;
  float _22 = _17 - _20;
  float _23 = cb0_036x * _21;
  float _24 = cb0_036x * _22;
  float _25 = cb0_036x + -1.0f;
  float _26 = _23 / _25;
  float _27 = _24 / _25;
  float _28 = float((uint)SV_DispatchThreadID.z);
  float _29 = _28 / _25;
  bool _32 = (cb0_042x == 1);
  float _49;
  float _50;
  float _51;
  float _52;
  float _53;
  float _54;
  float _55;
  float _56;
  float _57;
  float _120;
  float _827;
  float _860;
  float _874;
  float _938;
  float _1182;
  float _1183;
  float _1184;
  float _1200;
  float _1201;
  float _1202;
  float _1238;
  float _1239;
  float _1240;
  float _1264;
  float _1265;
  float _1266;
  float _1277;
  float _1288;
  float _1299;
  if (!_32) {
    bool _34 = (cb0_042x == 2);
    if (!_34) {
      bool _36 = (cb0_042x == 3);
      if (!_36) {
        bool _38 = (cb0_042x == 4);
        float _39 = select(_38, 1.0f, 1.705051064491272f);
        float _40 = select(_38, 0.0f, -0.6217921376228333f);
        float _41 = select(_38, 0.0f, -0.0832589864730835f);
        float _42 = select(_38, 0.0f, -0.13025647401809692f);
        float _43 = select(_38, 1.0f, 1.140804648399353f);
        float _44 = select(_38, 0.0f, -0.010548308491706848f);
        float _45 = select(_38, 0.0f, -0.024003351107239723f);
        float _46 = select(_38, 0.0f, -0.1289689838886261f);
        float _47 = select(_38, 1.0f, 1.1529725790023804f);
        _49 = _39;
        _50 = _40;
        _51 = _41;
        _52 = _42;
        _53 = _43;
        _54 = _44;
        _55 = _45;
        _56 = _46;
        _57 = _47;
      } else {
        _49 = 0.6954522132873535f;
        _50 = 0.14067870378494263f;
        _51 = 0.16386906802654266f;
        _52 = 0.044794563204050064f;
        _53 = 0.8596711158752441f;
        _54 = 0.0955343171954155f;
        _55 = -0.005525882821530104f;
        _56 = 0.004025210160762072f;
        _57 = 1.0015007257461548f;
      }
    } else {
      _49 = 1.0258246660232544f;
      _50 = -0.020053181797266006f;
      _51 = -0.005771636962890625f;
      _52 = -0.002234415616840124f;
      _53 = 1.0045864582061768f;
      _54 = -0.002352118492126465f;
      _55 = -0.005013350863009691f;
      _56 = -0.025290070101618767f;
      _57 = 1.0303035974502563f;
    }
  } else {
    _49 = 1.3792141675949097f;
    _50 = -0.30886411666870117f;
    _51 = -0.0703500509262085f;
    _52 = -0.06933490186929703f;
    _53 = 1.08229660987854f;
    _54 = -0.012961871922016144f;
    _55 = -0.0021590073592960835f;
    _56 = -0.0454593189060688f;
    _57 = 1.0476183891296387f;
  }
  float _58 = _26 + -0.4340175986289978f;
  float _59 = _27 + -0.4340175986289978f;
  float _60 = _29 + -0.4340175986289978f;
  float _61 = _58 * 14.0f;
  float _62 = _59 * 14.0f;
  float _63 = _60 * 14.0f;
  float _64 = exp2(_61);
  float _65 = exp2(_62);
  float _66 = exp2(_63);
  float _67 = _64 * 0.18000000715255737f;
  float _68 = _65 * 0.18000000715255737f;
  float _69 = _66 * 0.18000000715255737f;
  float _70 = _67 + -0.002667719265446067f;
  float _71 = _68 + -0.002667719265446067f;
  float _72 = _69 + -0.002667719265446067f;
  bool _99 = (cb0_039w != 0);
  float _102 = cb0_036y * 1.0005563497543335f;
  float _103 = 0.9994439482688904f / cb0_036y;
  bool _104 = !(_102 <= 7000.0f);
  if (!_104) {
    float _106 = _103 * 4607000064.0f;
    float _107 = 2967800.0f - _106;
    float _108 = _107 * _103;
    float _109 = _108 + 99.11000061035156f;
    float _110 = _109 * _103;
    float _111 = _110 + 0.24406300485134125f;
    _120 = _111;
  } else {
    float _113 = _103 * 2006400000.0f;
    float _114 = 1901800.0f - _113;
    float _115 = _114 * _103;
    float _116 = _115 + 247.47999572753906f;
    float _117 = _116 * _103;
    float _118 = _117 + 0.23703999817371368f;
    _120 = _118;
  }
  float _121 = _120 * _120;
  float _122 = _121 * 3.0f;
  float _123 = _120 * 2.869999885559082f;
  float _124 = _123 + -0.2750000059604645f;
  float _125 = _124 - _122;
  float _126 = cb0_036y * 1.2864121856637212e-07f;
  float _127 = _126 + 0.00015411825734190643f;
  float _128 = _127 * cb0_036y;
  float _129 = _128 + 0.8601177334785461f;
  float _130 = cb0_036y * 7.081451371959702e-07f;
  float _131 = _130 + 0.0008424202096648514f;
  float _132 = _131 * cb0_036y;
  float _133 = _132 + 1.0f;
  float _134 = _129 / _133;
  float _135 = cb0_036y * 4.204816761443908e-08f;
  float _136 = _135 + 4.228062607580796e-05f;
  float _137 = _136 * cb0_036y;
  float _138 = _137 + 0.31739872694015503f;
  float _139 = cb0_036y * 2.8974181986995973e-05f;
  float _140 = 1.0f - _139;
  float _141 = cb0_036y * cb0_036y;
  float _142 = _141 * 1.6145605741257896e-07f;
  float _143 = _140 + _142;
  float _144 = _138 / _143;
  float _145 = _134 * 3.0f;
  float _146 = _134 * 2.0f;
  float _147 = _144 * 8.0f;
  float _148 = _146 + 4.0f;
  float _149 = _148 - _147;
  float _150 = _145 / _149;
  float _151 = _144 * 2.0f;
  float _152 = _151 / _149;
  bool _153 = (cb0_036y < 4000.0f);
  float _154 = select(_153, _150, _120);
  float _155 = select(_153, _152, _125);
  float _156 = cb0_036y * 1916156.25f;
  float _157 = -1137581184.0f - _156;
  float _158 = _141 * 1.5317699909210205f;
  float _159 = _157 - _158;
  float _160 = cb0_036y + 1189.6199951171875f;
  float _161 = _160 * cb0_036y;
  float _162 = _161 + 1412139.875f;
  float _163 = _162 * _162;
  float _164 = _159 / _163;
  float _165 = cb0_036y * 705674.0f;
  float _166 = 1974715392.0f - _165;
  float _167 = _141 * 308.60699462890625f;
  float _168 = _166 - _167;
  float _169 = cb0_036y * 179.45599365234375f;
  float _170 = 6193636.0f - _169;
  float _171 = _170 + _141;
  float _172 = _171 * _171;
  float _173 = _168 / _172;
  float _174 = dot(float2(_164, _173), float2(_164, _173));
  float _175 = rsqrt(_174);
  float _176 = cb0_036z * 0.05000000074505806f;
  float _177 = _176 * _173;
  float _178 = _177 * _175;
  float _179 = _178 + _134;
  float _180 = _176 * _164;
  float _181 = _180 * _175;
  float _182 = _144 - _181;
  float _183 = _179 * 3.0f;
  float _184 = _179 * 2.0f;
  float _185 = _182 * 8.0f;
  float _186 = 4.0f - _185;
  float _187 = _186 + _184;
  float _188 = _183 / _187;
  float _189 = _182 * 2.0f;
  float _190 = _189 / _187;
  float _191 = _188 - _150;
  float _192 = _190 - _152;
  float _193 = _191 + _154;
  float _194 = _192 + _155;
  float _195 = select(_99, _193, 0.3127000033855438f);
  float _196 = select(_99, _194, 0.32899999618530273f);
  float _197 = select(_99, 0.3127000033855438f, _193);
  float _198 = select(_99, 0.32899999618530273f, _194);
  float _199 = max(_196, 1.000000013351432e-10f);
  float _200 = _195 / _199;
  float _201 = 1.0f - _195;
  float _202 = _201 - _196;
  float _203 = _202 / _199;
  float _204 = max(_198, 1.000000013351432e-10f);
  float _205 = _197 / _204;
  float _206 = 1.0f - _197;
  float _207 = _206 - _198;
  float _208 = _207 / _204;
  float _209 = _200 * 0.8950999975204468f;
  float _210 = _209 + 0.266400009393692f;
  float _211 = mad(-0.16140000522136688f, _203, _210);
  float _212 = _200 * 0.7501999735832214f;
  float _213 = 1.7135000228881836f - _212;
  float _214 = mad(0.03669999912381172f, _203, _213);
  float _215 = _200 * 0.03889999911189079f;
  float _216 = _215 + -0.06849999725818634f;
  float _217 = mad(1.0296000242233276f, _203, _216);
  float _218 = _205 * 0.8950999975204468f;
  float _219 = _218 + 0.266400009393692f;
  float _220 = mad(-0.16140000522136688f, _208, _219);
  float _221 = _205 * 0.7501999735832214f;
  float _222 = 1.7135000228881836f - _221;
  float _223 = mad(0.03669999912381172f, _208, _222);
  float _224 = _205 * 0.03889999911189079f;
  float _225 = _224 + -0.06849999725818634f;
  float _226 = mad(1.0296000242233276f, _208, _225);
  float _227 = _220 / _211;
  float _228 = _223 / _214;
  float _229 = _226 / _217;
  float _230 = mad(_228, -0.7501999735832214f, 0.0f);
  float _231 = mad(_228, 1.7135000228881836f, 0.0f);
  float _232 = mad(_228, 0.03669999912381172f, -0.0f);
  float _233 = mad(_229, 0.03889999911189079f, 0.0f);
  float _234 = mad(_229, -0.06849999725818634f, 0.0f);
  float _235 = mad(_229, 1.0296000242233276f, 0.0f);
  float _236 = _227 * 0.883457362651825f;
  float _237 = mad(-0.1470542997121811f, _230, _236);
  float _238 = mad(0.1599626988172531f, _233, _237);
  float _239 = _227 * 0.26293492317199707f;
  float _240 = mad(-0.1470542997121811f, _231, _239);
  float _241 = mad(0.1599626988172531f, _234, _240);
  float _242 = _227 * -0.15930065512657166f;
  float _243 = mad(-0.1470542997121811f, _232, _242);
  float _244 = mad(0.1599626988172531f, _235, _243);
  float _245 = _227 * 0.38695648312568665f;
  float _246 = mad(0.5183603167533875f, _230, _245);
  float _247 = mad(0.04929120093584061f, _233, _246);
  float _248 = _227 * 0.11516613513231277f;
  float _249 = mad(0.5183603167533875f, _231, _248);
  float _250 = mad(0.04929120093584061f, _234, _249);
  float _251 = _227 * -0.0697740763425827f;
  float _252 = mad(0.5183603167533875f, _232, _251);
  float _253 = mad(0.04929120093584061f, _235, _252);
  float _254 = _227 * -0.007634039502590895f;
  float _255 = mad(0.04004279896616936f, _230, _254);
  float _256 = mad(0.9684867262840271f, _233, _255);
  float _257 = _227 * -0.0022720457054674625f;
  float _258 = mad(0.04004279896616936f, _231, _257);
  float _259 = mad(0.9684867262840271f, _234, _258);
  float _260 = _227 * 0.0013765322510153055f;
  float _261 = mad(0.04004279896616936f, _232, _260);
  float _262 = mad(0.9684867262840271f, _235, _261);
  float _263 = _238 * (WorkingColorSpace_000[0].x);
  float _264 = mad(_241, (WorkingColorSpace_000[1].x), _263);
  float _265 = mad(_244, (WorkingColorSpace_000[2].x), _264);
  float _266 = _238 * (WorkingColorSpace_000[0].y);
  float _267 = mad(_241, (WorkingColorSpace_000[1].y), _266);
  float _268 = mad(_244, (WorkingColorSpace_000[2].y), _267);
  float _269 = _238 * (WorkingColorSpace_000[0].z);
  float _270 = mad(_241, (WorkingColorSpace_000[1].z), _269);
  float _271 = mad(_244, (WorkingColorSpace_000[2].z), _270);
  float _272 = _247 * (WorkingColorSpace_000[0].x);
  float _273 = mad(_250, (WorkingColorSpace_000[1].x), _272);
  float _274 = mad(_253, (WorkingColorSpace_000[2].x), _273);
  float _275 = _247 * (WorkingColorSpace_000[0].y);
  float _276 = mad(_250, (WorkingColorSpace_000[1].y), _275);
  float _277 = mad(_253, (WorkingColorSpace_000[2].y), _276);
  float _278 = _247 * (WorkingColorSpace_000[0].z);
  float _279 = mad(_250, (WorkingColorSpace_000[1].z), _278);
  float _280 = mad(_253, (WorkingColorSpace_000[2].z), _279);
  float _281 = _256 * (WorkingColorSpace_000[0].x);
  float _282 = mad(_259, (WorkingColorSpace_000[1].x), _281);
  float _283 = mad(_262, (WorkingColorSpace_000[2].x), _282);
  float _284 = _256 * (WorkingColorSpace_000[0].y);
  float _285 = mad(_259, (WorkingColorSpace_000[1].y), _284);
  float _286 = mad(_262, (WorkingColorSpace_000[2].y), _285);
  float _287 = _256 * (WorkingColorSpace_000[0].z);
  float _288 = mad(_259, (WorkingColorSpace_000[1].z), _287);
  float _289 = mad(_262, (WorkingColorSpace_000[2].z), _288);
  float _290 = _265 * (WorkingColorSpace_064[0].x);
  float _291 = mad((WorkingColorSpace_064[0].y), _274, _290);
  float _292 = mad((WorkingColorSpace_064[0].z), _283, _291);
  float _293 = _268 * (WorkingColorSpace_064[0].x);
  float _294 = mad((WorkingColorSpace_064[0].y), _277, _293);
  float _295 = mad((WorkingColorSpace_064[0].z), _286, _294);
  float _296 = _271 * (WorkingColorSpace_064[0].x);
  float _297 = mad((WorkingColorSpace_064[0].y), _280, _296);
  float _298 = mad((WorkingColorSpace_064[0].z), _289, _297);
  float _299 = _265 * (WorkingColorSpace_064[1].x);
  float _300 = mad((WorkingColorSpace_064[1].y), _274, _299);
  float _301 = mad((WorkingColorSpace_064[1].z), _283, _300);
  float _302 = _268 * (WorkingColorSpace_064[1].x);
  float _303 = mad((WorkingColorSpace_064[1].y), _277, _302);
  float _304 = mad((WorkingColorSpace_064[1].z), _286, _303);
  float _305 = _271 * (WorkingColorSpace_064[1].x);
  float _306 = mad((WorkingColorSpace_064[1].y), _280, _305);
  float _307 = mad((WorkingColorSpace_064[1].z), _289, _306);
  float _308 = _265 * (WorkingColorSpace_064[2].x);
  float _309 = mad((WorkingColorSpace_064[2].y), _274, _308);
  float _310 = mad((WorkingColorSpace_064[2].z), _283, _309);
  float _311 = _268 * (WorkingColorSpace_064[2].x);
  float _312 = mad((WorkingColorSpace_064[2].y), _277, _311);
  float _313 = mad((WorkingColorSpace_064[2].z), _286, _312);
  float _314 = _271 * (WorkingColorSpace_064[2].x);
  float _315 = mad((WorkingColorSpace_064[2].y), _280, _314);
  float _316 = mad((WorkingColorSpace_064[2].z), _289, _315);
  float _317 = _292 * _70;
  float _318 = mad(_295, _71, _317);
  float _319 = mad(_298, _72, _318);
  float _320 = _301 * _70;
  float _321 = mad(_304, _71, _320);
  float _322 = mad(_307, _72, _321);
  float _323 = _310 * _70;
  float _324 = mad(_313, _71, _323);
  float _325 = mad(_316, _72, _324);
  float _338 = (WorkingColorSpace_128[0].x) * _319;
  float _339 = mad((WorkingColorSpace_128[0].y), _322, _338);
  float _340 = mad((WorkingColorSpace_128[0].z), _325, _339);
  float _341 = (WorkingColorSpace_128[1].x) * _319;
  float _342 = mad((WorkingColorSpace_128[1].y), _322, _341);
  float _343 = mad((WorkingColorSpace_128[1].z), _325, _342);
  float _344 = (WorkingColorSpace_128[2].x) * _319;
  float _345 = mad((WorkingColorSpace_128[2].y), _322, _344);
  float _346 = mad((WorkingColorSpace_128[2].z), _325, _345);
  float _347 = dot(float3(_340, _343, _346), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _348 = _340 / _347;
  float _349 = _343 / _347;
  float _350 = _346 / _347;
  float _351 = _348 + -1.0f;
  float _352 = _349 + -1.0f;
  float _353 = _350 + -1.0f;
  float _354 = dot(float3(_351, _352, _353), float3(_351, _352, _353));
  float _355 = _354 * -4.0f;
  float _356 = exp2(_355);
  float _357 = 1.0f - _356;
  float _360 = _347 * _347;
  float _361 = _360 * -4.0f;
  float _362 = _361 * cb0_037w;
  float _363 = exp2(_362);
  float _364 = 1.0f - _363;
  float _365 = _364 * _357;
  float _366 = _340 * 1.3704125881195068f;
  float _367 = mad(-0.3292922377586365f, _343, _366);
  float _368 = mad(-0.06368321925401688f, _346, _367);
  float _369 = _340 * -0.08343357592821121f;
  float _370 = mad(1.0970927476882935f, _343, _369);
  float _371 = mad(-0.010861365124583244f, _346, _370);
  float _372 = _340 * -0.02579331398010254f;
  float _373 = mad(-0.09862580895423889f, _343, _372);
  float _374 = mad(1.2036951780319214f, _346, _373);
  float _375 = _368 - _340;
  float _376 = _371 - _343;
  float _377 = _374 - _346;
  float _378 = _375 * _365;
  float _379 = _376 * _365;
  float _380 = _377 * _365;
  float _381 = _378 + _340;
  float _382 = _379 + _343;
  float _383 = _380 + _346;
  float _384 = dot(float3(_381, _382, _383), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _395 = cb0_020x + cb0_025x;
  float _396 = cb0_020y + cb0_025y;
  float _397 = cb0_020z + cb0_025z;
  float _398 = cb0_020w + cb0_025w;
  float _409 = cb0_019x * cb0_024x;
  float _410 = cb0_019y * cb0_024y;
  float _411 = cb0_019z * cb0_024z;
  float _412 = cb0_019w * cb0_024w;
  float _423 = cb0_018x * cb0_023x;
  float _424 = cb0_018y * cb0_023y;
  float _425 = cb0_018z * cb0_023z;
  float _426 = cb0_018w * cb0_023w;
  float _437 = cb0_017x * cb0_022x;
  float _438 = cb0_017y * cb0_022y;
  float _439 = cb0_017z * cb0_022z;
  float _440 = cb0_017w * cb0_022w;
  float _451 = cb0_016x * cb0_021x;
  float _452 = cb0_016y * cb0_021y;
  float _453 = cb0_016z * cb0_021z;
  float _454 = cb0_016w * cb0_021w;
  float _455 = _451 * _454;
  float _456 = _452 * _454;
  float _457 = _453 * _454;
  float _458 = _381 - _384;
  float _459 = _382 - _384;
  float _460 = _383 - _384;
  float _461 = _455 * _458;
  float _462 = _456 * _459;
  float _463 = _457 * _460;
  float _464 = _461 + _384;
  float _465 = _462 + _384;
  float _466 = _463 + _384;
  float _467 = max(0.0f, _464);
  float _468 = max(0.0f, _465);
  float _469 = max(0.0f, _466);
  float _470 = _437 * _440;
  float _471 = _438 * _440;
  float _472 = _439 * _440;
  float _473 = _467 * 5.55555534362793f;
  float _474 = _468 * 5.55555534362793f;
  float _475 = _469 * 5.55555534362793f;
  float _476 = log2(_473);
  float _477 = log2(_474);
  float _478 = log2(_475);
  float _479 = _470 * _476;
  float _480 = _471 * _477;
  float _481 = _472 * _478;
  float _482 = exp2(_479);
  float _483 = exp2(_480);
  float _484 = exp2(_481);
  float _485 = _482 * 0.18000000715255737f;
  float _486 = _483 * 0.18000000715255737f;
  float _487 = _484 * 0.18000000715255737f;
  float _488 = _423 * _426;
  float _489 = _424 * _426;
  float _490 = _425 * _426;
  float _491 = 1.0f / _488;
  float _492 = 1.0f / _489;
  float _493 = 1.0f / _490;
  float _494 = log2(_485);
  float _495 = log2(_486);
  float _496 = log2(_487);
  float _497 = _494 * _491;
  float _498 = _495 * _492;
  float _499 = _496 * _493;
  float _500 = exp2(_497);
  float _501 = exp2(_498);
  float _502 = exp2(_499);
  float _503 = _409 * _412;
  float _504 = _410 * _412;
  float _505 = _411 * _412;
  float _506 = _503 * _500;
  float _507 = _504 * _501;
  float _508 = _505 * _502;
  float _509 = _395 + _398;
  float _510 = _396 + _398;
  float _511 = _397 + _398;
  float _512 = _509 + _506;
  float _513 = _510 + _507;
  float _514 = _511 + _508;
  float _516 = _384 / cb0_036w;
  float _517 = saturate(_516);
  float _518 = _517 * 2.0f;
  float _519 = 3.0f - _518;
  float _520 = _517 * _517;
  float _521 = _520 * _519;
  float _522 = 1.0f - _521;
  float _528 = cb0_020x + cb0_035x;
  float _529 = cb0_020y + cb0_035y;
  float _530 = cb0_020z + cb0_035z;
  float _531 = cb0_020w + cb0_035w;
  float _537 = cb0_019x * cb0_034x;
  float _538 = cb0_019y * cb0_034y;
  float _539 = cb0_019z * cb0_034z;
  float _540 = cb0_019w * cb0_034w;
  float _546 = cb0_018x * cb0_033x;
  float _547 = cb0_018y * cb0_033y;
  float _548 = cb0_018z * cb0_033z;
  float _549 = cb0_018w * cb0_033w;
  float _555 = cb0_017x * cb0_032x;
  float _556 = cb0_017y * cb0_032y;
  float _557 = cb0_017z * cb0_032z;
  float _558 = cb0_017w * cb0_032w;
  float _564 = cb0_016x * cb0_031x;
  float _565 = cb0_016y * cb0_031y;
  float _566 = cb0_016z * cb0_031z;
  float _567 = cb0_016w * cb0_031w;
  float _568 = _564 * _567;
  float _569 = _565 * _567;
  float _570 = _566 * _567;
  float _571 = _568 * _458;
  float _572 = _569 * _459;
  float _573 = _570 * _460;
  float _574 = _571 + _384;
  float _575 = _572 + _384;
  float _576 = _573 + _384;
  float _577 = max(0.0f, _574);
  float _578 = max(0.0f, _575);
  float _579 = max(0.0f, _576);
  float _580 = _555 * _558;
  float _581 = _556 * _558;
  float _582 = _557 * _558;
  float _583 = _577 * 5.55555534362793f;
  float _584 = _578 * 5.55555534362793f;
  float _585 = _579 * 5.55555534362793f;
  float _586 = log2(_583);
  float _587 = log2(_584);
  float _588 = log2(_585);
  float _589 = _580 * _586;
  float _590 = _581 * _587;
  float _591 = _582 * _588;
  float _592 = exp2(_589);
  float _593 = exp2(_590);
  float _594 = exp2(_591);
  float _595 = _592 * 0.18000000715255737f;
  float _596 = _593 * 0.18000000715255737f;
  float _597 = _594 * 0.18000000715255737f;
  float _598 = _546 * _549;
  float _599 = _547 * _549;
  float _600 = _548 * _549;
  float _601 = 1.0f / _598;
  float _602 = 1.0f / _599;
  float _603 = 1.0f / _600;
  float _604 = log2(_595);
  float _605 = log2(_596);
  float _606 = log2(_597);
  float _607 = _604 * _601;
  float _608 = _605 * _602;
  float _609 = _606 * _603;
  float _610 = exp2(_607);
  float _611 = exp2(_608);
  float _612 = exp2(_609);
  float _613 = _537 * _540;
  float _614 = _538 * _540;
  float _615 = _539 * _540;
  float _616 = _613 * _610;
  float _617 = _614 * _611;
  float _618 = _615 * _612;
  float _619 = _528 + _531;
  float _620 = _529 + _531;
  float _621 = _530 + _531;
  float _622 = _619 + _616;
  float _623 = _620 + _617;
  float _624 = _621 + _618;
  float _627 = cb0_037y - cb0_037x;
  float _628 = _384 - cb0_037x;
  float _629 = _628 / _627;
  float _630 = saturate(_629);
  float _631 = _630 * 2.0f;
  float _632 = 3.0f - _631;
  float _633 = _630 * _630;
  float _634 = _633 * _632;
  float _640 = cb0_020x + cb0_030x;
  float _641 = cb0_020y + cb0_030y;
  float _642 = cb0_020z + cb0_030z;
  float _643 = cb0_020w + cb0_030w;
  float _649 = cb0_019x * cb0_029x;
  float _650 = cb0_019y * cb0_029y;
  float _651 = cb0_019z * cb0_029z;
  float _652 = cb0_019w * cb0_029w;
  float _658 = cb0_018x * cb0_028x;
  float _659 = cb0_018y * cb0_028y;
  float _660 = cb0_018z * cb0_028z;
  float _661 = cb0_018w * cb0_028w;
  float _667 = cb0_017x * cb0_027x;
  float _668 = cb0_017y * cb0_027y;
  float _669 = cb0_017z * cb0_027z;
  float _670 = cb0_017w * cb0_027w;
  float _676 = cb0_016x * cb0_026x;
  float _677 = cb0_016y * cb0_026y;
  float _678 = cb0_016z * cb0_026z;
  float _679 = cb0_016w * cb0_026w;
  float _680 = _676 * _679;
  float _681 = _677 * _679;
  float _682 = _678 * _679;
  float _683 = _680 * _458;
  float _684 = _681 * _459;
  float _685 = _682 * _460;
  float _686 = _683 + _384;
  float _687 = _684 + _384;
  float _688 = _685 + _384;
  float _689 = max(0.0f, _686);
  float _690 = max(0.0f, _687);
  float _691 = max(0.0f, _688);
  float _692 = _667 * _670;
  float _693 = _668 * _670;
  float _694 = _669 * _670;
  float _695 = _689 * 5.55555534362793f;
  float _696 = _690 * 5.55555534362793f;
  float _697 = _691 * 5.55555534362793f;
  float _698 = log2(_695);
  float _699 = log2(_696);
  float _700 = log2(_697);
  float _701 = _692 * _698;
  float _702 = _693 * _699;
  float _703 = _694 * _700;
  float _704 = exp2(_701);
  float _705 = exp2(_702);
  float _706 = exp2(_703);
  float _707 = _704 * 0.18000000715255737f;
  float _708 = _705 * 0.18000000715255737f;
  float _709 = _706 * 0.18000000715255737f;
  float _710 = _658 * _661;
  float _711 = _659 * _661;
  float _712 = _660 * _661;
  float _713 = 1.0f / _710;
  float _714 = 1.0f / _711;
  float _715 = 1.0f / _712;
  float _716 = log2(_707);
  float _717 = log2(_708);
  float _718 = log2(_709);
  float _719 = _716 * _713;
  float _720 = _717 * _714;
  float _721 = _718 * _715;
  float _722 = exp2(_719);
  float _723 = exp2(_720);
  float _724 = exp2(_721);
  float _725 = _649 * _652;
  float _726 = _650 * _652;
  float _727 = _651 * _652;
  float _728 = _725 * _722;
  float _729 = _726 * _723;
  float _730 = _727 * _724;
  float _731 = _640 + _643;
  float _732 = _641 + _643;
  float _733 = _642 + _643;
  float _734 = _731 + _728;
  float _735 = _732 + _729;
  float _736 = _733 + _730;
  float _737 = _521 - _634;
  float _738 = _522 * _512;
  float _739 = _522 * _513;
  float _740 = _522 * _514;
  float _741 = _734 * _737;
  float _742 = _735 * _737;
  float _743 = _736 * _737;
  float _744 = _634 * _622;
  float _745 = _634 * _623;
  float _746 = _634 * _624;
  float _747 = _744 + _738;
  float _748 = _747 + _741;
  float _749 = _745 + _739;
  float _750 = _749 + _742;
  float _751 = _746 + _740;
  float _752 = _751 + _743;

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
    float3 fixed_color = unrealengine::lutbuilder::ColorCorrectAllFixed(float3(_381, _382, _383), custom_config.color_correction);
    _748 = fixed_color.x;
    _750 = fixed_color.y;
    _752 = fixed_color.z;
  }

  float _754 = _748 * 0.9386394023895264f;
  float _755 = mad(-4.540197551250458e-09f, _750, _754);
  float _756 = mad(0.061360642313957214f, _752, _755);
  float _757 = _748 * 6.775371730327606e-08f;
  float _758 = mad(0.8307942152023315f, _750, _757);
  float _759 = mad(0.169205904006958f, _752, _758);
  float _760 = _748 * -9.313225746154785e-10f;
  float _761 = mad(-2.3283064365386963e-10f, _750, _760);
  float _762 = _756 - _748;
  float _763 = _759 - _750;
  float _764 = _762 * cb0_037z;
  float _765 = _763 * cb0_037z;
  float _766 = _761 * cb0_037z;
  float _767 = _764 + _748;
  float _768 = _765 + _750;
  float _769 = _766 + _752;
  float _770 = _767 * 0.6954522132873535f;
  float _771 = mad(0.14067868888378143f, _768, _770);
  float _772 = mad(0.16386905312538147f, _769, _771);
  float _773 = _767 * 0.044794581830501556f;
  float _774 = mad(0.8596711158752441f, _768, _773);
  float _775 = mad(0.0955343246459961f, _769, _774);
  float _776 = _767 * -0.005525882821530104f;
  float _777 = mad(0.004025210160762072f, _768, _776);
  float _778 = mad(1.0015007257461548f, _769, _777);
  float _779 = min(_772, _775);
  float _780 = min(_779, _778);
  float _781 = max(_772, _775);
  float _782 = max(_781, _778);
  float _783 = max(_782, 1.000000013351432e-10f);
  float _784 = max(_780, 1.000000013351432e-10f);
  float _785 = _783 - _784;
  float _786 = max(_782, 0.009999999776482582f);
  float _787 = _785 / _786;
  float _788 = _778 - _775;
  float _789 = _788 * _778;
  float _790 = _775 - _772;
  float _791 = _790 * _775;
  float _792 = _789 + _791;
  float _793 = _772 - _778;
  float _794 = _793 * _772;
  float _795 = _792 + _794;
  float _796 = sqrt(_795);
  float _797 = _796 * 1.75f;
  float _798 = _775 + _772;
  float _799 = _798 + _778;
  float _800 = _799 + _797;
  float _801 = _800 * 0.3333333432674408f;
  float _802 = _787 + -0.4000000059604645f;
  float _803 = _802 * 5.0f;
  float _804 = _802 * 2.5f;
  float _805 = abs(_804);
  float _806 = 1.0f - _805;
  float _807 = max(_806, 0.0f);
  bool _808 = (_803 > 0.0f);
  bool _809 = (_803 < 0.0f);
  int _810 = (int)(uint)(_808);
  int _811 = (int)(uint)(_809);
  int _812 = _810 - _811;
  float _813 = float((int)(_812));
  float _814 = _807 * _807;
  float _815 = 1.0f - _814;
  float _816 = _813 * _815;
  float _817 = _816 + 1.0f;
  float _818 = _817 * 0.02500000037252903f;
  bool _819 = !(_801 <= 0.0533333346247673f);
  if (_819) {
    bool _821 = !(_801 >= 0.1599999964237213f);
    if (_821) {
      float _823 = 0.23999999463558197f / _800;
      float _824 = _823 + -0.5f;
      float _825 = _824 * _818;
      _827 = _825;
    } else {
      _827 = 0.0f;
    }
  } else {
    _827 = _818;
  }
  float _828 = _827 + 1.0f;
  float _829 = _828 * _772;
  float _830 = _828 * _775;
  float _831 = _828 * _778;
  bool _832 = (_829 == _830);
  bool _833 = (_830 == _831);
  bool _834 = _832 && _833;
  if (!_834) {
    float _836 = _829 * 2.0f;
    float _837 = _836 - _830;
    float _838 = _837 - _831;
    float _839 = _775 - _778;
    float _840 = _839 * 1.7320507764816284f;
    float _841 = _840 * _828;
    float _842 = _841 / _838;
    float _843 = atan(_842);
    float _844 = _843 + 3.1415927410125732f;
    float _845 = _843 + -3.1415927410125732f;
    bool _846 = (_838 < 0.0f);
    bool _847 = (_838 == 0.0f);
    bool _848 = (_841 >= 0.0f);
    bool _849 = (_841 < 0.0f);
    bool _850 = _848 && _846;
    float _851 = select(_850, _844, _843);
    bool _852 = _849 && _846;
    float _853 = select(_852, _845, _851);
    bool _854 = _849 && _847;
    bool _855 = _848 && _847;
    float _856 = _853 * 57.2957763671875f;
    float _857 = select(_854, -90.0f, _856);
    float _858 = select(_855, 90.0f, _857);
    _860 = _858;
  } else {
    _860 = 0.0f;
  }
  bool _861 = (_860 < 0.0f);
  float _862 = _860 + 360.0f;
  float _863 = select(_861, _862, _860);
  float _864 = max(_863, 0.0f);
  float _865 = min(_864, 360.0f);
  bool _866 = (_865 < -180.0f);
  if (_866) {
    float _868 = _865 + 360.0f;
    _874 = _868;
  } else {
    bool _870 = (_865 > 180.0f);
    if (_870) {
      float _872 = _865 + -360.0f;
      _874 = _872;
    } else {
      _874 = _865;
    }
  }
  float _875 = _874 * 0.014814814552664757f;
  float _876 = abs(_875);
  float _877 = 1.0f - _876;
  float _878 = saturate(_877);
  float _879 = _878 * 2.0f;
  float _880 = 3.0f - _879;
  float _881 = _878 * _878;
  float _882 = _881 * _880;
  float _883 = 0.029999999329447746f - _829;
  float _884 = _787 * 0.18000000715255737f;
  float _885 = _884 * _883;
  float _886 = _882 * _882;
  float _887 = _886 * _885;
  float _888 = _887 + _829;
  float _889 = _888 * 1.4514392614364624f;
  float _890 = mad(-0.2365107536315918f, _830, _889);
  float _891 = mad(-0.21492856740951538f, _831, _890);
  float _892 = _888 * -0.07655377686023712f;
  float _893 = mad(1.17622971534729f, _830, _892);
  float _894 = mad(-0.09967592358589172f, _831, _893);
  float _895 = _888 * 0.008316148072481155f;
  float _896 = mad(-0.006032449658960104f, _830, _895);
  float _897 = mad(0.9977163076400757f, _831, _896);
  float _898 = max(0.0f, _891);
  float _899 = max(0.0f, _894);
  float _900 = max(0.0f, _897);
  float _901 = dot(float3(_898, _899, _900), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _902 = _898 - _901;
  float _903 = _899 - _901;
  float _904 = _900 - _901;
  float _905 = _902 * 0.9599999785423279f;
  float _906 = _903 * 0.9599999785423279f;
  float _907 = _904 * 0.9599999785423279f;
  float _908 = _905 + _901;
  float _909 = _906 + _901;
  float _910 = _907 + _901;
  float _913 = cb0_039x + 1.0f;
  float _916 = _913 - cb0_038z;
  float _918 = cb0_039y + 1.0f;
  float _920 = _918 - cb0_038w;
  bool _921 = (cb0_038z > 0.800000011920929f);
  if (_921) {
    float _924 = 0.8199999928474426f - cb0_038z;
    float _925 = _924 / cb0_038y;
    float _926 = _925 + -0.7447274923324585f;
    _938 = _926;
  } else {
    float _928 = cb0_039x + 0.18000000715255737f;
    float _929 = _928 / _916;
    float _930 = 2.0f - _929;
    float _931 = _929 / _930;
    float _932 = log2(_931);
    float _933 = _932 * 0.3465735912322998f;
    float _934 = _916 / cb0_038y;
    float _935 = _933 * _934;
    float _936 = -0.7447274923324585f - _935;
    _938 = _936;
  }
  float _939 = 1.0f - cb0_038z;
  float _940 = _939 / cb0_038y;
  float _941 = _940 - _938;
  float _942 = cb0_038w / cb0_038y;
  float _943 = _942 - _941;
  float _944 = log2(_908);
  float _945 = log2(_909);
  float _946 = log2(_910);
  float _947 = _944 * 0.3010300099849701f;
  float _948 = _945 * 0.3010300099849701f;
  float _949 = _946 * 0.3010300099849701f;
  float _950 = _947 + _941;
  float _951 = _948 + _941;
  float _952 = _949 + _941;
  float _953 = cb0_038y * _950;
  float _954 = cb0_038y * _951;
  float _955 = cb0_038y * _952;
  float _956 = _916 * 2.0f;
  float _957 = cb0_038y * -2.0f;
  float _958 = _957 / _916;
  float _959 = _947 - _938;
  float _960 = _948 - _938;
  float _961 = _949 - _938;
  float _962 = _959 * 1.4426950216293335f;
  float _963 = _962 * _958;
  float _964 = _960 * 1.4426950216293335f;
  float _965 = _964 * _958;
  float _966 = _961 * 1.4426950216293335f;
  float _967 = _966 * _958;
  float _968 = exp2(_963);
  float _969 = exp2(_965);
  float _970 = exp2(_967);
  float _971 = _968 + 1.0f;
  float _972 = _969 + 1.0f;
  float _973 = _970 + 1.0f;
  float _974 = _956 / _971;
  float _975 = _956 / _972;
  float _976 = _956 / _973;
  float _977 = _974 - cb0_039x;
  float _978 = _975 - cb0_039x;
  float _979 = _976 - cb0_039x;
  float _980 = _920 * 2.0f;
  float _981 = cb0_038y * 2.0f;
  float _982 = _981 / _920;
  float _983 = _947 - _943;
  float _984 = _948 - _943;
  float _985 = _949 - _943;
  float _986 = _983 * 1.4426950216293335f;
  float _987 = _986 * _982;
  float _988 = _984 * 1.4426950216293335f;
  float _989 = _988 * _982;
  float _990 = _985 * 1.4426950216293335f;
  float _991 = _990 * _982;
  float _992 = exp2(_987);
  float _993 = exp2(_989);
  float _994 = exp2(_991);
  float _995 = _992 + 1.0f;
  float _996 = _993 + 1.0f;
  float _997 = _994 + 1.0f;
  float _998 = _980 / _995;
  float _999 = _980 / _996;
  float _1000 = _980 / _997;
  float _1001 = _918 - _998;
  float _1002 = _918 - _999;
  float _1003 = _918 - _1000;
  bool _1004 = (_947 < _938);
  bool _1005 = (_948 < _938);
  bool _1006 = (_949 < _938);
  float _1007 = select(_1004, _977, _953);
  float _1008 = select(_1005, _978, _954);
  float _1009 = select(_1006, _979, _955);
  bool _1010 = (_947 > _943);
  bool _1011 = (_948 > _943);
  bool _1012 = (_949 > _943);
  float _1013 = select(_1010, _1001, _953);
  float _1014 = select(_1011, _1002, _954);
  float _1015 = select(_1012, _1003, _955);
  float _1016 = _943 - _938;
  float _1017 = _959 / _1016;
  float _1018 = _960 / _1016;
  float _1019 = _961 / _1016;
  float _1020 = saturate(_1017);
  float _1021 = saturate(_1018);
  float _1022 = saturate(_1019);
  bool _1023 = (_943 < _938);
  float _1024 = 1.0f - _1020;
  float _1025 = 1.0f - _1021;
  float _1026 = 1.0f - _1022;
  float _1027 = select(_1023, _1024, _1020);
  float _1028 = select(_1023, _1025, _1021);
  float _1029 = select(_1023, _1026, _1022);
  float _1030 = _1027 * 2.0f;
  float _1031 = _1028 * 2.0f;
  float _1032 = _1029 * 2.0f;
  float _1033 = 3.0f - _1030;
  float _1034 = 3.0f - _1031;
  float _1035 = 3.0f - _1032;
  float _1036 = _1013 - _1007;
  float _1037 = _1014 - _1008;
  float _1038 = _1015 - _1009;
  float _1039 = _1027 * _1027;
  float _1040 = _1039 * _1036;
  float _1041 = _1040 * _1033;
  float _1042 = _1028 * _1028;
  float _1043 = _1042 * _1037;
  float _1044 = _1043 * _1034;
  float _1045 = _1029 * _1029;
  float _1046 = _1045 * _1038;
  float _1047 = _1046 * _1035;
  float _1048 = _1041 + _1007;
  float _1049 = _1044 + _1008;
  float _1050 = _1047 + _1009;
  float _1051 = dot(float3(_1048, _1049, _1050), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _1052 = _1048 - _1051;
  float _1053 = _1049 - _1051;
  float _1054 = _1050 - _1051;
  float _1055 = _1052 * 0.9300000071525574f;
  float _1056 = _1053 * 0.9300000071525574f;
  float _1057 = _1054 * 0.9300000071525574f;
  float _1058 = _1055 + _1051;
  float _1059 = _1056 + _1051;
  float _1060 = _1057 + _1051;
  float _1061 = max(0.0f, _1058);
  float _1062 = max(0.0f, _1059);
  float _1063 = max(0.0f, _1060);
  float _1065 = _1061 - _767;
  float _1066 = _1062 - _768;
  float _1067 = _1063 - _769;
  float _1068 = cb0_038x * _1065;
  float _1069 = cb0_038x * _1066;
  float _1070 = cb0_038x * _1067;
  float _1071 = _1068 + _767;
  float _1072 = _1069 + _768;
  float _1073 = _1070 + _769;
  float _1074 = _1071 * 1.065374732017517f;
  float _1075 = mad(1.451815478503704e-06f, _1072, _1074);
  float _1076 = mad(-0.06537103652954102f, _1073, _1075);
  float _1077 = _1071 * -2.57161445915699e-07f;
  float _1078 = mad(1.2036634683609009f, _1072, _1077);
  float _1079 = mad(-0.20366770029067993f, _1073, _1078);
  float _1080 = _1071 * 1.862645149230957e-08f;
  float _1081 = mad(2.0954757928848267e-08f, _1072, _1080);
  float _1082 = mad(0.9999996423721313f, _1073, _1081);
  float _1083 = _1076 - _1071;
  float _1084 = _1079 - _1072;
  float _1085 = _1082 - _1073;
  float _1086 = _1083 * cb0_037z;
  float _1087 = _1084 * cb0_037z;
  float _1088 = _1085 * cb0_037z;
  float _1089 = _1086 + _1071;
  float _1090 = _1087 + _1072;
  float _1091 = _1088 + _1073;
  float _1104 = (WorkingColorSpace_192[0].x) * _1089;
  float _1105 = mad((WorkingColorSpace_192[0].y), _1090, _1104);
  float _1106 = mad((WorkingColorSpace_192[0].z), _1091, _1105);
  float _1107 = (WorkingColorSpace_192[1].x) * _1089;
  float _1108 = mad((WorkingColorSpace_192[1].y), _1090, _1107);
  float _1109 = mad((WorkingColorSpace_192[1].z), _1091, _1108);
  float _1110 = (WorkingColorSpace_192[2].x) * _1089;
  float _1111 = mad((WorkingColorSpace_192[2].y), _1090, _1110);
  float _1112 = mad((WorkingColorSpace_192[2].z), _1091, _1111);
  float _1113 = max(0.0f, _1106);
  float _1114 = max(0.0f, _1109);
  float _1115 = max(0.0f, _1112);
  float _1118 = cb0_040x * _1113;
  float _1119 = cb0_040x * _1114;
  float _1120 = cb0_040x * _1115;
  float _1123 = cb0_040y + _1118;
  float _1124 = _1123 * _1113;
  float _1125 = _1124 + cb0_040z;
  float _1126 = cb0_040y + _1119;
  float _1127 = _1126 * _1114;
  float _1128 = _1127 + cb0_040z;
  float _1129 = cb0_040y + _1120;
  float _1130 = _1129 * _1115;
  float _1131 = _1130 + cb0_040z;
  float _1141 = cb0_015x * _1125;
  float _1142 = cb0_015y * _1128;
  float _1143 = cb0_015z * _1131;
  float _1144 = cb0_014x - _1141;
  float _1145 = cb0_014y - _1142;
  float _1146 = cb0_014z - _1143;
  float _1147 = _1144 * cb0_014w;
  float _1148 = _1145 * cb0_014w;
  float _1149 = _1146 * cb0_014w;
  float _1150 = _1147 + _1141;
  float _1151 = _1148 + _1142;
  float _1152 = _1149 + _1143;
  float _1155 = max(0.0f, _1150);
  float _1156 = max(0.0f, _1151);
  float _1157 = max(0.0f, _1152);
  float _1158 = log2(_1155);
  float _1159 = log2(_1156);
  float _1160 = log2(_1157);
  float _1161 = _1158 * cb0_041y;
  float _1162 = _1159 * cb0_041y;
  float _1163 = _1160 * cb0_041y;
  float _1164 = exp2(_1161);
  float _1165 = exp2(_1162);
  float _1166 = exp2(_1163);
  bool _1173 = !(cb0_013z == 0.0f);
  if (_1173) {
    float _1175 = _1164 - cb0_013z;
    float _1176 = _1165 - cb0_013z;
    float _1177 = _1166 - cb0_013z;
    float _1178 = max(0.0f, _1175);
    float _1179 = max(0.0f, _1176);
    float _1180 = max(0.0f, _1177);
    _1182 = _1178;
    _1183 = _1179;
    _1184 = _1180;
  } else {
    _1182 = _1164;
    _1183 = _1165;
    _1184 = _1166;
  }
  bool _1185 = !(cb0_013y == 1.0f);
  if (_1185) {
    float _1187 = _1182 + -0.18000000715255737f;
    float _1188 = _1183 + -0.18000000715255737f;
    float _1189 = _1184 + -0.18000000715255737f;
    float _1190 = _1187 * cb0_013y;
    float _1191 = _1188 * cb0_013y;
    float _1192 = _1189 * cb0_013y;
    float _1193 = _1190 + 0.18000000715255737f;
    float _1194 = _1191 + 0.18000000715255737f;
    float _1195 = _1192 + 0.18000000715255737f;
    float _1196 = max(0.0f, _1193);
    float _1197 = max(0.0f, _1194);
    float _1198 = max(0.0f, _1195);
    _1200 = _1196;
    _1201 = _1197;
    _1202 = _1198;
  } else {
    _1200 = _1182;
    _1201 = _1183;
    _1202 = _1184;
  }
  float _1203 = dot(float3(_1200, _1201, _1202), float3(0.2125999927520752f, 0.7152000069618225f, 0.0722000002861023f));
  float _1204 = _1200 - _1203;
  float _1205 = _1201 - _1203;
  float _1206 = _1202 - _1203;
  float _1207 = _1204 * cb0_013x;
  float _1208 = _1205 * cb0_013x;
  float _1209 = _1206 * cb0_013x;
  float _1210 = _1207 + _1203;
  float _1211 = _1208 + _1203;
  float _1212 = _1209 + _1203;
  bool _1213 = !(cb0_012w == 0.0f);
  if (_1213) {
    float _1215 = max(_1211, _1212);
    float _1216 = max(_1210, _1215);
    float _1217 = min(_1211, _1212);
    float _1218 = min(_1210, _1217);
    float _1219 = _1216 - _1218;
    float _1220 = saturate(_1219);
    bool _1221 = (cb0_012w > 0.0f);
    bool _1222 = (cb0_012w < 0.0f);
    int _1223 = (int)(uint)(_1221);
    int _1224 = (int)(uint)(_1222);
    int _1225 = _1223 - _1224;
    float _1226 = float((int)(_1225));
    float _1227 = _1220 * _1226;
    float _1228 = 1.0f - _1227;
    float _1229 = _1228 * cb0_012w;
    float _1230 = _1229 + 1.0f;
    float _1231 = _1230 * _1207;
    float _1232 = _1230 * _1208;
    float _1233 = _1230 * _1209;
    float _1234 = _1231 + _1203;
    float _1235 = _1232 + _1203;
    float _1236 = _1233 + _1203;
    _1238 = _1234;
    _1239 = _1235;
    _1240 = _1236;
  } else {
    _1238 = _1210;
    _1239 = _1211;
    _1240 = _1212;
  }
  bool _1243 = (WorkingColorSpace_320 == 0);
  if (_1243) {
    float _1245 = (WorkingColorSpace_128[0].x) * _1238;
    float _1246 = mad((WorkingColorSpace_128[0].y), _1239, _1245);
    float _1247 = mad((WorkingColorSpace_128[0].z), _1240, _1246);
    float _1248 = (WorkingColorSpace_128[1].x) * _1238;
    float _1249 = mad((WorkingColorSpace_128[1].y), _1239, _1248);
    float _1250 = mad((WorkingColorSpace_128[1].z), _1240, _1249);
    float _1251 = (WorkingColorSpace_128[2].x) * _1238;
    float _1252 = mad((WorkingColorSpace_128[2].y), _1239, _1251);
    float _1253 = mad((WorkingColorSpace_128[2].z), _1240, _1252);
    float _1254 = _1247 * _49;
    float _1255 = mad(_50, _1250, _1254);
    float _1256 = mad(_51, _1253, _1255);
    float _1257 = _1247 * _52;
    float _1258 = mad(_53, _1250, _1257);
    float _1259 = mad(_54, _1253, _1258);
    float _1260 = _1247 * _55;
    float _1261 = mad(_56, _1250, _1260);
    float _1262 = mad(_57, _1253, _1261);
    _1264 = _1256;
    _1265 = _1259;
    _1266 = _1262;
  } else {
    _1264 = _1238;
    _1265 = _1239;
    _1266 = _1240;
  }
  bool _1267 = (_1264 < 0.0031306699384003878f);
  if (_1267) {
    float _1269 = _1264 * 12.920000076293945f;
    _1277 = _1269;
  } else {
    float _1271 = log2(_1264);
    float _1272 = _1271 * 0.4166666567325592f;
    float _1273 = exp2(_1272);
    float _1274 = _1273 * 1.0549999475479126f;
    float _1275 = _1274 + -0.054999999701976776f;
    _1277 = _1275;
  }
  bool _1278 = (_1265 < 0.0031306699384003878f);
  if (_1278) {
    float _1280 = _1265 * 12.920000076293945f;
    _1288 = _1280;
  } else {
    float _1282 = log2(_1265);
    float _1283 = _1282 * 0.4166666567325592f;
    float _1284 = exp2(_1283);
    float _1285 = _1284 * 1.0549999475479126f;
    float _1286 = _1285 + -0.054999999701976776f;
    _1288 = _1286;
  }
  bool _1289 = (_1266 < 0.0031306699384003878f);
  if (_1289) {
    float _1291 = _1266 * 12.920000076293945f;
    _1299 = _1291;
  } else {
    float _1293 = log2(_1266);
    float _1294 = _1293 * 0.4166666567325592f;
    float _1295 = exp2(_1294);
    float _1296 = _1295 * 1.0549999475479126f;
    float _1297 = _1296 + -0.054999999701976776f;
    _1299 = _1297;
  }
  float _1300 = _1277 * 0.9523810148239136f;
  float _1301 = _1288 * 0.9523810148239136f;
  float _1302 = _1299 * 0.9523810148239136f;
  u0[int3((uint)(SV_DispatchThreadID.x), (uint)(SV_DispatchThreadID.y), (uint)(SV_DispatchThreadID.z))] = float4(_1300, _1301, _1302, 0.0f);
}

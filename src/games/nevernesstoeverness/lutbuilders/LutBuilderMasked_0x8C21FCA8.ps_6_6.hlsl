#include "./lutbuilder.hlsli"

cbuffer cb0 : register(b0) {
  float cb0_008x : packoffset(c008.x);
  float cb0_008y : packoffset(c008.y);
  float cb0_008z : packoffset(c008.z);
  float cb0_008w : packoffset(c008.w);
  float cb0_009x : packoffset(c009.x);
  float cb0_010x : packoffset(c010.x);
  float cb0_010y : packoffset(c010.y);
  float cb0_010z : packoffset(c010.z);
  float cb0_010w : packoffset(c010.w);
  float cb0_011x : packoffset(c011.x);
  float cb0_011y : packoffset(c011.y);
  float cb0_011z : packoffset(c011.z);
  float cb0_011w : packoffset(c011.w);
  float cb0_012x : packoffset(c012.x);
  float cb0_012y : packoffset(c012.y);
  float cb0_012z : packoffset(c012.z);
  float cb0_012w : packoffset(c012.w);
  float cb0_015x : packoffset(c015.x);
  float cb0_015y : packoffset(c015.y);
  float cb0_015z : packoffset(c015.z);
  float cb0_015w : packoffset(c015.w);
  float cb0_016x : packoffset(c016.x);
  float cb0_016y : packoffset(c016.y);
  float cb0_016z : packoffset(c016.z);
  float cb0_017x : packoffset(c017.x);
  float cb0_017y : packoffset(c017.y);
  float cb0_017z : packoffset(c017.z);
  float cb0_017w : packoffset(c017.w);
  float cb0_018x : packoffset(c018.x);
  float cb0_018y : packoffset(c018.y);
  float cb0_018z : packoffset(c018.z);
  float cb0_018w : packoffset(c018.w);
  float cb0_019x : packoffset(c019.x);
  float cb0_019y : packoffset(c019.y);
  float cb0_019z : packoffset(c019.z);
  float cb0_019w : packoffset(c019.w);
  float cb0_020x : packoffset(c020.x);
  float cb0_020y : packoffset(c020.y);
  float cb0_020z : packoffset(c020.z);
  float cb0_020w : packoffset(c020.w);
  float cb0_021x : packoffset(c021.x);
  float cb0_021y : packoffset(c021.y);
  float cb0_021z : packoffset(c021.z);
  float cb0_021w : packoffset(c021.w);
  float cb0_022x : packoffset(c022.x);
  float cb0_022y : packoffset(c022.y);
  float cb0_022z : packoffset(c022.z);
  float cb0_022w : packoffset(c022.w);
  float cb0_023x : packoffset(c023.x);
  float cb0_023y : packoffset(c023.y);
  float cb0_023z : packoffset(c023.z);
  float cb0_023w : packoffset(c023.w);
  float cb0_024x : packoffset(c024.x);
  float cb0_024y : packoffset(c024.y);
  float cb0_024z : packoffset(c024.z);
  float cb0_024w : packoffset(c024.w);
  float cb0_025x : packoffset(c025.x);
  float cb0_025y : packoffset(c025.y);
  float cb0_025z : packoffset(c025.z);
  float cb0_025w : packoffset(c025.w);
  float cb0_026x : packoffset(c026.x);
  float cb0_026y : packoffset(c026.y);
  float cb0_026z : packoffset(c026.z);
  float cb0_026w : packoffset(c026.w);
  float cb0_027x : packoffset(c027.x);
  float cb0_027y : packoffset(c027.y);
  float cb0_027z : packoffset(c027.z);
  float cb0_027w : packoffset(c027.w);
  float cb0_028x : packoffset(c028.x);
  float cb0_028y : packoffset(c028.y);
  float cb0_028z : packoffset(c028.z);
  float cb0_028w : packoffset(c028.w);
  float cb0_029x : packoffset(c029.x);
  float cb0_029y : packoffset(c029.y);
  float cb0_029z : packoffset(c029.z);
  float cb0_029w : packoffset(c029.w);
  float cb0_030x : packoffset(c030.x);
  float cb0_030y : packoffset(c030.y);
  float cb0_030z : packoffset(c030.z);
  float cb0_030w : packoffset(c030.w);
  float cb0_031x : packoffset(c031.x);
  float cb0_031y : packoffset(c031.y);
  float cb0_031z : packoffset(c031.z);
  float cb0_031w : packoffset(c031.w);
  float cb0_032x : packoffset(c032.x);
  float cb0_032y : packoffset(c032.y);
  float cb0_032z : packoffset(c032.z);
  float cb0_032w : packoffset(c032.w);
  float cb0_033x : packoffset(c033.x);
  float cb0_033y : packoffset(c033.y);
  float cb0_033z : packoffset(c033.z);
  float cb0_033w : packoffset(c033.w);
  float cb0_034x : packoffset(c034.x);
  float cb0_034y : packoffset(c034.y);
  float cb0_034z : packoffset(c034.z);
  float cb0_034w : packoffset(c034.w);
  float cb0_035x : packoffset(c035.x);
  float cb0_035y : packoffset(c035.y);
  float cb0_035z : packoffset(c035.z);
  float cb0_035w : packoffset(c035.w);
  float cb0_036x : packoffset(c036.x);
  float cb0_036y : packoffset(c036.y);
  float cb0_036z : packoffset(c036.z);
  float cb0_036w : packoffset(c036.w);
  float cb0_037x : packoffset(c037.x);
  float cb0_037y : packoffset(c037.y);
  float cb0_037z : packoffset(c037.z);
  float cb0_037w : packoffset(c037.w);
  float cb0_038x : packoffset(c038.x);
  float cb0_038y : packoffset(c038.y);
  float cb0_038z : packoffset(c038.z);
  float cb0_038w : packoffset(c038.w);
  float cb0_039x : packoffset(c039.x);
  float cb0_040w : packoffset(c040.w);
  float cb0_041x : packoffset(c041.x);
  float cb0_041y : packoffset(c041.y);
  float cb0_041z : packoffset(c041.z);
  float cb0_041w : packoffset(c041.w);
  float cb0_042x : packoffset(c042.x);
  int cb0_042z : packoffset(c042.z);
  float cb0_043x : packoffset(c043.x);
  float cb0_043y : packoffset(c043.y);
  float cb0_043z : packoffset(c043.z);
  float cb0_044y : packoffset(c044.y);
  float cb0_044z : packoffset(c044.z);
  int cb0_044w : packoffset(c044.w);
  int cb0_045x : packoffset(c045.x);
};

cbuffer cb1 : register(b1) {
  float4 WorkingColorSpace_000[4] : packoffset(c000.x);
  float4 WorkingColorSpace_064[4] : packoffset(c004.x);
  float4 WorkingColorSpace_128[4] : packoffset(c008.x);
  float4 WorkingColorSpace_192[4] : packoffset(c012.x);
  float4 WorkingColorSpace_256[4] : packoffset(c016.x);
  float4 WorkingColorSpace_320[4] : packoffset(c020.x);
  int WorkingColorSpace_384 : packoffset(c024.x);
};

float4 main(
  noperspective float2 TEXCOORD : TEXCOORD,
  noperspective float4 SV_Position : SV_Position,
  nointerpolation uint SV_RenderTargetArrayIndex : SV_RenderTargetArrayIndex
) : SV_Target {
  float4 SV_Target;
  float _8[6];
  float _9[6];
  float _10[6];
  float _11[6];
  float _12[6];
  float _13[6];
  float _14[6];
  float _15[6];
  float _16[6];
  float _17[6];
  float _18[6];
  float _21 = 0.5f / cb0_037x;
  float _22 = TEXCOORD.x - _21;
  float _23 = TEXCOORD.y - _21;
  float _24 = cb0_037x * _22;
  float _25 = cb0_037x * _23;
  float _26 = cb0_037x + -1.0f;
  float _27 = _24 / _26;
  float _28 = _25 / _26;
  float _29 = float((uint)(int)(SV_RenderTargetArrayIndex));
  float _30 = _29 / _26;
  bool _33 = (cb0_045x == 1);
  float _50;
  float _51;
  float _52;
  float _53;
  float _54;
  float _55;
  float _56;
  float _57;
  float _58;
  float _116;
  float _117;
  float _118;
  float _173;
  float _380;
  float _381;
  float _382;
  float _891;
  float _903;
  float _934;
  float _945;
  float _976;
  float _987;
  float _1133;
  float _1134;
  float _1135;
  float _1146;
  float _1157;
  float _1318;
  float _1333;
  float _1348;
  float _1356;
  float _1357;
  float _1358;
  float _1425;
  float _1458;
  float _1472;
  float _1511;
  float _1633;
  float _1713;
  float _1787;
  float _1992;
  float _2007;
  float _2022;
  float _2030;
  float _2031;
  float _2032;
  float _2099;
  float _2132;
  float _2146;
  float _2185;
  float _2307;
  float _2393;
  float _2479;
  float _2678;
  float _2679;
  float _2680;
  if (!_33) {
    bool _35 = (cb0_045x == 2);
    if (!_35) {
      bool _37 = (cb0_045x == 3);
      if (!_37) {
        bool _39 = (cb0_045x == 4);
        float _40 = select(_39, 1.0f, 1.705051064491272f);
        float _41 = select(_39, 0.0f, -0.6217921376228333f);
        float _42 = select(_39, 0.0f, -0.0832589864730835f);
        float _43 = select(_39, 0.0f, -0.13025647401809692f);
        float _44 = select(_39, 1.0f, 1.140804648399353f);
        float _45 = select(_39, 0.0f, -0.010548308491706848f);
        float _46 = select(_39, 0.0f, -0.024003351107239723f);
        float _47 = select(_39, 0.0f, -0.1289689838886261f);
        float _48 = select(_39, 1.0f, 1.1529725790023804f);
        _50 = _40;
        _51 = _41;
        _52 = _42;
        _53 = _43;
        _54 = _44;
        _55 = _45;
        _56 = _46;
        _57 = _47;
        _58 = _48;
      } else {
        _50 = 0.6954522132873535f;
        _51 = 0.14067870378494263f;
        _52 = 0.16386906802654266f;
        _53 = 0.044794563204050064f;
        _54 = 0.8596711158752441f;
        _55 = 0.0955343171954155f;
        _56 = -0.005525882821530104f;
        _57 = 0.004025210160762072f;
        _58 = 1.0015007257461548f;
      }
    } else {
      _50 = 1.0258246660232544f;
      _51 = -0.020053181797266006f;
      _52 = -0.005771636962890625f;
      _53 = -0.002234415616840124f;
      _54 = 1.0045864582061768f;
      _55 = -0.002352118492126465f;
      _56 = -0.005013350863009691f;
      _57 = -0.025290070101618767f;
      _58 = 1.0303035974502563f;
    }
  } else {
    _50 = 1.3792141675949097f;
    _51 = -0.30886411666870117f;
    _52 = -0.0703500509262085f;
    _53 = -0.06933490186929703f;
    _54 = 1.08229660987854f;
    _55 = -0.012961871922016144f;
    _56 = -0.0021590073592960835f;
    _57 = -0.0454593189060688f;
    _58 = 1.0476183891296387f;
  }
  bool _61 = ((uint)cb0_044w > (uint)2);
  [branch]
  if (_61) {
    float _63 = log2(_27);
    float _64 = log2(_28);
    float _65 = log2(_30);
    float _66 = _63 * 0.012683313339948654f;
    float _67 = _64 * 0.012683313339948654f;
    float _68 = _65 * 0.012683313339948654f;
    float _69 = exp2(_66);
    float _70 = exp2(_67);
    float _71 = exp2(_68);
    float _72 = _69 + -0.8359375f;
    float _73 = _70 + -0.8359375f;
    float _74 = _71 + -0.8359375f;
    float _75 = max(0.0f, _72);
    float _76 = max(0.0f, _73);
    float _77 = max(0.0f, _74);
    float _78 = _69 * 18.6875f;
    float _79 = _70 * 18.6875f;
    float _80 = _71 * 18.6875f;
    float _81 = 18.8515625f - _78;
    float _82 = 18.8515625f - _79;
    float _83 = 18.8515625f - _80;
    float _84 = _75 / _81;
    float _85 = _76 / _82;
    float _86 = _77 / _83;
    float _87 = log2(_84);
    float _88 = log2(_85);
    float _89 = log2(_86);
    float _90 = _87 * 6.277394771575928f;
    float _91 = _88 * 6.277394771575928f;
    float _92 = _89 * 6.277394771575928f;
    float _93 = exp2(_90);
    float _94 = exp2(_91);
    float _95 = exp2(_92);
    float _96 = _93 * 100.0f;
    float _97 = _94 * 100.0f;
    float _98 = _95 * 100.0f;
    _116 = _96;
    _117 = _97;
    _118 = _98;
  } else {
    float _100 = _27 + -0.4340175986289978f;
    float _101 = _28 + -0.4340175986289978f;
    float _102 = _30 + -0.4340175986289978f;
    float _103 = _100 * 14.0f;
    float _104 = _101 * 14.0f;
    float _105 = _102 * 14.0f;
    float _106 = exp2(_103);
    float _107 = exp2(_104);
    float _108 = exp2(_105);
    float _109 = _106 * 0.18000000715255737f;
    float _110 = _107 * 0.18000000715255737f;
    float _111 = _108 * 0.18000000715255737f;
    float _112 = _109 + -0.002667719265446067f;
    float _113 = _110 + -0.002667719265446067f;
    float _114 = _111 + -0.002667719265446067f;
    _116 = _112;
    _117 = _113;
    _118 = _114;
  }
  float _120 = cb0_037y + -6500.0f;
  float _121 = abs(_120);
  bool _122 = (_121 > 9.99999993922529e-09f);
  if (!_122) {
    float _125 = abs(cb0_037z);
    bool _126 = (_125 > 9.99999993922529e-09f);
    [branch]
    if (!_126) {
      _380 = _116;
      _381 = _117;
      _382 = _118;
      float _395 = (WorkingColorSpace_128[0].x) * _380;
      float _396 = mad((WorkingColorSpace_128[0].y), _381, _395);
      float _397 = mad((WorkingColorSpace_128[0].z), _382, _396);
      float _398 = (WorkingColorSpace_128[1].x) * _380;
      float _399 = mad((WorkingColorSpace_128[1].y), _381, _398);
      float _400 = mad((WorkingColorSpace_128[1].z), _382, _399);
      float _401 = (WorkingColorSpace_128[2].x) * _380;
      float _402 = mad((WorkingColorSpace_128[2].y), _381, _401);
      float _403 = mad((WorkingColorSpace_128[2].z), _382, _402);
      float _404 = dot(float3(_397, _400, _403), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
      float _405 = _397 / _404;
      float _406 = _400 / _404;
      float _407 = _403 / _404;
      float _408 = _405 + -1.0f;
      float _409 = _406 + -1.0f;
      float _410 = _407 + -1.0f;
      float _411 = dot(float3(_408, _409, _410), float3(_408, _409, _410));
      float _412 = _411 * -4.0f;
      float _413 = exp2(_412);
      float _414 = 1.0f - _413;
      float _417 = _404 * _404;
      float _418 = _417 * -4.0f;
      float _419 = _418 * cb0_038w;
      float _420 = exp2(_419);
      float _421 = 1.0f - _420;
      float _422 = _421 * _414;
      float _423 = _397 * 1.3704125881195068f;
      float _424 = mad(-0.3292922377586365f, _400, _423);
      float _425 = mad(-0.06368321925401688f, _403, _424);
      float _426 = _397 * -0.08343357592821121f;
      float _427 = mad(1.0970927476882935f, _400, _426);
      float _428 = mad(-0.010861365124583244f, _403, _427);
      float _429 = _397 * -0.02579331398010254f;
      float _430 = mad(-0.09862580895423889f, _400, _429);
      float _431 = mad(1.2036951780319214f, _403, _430);
      float _432 = _425 - _397;
      float _433 = _428 - _400;
      float _434 = _431 - _403;
      float _435 = _432 * _422;
      float _436 = _433 * _422;
      float _437 = _434 * _422;
      float _438 = _435 + _397;
      float _439 = _436 + _400;
      float _440 = _437 + _403;
      float _441 = dot(float3(_438, _439, _440), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
      float _452 = cb0_021x + cb0_026x;
      float _453 = cb0_021y + cb0_026y;
      float _454 = cb0_021z + cb0_026z;
      float _455 = cb0_021w + cb0_026w;
      float _466 = cb0_020x * cb0_025x;
      float _467 = cb0_020y * cb0_025y;
      float _468 = cb0_020z * cb0_025z;
      float _469 = cb0_020w * cb0_025w;
      float _480 = cb0_019x * cb0_024x;
      float _481 = cb0_019y * cb0_024y;
      float _482 = cb0_019z * cb0_024z;
      float _483 = cb0_019w * cb0_024w;
      float _494 = cb0_018x * cb0_023x;
      float _495 = cb0_018y * cb0_023y;
      float _496 = cb0_018z * cb0_023z;
      float _497 = cb0_018w * cb0_023w;
      float _508 = cb0_017x * cb0_022x;
      float _509 = cb0_017y * cb0_022y;
      float _510 = cb0_017z * cb0_022z;
      float _511 = cb0_017w * cb0_022w;
      float _512 = _508 * _511;
      float _513 = _509 * _511;
      float _514 = _510 * _511;
      float _515 = _438 - _441;
      float _516 = _439 - _441;
      float _517 = _440 - _441;
      float _518 = _512 * _515;
      float _519 = _513 * _516;
      float _520 = _514 * _517;
      float _521 = _518 + _441;
      float _522 = _519 + _441;
      float _523 = _520 + _441;
      float _524 = max(0.0f, _521);
      float _525 = max(0.0f, _522);
      float _526 = max(0.0f, _523);
      float _527 = _494 * _497;
      float _528 = _495 * _497;
      float _529 = _496 * _497;
      float _530 = _524 * 5.55555534362793f;
      float _531 = _525 * 5.55555534362793f;
      float _532 = _526 * 5.55555534362793f;
      float _533 = log2(_530);
      float _534 = log2(_531);
      float _535 = log2(_532);
      float _536 = _527 * _533;
      float _537 = _528 * _534;
      float _538 = _529 * _535;
      float _539 = exp2(_536);
      float _540 = exp2(_537);
      float _541 = exp2(_538);
      float _542 = _539 * 0.18000000715255737f;
      float _543 = _540 * 0.18000000715255737f;
      float _544 = _541 * 0.18000000715255737f;
      float _545 = _480 * _483;
      float _546 = _481 * _483;
      float _547 = _482 * _483;
      float _548 = 1.0f / _545;
      float _549 = 1.0f / _546;
      float _550 = 1.0f / _547;
      float _551 = log2(_542);
      float _552 = log2(_543);
      float _553 = log2(_544);
      float _554 = _551 * _548;
      float _555 = _552 * _549;
      float _556 = _553 * _550;
      float _557 = exp2(_554);
      float _558 = exp2(_555);
      float _559 = exp2(_556);
      float _560 = _466 * _469;
      float _561 = _467 * _469;
      float _562 = _468 * _469;
      float _563 = _560 * _557;
      float _564 = _561 * _558;
      float _565 = _562 * _559;
      float _566 = _452 + _455;
      float _567 = _453 + _455;
      float _568 = _454 + _455;
      float _569 = _566 + _563;
      float _570 = _567 + _564;
      float _571 = _568 + _565;
      float _573 = _441 / cb0_037w;
      float _574 = saturate(_573);
      float _575 = _574 * 2.0f;
      float _576 = 3.0f - _575;
      float _577 = _574 * _574;
      float _578 = _577 * _576;
      float _579 = 1.0f - _578;
      float _585 = cb0_021x + cb0_036x;
      float _586 = cb0_021y + cb0_036y;
      float _587 = cb0_021z + cb0_036z;
      float _588 = cb0_021w + cb0_036w;
      float _594 = cb0_020x * cb0_035x;
      float _595 = cb0_020y * cb0_035y;
      float _596 = cb0_020z * cb0_035z;
      float _597 = cb0_020w * cb0_035w;
      float _603 = cb0_019x * cb0_034x;
      float _604 = cb0_019y * cb0_034y;
      float _605 = cb0_019z * cb0_034z;
      float _606 = cb0_019w * cb0_034w;
      float _612 = cb0_018x * cb0_033x;
      float _613 = cb0_018y * cb0_033y;
      float _614 = cb0_018z * cb0_033z;
      float _615 = cb0_018w * cb0_033w;
      float _621 = cb0_017x * cb0_032x;
      float _622 = cb0_017y * cb0_032y;
      float _623 = cb0_017z * cb0_032z;
      float _624 = cb0_017w * cb0_032w;
      float _625 = _621 * _624;
      float _626 = _622 * _624;
      float _627 = _623 * _624;
      float _628 = _625 * _515;
      float _629 = _626 * _516;
      float _630 = _627 * _517;
      float _631 = _628 + _441;
      float _632 = _629 + _441;
      float _633 = _630 + _441;
      float _634 = max(0.0f, _631);
      float _635 = max(0.0f, _632);
      float _636 = max(0.0f, _633);
      float _637 = _612 * _615;
      float _638 = _613 * _615;
      float _639 = _614 * _615;
      float _640 = _634 * 5.55555534362793f;
      float _641 = _635 * 5.55555534362793f;
      float _642 = _636 * 5.55555534362793f;
      float _643 = log2(_640);
      float _644 = log2(_641);
      float _645 = log2(_642);
      float _646 = _637 * _643;
      float _647 = _638 * _644;
      float _648 = _639 * _645;
      float _649 = exp2(_646);
      float _650 = exp2(_647);
      float _651 = exp2(_648);
      float _652 = _649 * 0.18000000715255737f;
      float _653 = _650 * 0.18000000715255737f;
      float _654 = _651 * 0.18000000715255737f;
      float _655 = _603 * _606;
      float _656 = _604 * _606;
      float _657 = _605 * _606;
      float _658 = 1.0f / _655;
      float _659 = 1.0f / _656;
      float _660 = 1.0f / _657;
      float _661 = log2(_652);
      float _662 = log2(_653);
      float _663 = log2(_654);
      float _664 = _661 * _658;
      float _665 = _662 * _659;
      float _666 = _663 * _660;
      float _667 = exp2(_664);
      float _668 = exp2(_665);
      float _669 = exp2(_666);
      float _670 = _594 * _597;
      float _671 = _595 * _597;
      float _672 = _596 * _597;
      float _673 = _670 * _667;
      float _674 = _671 * _668;
      float _675 = _672 * _669;
      float _676 = _585 + _588;
      float _677 = _586 + _588;
      float _678 = _587 + _588;
      float _679 = _676 + _673;
      float _680 = _677 + _674;
      float _681 = _678 + _675;
      float _684 = cb0_038y - cb0_038x;
      float _685 = _441 - cb0_038x;
      float _686 = _685 / _684;
      float _687 = saturate(_686);
      float _688 = _687 * 2.0f;
      float _689 = 3.0f - _688;
      float _690 = _687 * _687;
      float _691 = _690 * _689;
      float _697 = cb0_021x + cb0_031x;
      float _698 = cb0_021y + cb0_031y;
      float _699 = cb0_021z + cb0_031z;
      float _700 = cb0_021w + cb0_031w;
      float _706 = cb0_020x * cb0_030x;
      float _707 = cb0_020y * cb0_030y;
      float _708 = cb0_020z * cb0_030z;
      float _709 = cb0_020w * cb0_030w;
      float _715 = cb0_019x * cb0_029x;
      float _716 = cb0_019y * cb0_029y;
      float _717 = cb0_019z * cb0_029z;
      float _718 = cb0_019w * cb0_029w;
      float _724 = cb0_018x * cb0_028x;
      float _725 = cb0_018y * cb0_028y;
      float _726 = cb0_018z * cb0_028z;
      float _727 = cb0_018w * cb0_028w;
      float _733 = cb0_017x * cb0_027x;
      float _734 = cb0_017y * cb0_027y;
      float _735 = cb0_017z * cb0_027z;
      float _736 = cb0_017w * cb0_027w;
      float _737 = _733 * _736;
      float _738 = _734 * _736;
      float _739 = _735 * _736;
      float _740 = _737 * _515;
      float _741 = _738 * _516;
      float _742 = _739 * _517;
      float _743 = _740 + _441;
      float _744 = _741 + _441;
      float _745 = _742 + _441;
      float _746 = max(0.0f, _743);
      float _747 = max(0.0f, _744);
      float _748 = max(0.0f, _745);
      float _749 = _724 * _727;
      float _750 = _725 * _727;
      float _751 = _726 * _727;
      float _752 = _746 * 5.55555534362793f;
      float _753 = _747 * 5.55555534362793f;
      float _754 = _748 * 5.55555534362793f;
      float _755 = log2(_752);
      float _756 = log2(_753);
      float _757 = log2(_754);
      float _758 = _749 * _755;
      float _759 = _750 * _756;
      float _760 = _751 * _757;
      float _761 = exp2(_758);
      float _762 = exp2(_759);
      float _763 = exp2(_760);
      float _764 = _761 * 0.18000000715255737f;
      float _765 = _762 * 0.18000000715255737f;
      float _766 = _763 * 0.18000000715255737f;
      float _767 = _715 * _718;
      float _768 = _716 * _718;
      float _769 = _717 * _718;
      float _770 = 1.0f / _767;
      float _771 = 1.0f / _768;
      float _772 = 1.0f / _769;
      float _773 = log2(_764);
      float _774 = log2(_765);
      float _775 = log2(_766);
      float _776 = _773 * _770;
      float _777 = _774 * _771;
      float _778 = _775 * _772;
      float _779 = exp2(_776);
      float _780 = exp2(_777);
      float _781 = exp2(_778);
      float _782 = _706 * _709;
      float _783 = _707 * _709;
      float _784 = _708 * _709;
      float _785 = _782 * _779;
      float _786 = _783 * _780;
      float _787 = _784 * _781;
      float _788 = _697 + _700;
      float _789 = _698 + _700;
      float _790 = _699 + _700;
      float _791 = _788 + _785;
      float _792 = _789 + _786;
      float _793 = _790 + _787;
      float _794 = _578 - _691;
      float _795 = _579 * _569;
      float _796 = _579 * _570;
      float _797 = _579 * _571;
      float _798 = _791 * _794;
      float _799 = _792 * _794;
      float _800 = _793 * _794;
      float _801 = _691 * _679;
      float _802 = _691 * _680;
      float _803 = _691 * _681;
      float _804 = _801 + _795;
      float _805 = _804 + _798;
      float _806 = _802 + _796;
      float _807 = _806 + _799;
      float _808 = _803 + _797;
      float _809 = _808 + _800;
      // CUSTOM: Scene Grading strength for the game's color correction
      if (nte::UseCustomSceneGrading(cb0_044w)) {
        _805 = lerp(_438, _805, RENODX_COLOR_GRADE_STRENGTH);
        _807 = lerp(_439, _807, RENODX_COLOR_GRADE_STRENGTH);
        _809 = lerp(_440, _809, RENODX_COLOR_GRADE_STRENGTH);
      }
      float _822 = _805 * (WorkingColorSpace_192[0].x);
      float _823 = mad((WorkingColorSpace_192[0].y), _807, _822);
      float _824 = mad((WorkingColorSpace_192[0].z), _809, _823);
      float _825 = (WorkingColorSpace_192[1].x) * _805;
      float _826 = mad((WorkingColorSpace_192[1].y), _807, _825);
      float _827 = mad((WorkingColorSpace_192[1].z), _809, _826);
      float _828 = (WorkingColorSpace_192[2].x) * _805;
      float _829 = mad((WorkingColorSpace_192[2].y), _807, _828);
      float _830 = mad((WorkingColorSpace_192[2].z), _809, _829);
      float _832 = _805 * 0.9386394023895264f;
      float _833 = mad(-4.540197551250458e-09f, _807, _832);
      float _834 = mad(0.061360642313957214f, _809, _833);
      float _835 = _805 * 6.775371730327606e-08f;
      float _836 = mad(0.8307942152023315f, _807, _835);
      float _837 = mad(0.169205904006958f, _809, _836);
      float _838 = _805 * -9.313225746154785e-10f;
      float _839 = mad(-2.3283064365386963e-10f, _807, _838);
      float _840 = _834 - _805;
      float _841 = _837 - _807;
      float _842 = _840 * cb0_038z;
      float _843 = _841 * cb0_038z;
      float _844 = _839 * cb0_038z;
      float _845 = _842 + _805;
      float _846 = _843 + _807;
      float _847 = _844 + _809;
      float _857 = cb0_040w - cb0_041y;
      float _858 = _857 * cb0_041z;
      float _859 = _858 / cb0_041x;
      float _860 = _845 - cb0_041y;
      float _861 = cb0_041x * _860;
      float _862 = _861 + cb0_041y;
      float _863 = _845 / cb0_041y;
      float _864 = log2(_863);
      float _865 = _864 * cb0_042x;
      float _866 = exp2(_865);
      float _867 = _866 * cb0_041y;
      float _868 = _867 + cb0_041w;
      float _869 = _859 * cb0_041x;
      float _870 = _869 + cb0_041y;
      float _871 = cb0_040w * cb0_041x;
      float _872 = cb0_040w - _870;
      float _873 = _871 / _872;
      float _874 = _860 - _859;
      float _875 = _874 * _873;
      float _876 = -0.0f - _875;
      float _877 = _876 / cb0_040w;
      float _878 = _877 * 1.442694067955017f;
      float _879 = exp2(_878);
      float _880 = _879 * _872;
      float _881 = cb0_040w - _880;
      bool _882 = !(_845 <= 0.0f);
      do {
        if (_882) {
          bool _884 = !(_845 >= cb0_041y);
          if (_884) {
            float _886 = _863 * _863;
            float _887 = _886 * 3.0f;
            float _888 = _863 * 2.0f;
            float _889 = _887 - _888;
            _891 = _889;
          } else {
            _891 = 1.0f;
          }
        } else {
          _891 = 0.0f;
        }
        float _892 = 1.0f - _891;
        float _893 = _859 + cb0_041y;
        bool _894 = !(_845 <= _893);
        do {
          if (_894) {
            float _896 = cb0_041y + 0.0010000000474974513f;
            float _897 = _896 + _859;
            bool _898 = !(_845 >= _897);
            if (_898) {
              float _900 = _845 - _893;
              float _901 = _900 * 999.9999389648438f;
              _903 = _901;
            } else {
              _903 = 1.0f;
            }
          } else {
            _903 = 0.0f;
          }
          float _904 = _891 - _903;
          float _905 = _892 * _868;
          float _906 = _904 * _862;
          float _907 = _903 * _881;
          float _908 = _846 - cb0_041y;
          float _909 = cb0_041x * _908;
          float _910 = _909 + cb0_041y;
          float _911 = _846 / cb0_041y;
          float _912 = log2(_911);
          float _913 = _912 * cb0_042x;
          float _914 = exp2(_913);
          float _915 = _914 * cb0_041y;
          float _916 = _915 + cb0_041w;
          float _917 = _908 - _859;
          float _918 = _917 * _873;
          float _919 = -0.0f - _918;
          float _920 = _919 / cb0_040w;
          float _921 = _920 * 1.442694067955017f;
          float _922 = exp2(_921);
          float _923 = _922 * _872;
          float _924 = cb0_040w - _923;
          bool _925 = !(_846 <= 0.0f);
          do {
            if (_925) {
              bool _927 = !(_846 >= cb0_041y);
              if (_927) {
                float _929 = _911 * _911;
                float _930 = _929 * 3.0f;
                float _931 = _911 * 2.0f;
                float _932 = _930 - _931;
                _934 = _932;
              } else {
                _934 = 1.0f;
              }
            } else {
              _934 = 0.0f;
            }
            float _935 = 1.0f - _934;
            bool _936 = !(_846 <= _893);
            do {
              if (_936) {
                float _938 = cb0_041y + 0.0010000000474974513f;
                float _939 = _938 + _859;
                bool _940 = !(_846 >= _939);
                if (_940) {
                  float _942 = _846 - _893;
                  float _943 = _942 * 999.9999389648438f;
                  _945 = _943;
                } else {
                  _945 = 1.0f;
                }
              } else {
                _945 = 0.0f;
              }
              float _946 = _934 - _945;
              float _947 = _935 * _916;
              float _948 = _946 * _910;
              float _949 = _945 * _924;
              float _950 = _847 - cb0_041y;
              float _951 = cb0_041x * _950;
              float _952 = _951 + cb0_041y;
              float _953 = _847 / cb0_041y;
              float _954 = log2(_953);
              float _955 = _954 * cb0_042x;
              float _956 = exp2(_955);
              float _957 = _956 * cb0_041y;
              float _958 = _957 + cb0_041w;
              float _959 = _950 - _859;
              float _960 = _959 * _873;
              float _961 = -0.0f - _960;
              float _962 = _961 / cb0_040w;
              float _963 = _962 * 1.442694067955017f;
              float _964 = exp2(_963);
              float _965 = _964 * _872;
              float _966 = cb0_040w - _965;
              bool _967 = !(_847 <= 0.0f);
              do {
                if (_967) {
                  bool _969 = !(_847 >= cb0_041y);
                  if (_969) {
                    float _971 = _953 * _953;
                    float _972 = _971 * 3.0f;
                    float _973 = _953 * 2.0f;
                    float _974 = _972 - _973;
                    _976 = _974;
                  } else {
                    _976 = 1.0f;
                  }
                } else {
                  _976 = 0.0f;
                }
                float _977 = 1.0f - _976;
                bool _978 = !(_847 <= _893);
                do {
                  if (_978) {
                    float _980 = cb0_041y + 0.0010000000474974513f;
                    float _981 = _980 + _859;
                    bool _982 = !(_847 >= _981);
                    if (_982) {
                      float _984 = _847 - _893;
                      float _985 = _984 * 999.9999389648438f;
                      _987 = _985;
                    } else {
                      _987 = 1.0f;
                    }
                  } else {
                    _987 = 0.0f;
                  }
                  float _988 = _976 - _987;
                  float _989 = _977 * _958;
                  float _990 = _988 * _952;
                  float _991 = _987 * _966;
                  float _994 = _905 - _845;
                  float _995 = _994 + _907;
                  float _996 = _995 + _906;
                  float _997 = _947 - _846;
                  float _998 = _997 + _949;
                  float _999 = _998 + _948;
                  float _1000 = _989 - _847;
                  float _1001 = _1000 + _991;
                  float _1002 = _1001 + _990;
                  // CUSTOM: extend the Gran Turismo curve above the vanilla shoulder (_996.. hold curve output minus input)
                  if (nte::UseCustomLut(cb0_044w)) {
                    float3 custom_input = float3(_845, _846, _847);
                    float3 custom_curve = nte::ExtendGranTurismoCurve(
                        custom_input, float3(_996, _999, _1002) + custom_input, cb0_041x, cb0_041y, _893);
                    _996 = custom_curve.r - _845;
                    _999 = custom_curve.g - _846;
                    _1002 = custom_curve.b - _847;
                  }
                  float _1003 = cb0_039x * _996;
                  float _1004 = cb0_039x * _999;
                  float _1005 = _1002 * cb0_039x;
                  float _1006 = _1003 + _845;
                  float _1007 = _1004 + _846;
                  float _1008 = _1005 + _847;
                  float _1009 = _1006 * 1.065374732017517f;
                  float _1010 = mad(1.451815478503704e-06f, _1007, _1009);
                  float _1011 = mad(-0.06537103652954102f, _1008, _1010);
                  float _1012 = _1006 * -2.57161445915699e-07f;
                  float _1013 = mad(1.2036634683609009f, _1007, _1012);
                  float _1014 = mad(-0.20366770029067993f, _1008, _1013);
                  float _1015 = _1006 * 1.862645149230957e-08f;
                  float _1016 = mad(2.0954757928848267e-08f, _1007, _1015);
                  float _1017 = mad(0.9999996423721313f, _1008, _1016);
                  float _1018 = _1011 - _1006;
                  float _1019 = _1014 - _1007;
                  float _1020 = _1017 - _1008;
                  float _1021 = _1018 * cb0_038z;
                  float _1022 = _1019 * cb0_038z;
                  float _1023 = _1020 * cb0_038z;
                  float _1024 = _1021 + _1006;
                  float _1025 = _1022 + _1007;
                  float _1026 = _1023 + _1008;
                  float _1027 = (WorkingColorSpace_192[0].x) * _1024;
                  float _1028 = mad((WorkingColorSpace_192[0].y), _1025, _1027);
                  float _1029 = mad((WorkingColorSpace_192[0].z), _1026, _1028);
                  float _1030 = (WorkingColorSpace_192[1].x) * _1024;
                  float _1031 = mad((WorkingColorSpace_192[1].y), _1025, _1030);
                  float _1032 = mad((WorkingColorSpace_192[1].z), _1026, _1031);
                  float _1033 = (WorkingColorSpace_192[2].x) * _1024;
                  float _1034 = mad((WorkingColorSpace_192[2].y), _1025, _1033);
                  float _1035 = mad((WorkingColorSpace_192[2].z), _1026, _1034);
                  float _1036 = max(0.0f, _1029);
                  float _1037 = max(0.0f, _1032);
                  float _1038 = max(0.0f, _1035);
                  float _1041 = cb0_043x * _1036;
                  float _1042 = cb0_043x * _1037;
                  float _1043 = cb0_043x * _1038;
                  float _1046 = cb0_043y + _1041;
                  float _1047 = _1046 * _1036;
                  float _1048 = _1047 + cb0_043z;
                  float _1049 = cb0_043y + _1042;
                  float _1050 = _1049 * _1037;
                  float _1051 = _1050 + cb0_043z;
                  float _1052 = cb0_043y + _1043;
                  float _1053 = _1052 * _1038;
                  float _1054 = _1053 + cb0_043z;
                  float _1064 = cb0_016x * _1048;
                  float _1065 = cb0_016y * _1051;
                  float _1066 = cb0_016z * _1054;
                  float _1067 = cb0_015x - _1064;
                  float _1068 = cb0_015y - _1065;
                  float _1069 = cb0_015z - _1066;
                  float _1070 = _1067 * cb0_015w;
                  float _1071 = _1068 * cb0_015w;
                  float _1072 = _1069 * cb0_015w;
                  float _1073 = _1070 + _1064;
                  float _1074 = _1071 + _1065;
                  float _1075 = _1072 + _1066;
                  float _1076 = cb0_016x * _824;
                  float _1077 = cb0_016y * _827;
                  float _1078 = cb0_016z * _830;
                  float _1079 = cb0_015x - _1076;
                  float _1080 = cb0_015y - _1077;
                  float _1081 = cb0_015z - _1078;
                  float _1082 = _1079 * cb0_015w;
                  float _1083 = _1080 * cb0_015w;
                  float _1084 = _1081 * cb0_015w;
                  float _1085 = _1082 + _1076;
                  float _1086 = _1083 + _1077;
                  float _1087 = _1084 + _1078;
                  float _1090 = max(0.0f, _1073);
                  float _1091 = max(0.0f, _1074);
                  float _1092 = max(0.0f, _1075);
                  float _1093 = log2(_1090);
                  float _1094 = log2(_1091);
                  float _1095 = log2(_1092);
                  float _1096 = _1093 * cb0_044y;
                  float _1097 = _1094 * cb0_044y;
                  float _1098 = _1095 * cb0_044y;
                  float _1099 = exp2(_1096);
                  float _1100 = exp2(_1097);
                  float _1101 = exp2(_1098);
                  // CUSTOM: encode for the HDR LUT with the configured peak and game brightness
                  if (nte::UseCustomLut(cb0_044w)) {
                    return nte::GenerateLutOutput(
                        float3(_1099, _1100, _1101),
                        float3x3(WorkingColorSpace_128[0].xyz, WorkingColorSpace_128[1].xyz, WorkingColorSpace_128[2].xyz),
                        WorkingColorSpace_384 != 0);
                  }
                  bool _1104 = (cb0_044w == 0);
                  do {
                    [branch]
                    if (_1104) {
                      bool _1108 = (WorkingColorSpace_384 == 0);
                      do {
                        if (_1108) {
                          float _1114 = (WorkingColorSpace_128[0].x) * _1099;
                          float _1115 = mad((WorkingColorSpace_128[0].y), _1100, _1114);
                          float _1116 = mad((WorkingColorSpace_128[0].z), _1101, _1115);
                          float _1117 = (WorkingColorSpace_128[1].x) * _1099;
                          float _1118 = mad((WorkingColorSpace_128[1].y), _1100, _1117);
                          float _1119 = mad((WorkingColorSpace_128[1].z), _1101, _1118);
                          float _1120 = (WorkingColorSpace_128[2].x) * _1099;
                          float _1121 = mad((WorkingColorSpace_128[2].y), _1100, _1120);
                          float _1122 = mad((WorkingColorSpace_128[2].z), _1101, _1121);
                          float _1123 = _1116 * _50;
                          float _1124 = mad(_51, _1119, _1123);
                          float _1125 = mad(_52, _1122, _1124);
                          float _1126 = _1116 * _53;
                          float _1127 = mad(_54, _1119, _1126);
                          float _1128 = mad(_55, _1122, _1127);
                          float _1129 = _1116 * _56;
                          float _1130 = mad(_57, _1119, _1129);
                          float _1131 = mad(_58, _1122, _1130);
                          _1133 = _1125;
                          _1134 = _1128;
                          _1135 = _1131;
                        } else {
                          _1133 = _1099;
                          _1134 = _1100;
                          _1135 = _1101;
                        }
                        bool _1136 = (_1133 < 0.0031306699384003878f);
                        do {
                          if (_1136) {
                            float _1138 = _1133 * 12.920000076293945f;
                            _1146 = _1138;
                          } else {
                            float _1140 = log2(_1133);
                            float _1141 = _1140 * 0.4166666567325592f;
                            float _1142 = exp2(_1141);
                            float _1143 = _1142 * 1.0549999475479126f;
                            float _1144 = _1143 + -0.054999999701976776f;
                            _1146 = _1144;
                          }
                          bool _1147 = (_1134 < 0.0031306699384003878f);
                          do {
                            if (_1147) {
                              float _1149 = _1134 * 12.920000076293945f;
                              _1157 = _1149;
                            } else {
                              float _1151 = log2(_1134);
                              float _1152 = _1151 * 0.4166666567325592f;
                              float _1153 = exp2(_1152);
                              float _1154 = _1153 * 1.0549999475479126f;
                              float _1155 = _1154 + -0.054999999701976776f;
                              _1157 = _1155;
                            }
                            bool _1158 = (_1135 < 0.0031306699384003878f);
                            if (_1158) {
                              float _1160 = _1135 * 12.920000076293945f;
                              _2678 = _1146;
                              _2679 = _1157;
                              _2680 = _1160;
                            } else {
                              float _1162 = log2(_1135);
                              float _1163 = _1162 * 0.4166666567325592f;
                              float _1164 = exp2(_1163);
                              float _1165 = _1164 * 1.0549999475479126f;
                              float _1166 = _1165 + -0.054999999701976776f;
                              _2678 = _1146;
                              _2679 = _1157;
                              _2680 = _1166;
                            }
                          } while (false);
                        } while (false);
                      } while (false);
                    } else {
                      bool _1168 = (cb0_044w == 1);
                      if (_1168) {
                        float _1174 = (WorkingColorSpace_128[0].x) * _1099;
                        float _1175 = mad((WorkingColorSpace_128[0].y), _1100, _1174);
                        float _1176 = mad((WorkingColorSpace_128[0].z), _1101, _1175);
                        float _1177 = (WorkingColorSpace_128[1].x) * _1099;
                        float _1178 = mad((WorkingColorSpace_128[1].y), _1100, _1177);
                        float _1179 = mad((WorkingColorSpace_128[1].z), _1101, _1178);
                        float _1180 = (WorkingColorSpace_128[2].x) * _1099;
                        float _1181 = mad((WorkingColorSpace_128[2].y), _1100, _1180);
                        float _1182 = mad((WorkingColorSpace_128[2].z), _1101, _1181);
                        float _1183 = _1176 * _50;
                        float _1184 = mad(_51, _1179, _1183);
                        float _1185 = mad(_52, _1182, _1184);
                        float _1186 = _1176 * _53;
                        float _1187 = mad(_54, _1179, _1186);
                        float _1188 = mad(_55, _1182, _1187);
                        float _1189 = _1176 * _56;
                        float _1190 = mad(_57, _1179, _1189);
                        float _1191 = mad(_58, _1182, _1190);
                        float _1192 = max(_1185, 0.017999999225139618f);
                        float _1193 = max(_1188, 0.017999999225139618f);
                        float _1194 = max(_1191, 0.017999999225139618f);
                        float _1195 = log2(_1192);
                        float _1196 = log2(_1193);
                        float _1197 = log2(_1194);
                        float _1198 = _1195 * 0.44999998807907104f;
                        float _1199 = _1196 * 0.44999998807907104f;
                        float _1200 = _1197 * 0.44999998807907104f;
                        float _1201 = exp2(_1198);
                        float _1202 = exp2(_1199);
                        float _1203 = exp2(_1200);
                        float _1204 = _1201 * 1.0989999771118164f;
                        float _1205 = _1202 * 1.0989999771118164f;
                        float _1206 = _1203 * 1.0989999771118164f;
                        float _1207 = _1204 + -0.0989999994635582f;
                        float _1208 = _1205 + -0.0989999994635582f;
                        float _1209 = _1206 + -0.0989999994635582f;
                        float _1210 = _1185 * 4.5f;
                        float _1211 = _1188 * 4.5f;
                        float _1212 = _1191 * 4.5f;
                        float _1213 = min(_1210, _1207);
                        float _1214 = min(_1211, _1208);
                        float _1215 = min(_1212, _1209);
                        _2678 = _1213;
                        _2679 = _1214;
                        _2680 = _1215;
                      } else {
                        uint _1217 = (int)(cb0_044w) + -3u;
                        bool _1218 = ((uint)_1217 < (uint)2);
                        if (_1218) {
                          _8[0] = cb0_010x;
                          _8[1] = cb0_010y;
                          _8[2] = cb0_010z;
                          _8[3] = cb0_010w;
                          _8[4] = cb0_012x;
                          _8[5] = cb0_012x;
                          _9[0] = cb0_011x;
                          _9[1] = cb0_011y;
                          _9[2] = cb0_011z;
                          _9[3] = cb0_011w;
                          _9[4] = cb0_012y;
                          _9[5] = cb0_012y;
                          float _1266 = cb0_012z * _1085;
                          float _1267 = cb0_012z * _1086;
                          float _1268 = cb0_012z * _1087;
                          float _1269 = (WorkingColorSpace_256[0].x) * _1266;
                          float _1270 = mad((WorkingColorSpace_256[0].y), _1267, _1269);
                          float _1271 = mad((WorkingColorSpace_256[0].z), _1268, _1270);
                          float _1272 = (WorkingColorSpace_256[1].x) * _1266;
                          float _1273 = mad((WorkingColorSpace_256[1].y), _1267, _1272);
                          float _1274 = mad((WorkingColorSpace_256[1].z), _1268, _1273);
                          float _1275 = (WorkingColorSpace_256[2].x) * _1266;
                          float _1276 = mad((WorkingColorSpace_256[2].y), _1267, _1275);
                          float _1277 = mad((WorkingColorSpace_256[2].z), _1268, _1276);
                          float _1278 = _1271 * 1.4514392614364624f;
                          float _1279 = mad(-0.2365107536315918f, _1274, _1278);
                          float _1280 = mad(-0.21492856740951538f, _1277, _1279);
                          float _1281 = _1271 * -0.07655377686023712f;
                          float _1282 = mad(1.17622971534729f, _1274, _1281);
                          float _1283 = mad(-0.09967592358589172f, _1277, _1282);
                          float _1284 = _1271 * 0.008316148072481155f;
                          float _1285 = mad(-0.006032449658960104f, _1274, _1284);
                          float _1286 = mad(0.9977163076400757f, _1277, _1285);
                          float _1287 = max(_1283, _1286);
                          float _1288 = max(_1280, _1287);
                          bool _1289 = (_1288 < 1.000000013351432e-10f);
                          do {
                            if (!_1289) {
                              bool _1291 = (_1271 < 0.0f);
                              bool _1292 = (_1274 < 0.0f);
                              bool _1293 = (_1277 < 0.0f);
                              bool _1294 = _1291 || _1292;
                              bool _1295 = _1294 || _1293;
                              if (!_1295) {
                                float _1297 = _1288 - _1280;
                                float _1298 = abs(_1288);
                                float _1299 = _1297 / _1298;
                                float _1300 = _1288 - _1283;
                                float _1301 = _1300 / _1298;
                                float _1302 = _1288 - _1286;
                                float _1303 = _1302 / _1298;
                                bool _1304 = (_1299 < 0.8149999976158142f);
                                do {
                                  if (!_1304) {
                                    float _1306 = _1299 + -0.8149999976158142f;
                                    float _1307 = _1306 * 3.0552830696105957f;
                                    float _1308 = log2(_1307);
                                    float _1309 = _1308 * 1.2000000476837158f;
                                    float _1310 = exp2(_1309);
                                    float _1311 = _1310 + 1.0f;
                                    float _1312 = log2(_1311);
                                    float _1313 = _1312 * 0.8333333134651184f;
                                    float _1314 = exp2(_1313);
                                    float _1315 = _1306 / _1314;
                                    float _1316 = _1315 + 0.8149999976158142f;
                                    _1318 = _1316;
                                  } else {
                                    _1318 = _1299;
                                  }
                                  bool _1319 = (_1301 < 0.8029999732971191f);
                                  do {
                                    if (!_1319) {
                                      float _1321 = _1301 + -0.8029999732971191f;
                                      float _1322 = _1321 * 3.4972610473632812f;
                                      float _1323 = log2(_1322);
                                      float _1324 = _1323 * 1.2000000476837158f;
                                      float _1325 = exp2(_1324);
                                      float _1326 = _1325 + 1.0f;
                                      float _1327 = log2(_1326);
                                      float _1328 = _1327 * 0.8333333134651184f;
                                      float _1329 = exp2(_1328);
                                      float _1330 = _1321 / _1329;
                                      float _1331 = _1330 + 0.8029999732971191f;
                                      _1333 = _1331;
                                    } else {
                                      _1333 = _1301;
                                    }
                                    bool _1334 = (_1303 < 0.8799999952316284f);
                                    do {
                                      if (!_1334) {
                                        float _1336 = _1303 + -0.8799999952316284f;
                                        float _1337 = _1336 * 6.810994625091553f;
                                        float _1338 = log2(_1337);
                                        float _1339 = _1338 * 1.2000000476837158f;
                                        float _1340 = exp2(_1339);
                                        float _1341 = _1340 + 1.0f;
                                        float _1342 = log2(_1341);
                                        float _1343 = _1342 * 0.8333333134651184f;
                                        float _1344 = exp2(_1343);
                                        float _1345 = _1336 / _1344;
                                        float _1346 = _1345 + 0.8799999952316284f;
                                        _1348 = _1346;
                                      } else {
                                        _1348 = _1303;
                                      }
                                      float _1349 = _1298 * _1318;
                                      float _1350 = _1288 - _1349;
                                      float _1351 = _1298 * _1333;
                                      float _1352 = _1288 - _1351;
                                      float _1353 = _1298 * _1348;
                                      float _1354 = _1288 - _1353;
                                      _1356 = _1350;
                                      _1357 = _1352;
                                      _1358 = _1354;
                                    } while (false);
                                  } while (false);
                                } while (false);
                              } else {
                                _1356 = _1280;
                                _1357 = _1283;
                                _1358 = _1286;
                              }
                            } else {
                              _1356 = _1280;
                              _1357 = _1283;
                              _1358 = _1286;
                            }
                            float _1359 = _1356 * 0.6954522132873535f;
                            float _1360 = mad(0.14067870378494263f, _1357, _1359);
                            float _1361 = mad(0.16386906802654266f, _1358, _1360);
                            float _1362 = _1356 * 0.044794563204050064f;
                            float _1363 = mad(0.8596711158752441f, _1357, _1362);
                            float _1364 = mad(0.0955343171954155f, _1358, _1363);
                            float _1365 = _1356 * -0.005525882821530104f;
                            float _1366 = mad(0.004025210160762072f, _1357, _1365);
                            float _1367 = mad(1.0015007257461548f, _1358, _1366);
                            float _1368 = _1361 - _1271;
                            float _1369 = _1364 - _1274;
                            float _1370 = _1367 - _1277;
                            float _1371 = _1368 * cb0_012w;
                            float _1372 = _1369 * cb0_012w;
                            float _1373 = _1370 * cb0_012w;
                            float _1374 = _1371 + _1271;
                            float _1375 = _1372 + _1274;
                            float _1376 = _1373 + _1277;
                            float _1377 = min(_1374, _1375);
                            float _1378 = min(_1377, _1376);
                            float _1379 = max(_1374, _1375);
                            float _1380 = max(_1379, _1376);
                            float _1381 = max(_1380, 1.000000013351432e-10f);
                            float _1382 = max(_1378, 1.000000013351432e-10f);
                            float _1383 = _1381 - _1382;
                            float _1384 = max(_1380, 0.009999999776482582f);
                            float _1385 = _1383 / _1384;
                            float _1386 = _1376 - _1375;
                            float _1387 = _1386 * _1376;
                            float _1388 = _1375 - _1374;
                            float _1389 = _1388 * _1375;
                            float _1390 = _1387 + _1389;
                            float _1391 = _1374 - _1376;
                            float _1392 = _1391 * _1374;
                            float _1393 = _1390 + _1392;
                            float _1394 = sqrt(_1393);
                            float _1395 = _1394 * 1.75f;
                            float _1396 = _1375 + _1374;
                            float _1397 = _1396 + _1376;
                            float _1398 = _1397 + _1395;
                            float _1399 = _1398 * 0.3333333432674408f;
                            float _1400 = _1385 + -0.4000000059604645f;
                            float _1401 = _1400 * 5.0f;
                            float _1402 = _1400 * 2.5f;
                            float _1403 = abs(_1402);
                            float _1404 = 1.0f - _1403;
                            float _1405 = max(_1404, 0.0f);
                            bool _1406 = (_1401 > 0.0f);
                            bool _1407 = (_1401 < 0.0f);
                            int _1408 = (int)(uint)(_1406);
                            int _1409 = (int)(uint)(_1407);
                            int _1410 = _1408 - _1409;
                            float _1411 = float((int)(_1410));
                            float _1412 = _1405 * _1405;
                            float _1413 = 1.0f - _1412;
                            float _1414 = _1411 * _1413;
                            float _1415 = _1414 + 1.0f;
                            float _1416 = _1415 * 0.02500000037252903f;
                            bool _1417 = !(_1399 <= 0.0533333346247673f);
                            do {
                              if (_1417) {
                                bool _1419 = !(_1399 >= 0.1599999964237213f);
                                if (_1419) {
                                  float _1421 = 0.23999999463558197f / _1398;
                                  float _1422 = _1421 + -0.5f;
                                  float _1423 = _1422 * _1416;
                                  _1425 = _1423;
                                } else {
                                  _1425 = 0.0f;
                                }
                              } else {
                                _1425 = _1416;
                              }
                              float _1426 = _1425 + 1.0f;
                              float _1427 = _1426 * _1374;
                              float _1428 = _1426 * _1375;
                              float _1429 = _1426 * _1376;
                              bool _1430 = (_1427 == _1428);
                              bool _1431 = (_1428 == _1429);
                              bool _1432 = _1430 && _1431;
                              do {
                                if (!_1432) {
                                  float _1434 = _1427 * 2.0f;
                                  float _1435 = _1434 - _1428;
                                  float _1436 = _1435 - _1429;
                                  float _1437 = _1375 - _1376;
                                  float _1438 = _1437 * 1.7320507764816284f;
                                  float _1439 = _1438 * _1426;
                                  float _1440 = _1439 / _1436;
                                  float _1441 = atan(_1440);
                                  float _1442 = _1441 + 3.1415927410125732f;
                                  float _1443 = _1441 + -3.1415927410125732f;
                                  bool _1444 = (_1436 < 0.0f);
                                  bool _1445 = (_1436 == 0.0f);
                                  bool _1446 = (_1439 >= 0.0f);
                                  bool _1447 = (_1439 < 0.0f);
                                  bool _1448 = _1446 && _1444;
                                  float _1449 = select(_1448, _1442, _1441);
                                  bool _1450 = _1447 && _1444;
                                  float _1451 = select(_1450, _1443, _1449);
                                  bool _1452 = _1447 && _1445;
                                  bool _1453 = _1446 && _1445;
                                  float _1454 = _1451 * 57.2957763671875f;
                                  float _1455 = select(_1452, -90.0f, _1454);
                                  float _1456 = select(_1453, 90.0f, _1455);
                                  _1458 = _1456;
                                } else {
                                  _1458 = 0.0f;
                                }
                                bool _1459 = (_1458 < 0.0f);
                                float _1460 = _1458 + 360.0f;
                                float _1461 = select(_1459, _1460, _1458);
                                float _1462 = max(_1461, 0.0f);
                                float _1463 = min(_1462, 360.0f);
                                bool _1464 = (_1463 < -180.0f);
                                do {
                                  if (_1464) {
                                    float _1466 = _1463 + 360.0f;
                                    _1472 = _1466;
                                  } else {
                                    bool _1468 = (_1463 > 180.0f);
                                    if (_1468) {
                                      float _1470 = _1463 + -360.0f;
                                      _1472 = _1470;
                                    } else {
                                      _1472 = _1463;
                                    }
                                  }
                                  bool _1473 = (_1472 > -67.5f);
                                  bool _1474 = (_1472 < 67.5f);
                                  bool _1475 = _1473 && _1474;
                                  do {
                                    if (_1475) {
                                      float _1477 = _1472 + 67.5f;
                                      float _1478 = _1477 * 0.029629629105329514f;
                                      int _1479 = int(_1478);
                                      float _1480 = float((int)(_1479));
                                      float _1481 = _1478 - _1480;
                                      float _1482 = _1481 * _1481;
                                      float _1483 = _1482 * _1481;
                                      bool _1484 = (_1479 == 3);
                                      if (_1484) {
                                        float _1486 = _1483 * 0.1666666716337204f;
                                        float _1487 = _1482 * 0.5f;
                                        float _1488 = _1481 * 0.5f;
                                        float _1489 = 0.1666666716337204f - _1488;
                                        float _1490 = _1489 + _1487;
                                        float _1491 = _1490 - _1486;
                                        _1511 = _1491;
                                      } else {
                                        bool _1493 = (_1479 == 2);
                                        if (_1493) {
                                          float _1495 = _1483 * 0.5f;
                                          float _1496 = 0.6666666865348816f - _1482;
                                          float _1497 = _1496 + _1495;
                                          _1511 = _1497;
                                        } else {
                                          bool _1499 = (_1479 == 1);
                                          if (_1499) {
                                            float _1501 = _1483 * -0.5f;
                                            float _1502 = _1482 + _1481;
                                            float _1503 = _1502 * 0.5f;
                                            float _1504 = _1501 + 0.1666666716337204f;
                                            float _1505 = _1504 + _1503;
                                            _1511 = _1505;
                                          } else {
                                            bool _1507 = (_1479 == 0);
                                            float _1508 = _1483 * 0.1666666716337204f;
                                            float _1509 = select(_1507, _1508, 0.0f);
                                            _1511 = _1509;
                                          }
                                        }
                                      }
                                    } else {
                                      _1511 = 0.0f;
                                    }
                                    float _1512 = 0.029999999329447746f - _1427;
                                    float _1513 = _1385 * 0.27000001072883606f;
                                    float _1514 = _1513 * _1512;
                                    float _1515 = _1514 * _1511;
                                    float _1516 = _1515 + _1427;
                                    float _1517 = max(_1516, 0.0f);
                                    float _1518 = max(_1428, 0.0f);
                                    float _1519 = max(_1429, 0.0f);
                                    float _1520 = min(_1517, 65535.0f);
                                    float _1521 = min(_1518, 65535.0f);
                                    float _1522 = min(_1519, 65535.0f);
                                    float _1523 = _1520 * 1.4514392614364624f;
                                    float _1524 = mad(-0.2365107536315918f, _1521, _1523);
                                    float _1525 = mad(-0.21492856740951538f, _1522, _1524);
                                    float _1526 = _1520 * -0.07655377686023712f;
                                    float _1527 = mad(1.17622971534729f, _1521, _1526);
                                    float _1528 = mad(-0.09967592358589172f, _1522, _1527);
                                    float _1529 = _1520 * 0.008316148072481155f;
                                    float _1530 = mad(-0.006032449658960104f, _1521, _1529);
                                    float _1531 = mad(0.9977163076400757f, _1522, _1530);
                                    float _1532 = max(_1525, 0.0f);
                                    float _1533 = max(_1528, 0.0f);
                                    float _1534 = max(_1531, 0.0f);
                                    float _1535 = min(_1532, 65504.0f);
                                    float _1536 = min(_1533, 65504.0f);
                                    float _1537 = min(_1534, 65504.0f);
                                    float _1538 = dot(float3(_1535, _1536, _1537), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                                    float _1539 = _1535 - _1538;
                                    float _1540 = _1536 - _1538;
                                    float _1541 = _1537 - _1538;
                                    float _1542 = _1539 * 0.9599999785423279f;
                                    float _1543 = _1540 * 0.9599999785423279f;
                                    float _1544 = _1541 * 0.9599999785423279f;
                                    float _1545 = _1542 + _1538;
                                    float _1546 = _1543 + _1538;
                                    float _1547 = _1544 + _1538;
                                    _16[0] = cb0_010x;
                                    _16[1] = cb0_010y;
                                    _16[2] = cb0_010z;
                                    _16[3] = cb0_010w;
                                    _16[4] = cb0_012x;
                                    _16[5] = cb0_012x;
                                    _17[0] = cb0_011x;
                                    _17[1] = cb0_011y;
                                    _17[2] = cb0_011z;
                                    _17[3] = cb0_011w;
                                    _17[4] = cb0_012y;
                                    _17[5] = cb0_012y;
                                    float _1560 = max(_1545, 1.000000013351432e-10f);
                                    float _1561 = log2(_1560);
                                    float _1562 = _1561 * 0.3010300099849701f;
                                    float _1563 = log2(cb0_008x);
                                    float _1564 = _1563 * 0.3010300099849701f;
                                    bool _1565 = !(_1562 <= _1564);
                                    do {
                                      if (!_1565) {
                                        float _1567 = log2(cb0_008y);
                                        float _1568 = _1567 * 0.3010300099849701f;
                                        _1633 = _1568;
                                      } else {
                                        bool _1570 = (_1562 > _1564);
                                        float _1571 = log2(cb0_009x);
                                        float _1572 = _1571 * 0.3010300099849701f;
                                        bool _1573 = (_1562 < _1572);
                                        bool _1574 = _1570 && _1573;
                                        if (_1574) {
                                          float _1576 = _1561 - _1563;
                                          float _1577 = _1576 * 0.9030900001525879f;
                                          float _1578 = _1571 - _1563;
                                          float _1579 = _1578 * 0.3010300099849701f;
                                          float _1580 = _1577 / _1579;
                                          int _1581 = int(_1580);
                                          float _1582 = float((int)(_1581));
                                          float _1583 = _1580 - _1582;
                                          float _1585 = _16[_1581];
                                          int _1586 = _1581 + 1;
                                          float _1588 = _16[_1586];
                                          int _1589 = _1581 + 2;
                                          float _1591 = _16[_1589];
                                          float _1592 = _1583 * _1583;
                                          float _1593 = _1585 * 0.5f;
                                          float _1594 = mad(_1588, -1.0f, _1593);
                                          float _1595 = mad(_1591, 0.5f, _1594);
                                          float _1596 = _1588 - _1585;
                                          float _1597 = mad(_1588, 0.5f, _1593);
                                          float _1598 = dot(float3(_1592, _1583, 1.0f), float3(_1595, _1596, _1597));
                                          _1633 = _1598;
                                        } else {
                                          bool _1600 = !(_1562 >= _1572);
                                          do {
                                            if (!_1600) {
                                              float _1602 = log2(cb0_008z);
                                              float _1603 = _1602 * 0.3010300099849701f;
                                              bool _1604 = (_1562 < _1603);
                                              if (_1604) {
                                                float _1606 = _1561 - _1571;
                                                float _1607 = _1606 * 0.9030900001525879f;
                                                float _1608 = _1602 - _1571;
                                                float _1609 = _1608 * 0.3010300099849701f;
                                                float _1610 = _1607 / _1609;
                                                int _1611 = int(_1610);
                                                float _1612 = float((int)(_1611));
                                                float _1613 = _1610 - _1612;
                                                float _1615 = _17[_1611];
                                                int _1616 = _1611 + 1;
                                                float _1618 = _17[_1616];
                                                int _1619 = _1611 + 2;
                                                float _1621 = _17[_1619];
                                                float _1622 = _1613 * _1613;
                                                float _1623 = _1615 * 0.5f;
                                                float _1624 = mad(_1618, -1.0f, _1623);
                                                float _1625 = mad(_1621, 0.5f, _1624);
                                                float _1626 = _1618 - _1615;
                                                float _1627 = mad(_1618, 0.5f, _1623);
                                                float _1628 = dot(float3(_1622, _1613, 1.0f), float3(_1625, _1626, _1627));
                                                _1633 = _1628;
                                                break;
                                              }
                                            }
                                            float _1630 = log2(cb0_008w);
                                            float _1631 = _1630 * 0.3010300099849701f;
                                            _1633 = _1631;
                                          } while (false);
                                        }
                                      }
                                      float _1634 = _1633 * 3.321928024291992f;
                                      float _1635 = exp2(_1634);
                                      _18[0] = cb0_011x;
                                      _18[1] = cb0_011y;
                                      _18[2] = cb0_011z;
                                      _18[3] = cb0_011w;
                                      _18[4] = cb0_012y;
                                      _18[5] = cb0_012y;
                                      float _1642 = max(_1546, 1.000000013351432e-10f);
                                      float _1643 = log2(_1642);
                                      float _1644 = _1643 * 0.3010300099849701f;
                                      bool _1645 = !(_1644 <= _1564);
                                      do {
                                        if (!_1645) {
                                          float _1647 = log2(cb0_008y);
                                          float _1648 = _1647 * 0.3010300099849701f;
                                          _1713 = _1648;
                                        } else {
                                          bool _1650 = (_1644 > _1564);
                                          float _1651 = log2(cb0_009x);
                                          float _1652 = _1651 * 0.3010300099849701f;
                                          bool _1653 = (_1644 < _1652);
                                          bool _1654 = _1650 && _1653;
                                          if (_1654) {
                                            float _1656 = _1643 - _1563;
                                            float _1657 = _1656 * 0.9030900001525879f;
                                            float _1658 = _1651 - _1563;
                                            float _1659 = _1658 * 0.3010300099849701f;
                                            float _1660 = _1657 / _1659;
                                            int _1661 = int(_1660);
                                            float _1662 = float((int)(_1661));
                                            float _1663 = _1660 - _1662;
                                            float _1665 = _8[_1661];
                                            int _1666 = _1661 + 1;
                                            float _1668 = _8[_1666];
                                            int _1669 = _1661 + 2;
                                            float _1671 = _8[_1669];
                                            float _1672 = _1663 * _1663;
                                            float _1673 = _1665 * 0.5f;
                                            float _1674 = mad(_1668, -1.0f, _1673);
                                            float _1675 = mad(_1671, 0.5f, _1674);
                                            float _1676 = _1668 - _1665;
                                            float _1677 = mad(_1668, 0.5f, _1673);
                                            float _1678 = dot(float3(_1672, _1663, 1.0f), float3(_1675, _1676, _1677));
                                            _1713 = _1678;
                                          } else {
                                            bool _1680 = !(_1644 >= _1652);
                                            do {
                                              if (!_1680) {
                                                float _1682 = log2(cb0_008z);
                                                float _1683 = _1682 * 0.3010300099849701f;
                                                bool _1684 = (_1644 < _1683);
                                                if (_1684) {
                                                  float _1686 = _1643 - _1651;
                                                  float _1687 = _1686 * 0.9030900001525879f;
                                                  float _1688 = _1682 - _1651;
                                                  float _1689 = _1688 * 0.3010300099849701f;
                                                  float _1690 = _1687 / _1689;
                                                  int _1691 = int(_1690);
                                                  float _1692 = float((int)(_1691));
                                                  float _1693 = _1690 - _1692;
                                                  float _1695 = _18[_1691];
                                                  int _1696 = _1691 + 1;
                                                  float _1698 = _18[_1696];
                                                  int _1699 = _1691 + 2;
                                                  float _1701 = _18[_1699];
                                                  float _1702 = _1693 * _1693;
                                                  float _1703 = _1695 * 0.5f;
                                                  float _1704 = mad(_1698, -1.0f, _1703);
                                                  float _1705 = mad(_1701, 0.5f, _1704);
                                                  float _1706 = _1698 - _1695;
                                                  float _1707 = mad(_1698, 0.5f, _1703);
                                                  float _1708 = dot(float3(_1702, _1693, 1.0f), float3(_1705, _1706, _1707));
                                                  _1713 = _1708;
                                                  break;
                                                }
                                              }
                                              float _1710 = log2(cb0_008w);
                                              float _1711 = _1710 * 0.3010300099849701f;
                                              _1713 = _1711;
                                            } while (false);
                                          }
                                        }
                                        float _1714 = _1713 * 3.321928024291992f;
                                        float _1715 = exp2(_1714);
                                        float _1716 = max(_1547, 1.000000013351432e-10f);
                                        float _1717 = log2(_1716);
                                        float _1718 = _1717 * 0.3010300099849701f;
                                        bool _1719 = !(_1718 <= _1564);
                                        do {
                                          if (!_1719) {
                                            float _1721 = log2(cb0_008y);
                                            float _1722 = _1721 * 0.3010300099849701f;
                                            _1787 = _1722;
                                          } else {
                                            bool _1724 = (_1718 > _1564);
                                            float _1725 = log2(cb0_009x);
                                            float _1726 = _1725 * 0.3010300099849701f;
                                            bool _1727 = (_1718 < _1726);
                                            bool _1728 = _1724 && _1727;
                                            if (_1728) {
                                              float _1730 = _1717 - _1563;
                                              float _1731 = _1730 * 0.9030900001525879f;
                                              float _1732 = _1725 - _1563;
                                              float _1733 = _1732 * 0.3010300099849701f;
                                              float _1734 = _1731 / _1733;
                                              int _1735 = int(_1734);
                                              float _1736 = float((int)(_1735));
                                              float _1737 = _1734 - _1736;
                                              float _1739 = _8[_1735];
                                              int _1740 = _1735 + 1;
                                              float _1742 = _8[_1740];
                                              int _1743 = _1735 + 2;
                                              float _1745 = _8[_1743];
                                              float _1746 = _1737 * _1737;
                                              float _1747 = _1739 * 0.5f;
                                              float _1748 = mad(_1742, -1.0f, _1747);
                                              float _1749 = mad(_1745, 0.5f, _1748);
                                              float _1750 = _1742 - _1739;
                                              float _1751 = mad(_1742, 0.5f, _1747);
                                              float _1752 = dot(float3(_1746, _1737, 1.0f), float3(_1749, _1750, _1751));
                                              _1787 = _1752;
                                            } else {
                                              bool _1754 = !(_1718 >= _1726);
                                              do {
                                                if (!_1754) {
                                                  float _1756 = log2(cb0_008z);
                                                  float _1757 = _1756 * 0.3010300099849701f;
                                                  bool _1758 = (_1718 < _1757);
                                                  if (_1758) {
                                                    float _1760 = _1717 - _1725;
                                                    float _1761 = _1760 * 0.9030900001525879f;
                                                    float _1762 = _1756 - _1725;
                                                    float _1763 = _1762 * 0.3010300099849701f;
                                                    float _1764 = _1761 / _1763;
                                                    int _1765 = int(_1764);
                                                    float _1766 = float((int)(_1765));
                                                    float _1767 = _1764 - _1766;
                                                    float _1769 = _9[_1765];
                                                    int _1770 = _1765 + 1;
                                                    float _1772 = _9[_1770];
                                                    int _1773 = _1765 + 2;
                                                    float _1775 = _9[_1773];
                                                    float _1776 = _1767 * _1767;
                                                    float _1777 = _1769 * 0.5f;
                                                    float _1778 = mad(_1772, -1.0f, _1777);
                                                    float _1779 = mad(_1775, 0.5f, _1778);
                                                    float _1780 = _1772 - _1769;
                                                    float _1781 = mad(_1772, 0.5f, _1777);
                                                    float _1782 = dot(float3(_1776, _1767, 1.0f), float3(_1779, _1780, _1781));
                                                    _1787 = _1782;
                                                    break;
                                                  }
                                                }
                                                float _1784 = log2(cb0_008w);
                                                float _1785 = _1784 * 0.3010300099849701f;
                                                _1787 = _1785;
                                              } while (false);
                                            }
                                          }
                                          float _1788 = _1787 * 3.321928024291992f;
                                          float _1789 = exp2(_1788);
                                          float _1790 = _1635 - cb0_008y;
                                          float _1791 = cb0_008w - cb0_008y;
                                          float _1792 = _1790 / _1791;
                                          float _1793 = _1715 - cb0_008y;
                                          float _1794 = _1793 / _1791;
                                          float _1795 = _1789 - cb0_008y;
                                          float _1796 = _1795 / _1791;
                                          float _1797 = _1792 * 0.6624541878700256f;
                                          float _1798 = mad(0.13400420546531677f, _1794, _1797);
                                          float _1799 = mad(0.15618768334388733f, _1796, _1798);
                                          float _1800 = _1792 * 0.2722287178039551f;
                                          float _1801 = mad(0.6740817427635193f, _1794, _1800);
                                          float _1802 = mad(0.053689517080783844f, _1796, _1801);
                                          float _1803 = _1792 * -0.005574649665504694f;
                                          float _1804 = mad(0.00406073359772563f, _1794, _1803);
                                          float _1805 = mad(1.0103391408920288f, _1796, _1804);
                                          float _1806 = _1799 * 1.6410233974456787f;
                                          float _1807 = mad(-0.32480329275131226f, _1802, _1806);
                                          float _1808 = mad(-0.23642469942569733f, _1805, _1807);
                                          float _1809 = _1799 * -0.663662850856781f;
                                          float _1810 = mad(1.6153316497802734f, _1802, _1809);
                                          float _1811 = mad(0.016756348311901093f, _1805, _1810);
                                          float _1812 = _1799 * 0.011721894145011902f;
                                          float _1813 = mad(-0.008284442126750946f, _1802, _1812);
                                          float _1814 = mad(0.9883948564529419f, _1805, _1813);
                                          float _1815 = max(_1808, 0.0f);
                                          float _1816 = max(_1811, 0.0f);
                                          float _1817 = max(_1814, 0.0f);
                                          float _1818 = min(_1815, 1.0f);
                                          float _1819 = min(_1816, 1.0f);
                                          float _1820 = min(_1817, 1.0f);
                                          float _1821 = _1818 * 0.6624541878700256f;
                                          float _1822 = mad(0.13400420546531677f, _1819, _1821);
                                          float _1823 = mad(0.15618768334388733f, _1820, _1822);
                                          float _1824 = _1818 * 0.2722287178039551f;
                                          float _1825 = mad(0.6740817427635193f, _1819, _1824);
                                          float _1826 = mad(0.053689517080783844f, _1820, _1825);
                                          float _1827 = _1818 * -0.005574649665504694f;
                                          float _1828 = mad(0.00406073359772563f, _1819, _1827);
                                          float _1829 = mad(1.0103391408920288f, _1820, _1828);
                                          float _1830 = _1823 * 1.6410233974456787f;
                                          float _1831 = mad(-0.32480329275131226f, _1826, _1830);
                                          float _1832 = mad(-0.23642469942569733f, _1829, _1831);
                                          float _1833 = _1823 * -0.663662850856781f;
                                          float _1834 = mad(1.6153316497802734f, _1826, _1833);
                                          float _1835 = mad(0.016756348311901093f, _1829, _1834);
                                          float _1836 = _1823 * 0.011721894145011902f;
                                          float _1837 = mad(-0.008284442126750946f, _1826, _1836);
                                          float _1838 = mad(0.9883948564529419f, _1829, _1837);
                                          float _1839 = max(_1832, 0.0f);
                                          float _1840 = max(_1835, 0.0f);
                                          float _1841 = max(_1838, 0.0f);
                                          float _1842 = min(_1839, 65535.0f);
                                          float _1843 = min(_1840, 65535.0f);
                                          float _1844 = min(_1841, 65535.0f);
                                          float _1845 = _1842 * cb0_008w;
                                          float _1846 = _1843 * cb0_008w;
                                          float _1847 = _1844 * cb0_008w;
                                          float _1848 = max(_1845, 0.0f);
                                          float _1849 = max(_1846, 0.0f);
                                          float _1850 = max(_1847, 0.0f);
                                          float _1851 = min(_1848, 65535.0f);
                                          float _1852 = min(_1849, 65535.0f);
                                          float _1853 = min(_1850, 65535.0f);
                                          float _1854 = _1851 * _50;
                                          float _1855 = mad(_51, _1852, _1854);
                                          float _1856 = mad(_52, _1853, _1855);
                                          float _1857 = _1851 * _53;
                                          float _1858 = mad(_54, _1852, _1857);
                                          float _1859 = mad(_55, _1853, _1858);
                                          float _1860 = _1851 * _56;
                                          float _1861 = mad(_57, _1852, _1860);
                                          float _1862 = mad(_58, _1853, _1861);
                                          float _1863 = _1856 * 9.999999747378752e-05f;
                                          float _1864 = _1859 * 9.999999747378752e-05f;
                                          float _1865 = _1862 * 9.999999747378752e-05f;
                                          float _1866 = log2(_1863);
                                          float _1867 = log2(_1864);
                                          float _1868 = log2(_1865);
                                          float _1869 = _1866 * 0.1593017578125f;
                                          float _1870 = _1867 * 0.1593017578125f;
                                          float _1871 = _1868 * 0.1593017578125f;
                                          float _1872 = exp2(_1869);
                                          float _1873 = exp2(_1870);
                                          float _1874 = exp2(_1871);
                                          float _1875 = _1872 * 18.8515625f;
                                          float _1876 = _1873 * 18.8515625f;
                                          float _1877 = _1874 * 18.8515625f;
                                          float _1878 = _1875 + 0.8359375f;
                                          float _1879 = _1876 + 0.8359375f;
                                          float _1880 = _1877 + 0.8359375f;
                                          float _1881 = _1872 * 18.6875f;
                                          float _1882 = _1873 * 18.6875f;
                                          float _1883 = _1874 * 18.6875f;
                                          float _1884 = _1881 + 1.0f;
                                          float _1885 = _1882 + 1.0f;
                                          float _1886 = _1883 + 1.0f;
                                          float _1887 = 1.0f / _1884;
                                          float _1888 = 1.0f / _1885;
                                          float _1889 = 1.0f / _1886;
                                          float _1890 = _1887 * _1878;
                                          float _1891 = _1888 * _1879;
                                          float _1892 = _1889 * _1880;
                                          float _1893 = log2(_1890);
                                          float _1894 = log2(_1891);
                                          float _1895 = log2(_1892);
                                          float _1896 = _1893 * 78.84375f;
                                          float _1897 = _1894 * 78.84375f;
                                          float _1898 = _1895 * 78.84375f;
                                          float _1899 = exp2(_1896);
                                          float _1900 = exp2(_1897);
                                          float _1901 = exp2(_1898);
                                          _2678 = _1899;
                                          _2679 = _1900;
                                          _2680 = _1901;
                                        } while (false);
                                      } while (false);
                                    } while (false);
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } while (false);
                        } else {
                          uint _1903 = (int)(cb0_044w) + -5u;
                          bool _1904 = ((uint)_1903 < (uint)2);
                          if (_1904) {
                            float _1940 = cb0_012z * _1085;
                            float _1941 = cb0_012z * _1086;
                            float _1942 = cb0_012z * _1087;
                            float _1943 = (WorkingColorSpace_256[0].x) * _1940;
                            float _1944 = mad((WorkingColorSpace_256[0].y), _1941, _1943);
                            float _1945 = mad((WorkingColorSpace_256[0].z), _1942, _1944);
                            float _1946 = (WorkingColorSpace_256[1].x) * _1940;
                            float _1947 = mad((WorkingColorSpace_256[1].y), _1941, _1946);
                            float _1948 = mad((WorkingColorSpace_256[1].z), _1942, _1947);
                            float _1949 = (WorkingColorSpace_256[2].x) * _1940;
                            float _1950 = mad((WorkingColorSpace_256[2].y), _1941, _1949);
                            float _1951 = mad((WorkingColorSpace_256[2].z), _1942, _1950);
                            float _1952 = _1945 * 1.4514392614364624f;
                            float _1953 = mad(-0.2365107536315918f, _1948, _1952);
                            float _1954 = mad(-0.21492856740951538f, _1951, _1953);
                            float _1955 = _1945 * -0.07655377686023712f;
                            float _1956 = mad(1.17622971534729f, _1948, _1955);
                            float _1957 = mad(-0.09967592358589172f, _1951, _1956);
                            float _1958 = _1945 * 0.008316148072481155f;
                            float _1959 = mad(-0.006032449658960104f, _1948, _1958);
                            float _1960 = mad(0.9977163076400757f, _1951, _1959);
                            float _1961 = max(_1957, _1960);
                            float _1962 = max(_1954, _1961);
                            bool _1963 = (_1962 < 1.000000013351432e-10f);
                            do {
                              if (!_1963) {
                                bool _1965 = (_1945 < 0.0f);
                                bool _1966 = (_1948 < 0.0f);
                                bool _1967 = (_1951 < 0.0f);
                                bool _1968 = _1965 || _1966;
                                bool _1969 = _1968 || _1967;
                                if (!_1969) {
                                  float _1971 = _1962 - _1954;
                                  float _1972 = abs(_1962);
                                  float _1973 = _1971 / _1972;
                                  float _1974 = _1962 - _1957;
                                  float _1975 = _1974 / _1972;
                                  float _1976 = _1962 - _1960;
                                  float _1977 = _1976 / _1972;
                                  bool _1978 = (_1973 < 0.8149999976158142f);
                                  do {
                                    if (!_1978) {
                                      float _1980 = _1973 + -0.8149999976158142f;
                                      float _1981 = _1980 * 3.0552830696105957f;
                                      float _1982 = log2(_1981);
                                      float _1983 = _1982 * 1.2000000476837158f;
                                      float _1984 = exp2(_1983);
                                      float _1985 = _1984 + 1.0f;
                                      float _1986 = log2(_1985);
                                      float _1987 = _1986 * 0.8333333134651184f;
                                      float _1988 = exp2(_1987);
                                      float _1989 = _1980 / _1988;
                                      float _1990 = _1989 + 0.8149999976158142f;
                                      _1992 = _1990;
                                    } else {
                                      _1992 = _1973;
                                    }
                                    bool _1993 = (_1975 < 0.8029999732971191f);
                                    do {
                                      if (!_1993) {
                                        float _1995 = _1975 + -0.8029999732971191f;
                                        float _1996 = _1995 * 3.4972610473632812f;
                                        float _1997 = log2(_1996);
                                        float _1998 = _1997 * 1.2000000476837158f;
                                        float _1999 = exp2(_1998);
                                        float _2000 = _1999 + 1.0f;
                                        float _2001 = log2(_2000);
                                        float _2002 = _2001 * 0.8333333134651184f;
                                        float _2003 = exp2(_2002);
                                        float _2004 = _1995 / _2003;
                                        float _2005 = _2004 + 0.8029999732971191f;
                                        _2007 = _2005;
                                      } else {
                                        _2007 = _1975;
                                      }
                                      bool _2008 = (_1977 < 0.8799999952316284f);
                                      do {
                                        if (!_2008) {
                                          float _2010 = _1977 + -0.8799999952316284f;
                                          float _2011 = _2010 * 6.810994625091553f;
                                          float _2012 = log2(_2011);
                                          float _2013 = _2012 * 1.2000000476837158f;
                                          float _2014 = exp2(_2013);
                                          float _2015 = _2014 + 1.0f;
                                          float _2016 = log2(_2015);
                                          float _2017 = _2016 * 0.8333333134651184f;
                                          float _2018 = exp2(_2017);
                                          float _2019 = _2010 / _2018;
                                          float _2020 = _2019 + 0.8799999952316284f;
                                          _2022 = _2020;
                                        } else {
                                          _2022 = _1977;
                                        }
                                        float _2023 = _1972 * _1992;
                                        float _2024 = _1962 - _2023;
                                        float _2025 = _1972 * _2007;
                                        float _2026 = _1962 - _2025;
                                        float _2027 = _1972 * _2022;
                                        float _2028 = _1962 - _2027;
                                        _2030 = _2024;
                                        _2031 = _2026;
                                        _2032 = _2028;
                                      } while (false);
                                    } while (false);
                                  } while (false);
                                } else {
                                  _2030 = _1954;
                                  _2031 = _1957;
                                  _2032 = _1960;
                                }
                              } else {
                                _2030 = _1954;
                                _2031 = _1957;
                                _2032 = _1960;
                              }
                              float _2033 = _2030 * 0.6954522132873535f;
                              float _2034 = mad(0.14067870378494263f, _2031, _2033);
                              float _2035 = mad(0.16386906802654266f, _2032, _2034);
                              float _2036 = _2030 * 0.044794563204050064f;
                              float _2037 = mad(0.8596711158752441f, _2031, _2036);
                              float _2038 = mad(0.0955343171954155f, _2032, _2037);
                              float _2039 = _2030 * -0.005525882821530104f;
                              float _2040 = mad(0.004025210160762072f, _2031, _2039);
                              float _2041 = mad(1.0015007257461548f, _2032, _2040);
                              float _2042 = _2035 - _1945;
                              float _2043 = _2038 - _1948;
                              float _2044 = _2041 - _1951;
                              float _2045 = _2042 * cb0_012w;
                              float _2046 = _2043 * cb0_012w;
                              float _2047 = _2044 * cb0_012w;
                              float _2048 = _2045 + _1945;
                              float _2049 = _2046 + _1948;
                              float _2050 = _2047 + _1951;
                              float _2051 = min(_2048, _2049);
                              float _2052 = min(_2051, _2050);
                              float _2053 = max(_2048, _2049);
                              float _2054 = max(_2053, _2050);
                              float _2055 = max(_2054, 1.000000013351432e-10f);
                              float _2056 = max(_2052, 1.000000013351432e-10f);
                              float _2057 = _2055 - _2056;
                              float _2058 = max(_2054, 0.009999999776482582f);
                              float _2059 = _2057 / _2058;
                              float _2060 = _2050 - _2049;
                              float _2061 = _2060 * _2050;
                              float _2062 = _2049 - _2048;
                              float _2063 = _2062 * _2049;
                              float _2064 = _2061 + _2063;
                              float _2065 = _2048 - _2050;
                              float _2066 = _2065 * _2048;
                              float _2067 = _2064 + _2066;
                              float _2068 = sqrt(_2067);
                              float _2069 = _2068 * 1.75f;
                              float _2070 = _2049 + _2048;
                              float _2071 = _2070 + _2050;
                              float _2072 = _2071 + _2069;
                              float _2073 = _2072 * 0.3333333432674408f;
                              float _2074 = _2059 + -0.4000000059604645f;
                              float _2075 = _2074 * 5.0f;
                              float _2076 = _2074 * 2.5f;
                              float _2077 = abs(_2076);
                              float _2078 = 1.0f - _2077;
                              float _2079 = max(_2078, 0.0f);
                              bool _2080 = (_2075 > 0.0f);
                              bool _2081 = (_2075 < 0.0f);
                              int _2082 = (int)(uint)(_2080);
                              int _2083 = (int)(uint)(_2081);
                              int _2084 = _2082 - _2083;
                              float _2085 = float((int)(_2084));
                              float _2086 = _2079 * _2079;
                              float _2087 = 1.0f - _2086;
                              float _2088 = _2085 * _2087;
                              float _2089 = _2088 + 1.0f;
                              float _2090 = _2089 * 0.02500000037252903f;
                              bool _2091 = !(_2073 <= 0.0533333346247673f);
                              do {
                                if (_2091) {
                                  bool _2093 = !(_2073 >= 0.1599999964237213f);
                                  if (_2093) {
                                    float _2095 = 0.23999999463558197f / _2072;
                                    float _2096 = _2095 + -0.5f;
                                    float _2097 = _2096 * _2090;
                                    _2099 = _2097;
                                  } else {
                                    _2099 = 0.0f;
                                  }
                                } else {
                                  _2099 = _2090;
                                }
                                float _2100 = _2099 + 1.0f;
                                float _2101 = _2100 * _2048;
                                float _2102 = _2100 * _2049;
                                float _2103 = _2100 * _2050;
                                bool _2104 = (_2101 == _2102);
                                bool _2105 = (_2102 == _2103);
                                bool _2106 = _2104 && _2105;
                                do {
                                  if (!_2106) {
                                    float _2108 = _2101 * 2.0f;
                                    float _2109 = _2108 - _2102;
                                    float _2110 = _2109 - _2103;
                                    float _2111 = _2049 - _2050;
                                    float _2112 = _2111 * 1.7320507764816284f;
                                    float _2113 = _2112 * _2100;
                                    float _2114 = _2113 / _2110;
                                    float _2115 = atan(_2114);
                                    float _2116 = _2115 + 3.1415927410125732f;
                                    float _2117 = _2115 + -3.1415927410125732f;
                                    bool _2118 = (_2110 < 0.0f);
                                    bool _2119 = (_2110 == 0.0f);
                                    bool _2120 = (_2113 >= 0.0f);
                                    bool _2121 = (_2113 < 0.0f);
                                    bool _2122 = _2120 && _2118;
                                    float _2123 = select(_2122, _2116, _2115);
                                    bool _2124 = _2121 && _2118;
                                    float _2125 = select(_2124, _2117, _2123);
                                    bool _2126 = _2121 && _2119;
                                    bool _2127 = _2120 && _2119;
                                    float _2128 = _2125 * 57.2957763671875f;
                                    float _2129 = select(_2126, -90.0f, _2128);
                                    float _2130 = select(_2127, 90.0f, _2129);
                                    _2132 = _2130;
                                  } else {
                                    _2132 = 0.0f;
                                  }
                                  bool _2133 = (_2132 < 0.0f);
                                  float _2134 = _2132 + 360.0f;
                                  float _2135 = select(_2133, _2134, _2132);
                                  float _2136 = max(_2135, 0.0f);
                                  float _2137 = min(_2136, 360.0f);
                                  bool _2138 = (_2137 < -180.0f);
                                  do {
                                    if (_2138) {
                                      float _2140 = _2137 + 360.0f;
                                      _2146 = _2140;
                                    } else {
                                      bool _2142 = (_2137 > 180.0f);
                                      if (_2142) {
                                        float _2144 = _2137 + -360.0f;
                                        _2146 = _2144;
                                      } else {
                                        _2146 = _2137;
                                      }
                                    }
                                    bool _2147 = (_2146 > -67.5f);
                                    bool _2148 = (_2146 < 67.5f);
                                    bool _2149 = _2147 && _2148;
                                    do {
                                      if (_2149) {
                                        float _2151 = _2146 + 67.5f;
                                        float _2152 = _2151 * 0.029629629105329514f;
                                        int _2153 = int(_2152);
                                        float _2154 = float((int)(_2153));
                                        float _2155 = _2152 - _2154;
                                        float _2156 = _2155 * _2155;
                                        float _2157 = _2156 * _2155;
                                        bool _2158 = (_2153 == 3);
                                        if (_2158) {
                                          float _2160 = _2157 * 0.1666666716337204f;
                                          float _2161 = _2156 * 0.5f;
                                          float _2162 = _2155 * 0.5f;
                                          float _2163 = 0.1666666716337204f - _2162;
                                          float _2164 = _2163 + _2161;
                                          float _2165 = _2164 - _2160;
                                          _2185 = _2165;
                                        } else {
                                          bool _2167 = (_2153 == 2);
                                          if (_2167) {
                                            float _2169 = _2157 * 0.5f;
                                            float _2170 = 0.6666666865348816f - _2156;
                                            float _2171 = _2170 + _2169;
                                            _2185 = _2171;
                                          } else {
                                            bool _2173 = (_2153 == 1);
                                            if (_2173) {
                                              float _2175 = _2157 * -0.5f;
                                              float _2176 = _2156 + _2155;
                                              float _2177 = _2176 * 0.5f;
                                              float _2178 = _2175 + 0.1666666716337204f;
                                              float _2179 = _2178 + _2177;
                                              _2185 = _2179;
                                            } else {
                                              bool _2181 = (_2153 == 0);
                                              float _2182 = _2157 * 0.1666666716337204f;
                                              float _2183 = select(_2181, _2182, 0.0f);
                                              _2185 = _2183;
                                            }
                                          }
                                        }
                                      } else {
                                        _2185 = 0.0f;
                                      }
                                      float _2186 = 0.029999999329447746f - _2101;
                                      float _2187 = _2059 * 0.27000001072883606f;
                                      float _2188 = _2187 * _2186;
                                      float _2189 = _2188 * _2185;
                                      float _2190 = _2189 + _2101;
                                      float _2191 = max(_2190, 0.0f);
                                      float _2192 = max(_2102, 0.0f);
                                      float _2193 = max(_2103, 0.0f);
                                      float _2194 = min(_2191, 65535.0f);
                                      float _2195 = min(_2192, 65535.0f);
                                      float _2196 = min(_2193, 65535.0f);
                                      float _2197 = _2194 * 1.4514392614364624f;
                                      float _2198 = mad(-0.2365107536315918f, _2195, _2197);
                                      float _2199 = mad(-0.21492856740951538f, _2196, _2198);
                                      float _2200 = _2194 * -0.07655377686023712f;
                                      float _2201 = mad(1.17622971534729f, _2195, _2200);
                                      float _2202 = mad(-0.09967592358589172f, _2196, _2201);
                                      float _2203 = _2194 * 0.008316148072481155f;
                                      float _2204 = mad(-0.006032449658960104f, _2195, _2203);
                                      float _2205 = mad(0.9977163076400757f, _2196, _2204);
                                      float _2206 = max(_2199, 0.0f);
                                      float _2207 = max(_2202, 0.0f);
                                      float _2208 = max(_2205, 0.0f);
                                      float _2209 = min(_2206, 65504.0f);
                                      float _2210 = min(_2207, 65504.0f);
                                      float _2211 = min(_2208, 65504.0f);
                                      float _2212 = dot(float3(_2209, _2210, _2211), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                                      float _2213 = _2209 - _2212;
                                      float _2214 = _2210 - _2212;
                                      float _2215 = _2211 - _2212;
                                      float _2216 = _2213 * 0.9599999785423279f;
                                      float _2217 = _2214 * 0.9599999785423279f;
                                      float _2218 = _2215 * 0.9599999785423279f;
                                      float _2219 = _2216 + _2212;
                                      float _2220 = _2217 + _2212;
                                      float _2221 = _2218 + _2212;
                                      _14[0] = cb0_010x;
                                      _14[1] = cb0_010y;
                                      _14[2] = cb0_010z;
                                      _14[3] = cb0_010w;
                                      _14[4] = cb0_012x;
                                      _14[5] = cb0_012x;
                                      _15[0] = cb0_011x;
                                      _15[1] = cb0_011y;
                                      _15[2] = cb0_011z;
                                      _15[3] = cb0_011w;
                                      _15[4] = cb0_012y;
                                      _15[5] = cb0_012y;
                                      float _2234 = max(_2219, 1.000000013351432e-10f);
                                      float _2235 = log2(_2234);
                                      float _2236 = _2235 * 0.3010300099849701f;
                                      float _2237 = log2(cb0_008x);
                                      float _2238 = _2237 * 0.3010300099849701f;
                                      bool _2239 = !(_2236 <= _2238);
                                      do {
                                        if (!_2239) {
                                          float _2241 = log2(cb0_008y);
                                          float _2242 = _2241 * 0.3010300099849701f;
                                          _2307 = _2242;
                                        } else {
                                          bool _2244 = (_2236 > _2238);
                                          float _2245 = log2(cb0_009x);
                                          float _2246 = _2245 * 0.3010300099849701f;
                                          bool _2247 = (_2236 < _2246);
                                          bool _2248 = _2244 && _2247;
                                          if (_2248) {
                                            float _2250 = _2235 - _2237;
                                            float _2251 = _2250 * 0.9030900001525879f;
                                            float _2252 = _2245 - _2237;
                                            float _2253 = _2252 * 0.3010300099849701f;
                                            float _2254 = _2251 / _2253;
                                            int _2255 = int(_2254);
                                            float _2256 = float((int)(_2255));
                                            float _2257 = _2254 - _2256;
                                            float _2259 = _14[_2255];
                                            int _2260 = _2255 + 1;
                                            float _2262 = _14[_2260];
                                            int _2263 = _2255 + 2;
                                            float _2265 = _14[_2263];
                                            float _2266 = _2257 * _2257;
                                            float _2267 = _2259 * 0.5f;
                                            float _2268 = mad(_2262, -1.0f, _2267);
                                            float _2269 = mad(_2265, 0.5f, _2268);
                                            float _2270 = _2262 - _2259;
                                            float _2271 = mad(_2262, 0.5f, _2267);
                                            float _2272 = dot(float3(_2266, _2257, 1.0f), float3(_2269, _2270, _2271));
                                            _2307 = _2272;
                                          } else {
                                            bool _2274 = !(_2236 >= _2246);
                                            do {
                                              if (!_2274) {
                                                float _2276 = log2(cb0_008z);
                                                float _2277 = _2276 * 0.3010300099849701f;
                                                bool _2278 = (_2236 < _2277);
                                                if (_2278) {
                                                  float _2280 = _2235 - _2245;
                                                  float _2281 = _2280 * 0.9030900001525879f;
                                                  float _2282 = _2276 - _2245;
                                                  float _2283 = _2282 * 0.3010300099849701f;
                                                  float _2284 = _2281 / _2283;
                                                  int _2285 = int(_2284);
                                                  float _2286 = float((int)(_2285));
                                                  float _2287 = _2284 - _2286;
                                                  float _2289 = _15[_2285];
                                                  int _2290 = _2285 + 1;
                                                  float _2292 = _15[_2290];
                                                  int _2293 = _2285 + 2;
                                                  float _2295 = _15[_2293];
                                                  float _2296 = _2287 * _2287;
                                                  float _2297 = _2289 * 0.5f;
                                                  float _2298 = mad(_2292, -1.0f, _2297);
                                                  float _2299 = mad(_2295, 0.5f, _2298);
                                                  float _2300 = _2292 - _2289;
                                                  float _2301 = mad(_2292, 0.5f, _2297);
                                                  float _2302 = dot(float3(_2296, _2287, 1.0f), float3(_2299, _2300, _2301));
                                                  _2307 = _2302;
                                                  break;
                                                }
                                              }
                                              float _2304 = log2(cb0_008w);
                                              float _2305 = _2304 * 0.3010300099849701f;
                                              _2307 = _2305;
                                            } while (false);
                                          }
                                        }
                                        float _2308 = _2307 * 3.321928024291992f;
                                        float _2309 = exp2(_2308);
                                        _10[0] = cb0_010x;
                                        _10[1] = cb0_010y;
                                        _10[2] = cb0_010z;
                                        _10[3] = cb0_010w;
                                        _10[4] = cb0_012x;
                                        _10[5] = cb0_012x;
                                        _11[0] = cb0_011x;
                                        _11[1] = cb0_011y;
                                        _11[2] = cb0_011z;
                                        _11[3] = cb0_011w;
                                        _11[4] = cb0_012y;
                                        _11[5] = cb0_012y;
                                        float _2322 = max(_2220, 1.000000013351432e-10f);
                                        float _2323 = log2(_2322);
                                        float _2324 = _2323 * 0.3010300099849701f;
                                        bool _2325 = !(_2324 <= _2238);
                                        do {
                                          if (!_2325) {
                                            float _2327 = log2(cb0_008y);
                                            float _2328 = _2327 * 0.3010300099849701f;
                                            _2393 = _2328;
                                          } else {
                                            bool _2330 = (_2324 > _2238);
                                            float _2331 = log2(cb0_009x);
                                            float _2332 = _2331 * 0.3010300099849701f;
                                            bool _2333 = (_2324 < _2332);
                                            bool _2334 = _2330 && _2333;
                                            if (_2334) {
                                              float _2336 = _2323 - _2237;
                                              float _2337 = _2336 * 0.9030900001525879f;
                                              float _2338 = _2331 - _2237;
                                              float _2339 = _2338 * 0.3010300099849701f;
                                              float _2340 = _2337 / _2339;
                                              int _2341 = int(_2340);
                                              float _2342 = float((int)(_2341));
                                              float _2343 = _2340 - _2342;
                                              float _2345 = _10[_2341];
                                              int _2346 = _2341 + 1;
                                              float _2348 = _10[_2346];
                                              int _2349 = _2341 + 2;
                                              float _2351 = _10[_2349];
                                              float _2352 = _2343 * _2343;
                                              float _2353 = _2345 * 0.5f;
                                              float _2354 = mad(_2348, -1.0f, _2353);
                                              float _2355 = mad(_2351, 0.5f, _2354);
                                              float _2356 = _2348 - _2345;
                                              float _2357 = mad(_2348, 0.5f, _2353);
                                              float _2358 = dot(float3(_2352, _2343, 1.0f), float3(_2355, _2356, _2357));
                                              _2393 = _2358;
                                            } else {
                                              bool _2360 = !(_2324 >= _2332);
                                              do {
                                                if (!_2360) {
                                                  float _2362 = log2(cb0_008z);
                                                  float _2363 = _2362 * 0.3010300099849701f;
                                                  bool _2364 = (_2324 < _2363);
                                                  if (_2364) {
                                                    float _2366 = _2323 - _2331;
                                                    float _2367 = _2366 * 0.9030900001525879f;
                                                    float _2368 = _2362 - _2331;
                                                    float _2369 = _2368 * 0.3010300099849701f;
                                                    float _2370 = _2367 / _2369;
                                                    int _2371 = int(_2370);
                                                    float _2372 = float((int)(_2371));
                                                    float _2373 = _2370 - _2372;
                                                    float _2375 = _11[_2371];
                                                    int _2376 = _2371 + 1;
                                                    float _2378 = _11[_2376];
                                                    int _2379 = _2371 + 2;
                                                    float _2381 = _11[_2379];
                                                    float _2382 = _2373 * _2373;
                                                    float _2383 = _2375 * 0.5f;
                                                    float _2384 = mad(_2378, -1.0f, _2383);
                                                    float _2385 = mad(_2381, 0.5f, _2384);
                                                    float _2386 = _2378 - _2375;
                                                    float _2387 = mad(_2378, 0.5f, _2383);
                                                    float _2388 = dot(float3(_2382, _2373, 1.0f), float3(_2385, _2386, _2387));
                                                    _2393 = _2388;
                                                    break;
                                                  }
                                                }
                                                float _2390 = log2(cb0_008w);
                                                float _2391 = _2390 * 0.3010300099849701f;
                                                _2393 = _2391;
                                              } while (false);
                                            }
                                          }
                                          float _2394 = _2393 * 3.321928024291992f;
                                          float _2395 = exp2(_2394);
                                          _12[0] = cb0_010x;
                                          _12[1] = cb0_010y;
                                          _12[2] = cb0_010z;
                                          _12[3] = cb0_010w;
                                          _12[4] = cb0_012x;
                                          _12[5] = cb0_012x;
                                          _13[0] = cb0_011x;
                                          _13[1] = cb0_011y;
                                          _13[2] = cb0_011z;
                                          _13[3] = cb0_011w;
                                          _13[4] = cb0_012y;
                                          _13[5] = cb0_012y;
                                          float _2408 = max(_2221, 1.000000013351432e-10f);
                                          float _2409 = log2(_2408);
                                          float _2410 = _2409 * 0.3010300099849701f;
                                          bool _2411 = !(_2410 <= _2238);
                                          do {
                                            if (!_2411) {
                                              float _2413 = log2(cb0_008y);
                                              float _2414 = _2413 * 0.3010300099849701f;
                                              _2479 = _2414;
                                            } else {
                                              bool _2416 = (_2410 > _2238);
                                              float _2417 = log2(cb0_009x);
                                              float _2418 = _2417 * 0.3010300099849701f;
                                              bool _2419 = (_2410 < _2418);
                                              bool _2420 = _2416 && _2419;
                                              if (_2420) {
                                                float _2422 = _2409 - _2237;
                                                float _2423 = _2422 * 0.9030900001525879f;
                                                float _2424 = _2417 - _2237;
                                                float _2425 = _2424 * 0.3010300099849701f;
                                                float _2426 = _2423 / _2425;
                                                int _2427 = int(_2426);
                                                float _2428 = float((int)(_2427));
                                                float _2429 = _2426 - _2428;
                                                float _2431 = _12[_2427];
                                                int _2432 = _2427 + 1;
                                                float _2434 = _12[_2432];
                                                int _2435 = _2427 + 2;
                                                float _2437 = _12[_2435];
                                                float _2438 = _2429 * _2429;
                                                float _2439 = _2431 * 0.5f;
                                                float _2440 = mad(_2434, -1.0f, _2439);
                                                float _2441 = mad(_2437, 0.5f, _2440);
                                                float _2442 = _2434 - _2431;
                                                float _2443 = mad(_2434, 0.5f, _2439);
                                                float _2444 = dot(float3(_2438, _2429, 1.0f), float3(_2441, _2442, _2443));
                                                _2479 = _2444;
                                              } else {
                                                bool _2446 = !(_2410 >= _2418);
                                                do {
                                                  if (!_2446) {
                                                    float _2448 = log2(cb0_008z);
                                                    float _2449 = _2448 * 0.3010300099849701f;
                                                    bool _2450 = (_2410 < _2449);
                                                    if (_2450) {
                                                      float _2452 = _2409 - _2417;
                                                      float _2453 = _2452 * 0.9030900001525879f;
                                                      float _2454 = _2448 - _2417;
                                                      float _2455 = _2454 * 0.3010300099849701f;
                                                      float _2456 = _2453 / _2455;
                                                      int _2457 = int(_2456);
                                                      float _2458 = float((int)(_2457));
                                                      float _2459 = _2456 - _2458;
                                                      float _2461 = _13[_2457];
                                                      int _2462 = _2457 + 1;
                                                      float _2464 = _13[_2462];
                                                      int _2465 = _2457 + 2;
                                                      float _2467 = _13[_2465];
                                                      float _2468 = _2459 * _2459;
                                                      float _2469 = _2461 * 0.5f;
                                                      float _2470 = mad(_2464, -1.0f, _2469);
                                                      float _2471 = mad(_2467, 0.5f, _2470);
                                                      float _2472 = _2464 - _2461;
                                                      float _2473 = mad(_2464, 0.5f, _2469);
                                                      float _2474 = dot(float3(_2468, _2459, 1.0f), float3(_2471, _2472, _2473));
                                                      _2479 = _2474;
                                                      break;
                                                    }
                                                  }
                                                  float _2476 = log2(cb0_008w);
                                                  float _2477 = _2476 * 0.3010300099849701f;
                                                  _2479 = _2477;
                                                } while (false);
                                              }
                                            }
                                            float _2480 = _2479 * 3.321928024291992f;
                                            float _2481 = exp2(_2480);
                                            float _2482 = _2309 - cb0_008y;
                                            float _2483 = cb0_008w - cb0_008y;
                                            float _2484 = _2482 / _2483;
                                            float _2485 = _2395 - cb0_008y;
                                            float _2486 = _2485 / _2483;
                                            float _2487 = _2481 - cb0_008y;
                                            float _2488 = _2487 / _2483;
                                            float _2489 = _2484 * 0.6624541878700256f;
                                            float _2490 = mad(0.13400420546531677f, _2486, _2489);
                                            float _2491 = mad(0.15618768334388733f, _2488, _2490);
                                            float _2492 = _2484 * 0.2722287178039551f;
                                            float _2493 = mad(0.6740817427635193f, _2486, _2492);
                                            float _2494 = mad(0.053689517080783844f, _2488, _2493);
                                            float _2495 = _2484 * -0.005574649665504694f;
                                            float _2496 = mad(0.00406073359772563f, _2486, _2495);
                                            float _2497 = mad(1.0103391408920288f, _2488, _2496);
                                            float _2498 = _2491 * 1.6410233974456787f;
                                            float _2499 = mad(-0.32480329275131226f, _2494, _2498);
                                            float _2500 = mad(-0.23642469942569733f, _2497, _2499);
                                            float _2501 = _2491 * -0.663662850856781f;
                                            float _2502 = mad(1.6153316497802734f, _2494, _2501);
                                            float _2503 = mad(0.016756348311901093f, _2497, _2502);
                                            float _2504 = _2491 * 0.011721894145011902f;
                                            float _2505 = mad(-0.008284442126750946f, _2494, _2504);
                                            float _2506 = mad(0.9883948564529419f, _2497, _2505);
                                            float _2507 = max(_2500, 0.0f);
                                            float _2508 = max(_2503, 0.0f);
                                            float _2509 = max(_2506, 0.0f);
                                            float _2510 = min(_2507, 1.0f);
                                            float _2511 = min(_2508, 1.0f);
                                            float _2512 = min(_2509, 1.0f);
                                            float _2513 = _2510 * 0.6624541878700256f;
                                            float _2514 = mad(0.13400420546531677f, _2511, _2513);
                                            float _2515 = mad(0.15618768334388733f, _2512, _2514);
                                            float _2516 = _2510 * 0.2722287178039551f;
                                            float _2517 = mad(0.6740817427635193f, _2511, _2516);
                                            float _2518 = mad(0.053689517080783844f, _2512, _2517);
                                            float _2519 = _2510 * -0.005574649665504694f;
                                            float _2520 = mad(0.00406073359772563f, _2511, _2519);
                                            float _2521 = mad(1.0103391408920288f, _2512, _2520);
                                            float _2522 = _2515 * 1.6410233974456787f;
                                            float _2523 = mad(-0.32480329275131226f, _2518, _2522);
                                            float _2524 = mad(-0.23642469942569733f, _2521, _2523);
                                            float _2525 = _2515 * -0.663662850856781f;
                                            float _2526 = mad(1.6153316497802734f, _2518, _2525);
                                            float _2527 = mad(0.016756348311901093f, _2521, _2526);
                                            float _2528 = _2515 * 0.011721894145011902f;
                                            float _2529 = mad(-0.008284442126750946f, _2518, _2528);
                                            float _2530 = mad(0.9883948564529419f, _2521, _2529);
                                            float _2531 = max(_2524, 0.0f);
                                            float _2532 = max(_2527, 0.0f);
                                            float _2533 = max(_2530, 0.0f);
                                            float _2534 = min(_2531, 65535.0f);
                                            float _2535 = min(_2532, 65535.0f);
                                            float _2536 = min(_2533, 65535.0f);
                                            float _2537 = _2534 * cb0_008w;
                                            float _2538 = _2535 * cb0_008w;
                                            float _2539 = _2536 * cb0_008w;
                                            float _2540 = max(_2537, 0.0f);
                                            float _2541 = max(_2538, 0.0f);
                                            float _2542 = max(_2539, 0.0f);
                                            float _2543 = min(_2540, 65535.0f);
                                            float _2544 = min(_2541, 65535.0f);
                                            float _2545 = min(_2542, 65535.0f);
                                            float _2546 = _2544 * 0.012500000186264515f;
                                            float _2547 = _2545 * 0.012500000186264515f;
                                            float _2548 = _2543 * 0.0213131383061409f;
                                            float _2549 = mad(-0.6217921376228333f, _2546, _2548);
                                            float _2550 = mad(-0.0832589864730835f, _2547, _2549);
                                            float _2551 = _2543 * -0.0016282059950754046f;
                                            float _2552 = mad(1.140804648399353f, _2546, _2551);
                                            float _2553 = mad(-0.010548308491706848f, _2547, _2552);
                                            float _2554 = _2543 * -0.00030004189466126263f;
                                            float _2555 = mad(-0.1289689838886261f, _2546, _2554);
                                            float _2556 = mad(1.1529725790023804f, _2547, _2555);
                                            _2678 = _2550;
                                            _2679 = _2553;
                                            _2680 = _2556;
                                          } while (false);
                                        } while (false);
                                      } while (false);
                                    } while (false);
                                  } while (false);
                                } while (false);
                              } while (false);
                            } while (false);
                          } else {
                            bool _2558 = (cb0_044w == 7);
                            if (_2558) {
                              float _2564 = (WorkingColorSpace_128[0].x) * _1085;
                              float _2565 = mad((WorkingColorSpace_128[0].y), _1086, _2564);
                              float _2566 = mad((WorkingColorSpace_128[0].z), _1087, _2565);
                              float _2567 = (WorkingColorSpace_128[1].x) * _1085;
                              float _2568 = mad((WorkingColorSpace_128[1].y), _1086, _2567);
                              float _2569 = mad((WorkingColorSpace_128[1].z), _1087, _2568);
                              float _2570 = (WorkingColorSpace_128[2].x) * _1085;
                              float _2571 = mad((WorkingColorSpace_128[2].y), _1086, _2570);
                              float _2572 = mad((WorkingColorSpace_128[2].z), _1087, _2571);
                              float _2573 = _2566 * _50;
                              float _2574 = mad(_51, _2569, _2573);
                              float _2575 = mad(_52, _2572, _2574);
                              float _2576 = _2566 * _53;
                              float _2577 = mad(_54, _2569, _2576);
                              float _2578 = mad(_55, _2572, _2577);
                              float _2579 = _2566 * _56;
                              float _2580 = mad(_57, _2569, _2579);
                              float _2581 = mad(_58, _2572, _2580);
                              float _2582 = _2575 * 9.999999747378752e-05f;
                              float _2583 = _2578 * 9.999999747378752e-05f;
                              float _2584 = _2581 * 9.999999747378752e-05f;
                              float _2585 = log2(_2582);
                              float _2586 = log2(_2583);
                              float _2587 = log2(_2584);
                              float _2588 = _2585 * 0.1593017578125f;
                              float _2589 = _2586 * 0.1593017578125f;
                              float _2590 = _2587 * 0.1593017578125f;
                              float _2591 = exp2(_2588);
                              float _2592 = exp2(_2589);
                              float _2593 = exp2(_2590);
                              float _2594 = _2591 * 18.8515625f;
                              float _2595 = _2592 * 18.8515625f;
                              float _2596 = _2593 * 18.8515625f;
                              float _2597 = _2594 + 0.8359375f;
                              float _2598 = _2595 + 0.8359375f;
                              float _2599 = _2596 + 0.8359375f;
                              float _2600 = _2591 * 18.6875f;
                              float _2601 = _2592 * 18.6875f;
                              float _2602 = _2593 * 18.6875f;
                              float _2603 = _2600 + 1.0f;
                              float _2604 = _2601 + 1.0f;
                              float _2605 = _2602 + 1.0f;
                              float _2606 = 1.0f / _2603;
                              float _2607 = 1.0f / _2604;
                              float _2608 = 1.0f / _2605;
                              float _2609 = _2606 * _2597;
                              float _2610 = _2607 * _2598;
                              float _2611 = _2608 * _2599;
                              float _2612 = log2(_2609);
                              float _2613 = log2(_2610);
                              float _2614 = log2(_2611);
                              float _2615 = _2612 * 78.84375f;
                              float _2616 = _2613 * 78.84375f;
                              float _2617 = _2614 * 78.84375f;
                              float _2618 = exp2(_2615);
                              float _2619 = exp2(_2616);
                              float _2620 = exp2(_2617);
                              _2678 = _2618;
                              _2679 = _2619;
                              _2680 = _2620;
                            } else {
                              bool _2622 = (cb0_044w == 8);
                              if (!_2622) {
                                bool _2624 = (cb0_044w == 9);
                                if (_2624) {
                                  float _2630 = (WorkingColorSpace_128[0].x) * _1073;
                                  float _2631 = mad((WorkingColorSpace_128[0].y), _1074, _2630);
                                  float _2632 = mad((WorkingColorSpace_128[0].z), _1075, _2631);
                                  float _2633 = (WorkingColorSpace_128[1].x) * _1073;
                                  float _2634 = mad((WorkingColorSpace_128[1].y), _1074, _2633);
                                  float _2635 = mad((WorkingColorSpace_128[1].z), _1075, _2634);
                                  float _2636 = (WorkingColorSpace_128[2].x) * _1073;
                                  float _2637 = mad((WorkingColorSpace_128[2].y), _1074, _2636);
                                  float _2638 = mad((WorkingColorSpace_128[2].z), _1075, _2637);
                                  float _2639 = _2632 * _50;
                                  float _2640 = mad(_51, _2635, _2639);
                                  float _2641 = mad(_52, _2638, _2640);
                                  float _2642 = _2632 * _53;
                                  float _2643 = mad(_54, _2635, _2642);
                                  float _2644 = mad(_55, _2638, _2643);
                                  float _2645 = _2632 * _56;
                                  float _2646 = mad(_57, _2635, _2645);
                                  float _2647 = mad(_58, _2638, _2646);
                                  _2678 = _2641;
                                  _2679 = _2644;
                                  _2680 = _2647;
                                } else {
                                  float _2649 = (WorkingColorSpace_128[0].x) * _1099;
                                  float _2650 = mad((WorkingColorSpace_128[0].y), _1100, _2649);
                                  float _2651 = mad((WorkingColorSpace_128[0].z), _1101, _2650);
                                  float _2652 = (WorkingColorSpace_128[1].x) * _1099;
                                  float _2653 = mad((WorkingColorSpace_128[1].y), _1100, _2652);
                                  float _2654 = mad((WorkingColorSpace_128[1].z), _1101, _2653);
                                  float _2655 = (WorkingColorSpace_128[2].x) * _1099;
                                  float _2656 = mad((WorkingColorSpace_128[2].y), _1100, _2655);
                                  float _2657 = mad((WorkingColorSpace_128[2].z), _1101, _2656);
                                  float _2658 = _2651 * _50;
                                  float _2659 = mad(_51, _2654, _2658);
                                  float _2660 = mad(_52, _2657, _2659);
                                  float _2661 = _2651 * _53;
                                  float _2662 = mad(_54, _2654, _2661);
                                  float _2663 = mad(_55, _2657, _2662);
                                  float _2664 = _2651 * _56;
                                  float _2665 = mad(_57, _2654, _2664);
                                  float _2666 = mad(_58, _2657, _2665);
                                  float _2668 = log2(_2660);
                                  float _2669 = log2(_2663);
                                  float _2670 = log2(_2666);
                                  float _2671 = _2668 * cb0_044z;
                                  float _2672 = _2669 * cb0_044z;
                                  float _2673 = _2670 * cb0_044z;
                                  float _2674 = exp2(_2671);
                                  float _2675 = exp2(_2672);
                                  float _2676 = exp2(_2673);
                                  _2678 = _2674;
                                  _2679 = _2675;
                                  _2680 = _2676;
                                }
                              } else {
                                _2678 = _1085;
                                _2679 = _1086;
                                _2680 = _1087;
                              }
                            }
                          }
                        }
                      }
                    }
                    float _2681 = _2678 * 0.9523810148239136f;
                    float _2682 = _2679 * 0.9523810148239136f;
                    float _2683 = _2680 * 0.9523810148239136f;
                    SV_Target.x = _2681;
                    SV_Target.y = _2682;
                    SV_Target.z = _2683;
                    SV_Target.w = 0.0f;
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } while (false);
      } while (false);
    }
  }
  bool _154 = (cb0_042z != 0);
  float _155 = cb0_037y * 1.0005563497543335f;
  float _156 = 0.9994439482688904f / cb0_037y;
  bool _157 = !(_155 <= 7000.0f);
  if (!_157) {
    float _159 = _156 * 4607000064.0f;
    float _160 = 2967800.0f - _159;
    float _161 = _160 * _156;
    float _162 = _161 + 99.11000061035156f;
    float _163 = _162 * _156;
    float _164 = _163 + 0.24406300485134125f;
    _173 = _164;
  } else {
    float _166 = _156 * 2006400000.0f;
    float _167 = 1901800.0f - _166;
    float _168 = _167 * _156;
    float _169 = _168 + 247.47999572753906f;
    float _170 = _169 * _156;
    float _171 = _170 + 0.23703999817371368f;
    _173 = _171;
  }
  float _174 = _173 * _173;
  float _175 = _174 * 3.0f;
  float _176 = _173 * 2.869999885559082f;
  float _177 = _176 + -0.2750000059604645f;
  float _178 = _177 - _175;
  float _179 = cb0_037y * 1.2864121856637212e-07f;
  float _180 = _179 + 0.00015411825734190643f;
  float _181 = _180 * cb0_037y;
  float _182 = _181 + 0.8601177334785461f;
  float _183 = cb0_037y * 7.081451371959702e-07f;
  float _184 = _183 + 0.0008424202096648514f;
  float _185 = _184 * cb0_037y;
  float _186 = _185 + 1.0f;
  float _187 = _182 / _186;
  float _188 = cb0_037y * 4.204816761443908e-08f;
  float _189 = _188 + 4.228062607580796e-05f;
  float _190 = _189 * cb0_037y;
  float _191 = _190 + 0.31739872694015503f;
  float _192 = cb0_037y * 2.8974181986995973e-05f;
  float _193 = 1.0f - _192;
  float _194 = cb0_037y * cb0_037y;
  float _195 = _194 * 1.6145605741257896e-07f;
  float _196 = _193 + _195;
  float _197 = _191 / _196;
  float _198 = _187 * 3.0f;
  float _199 = _187 * 2.0f;
  float _200 = _197 * 8.0f;
  float _201 = _199 + 4.0f;
  float _202 = _201 - _200;
  float _203 = _198 / _202;
  float _204 = _197 * 2.0f;
  float _205 = _204 / _202;
  bool _206 = (cb0_037y < 4000.0f);
  float _207 = select(_206, _203, _173);
  float _208 = select(_206, _205, _178);
  float _209 = cb0_037y * 1916156.25f;
  float _210 = -1137581184.0f - _209;
  float _211 = _194 * 1.5317699909210205f;
  float _212 = _210 - _211;
  float _213 = cb0_037y + 1189.6199951171875f;
  float _214 = _213 * cb0_037y;
  float _215 = _214 + 1412139.875f;
  float _216 = _215 * _215;
  float _217 = _212 / _216;
  float _218 = cb0_037y * 705674.0f;
  float _219 = 1974715392.0f - _218;
  float _220 = _194 * 308.60699462890625f;
  float _221 = _219 - _220;
  float _222 = cb0_037y * 179.45599365234375f;
  float _223 = 6193636.0f - _222;
  float _224 = _223 + _194;
  float _225 = _224 * _224;
  float _226 = _221 / _225;
  float _227 = dot(float2(_217, _226), float2(_217, _226));
  float _228 = rsqrt(_227);
  float _229 = cb0_037z * 0.05000000074505806f;
  float _230 = _229 * _226;
  float _231 = _230 * _228;
  float _232 = _231 + _187;
  float _233 = _229 * _217;
  float _234 = _233 * _228;
  float _235 = _197 - _234;
  float _236 = _232 * 3.0f;
  float _237 = _232 * 2.0f;
  float _238 = _235 * 8.0f;
  float _239 = 4.0f - _238;
  float _240 = _239 + _237;
  float _241 = _236 / _240;
  float _242 = _235 * 2.0f;
  float _243 = _242 / _240;
  float _244 = _241 - _203;
  float _245 = _243 - _205;
  float _246 = _244 + _207;
  float _247 = _245 + _208;
  float _248 = select(_154, _246, 0.3127000033855438f);
  float _249 = select(_154, _247, 0.32899999618530273f);
  float _250 = select(_154, 0.3127000033855438f, _246);
  float _251 = select(_154, 0.32899999618530273f, _247);
  float _252 = max(_249, 1.000000013351432e-10f);
  float _253 = _248 / _252;
  float _254 = 1.0f - _248;
  float _255 = _254 - _249;
  float _256 = _255 / _252;
  float _257 = max(_251, 1.000000013351432e-10f);
  float _258 = _250 / _257;
  float _259 = 1.0f - _250;
  float _260 = _259 - _251;
  float _261 = _260 / _257;
  float _262 = _253 * 0.8950999975204468f;
  float _263 = _262 + 0.266400009393692f;
  float _264 = mad(-0.16140000522136688f, _256, _263);
  float _265 = _253 * 0.7501999735832214f;
  float _266 = 1.7135000228881836f - _265;
  float _267 = mad(0.03669999912381172f, _256, _266);
  float _268 = _253 * 0.03889999911189079f;
  float _269 = _268 + -0.06849999725818634f;
  float _270 = mad(1.0296000242233276f, _256, _269);
  float _271 = _258 * 0.8950999975204468f;
  float _272 = _271 + 0.266400009393692f;
  float _273 = mad(-0.16140000522136688f, _261, _272);
  float _274 = _258 * 0.7501999735832214f;
  float _275 = 1.7135000228881836f - _274;
  float _276 = mad(0.03669999912381172f, _261, _275);
  float _277 = _258 * 0.03889999911189079f;
  float _278 = _277 + -0.06849999725818634f;
  float _279 = mad(1.0296000242233276f, _261, _278);
  float _280 = _273 / _264;
  float _281 = _276 / _267;
  float _282 = _279 / _270;
  float _283 = mad(_281, -0.7501999735832214f, 0.0f);
  float _284 = mad(_281, 1.7135000228881836f, 0.0f);
  float _285 = mad(_281, 0.03669999912381172f, -0.0f);
  float _286 = mad(_282, 0.03889999911189079f, 0.0f);
  float _287 = mad(_282, -0.06849999725818634f, 0.0f);
  float _288 = mad(_282, 1.0296000242233276f, 0.0f);
  float _289 = _280 * 0.883457362651825f;
  float _290 = mad(-0.1470542997121811f, _283, _289);
  float _291 = mad(0.1599626988172531f, _286, _290);
  float _292 = _280 * 0.26293492317199707f;
  float _293 = mad(-0.1470542997121811f, _284, _292);
  float _294 = mad(0.1599626988172531f, _287, _293);
  float _295 = _280 * -0.15930065512657166f;
  float _296 = mad(-0.1470542997121811f, _285, _295);
  float _297 = mad(0.1599626988172531f, _288, _296);
  float _298 = _280 * 0.38695648312568665f;
  float _299 = mad(0.5183603167533875f, _283, _298);
  float _300 = mad(0.04929120093584061f, _286, _299);
  float _301 = _280 * 0.11516613513231277f;
  float _302 = mad(0.5183603167533875f, _284, _301);
  float _303 = mad(0.04929120093584061f, _287, _302);
  float _304 = _280 * -0.0697740763425827f;
  float _305 = mad(0.5183603167533875f, _285, _304);
  float _306 = mad(0.04929120093584061f, _288, _305);
  float _307 = _280 * -0.007634039502590895f;
  float _308 = mad(0.04004279896616936f, _283, _307);
  float _309 = mad(0.9684867262840271f, _286, _308);
  float _310 = _280 * -0.0022720457054674625f;
  float _311 = mad(0.04004279896616936f, _284, _310);
  float _312 = mad(0.9684867262840271f, _287, _311);
  float _313 = _280 * 0.0013765322510153055f;
  float _314 = mad(0.04004279896616936f, _285, _313);
  float _315 = mad(0.9684867262840271f, _288, _314);
  float _316 = _291 * (WorkingColorSpace_000[0].x);
  float _317 = mad(_294, (WorkingColorSpace_000[1].x), _316);
  float _318 = mad(_297, (WorkingColorSpace_000[2].x), _317);
  float _319 = _291 * (WorkingColorSpace_000[0].y);
  float _320 = mad(_294, (WorkingColorSpace_000[1].y), _319);
  float _321 = mad(_297, (WorkingColorSpace_000[2].y), _320);
  float _322 = _291 * (WorkingColorSpace_000[0].z);
  float _323 = mad(_294, (WorkingColorSpace_000[1].z), _322);
  float _324 = mad(_297, (WorkingColorSpace_000[2].z), _323);
  float _325 = _300 * (WorkingColorSpace_000[0].x);
  float _326 = mad(_303, (WorkingColorSpace_000[1].x), _325);
  float _327 = mad(_306, (WorkingColorSpace_000[2].x), _326);
  float _328 = _300 * (WorkingColorSpace_000[0].y);
  float _329 = mad(_303, (WorkingColorSpace_000[1].y), _328);
  float _330 = mad(_306, (WorkingColorSpace_000[2].y), _329);
  float _331 = _300 * (WorkingColorSpace_000[0].z);
  float _332 = mad(_303, (WorkingColorSpace_000[1].z), _331);
  float _333 = mad(_306, (WorkingColorSpace_000[2].z), _332);
  float _334 = _309 * (WorkingColorSpace_000[0].x);
  float _335 = mad(_312, (WorkingColorSpace_000[1].x), _334);
  float _336 = mad(_315, (WorkingColorSpace_000[2].x), _335);
  float _337 = _309 * (WorkingColorSpace_000[0].y);
  float _338 = mad(_312, (WorkingColorSpace_000[1].y), _337);
  float _339 = mad(_315, (WorkingColorSpace_000[2].y), _338);
  float _340 = _309 * (WorkingColorSpace_000[0].z);
  float _341 = mad(_312, (WorkingColorSpace_000[1].z), _340);
  float _342 = mad(_315, (WorkingColorSpace_000[2].z), _341);
  float _343 = _318 * (WorkingColorSpace_064[0].x);
  float _344 = mad((WorkingColorSpace_064[0].y), _327, _343);
  float _345 = mad((WorkingColorSpace_064[0].z), _336, _344);
  float _346 = _321 * (WorkingColorSpace_064[0].x);
  float _347 = mad((WorkingColorSpace_064[0].y), _330, _346);
  float _348 = mad((WorkingColorSpace_064[0].z), _339, _347);
  float _349 = _324 * (WorkingColorSpace_064[0].x);
  float _350 = mad((WorkingColorSpace_064[0].y), _333, _349);
  float _351 = mad((WorkingColorSpace_064[0].z), _342, _350);
  float _352 = _318 * (WorkingColorSpace_064[1].x);
  float _353 = mad((WorkingColorSpace_064[1].y), _327, _352);
  float _354 = mad((WorkingColorSpace_064[1].z), _336, _353);
  float _355 = _321 * (WorkingColorSpace_064[1].x);
  float _356 = mad((WorkingColorSpace_064[1].y), _330, _355);
  float _357 = mad((WorkingColorSpace_064[1].z), _339, _356);
  float _358 = _324 * (WorkingColorSpace_064[1].x);
  float _359 = mad((WorkingColorSpace_064[1].y), _333, _358);
  float _360 = mad((WorkingColorSpace_064[1].z), _342, _359);
  float _361 = _318 * (WorkingColorSpace_064[2].x);
  float _362 = mad((WorkingColorSpace_064[2].y), _327, _361);
  float _363 = mad((WorkingColorSpace_064[2].z), _336, _362);
  float _364 = _321 * (WorkingColorSpace_064[2].x);
  float _365 = mad((WorkingColorSpace_064[2].y), _330, _364);
  float _366 = mad((WorkingColorSpace_064[2].z), _339, _365);
  float _367 = _324 * (WorkingColorSpace_064[2].x);
  float _368 = mad((WorkingColorSpace_064[2].y), _333, _367);
  float _369 = mad((WorkingColorSpace_064[2].z), _342, _368);
  float _370 = _345 * _116;
  float _371 = mad(_348, _117, _370);
  float _372 = mad(_351, _118, _371);
  float _373 = _354 * _116;
  float _374 = mad(_357, _117, _373);
  float _375 = mad(_360, _118, _374);
  float _376 = _363 * _116;
  float _377 = mad(_366, _117, _376);
  float _378 = mad(_369, _118, _377);
  _380 = _372;
  _381 = _375;
  _382 = _378;
  float _395 = (WorkingColorSpace_128[0].x) * _380;
  float _396 = mad((WorkingColorSpace_128[0].y), _381, _395);
  float _397 = mad((WorkingColorSpace_128[0].z), _382, _396);
  float _398 = (WorkingColorSpace_128[1].x) * _380;
  float _399 = mad((WorkingColorSpace_128[1].y), _381, _398);
  float _400 = mad((WorkingColorSpace_128[1].z), _382, _399);
  float _401 = (WorkingColorSpace_128[2].x) * _380;
  float _402 = mad((WorkingColorSpace_128[2].y), _381, _401);
  float _403 = mad((WorkingColorSpace_128[2].z), _382, _402);
  float _404 = dot(float3(_397, _400, _403), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _405 = _397 / _404;
  float _406 = _400 / _404;
  float _407 = _403 / _404;
  float _408 = _405 + -1.0f;
  float _409 = _406 + -1.0f;
  float _410 = _407 + -1.0f;
  float _411 = dot(float3(_408, _409, _410), float3(_408, _409, _410));
  float _412 = _411 * -4.0f;
  float _413 = exp2(_412);
  float _414 = 1.0f - _413;
  float _417 = _404 * _404;
  float _418 = _417 * -4.0f;
  float _419 = _418 * cb0_038w;
  float _420 = exp2(_419);
  float _421 = 1.0f - _420;
  float _422 = _421 * _414;
  float _423 = _397 * 1.3704125881195068f;
  float _424 = mad(-0.3292922377586365f, _400, _423);
  float _425 = mad(-0.06368321925401688f, _403, _424);
  float _426 = _397 * -0.08343357592821121f;
  float _427 = mad(1.0970927476882935f, _400, _426);
  float _428 = mad(-0.010861365124583244f, _403, _427);
  float _429 = _397 * -0.02579331398010254f;
  float _430 = mad(-0.09862580895423889f, _400, _429);
  float _431 = mad(1.2036951780319214f, _403, _430);
  float _432 = _425 - _397;
  float _433 = _428 - _400;
  float _434 = _431 - _403;
  float _435 = _432 * _422;
  float _436 = _433 * _422;
  float _437 = _434 * _422;
  float _438 = _435 + _397;
  float _439 = _436 + _400;
  float _440 = _437 + _403;
  float _441 = dot(float3(_438, _439, _440), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
  float _452 = cb0_021x + cb0_026x;
  float _453 = cb0_021y + cb0_026y;
  float _454 = cb0_021z + cb0_026z;
  float _455 = cb0_021w + cb0_026w;
  float _466 = cb0_020x * cb0_025x;
  float _467 = cb0_020y * cb0_025y;
  float _468 = cb0_020z * cb0_025z;
  float _469 = cb0_020w * cb0_025w;
  float _480 = cb0_019x * cb0_024x;
  float _481 = cb0_019y * cb0_024y;
  float _482 = cb0_019z * cb0_024z;
  float _483 = cb0_019w * cb0_024w;
  float _494 = cb0_018x * cb0_023x;
  float _495 = cb0_018y * cb0_023y;
  float _496 = cb0_018z * cb0_023z;
  float _497 = cb0_018w * cb0_023w;
  float _508 = cb0_017x * cb0_022x;
  float _509 = cb0_017y * cb0_022y;
  float _510 = cb0_017z * cb0_022z;
  float _511 = cb0_017w * cb0_022w;
  float _512 = _508 * _511;
  float _513 = _509 * _511;
  float _514 = _510 * _511;
  float _515 = _438 - _441;
  float _516 = _439 - _441;
  float _517 = _440 - _441;
  float _518 = _512 * _515;
  float _519 = _513 * _516;
  float _520 = _514 * _517;
  float _521 = _518 + _441;
  float _522 = _519 + _441;
  float _523 = _520 + _441;
  float _524 = max(0.0f, _521);
  float _525 = max(0.0f, _522);
  float _526 = max(0.0f, _523);
  float _527 = _494 * _497;
  float _528 = _495 * _497;
  float _529 = _496 * _497;
  float _530 = _524 * 5.55555534362793f;
  float _531 = _525 * 5.55555534362793f;
  float _532 = _526 * 5.55555534362793f;
  float _533 = log2(_530);
  float _534 = log2(_531);
  float _535 = log2(_532);
  float _536 = _527 * _533;
  float _537 = _528 * _534;
  float _538 = _529 * _535;
  float _539 = exp2(_536);
  float _540 = exp2(_537);
  float _541 = exp2(_538);
  float _542 = _539 * 0.18000000715255737f;
  float _543 = _540 * 0.18000000715255737f;
  float _544 = _541 * 0.18000000715255737f;
  float _545 = _480 * _483;
  float _546 = _481 * _483;
  float _547 = _482 * _483;
  float _548 = 1.0f / _545;
  float _549 = 1.0f / _546;
  float _550 = 1.0f / _547;
  float _551 = log2(_542);
  float _552 = log2(_543);
  float _553 = log2(_544);
  float _554 = _551 * _548;
  float _555 = _552 * _549;
  float _556 = _553 * _550;
  float _557 = exp2(_554);
  float _558 = exp2(_555);
  float _559 = exp2(_556);
  float _560 = _466 * _469;
  float _561 = _467 * _469;
  float _562 = _468 * _469;
  float _563 = _560 * _557;
  float _564 = _561 * _558;
  float _565 = _562 * _559;
  float _566 = _452 + _455;
  float _567 = _453 + _455;
  float _568 = _454 + _455;
  float _569 = _566 + _563;
  float _570 = _567 + _564;
  float _571 = _568 + _565;
  float _573 = _441 / cb0_037w;
  float _574 = saturate(_573);
  float _575 = _574 * 2.0f;
  float _576 = 3.0f - _575;
  float _577 = _574 * _574;
  float _578 = _577 * _576;
  float _579 = 1.0f - _578;
  float _585 = cb0_021x + cb0_036x;
  float _586 = cb0_021y + cb0_036y;
  float _587 = cb0_021z + cb0_036z;
  float _588 = cb0_021w + cb0_036w;
  float _594 = cb0_020x * cb0_035x;
  float _595 = cb0_020y * cb0_035y;
  float _596 = cb0_020z * cb0_035z;
  float _597 = cb0_020w * cb0_035w;
  float _603 = cb0_019x * cb0_034x;
  float _604 = cb0_019y * cb0_034y;
  float _605 = cb0_019z * cb0_034z;
  float _606 = cb0_019w * cb0_034w;
  float _612 = cb0_018x * cb0_033x;
  float _613 = cb0_018y * cb0_033y;
  float _614 = cb0_018z * cb0_033z;
  float _615 = cb0_018w * cb0_033w;
  float _621 = cb0_017x * cb0_032x;
  float _622 = cb0_017y * cb0_032y;
  float _623 = cb0_017z * cb0_032z;
  float _624 = cb0_017w * cb0_032w;
  float _625 = _621 * _624;
  float _626 = _622 * _624;
  float _627 = _623 * _624;
  float _628 = _625 * _515;
  float _629 = _626 * _516;
  float _630 = _627 * _517;
  float _631 = _628 + _441;
  float _632 = _629 + _441;
  float _633 = _630 + _441;
  float _634 = max(0.0f, _631);
  float _635 = max(0.0f, _632);
  float _636 = max(0.0f, _633);
  float _637 = _612 * _615;
  float _638 = _613 * _615;
  float _639 = _614 * _615;
  float _640 = _634 * 5.55555534362793f;
  float _641 = _635 * 5.55555534362793f;
  float _642 = _636 * 5.55555534362793f;
  float _643 = log2(_640);
  float _644 = log2(_641);
  float _645 = log2(_642);
  float _646 = _637 * _643;
  float _647 = _638 * _644;
  float _648 = _639 * _645;
  float _649 = exp2(_646);
  float _650 = exp2(_647);
  float _651 = exp2(_648);
  float _652 = _649 * 0.18000000715255737f;
  float _653 = _650 * 0.18000000715255737f;
  float _654 = _651 * 0.18000000715255737f;
  float _655 = _603 * _606;
  float _656 = _604 * _606;
  float _657 = _605 * _606;
  float _658 = 1.0f / _655;
  float _659 = 1.0f / _656;
  float _660 = 1.0f / _657;
  float _661 = log2(_652);
  float _662 = log2(_653);
  float _663 = log2(_654);
  float _664 = _661 * _658;
  float _665 = _662 * _659;
  float _666 = _663 * _660;
  float _667 = exp2(_664);
  float _668 = exp2(_665);
  float _669 = exp2(_666);
  float _670 = _594 * _597;
  float _671 = _595 * _597;
  float _672 = _596 * _597;
  float _673 = _670 * _667;
  float _674 = _671 * _668;
  float _675 = _672 * _669;
  float _676 = _585 + _588;
  float _677 = _586 + _588;
  float _678 = _587 + _588;
  float _679 = _676 + _673;
  float _680 = _677 + _674;
  float _681 = _678 + _675;
  float _684 = cb0_038y - cb0_038x;
  float _685 = _441 - cb0_038x;
  float _686 = _685 / _684;
  float _687 = saturate(_686);
  float _688 = _687 * 2.0f;
  float _689 = 3.0f - _688;
  float _690 = _687 * _687;
  float _691 = _690 * _689;
  float _697 = cb0_021x + cb0_031x;
  float _698 = cb0_021y + cb0_031y;
  float _699 = cb0_021z + cb0_031z;
  float _700 = cb0_021w + cb0_031w;
  float _706 = cb0_020x * cb0_030x;
  float _707 = cb0_020y * cb0_030y;
  float _708 = cb0_020z * cb0_030z;
  float _709 = cb0_020w * cb0_030w;
  float _715 = cb0_019x * cb0_029x;
  float _716 = cb0_019y * cb0_029y;
  float _717 = cb0_019z * cb0_029z;
  float _718 = cb0_019w * cb0_029w;
  float _724 = cb0_018x * cb0_028x;
  float _725 = cb0_018y * cb0_028y;
  float _726 = cb0_018z * cb0_028z;
  float _727 = cb0_018w * cb0_028w;
  float _733 = cb0_017x * cb0_027x;
  float _734 = cb0_017y * cb0_027y;
  float _735 = cb0_017z * cb0_027z;
  float _736 = cb0_017w * cb0_027w;
  float _737 = _733 * _736;
  float _738 = _734 * _736;
  float _739 = _735 * _736;
  float _740 = _737 * _515;
  float _741 = _738 * _516;
  float _742 = _739 * _517;
  float _743 = _740 + _441;
  float _744 = _741 + _441;
  float _745 = _742 + _441;
  float _746 = max(0.0f, _743);
  float _747 = max(0.0f, _744);
  float _748 = max(0.0f, _745);
  float _749 = _724 * _727;
  float _750 = _725 * _727;
  float _751 = _726 * _727;
  float _752 = _746 * 5.55555534362793f;
  float _753 = _747 * 5.55555534362793f;
  float _754 = _748 * 5.55555534362793f;
  float _755 = log2(_752);
  float _756 = log2(_753);
  float _757 = log2(_754);
  float _758 = _749 * _755;
  float _759 = _750 * _756;
  float _760 = _751 * _757;
  float _761 = exp2(_758);
  float _762 = exp2(_759);
  float _763 = exp2(_760);
  float _764 = _761 * 0.18000000715255737f;
  float _765 = _762 * 0.18000000715255737f;
  float _766 = _763 * 0.18000000715255737f;
  float _767 = _715 * _718;
  float _768 = _716 * _718;
  float _769 = _717 * _718;
  float _770 = 1.0f / _767;
  float _771 = 1.0f / _768;
  float _772 = 1.0f / _769;
  float _773 = log2(_764);
  float _774 = log2(_765);
  float _775 = log2(_766);
  float _776 = _773 * _770;
  float _777 = _774 * _771;
  float _778 = _775 * _772;
  float _779 = exp2(_776);
  float _780 = exp2(_777);
  float _781 = exp2(_778);
  float _782 = _706 * _709;
  float _783 = _707 * _709;
  float _784 = _708 * _709;
  float _785 = _782 * _779;
  float _786 = _783 * _780;
  float _787 = _784 * _781;
  float _788 = _697 + _700;
  float _789 = _698 + _700;
  float _790 = _699 + _700;
  float _791 = _788 + _785;
  float _792 = _789 + _786;
  float _793 = _790 + _787;
  float _794 = _578 - _691;
  float _795 = _579 * _569;
  float _796 = _579 * _570;
  float _797 = _579 * _571;
  float _798 = _791 * _794;
  float _799 = _792 * _794;
  float _800 = _793 * _794;
  float _801 = _691 * _679;
  float _802 = _691 * _680;
  float _803 = _691 * _681;
  float _804 = _801 + _795;
  float _805 = _804 + _798;
  float _806 = _802 + _796;
  float _807 = _806 + _799;
  float _808 = _803 + _797;
  float _809 = _808 + _800;
  // CUSTOM: Scene Grading strength for the game's color correction
  if (nte::UseCustomSceneGrading(cb0_044w)) {
    _805 = lerp(_438, _805, RENODX_COLOR_GRADE_STRENGTH);
    _807 = lerp(_439, _807, RENODX_COLOR_GRADE_STRENGTH);
    _809 = lerp(_440, _809, RENODX_COLOR_GRADE_STRENGTH);
  }
  float _822 = _805 * (WorkingColorSpace_192[0].x);
  float _823 = mad((WorkingColorSpace_192[0].y), _807, _822);
  float _824 = mad((WorkingColorSpace_192[0].z), _809, _823);
  float _825 = (WorkingColorSpace_192[1].x) * _805;
  float _826 = mad((WorkingColorSpace_192[1].y), _807, _825);
  float _827 = mad((WorkingColorSpace_192[1].z), _809, _826);
  float _828 = (WorkingColorSpace_192[2].x) * _805;
  float _829 = mad((WorkingColorSpace_192[2].y), _807, _828);
  float _830 = mad((WorkingColorSpace_192[2].z), _809, _829);
  float _832 = _805 * 0.9386394023895264f;
  float _833 = mad(-4.540197551250458e-09f, _807, _832);
  float _834 = mad(0.061360642313957214f, _809, _833);
  float _835 = _805 * 6.775371730327606e-08f;
  float _836 = mad(0.8307942152023315f, _807, _835);
  float _837 = mad(0.169205904006958f, _809, _836);
  float _838 = _805 * -9.313225746154785e-10f;
  float _839 = mad(-2.3283064365386963e-10f, _807, _838);
  float _840 = _834 - _805;
  float _841 = _837 - _807;
  float _842 = _840 * cb0_038z;
  float _843 = _841 * cb0_038z;
  float _844 = _839 * cb0_038z;
  float _845 = _842 + _805;
  float _846 = _843 + _807;
  float _847 = _844 + _809;
  float _857 = cb0_040w - cb0_041y;
  float _858 = _857 * cb0_041z;
  float _859 = _858 / cb0_041x;
  float _860 = _845 - cb0_041y;
  float _861 = cb0_041x * _860;
  float _862 = _861 + cb0_041y;
  float _863 = _845 / cb0_041y;
  float _864 = log2(_863);
  float _865 = _864 * cb0_042x;
  float _866 = exp2(_865);
  float _867 = _866 * cb0_041y;
  float _868 = _867 + cb0_041w;
  float _869 = _859 * cb0_041x;
  float _870 = _869 + cb0_041y;
  float _871 = cb0_040w * cb0_041x;
  float _872 = cb0_040w - _870;
  float _873 = _871 / _872;
  float _874 = _860 - _859;
  float _875 = _874 * _873;
  float _876 = -0.0f - _875;
  float _877 = _876 / cb0_040w;
  float _878 = _877 * 1.442694067955017f;
  float _879 = exp2(_878);
  float _880 = _879 * _872;
  float _881 = cb0_040w - _880;
  bool _882 = !(_845 <= 0.0f);
  if (_882) {
    bool _884 = !(_845 >= cb0_041y);
    if (_884) {
      float _886 = _863 * _863;
      float _887 = _886 * 3.0f;
      float _888 = _863 * 2.0f;
      float _889 = _887 - _888;
      _891 = _889;
    } else {
      _891 = 1.0f;
    }
  } else {
    _891 = 0.0f;
  }
  float _892 = 1.0f - _891;
  float _893 = _859 + cb0_041y;
  bool _894 = !(_845 <= _893);
  if (_894) {
    float _896 = cb0_041y + 0.0010000000474974513f;
    float _897 = _896 + _859;
    bool _898 = !(_845 >= _897);
    if (_898) {
      float _900 = _845 - _893;
      float _901 = _900 * 999.9999389648438f;
      _903 = _901;
    } else {
      _903 = 1.0f;
    }
  } else {
    _903 = 0.0f;
  }
  float _904 = _891 - _903;
  float _905 = _892 * _868;
  float _906 = _904 * _862;
  float _907 = _903 * _881;
  float _908 = _846 - cb0_041y;
  float _909 = cb0_041x * _908;
  float _910 = _909 + cb0_041y;
  float _911 = _846 / cb0_041y;
  float _912 = log2(_911);
  float _913 = _912 * cb0_042x;
  float _914 = exp2(_913);
  float _915 = _914 * cb0_041y;
  float _916 = _915 + cb0_041w;
  float _917 = _908 - _859;
  float _918 = _917 * _873;
  float _919 = -0.0f - _918;
  float _920 = _919 / cb0_040w;
  float _921 = _920 * 1.442694067955017f;
  float _922 = exp2(_921);
  float _923 = _922 * _872;
  float _924 = cb0_040w - _923;
  bool _925 = !(_846 <= 0.0f);
  if (_925) {
    bool _927 = !(_846 >= cb0_041y);
    if (_927) {
      float _929 = _911 * _911;
      float _930 = _929 * 3.0f;
      float _931 = _911 * 2.0f;
      float _932 = _930 - _931;
      _934 = _932;
    } else {
      _934 = 1.0f;
    }
  } else {
    _934 = 0.0f;
  }
  float _935 = 1.0f - _934;
  bool _936 = !(_846 <= _893);
  if (_936) {
    float _938 = cb0_041y + 0.0010000000474974513f;
    float _939 = _938 + _859;
    bool _940 = !(_846 >= _939);
    if (_940) {
      float _942 = _846 - _893;
      float _943 = _942 * 999.9999389648438f;
      _945 = _943;
    } else {
      _945 = 1.0f;
    }
  } else {
    _945 = 0.0f;
  }
  float _946 = _934 - _945;
  float _947 = _935 * _916;
  float _948 = _946 * _910;
  float _949 = _945 * _924;
  float _950 = _847 - cb0_041y;
  float _951 = cb0_041x * _950;
  float _952 = _951 + cb0_041y;
  float _953 = _847 / cb0_041y;
  float _954 = log2(_953);
  float _955 = _954 * cb0_042x;
  float _956 = exp2(_955);
  float _957 = _956 * cb0_041y;
  float _958 = _957 + cb0_041w;
  float _959 = _950 - _859;
  float _960 = _959 * _873;
  float _961 = -0.0f - _960;
  float _962 = _961 / cb0_040w;
  float _963 = _962 * 1.442694067955017f;
  float _964 = exp2(_963);
  float _965 = _964 * _872;
  float _966 = cb0_040w - _965;
  bool _967 = !(_847 <= 0.0f);
  if (_967) {
    bool _969 = !(_847 >= cb0_041y);
    if (_969) {
      float _971 = _953 * _953;
      float _972 = _971 * 3.0f;
      float _973 = _953 * 2.0f;
      float _974 = _972 - _973;
      _976 = _974;
    } else {
      _976 = 1.0f;
    }
  } else {
    _976 = 0.0f;
  }
  float _977 = 1.0f - _976;
  bool _978 = !(_847 <= _893);
  if (_978) {
    float _980 = cb0_041y + 0.0010000000474974513f;
    float _981 = _980 + _859;
    bool _982 = !(_847 >= _981);
    if (_982) {
      float _984 = _847 - _893;
      float _985 = _984 * 999.9999389648438f;
      _987 = _985;
    } else {
      _987 = 1.0f;
    }
  } else {
    _987 = 0.0f;
  }
  float _988 = _976 - _987;
  float _989 = _977 * _958;
  float _990 = _988 * _952;
  float _991 = _987 * _966;
  float _994 = _905 - _845;
  float _995 = _994 + _907;
  float _996 = _995 + _906;
  float _997 = _947 - _846;
  float _998 = _997 + _949;
  float _999 = _998 + _948;
  float _1000 = _989 - _847;
  float _1001 = _1000 + _991;
  float _1002 = _1001 + _990;
  // CUSTOM: extend the Gran Turismo curve above the vanilla shoulder (_996.. hold curve output minus input)
  if (nte::UseCustomLut(cb0_044w)) {
    float3 custom_input = float3(_845, _846, _847);
    float3 custom_curve = nte::ExtendGranTurismoCurve(
        custom_input, float3(_996, _999, _1002) + custom_input, cb0_041x, cb0_041y, _893);
    _996 = custom_curve.r - _845;
    _999 = custom_curve.g - _846;
    _1002 = custom_curve.b - _847;
  }
  float _1003 = cb0_039x * _996;
  float _1004 = cb0_039x * _999;
  float _1005 = _1002 * cb0_039x;
  float _1006 = _1003 + _845;
  float _1007 = _1004 + _846;
  float _1008 = _1005 + _847;
  float _1009 = _1006 * 1.065374732017517f;
  float _1010 = mad(1.451815478503704e-06f, _1007, _1009);
  float _1011 = mad(-0.06537103652954102f, _1008, _1010);
  float _1012 = _1006 * -2.57161445915699e-07f;
  float _1013 = mad(1.2036634683609009f, _1007, _1012);
  float _1014 = mad(-0.20366770029067993f, _1008, _1013);
  float _1015 = _1006 * 1.862645149230957e-08f;
  float _1016 = mad(2.0954757928848267e-08f, _1007, _1015);
  float _1017 = mad(0.9999996423721313f, _1008, _1016);
  float _1018 = _1011 - _1006;
  float _1019 = _1014 - _1007;
  float _1020 = _1017 - _1008;
  float _1021 = _1018 * cb0_038z;
  float _1022 = _1019 * cb0_038z;
  float _1023 = _1020 * cb0_038z;
  float _1024 = _1021 + _1006;
  float _1025 = _1022 + _1007;
  float _1026 = _1023 + _1008;
  float _1027 = (WorkingColorSpace_192[0].x) * _1024;
  float _1028 = mad((WorkingColorSpace_192[0].y), _1025, _1027);
  float _1029 = mad((WorkingColorSpace_192[0].z), _1026, _1028);
  float _1030 = (WorkingColorSpace_192[1].x) * _1024;
  float _1031 = mad((WorkingColorSpace_192[1].y), _1025, _1030);
  float _1032 = mad((WorkingColorSpace_192[1].z), _1026, _1031);
  float _1033 = (WorkingColorSpace_192[2].x) * _1024;
  float _1034 = mad((WorkingColorSpace_192[2].y), _1025, _1033);
  float _1035 = mad((WorkingColorSpace_192[2].z), _1026, _1034);
  float _1036 = max(0.0f, _1029);
  float _1037 = max(0.0f, _1032);
  float _1038 = max(0.0f, _1035);
  float _1041 = cb0_043x * _1036;
  float _1042 = cb0_043x * _1037;
  float _1043 = cb0_043x * _1038;
  float _1046 = cb0_043y + _1041;
  float _1047 = _1046 * _1036;
  float _1048 = _1047 + cb0_043z;
  float _1049 = cb0_043y + _1042;
  float _1050 = _1049 * _1037;
  float _1051 = _1050 + cb0_043z;
  float _1052 = cb0_043y + _1043;
  float _1053 = _1052 * _1038;
  float _1054 = _1053 + cb0_043z;
  float _1064 = cb0_016x * _1048;
  float _1065 = cb0_016y * _1051;
  float _1066 = cb0_016z * _1054;
  float _1067 = cb0_015x - _1064;
  float _1068 = cb0_015y - _1065;
  float _1069 = cb0_015z - _1066;
  float _1070 = _1067 * cb0_015w;
  float _1071 = _1068 * cb0_015w;
  float _1072 = _1069 * cb0_015w;
  float _1073 = _1070 + _1064;
  float _1074 = _1071 + _1065;
  float _1075 = _1072 + _1066;
  float _1076 = cb0_016x * _824;
  float _1077 = cb0_016y * _827;
  float _1078 = cb0_016z * _830;
  float _1079 = cb0_015x - _1076;
  float _1080 = cb0_015y - _1077;
  float _1081 = cb0_015z - _1078;
  float _1082 = _1079 * cb0_015w;
  float _1083 = _1080 * cb0_015w;
  float _1084 = _1081 * cb0_015w;
  float _1085 = _1082 + _1076;
  float _1086 = _1083 + _1077;
  float _1087 = _1084 + _1078;
  float _1090 = max(0.0f, _1073);
  float _1091 = max(0.0f, _1074);
  float _1092 = max(0.0f, _1075);
  float _1093 = log2(_1090);
  float _1094 = log2(_1091);
  float _1095 = log2(_1092);
  float _1096 = _1093 * cb0_044y;
  float _1097 = _1094 * cb0_044y;
  float _1098 = _1095 * cb0_044y;
  float _1099 = exp2(_1096);
  float _1100 = exp2(_1097);
  float _1101 = exp2(_1098);
  // CUSTOM: encode for the HDR LUT with the configured peak and game brightness
  if (nte::UseCustomLut(cb0_044w)) {
    return nte::GenerateLutOutput(
        float3(_1099, _1100, _1101),
        float3x3(WorkingColorSpace_128[0].xyz, WorkingColorSpace_128[1].xyz, WorkingColorSpace_128[2].xyz),
        WorkingColorSpace_384 != 0);
  }
  bool _1104 = (cb0_044w == 0);
  [branch]
  if (_1104) {
    bool _1108 = (WorkingColorSpace_384 == 0);
    do {
      if (_1108) {
        float _1114 = (WorkingColorSpace_128[0].x) * _1099;
        float _1115 = mad((WorkingColorSpace_128[0].y), _1100, _1114);
        float _1116 = mad((WorkingColorSpace_128[0].z), _1101, _1115);
        float _1117 = (WorkingColorSpace_128[1].x) * _1099;
        float _1118 = mad((WorkingColorSpace_128[1].y), _1100, _1117);
        float _1119 = mad((WorkingColorSpace_128[1].z), _1101, _1118);
        float _1120 = (WorkingColorSpace_128[2].x) * _1099;
        float _1121 = mad((WorkingColorSpace_128[2].y), _1100, _1120);
        float _1122 = mad((WorkingColorSpace_128[2].z), _1101, _1121);
        float _1123 = _1116 * _50;
        float _1124 = mad(_51, _1119, _1123);
        float _1125 = mad(_52, _1122, _1124);
        float _1126 = _1116 * _53;
        float _1127 = mad(_54, _1119, _1126);
        float _1128 = mad(_55, _1122, _1127);
        float _1129 = _1116 * _56;
        float _1130 = mad(_57, _1119, _1129);
        float _1131 = mad(_58, _1122, _1130);
        _1133 = _1125;
        _1134 = _1128;
        _1135 = _1131;
      } else {
        _1133 = _1099;
        _1134 = _1100;
        _1135 = _1101;
      }
      bool _1136 = (_1133 < 0.0031306699384003878f);
      do {
        if (_1136) {
          float _1138 = _1133 * 12.920000076293945f;
          _1146 = _1138;
        } else {
          float _1140 = log2(_1133);
          float _1141 = _1140 * 0.4166666567325592f;
          float _1142 = exp2(_1141);
          float _1143 = _1142 * 1.0549999475479126f;
          float _1144 = _1143 + -0.054999999701976776f;
          _1146 = _1144;
        }
        bool _1147 = (_1134 < 0.0031306699384003878f);
        do {
          if (_1147) {
            float _1149 = _1134 * 12.920000076293945f;
            _1157 = _1149;
          } else {
            float _1151 = log2(_1134);
            float _1152 = _1151 * 0.4166666567325592f;
            float _1153 = exp2(_1152);
            float _1154 = _1153 * 1.0549999475479126f;
            float _1155 = _1154 + -0.054999999701976776f;
            _1157 = _1155;
          }
          bool _1158 = (_1135 < 0.0031306699384003878f);
          if (_1158) {
            float _1160 = _1135 * 12.920000076293945f;
            _2678 = _1146;
            _2679 = _1157;
            _2680 = _1160;
          } else {
            float _1162 = log2(_1135);
            float _1163 = _1162 * 0.4166666567325592f;
            float _1164 = exp2(_1163);
            float _1165 = _1164 * 1.0549999475479126f;
            float _1166 = _1165 + -0.054999999701976776f;
            _2678 = _1146;
            _2679 = _1157;
            _2680 = _1166;
          }
        } while (false);
      } while (false);
    } while (false);
  } else {
    bool _1168 = (cb0_044w == 1);
    if (_1168) {
      float _1174 = (WorkingColorSpace_128[0].x) * _1099;
      float _1175 = mad((WorkingColorSpace_128[0].y), _1100, _1174);
      float _1176 = mad((WorkingColorSpace_128[0].z), _1101, _1175);
      float _1177 = (WorkingColorSpace_128[1].x) * _1099;
      float _1178 = mad((WorkingColorSpace_128[1].y), _1100, _1177);
      float _1179 = mad((WorkingColorSpace_128[1].z), _1101, _1178);
      float _1180 = (WorkingColorSpace_128[2].x) * _1099;
      float _1181 = mad((WorkingColorSpace_128[2].y), _1100, _1180);
      float _1182 = mad((WorkingColorSpace_128[2].z), _1101, _1181);
      float _1183 = _1176 * _50;
      float _1184 = mad(_51, _1179, _1183);
      float _1185 = mad(_52, _1182, _1184);
      float _1186 = _1176 * _53;
      float _1187 = mad(_54, _1179, _1186);
      float _1188 = mad(_55, _1182, _1187);
      float _1189 = _1176 * _56;
      float _1190 = mad(_57, _1179, _1189);
      float _1191 = mad(_58, _1182, _1190);
      float _1192 = max(_1185, 0.017999999225139618f);
      float _1193 = max(_1188, 0.017999999225139618f);
      float _1194 = max(_1191, 0.017999999225139618f);
      float _1195 = log2(_1192);
      float _1196 = log2(_1193);
      float _1197 = log2(_1194);
      float _1198 = _1195 * 0.44999998807907104f;
      float _1199 = _1196 * 0.44999998807907104f;
      float _1200 = _1197 * 0.44999998807907104f;
      float _1201 = exp2(_1198);
      float _1202 = exp2(_1199);
      float _1203 = exp2(_1200);
      float _1204 = _1201 * 1.0989999771118164f;
      float _1205 = _1202 * 1.0989999771118164f;
      float _1206 = _1203 * 1.0989999771118164f;
      float _1207 = _1204 + -0.0989999994635582f;
      float _1208 = _1205 + -0.0989999994635582f;
      float _1209 = _1206 + -0.0989999994635582f;
      float _1210 = _1185 * 4.5f;
      float _1211 = _1188 * 4.5f;
      float _1212 = _1191 * 4.5f;
      float _1213 = min(_1210, _1207);
      float _1214 = min(_1211, _1208);
      float _1215 = min(_1212, _1209);
      _2678 = _1213;
      _2679 = _1214;
      _2680 = _1215;
    } else {
      uint _1217 = (int)(cb0_044w) + -3u;
      bool _1218 = ((uint)_1217 < (uint)2);
      if (_1218) {
        _8[0] = cb0_010x;
        _8[1] = cb0_010y;
        _8[2] = cb0_010z;
        _8[3] = cb0_010w;
        _8[4] = cb0_012x;
        _8[5] = cb0_012x;
        _9[0] = cb0_011x;
        _9[1] = cb0_011y;
        _9[2] = cb0_011z;
        _9[3] = cb0_011w;
        _9[4] = cb0_012y;
        _9[5] = cb0_012y;
        float _1266 = cb0_012z * _1085;
        float _1267 = cb0_012z * _1086;
        float _1268 = cb0_012z * _1087;
        float _1269 = (WorkingColorSpace_256[0].x) * _1266;
        float _1270 = mad((WorkingColorSpace_256[0].y), _1267, _1269);
        float _1271 = mad((WorkingColorSpace_256[0].z), _1268, _1270);
        float _1272 = (WorkingColorSpace_256[1].x) * _1266;
        float _1273 = mad((WorkingColorSpace_256[1].y), _1267, _1272);
        float _1274 = mad((WorkingColorSpace_256[1].z), _1268, _1273);
        float _1275 = (WorkingColorSpace_256[2].x) * _1266;
        float _1276 = mad((WorkingColorSpace_256[2].y), _1267, _1275);
        float _1277 = mad((WorkingColorSpace_256[2].z), _1268, _1276);
        float _1278 = _1271 * 1.4514392614364624f;
        float _1279 = mad(-0.2365107536315918f, _1274, _1278);
        float _1280 = mad(-0.21492856740951538f, _1277, _1279);
        float _1281 = _1271 * -0.07655377686023712f;
        float _1282 = mad(1.17622971534729f, _1274, _1281);
        float _1283 = mad(-0.09967592358589172f, _1277, _1282);
        float _1284 = _1271 * 0.008316148072481155f;
        float _1285 = mad(-0.006032449658960104f, _1274, _1284);
        float _1286 = mad(0.9977163076400757f, _1277, _1285);
        float _1287 = max(_1283, _1286);
        float _1288 = max(_1280, _1287);
        bool _1289 = (_1288 < 1.000000013351432e-10f);
        do {
          if (!_1289) {
            bool _1291 = (_1271 < 0.0f);
            bool _1292 = (_1274 < 0.0f);
            bool _1293 = (_1277 < 0.0f);
            bool _1294 = _1291 || _1292;
            bool _1295 = _1294 || _1293;
            if (!_1295) {
              float _1297 = _1288 - _1280;
              float _1298 = abs(_1288);
              float _1299 = _1297 / _1298;
              float _1300 = _1288 - _1283;
              float _1301 = _1300 / _1298;
              float _1302 = _1288 - _1286;
              float _1303 = _1302 / _1298;
              bool _1304 = (_1299 < 0.8149999976158142f);
              do {
                if (!_1304) {
                  float _1306 = _1299 + -0.8149999976158142f;
                  float _1307 = _1306 * 3.0552830696105957f;
                  float _1308 = log2(_1307);
                  float _1309 = _1308 * 1.2000000476837158f;
                  float _1310 = exp2(_1309);
                  float _1311 = _1310 + 1.0f;
                  float _1312 = log2(_1311);
                  float _1313 = _1312 * 0.8333333134651184f;
                  float _1314 = exp2(_1313);
                  float _1315 = _1306 / _1314;
                  float _1316 = _1315 + 0.8149999976158142f;
                  _1318 = _1316;
                } else {
                  _1318 = _1299;
                }
                bool _1319 = (_1301 < 0.8029999732971191f);
                do {
                  if (!_1319) {
                    float _1321 = _1301 + -0.8029999732971191f;
                    float _1322 = _1321 * 3.4972610473632812f;
                    float _1323 = log2(_1322);
                    float _1324 = _1323 * 1.2000000476837158f;
                    float _1325 = exp2(_1324);
                    float _1326 = _1325 + 1.0f;
                    float _1327 = log2(_1326);
                    float _1328 = _1327 * 0.8333333134651184f;
                    float _1329 = exp2(_1328);
                    float _1330 = _1321 / _1329;
                    float _1331 = _1330 + 0.8029999732971191f;
                    _1333 = _1331;
                  } else {
                    _1333 = _1301;
                  }
                  bool _1334 = (_1303 < 0.8799999952316284f);
                  do {
                    if (!_1334) {
                      float _1336 = _1303 + -0.8799999952316284f;
                      float _1337 = _1336 * 6.810994625091553f;
                      float _1338 = log2(_1337);
                      float _1339 = _1338 * 1.2000000476837158f;
                      float _1340 = exp2(_1339);
                      float _1341 = _1340 + 1.0f;
                      float _1342 = log2(_1341);
                      float _1343 = _1342 * 0.8333333134651184f;
                      float _1344 = exp2(_1343);
                      float _1345 = _1336 / _1344;
                      float _1346 = _1345 + 0.8799999952316284f;
                      _1348 = _1346;
                    } else {
                      _1348 = _1303;
                    }
                    float _1349 = _1298 * _1318;
                    float _1350 = _1288 - _1349;
                    float _1351 = _1298 * _1333;
                    float _1352 = _1288 - _1351;
                    float _1353 = _1298 * _1348;
                    float _1354 = _1288 - _1353;
                    _1356 = _1350;
                    _1357 = _1352;
                    _1358 = _1354;
                  } while (false);
                } while (false);
              } while (false);
            } else {
              _1356 = _1280;
              _1357 = _1283;
              _1358 = _1286;
            }
          } else {
            _1356 = _1280;
            _1357 = _1283;
            _1358 = _1286;
          }
          float _1359 = _1356 * 0.6954522132873535f;
          float _1360 = mad(0.14067870378494263f, _1357, _1359);
          float _1361 = mad(0.16386906802654266f, _1358, _1360);
          float _1362 = _1356 * 0.044794563204050064f;
          float _1363 = mad(0.8596711158752441f, _1357, _1362);
          float _1364 = mad(0.0955343171954155f, _1358, _1363);
          float _1365 = _1356 * -0.005525882821530104f;
          float _1366 = mad(0.004025210160762072f, _1357, _1365);
          float _1367 = mad(1.0015007257461548f, _1358, _1366);
          float _1368 = _1361 - _1271;
          float _1369 = _1364 - _1274;
          float _1370 = _1367 - _1277;
          float _1371 = _1368 * cb0_012w;
          float _1372 = _1369 * cb0_012w;
          float _1373 = _1370 * cb0_012w;
          float _1374 = _1371 + _1271;
          float _1375 = _1372 + _1274;
          float _1376 = _1373 + _1277;
          float _1377 = min(_1374, _1375);
          float _1378 = min(_1377, _1376);
          float _1379 = max(_1374, _1375);
          float _1380 = max(_1379, _1376);
          float _1381 = max(_1380, 1.000000013351432e-10f);
          float _1382 = max(_1378, 1.000000013351432e-10f);
          float _1383 = _1381 - _1382;
          float _1384 = max(_1380, 0.009999999776482582f);
          float _1385 = _1383 / _1384;
          float _1386 = _1376 - _1375;
          float _1387 = _1386 * _1376;
          float _1388 = _1375 - _1374;
          float _1389 = _1388 * _1375;
          float _1390 = _1387 + _1389;
          float _1391 = _1374 - _1376;
          float _1392 = _1391 * _1374;
          float _1393 = _1390 + _1392;
          float _1394 = sqrt(_1393);
          float _1395 = _1394 * 1.75f;
          float _1396 = _1375 + _1374;
          float _1397 = _1396 + _1376;
          float _1398 = _1397 + _1395;
          float _1399 = _1398 * 0.3333333432674408f;
          float _1400 = _1385 + -0.4000000059604645f;
          float _1401 = _1400 * 5.0f;
          float _1402 = _1400 * 2.5f;
          float _1403 = abs(_1402);
          float _1404 = 1.0f - _1403;
          float _1405 = max(_1404, 0.0f);
          bool _1406 = (_1401 > 0.0f);
          bool _1407 = (_1401 < 0.0f);
          int _1408 = (int)(uint)(_1406);
          int _1409 = (int)(uint)(_1407);
          int _1410 = _1408 - _1409;
          float _1411 = float((int)(_1410));
          float _1412 = _1405 * _1405;
          float _1413 = 1.0f - _1412;
          float _1414 = _1411 * _1413;
          float _1415 = _1414 + 1.0f;
          float _1416 = _1415 * 0.02500000037252903f;
          bool _1417 = !(_1399 <= 0.0533333346247673f);
          do {
            if (_1417) {
              bool _1419 = !(_1399 >= 0.1599999964237213f);
              if (_1419) {
                float _1421 = 0.23999999463558197f / _1398;
                float _1422 = _1421 + -0.5f;
                float _1423 = _1422 * _1416;
                _1425 = _1423;
              } else {
                _1425 = 0.0f;
              }
            } else {
              _1425 = _1416;
            }
            float _1426 = _1425 + 1.0f;
            float _1427 = _1426 * _1374;
            float _1428 = _1426 * _1375;
            float _1429 = _1426 * _1376;
            bool _1430 = (_1427 == _1428);
            bool _1431 = (_1428 == _1429);
            bool _1432 = _1430 && _1431;
            do {
              if (!_1432) {
                float _1434 = _1427 * 2.0f;
                float _1435 = _1434 - _1428;
                float _1436 = _1435 - _1429;
                float _1437 = _1375 - _1376;
                float _1438 = _1437 * 1.7320507764816284f;
                float _1439 = _1438 * _1426;
                float _1440 = _1439 / _1436;
                float _1441 = atan(_1440);
                float _1442 = _1441 + 3.1415927410125732f;
                float _1443 = _1441 + -3.1415927410125732f;
                bool _1444 = (_1436 < 0.0f);
                bool _1445 = (_1436 == 0.0f);
                bool _1446 = (_1439 >= 0.0f);
                bool _1447 = (_1439 < 0.0f);
                bool _1448 = _1446 && _1444;
                float _1449 = select(_1448, _1442, _1441);
                bool _1450 = _1447 && _1444;
                float _1451 = select(_1450, _1443, _1449);
                bool _1452 = _1447 && _1445;
                bool _1453 = _1446 && _1445;
                float _1454 = _1451 * 57.2957763671875f;
                float _1455 = select(_1452, -90.0f, _1454);
                float _1456 = select(_1453, 90.0f, _1455);
                _1458 = _1456;
              } else {
                _1458 = 0.0f;
              }
              bool _1459 = (_1458 < 0.0f);
              float _1460 = _1458 + 360.0f;
              float _1461 = select(_1459, _1460, _1458);
              float _1462 = max(_1461, 0.0f);
              float _1463 = min(_1462, 360.0f);
              bool _1464 = (_1463 < -180.0f);
              do {
                if (_1464) {
                  float _1466 = _1463 + 360.0f;
                  _1472 = _1466;
                } else {
                  bool _1468 = (_1463 > 180.0f);
                  if (_1468) {
                    float _1470 = _1463 + -360.0f;
                    _1472 = _1470;
                  } else {
                    _1472 = _1463;
                  }
                }
                bool _1473 = (_1472 > -67.5f);
                bool _1474 = (_1472 < 67.5f);
                bool _1475 = _1473 && _1474;
                do {
                  if (_1475) {
                    float _1477 = _1472 + 67.5f;
                    float _1478 = _1477 * 0.029629629105329514f;
                    int _1479 = int(_1478);
                    float _1480 = float((int)(_1479));
                    float _1481 = _1478 - _1480;
                    float _1482 = _1481 * _1481;
                    float _1483 = _1482 * _1481;
                    bool _1484 = (_1479 == 3);
                    if (_1484) {
                      float _1486 = _1483 * 0.1666666716337204f;
                      float _1487 = _1482 * 0.5f;
                      float _1488 = _1481 * 0.5f;
                      float _1489 = 0.1666666716337204f - _1488;
                      float _1490 = _1489 + _1487;
                      float _1491 = _1490 - _1486;
                      _1511 = _1491;
                    } else {
                      bool _1493 = (_1479 == 2);
                      if (_1493) {
                        float _1495 = _1483 * 0.5f;
                        float _1496 = 0.6666666865348816f - _1482;
                        float _1497 = _1496 + _1495;
                        _1511 = _1497;
                      } else {
                        bool _1499 = (_1479 == 1);
                        if (_1499) {
                          float _1501 = _1483 * -0.5f;
                          float _1502 = _1482 + _1481;
                          float _1503 = _1502 * 0.5f;
                          float _1504 = _1501 + 0.1666666716337204f;
                          float _1505 = _1504 + _1503;
                          _1511 = _1505;
                        } else {
                          bool _1507 = (_1479 == 0);
                          float _1508 = _1483 * 0.1666666716337204f;
                          float _1509 = select(_1507, _1508, 0.0f);
                          _1511 = _1509;
                        }
                      }
                    }
                  } else {
                    _1511 = 0.0f;
                  }
                  float _1512 = 0.029999999329447746f - _1427;
                  float _1513 = _1385 * 0.27000001072883606f;
                  float _1514 = _1513 * _1512;
                  float _1515 = _1514 * _1511;
                  float _1516 = _1515 + _1427;
                  float _1517 = max(_1516, 0.0f);
                  float _1518 = max(_1428, 0.0f);
                  float _1519 = max(_1429, 0.0f);
                  float _1520 = min(_1517, 65535.0f);
                  float _1521 = min(_1518, 65535.0f);
                  float _1522 = min(_1519, 65535.0f);
                  float _1523 = _1520 * 1.4514392614364624f;
                  float _1524 = mad(-0.2365107536315918f, _1521, _1523);
                  float _1525 = mad(-0.21492856740951538f, _1522, _1524);
                  float _1526 = _1520 * -0.07655377686023712f;
                  float _1527 = mad(1.17622971534729f, _1521, _1526);
                  float _1528 = mad(-0.09967592358589172f, _1522, _1527);
                  float _1529 = _1520 * 0.008316148072481155f;
                  float _1530 = mad(-0.006032449658960104f, _1521, _1529);
                  float _1531 = mad(0.9977163076400757f, _1522, _1530);
                  float _1532 = max(_1525, 0.0f);
                  float _1533 = max(_1528, 0.0f);
                  float _1534 = max(_1531, 0.0f);
                  float _1535 = min(_1532, 65504.0f);
                  float _1536 = min(_1533, 65504.0f);
                  float _1537 = min(_1534, 65504.0f);
                  float _1538 = dot(float3(_1535, _1536, _1537), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                  float _1539 = _1535 - _1538;
                  float _1540 = _1536 - _1538;
                  float _1541 = _1537 - _1538;
                  float _1542 = _1539 * 0.9599999785423279f;
                  float _1543 = _1540 * 0.9599999785423279f;
                  float _1544 = _1541 * 0.9599999785423279f;
                  float _1545 = _1542 + _1538;
                  float _1546 = _1543 + _1538;
                  float _1547 = _1544 + _1538;
                  _16[0] = cb0_010x;
                  _16[1] = cb0_010y;
                  _16[2] = cb0_010z;
                  _16[3] = cb0_010w;
                  _16[4] = cb0_012x;
                  _16[5] = cb0_012x;
                  _17[0] = cb0_011x;
                  _17[1] = cb0_011y;
                  _17[2] = cb0_011z;
                  _17[3] = cb0_011w;
                  _17[4] = cb0_012y;
                  _17[5] = cb0_012y;
                  float _1560 = max(_1545, 1.000000013351432e-10f);
                  float _1561 = log2(_1560);
                  float _1562 = _1561 * 0.3010300099849701f;
                  float _1563 = log2(cb0_008x);
                  float _1564 = _1563 * 0.3010300099849701f;
                  bool _1565 = !(_1562 <= _1564);
                  do {
                    if (!_1565) {
                      float _1567 = log2(cb0_008y);
                      float _1568 = _1567 * 0.3010300099849701f;
                      _1633 = _1568;
                    } else {
                      bool _1570 = (_1562 > _1564);
                      float _1571 = log2(cb0_009x);
                      float _1572 = _1571 * 0.3010300099849701f;
                      bool _1573 = (_1562 < _1572);
                      bool _1574 = _1570 && _1573;
                      if (_1574) {
                        float _1576 = _1561 - _1563;
                        float _1577 = _1576 * 0.9030900001525879f;
                        float _1578 = _1571 - _1563;
                        float _1579 = _1578 * 0.3010300099849701f;
                        float _1580 = _1577 / _1579;
                        int _1581 = int(_1580);
                        float _1582 = float((int)(_1581));
                        float _1583 = _1580 - _1582;
                        float _1585 = _16[_1581];
                        int _1586 = _1581 + 1;
                        float _1588 = _16[_1586];
                        int _1589 = _1581 + 2;
                        float _1591 = _16[_1589];
                        float _1592 = _1583 * _1583;
                        float _1593 = _1585 * 0.5f;
                        float _1594 = mad(_1588, -1.0f, _1593);
                        float _1595 = mad(_1591, 0.5f, _1594);
                        float _1596 = _1588 - _1585;
                        float _1597 = mad(_1588, 0.5f, _1593);
                        float _1598 = dot(float3(_1592, _1583, 1.0f), float3(_1595, _1596, _1597));
                        _1633 = _1598;
                      } else {
                        bool _1600 = !(_1562 >= _1572);
                        do {
                          if (!_1600) {
                            float _1602 = log2(cb0_008z);
                            float _1603 = _1602 * 0.3010300099849701f;
                            bool _1604 = (_1562 < _1603);
                            if (_1604) {
                              float _1606 = _1561 - _1571;
                              float _1607 = _1606 * 0.9030900001525879f;
                              float _1608 = _1602 - _1571;
                              float _1609 = _1608 * 0.3010300099849701f;
                              float _1610 = _1607 / _1609;
                              int _1611 = int(_1610);
                              float _1612 = float((int)(_1611));
                              float _1613 = _1610 - _1612;
                              float _1615 = _17[_1611];
                              int _1616 = _1611 + 1;
                              float _1618 = _17[_1616];
                              int _1619 = _1611 + 2;
                              float _1621 = _17[_1619];
                              float _1622 = _1613 * _1613;
                              float _1623 = _1615 * 0.5f;
                              float _1624 = mad(_1618, -1.0f, _1623);
                              float _1625 = mad(_1621, 0.5f, _1624);
                              float _1626 = _1618 - _1615;
                              float _1627 = mad(_1618, 0.5f, _1623);
                              float _1628 = dot(float3(_1622, _1613, 1.0f), float3(_1625, _1626, _1627));
                              _1633 = _1628;
                              break;
                            }
                          }
                          float _1630 = log2(cb0_008w);
                          float _1631 = _1630 * 0.3010300099849701f;
                          _1633 = _1631;
                        } while (false);
                      }
                    }
                    float _1634 = _1633 * 3.321928024291992f;
                    float _1635 = exp2(_1634);
                    _18[0] = cb0_011x;
                    _18[1] = cb0_011y;
                    _18[2] = cb0_011z;
                    _18[3] = cb0_011w;
                    _18[4] = cb0_012y;
                    _18[5] = cb0_012y;
                    float _1642 = max(_1546, 1.000000013351432e-10f);
                    float _1643 = log2(_1642);
                    float _1644 = _1643 * 0.3010300099849701f;
                    bool _1645 = !(_1644 <= _1564);
                    do {
                      if (!_1645) {
                        float _1647 = log2(cb0_008y);
                        float _1648 = _1647 * 0.3010300099849701f;
                        _1713 = _1648;
                      } else {
                        bool _1650 = (_1644 > _1564);
                        float _1651 = log2(cb0_009x);
                        float _1652 = _1651 * 0.3010300099849701f;
                        bool _1653 = (_1644 < _1652);
                        bool _1654 = _1650 && _1653;
                        if (_1654) {
                          float _1656 = _1643 - _1563;
                          float _1657 = _1656 * 0.9030900001525879f;
                          float _1658 = _1651 - _1563;
                          float _1659 = _1658 * 0.3010300099849701f;
                          float _1660 = _1657 / _1659;
                          int _1661 = int(_1660);
                          float _1662 = float((int)(_1661));
                          float _1663 = _1660 - _1662;
                          float _1665 = _8[_1661];
                          int _1666 = _1661 + 1;
                          float _1668 = _8[_1666];
                          int _1669 = _1661 + 2;
                          float _1671 = _8[_1669];
                          float _1672 = _1663 * _1663;
                          float _1673 = _1665 * 0.5f;
                          float _1674 = mad(_1668, -1.0f, _1673);
                          float _1675 = mad(_1671, 0.5f, _1674);
                          float _1676 = _1668 - _1665;
                          float _1677 = mad(_1668, 0.5f, _1673);
                          float _1678 = dot(float3(_1672, _1663, 1.0f), float3(_1675, _1676, _1677));
                          _1713 = _1678;
                        } else {
                          bool _1680 = !(_1644 >= _1652);
                          do {
                            if (!_1680) {
                              float _1682 = log2(cb0_008z);
                              float _1683 = _1682 * 0.3010300099849701f;
                              bool _1684 = (_1644 < _1683);
                              if (_1684) {
                                float _1686 = _1643 - _1651;
                                float _1687 = _1686 * 0.9030900001525879f;
                                float _1688 = _1682 - _1651;
                                float _1689 = _1688 * 0.3010300099849701f;
                                float _1690 = _1687 / _1689;
                                int _1691 = int(_1690);
                                float _1692 = float((int)(_1691));
                                float _1693 = _1690 - _1692;
                                float _1695 = _18[_1691];
                                int _1696 = _1691 + 1;
                                float _1698 = _18[_1696];
                                int _1699 = _1691 + 2;
                                float _1701 = _18[_1699];
                                float _1702 = _1693 * _1693;
                                float _1703 = _1695 * 0.5f;
                                float _1704 = mad(_1698, -1.0f, _1703);
                                float _1705 = mad(_1701, 0.5f, _1704);
                                float _1706 = _1698 - _1695;
                                float _1707 = mad(_1698, 0.5f, _1703);
                                float _1708 = dot(float3(_1702, _1693, 1.0f), float3(_1705, _1706, _1707));
                                _1713 = _1708;
                                break;
                              }
                            }
                            float _1710 = log2(cb0_008w);
                            float _1711 = _1710 * 0.3010300099849701f;
                            _1713 = _1711;
                          } while (false);
                        }
                      }
                      float _1714 = _1713 * 3.321928024291992f;
                      float _1715 = exp2(_1714);
                      float _1716 = max(_1547, 1.000000013351432e-10f);
                      float _1717 = log2(_1716);
                      float _1718 = _1717 * 0.3010300099849701f;
                      bool _1719 = !(_1718 <= _1564);
                      do {
                        if (!_1719) {
                          float _1721 = log2(cb0_008y);
                          float _1722 = _1721 * 0.3010300099849701f;
                          _1787 = _1722;
                        } else {
                          bool _1724 = (_1718 > _1564);
                          float _1725 = log2(cb0_009x);
                          float _1726 = _1725 * 0.3010300099849701f;
                          bool _1727 = (_1718 < _1726);
                          bool _1728 = _1724 && _1727;
                          if (_1728) {
                            float _1730 = _1717 - _1563;
                            float _1731 = _1730 * 0.9030900001525879f;
                            float _1732 = _1725 - _1563;
                            float _1733 = _1732 * 0.3010300099849701f;
                            float _1734 = _1731 / _1733;
                            int _1735 = int(_1734);
                            float _1736 = float((int)(_1735));
                            float _1737 = _1734 - _1736;
                            float _1739 = _8[_1735];
                            int _1740 = _1735 + 1;
                            float _1742 = _8[_1740];
                            int _1743 = _1735 + 2;
                            float _1745 = _8[_1743];
                            float _1746 = _1737 * _1737;
                            float _1747 = _1739 * 0.5f;
                            float _1748 = mad(_1742, -1.0f, _1747);
                            float _1749 = mad(_1745, 0.5f, _1748);
                            float _1750 = _1742 - _1739;
                            float _1751 = mad(_1742, 0.5f, _1747);
                            float _1752 = dot(float3(_1746, _1737, 1.0f), float3(_1749, _1750, _1751));
                            _1787 = _1752;
                          } else {
                            bool _1754 = !(_1718 >= _1726);
                            do {
                              if (!_1754) {
                                float _1756 = log2(cb0_008z);
                                float _1757 = _1756 * 0.3010300099849701f;
                                bool _1758 = (_1718 < _1757);
                                if (_1758) {
                                  float _1760 = _1717 - _1725;
                                  float _1761 = _1760 * 0.9030900001525879f;
                                  float _1762 = _1756 - _1725;
                                  float _1763 = _1762 * 0.3010300099849701f;
                                  float _1764 = _1761 / _1763;
                                  int _1765 = int(_1764);
                                  float _1766 = float((int)(_1765));
                                  float _1767 = _1764 - _1766;
                                  float _1769 = _9[_1765];
                                  int _1770 = _1765 + 1;
                                  float _1772 = _9[_1770];
                                  int _1773 = _1765 + 2;
                                  float _1775 = _9[_1773];
                                  float _1776 = _1767 * _1767;
                                  float _1777 = _1769 * 0.5f;
                                  float _1778 = mad(_1772, -1.0f, _1777);
                                  float _1779 = mad(_1775, 0.5f, _1778);
                                  float _1780 = _1772 - _1769;
                                  float _1781 = mad(_1772, 0.5f, _1777);
                                  float _1782 = dot(float3(_1776, _1767, 1.0f), float3(_1779, _1780, _1781));
                                  _1787 = _1782;
                                  break;
                                }
                              }
                              float _1784 = log2(cb0_008w);
                              float _1785 = _1784 * 0.3010300099849701f;
                              _1787 = _1785;
                            } while (false);
                          }
                        }
                        float _1788 = _1787 * 3.321928024291992f;
                        float _1789 = exp2(_1788);
                        float _1790 = _1635 - cb0_008y;
                        float _1791 = cb0_008w - cb0_008y;
                        float _1792 = _1790 / _1791;
                        float _1793 = _1715 - cb0_008y;
                        float _1794 = _1793 / _1791;
                        float _1795 = _1789 - cb0_008y;
                        float _1796 = _1795 / _1791;
                        float _1797 = _1792 * 0.6624541878700256f;
                        float _1798 = mad(0.13400420546531677f, _1794, _1797);
                        float _1799 = mad(0.15618768334388733f, _1796, _1798);
                        float _1800 = _1792 * 0.2722287178039551f;
                        float _1801 = mad(0.6740817427635193f, _1794, _1800);
                        float _1802 = mad(0.053689517080783844f, _1796, _1801);
                        float _1803 = _1792 * -0.005574649665504694f;
                        float _1804 = mad(0.00406073359772563f, _1794, _1803);
                        float _1805 = mad(1.0103391408920288f, _1796, _1804);
                        float _1806 = _1799 * 1.6410233974456787f;
                        float _1807 = mad(-0.32480329275131226f, _1802, _1806);
                        float _1808 = mad(-0.23642469942569733f, _1805, _1807);
                        float _1809 = _1799 * -0.663662850856781f;
                        float _1810 = mad(1.6153316497802734f, _1802, _1809);
                        float _1811 = mad(0.016756348311901093f, _1805, _1810);
                        float _1812 = _1799 * 0.011721894145011902f;
                        float _1813 = mad(-0.008284442126750946f, _1802, _1812);
                        float _1814 = mad(0.9883948564529419f, _1805, _1813);
                        float _1815 = max(_1808, 0.0f);
                        float _1816 = max(_1811, 0.0f);
                        float _1817 = max(_1814, 0.0f);
                        float _1818 = min(_1815, 1.0f);
                        float _1819 = min(_1816, 1.0f);
                        float _1820 = min(_1817, 1.0f);
                        float _1821 = _1818 * 0.6624541878700256f;
                        float _1822 = mad(0.13400420546531677f, _1819, _1821);
                        float _1823 = mad(0.15618768334388733f, _1820, _1822);
                        float _1824 = _1818 * 0.2722287178039551f;
                        float _1825 = mad(0.6740817427635193f, _1819, _1824);
                        float _1826 = mad(0.053689517080783844f, _1820, _1825);
                        float _1827 = _1818 * -0.005574649665504694f;
                        float _1828 = mad(0.00406073359772563f, _1819, _1827);
                        float _1829 = mad(1.0103391408920288f, _1820, _1828);
                        float _1830 = _1823 * 1.6410233974456787f;
                        float _1831 = mad(-0.32480329275131226f, _1826, _1830);
                        float _1832 = mad(-0.23642469942569733f, _1829, _1831);
                        float _1833 = _1823 * -0.663662850856781f;
                        float _1834 = mad(1.6153316497802734f, _1826, _1833);
                        float _1835 = mad(0.016756348311901093f, _1829, _1834);
                        float _1836 = _1823 * 0.011721894145011902f;
                        float _1837 = mad(-0.008284442126750946f, _1826, _1836);
                        float _1838 = mad(0.9883948564529419f, _1829, _1837);
                        float _1839 = max(_1832, 0.0f);
                        float _1840 = max(_1835, 0.0f);
                        float _1841 = max(_1838, 0.0f);
                        float _1842 = min(_1839, 65535.0f);
                        float _1843 = min(_1840, 65535.0f);
                        float _1844 = min(_1841, 65535.0f);
                        float _1845 = _1842 * cb0_008w;
                        float _1846 = _1843 * cb0_008w;
                        float _1847 = _1844 * cb0_008w;
                        float _1848 = max(_1845, 0.0f);
                        float _1849 = max(_1846, 0.0f);
                        float _1850 = max(_1847, 0.0f);
                        float _1851 = min(_1848, 65535.0f);
                        float _1852 = min(_1849, 65535.0f);
                        float _1853 = min(_1850, 65535.0f);
                        float _1854 = _1851 * _50;
                        float _1855 = mad(_51, _1852, _1854);
                        float _1856 = mad(_52, _1853, _1855);
                        float _1857 = _1851 * _53;
                        float _1858 = mad(_54, _1852, _1857);
                        float _1859 = mad(_55, _1853, _1858);
                        float _1860 = _1851 * _56;
                        float _1861 = mad(_57, _1852, _1860);
                        float _1862 = mad(_58, _1853, _1861);
                        float _1863 = _1856 * 9.999999747378752e-05f;
                        float _1864 = _1859 * 9.999999747378752e-05f;
                        float _1865 = _1862 * 9.999999747378752e-05f;
                        float _1866 = log2(_1863);
                        float _1867 = log2(_1864);
                        float _1868 = log2(_1865);
                        float _1869 = _1866 * 0.1593017578125f;
                        float _1870 = _1867 * 0.1593017578125f;
                        float _1871 = _1868 * 0.1593017578125f;
                        float _1872 = exp2(_1869);
                        float _1873 = exp2(_1870);
                        float _1874 = exp2(_1871);
                        float _1875 = _1872 * 18.8515625f;
                        float _1876 = _1873 * 18.8515625f;
                        float _1877 = _1874 * 18.8515625f;
                        float _1878 = _1875 + 0.8359375f;
                        float _1879 = _1876 + 0.8359375f;
                        float _1880 = _1877 + 0.8359375f;
                        float _1881 = _1872 * 18.6875f;
                        float _1882 = _1873 * 18.6875f;
                        float _1883 = _1874 * 18.6875f;
                        float _1884 = _1881 + 1.0f;
                        float _1885 = _1882 + 1.0f;
                        float _1886 = _1883 + 1.0f;
                        float _1887 = 1.0f / _1884;
                        float _1888 = 1.0f / _1885;
                        float _1889 = 1.0f / _1886;
                        float _1890 = _1887 * _1878;
                        float _1891 = _1888 * _1879;
                        float _1892 = _1889 * _1880;
                        float _1893 = log2(_1890);
                        float _1894 = log2(_1891);
                        float _1895 = log2(_1892);
                        float _1896 = _1893 * 78.84375f;
                        float _1897 = _1894 * 78.84375f;
                        float _1898 = _1895 * 78.84375f;
                        float _1899 = exp2(_1896);
                        float _1900 = exp2(_1897);
                        float _1901 = exp2(_1898);
                        _2678 = _1899;
                        _2679 = _1900;
                        _2680 = _1901;
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } while (false);
      } else {
        uint _1903 = (int)(cb0_044w) + -5u;
        bool _1904 = ((uint)_1903 < (uint)2);
        if (_1904) {
          float _1940 = cb0_012z * _1085;
          float _1941 = cb0_012z * _1086;
          float _1942 = cb0_012z * _1087;
          float _1943 = (WorkingColorSpace_256[0].x) * _1940;
          float _1944 = mad((WorkingColorSpace_256[0].y), _1941, _1943);
          float _1945 = mad((WorkingColorSpace_256[0].z), _1942, _1944);
          float _1946 = (WorkingColorSpace_256[1].x) * _1940;
          float _1947 = mad((WorkingColorSpace_256[1].y), _1941, _1946);
          float _1948 = mad((WorkingColorSpace_256[1].z), _1942, _1947);
          float _1949 = (WorkingColorSpace_256[2].x) * _1940;
          float _1950 = mad((WorkingColorSpace_256[2].y), _1941, _1949);
          float _1951 = mad((WorkingColorSpace_256[2].z), _1942, _1950);
          float _1952 = _1945 * 1.4514392614364624f;
          float _1953 = mad(-0.2365107536315918f, _1948, _1952);
          float _1954 = mad(-0.21492856740951538f, _1951, _1953);
          float _1955 = _1945 * -0.07655377686023712f;
          float _1956 = mad(1.17622971534729f, _1948, _1955);
          float _1957 = mad(-0.09967592358589172f, _1951, _1956);
          float _1958 = _1945 * 0.008316148072481155f;
          float _1959 = mad(-0.006032449658960104f, _1948, _1958);
          float _1960 = mad(0.9977163076400757f, _1951, _1959);
          float _1961 = max(_1957, _1960);
          float _1962 = max(_1954, _1961);
          bool _1963 = (_1962 < 1.000000013351432e-10f);
          do {
            if (!_1963) {
              bool _1965 = (_1945 < 0.0f);
              bool _1966 = (_1948 < 0.0f);
              bool _1967 = (_1951 < 0.0f);
              bool _1968 = _1965 || _1966;
              bool _1969 = _1968 || _1967;
              if (!_1969) {
                float _1971 = _1962 - _1954;
                float _1972 = abs(_1962);
                float _1973 = _1971 / _1972;
                float _1974 = _1962 - _1957;
                float _1975 = _1974 / _1972;
                float _1976 = _1962 - _1960;
                float _1977 = _1976 / _1972;
                bool _1978 = (_1973 < 0.8149999976158142f);
                do {
                  if (!_1978) {
                    float _1980 = _1973 + -0.8149999976158142f;
                    float _1981 = _1980 * 3.0552830696105957f;
                    float _1982 = log2(_1981);
                    float _1983 = _1982 * 1.2000000476837158f;
                    float _1984 = exp2(_1983);
                    float _1985 = _1984 + 1.0f;
                    float _1986 = log2(_1985);
                    float _1987 = _1986 * 0.8333333134651184f;
                    float _1988 = exp2(_1987);
                    float _1989 = _1980 / _1988;
                    float _1990 = _1989 + 0.8149999976158142f;
                    _1992 = _1990;
                  } else {
                    _1992 = _1973;
                  }
                  bool _1993 = (_1975 < 0.8029999732971191f);
                  do {
                    if (!_1993) {
                      float _1995 = _1975 + -0.8029999732971191f;
                      float _1996 = _1995 * 3.4972610473632812f;
                      float _1997 = log2(_1996);
                      float _1998 = _1997 * 1.2000000476837158f;
                      float _1999 = exp2(_1998);
                      float _2000 = _1999 + 1.0f;
                      float _2001 = log2(_2000);
                      float _2002 = _2001 * 0.8333333134651184f;
                      float _2003 = exp2(_2002);
                      float _2004 = _1995 / _2003;
                      float _2005 = _2004 + 0.8029999732971191f;
                      _2007 = _2005;
                    } else {
                      _2007 = _1975;
                    }
                    bool _2008 = (_1977 < 0.8799999952316284f);
                    do {
                      if (!_2008) {
                        float _2010 = _1977 + -0.8799999952316284f;
                        float _2011 = _2010 * 6.810994625091553f;
                        float _2012 = log2(_2011);
                        float _2013 = _2012 * 1.2000000476837158f;
                        float _2014 = exp2(_2013);
                        float _2015 = _2014 + 1.0f;
                        float _2016 = log2(_2015);
                        float _2017 = _2016 * 0.8333333134651184f;
                        float _2018 = exp2(_2017);
                        float _2019 = _2010 / _2018;
                        float _2020 = _2019 + 0.8799999952316284f;
                        _2022 = _2020;
                      } else {
                        _2022 = _1977;
                      }
                      float _2023 = _1972 * _1992;
                      float _2024 = _1962 - _2023;
                      float _2025 = _1972 * _2007;
                      float _2026 = _1962 - _2025;
                      float _2027 = _1972 * _2022;
                      float _2028 = _1962 - _2027;
                      _2030 = _2024;
                      _2031 = _2026;
                      _2032 = _2028;
                    } while (false);
                  } while (false);
                } while (false);
              } else {
                _2030 = _1954;
                _2031 = _1957;
                _2032 = _1960;
              }
            } else {
              _2030 = _1954;
              _2031 = _1957;
              _2032 = _1960;
            }
            float _2033 = _2030 * 0.6954522132873535f;
            float _2034 = mad(0.14067870378494263f, _2031, _2033);
            float _2035 = mad(0.16386906802654266f, _2032, _2034);
            float _2036 = _2030 * 0.044794563204050064f;
            float _2037 = mad(0.8596711158752441f, _2031, _2036);
            float _2038 = mad(0.0955343171954155f, _2032, _2037);
            float _2039 = _2030 * -0.005525882821530104f;
            float _2040 = mad(0.004025210160762072f, _2031, _2039);
            float _2041 = mad(1.0015007257461548f, _2032, _2040);
            float _2042 = _2035 - _1945;
            float _2043 = _2038 - _1948;
            float _2044 = _2041 - _1951;
            float _2045 = _2042 * cb0_012w;
            float _2046 = _2043 * cb0_012w;
            float _2047 = _2044 * cb0_012w;
            float _2048 = _2045 + _1945;
            float _2049 = _2046 + _1948;
            float _2050 = _2047 + _1951;
            float _2051 = min(_2048, _2049);
            float _2052 = min(_2051, _2050);
            float _2053 = max(_2048, _2049);
            float _2054 = max(_2053, _2050);
            float _2055 = max(_2054, 1.000000013351432e-10f);
            float _2056 = max(_2052, 1.000000013351432e-10f);
            float _2057 = _2055 - _2056;
            float _2058 = max(_2054, 0.009999999776482582f);
            float _2059 = _2057 / _2058;
            float _2060 = _2050 - _2049;
            float _2061 = _2060 * _2050;
            float _2062 = _2049 - _2048;
            float _2063 = _2062 * _2049;
            float _2064 = _2061 + _2063;
            float _2065 = _2048 - _2050;
            float _2066 = _2065 * _2048;
            float _2067 = _2064 + _2066;
            float _2068 = sqrt(_2067);
            float _2069 = _2068 * 1.75f;
            float _2070 = _2049 + _2048;
            float _2071 = _2070 + _2050;
            float _2072 = _2071 + _2069;
            float _2073 = _2072 * 0.3333333432674408f;
            float _2074 = _2059 + -0.4000000059604645f;
            float _2075 = _2074 * 5.0f;
            float _2076 = _2074 * 2.5f;
            float _2077 = abs(_2076);
            float _2078 = 1.0f - _2077;
            float _2079 = max(_2078, 0.0f);
            bool _2080 = (_2075 > 0.0f);
            bool _2081 = (_2075 < 0.0f);
            int _2082 = (int)(uint)(_2080);
            int _2083 = (int)(uint)(_2081);
            int _2084 = _2082 - _2083;
            float _2085 = float((int)(_2084));
            float _2086 = _2079 * _2079;
            float _2087 = 1.0f - _2086;
            float _2088 = _2085 * _2087;
            float _2089 = _2088 + 1.0f;
            float _2090 = _2089 * 0.02500000037252903f;
            bool _2091 = !(_2073 <= 0.0533333346247673f);
            do {
              if (_2091) {
                bool _2093 = !(_2073 >= 0.1599999964237213f);
                if (_2093) {
                  float _2095 = 0.23999999463558197f / _2072;
                  float _2096 = _2095 + -0.5f;
                  float _2097 = _2096 * _2090;
                  _2099 = _2097;
                } else {
                  _2099 = 0.0f;
                }
              } else {
                _2099 = _2090;
              }
              float _2100 = _2099 + 1.0f;
              float _2101 = _2100 * _2048;
              float _2102 = _2100 * _2049;
              float _2103 = _2100 * _2050;
              bool _2104 = (_2101 == _2102);
              bool _2105 = (_2102 == _2103);
              bool _2106 = _2104 && _2105;
              do {
                if (!_2106) {
                  float _2108 = _2101 * 2.0f;
                  float _2109 = _2108 - _2102;
                  float _2110 = _2109 - _2103;
                  float _2111 = _2049 - _2050;
                  float _2112 = _2111 * 1.7320507764816284f;
                  float _2113 = _2112 * _2100;
                  float _2114 = _2113 / _2110;
                  float _2115 = atan(_2114);
                  float _2116 = _2115 + 3.1415927410125732f;
                  float _2117 = _2115 + -3.1415927410125732f;
                  bool _2118 = (_2110 < 0.0f);
                  bool _2119 = (_2110 == 0.0f);
                  bool _2120 = (_2113 >= 0.0f);
                  bool _2121 = (_2113 < 0.0f);
                  bool _2122 = _2120 && _2118;
                  float _2123 = select(_2122, _2116, _2115);
                  bool _2124 = _2121 && _2118;
                  float _2125 = select(_2124, _2117, _2123);
                  bool _2126 = _2121 && _2119;
                  bool _2127 = _2120 && _2119;
                  float _2128 = _2125 * 57.2957763671875f;
                  float _2129 = select(_2126, -90.0f, _2128);
                  float _2130 = select(_2127, 90.0f, _2129);
                  _2132 = _2130;
                } else {
                  _2132 = 0.0f;
                }
                bool _2133 = (_2132 < 0.0f);
                float _2134 = _2132 + 360.0f;
                float _2135 = select(_2133, _2134, _2132);
                float _2136 = max(_2135, 0.0f);
                float _2137 = min(_2136, 360.0f);
                bool _2138 = (_2137 < -180.0f);
                do {
                  if (_2138) {
                    float _2140 = _2137 + 360.0f;
                    _2146 = _2140;
                  } else {
                    bool _2142 = (_2137 > 180.0f);
                    if (_2142) {
                      float _2144 = _2137 + -360.0f;
                      _2146 = _2144;
                    } else {
                      _2146 = _2137;
                    }
                  }
                  bool _2147 = (_2146 > -67.5f);
                  bool _2148 = (_2146 < 67.5f);
                  bool _2149 = _2147 && _2148;
                  do {
                    if (_2149) {
                      float _2151 = _2146 + 67.5f;
                      float _2152 = _2151 * 0.029629629105329514f;
                      int _2153 = int(_2152);
                      float _2154 = float((int)(_2153));
                      float _2155 = _2152 - _2154;
                      float _2156 = _2155 * _2155;
                      float _2157 = _2156 * _2155;
                      bool _2158 = (_2153 == 3);
                      if (_2158) {
                        float _2160 = _2157 * 0.1666666716337204f;
                        float _2161 = _2156 * 0.5f;
                        float _2162 = _2155 * 0.5f;
                        float _2163 = 0.1666666716337204f - _2162;
                        float _2164 = _2163 + _2161;
                        float _2165 = _2164 - _2160;
                        _2185 = _2165;
                      } else {
                        bool _2167 = (_2153 == 2);
                        if (_2167) {
                          float _2169 = _2157 * 0.5f;
                          float _2170 = 0.6666666865348816f - _2156;
                          float _2171 = _2170 + _2169;
                          _2185 = _2171;
                        } else {
                          bool _2173 = (_2153 == 1);
                          if (_2173) {
                            float _2175 = _2157 * -0.5f;
                            float _2176 = _2156 + _2155;
                            float _2177 = _2176 * 0.5f;
                            float _2178 = _2175 + 0.1666666716337204f;
                            float _2179 = _2178 + _2177;
                            _2185 = _2179;
                          } else {
                            bool _2181 = (_2153 == 0);
                            float _2182 = _2157 * 0.1666666716337204f;
                            float _2183 = select(_2181, _2182, 0.0f);
                            _2185 = _2183;
                          }
                        }
                      }
                    } else {
                      _2185 = 0.0f;
                    }
                    float _2186 = 0.029999999329447746f - _2101;
                    float _2187 = _2059 * 0.27000001072883606f;
                    float _2188 = _2187 * _2186;
                    float _2189 = _2188 * _2185;
                    float _2190 = _2189 + _2101;
                    float _2191 = max(_2190, 0.0f);
                    float _2192 = max(_2102, 0.0f);
                    float _2193 = max(_2103, 0.0f);
                    float _2194 = min(_2191, 65535.0f);
                    float _2195 = min(_2192, 65535.0f);
                    float _2196 = min(_2193, 65535.0f);
                    float _2197 = _2194 * 1.4514392614364624f;
                    float _2198 = mad(-0.2365107536315918f, _2195, _2197);
                    float _2199 = mad(-0.21492856740951538f, _2196, _2198);
                    float _2200 = _2194 * -0.07655377686023712f;
                    float _2201 = mad(1.17622971534729f, _2195, _2200);
                    float _2202 = mad(-0.09967592358589172f, _2196, _2201);
                    float _2203 = _2194 * 0.008316148072481155f;
                    float _2204 = mad(-0.006032449658960104f, _2195, _2203);
                    float _2205 = mad(0.9977163076400757f, _2196, _2204);
                    float _2206 = max(_2199, 0.0f);
                    float _2207 = max(_2202, 0.0f);
                    float _2208 = max(_2205, 0.0f);
                    float _2209 = min(_2206, 65504.0f);
                    float _2210 = min(_2207, 65504.0f);
                    float _2211 = min(_2208, 65504.0f);
                    float _2212 = dot(float3(_2209, _2210, _2211), float3(0.2722287178039551f, 0.6740817427635193f, 0.053689517080783844f));
                    float _2213 = _2209 - _2212;
                    float _2214 = _2210 - _2212;
                    float _2215 = _2211 - _2212;
                    float _2216 = _2213 * 0.9599999785423279f;
                    float _2217 = _2214 * 0.9599999785423279f;
                    float _2218 = _2215 * 0.9599999785423279f;
                    float _2219 = _2216 + _2212;
                    float _2220 = _2217 + _2212;
                    float _2221 = _2218 + _2212;
                    _14[0] = cb0_010x;
                    _14[1] = cb0_010y;
                    _14[2] = cb0_010z;
                    _14[3] = cb0_010w;
                    _14[4] = cb0_012x;
                    _14[5] = cb0_012x;
                    _15[0] = cb0_011x;
                    _15[1] = cb0_011y;
                    _15[2] = cb0_011z;
                    _15[3] = cb0_011w;
                    _15[4] = cb0_012y;
                    _15[5] = cb0_012y;
                    float _2234 = max(_2219, 1.000000013351432e-10f);
                    float _2235 = log2(_2234);
                    float _2236 = _2235 * 0.3010300099849701f;
                    float _2237 = log2(cb0_008x);
                    float _2238 = _2237 * 0.3010300099849701f;
                    bool _2239 = !(_2236 <= _2238);
                    do {
                      if (!_2239) {
                        float _2241 = log2(cb0_008y);
                        float _2242 = _2241 * 0.3010300099849701f;
                        _2307 = _2242;
                      } else {
                        bool _2244 = (_2236 > _2238);
                        float _2245 = log2(cb0_009x);
                        float _2246 = _2245 * 0.3010300099849701f;
                        bool _2247 = (_2236 < _2246);
                        bool _2248 = _2244 && _2247;
                        if (_2248) {
                          float _2250 = _2235 - _2237;
                          float _2251 = _2250 * 0.9030900001525879f;
                          float _2252 = _2245 - _2237;
                          float _2253 = _2252 * 0.3010300099849701f;
                          float _2254 = _2251 / _2253;
                          int _2255 = int(_2254);
                          float _2256 = float((int)(_2255));
                          float _2257 = _2254 - _2256;
                          float _2259 = _14[_2255];
                          int _2260 = _2255 + 1;
                          float _2262 = _14[_2260];
                          int _2263 = _2255 + 2;
                          float _2265 = _14[_2263];
                          float _2266 = _2257 * _2257;
                          float _2267 = _2259 * 0.5f;
                          float _2268 = mad(_2262, -1.0f, _2267);
                          float _2269 = mad(_2265, 0.5f, _2268);
                          float _2270 = _2262 - _2259;
                          float _2271 = mad(_2262, 0.5f, _2267);
                          float _2272 = dot(float3(_2266, _2257, 1.0f), float3(_2269, _2270, _2271));
                          _2307 = _2272;
                        } else {
                          bool _2274 = !(_2236 >= _2246);
                          do {
                            if (!_2274) {
                              float _2276 = log2(cb0_008z);
                              float _2277 = _2276 * 0.3010300099849701f;
                              bool _2278 = (_2236 < _2277);
                              if (_2278) {
                                float _2280 = _2235 - _2245;
                                float _2281 = _2280 * 0.9030900001525879f;
                                float _2282 = _2276 - _2245;
                                float _2283 = _2282 * 0.3010300099849701f;
                                float _2284 = _2281 / _2283;
                                int _2285 = int(_2284);
                                float _2286 = float((int)(_2285));
                                float _2287 = _2284 - _2286;
                                float _2289 = _15[_2285];
                                int _2290 = _2285 + 1;
                                float _2292 = _15[_2290];
                                int _2293 = _2285 + 2;
                                float _2295 = _15[_2293];
                                float _2296 = _2287 * _2287;
                                float _2297 = _2289 * 0.5f;
                                float _2298 = mad(_2292, -1.0f, _2297);
                                float _2299 = mad(_2295, 0.5f, _2298);
                                float _2300 = _2292 - _2289;
                                float _2301 = mad(_2292, 0.5f, _2297);
                                float _2302 = dot(float3(_2296, _2287, 1.0f), float3(_2299, _2300, _2301));
                                _2307 = _2302;
                                break;
                              }
                            }
                            float _2304 = log2(cb0_008w);
                            float _2305 = _2304 * 0.3010300099849701f;
                            _2307 = _2305;
                          } while (false);
                        }
                      }
                      float _2308 = _2307 * 3.321928024291992f;
                      float _2309 = exp2(_2308);
                      _10[0] = cb0_010x;
                      _10[1] = cb0_010y;
                      _10[2] = cb0_010z;
                      _10[3] = cb0_010w;
                      _10[4] = cb0_012x;
                      _10[5] = cb0_012x;
                      _11[0] = cb0_011x;
                      _11[1] = cb0_011y;
                      _11[2] = cb0_011z;
                      _11[3] = cb0_011w;
                      _11[4] = cb0_012y;
                      _11[5] = cb0_012y;
                      float _2322 = max(_2220, 1.000000013351432e-10f);
                      float _2323 = log2(_2322);
                      float _2324 = _2323 * 0.3010300099849701f;
                      bool _2325 = !(_2324 <= _2238);
                      do {
                        if (!_2325) {
                          float _2327 = log2(cb0_008y);
                          float _2328 = _2327 * 0.3010300099849701f;
                          _2393 = _2328;
                        } else {
                          bool _2330 = (_2324 > _2238);
                          float _2331 = log2(cb0_009x);
                          float _2332 = _2331 * 0.3010300099849701f;
                          bool _2333 = (_2324 < _2332);
                          bool _2334 = _2330 && _2333;
                          if (_2334) {
                            float _2336 = _2323 - _2237;
                            float _2337 = _2336 * 0.9030900001525879f;
                            float _2338 = _2331 - _2237;
                            float _2339 = _2338 * 0.3010300099849701f;
                            float _2340 = _2337 / _2339;
                            int _2341 = int(_2340);
                            float _2342 = float((int)(_2341));
                            float _2343 = _2340 - _2342;
                            float _2345 = _10[_2341];
                            int _2346 = _2341 + 1;
                            float _2348 = _10[_2346];
                            int _2349 = _2341 + 2;
                            float _2351 = _10[_2349];
                            float _2352 = _2343 * _2343;
                            float _2353 = _2345 * 0.5f;
                            float _2354 = mad(_2348, -1.0f, _2353);
                            float _2355 = mad(_2351, 0.5f, _2354);
                            float _2356 = _2348 - _2345;
                            float _2357 = mad(_2348, 0.5f, _2353);
                            float _2358 = dot(float3(_2352, _2343, 1.0f), float3(_2355, _2356, _2357));
                            _2393 = _2358;
                          } else {
                            bool _2360 = !(_2324 >= _2332);
                            do {
                              if (!_2360) {
                                float _2362 = log2(cb0_008z);
                                float _2363 = _2362 * 0.3010300099849701f;
                                bool _2364 = (_2324 < _2363);
                                if (_2364) {
                                  float _2366 = _2323 - _2331;
                                  float _2367 = _2366 * 0.9030900001525879f;
                                  float _2368 = _2362 - _2331;
                                  float _2369 = _2368 * 0.3010300099849701f;
                                  float _2370 = _2367 / _2369;
                                  int _2371 = int(_2370);
                                  float _2372 = float((int)(_2371));
                                  float _2373 = _2370 - _2372;
                                  float _2375 = _11[_2371];
                                  int _2376 = _2371 + 1;
                                  float _2378 = _11[_2376];
                                  int _2379 = _2371 + 2;
                                  float _2381 = _11[_2379];
                                  float _2382 = _2373 * _2373;
                                  float _2383 = _2375 * 0.5f;
                                  float _2384 = mad(_2378, -1.0f, _2383);
                                  float _2385 = mad(_2381, 0.5f, _2384);
                                  float _2386 = _2378 - _2375;
                                  float _2387 = mad(_2378, 0.5f, _2383);
                                  float _2388 = dot(float3(_2382, _2373, 1.0f), float3(_2385, _2386, _2387));
                                  _2393 = _2388;
                                  break;
                                }
                              }
                              float _2390 = log2(cb0_008w);
                              float _2391 = _2390 * 0.3010300099849701f;
                              _2393 = _2391;
                            } while (false);
                          }
                        }
                        float _2394 = _2393 * 3.321928024291992f;
                        float _2395 = exp2(_2394);
                        _12[0] = cb0_010x;
                        _12[1] = cb0_010y;
                        _12[2] = cb0_010z;
                        _12[3] = cb0_010w;
                        _12[4] = cb0_012x;
                        _12[5] = cb0_012x;
                        _13[0] = cb0_011x;
                        _13[1] = cb0_011y;
                        _13[2] = cb0_011z;
                        _13[3] = cb0_011w;
                        _13[4] = cb0_012y;
                        _13[5] = cb0_012y;
                        float _2408 = max(_2221, 1.000000013351432e-10f);
                        float _2409 = log2(_2408);
                        float _2410 = _2409 * 0.3010300099849701f;
                        bool _2411 = !(_2410 <= _2238);
                        do {
                          if (!_2411) {
                            float _2413 = log2(cb0_008y);
                            float _2414 = _2413 * 0.3010300099849701f;
                            _2479 = _2414;
                          } else {
                            bool _2416 = (_2410 > _2238);
                            float _2417 = log2(cb0_009x);
                            float _2418 = _2417 * 0.3010300099849701f;
                            bool _2419 = (_2410 < _2418);
                            bool _2420 = _2416 && _2419;
                            if (_2420) {
                              float _2422 = _2409 - _2237;
                              float _2423 = _2422 * 0.9030900001525879f;
                              float _2424 = _2417 - _2237;
                              float _2425 = _2424 * 0.3010300099849701f;
                              float _2426 = _2423 / _2425;
                              int _2427 = int(_2426);
                              float _2428 = float((int)(_2427));
                              float _2429 = _2426 - _2428;
                              float _2431 = _12[_2427];
                              int _2432 = _2427 + 1;
                              float _2434 = _12[_2432];
                              int _2435 = _2427 + 2;
                              float _2437 = _12[_2435];
                              float _2438 = _2429 * _2429;
                              float _2439 = _2431 * 0.5f;
                              float _2440 = mad(_2434, -1.0f, _2439);
                              float _2441 = mad(_2437, 0.5f, _2440);
                              float _2442 = _2434 - _2431;
                              float _2443 = mad(_2434, 0.5f, _2439);
                              float _2444 = dot(float3(_2438, _2429, 1.0f), float3(_2441, _2442, _2443));
                              _2479 = _2444;
                            } else {
                              bool _2446 = !(_2410 >= _2418);
                              do {
                                if (!_2446) {
                                  float _2448 = log2(cb0_008z);
                                  float _2449 = _2448 * 0.3010300099849701f;
                                  bool _2450 = (_2410 < _2449);
                                  if (_2450) {
                                    float _2452 = _2409 - _2417;
                                    float _2453 = _2452 * 0.9030900001525879f;
                                    float _2454 = _2448 - _2417;
                                    float _2455 = _2454 * 0.3010300099849701f;
                                    float _2456 = _2453 / _2455;
                                    int _2457 = int(_2456);
                                    float _2458 = float((int)(_2457));
                                    float _2459 = _2456 - _2458;
                                    float _2461 = _13[_2457];
                                    int _2462 = _2457 + 1;
                                    float _2464 = _13[_2462];
                                    int _2465 = _2457 + 2;
                                    float _2467 = _13[_2465];
                                    float _2468 = _2459 * _2459;
                                    float _2469 = _2461 * 0.5f;
                                    float _2470 = mad(_2464, -1.0f, _2469);
                                    float _2471 = mad(_2467, 0.5f, _2470);
                                    float _2472 = _2464 - _2461;
                                    float _2473 = mad(_2464, 0.5f, _2469);
                                    float _2474 = dot(float3(_2468, _2459, 1.0f), float3(_2471, _2472, _2473));
                                    _2479 = _2474;
                                    break;
                                  }
                                }
                                float _2476 = log2(cb0_008w);
                                float _2477 = _2476 * 0.3010300099849701f;
                                _2479 = _2477;
                              } while (false);
                            }
                          }
                          float _2480 = _2479 * 3.321928024291992f;
                          float _2481 = exp2(_2480);
                          float _2482 = _2309 - cb0_008y;
                          float _2483 = cb0_008w - cb0_008y;
                          float _2484 = _2482 / _2483;
                          float _2485 = _2395 - cb0_008y;
                          float _2486 = _2485 / _2483;
                          float _2487 = _2481 - cb0_008y;
                          float _2488 = _2487 / _2483;
                          float _2489 = _2484 * 0.6624541878700256f;
                          float _2490 = mad(0.13400420546531677f, _2486, _2489);
                          float _2491 = mad(0.15618768334388733f, _2488, _2490);
                          float _2492 = _2484 * 0.2722287178039551f;
                          float _2493 = mad(0.6740817427635193f, _2486, _2492);
                          float _2494 = mad(0.053689517080783844f, _2488, _2493);
                          float _2495 = _2484 * -0.005574649665504694f;
                          float _2496 = mad(0.00406073359772563f, _2486, _2495);
                          float _2497 = mad(1.0103391408920288f, _2488, _2496);
                          float _2498 = _2491 * 1.6410233974456787f;
                          float _2499 = mad(-0.32480329275131226f, _2494, _2498);
                          float _2500 = mad(-0.23642469942569733f, _2497, _2499);
                          float _2501 = _2491 * -0.663662850856781f;
                          float _2502 = mad(1.6153316497802734f, _2494, _2501);
                          float _2503 = mad(0.016756348311901093f, _2497, _2502);
                          float _2504 = _2491 * 0.011721894145011902f;
                          float _2505 = mad(-0.008284442126750946f, _2494, _2504);
                          float _2506 = mad(0.9883948564529419f, _2497, _2505);
                          float _2507 = max(_2500, 0.0f);
                          float _2508 = max(_2503, 0.0f);
                          float _2509 = max(_2506, 0.0f);
                          float _2510 = min(_2507, 1.0f);
                          float _2511 = min(_2508, 1.0f);
                          float _2512 = min(_2509, 1.0f);
                          float _2513 = _2510 * 0.6624541878700256f;
                          float _2514 = mad(0.13400420546531677f, _2511, _2513);
                          float _2515 = mad(0.15618768334388733f, _2512, _2514);
                          float _2516 = _2510 * 0.2722287178039551f;
                          float _2517 = mad(0.6740817427635193f, _2511, _2516);
                          float _2518 = mad(0.053689517080783844f, _2512, _2517);
                          float _2519 = _2510 * -0.005574649665504694f;
                          float _2520 = mad(0.00406073359772563f, _2511, _2519);
                          float _2521 = mad(1.0103391408920288f, _2512, _2520);
                          float _2522 = _2515 * 1.6410233974456787f;
                          float _2523 = mad(-0.32480329275131226f, _2518, _2522);
                          float _2524 = mad(-0.23642469942569733f, _2521, _2523);
                          float _2525 = _2515 * -0.663662850856781f;
                          float _2526 = mad(1.6153316497802734f, _2518, _2525);
                          float _2527 = mad(0.016756348311901093f, _2521, _2526);
                          float _2528 = _2515 * 0.011721894145011902f;
                          float _2529 = mad(-0.008284442126750946f, _2518, _2528);
                          float _2530 = mad(0.9883948564529419f, _2521, _2529);
                          float _2531 = max(_2524, 0.0f);
                          float _2532 = max(_2527, 0.0f);
                          float _2533 = max(_2530, 0.0f);
                          float _2534 = min(_2531, 65535.0f);
                          float _2535 = min(_2532, 65535.0f);
                          float _2536 = min(_2533, 65535.0f);
                          float _2537 = _2534 * cb0_008w;
                          float _2538 = _2535 * cb0_008w;
                          float _2539 = _2536 * cb0_008w;
                          float _2540 = max(_2537, 0.0f);
                          float _2541 = max(_2538, 0.0f);
                          float _2542 = max(_2539, 0.0f);
                          float _2543 = min(_2540, 65535.0f);
                          float _2544 = min(_2541, 65535.0f);
                          float _2545 = min(_2542, 65535.0f);
                          float _2546 = _2544 * 0.012500000186264515f;
                          float _2547 = _2545 * 0.012500000186264515f;
                          float _2548 = _2543 * 0.0213131383061409f;
                          float _2549 = mad(-0.6217921376228333f, _2546, _2548);
                          float _2550 = mad(-0.0832589864730835f, _2547, _2549);
                          float _2551 = _2543 * -0.0016282059950754046f;
                          float _2552 = mad(1.140804648399353f, _2546, _2551);
                          float _2553 = mad(-0.010548308491706848f, _2547, _2552);
                          float _2554 = _2543 * -0.00030004189466126263f;
                          float _2555 = mad(-0.1289689838886261f, _2546, _2554);
                          float _2556 = mad(1.1529725790023804f, _2547, _2555);
                          _2678 = _2550;
                          _2679 = _2553;
                          _2680 = _2556;
                        } while (false);
                      } while (false);
                    } while (false);
                  } while (false);
                } while (false);
              } while (false);
            } while (false);
          } while (false);
        } else {
          bool _2558 = (cb0_044w == 7);
          if (_2558) {
            float _2564 = (WorkingColorSpace_128[0].x) * _1085;
            float _2565 = mad((WorkingColorSpace_128[0].y), _1086, _2564);
            float _2566 = mad((WorkingColorSpace_128[0].z), _1087, _2565);
            float _2567 = (WorkingColorSpace_128[1].x) * _1085;
            float _2568 = mad((WorkingColorSpace_128[1].y), _1086, _2567);
            float _2569 = mad((WorkingColorSpace_128[1].z), _1087, _2568);
            float _2570 = (WorkingColorSpace_128[2].x) * _1085;
            float _2571 = mad((WorkingColorSpace_128[2].y), _1086, _2570);
            float _2572 = mad((WorkingColorSpace_128[2].z), _1087, _2571);
            float _2573 = _2566 * _50;
            float _2574 = mad(_51, _2569, _2573);
            float _2575 = mad(_52, _2572, _2574);
            float _2576 = _2566 * _53;
            float _2577 = mad(_54, _2569, _2576);
            float _2578 = mad(_55, _2572, _2577);
            float _2579 = _2566 * _56;
            float _2580 = mad(_57, _2569, _2579);
            float _2581 = mad(_58, _2572, _2580);
            float _2582 = _2575 * 9.999999747378752e-05f;
            float _2583 = _2578 * 9.999999747378752e-05f;
            float _2584 = _2581 * 9.999999747378752e-05f;
            float _2585 = log2(_2582);
            float _2586 = log2(_2583);
            float _2587 = log2(_2584);
            float _2588 = _2585 * 0.1593017578125f;
            float _2589 = _2586 * 0.1593017578125f;
            float _2590 = _2587 * 0.1593017578125f;
            float _2591 = exp2(_2588);
            float _2592 = exp2(_2589);
            float _2593 = exp2(_2590);
            float _2594 = _2591 * 18.8515625f;
            float _2595 = _2592 * 18.8515625f;
            float _2596 = _2593 * 18.8515625f;
            float _2597 = _2594 + 0.8359375f;
            float _2598 = _2595 + 0.8359375f;
            float _2599 = _2596 + 0.8359375f;
            float _2600 = _2591 * 18.6875f;
            float _2601 = _2592 * 18.6875f;
            float _2602 = _2593 * 18.6875f;
            float _2603 = _2600 + 1.0f;
            float _2604 = _2601 + 1.0f;
            float _2605 = _2602 + 1.0f;
            float _2606 = 1.0f / _2603;
            float _2607 = 1.0f / _2604;
            float _2608 = 1.0f / _2605;
            float _2609 = _2606 * _2597;
            float _2610 = _2607 * _2598;
            float _2611 = _2608 * _2599;
            float _2612 = log2(_2609);
            float _2613 = log2(_2610);
            float _2614 = log2(_2611);
            float _2615 = _2612 * 78.84375f;
            float _2616 = _2613 * 78.84375f;
            float _2617 = _2614 * 78.84375f;
            float _2618 = exp2(_2615);
            float _2619 = exp2(_2616);
            float _2620 = exp2(_2617);
            _2678 = _2618;
            _2679 = _2619;
            _2680 = _2620;
          } else {
            bool _2622 = (cb0_044w == 8);
            if (!_2622) {
              bool _2624 = (cb0_044w == 9);
              if (_2624) {
                float _2630 = (WorkingColorSpace_128[0].x) * _1073;
                float _2631 = mad((WorkingColorSpace_128[0].y), _1074, _2630);
                float _2632 = mad((WorkingColorSpace_128[0].z), _1075, _2631);
                float _2633 = (WorkingColorSpace_128[1].x) * _1073;
                float _2634 = mad((WorkingColorSpace_128[1].y), _1074, _2633);
                float _2635 = mad((WorkingColorSpace_128[1].z), _1075, _2634);
                float _2636 = (WorkingColorSpace_128[2].x) * _1073;
                float _2637 = mad((WorkingColorSpace_128[2].y), _1074, _2636);
                float _2638 = mad((WorkingColorSpace_128[2].z), _1075, _2637);
                float _2639 = _2632 * _50;
                float _2640 = mad(_51, _2635, _2639);
                float _2641 = mad(_52, _2638, _2640);
                float _2642 = _2632 * _53;
                float _2643 = mad(_54, _2635, _2642);
                float _2644 = mad(_55, _2638, _2643);
                float _2645 = _2632 * _56;
                float _2646 = mad(_57, _2635, _2645);
                float _2647 = mad(_58, _2638, _2646);
                _2678 = _2641;
                _2679 = _2644;
                _2680 = _2647;
              } else {
                float _2649 = (WorkingColorSpace_128[0].x) * _1099;
                float _2650 = mad((WorkingColorSpace_128[0].y), _1100, _2649);
                float _2651 = mad((WorkingColorSpace_128[0].z), _1101, _2650);
                float _2652 = (WorkingColorSpace_128[1].x) * _1099;
                float _2653 = mad((WorkingColorSpace_128[1].y), _1100, _2652);
                float _2654 = mad((WorkingColorSpace_128[1].z), _1101, _2653);
                float _2655 = (WorkingColorSpace_128[2].x) * _1099;
                float _2656 = mad((WorkingColorSpace_128[2].y), _1100, _2655);
                float _2657 = mad((WorkingColorSpace_128[2].z), _1101, _2656);
                float _2658 = _2651 * _50;
                float _2659 = mad(_51, _2654, _2658);
                float _2660 = mad(_52, _2657, _2659);
                float _2661 = _2651 * _53;
                float _2662 = mad(_54, _2654, _2661);
                float _2663 = mad(_55, _2657, _2662);
                float _2664 = _2651 * _56;
                float _2665 = mad(_57, _2654, _2664);
                float _2666 = mad(_58, _2657, _2665);
                float _2668 = log2(_2660);
                float _2669 = log2(_2663);
                float _2670 = log2(_2666);
                float _2671 = _2668 * cb0_044z;
                float _2672 = _2669 * cb0_044z;
                float _2673 = _2670 * cb0_044z;
                float _2674 = exp2(_2671);
                float _2675 = exp2(_2672);
                float _2676 = exp2(_2673);
                _2678 = _2674;
                _2679 = _2675;
                _2680 = _2676;
              }
            } else {
              _2678 = _1085;
              _2679 = _1086;
              _2680 = _1087;
            }
          }
        }
      }
    }
  }
  float _2681 = _2678 * 0.9523810148239136f;
  float _2682 = _2679 * 0.9523810148239136f;
  float _2683 = _2680 * 0.9523810148239136f;
  SV_Target.x = _2681;
  SV_Target.y = _2682;
  SV_Target.z = _2683;
  SV_Target.w = 0.0f;
  return SV_Target;
}

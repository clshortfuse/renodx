#include "../common.hlsli"

struct S_cbGlareStar {
  float4 avSampleWeights[16];
  float4 avSampleOffsets[16];
  float2 vPixelSize;
  float fStarScale;
};

cbuffer _cbGlareStar : register(b5) {
  S_cbGlareStar cbGlareStar : packoffset(c0);
};

// Places HDRStar_PS's eight taps, two per output.
void main(
    float4 POSITION: POSITION,
    float4 COLOR: COLOR,
    float2 TEXCOORD: TEXCOORD,
    out precise noperspective float4 SV_Position: SV_Position,
    out precise linear float4 TEXCOORD_0: TEXCOORD,
    out precise linear float4 TEXCOORD_1: TEXCOORD1,
    out precise linear float4 TEXCOORD_2: TEXCOORD2,
    out precise linear float4 TEXCOORD_3: TEXCOORD3) {
  SV_Position = POSITION;
  TEXCOORD_0 = TEXCOORD.xyxy + float4(cbGlareStar.avSampleOffsets[0].xy, cbGlareStar.avSampleOffsets[1].xy);
  TEXCOORD_1 = TEXCOORD.xyxy + float4(cbGlareStar.avSampleOffsets[2].xy, cbGlareStar.avSampleOffsets[3].xy);
  TEXCOORD_2 = TEXCOORD.xyxy + float4(cbGlareStar.avSampleOffsets[4].xy, cbGlareStar.avSampleOffsets[5].xy);
  TEXCOORD_3 = TEXCOORD.xyxy + float4(cbGlareStar.avSampleOffsets[6].xy, cbGlareStar.avSampleOffsets[7].xy);
}

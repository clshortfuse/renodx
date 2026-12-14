#include "./ui_brightness.hlsli"

float4 CBROPTest__packed0 : register(c1);
float fGUIAlphaMask : register(c2);
float4 fGUIColorScale : register(c3);
float4 fGUIAmbientColor : register(c4);
float fGUISaturation : register(c5);
float4 fGUISaturationParam : register(c6);

sampler2D SSGUI__tGUIBaseMap : register(s0);

struct PS_IN
{
    float4 color     : TEXCOORD0;
    float2 texcoord  : TEXCOORD1;
};

float LinearToSRGB1(float c)
{
    float lo = c * 12.92;
    float hi = pow(max(c, 0.0), 1.0 / 2.4) * 1.055 - 0.055;
    return (c <= 0.0031308) ? lo : hi;
}

float3 LinearToSRGB3(float3 c)
{
    return float3(
        LinearToSRGB1(c.r),
        LinearToSRGB1(c.g),
        LinearToSRGB1(c.b)
    );
}

float4 main(PS_IN i) : COLOR
{
    float4 gui = tex2D(SSGUI__tGUIBaseMap, i.texcoord);

    // Original:
    // texld r0, v1, s0
    // mul r0, r0, v0
    gui *= i.color;

    // Original:
    // mad r0, r0, fGUIColorScale, fGUIAmbientColor
    gui = gui * fGUIColorScale + fGUIAmbientColor;

    // Original saturation path:
    // dp3 luminance
    // lrp between original color and luminance
    // cmp based on fGUISaturation
    float luminance = dot(gui.rgb, float3(0.298900008, 0.586600006, 0.114500001));
    float3 saturated_rgb = lerp(gui.rgb, luminance.xxx, fGUISaturationParam.rgb);

    if (fGUISaturation > 0.0)
    {
        gui.rgb = saturated_rgb;
    }

    // Original alpha test:
    // kill when alpha is less/equal to CBROPTest__packed0.x
    if (gui.a <= CBROPTest__packed0.x)
    {
        discard;
    }

    if (UseSceneHDR()) {
        gui.rgb = LimitGameUIColor(CompressGameGamut(gui.rgb), GameUIWhiteRelative());
    }

    // Original linear to sRGB output
    gui.rgb = LinearToSRGB3(gui.rgb);

    return gui;
}

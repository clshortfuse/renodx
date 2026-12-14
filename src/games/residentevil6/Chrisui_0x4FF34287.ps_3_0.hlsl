#include "./ui_brightness.hlsli"

float fGlobalTransparency : register(c1);
float4 CBMaterial__packed0 : register(c2);
float3 fAlbedoColor : register(c3);

sampler2D SSAlbedoMap__tAlbedoMap : register(s0);

struct PS_IN
{
    float4 color      : TEXCOORD0;
    float4 texcoord1  : TEXCOORD1;
    float2 texcoord2  : TEXCOORD2;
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
    float4 tex = tex2D(SSAlbedoMap__tAlbedoMap, i.texcoord2);

    float4 o;

    // Original alpha path:
    // tex.a * vertex alpha * material alpha * global transparency
    o.a = tex.a * i.color.a * CBMaterial__packed0.w * fGlobalTransparency;

    // Original color path:
    // tex.rgb * fAlbedoColor
    float3 albedo = tex.rgb * fAlbedoColor.rgb;

    // Original material/vertex lighting/color multiplier:
    // pow(CBMaterial.rgb, 2.2) * vertex color.rgb * texcoord1.w
    float3 material_linear = pow(max(CBMaterial__packed0.rgb, 0.0), 2.2);
    float3 multiplier = material_linear * i.color.rgb * i.texcoord1.w;

    // Original shader multiplies albedo by this lighting/color value.
    float3 linear_color = albedo * multiplier;

    if (UseSceneHDR()) {
        linear_color = LimitGameUIColor(linear_color, GameUIWhiteRelative());
    }

    // ------------------------------------------------------------
    // Original linear to sRGB output
    // ------------------------------------------------------------

    o.rgb = LinearToSRGB3(linear_color);

    return o;
}
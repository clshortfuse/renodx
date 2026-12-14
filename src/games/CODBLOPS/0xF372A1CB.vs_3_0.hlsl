// D3D9 readback blit with the half-pixel correction.
float4 gInvTargetSize : register(c0);

struct VSInput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
};

struct VSOutput {
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
};

VSOutput main(VSInput input) {
    VSOutput output;
    output.position = input.position;
    output.position.xy += float2(-gInvTargetSize.x, gInvTargetSize.y)
                        * output.position.w;
    output.texcoord = input.texcoord;
    return output;
}

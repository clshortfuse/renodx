cbuffer ViewConstants : register(b1)
{
    float4 view_constants[140];
};

Texture2D<float> depth_texture : register(t0);
Texture2D<float2> packed_motion_texture : register(t1);
RWTexture2D<float2> dense_motion_texture : register(u0);
RWTexture2D<float> scene_depth_texture : register(u1);

[numthreads(8, 8, 1)]
void main(uint3 dispatch_id : SV_DispatchThreadID)
{
    uint2 output_size;
    dense_motion_texture.GetDimensions(output_size.x, output_size.y);
    if (any(dispatch_id.xy >= output_size)) return;

    const float depth = depth_texture.Load(int3(dispatch_id.xy, 0));
    scene_depth_texture[dispatch_id.xy] = depth;
    const float2 pixel_center = float2(dispatch_id.xy) + 0.5f;
    const float2 view_min = view_constants[121].xy;
    const float2 view_size = view_constants[122].xy;
    if (any(pixel_center < view_min) || any(pixel_center >= view_min + view_size)) {
        dense_motion_texture[dispatch_id.xy] = 0.f;
        return;
    }

    const float2 current_ndc = (pixel_center - view_min)
                             * view_constants[122].zw
                             * float2(2.f, -2.f)
                             + float2(-1.f, 1.f);
    const float2 encoded_motion = packed_motion_texture.Load(int3(dispatch_id.xy, 0));

    float2 previous_ndc;
    if (dot(encoded_motion, encoded_motion) > 0.f) {
        const float2 current_minus_previous_ndc =
            (encoded_motion - 0.499992371f) * 4.00801611f;
        previous_ndc = current_ndc - current_minus_previous_ndc;
    } else {
        const float3 previous_clip =
              current_ndc.x * view_constants[114].xyw
            + current_ndc.y * view_constants[115].xyw
            + depth * view_constants[116].xyw
            + view_constants[117].xyw;
        previous_ndc = previous_clip.xy / previous_clip.z;
    }

    dense_motion_texture[dispatch_id.xy] =
        (previous_ndc - current_ndc) * float2(output_size.x * 0.5f, output_size.y * -0.5f);
}

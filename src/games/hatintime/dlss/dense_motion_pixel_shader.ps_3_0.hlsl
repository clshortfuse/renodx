// CUSTOM: Reconstruct Hat in Time's dense previous-minus-current motion in
// render-pixel units from the inputs already bound by the vanilla motion-blur
// pass. Dynamic-object motion remains limited by the vanilla packed buffer.

sampler SceneColorTexture : register(s0);
sampler VelocityBuffer : register(s1);
sampler RawDynamicVelocityBuffer : register(s2);

float4 MinZ_MaxZRatio : register(c2);
float4 PrevViewProjColumn0 : register(c47);
float4 PrevViewProjColumn1 : register(c48);
float4 PrevViewProjColumn2 : register(c49);
float4 PrevViewProjColumn3 : register(c50);
float4 StaticVelocityParameters : register(c54);
float4 DenseMotionRenderSize : register(c56);
float4 RawDynamicAvailable : register(c57);

struct PixelInput {
	float4 screen_position : TEXCOORD0;
	float4 texture_coordinate : TEXCOORD1;
	float2 screen_position_pixels : VPOS;
};

float4 main(PixelInput input) : COLOR0 {
	// CUSTOM: Derive UV from raster position instead of fixed-function
	// TEXCOORD1, whose stage transform state is inherited from the game.
	const float2 uv = (input.screen_position_pixels + 0.5f) * DenseMotionRenderSize.zw;
	const float4 packed_velocity = tex2D(VelocityBuffer, uv);
	const float4 raw_dynamic_velocity = RawDynamicAvailable.x > 0.f ? tex2D(RawDynamicVelocityBuffer, uv) : 0.f;

	const float device_depth = tex2Dlod(SceneColorTexture, float4(uv, 0.f, 0.f)).a;
	const float view_depth_denominator = device_depth + MinZ_MaxZRatio.y - 1.f;
	float view_depth = -MinZ_MaxZRatio.x / view_depth_denominator;
	if (view_depth < 14.f) view_depth = 65504.f;

	const float3 current_view_position = float3(input.screen_position.xy * view_depth, view_depth);
	const float3 previous_clip_xyw =
			PrevViewProjColumn0.xyw * current_view_position.x
			+ PrevViewProjColumn1.xyw * current_view_position.y
			+ PrevViewProjColumn2.xyw * current_view_position.z
			+ PrevViewProjColumn3.xyw;
	const float2 current_minus_previous_ndc =
			input.screen_position.xy - previous_clip_xyw.xy / previous_clip_xyw.z;
	const float2 camera_previous_minus_current_pixels = float2(
			-current_minus_previous_ndc.x * DenseMotionRenderSize.x * 0.5f,
			 current_minus_previous_ndc.y * DenseMotionRenderSize.y * 0.5f);

	float2 previous_minus_current_pixels;
	float dynamic_object_coverage = 0.f;
	// An uninstrumented producer can overwrite a covered pixel later in the same frame.
	const float2 raw = raw_dynamic_velocity.xy;
	const bool unscaled = raw_dynamic_velocity.z == 2.f;
	const float2 expected = unscaled ? 0.5f : (raw * rsqrt(max(1.f, dot(raw, raw)))) * 0.5f + 0.5f;
	const float2 error_codes = abs(packed_velocity.xy - expected) * 255.f;
	if (raw_dynamic_velocity.z > 0.5f && packed_velocity.x + packed_velocity.y > 0.f
			&& max(error_codes.x, error_codes.y) <= 1.5f) {
		previous_minus_current_pixels = raw * float2(-0.5f, 0.5f) * DenseMotionRenderSize.xy;
		if (!unscaled) {
			previous_minus_current_pixels /= StaticVelocityParameters.xy;
		}
		// The unscaled character and scaled rigid producers divide by clip Z, not W.
		if ((unscaled || raw_dynamic_velocity.z == 3.f) && device_depth < 1.f) {
			previous_minus_current_pixels += RawDynamicAvailable.yz / (1.f - device_depth);
		}
		dynamic_object_coverage = 1.f;
	} else if (packed_velocity.x + packed_velocity.y > 0.f) {
		const float2 decoded_velocity = packed_velocity.xy * 2.f - 1.f;
		previous_minus_current_pixels = float2(
				-decoded_velocity.x * DenseMotionRenderSize.x / (2.f * StaticVelocityParameters.x),
				 decoded_velocity.y * DenseMotionRenderSize.y / (2.f * StaticVelocityParameters.y));
		dynamic_object_coverage = 1.f;
	} else {
		previous_minus_current_pixels = camera_previous_minus_current_pixels;
	}

	const float object_relative_motion =
			dynamic_object_coverage
			* step(0.01f, length(previous_minus_current_pixels - camera_previous_minus_current_pixels));
	return float4(previous_minus_current_pixels, object_relative_motion, dynamic_object_coverage);
}
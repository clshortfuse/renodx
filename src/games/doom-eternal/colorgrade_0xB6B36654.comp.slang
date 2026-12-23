#version 450

#include "./common.slang"

vec4 _slang_tex2Dlod(texture2D t, SamplerState s, vec4 uv) { return t.SampleLevel(s, uv.xy, uv.w); }
vec4 _slang_tex3Dlod(Texture3D<float4> t, SamplerState s, vec4 uv) { return t.SampleLevel(s, uv.xyz, uv.w); }
vec4 _slang_tex2D(texture2D t, SamplerState s, vec2 uv) { return t.SampleLevel(s, uv, 0.0); }
vec4 _slang_texelFetch(texture2D t, ivec2 p, int lod) { return t.Load(int3(p, lod)); }




#define tex2D( image, texcoord ) texture( image, (texcoord).xy )
#define tex2DGrad( image, texcoord, dx, dy ) textureGrad( image, (texcoord).xy, dx, dy )
#define tex2DARRAY( image, texcoord ) texture( image, (texcoord).xyz )
#define tex2DARRAYGrad( image, texcoord, dx, dy ) textureGrad( image, (texcoord).xyz, dx, dy )

#define texCUBE( image, texcoord ) texture( image, (texcoord).xyz )
#define texCUBEARRAY( image, texcoord ) texture( image, (texcoord).xyzw )

#define tex1Dproj( image, texcoord ) textureProj( image, texcoord )
#define tex2Dproj( image, texcoord ) textureProj( image, texcoord )
#define tex3Dproj( image, texcoord ) textureProj( image, texcoord )

#define tex1Dlod( image, texcoord ) textureLod( image, (texcoord).x, (texcoord).w )
#define tex2Dlod( image, texcoord ) textureLod( image, (texcoord).xy, (texcoord).w )
#define tex2DARRAYlod( image, texcoord ) textureLod( image, (texcoord).xyz, (texcoord).w )
#define tex3Dlod( image, texcoord ) textureLod( image, (texcoord).xyz, (texcoord).w )
#define texCUBElod( image, texcoord ) textureLod( image, (texcoord).xyz, (texcoord).w )
#define texCUBEARRAYlod( image, texcoord, lod ) textureLod( image, (texcoord).xyzw, lod )

#define tex2DGatherRed( image, texcoord ) textureGather( image, texcoord, 0 )
#define tex2DGatherGreen( image, texcoord ) textureGather( image, texcoord, 1 )
#define tex2DGatherBlue( image, texcoord ) textureGather( image, texcoord, 2 )
#define tex2DGatherAlpha( image, texcoord ) textureGather( image, texcoord, 3 )

#define tex2DGatherOffsetRed( image, texcoord, v0 ) textureGatherOffset( image, texcoord, v0, 0 )
#define tex2DGatherOffsetGreen( image, texcoord, v0 ) textureGatherOffset( image, texcoord, v0, 1 )
#define tex2DGatherOffsetBlue( image, texcoord, v0 ) textureGatherOffset( image, texcoord, v0, 2 )
#define tex2DGatherOffsetAlpha( image, texcoord, v0 ) textureGatherOffset( image, texcoord, v0, 3 )

#define tex2DGatherOffsetsRed( image, texcoord, v0, v1, v2, v3 ) textureGatherOffsets( image, texcoord, ivec2[]( v0, v1, v2, v3 ), 0 )
#define tex2DGatherOffsetsGreen( image, texcoord, v0, v1, v2, v3 ) textureGatherOffsets( image, texcoord, ivec2[]( v0, v1, v2, v3 ), 1 )
#define tex2DGatherOffsetsBlue( image, texcoord, v0, v1, v2, v3 ) textureGatherOffsets( image, texcoord, ivec2[]( v0, v1, v2, v3 ), 2 )
#define tex2DGatherOffsetsAlpha( image, texcoord, v0, v1, v2, v3 ) textureGatherOffsets( image, texcoord, ivec2[]( v0, v1, v2, v3 ), 3 )

#define _SHADER_NAME_HASH 254656404
struct tracebuffer_t {
	uint a ;
	uint b ;
	uint c ;
	uint d ;
};
struct printfcommand_t {
	uint dataOffset ;
	uint stringLength ;
	uint numParameters ;
	uint color ;
	float worldPosX ;
	float worldPosY ;
	float worldPosZ ;
	float renderSize ;
	float startTime ;
	float stopTime ;
	float startOpacity ;
};
layout( set = 0, binding = 1, std430 ) buffer tracebuffer_b {
	restrict tracebuffer_t tracebuffer[ ];
};
layout( set = 0, binding = 2, std430 ) buffer gpudebugprintfqueue_b {
	restrict uint gpudebugprintfqueue[ ];
};
layout( set = 0, binding = 3, std430 ) buffer gpudebugprintfcommands_b {
	restrict printfcommand_t gpudebugprintfcommands[ ];
};
layout( set = 0, binding = 4 ) uniform lightgridcascadeparmsubo_ubo { vec4 lightgridcascadeparmsubo[64]; };
layout( set = 0, binding = 5 ) uniform SamplerState samp_linearrepeatsampler;
layout( set = 0, binding = 6 ) uniform texture2D texture_postdistortionmap;
layout( set = 0, binding = 7 ) uniform SamplerState samp_linearclampsampler;
layout( set = 0, binding = 8 ) uniform texture2D texture_radialgaussianblurkernelmap;
layout( set = 0, binding = 9 ) uniform texture2D texture_tonemapcurrexposuremap;
layout( set = 0, binding = 10, std430 ) buffer lightmeterbuffer_b {
	restrict vec4 lightmeterbuffer[ ];
};
layout( set = 0, binding = 11 ) uniform texture2D texture_bloommap;
layout( set = 0, binding = 12 ) uniform texture2D texture_bloomdustmap;
layout( set = 0, binding = 13 ) uniform texture2D texture_hdrcalibrationimagemap;
layout( set = 0, binding = 14 ) uniform SamplerState samp_nearestrepeatsampler;
layout( set = 0, binding = 15 ) uniform texture2D texture_upscaledopaquedepth;
layout( set = 0, binding = 16 ) uniform SamplerState samp_nearestclampsampler;
layout( set = 0, binding = 17 ) uniform texture2D texture_screenoverlay0flowmap;
layout( set = 0, binding = 18 ) uniform texture2D texture_screenoverlay0colormap;
layout( set = 0, binding = 19 ) uniform SamplerState samp_screenoverlay0colormapsampler;
layout( set = 0, binding = 20 ) uniform texture2D texture_screenoverlay1flowmap;
layout( set = 0, binding = 21 ) uniform texture2D texture_screenoverlay1colormap;
layout( set = 0, binding = 22 ) uniform SamplerState samp_screenoverlay1colormapsampler;
layout( set = 0, binding = 23 ) uniform texture2D texture_screenoverlay2flowmap;
layout( set = 0, binding = 24 ) uniform texture2D texture_screenoverlay2colormap;
layout( set = 0, binding = 25 ) uniform SamplerState samp_screenoverlay2colormapsampler;
layout( set = 0, binding = 26 ) uniform Texture3D<float4> texture_tonemaplookuptablemap;
layout( set = 1, binding = 1 ) uniform texture2D texture_mononoise;
layout( set = 1, binding = 2 ) uniform texture2D texture_bluenoise;
layout( set = 1, binding = 3 ) uniform texture2D texture_radialgaussianblurmap;
layout( set = 1, binding = 4 ) uniform texture2D texture_viewcolormap;
layout( set = 1, binding = 5 ) uniform texture2D texture_viewcolorrainmap;
layout( set = 1, binding = 6 ) uniform texture2D texture_visorraindropmap;
layout( set = 1, binding = 7 ) uniform texture2D texture_channelblurmap;
layout( set = 1, binding = 8 ) uniform texture2D texture_cinelensflaresmap;
layout( set = 1, binding = 9, std430 ) buffer fullscreenlumscalebuffer_b {
	restrict float fullscreenlumscalebuffer[ ];
};
layout( set = 1, binding = 10, r11f_g11f_b10f ) uniform image2D ib_colorgradingscreenshotrw;
layout( set = 1, binding = 11 ) uniform Texture3D<float4> texture_colorgradingmaplut;
layout( set = 1, binding = 12, r8 ) uniform image2D ib_viewstencilcopyimage;
layout( set = 1, binding = 13 ) uniform texture2D texture_augmenthighlightaurasilhouettesmap;
layout( set = 1, binding = 14 ) uniform augmenthighlightcolorsbuffer_ubo { vec4 augmenthighlightcolorsbuffer[4]; };
layout( set = 1, binding = 15 ) uniform texture2D texture_fasttravelmap;
layout( set = 1, binding = 16 ) uniform screenoverlaymaskparmsbuffer_ubo { vec4 screenoverlaymaskparmsbuffer[4]; };
layout( set = 1, binding = 17 ) uniform screenvignetteparmsbuffer_ubo { vec4 screenvignetteparmsbuffer[3]; };
layout( set = 1, binding = 18 ) uniform texture2D texture_emdistortionmap;
layout( set = 1, binding = 19, r11f_g11f_b10f ) uniform image2D ib_computepostprocesstarget;
layout( set = 0, binding = 0 ) uniform _viewUniforms_ubo {
	vec4 rp_name_debugpickinglocation;
	vec4 rp_name_renderviewsize;
	vec4 rp_name_projectionmatrixz;
	vec4 rp_name_projectionmatrixy;
	vec4 rp_name_scaleablegaussianblurparms;
	vec4 rp_name_framenumber;
	vec4 rp_name_vignettecolor;
	vec4 rp_name_pingparms;
	vec4 rp_name_screenoverlay0tintcolor;
	vec4 rp_name_screenoverlay0parms0;
	vec4 rp_name_screenoverlay0parms1;
	vec4 rp_name_screenoverlay1tintcolor;
	vec4 rp_name_screenoverlay1parms0;
	vec4 rp_name_screenoverlay1parms1;
	vec4 rp_name_screenoverlay2tintcolor;
	vec4 rp_name_screenoverlay2parms0;
	vec4 rp_name_screenoverlay2parms1;
	vec4 rp_name_eminterference;
	vec4 rp_name_randomint;
	vec4 rp_name_colorcorrectionfilter;
	vec4 rp_name_colorcorrectioncurve0;
	vec4 rp_name_colorcorrectioncurve1;
	float rp_name_customviewprojectiondepthrangendc;
	float rp_name_customviewprojectiondepthbias;
	float rp_name_frustumvectl_x;
	float rp_name_frustumvectl_y;
	float rp_name_frustumvectl_z;
	float rp_name_frustumvecdirx_x;
	float rp_name_frustumvecdirx_y;
	float rp_name_frustumvecdirx_z;
	float rp_name_frustumvecdiry_x;
	float rp_name_frustumvecdiry_y;
	float rp_name_frustumvecdiry_z;
	float rp_name_globalvieworigin_x;
	float rp_name_globalvieworigin_y;
	float rp_name_globalvieworigin_z;
	float rp_name_globalvieworigindeltatoprev_x;
	float rp_name_globalvieworigindeltatoprev_y;
	float rp_name_globalvieworigindeltatoprev_z;
	float rp_name_systime;
	uint rp_name_gpudebugprintfqueuesize;
	float rp_name_gpudebuggeometrypause;
	float rp_name_lightgridbounds;
	uint rp_name_lightgridcascades;
	float rp_name_lightgridresolution_x;
	float rp_name_lightgridresolution_y;
	float rp_name_lightgridresolution_z;
	float rp_name_hdrdisplayminstops;
	float rp_name_hdrdisplaymidpoint;
	float rp_name_hdrdisplaymaxstops;
	float rp_name_viewaspectratio;
	uint rp_name_rendermode;
	float rp_name_time;
	float rp_name_doublevision;
	float rp_name_numradialblurs;
	float rp_name_showlightmeter;
	float rp_name_usehdrcalibrationimage;
	float rp_name_tonemaplookuptableresolution;
	float rp_name_hdrdisplaysaturation;
	float rp_name_forcesubpixeloffset;
	float _padding0[ 2 ];
} _viewUniforms;
layout( set = 1, binding = 0 ) uniform _instanceUniforms_ubo {
	vec4 rp_name_instancefragmentpositiontoviewtexture;
	vec4 rp_name_rendermodevhstapeparams2;
	vec4 rp_name_visorraindropparams0;
	vec4 rp_name_rendermodevhstapeparams0;
	vec4 rp_name_rendermodevhstapeparams1;
	vec4 rp_name_rendermodevhstapeparams3;
	vec4 rp_name_tonemapparms;
	vec4 rp_name_desaturate;
	vec4 rp_name_augmenthighlightfillcolor;
	vec4 rp_name_fasttravelscreen;
	vec4 rp_name_fadecolor;
	float rp_name_underwaterblendratio;
	float rp_name_chromaticaberrationscaleinstance;
	float rp_name_chromaticaverrationpowerinstance;
	float rp_name_tonemapflags;
	float rp_name_fullscreenlumdeltathreshold;
	float rp_name_outputcolorgradingscreenshot;
	float rp_name_usecolorgrading;
	float rp_name_vignettepowerinstance;
	float rp_name_vignettescaleinstance;
	float rp_name_augmenthighlightflags;
	float rp_name_numscreenoverlaymasks;
	float rp_name_numscreenvignettes;
} _instanceUniforms;
layout( local_size_x = 8, local_size_y = 8, local_size_z = 1 ) in;
float dot2( vec2 a, vec2 b ) { return dot( a, b ); }
float dot3( vec3 a, vec3 b ) { return dot( a, b ); }
float dot3( vec3 a, vec4 b ) { return dot( a, b.xyz ); }
float dot3( vec4 a, vec3 b ) { return dot( a.xyz, b ); }
float dot3( vec4 a, vec4 b ) { return dot( a.xyz, b.xyz ); }
float dot4( vec4 a, vec4 b ) { return dot( a, b ); }
float dot4( vec2 a, vec4 b ) { return dot( vec4( a, 0.0, 1.0 ), b ); }
uint float2ToUint( vec2 x ) { return packHalf2x16( x ); }
vec2 uintToFloat2( uint x ) { return unpackHalf2x16( x ); }
float fmax3( float f1, float f2, float f3 ) { return max( f1, max( f2, f3 ) ); }
float fmin3( float f1, float f2, float f3 ) { return min( f1, min( f2, f3 ) ); }
float hmax3( float f1, float f2, float f3 ) { return max( f1, max( f2, f3 ) ); }
float hmin3( float f1, float f2, float f3 ) { return min( f1, min( f2, f3 ) ); }
float imax3( int i1, int i2, int i3 ) { return max( i1, max( i2, i3 ) ); }
float imin3( int i1, int i2, int i3 ) { return min( i1, min( i2, i3 ) ); }
float umax3( uint u1, uint u2, uint u3 ) { return max( u1, max( u2, u3 ) ); }
float umin3( uint u1, uint u2, uint u3 ) { return min( u1, min( u2, u3 ) ); }
uint getCubeMapFaceID( float x, float y, float z ) {
	if ( abs( z ) >= abs( x ) && abs( z ) >= abs( y ) ) return ( z < 0 ) ? 5 : 4;
	if ( abs( y ) >= abs( x ) ) return ( y < 0 ) ? 3 : 2;
	return ( x < 0 ) ? 1 : 0;
}
int firstBitLow( uint value ) { return findLSB( value ); }
int firstBitHigh( uint value ) { return findMSB( value ); }
uvec2 float4ToUint2( vec4 v ) { return uvec2( float2ToUint( v.xy ), float2ToUint( v.zw ) ); }
vec4 uint2ToFloat4( uvec2 v ) { return vec4( uintToFloat2( v.x ), uintToFloat2( v.y ) ); }
const float PAGE_SIZE = 128;
const float PAGE_BORDER = 4;
const float PAGE_SIZE_LOG2 = 7;
const float PAYLOAD_SIZE = PAGE_SIZE - 2 * PAGE_BORDER;
const float PAYLOAD_SIZE_LOG2 = 6.907;
const float BORDER_TO_BORDERLESS_SCALE = ( PAYLOAD_SIZE / PAGE_SIZE );
const int NUM_VIRTUAL_PAGES_LOG2 = 11;
const int NUM_VIRTUAL_PAGES = 1 << NUM_VIRTUAL_PAGES_LOG2;
const vec4 matrixCoCg1YtoRGB1X = vec4( 1.0, -1.0, 0.0, 1.0 );
const vec4 matrixCoCg1YtoRGB1Y = vec4( 0.0, 1.0, -0.50196078, 1.0 );
const vec4 matrixCoCg1YtoRGB1Z = vec4( -1.0, -1.0, 1.00392156, 1.0 );
float SRGBlinear( float value ) {
	return ( value <= 0.04045 ) ? ( value / 12.92 ) : pow( ( value / 1.055 ) + 0.0521327, 2.4 );
}
vec3 SRGBlinear( vec3 sRGB ) {
	return vec3( SRGBlinear( sRGB.r ), SRGBlinear( sRGB.g ), SRGBlinear( sRGB.b ) );
}
vec4 SRGBlinear( vec4 sRGBA ) {
	return vec4( SRGBlinear( sRGBA.rgb ), sRGBA.a );
}
float linearSRGB( float value ) {
	return ( value > 0.0031308 ) ? ( pow( value, 1.0 / 2.4 ) * 1.055 - 0.055 ) : ( value * 12.92 );
}
vec3 linearSRGB( vec3 inLinear ) {
	return vec3( linearSRGB( inLinear.r ), linearSRGB( inLinear.g ), linearSRGB( inLinear.b ) );
}
vec4 linearSRGB( vec4 inLinear ) {
	return vec4( linearSRGB( inLinear.rgb ), inLinear.a );
}
float SRGBlinearApprox( float value ) {
	return value * ( value * ( value * 0.305306011 + 0.682171111 ) + 0.012522878 );
}
vec3 SRGBlinearApprox( vec3 sRGB ) {
	return vec3( SRGBlinearApprox( sRGB.r ), SRGBlinearApprox( sRGB.g ), SRGBlinearApprox( sRGB.b ) );
}
vec4 SRGBlinearApprox( vec4 sRGBA ) {
	return vec4( SRGBlinearApprox( sRGBA.rgb ), sRGBA.a );
}
float DeGamma( float value ) {
	return SRGBlinear( value );
}
vec4 DeGamma( vec4 color ) {
	return vec4( SRGBlinear( color.rgb ), color.a );
}
vec3 DeGamma( vec3 color ) {
	return SRGBlinear( color );
}
vec3 Gamma( vec3 color ) {
	return linearSRGB( color );
}
vec4 sqr( vec4 x ) { return ( x * x ); }
vec3 sqr( vec3 x ) { return ( x * x ); }
vec2 sqr( vec2 x ) { return ( x * x ); }
float sqr( float x ) { return ( x * x ); }
bool IsPickingFragment( vec2 fragPos, vec2 viewSize ) {
	const ivec2 fragmentIndex = ivec2( floor( fragPos.xy ) );
	const ivec2 centerFragment = ivec2( viewSize * _viewUniforms.rp_name_debugpickinglocation.xy );
	return fragmentIndex.x == centerFragment.x && fragmentIndex.y == centerFragment.y;
}
bool IsPickingFragment( vec2 fragPos ) {
	return IsPickingFragment( fragPos, _viewUniforms.rp_name_renderviewsize.xy );
}
vec4 MatrixMul( vec3 pos, mat4x4 mat ) {
	return vec4( ( pos.x * mat[0].x + ( pos.y * mat[0].y + ( pos.z * mat[0].z + mat[0].w ) ) ),
	( pos.x * mat[1].x + ( pos.y * mat[1].y + ( pos.z * mat[1].z + mat[1].w ) ) ),
	( pos.x * mat[2].x + ( pos.y * mat[2].y + ( pos.z * mat[2].z + mat[2].w ) ) ),
	( pos.x * mat[3].x + ( pos.y * mat[3].y + ( pos.z * mat[3].z + mat[3].w ) ) ) );
}
vec3 MatrixMul( vec3 pos, mat3x4 mat ) {
	return vec3( ( pos.x * mat[0].x + ( pos.y * mat[0].y + ( pos.z * mat[0].z + mat[0].w ) ) ),
	( pos.x * mat[1].x + ( pos.y * mat[1].y + ( pos.z * mat[1].z + mat[1].w ) ) ),
	( pos.x * mat[2].x + ( pos.y * mat[2].y + ( pos.z * mat[2].z + mat[2].w ) ) ) );
}
vec4 MatrixMul( vec3 pos, vec4 matX, vec4 matY, vec4 matZ, vec4 matW ) {
	return vec4( ( pos.x * matX.x + ( pos.y * matX.y + ( pos.z * matX.z + matX.w ) ) ),
	( pos.x * matY.x + ( pos.y * matY.y + ( pos.z * matY.z + matY.w ) ) ),
	( pos.x * matZ.x + ( pos.y * matZ.y + ( pos.z * matZ.z + matZ.w ) ) ),
	( pos.x * matW.x + ( pos.y * matW.y + ( pos.z * matW.z + matW.w ) ) ) );
}
vec3 MatrixMul( vec3 pos, vec4 matX, vec4 matY, vec4 matZ ) {
	return vec3( ( pos.x * matX.x + ( pos.y * matX.y + ( pos.z * matX.z + matX.w ) ) ),
	( pos.x * matY.x + ( pos.y * matY.y + ( pos.z * matY.z + matY.w ) ) ),
	( pos.x * matZ.x + ( pos.y * matZ.y + ( pos.z * matZ.z + matZ.w ) ) ) );
}
vec4 MatrixMul( mat4x4 m, vec4 v ) {
	return m * v;
}
vec4 MatrixMul( vec4 v, mat4x4 m ) {
	return v * m;
}
vec3 MatrixMul( mat3x3 m, vec3 v ) {
	return m * v;
}
vec3 MatrixMul( vec3 v, mat3x3 m ) {
	return v * m;
}
vec2 MatrixMul( mat2x2 m, vec2 v ) {
	return m * v;
}
vec2 MatrixMul( vec2 v, mat2x2 m ) {
	return v * m;
}
mat4x4 MatrixMul( mat4x4 m1, mat4x4 m2 ) {
	const vec4 m20 = m2[ 0 ];
	const vec4 m21 = m2[ 1 ];
	const vec4 m22 = m2[ 2 ];
	const vec4 m23 = m2[ 3 ];
	const vec4 m10 = vec4( m1[ 0 ][ 0 ], m1[ 1 ][ 0 ], m1[ 2 ][ 0 ], m1[ 3 ][ 0 ] );
	const vec4 m11 = vec4( m1[ 0 ][ 1 ], m1[ 1 ][ 1 ], m1[ 2 ][ 1 ], m1[ 3 ][ 1 ] );
	const vec4 m12 = vec4( m1[ 0 ][ 2 ], m1[ 1 ][ 2 ], m1[ 2 ][ 2 ], m1[ 3 ][ 2 ] );
	const vec4 m13 = vec4( m1[ 0 ][ 3 ], m1[ 1 ][ 3 ], m1[ 2 ][ 3 ], m1[ 3 ][ 3 ] );
	mat4x4 result;
	result[ 0 ] = vec4( dot( m20, m10 ), dot( m20, m11 ), dot( m20, m12 ), dot( m20, m13 ) );
	result[ 1 ] = vec4( dot( m21, m10 ), dot( m21, m11 ), dot( m21, m12 ), dot( m21, m13 ) );
	result[ 2 ] = vec4( dot( m22, m10 ), dot( m22, m11 ), dot( m22, m12 ), dot( m22, m13 ) );
	result[ 3 ] = vec4( dot( m23, m10 ), dot( m23, m11 ), dot( m23, m12 ), dot( m23, m13 ) );
	return result;
}
mat4x4 MatrixMul( mat3x4 m1, mat4x4 m2 ) {
	const vec4 m20 = m2[ 0 ];
	const vec4 m21 = m2[ 1 ];
	const vec4 m22 = m2[ 2 ];
	const vec4 m23 = m2[ 3 ];
	const vec4 m10 = vec4( m1[ 0 ][ 0 ], m1[ 1 ][ 0 ], m1[ 2 ][ 0 ], 0.0 );
	const vec4 m11 = vec4( m1[ 0 ][ 1 ], m1[ 1 ][ 1 ], m1[ 2 ][ 1 ], 0.0 );
	const vec4 m12 = vec4( m1[ 0 ][ 2 ], m1[ 1 ][ 2 ], m1[ 2 ][ 2 ], 0.0 );
	const vec4 m13 = vec4( m1[ 0 ][ 3 ], m1[ 1 ][ 3 ], m1[ 2 ][ 3 ], 1.0 );
	mat4x4 result;
	result[ 0 ] = vec4( dot( m20, m10 ), dot( m20, m11 ), dot( m20, m12 ), dot( m20, m13 ) );
	result[ 1 ] = vec4( dot( m21, m10 ), dot( m21, m11 ), dot( m21, m12 ), dot( m21, m13 ) );
	result[ 2 ] = vec4( dot( m22, m10 ), dot( m22, m11 ), dot( m22, m12 ), dot( m22, m13 ) );
	result[ 3 ] = vec4( dot( m23, m10 ), dot( m23, m11 ), dot( m23, m12 ), dot( m23, m13 ) );
	return result;
}
mat3x4 MatrixMul( mat3x4 m1, mat3x4 m2 ) {
	mat3x4 result;
	result[ 0 ][ 0 ] = dot( vec3( m2[ 0 ][ 0 ], m2[ 1 ][ 0 ], m2[ 2 ][ 0 ] ), vec3( m1[ 0 ][ 0 ], m1[ 0 ][ 1 ], m1[ 0 ][ 2 ] ) );
	result[ 1 ][ 0 ] = dot( vec3( m2[ 0 ][ 0 ], m2[ 1 ][ 0 ], m2[ 2 ][ 0 ] ), vec3( m1[ 1 ][ 0 ], m1[ 1 ][ 1 ], m1[ 1 ][ 2 ] ) );
	result[ 2 ][ 0 ] = dot( vec3( m2[ 0 ][ 0 ], m2[ 1 ][ 0 ], m2[ 2 ][ 0 ] ), vec3( m1[ 2 ][ 0 ], m1[ 2 ][ 1 ], m1[ 2 ][ 2 ] ) );
	result[ 0 ][ 1 ] = dot( vec3( m2[ 0 ][ 1 ], m2[ 1 ][ 1 ], m2[ 2 ][ 1 ] ), vec3( m1[ 0 ][ 0 ], m1[ 0 ][ 1 ], m1[ 0 ][ 2 ] ) );
	result[ 1 ][ 1 ] = dot( vec3( m2[ 0 ][ 1 ], m2[ 1 ][ 1 ], m2[ 2 ][ 1 ] ), vec3( m1[ 1 ][ 0 ], m1[ 1 ][ 1 ], m1[ 1 ][ 2 ] ) );
	result[ 2 ][ 1 ] = dot( vec3( m2[ 0 ][ 1 ], m2[ 1 ][ 1 ], m2[ 2 ][ 1 ] ), vec3( m1[ 2 ][ 0 ], m1[ 2 ][ 1 ], m1[ 2 ][ 2 ] ) );
	result[ 0 ][ 2 ] = dot( vec3( m2[ 0 ][ 2 ], m2[ 1 ][ 2 ], m2[ 2 ][ 2 ] ), vec3( m1[ 0 ][ 0 ], m1[ 0 ][ 1 ], m1[ 0 ][ 2 ] ) );
	result[ 1 ][ 2 ] = dot( vec3( m2[ 0 ][ 2 ], m2[ 1 ][ 2 ], m2[ 2 ][ 2 ] ), vec3( m1[ 1 ][ 0 ], m1[ 1 ][ 1 ], m1[ 1 ][ 2 ] ) );
	result[ 2 ][ 2 ] = dot( vec3( m2[ 0 ][ 2 ], m2[ 1 ][ 2 ], m2[ 2 ][ 2 ] ), vec3( m1[ 2 ][ 0 ], m1[ 2 ][ 1 ], m1[ 2 ][ 2 ] ) );
	result[ 0 ][ 3 ] = dot( vec3( m2[ 0 ][ 3 ], m2[ 1 ][ 3 ], m2[ 2 ][ 3 ] ), vec3( m1[ 0 ][ 0 ], m1[ 0 ][ 1 ], m1[ 0 ][ 2 ] ) ) + m1[ 0 ][ 3 ];
	result[ 1 ][ 3 ] = dot( vec3( m2[ 0 ][ 3 ], m2[ 1 ][ 3 ], m2[ 2 ][ 3 ] ), vec3( m1[ 1 ][ 0 ], m1[ 1 ][ 1 ], m1[ 1 ][ 2 ] ) ) + m1[ 1 ][ 3 ];
	result[ 2 ][ 3 ] = dot( vec3( m2[ 0 ][ 3 ], m2[ 1 ][ 3 ], m2[ 2 ][ 3 ] ), vec3( m1[ 2 ][ 0 ], m1[ 2 ][ 1 ], m1[ 2 ][ 2 ] ) ) + m1[ 2 ][ 3 ];
	return result;
}
mat3x3 MatrixMul( mat3x3 m1, mat3x3 m2 ) {
	return m1 * m2;
}
float ApproxLog2( float f )
{
	return log2(f);
}
float ApproxExp2( float f )
{
	return exp2(f);
}
float ApproxPow( float fBase, float fPower )
{
	return pow(fBase, fPower);
}
float FastSign( float x ) { return step( 0.0, x ) * 2.0 - 1.0; }
float rcpSqrtIEEEIntApproximation( float inX, int inRcpSqrtConst ) {
	int x = asint( inX );
	x = inRcpSqrtConst - ( x >> 1 );
	return asfloat( x );
}
float rcpSqrtNewtonRaphson( float inXHalf, float inRcpX ) {
	return inRcpX * (-inXHalf * ( inRcpX * inRcpX ) + 1.5 );
}
float fastRcpSqrtNR0( float inX ) {
	return inversesqrt(inX);
}
float fastRcpSqrtNR1( float inX ) {
	return inversesqrt(inX);
}
float fastSqrtNR0( float inX ) {
	return sqrt( inX );
}
float fastSqrtNR1( float inX ) {
	return sqrt( inX );
}
float fastAcos( float x ) {
	const float res = ( -0.156583 * abs( x ) + 1.57079632679489661923 ) * sqrt( 1.0 - abs( x ) );
	return ( x >= 0 ) ? res : 3.14159265358979323846 - res;
}
float fastAsin( float x ) {
	return 1.57079632679489661923 - fastAcos( x );
}
float fastAtanPos( float x ) {
	float t0 = ( x < 1.0 ) ? x : 1.0 / x;
	float t1 = t0 * t0;
	float poly = 0.0872929;
	poly = -0.301895 + poly * t1;
	poly = 1.0 + poly * t1;
	poly = poly * t0;
	return ( x < 1.0 ) ? poly : 1.57079632679489661923 - poly;
}
float fastAtan( float x ) {
	const float t0 = fastAtanPos( abs( x ) );
	return ( x < 0.0 ) ? -t0 : t0;
}
float fastAtan2( float y, float x ) {
	float angle = fastAtan( y / x );
	if ( x < 0.0 ) {
		angle += ( y >= 0.0 ) ? 3.14159265358979323846 : - 3.14159265358979323846;
	}
	return angle;
}
float fastAtan2Positve( float y, float x ) {
	float angle = fastAtan( y / x );
	if ( x < 0.0 ) {
		angle += 3.14159265358979323846;
	} else if ( y < 0.0 ) {
		angle += 6.28318530717958647692;
	}
	return angle;
}
uvec4 unpackR8G8B8A8ToUint4( uint value ) {
	return uvec4( ( value >> 24 ) & 0xFF, ( value >> 16 ) & 0xFF, ( value >> 8 ) & 0xFF, value & 0xFF );
}
uint packR8G8B8A8( vec4 value ) {
	value = saturate( value );
	return packUnorm4x8( value.wzyx );
}
vec4 unpackR8G8B8A8( uint value ) {
	return unpackUnorm4x8( value ).wzyx;
}
vec4 unpackUintR8G8B8A8( uint value ) {
	return vec4( ( value >> 24 ) & 0xFF, ( value >> 16 ) & 0xFF, ( value >> 8 ) & 0xFF, value & 0xFF );
}
uint packR10G10B10( vec3 value ) {
	value = saturate( value );
	return ( ( uint( value.x * 1023.0 ) << 20 ) | ( uint( value.y * 1023.0 ) << 10 ) | ( uint( value.z * 1023.0 ) ) );
}
vec3 unpackR10G10B10( uint value ) {
	return vec3( ( value >> 20 ) & 0x3FF, ( value >> 10 ) & 0x3FF, ( value ) & 0x3FF ) / 1023.0;
}
uint packR11G11B10( vec3 value ) {
	value = saturate( value );
	return ( ( uint( value.x * 2047.0 ) << 21 ) | ( uint( value.y * 2047.0 ) << 10 ) | ( uint( value.z * 1023.0 ) ) );
}
vec3 unpackR11G11B10( uint value ) {
	return vec3( ( value >> 21 ) & 0x7FF, ( value >> 10 ) & 0x7FF, ( value ) & 0x3FF ) / vec3( 2047.0, 2047.0, 1023.0 );
}
vec4 unpackR15G15B15A15( uvec2 value ) {
	return vec4( ( value.x >> 16 ) & 0xFFFF, value.x & 0xFFFF, ( value.y >> 16 ) & 0xFFFF, value.y & 0xFFFF ) * ( 1.0 / 32767.0 );
}
vec3 RGBtoYUV( vec3 rgb ) {
	const vec3 lum = vec3( 0.2126 * ( 235.0 - 16.0 ) / 256.0,
	0.7152 * ( 235.0 - 16.0 ) / 256.0,
	0.0722 * ( 235.0 - 16.0 ) / 256.0 );
	const vec3 u = vec3( -0.2126 / 1.8556 * ( 240.0 - 16.0 ) / 256.0,
	-0.7152 / 1.8556 * ( 240.0 - 16.0 ) / 256.0,
	( 1.0 - 0.0722 ) / 1.8556 * ( 240.0 - 16.0 ) / 256.0 );
	const vec3 v = vec3( ( 1.0 - 0.2126 ) / 1.5748 * ( 240.0 - 16.0 ) / 256.0,
	-0.7152 / 1.5748 * ( 240.0 - 16.0 ) / 256.0,
	-0.0722 / 1.5748 * ( 240.0 - 16.0 ) / 256.0 );
	return vec3( dot( rgb, lum), dot( rgb, u), dot( rgb, v ) ) + vec3( 16.0 / 255.0, 127.5 / 255.0, 127.5 / 255.0 );
}
vec3 HSVtoRGB( vec3 c ) {
	const vec4 K = vec4( 1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0 );
	const vec3 p = abs( fract( c.xxx + K.xyz ) * 6.0 - K.www );
	return c.z * mix( K.xxx, saturate( p - K.xxx ), c.y );
}
uint packRGBE( vec3 value ) {
	const float sharedExp = ceil( ApproxLog2( max( max( value.r, value.g ), value.b ) ) );
	return packR8G8B8A8( saturate( vec4( value / ApproxExp2( sharedExp ), ( sharedExp + 128.0 ) / 255.0 ) ) );
}
vec3 unpackRGBE( uint value ) {
	const vec4 rgbe = unpackR8G8B8A8( value );
	return rgbe.rgb * ApproxExp2( rgbe.a * 255.0 - 128.0 );
}
uint packNormal( vec3 value ) {
	const vec2 xy = saturate( value.xy * 0.5 + 0.5 );
	return ( ( uint( xy.x * 65535.0 ) << 16 ) | ( uint( xy.y * 32767.0 ) << 1 ) | uint( value.z >= 0.0 ? 1 : 0 ) );
}
vec3 unpackNormal( uint value ) {
	vec3 n;
	n.x = float( ( value >> 16 ) & 65535 ) / 65535.0;
	n.y = float( ( value >> 1 ) & 32767 ) / 32767.0;
	n.xy = n.xy * 2.0 - 1.0;
	n.z = sqrt( saturate( 1 - n.x * n.x - n.y * n.y ) );
	if ( ( value & 1 ) == 0 ) {
		n.z *= -1.0;
	}
	return n;
}
vec2 signNotZero( vec2 value ) {
	return vec2( ( value.x >= 0.0 ) ? 1.0 : -1.0, ( value.y >= 0.0 ) ? 1.0 : -1.0 );
}
vec2 float3ToOct( vec3 value ) {
	vec2 p = value.xy * ( 1.0 / ( abs( value.x ) + abs( value.y ) + abs( value.z ) ) );
	return ( value.z <= 0.0 ) ? ( ( 1.0 - abs( p.yx ) ) * signNotZero( p ) ) : p;
}
vec3 octToFloat3( vec2 e ) {
	vec3 v = vec3( e.xy, 1.0 - abs( e.x ) - abs( e.y ) );
	if ( v.z < 0 ) v.xy = ( 1.0 - abs( v.yx ) ) * signNotZero( v.xy );
	return normalize( v );
}
vec3 ScaleRGB565( vec3 scaledSample, float factor ) {
	return ( scaledSample * 8.0 ) / ( factor * 255.0 + 8.0 );
}
vec4 packFloatRGBA8( float value ) {
	vec4 scaled = value * vec4( 1.0, 255.0, 65025.0, 16581375.0 );
	vec4 encoded = fract( scaled );
	encoded -= encoded.yzww * vec4( 1.0 / 255.0, 1.0 / 255.0, 1.0 / 255.0, 0.0 );
	return encoded;
}
float unpackFloatRGBA8( vec4 value ) {
	return dot4( value, vec4( 1.0, 1.0 / 255.0, 1.0 / 65025.0, 1.0 / 16581375.0 ) );
}
vec4 tex2DArrayGrad( sampler2DArray image, float slice, vec2 texcoord, vec2 dx, vec2 dy ) { return tex2DARRAYGrad( image, vec3( texcoord, slice ), dx, dy ); }
vec2 ComputeDistortion( vec2 distortVec ) {
	float length = 0.125 + sqrt( dot( distortVec, distortVec ) );
	vec2 final = distortVec / length;
	return final + ( 127.0 / 255.0 );
}
vec2 ComputeDistortionMV( vec2 distortVec ) {
	return saturate( distortVec * 0.5 + 0.5 );
}
float GetLuma( vec3 c ) {
	return dot( c, vec3( 0.2126, 0.7152, 0.0722 ) );
}
vec4 OutputVelocityTarget( vec4 mbParms, vec2 v, float z ) {
	const vec2 v_orig = v;
	float alpha = 1.0;
	v *= mbParms.z * alpha;
	const float len = inversesqrt( dot( v.xy, v.xy ) );
	v *= saturate( mbParms.w * len );
	v *= mbParms.xy;
	return vec4( v_orig, vec2( length( v.xy ), z ) );
}
vec3 fresnelSchlick( vec3 f0, float costheta ) {
	const float baked_spec_occl = saturate( dot( f0, vec3( 16.6665 ) ) );
	return saturate( f0 + ( baked_spec_occl - f0 ) * ApproxPow( saturate( 1.0 - costheta ), 5.0 ) );
}
vec3 specBRDF( vec3 N, vec3 V, vec3 L, vec3 f0, float smoothness ) {
	const float NdotV = saturate( dot( N, V ) );
	const vec3 H = normalize( V + L );
	const float NdotH = saturate( dot( N, H ) );
	const float LdotH = saturate( dot( L, H ) );
	const vec3 fresnel = fresnelSchlick( f0, LdotH );
	const float NdotL = saturate( dot( N, L ) );
	float m = ( 1 - smoothness * 0.8 );
	m *= m;
	m *= m;
	float m2 = m * m;
	float spec = (NdotH * NdotH) * ( m2 - 1 ) + 1;
	spec = m2 / ( spec * spec + 1e-8 );
	float Gv = NdotV * ( 1.0 - m ) + m;
	float Gl = NdotL * ( 1.0 - m ) + m;
	spec /= ( 4.0 * Gv * Gl + 1e-8 );
	return fresnel * spec;
}
vec3 specBRDFAshikhmin( vec3 N, vec3 V, vec3 L, vec3 f0, float smoothness ) {
	const float NdotV = saturate( dot( N, V ) );
	const vec3 H = normalize( V + L );
	const float NdotH = saturate( dot( N, H ) );
	const float LdotH = saturate( dot( L, H ) );
	const vec3 fresnel = fresnelSchlick( f0, LdotH );
	const float NdotL = saturate( dot( N, L ) );
	const float m = ( 1.0 - smoothness * 0.8 );
	const float m2 = m * m;
	const float cos2h = NdotH * NdotH;
	const float sin2h = 1.0 - cos2h;
	const float sin4h = sin2h * sin2h;
	const float ashikhminD = ( sin4h + 4.0 * exp( -cos2h / ( sin2h * m2 ) ) ) / ( ( 1.0 + 4.0 * m2 ) * sin4h );
	const float ashikhminV = 4.0 * ( NdotL + NdotV - NdotL * NdotV ) + 1e-8;
	return ( fresnel * ashikhminD ) / ashikhminV;
}
vec3 environmentBRDF( float NdotV, float smoothness, vec3 f0 ) {
	const float t1 = 0.095 + smoothness * ( 0.6 + 4.19 * smoothness );
	const float t2 = NdotV + 0.025;
	const float t3 = 9.5 * smoothness * NdotV;
	const float a0 = t1 * t2 * ApproxExp2( 1 - 14 * NdotV );
	const float a1 = 0.4 + 0.6 * (1 - ApproxExp2( -t3 ) );
	return mix( vec3( a0 ), vec3( a1 ), f0.xyz );
}
float environmentBRDF( float NdotV, float smoothness, float f0 ) {
	const float t1 = 0.095 + smoothness * ( 0.6 + 4.19 * smoothness );
	const float t2 = NdotV + 0.025;
	const float t3 = 9.5 * smoothness * NdotV;
	const float a0 = t1 * t2 * ApproxExp2( 1 - 14 * NdotV );
	const float a1 = 0.4 + 0.6 * (1 - ApproxExp2( -t3 ) );
	return mix( a0, a1, f0 );
}
float specularAA( vec3 normal, float smoothness, float scale ) {
	const float Na = length( normal.xyz ) * scale;
	if ( Na < 1.0 ) {
		const float roughness = 1.0 - smoothness;
		const float Na2 = Na * Na;
		const float k = ( 3.0 * Na - Na * Na2 ) / ( 1.0 - Na2 );
		const float variance = 1.0 / ( 2.0 * k );
		return 1.0 - fastSqrtNR0( roughness * roughness + variance );
	}
	return smoothness;
}
struct particleVertexOutput_t {
	vec4 projPos;
	vec3 worldPos;
	vec4 color;
	vec4 materialUV;
	vec2 lightAtlasUV;
	vec3 normal;
	vec3 tangent;
	float overbright;
	float softParticleAlphaScale;
	float frameFrac;
	float alphaFade;
	float alphaScale;
	vec3 sumSH0;
	vec4 directionalLightingData;
};
struct lightingInput_t {
	vec3 albedo;
	vec3 emissiveMask;
	vec3 specular;
	float smoothness;
	uint packedSSSParms;
	float customSSScatering;
	vec3 normal;
	vec3 normalTS;
	vec3 normalSSS;
	float alpha;
	float ssdoDiffuseMul;
	float ambientOcclusion;
	uint directionalOcclusion;
	uvec3 directionalOcclusionBasis;
	vec3 view;
	vec3 position;
	vec4 texCoords;
	vec4 fragCoord;
	mat3x3 invTS;
	vec3 diffuse_lighting;
	vec3 specular_lighting;
	vec3 output_lighting;
	vec3 emissive;
	vec3 envprobes_lighting;
	vec3 envBRDF;
	float sunCausticsScale;
	uvec4 ticksDecals;
	uvec4 ticksProbes;
	uvec4 ticksLights;
	vec4 ambientSH0;
	vec4 ambientSH1;
	vec4 ambientSH2;
	vec4 debugMaterialBlendMask;
	uvec2 debugMaterials;
	vec2 debugHeightmap;
	float debugWoundBloodWeight;
	int debugShadowParallelSlice;
	int debugLODs;
	vec2 debugProbeAssignment;
	float debugLightingEnvProbesScale;
	vec3 debugLightingAmbient;
	int debugPrimitiveId;
	int numRenderedLights;
	int numRenderedProbes;
	int numRenderedDecals;
	float sunVolumeShadow;
	float brdfMask;
	float reflectionsMask;
};
struct vmtrSample_t {
	vec4 diffuse;
	vec4 specular;
	vec4 lightmap;
	vec4 normal;
	vec4 emissiveMask;
	float heightmap;
};
struct gbuffer_t {
	vec3 world_pos;
	vec3 view;
	vec3 normal;
	vec3 specular;
	vec3 reflection;
	float smoothness;
	float depth;
	vec3 phongEnvBRDF;
};
struct rayDesc_t {
	vec3 origin;
	vec3 direction;
	float tMin;
	float tMax;
};
uvec2 shaderClock( ) {
	return uvec2(0,0);
}
uvec2 clockDelta(uvec4 beforeAfterTicks) {
	return beforeAfterTicks.zw - beforeAfterTicks.xy;
}
float clockDeltaToFloat(uvec2 delta)
{
	return float(delta.y) * 0.00005;
}
vmtrSample_t defaultVmtrSample() {
	vmtrSample_t init;
	init.diffuse = vec4( 0 );
	init.specular = vec4( 0 );
	init.lightmap = vec4( 0 );
	init.normal = vec4( 0 );
	init.emissiveMask = vec4( 0 );
	init.heightmap = 0.0;
	return init;
}
lightingInput_t defaultLightingInput() {
	lightingInput_t init;
	init.albedo = vec3( 0 );
	init.specular = vec3( 0 );
	init.smoothness = 0;
	init.packedSSSParms = 0;
	init.customSSScatering = 0;
	init.normal = vec3( 0 );
	init.normalTS = vec3( 0, 0, 1 );
	init.normalSSS = vec3( 0, 0, 1 );
	init.emissiveMask = vec3( 0 );
	init.alpha = 1;
	init.ssdoDiffuseMul = 1;
	init.view = vec3( 0 );
	init.position = vec3( 0 );
	init.texCoords = vec4( 0 );
	init.fragCoord = vec4( 0 );
	init.invTS = mat3x3( vec3( 1, 0, 0), vec3( 0, 1, 0 ), vec3( 0, 0, 1 ) );
	init.diffuse_lighting = vec3( 0 );
	init.specular_lighting = vec3( 0 );
	init.output_lighting = vec3( 0 );
	init.emissive = vec3( 0 );
	init.envprobes_lighting = vec3( 0 );
	init.envBRDF = vec3( 0 );
	init.sunCausticsScale = 1.0;
	init.ticksDecals = uvec4( 0, 0, 0, 0 );
	init.ticksProbes = uvec4( 0, 0, 0, 0 );
	init.ticksLights = uvec4( 0, 0, 0, 0 );
	init.ambientSH0 = vec4( 0, 0, 0, 0 );
	init.ambientSH1 = vec4( 0, 0, 0, 0 );
	init.ambientSH2 = vec4( 0, 0, 0, 0 );
	init.debugMaterialBlendMask = vec4( 0 );
	init.debugMaterials = uvec2( 0, 0 );
	init.debugHeightmap = vec2( 0 );
	init.debugWoundBloodWeight = 0.0;
	init.debugShadowParallelSlice = -1;
	init.debugLODs = 0;
	init.debugProbeAssignment = vec2( 0 );
	init.debugLightingEnvProbesScale = 1.0;
	init.debugPrimitiveId = -1;
	init.sunVolumeShadow = 1;
	init.ambientOcclusion = 1;
	init.directionalOcclusion = 0;
	init.directionalOcclusionBasis = uvec3( 0, 0, 0 );
	init.debugLightingAmbient = vec3( 0 );
	init.brdfMask = float( 0.0 );
	init.reflectionsMask = 1.0;
	return init;
}
vec3 DecodeParticleNormalViewAligned( vec3 vertexN, vec3 camFront, float particle_curvature ) {
	const vec3 normal = ( vertexN.xyz / 255.0 ) * 2.0 - vec3( 1.0 );
	return mix( -camFront.xyz, normal, particle_curvature );
}
vec3 DecodeParticleNormal( vec3 vertexN, const vec4 transformX, const vec4 transformY, const vec4 transformZ ) {
	vec3 normalOut;
	{
		const vec3 normal = ( vertexN.xyz / 255.0 ) * 2.0 - vec3( 1.0 );
		vec4 normalTmp = vec4( normal, 0.0 );
		normalOut.x = dot( normalTmp, transformX );
		normalOut.y = dot( normalTmp, transformY );
		normalOut.z = dot( normalTmp, transformZ );
	}
	return normalOut;
}
float DecodeSoftParticleAlphaScale( float encodedAlphaScale ) {
	return max( 0.01, sqr( encodedAlphaScale ) * 100.0 );
}
float minDepth( float d1, float d2 ) {
	return max( d1, d2 );
}
float maxDepth( float d1, float d2 ) {
	return min( d1, d2 );
}
float minDepth4( vec4 depths ) {
	return max( depths.x, fmax3( depths.y, depths.z, depths.w ) );
}
float maxDepth4( vec4 depths ) {
	return min( depths.x, fmin3( depths.y, depths.z, depths.w ) );
}
float minDepth5( float d, vec4 depths ) {
	return fmax3( d, depths.x, fmax3( depths.y, depths.z, depths.w ) );
}
float maxDepth5( float d, vec4 depths ) {
	return fmin3( d, depths.x, fmin3( depths.y, depths.z, depths.w ) );
}
float lengthSqr( vec2 v ) {
	return dot( v, v );
}
float lengthSqr( vec3 v ) {
	return dot( v, v );
}
float GetLinearDepth( float ndcZ, bool removeCustomViewProjectionDepthBias ) {
	if ( removeCustomViewProjectionDepthBias ) {
		{
			ndcZ += float( ndcZ < _viewUniforms.rp_name_customviewprojectiondepthrangendc ) * _viewUniforms.rp_name_customviewprojectiondepthbias;
		};
	}
	return _viewUniforms.rp_name_projectionmatrixz.w / ( saturate( ndcZ ) + _viewUniforms.rp_name_projectionmatrixz.z );
}
float GetNdcDepth( float linearZ ) {
	float ndcZ = ( _viewUniforms.rp_name_projectionmatrixz.w / linearZ ) - _viewUniforms.rp_name_projectionmatrixz.z;
	return ndcZ;
}
vec2 unsignedToSignedVector( vec2 v ) {
	return ( v.xy * 255.0 / 128.0 ) - 1.0;
}
vec3 unsignedToSignedVector( vec3 v ) {
	return ( v.xyz * 255.0 / 128.0 ) - 1.0;
}
vec3 normalizeSafe( vec3 vec ) {
	return vec / ( length( vec ) + 0.00001 );
}
vec3 ReconstructNormal( vec2 normalTS, bool isFrontFacing ) {
	normalTS = unsignedToSignedVector( normalTS.xy );
	vec3 N = vec3( normalTS.x, normalTS.y, sqrt( saturate( 1.0 - normalTS.x * normalTS.x - normalTS.y * normalTS.y ) ) );
	if ( isFrontFacing == false ) {
		N.z = -N.z;
	}
	return N;
}
vec3 TransformNormal( vec3 normal, mat3x3 mat ) {
	return normalize( MatrixMul( mat, normal.xyz ) );
}
vec3 GetWorldSpaceNormal( vec2 normalTS, mat3x3 invTS, bool isFrontFacing ) {
	const vec3 N = ReconstructNormal( normalTS, isFrontFacing );
	return TransformNormal( N, invTS );
}
vec3 GetTangentSpaceNormal( vec3 normal, mat3x3 invTS ) {
	const mat3x3 transposeTS = transpose( invTS );
	return TransformNormal( normal, transposeTS );
}
vec2 GetWindowPos( vec3 viewPos, vec4 projection ) {
	return vec2( 0.5 ) + projection.xy * ( viewPos.xy / viewPos.z );
}
vec3 GetWindowPosZ( vec3 viewPos, vec4 projection ) {
	return vec3( vec2( 0.5 ) + projection.xy * ( viewPos.xy / viewPos.z ), ( projection.w / viewPos.z ) + projection.z ) ;
}
vec3 GetViewPos( vec3 winPos, vec4 inverseProjection0, vec4 inverseProjection1 ) {
	return vec3( inverseProjection0.xy * winPos.xy + inverseProjection0.zw, inverseProjection1.z ) / ( inverseProjection1.x * winPos.z + inverseProjection1.y );
}
vec3 GetFrustumVec( const vec2 normalizedScreenPosition ) {
	return ( ( vec3( ( _viewUniforms.rp_name_frustumvectl_x ), ( _viewUniforms.rp_name_frustumvectl_y ), ( _viewUniforms.rp_name_frustumvectl_z ) ).xyz + vec3( ( _viewUniforms.rp_name_frustumvecdirx_x ), ( _viewUniforms.rp_name_frustumvecdirx_y ), ( _viewUniforms.rp_name_frustumvecdirx_z ) ).xyz * normalizedScreenPosition.x ) + vec3( ( _viewUniforms.rp_name_frustumvecdiry_x ), ( _viewUniforms.rp_name_frustumvecdiry_y ), ( _viewUniforms.rp_name_frustumvecdiry_z ) ).xyz * normalizedScreenPosition.y );
}
vec3 GetWorldPosition( const vec2 normalizedScreenPosition, const float linearZ ) {
	const vec3 frustumVec = GetFrustumVec( normalizedScreenPosition );
	return vec3( ( _viewUniforms.rp_name_globalvieworigin_x ), ( _viewUniforms.rp_name_globalvieworigin_y ), ( _viewUniforms.rp_name_globalvieworigin_z ) ).xyz + frustumVec * linearZ;
}
vec3 GetCenteredWorldPosition( const vec2 normalizedScreenPosition, const float linearZ ) {
	const vec3 frustumVec = GetFrustumVec( normalizedScreenPosition );
	return frustumVec * linearZ;
}
vec3 GetCenteredWorldPositionForReprojection( const vec2 normalizedScreenPosition, const float linearZ ) {
	const vec3 frustumVec = GetFrustumVec( normalizedScreenPosition );
	return vec3( ( _viewUniforms.rp_name_globalvieworigindeltatoprev_x ), ( _viewUniforms.rp_name_globalvieworigindeltatoprev_y ), ( _viewUniforms.rp_name_globalvieworigindeltatoprev_z ) ).xyz + frustumVec * linearZ;
}
uint ReverseBits2( uint idx ) {
	idx = ( ( idx & 1 ) << 1) | ( ( idx & 0x2 ) >> 1 );
	return idx;
}
uint ReverseBits3( uint idx ) {
	idx = ( idx & 0x4 ) >> 2 | ( idx & 0x1 ) << 2 | ( idx & 0x2 );
	return idx;
}
uint ReverseBits4( uint idx ) {
	idx = ( ( idx & 0x5 ) << 1) | ( ( idx & 0xA ) >> 1 );
	idx = ( ( idx & 0x3 ) << 2) | ( ( idx & 0xC ) >> 2 );
	return idx;
}
uint ReverseBits8( uint idx ) {
	idx = ( ( idx & 0x55 ) << 1) | ( ( idx & 0xAA ) >> 1 );
	idx = ( ( idx & 0x33 ) << 2) | ( ( idx & 0xCC ) >> 2 );
	idx = ( ( idx & 0x0F ) << 4) | ( ( idx & 0xF0 ) >> 4 );
	return idx;
}
uint ReverseBits16( uint idx ) {
	idx = ( ( idx & 0x5555 ) << 1) | ( ( idx & 0xAAAA ) >> 1 );
	idx = ( ( idx & 0x3333 ) << 2) | ( ( idx & 0xCCCC ) >> 2 );
	idx = ( ( idx & 0x0F0F ) << 4) | ( ( idx & 0xF0F0 ) >> 4 );
	idx = ( ( idx & 0x00FF ) << 8) | ( ( idx & 0xFF00 ) >> 8 );
	return idx;
}
uint ReverseBits32( uint idx ) {
	idx = ( idx << 16 ) | ( idx >> 16);
	idx = ( ( idx & 0x55555555 ) << 1) | ( ( idx & 0xAAAAAAAA ) >> 1 );
	idx = ( ( idx & 0x33333333 ) << 2) | ( ( idx & 0xCCCCCCCC ) >> 2 );
	idx = ( ( idx & 0x0F0F0F0F ) << 4) | ( ( idx & 0xF0F0F0F0 ) >> 4 );
	idx = ( ( idx & 0x00FF00FF ) << 8) | ( ( idx & 0xFF00FF00 ) >> 8 );
	return idx;
}
float ReverseBits32ToFloat( uint idx ) {
	idx = ReverseBits32( idx );
	return float( idx ) * 2.3283064365386963e-10;
}
uint CompactBits1( uint idx ) {
	idx &= 0x55555555;
	idx = ( idx ^ ( idx >> 1 ) ) & 0x33333333;
	idx = ( idx ^ ( idx >> 2 ) ) & 0x0f0f0f0f;
	idx = ( idx ^ ( idx >> 4 ) ) & 0x00ff00ff;
	idx = ( idx ^ ( idx >> 8 ) ) & 0x0000ffff;
	return idx;
}
uvec2 MortonOrder2D( uint idx ) {
	return uvec2( CompactBits1( idx >> 0 ), CompactBits1( idx >> 1 ) );
}
ivec2 GetFragmentPositionMortonOrder( ivec2 fragmentPosition, ivec2 groupSize ) {
	ivec2 fragmentPosGroup = fragmentPosition.xy % groupSize.xy;
	fragmentPosition -= fragmentPosGroup;
	fragmentPosition += ivec2( MortonOrder2D( uint( fragmentPosGroup.x + fragmentPosGroup.y * groupSize.x ) ) );
	return fragmentPosition;
}
vec2 Hammersley2D( uint numSamples, uint idx ) {
	const float rcpNumSamples = 1.0 / float( numSamples );
	return vec2( float( idx + 1 ) * rcpNumSamples, ReverseBits32ToFloat( idx + 1 ) );
}
vec2 Hammersley2D_4bits( uint numSamples, uint idx ) {
	uint idxClamped = idx & 0xF;
	return vec2( float( idxClamped ), float( ReverseBits4( idxClamped ) ) ) * 1.0 / float( numSamples );
}
vec2 Hammersley2D_3bits( uint numSamples, uint idx ) {
	uint idxClamped = idx & 0x7;
	return vec2( float( idxClamped ), float( ReverseBits3( idxClamped ) ) ) * 1.0 / float( numSamples );
}
float BayerDither2x2( uvec2 samplePos, uint sampleOffset ) {
	const uvec2 samplePosWrap = samplePos & 1;
	const uint linearIdx = ( samplePosWrap.x + ( samplePosWrap.y << 1 ) + sampleOffset ) & 3;
	return linearIdx == 0 ? 0.0 : ( float( ( uint( 306 ) >> ( ( linearIdx - 1 ) << 2 ) ) & 0xF ) / 4.0 );
}
float BayerDither3x3( uvec2 samplePos, uint sampleOffset ) {
	const uvec2 samplePosWrap = samplePos % 3;
	const uint linearIdx = ( samplePosWrap.x + samplePosWrap.y * 3 + sampleOffset ) % 9;
	return linearIdx == 0 ? 0.0 : ( float( ( uint( 2168608311 ) >> ( ( linearIdx - 1 ) << 2 ) ) & 0xF ) / 9.0 );
}
float BayerDither4x4( uvec2 samplePos, uint sampleOffset ) {
	const uvec2 samplePosWrap = samplePos & 3;
	return float( ( ( ( 2068378560 * ( 1 - ( samplePosWrap.x >> 1 ) ) + 1500172770 * ( samplePosWrap.x >> 1 ) ) >> ( ( samplePosWrap.y + ( ( samplePosWrap.x & 1 ) << 2 ) ) << 2 ) ) + sampleOffset ) & 0xF ) / 16.0;
}
float hash2D( vec2 v ) {
	return fract( 1.0e4 * sin( 17.0 * v.x + 0.1 * v.y ) * ( 0.1 + abs( sin( 13.0 * v.y + v.x ) ) ) );
}
float hash3D( vec3 v ) {
	return hash2D( vec2( hash2D( v.xy ), v.z ) );
}
mat3x3 BuildBasis( vec3 n ) {
	float sign = ( n.z >= 0.0 ) ? 1.0 : -1.0;
	const float a = -1.0 / ( sign + n.z );
	const float b = n.x * n.y * a;
	const vec3 b1 = vec3( 1.0 + sign * n.x * n.x * a, sign * b, -sign * n.x );
	const vec3 b2 = vec3( b, sign + n.y * n.y * a, -n.y );
	return mat3x3( b1, b2, n );
}
vec2 OctWrap( vec2 v ) {
	return ( 1.0 - abs( v.yx ) ) * vec2( ( v.x >= 0.0 ? 1.0 : -1.0 ), ( v.y >= 0.0 ? 1.0 : -1.0 ) );
}
vec2 NormalOctEncode( vec3 n, bool compress_range ) {
	n /= ( abs( n.x ) + abs( n.y ) + abs( n.z ) );
	n.xy = n.z >= 0.0 ? n.xy : OctWrap( n.xy );
	if ( compress_range ) {
		n.xy = n.xy * 0.5 + 0.5;
	}
	return n.xy;
}
vec3 NormalOctDecode( vec2 encN, bool expand_range ) {
	if ( expand_range ) {
		encN = encN * 2.0 - 1.0;
	}
	vec3 n;
	n.z = 1.0 - abs( encN.x ) - abs( encN.y );
	n.xy = n.z >= 0.0 ? encN.xy : OctWrap( encN.xy );
	n = normalize( n );
	return n;
}
float SmoothnessEncode( float s ) {
	const float s1 = fastSqrtNR1( abs( s ) );
	return ( s > 0 ? s1 : -s1 ) * 0.5 + 0.5;
}
vec2 SmoothnessDecode( float s ) {
	const float expanded_s = s * 2.0 - 1.0;
	return vec2( sqr( expanded_s ), expanded_s > 0 ? 1.0 : 0.0 );
}
vec4 tex2Dlod_AtlasBilinear(
sampler2D image,
vec4 uv, vec4 scaleBias, vec2 res ) {
	vec2 subRes = floor( scaleBias.xy * res );
	const vec2 rcpSubRes = 1.0 / subRes;
	vec2 scaled = fract( uv.xy ) * subRes;
	vec2 fracUV = fract( scaled );
	vec2 uv00 = ( floor( scaled ) - 0.5 ) * rcpSubRes;
	vec2 uv01 = ( floor( scaled + vec2(1,0) ) - 0.5 ) * rcpSubRes;
	vec2 uv10 = ( floor( scaled + vec2(0,1) ) - 0.5 ) * rcpSubRes;
	vec2 uv11 = ( floor( scaled + vec2(1,1) ) - 0.5 ) * rcpSubRes;
	vec4 t00 = tex2Dlod( image, vec4( fract(uv00) * scaleBias.xy + scaleBias.zw, 0, uv.w ) );
	vec4 t01 = tex2Dlod( image, vec4( fract(uv01) * scaleBias.xy + scaleBias.zw, 0, uv.w ) );
	vec4 t10 = tex2Dlod( image, vec4( fract(uv10) * scaleBias.xy + scaleBias.zw, 0, uv.w ) );
	vec4 t11 = tex2Dlod( image, vec4( fract(uv11) * scaleBias.xy + scaleBias.zw, 0, uv.w ) );
	vec4 t0 = mix( t00, t01, fracUV.x );
	vec4 t1 = mix( t10, t11, fracUV.x );
	return mix( t0, t1, fracUV.y );
}
float w0(float a) { return (1.0/6.0)*(a*(a*(-a + 3.0) - 3.0) + 1.0); }
float w1(float a) { return (1.0/6.0)*(a*a*(3.0*a - 6.0) + 4.0); }
float w2(float a) { return (1.0/6.0)*(a*(a*(-3.0*a + 3.0) + 3.0) + 1.0); }
float w3(float a) { return (1.0/6.0)*(a*a*a); }
float g0(float a) { return w0(a) + w1(a); }
float g1(float a) { return w2(a) + w3(a); }
float h0(float a) { return -1.0 + w1(a) / (w0(a) + w1(a)); }
float h1(float a) { return 1.0 + w3(a) / (w2(a) + w3(a)); }
float AngleToNGon( float theta, float n ) {
	return cos( 3.14159265358979323846 / n ) / cos( theta - ( 2.0 * 3.14159265358979323846 / n ) * floor( ( n * theta + 3.14159265358979323846 ) / ( 2.0 * 3.14159265358979323846 ) ) );
}
vec2 ToUnitDisk( vec2 tc ) {
	float phi, r;
	const float a = 2.0 * tc.x - 1;
	const float b = 2.0 * tc.y - 1;
	if ( abs( a ) > abs( b ) ) {
		r = a;
		phi = ( 3.14159265358979323846 / 4.0 ) * ( b / ( a + 1e-6 ) );
	}
	else {
		r = b;
		phi = ( 3.14159265358979323846 / 2.0 ) - ( 3.14159265358979323846 / 4.0 ) * ( a / ( b + 1e-6 ) );
	}
	return vec2( r * cos( phi ), r * sin( phi ) );
}
float ColorDodge( float colorSource, float colorDest ) {
	float finalColor;
	finalColor = ( colorDest <= 0.0 ) ? 0.0 : ( ( colorSource >= 1.0 ) ? 1.0 : ( min( 1.0, colorDest / ( 1.0 - colorSource ) ) ) );
	return finalColor;
}
float ColorBurn( float colorSource, float colorDest ) {
	float finalColor;
	finalColor = ( colorDest >= 1.0 ) ? 1.0 : ( ( colorSource <= 0.0 ) ? 0.0 : ( 1.0 - min( 1.0, ( 1.0 - colorDest ) / colorSource ) ) );
	return finalColor;
}
float ColorScreen( float colorSource, float colorDest ) {
	float finalColor;
	finalColor = ( colorSource + colorDest ) - ( colorSource * colorDest );
	return finalColor;
}
float ColorOverlay( float colorSource, float colorDest ) {
	float finalColor;
	finalColor = ( colorDest <= 0.5 ) ? 2.0 * colorSource * colorDest : ( 1.0 - 2.0 * ( 1.0 - saturate( colorSource ) ) * ( 1.0 - saturate( colorDest ) ) );
	return finalColor;
}
float RangeExpand( float value, float minValue, float maxValue ) {
	float range = max( maxValue - minValue, 0.01 );
	float compressedValue = max( value - minValue, 0.0 ) / range;
	compressedValue = clamp( compressedValue, 0.0, 1.0 );
	return mix( 0.0, 1.0, compressedValue );
}
vec2 RaytraceSphere( vec3 rayOrigin, vec3 rayDirection, vec3 sphereCenter, float sphereRadius ) {
	rayOrigin -= sphereCenter;
	float A = dot( rayDirection, rayDirection );
	float B = 2 * dot( rayOrigin, rayDirection );
	float C = dot( rayOrigin, rayOrigin ) - sphereRadius * sphereRadius;
	float D = B * B - 4 * A * C;
	if( D < 0 ) {
		return vec2( -1, -1 );
	}
	else {
		D = sqrt(D);
		return vec2( -B - D, -B + D ) / ( 2 * A );
	}
}
float GetRayleighPhase( float VdotL ) {
	return ( 3.0 / ( 16.0 * 3.14159265358979323846 ) ) * ( 1.0 + VdotL * VdotL );
}
float GetMiePhase( float VdotL, float g ) {
	return ( 3.0 / (8.0 * 3.14159265358979323846 ) ) * ( ( ( 1.0 - g * g ) * ( 1.0 + VdotL * VdotL ) ) / ( ( 2.0 + g * g ) * pow( abs( 1.0 + g * g - 2.0 * g * VdotL ), 1.5 ) ) );
}
float HGPhase( float VdotL, float g ) {
	const float denom = 1.0 - sqr( g );
	const float div = ( 1.0 + sqr( g ) + 2.0 * g * -VdotL );
	return denom / ( ( 4.0 * 3.14159265358979323846 ) * div * sqrt( div ) );
}
vec3 quatRotateVec( vec4 q, vec3 v ) {
	vec3 t;
	t.x = ( q.z * v.y - q.y * v.z ) + q.w * v.x;
	t.y = ( q.x * v.z - q.z * v.x ) + q.w * v.y;
	t.z = ( q.y * v.x - q.x * v.y ) + q.w * v.z;
	vec3 o;
	o.x = ( q.z * t.y - q.y * t.z );
	o.x += o.x + v.x;
	o.y = ( q.x * t.z - q.z * t.x );
	o.y += o.y + v.y;
	o.z = ( q.y * t.x - q.x * t.y );
	o.z += o.z + v.z;
	return o;
}
bool FragmentIsFirstPerson( float viewGeoIds ) {
	return ( viewGeoIds == 0 ) ? true : false;
}
uint PICKING_FIRST_PERSON = 0x80000000;
uint PICKING_IMPOSTER_CLOUDS = 0x40000000;
uint GPU_TRACE_REPORT_NONE = 0x00000000;
uint GPU_TRACE_REPORT_INFO = 0x10000000;
uint GPU_TRACE_REPORT_WARNING = 0x20000000;
uint GPU_TRACE_REPORT_ASSERT = 0x30000000;
uint GPU_TRACE_REPORT_TOOLS = 0x40000000;
uint GPU_TRACE_REPORT_STRUCTURED = 0x50000000;
uint GPU_TRACE_SYSTEM_LOG = 0x00000000;
uint GPU_TRACE_SYSTEM_PARTICLE = 0x01000000;
uint GPU_TRACE_SYSTEM_LIGHTING = 0x02000000;
uint GPU_TRACE_SYSTEM_MISC = 0x03000000;
uint GPU_TRACE_SYSTEM_LIGHT_LIST = 0x04000000;
uint GPU_TRACE_SYSTEM_TRANSFORM = 0x05000000;
uint GPU_TRACE_SYSTEM_DECAL_LIST = 0x06000000;
uint GPU_TRACE_SYSTEM_GEO_DECAL = 0x07000000;
uint GPU_TRACE_SYSTEM_VERTEX_INFO = 0x08000000;
uint GPU_TRACE_SYSTEM_WATER = 0x09000000;
uint GPU_TRACE_SYSTEM_IMAGE_INFO = 0x0A000000;
uint MakeGpuTraceOp( uint system, uint reportLevel, uint opCode ) {
	return system + reportLevel + opCode;
}
void AllocTrace( inout uint traceBegin, uint numPackets ) {
	{ traceBegin = atomicAdd( tracebuffer[ 128 * 1024 ].a, numPackets ); };
}
void WriteAllocatedTrace( uint traceBegin, uint slotOffset, uint av, uint bv, uint cv, uint dv ) {
	uint slot = ( traceBegin + slotOffset ) % ( 128 * 1024 ); tracebuffer[ slot ].a = uint( av ); tracebuffer[ slot ].b = uint( bv ); tracebuffer[ slot ].c = uint( cv ); tracebuffer[ slot ].d = uint( dv );
}
void WriteSingleTrace( uint av, uint bv, uint cv, uint dv ) {
	uint idx;
	AllocTrace( idx, 1 );
	WriteAllocatedTrace( idx, 0, av, bv, cv, dv );
}
void WritePrintfData( uint offset, uint content ) { gpudebugprintfqueue[ offset ] = content;
}
void WritePrintfCommand( uint commandIndex, vec3 worldPos, float renderSize, vec4 textColor, float lifespan, uint dataOffset, uint stringLength, uint numParameters ) { gpudebugprintfcommands[ commandIndex ].dataOffset = dataOffset; gpudebugprintfcommands[ commandIndex ].stringLength = stringLength; gpudebugprintfcommands[ commandIndex ].numParameters = numParameters; gpudebugprintfcommands[ commandIndex ].color = packR8G8B8A8( textColor.wzyx ); gpudebugprintfcommands[ commandIndex ].startTime = _viewUniforms.rp_name_systime; gpudebugprintfcommands[ commandIndex ].stopTime = _viewUniforms.rp_name_systime + lifespan; gpudebugprintfcommands[ commandIndex ].startOpacity = textColor.a; gpudebugprintfcommands[ commandIndex ].worldPosX = worldPos.x; gpudebugprintfcommands[ commandIndex ].worldPosY = worldPos.y; gpudebugprintfcommands[ commandIndex ].worldPosZ = worldPos.z; gpudebugprintfcommands[ commandIndex ].renderSize = renderSize;
}
uint GetGpuDebugPrintfQueueCount() {
	return _viewUniforms.rp_name_gpudebugprintfqueuesize / 4;
}
void AllocPrintfData( uint dataSize, inout uint printfCommandIndex, inout uint formatStringOffset ) {
	if ( _viewUniforms.rp_name_gpudebuggeometrypause != 0 ) {
		printfCommandIndex = 0xffffffff;
		formatStringOffset = ( ( 1 << 18 ) - 1 );
		return;
	}
	const uint alignedDataSize = ( dataSize + 16 - 1 ) / 16;
	const uint packedCounter = ( 1 << 18 ) | ( alignedDataSize & ( ( 1 << 18 ) - 1 ) );
	const uint oldFormatStringCounter = ( gpudebugprintfqueue[ 0 ] & ( ( 1 << 18 ) - 1 ) ) * 16;
	uint outCounter;
	{ outCounter = atomicAdd( gpudebugprintfqueue[ 0 ], packedCounter ); };
	printfCommandIndex = outCounter >> 18;
	formatStringOffset = ( outCounter & ( ( 1 << 18 ) - 1 ) ) * 16;
	if ( oldFormatStringCounter > formatStringOffset ) {
		formatStringOffset = ( ( 1 << 18 ) - 1 );
	}
}
uint HashMix( uint value ) {
	value ^= value >> 16;
	value *= 0x85ebca6b;
	value ^= value >> 13;
	value *= 0xc2b2ae35;
	value ^= value >> 16;
	return value;
}
uint HashCombine( const uint hash1, const uint hash2 ) {
	return hash1 ^ ( hash2 + 0x9e3779b9 + ( hash1 << 6 ) + ( hash1 >> 2 ) );
}
uint GetCulledBits( vec4 hPos ) {
	uint cullBits = 0;
	cullBits |= hPos.x < -hPos.w ? 1 : 0;
	cullBits |= hPos.x > hPos.w ? 2 : 0;
	cullBits |= hPos.y < -hPos.w ? 4 : 0;
	cullBits |= hPos.y > hPos.w ? 8 : 0;
	cullBits |= ( hPos.z < 0 ) ? 16 : 0;
	cullBits |= ( hPos.z > hPos.w ) ? 32 : 0;
	cullBits |= hPos.w <= 0 ? 64 : 0;
	return cullBits;
}
vec3 PerpendicularVector( const vec3 v ) {
	return ( abs( v.x ) > abs( v.z ) ) ? vec3( -v.y, v.x, 0.0 ) : vec3( 0.0, -v.z, v.y );
}
vec4 quaternionSlerp( vec4 from, vec4 to, const float t ) {
	float scale0;
	float scale1;
	float cosom = from.x * to.x + from.y * to.y + from.z * to.z + from.w * to.w;
	float absCosom = abs( cosom );
	if ( ( 1.0 - absCosom ) > 1e-6 ) {
		scale0 = 1.0 - absCosom * absCosom;
		float sinom = 1.0 / sqrt( scale0 );
		float omega = fastAtan2( scale0 * sinom, absCosom );
		scale0 = sin( ( 1.0 - t ) * omega ) * sinom;
		scale1 = sin( t * omega ) * sinom;
	} else {
		scale0 = 1.0 - t;
		scale1 = t;
	}
	scale1 = ( cosom >= 0.0 ) ? scale1 : -scale1;
	vec4 interpolated;
	interpolated.x = scale0 * from.x + scale1 * to.x;
	interpolated.y = scale0 * from.y + scale1 * to.y;
	interpolated.z = scale0 * from.z + scale1 * to.z;
	interpolated.w = scale0 * from.w + scale1 * to.w;
	return interpolated;
}
mat3x3 quaternionToRotationMatrix( vec4 q ) {
	const float x2 = q.x + q.x;
	const float y2 = q.y + q.y;
	const float z2 = q.z + q.z;
	const float xx = q.x * x2;
	const float xy = q.x * y2;
	const float xz = q.x * z2;
	const float yy = q.y * y2;
	const float yz = q.y * z2;
	const float zz = q.z * z2;
	const float wx = q.w * x2;
	const float wy = q.w * y2;
	const float wz = q.w * z2;
	mat3x3 result;
	result[ 0 ][ 0 ] = 1.0 - ( yy + zz );
	result[ 0 ][ 1 ] = xy + wz;
	result[ 0 ][ 2 ] = xz - wy;
	result[ 1 ][ 0 ] = xy - wz;
	result[ 1 ][ 1 ] = 1.0 - ( xx + zz );
	result[ 1 ][ 2 ] = yz + wx;
	result[ 2 ][ 0 ] = xz + wy;
	result[ 2 ][ 1 ] = yz - wx;
	result[ 2 ][ 2 ] = 1.0 - ( xx + yy );
	return result;
}
mat3x4 createMatrixFromOriginAxisScale( vec3 origin, mat3x3 axis, vec3 scale ) {
	mat3x4 result;
	result[ 0 ][ 0 ] = axis[ 0 ][ 0 ] * scale[ 0 ];
	result[ 0 ][ 1 ] = axis[ 1 ][ 0 ] * scale[ 1 ];
	result[ 0 ][ 2 ] = axis[ 2 ][ 0 ] * scale[ 2 ];
	result[ 0 ][ 3 ] = origin[ 0 ];
	result[ 1 ][ 0 ] = axis[ 0 ][ 1 ] * scale[ 0 ];
	result[ 1 ][ 1 ] = axis[ 1 ][ 1 ] * scale[ 1 ];
	result[ 1 ][ 2 ] = axis[ 2 ][ 1 ] * scale[ 2 ];
	result[ 1 ][ 3 ] = origin[ 1 ];
	result[ 2 ][ 0 ] = axis[ 0 ][ 2 ] * scale[ 0 ];
	result[ 2 ][ 1 ] = axis[ 1 ][ 2 ] * scale[ 1 ];
	result[ 2 ][ 2 ] = axis[ 2 ][ 2 ] * scale[ 2 ];
	result[ 2 ][ 3 ] = origin[ 2 ];
	return result;
}
mat3x4 createInverseMatrixFromOriginAxisScale( vec3 origin, mat3x3 axis, vec3 scale ) {
	vec3 scaleRcp = vec3( 1.0 / scale.x, 1.0 / scale.y, 1.0 / scale.z );
	mat3x4 result;
	result[ 0 ][ 0 ] = axis[ 0 ][ 0 ] * scaleRcp[ 0 ];
	result[ 0 ][ 1 ] = axis[ 0 ][ 1 ] * scaleRcp[ 0 ];
	result[ 0 ][ 2 ] = axis[ 0 ][ 2 ] * scaleRcp[ 0 ];
	result[ 1 ][ 0 ] = axis[ 1 ][ 0 ] * scaleRcp[ 1 ];
	result[ 1 ][ 1 ] = axis[ 1 ][ 1 ] * scaleRcp[ 1 ];
	result[ 1 ][ 2 ] = axis[ 1 ][ 2 ] * scaleRcp[ 1 ];
	result[ 2 ][ 0 ] = axis[ 2 ][ 0 ] * scaleRcp[ 2 ];
	result[ 2 ][ 1 ] = axis[ 2 ][ 1 ] * scaleRcp[ 2 ];
	result[ 2 ][ 2 ] = axis[ 2 ][ 2 ] * scaleRcp[ 2 ];
	result[ 0 ][ 3 ] = -result[ 0 ][ 0 ] * origin.x - result[ 0 ][ 1 ] * origin.y - result[ 0 ][ 2 ] * origin.z;
	result[ 1 ][ 3 ] = -result[ 1 ][ 0 ] * origin.x - result[ 1 ][ 1 ] * origin.y - result[ 1 ][ 2 ] * origin.z;
	result[ 2 ][ 3 ] = -result[ 2 ][ 0 ] * origin.x - result[ 2 ][ 1 ] * origin.y - result[ 2 ][ 2 ] * origin.z;
	return result;
}
vec3 convertLinearToST2084( vec3 normalizedLinearValue ) {
	float c1 = 0.8359375;
	float c2 = 18.8515625;
	float c3 = 18.6875;
	float m1 = 0.1593017578;
	float m2 = 78.84375;
	vec3 Lm = pow( abs( normalizedLinearValue ), vec3( m1 ) );
	vec3 ST2084 = pow( ( vec3( c1 ) + vec3( c2 ) * Lm ) / ( vec3( 1.0 ) + vec3( c3 ) * Lm ), vec3( m2 ) );
	return ST2084;
}
float CalcPrimaryRayConeSpreadAngle() {
	const float pixelHeightAtZOne = 2.0 / ( _viewUniforms.rp_name_projectionmatrixy.y * _viewUniforms.rp_name_renderviewsize.y );
	return pixelHeightAtZOne;
}
float CalcTexLodFactor( float hitTriangleArea, vec2 texEdge[ 2 ], float rayConeWidthFactor ) {
	const float texArea = 0.5 * abs( texEdge[ 0 ].x * texEdge[ 1 ].y - texEdge[ 0 ].y * texEdge[ 1 ].x );
	const float areaRatio = texArea / hitTriangleArea;
	const float lodConstant = 0.5 * log2( areaRatio );
	return lodConstant + rayConeWidthFactor;
}
float CalcTexLodRayCone( float texLodFactor, vec2 texSize, float texAreaScale, float lodBias ) {
	return max( 0, texLodFactor + 0.5 * log2( texAreaScale * texSize.x * texSize.y ) + lodBias );
}
float CalcReflectionRayConeSpreadAngle( float initialSpreadAngle, float surfaceSmoothness ) {
	const float tweak = 2.0;
	float roughness = ( 1.0 - surfaceSmoothness * 0.8 );
	roughness *= roughness;
	roughness *= roughness;
	const float alpha = pow( roughness, tweak );
	const float alphaSquared = min( alpha * alpha, 0.999 );
	const float variance = 0.5 * ( alphaSquared / ( 1.0 - alphaSquared ) );
	const float roughnessSpreadAngle = 2.0 * sqrt( variance );
	const float surfaceSpreadAngle = 0.0;
	return initialSpreadAngle + surfaceSpreadAngle + roughnessSpreadAngle;
}
struct bsphere_t {
	vec3 position;
	float radius;
};
struct aabb_t {
	vec3 bmin;
	vec3 bmax;
};
struct obb_t {
	vec3 bmin;
	vec3 bmax;
	vec4 projR;
	vec4 projS;
	vec4 projT;
	vec4 projQ;
};
bool OverlapsBounds( aabb_t aabb1, aabb_t aabb2 ) {
	const bool overlap = ( aabb1.bmin.x > aabb2.bmax.x || aabb1.bmin.y > aabb2.bmax.y || aabb1.bmin.z > aabb2.bmax.z ||
	aabb1.bmax.x < aabb2.bmin.x || aabb1.bmax.y < aabb2.bmin.y || aabb1.bmax.z < aabb2.bmin.z )? false : true;
	return overlap;
}
bool ContainsBounds( aabb_t aabb1, aabb_t aabb2, float epsilon ) {
	const bool inside = ( aabb1.bmin.x > aabb2.bmin.x - epsilon && aabb1.bmin.y > aabb2.bmin.y - epsilon && aabb1.bmin.z > aabb2.bmin.z - epsilon &&
	aabb1.bmax.x < aabb2.bmax.x + epsilon && aabb1.bmax.y < aabb2.bmax.y + epsilon && aabb1.bmax.z < aabb2.bmax.z + epsilon )? true : false;
	return inside;
}
bool OverlapsBounds( bsphere_t bsphere, aabb_t aabb ) {
	float sqDist = 0;
	sqDist += ( bsphere.position.x < aabb.bmin.x ) ? sqr( aabb.bmin.x - bsphere.position.x ) : 0;
	sqDist += ( bsphere.position.x > aabb.bmax.x ) ? sqr( bsphere.position.x - aabb.bmax.x ) : 0;
	sqDist += ( bsphere.position.y < aabb.bmin.y ) ? sqr( aabb.bmin.y - bsphere.position.y ) : 0;
	sqDist += ( bsphere.position.y > aabb.bmax.y ) ? sqr( bsphere.position.y - aabb.bmax.y ) : 0;
	sqDist += ( bsphere.position.z < aabb.bmin.z ) ? sqr( aabb.bmin.z - bsphere.position.z ) : 0;
	sqDist += ( bsphere.position.z > aabb.bmax.z ) ? sqr( bsphere.position.z - aabb.bmax.z ) : 0;
	return sqDist <= sqr( bsphere.radius );
}
bool OverlapsBounds( aabb_t aabb, obb_t obb ) {
	aabb_t obbAABB;
	obbAABB.bmin = obb.bmin;
	obbAABB.bmax = obb.bmax;
	if ( OverlapsBounds( aabb, obbAABB ) == false ) {
		return false;
	}
	aabb_t cellLocalAABB;
	cellLocalAABB.bmin = vec3( 1e30 );
	cellLocalAABB.bmax = vec3( -1e30 );
	vec3 currVert = vec3( aabb.bmin.xyz );
	vec3 projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmax.xyz );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmin.x, aabb.bmax.yz );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmax.x, aabb.bmin.yz );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmax.x, aabb.bmin.y, aabb.bmax.z );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmin.x, aabb.bmax.y, aabb.bmin.z );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmax.xy, aabb.bmin.z );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	currVert = vec3( aabb.bmin.xy, aabb.bmax.z );
	projTC = vec3( dot( currVert.xyz, obb.projS.xyz ) + obb.projS.w,
	dot( currVert.xyz, obb.projT.xyz ) + obb.projT.w,
	dot( currVert.xyz, obb.projQ.xyz ) + obb.projQ.w );
	projTC.xy /= abs( projTC.z );
	projTC.z = dot( currVert.xyz, obb.projR.xyz ) + obb.projR.w;
	cellLocalAABB.bmin = min( projTC.xyz, cellLocalAABB.bmin );
	cellLocalAABB.bmax = max( projTC.xyz, cellLocalAABB.bmax );
	aabb_t identityAABB;
	identityAABB.bmin = vec3( 0 );
	identityAABB.bmax = vec3( 1 );
	if ( OverlapsBounds( cellLocalAABB, identityAABB ) == false ) {
		return false;
	}
	return true;
}
uint GetLightGridCascade( vec3 worldPosition ) {
	const vec3 localGridPos = abs( worldPosition.xyz - vec3( ( _viewUniforms.rp_name_globalvieworigin_x ), ( _viewUniforms.rp_name_globalvieworigin_y ), ( _viewUniforms.rp_name_globalvieworigin_z ) ).xyz );
	const uint cascadeIdx = uint( log2( fmax3( localGridPos.x, localGridPos.y, localGridPos.z ) * ( 2.0 / _viewUniforms.rp_name_lightgridbounds ) ) + 1.0 );
	return min( cascadeIdx, _viewUniforms.rp_name_lightgridcascades - 1 );
}
uint GetLightGridCellOffset( vec3 worldPosition ) {
	const uint LIGHTGRID_LIGHTLIST_STRIDE = 64;
	const uint LIGHTGRID_CASCADE_STRIDE = uint( vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).x * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).y * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).z ) * 64;
	const uint cascadeIdx = GetLightGridCascade( worldPosition.xyz );
	const vec3 lightGridBoundsMin = lightgridcascadeparmsubo[ cascadeIdx * 4 + 1 ].xyz;
	const vec3 lightGridBoundsMax = lightgridcascadeparmsubo[ cascadeIdx * 4 + 2 ].xyz;
	const vec3 bounds = lightGridBoundsMax.xyz - lightGridBoundsMin.xyz;
	const vec3 worldTolocal = worldPosition.xyz - lightGridBoundsMin.xyz;
	const vec3 worldTolocalGrid = clamp( floor( ( worldTolocal / bounds.xyz ) * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).xyz ), vec3( 0 ), vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).xyz - vec3( 1 ) );
	const uint lightGridCellOffset = cascadeIdx * LIGHTGRID_CASCADE_STRIDE + ( ( uint( worldTolocalGrid.x + worldTolocalGrid.y * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).x ) + uint( worldTolocalGrid.z * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).x * vec3( ( _viewUniforms.rp_name_lightgridresolution_x ), ( _viewUniforms.rp_name_lightgridresolution_y ), ( _viewUniforms.rp_name_lightgridresolution_z ) ).y ) ) * LIGHTGRID_LIGHTLIST_STRIDE );
	return lightGridCellOffset;
}
float pow10 ( float f ) {
	return pow( 10.0, f);
}
vec3 pow10 ( vec3 v ) {
	return pow( vec3( 10.0 ), v );
}
const mat3x3 D65_2_D60_CAT = {
	vec3( 1.01303, 0.00610531, -0.014971 ),
	vec3( 0.00769823, 0.998165, -0.00503203 ),
	vec3( -0.00284131, 0.00468516, 0.924507 ),
};
const mat3x3 D60_2_D65_CAT = {
	vec3( 0.9872288, -0.0061133, 0.01595341 ),
	vec3( -0.0075984, 1.00185983, 0.00533 ),
	vec3( 0.00307258, -0.00509592, 1.08167959 ),
};
const mat3x3 sRGB_2_XYZ_MAT = {
	vec3( 0.41239089, 0.35758430, 0.18048084 ),
	vec3( 0.21263906, 0.71516860, 0.07219233 ),
	vec3( 0.01933082, 0.11919472, 0.95053232 )
};
const mat3x3 XYZ_2_sRGB_MAT = {
	vec3( 3.24096942, -1.53738296, -0.49861076 ),
	vec3( -0.96924388, 1.87596786, 0.04155510 ),
	vec3( 0.05563002, -0.20397684, 1.05697131 ),
};
const mat3x3 BT2020_2_XYZ = {
	vec3( 0.63695812, 0.14461692, 0.16888094 ),
	vec3( 0.26270023, 0.67799807, 0.05930171 ),
	vec3( 0.00000000, 0.02807269, 1.06098485 )
};
const mat3x3 XYZ_2_BT2020 = {
	vec3( 1.71665096, -0.35567081, -0.25336623 ),
	vec3( -0.66668433, 1.61648130, 0.01576854 ),
	vec3( 0.01763985, -0.04277061, 0.94210327 )
};
const mat3x3 AP0_2_XYZ_MAT = {
	vec3( 0.95255238, 0.00000000, 0.00009368 ),
	vec3( 0.34396642, 0.72816616, -0.07213254 ),
	vec3( -0.00000004, 0.00000000, 1.00882506 )
};
const mat3x3 XYZ_2_AP0_MAT = {
	vec3( 1.04981101, -0.00000000, -0.00009748 ),
	vec3( -0.49590296, 1.37331295, 0.09824003 ),
	vec3( 0.00000004, -0.00000000, 0.99125212 )
};
const mat3x3 AP1_2_XYZ_MAT = {
	vec3( 0.66245413, 0.13400421, 0.15618768 ),
	vec3( 0.27222872, 0.67408168, 0.05368952 ),
	vec3( -0.00557466, 0.00406073, 1.01033902 )
};
const mat3x3 XYZ_2_AP1_MAT = {
	vec3( 1.64102352, -0.32480335, -0.23642471 ),
	vec3( -0.66366309, 1.61533189, 0.01675635 ),
	vec3( 0.01172191, -0.00828444, 0.98839492 )
};
const mat3x3 AP0_2_AP1_MAT = {
	vec3( 1.45143950, -0.23651081, -0.21492855 ),
	vec3( -0.07655388, 1.17623007, -0.09967594 ),
	vec3( 0.00831613, -0.00603245, 0.99771625 )
};
const mat3x3 AP1_2_AP0_MAT = {
	vec3( 0.69545215, 0.14067869, 0.16386905 ),
	vec3( 0.04479461, 0.85967094, 0.09553432 ),
	vec3( -0.00552587, 0.00402521, 1.00150073 )
};
const vec3 AP1_RGB2Y = vec3( 0.27222872, 0.67408168, 0.05368952 );
float rgb_2_saturation( vec3 rgb ) {
	const float rgbMax = fmax3( rgb.x, rgb.y, rgb.z );
	const float rgbMin = fmin3( rgb.x, rgb.y, rgb.z );
	return ( max( rgbMax, 1e-10 ) - max( rgbMin, 1e-10 ) ) / max( rgbMax, 1e-2 );
}
float rgb_2_hue( vec3 rgb ) {
	float hue;
	if ( rgb.x == rgb.y && rgb.y == rgb.z ) {
		hue = 0.0;
	} else {
		hue = ( 180.0 / 3.14159265358979323846 ) * fastAtan2( sqrt( 3.0 ) * ( rgb.y - rgb.z ), 2.0 * rgb.x - rgb.y - rgb.z );
	}
	if ( hue < 0.0 ) {
		hue = hue + 360.0;
	}
	return hue;
}
float rgb_2_yc( vec3 rgb ) {
	float ycRadiusWeight = 1.75;
	float r = rgb.x;
	float g = rgb.y;
	float b = rgb.z;
	float chroma = sqrt( b * ( b - g ) + g * ( g - r ) + r * ( r - b ) );
	return ( b + g + r + ycRadiusWeight * chroma ) / 3.0;
}
float Y_2_linCV( float Y, float Ymax, float Ymin ) {
	return ( Y - Ymin ) / ( Ymax - Ymin );
}
vec3 Y_2_linCV_f3( vec3 Y, float Ymax, float Ymin ) {
	return vec3( Y_2_linCV( Y.x, Ymax, Ymin ), Y_2_linCV( Y.y, Ymax, Ymin ), Y_2_linCV( Y.z, Ymax, Ymin ) );
}
float linCV_2_Y( float linCV, float Ymax, float Ymin ) {
	return linCV * ( Ymax - Ymin ) + Ymin;
}
vec3 linCV_2_Y_f3( vec3 linCV, float Ymax, float Ymin ) {
	return vec3( linCV_2_Y( linCV.x, Ymax, Ymin ), linCV_2_Y( linCV.y, Ymax, Ymin ), linCV_2_Y( linCV.z, Ymax, Ymin ) );
}
float moncurve_f( float x, float gamma, float offs ) {
	float y;
	const float fs = ( (gamma - 1.0 ) / offs ) * pow( offs * gamma / ( ( gamma - 1.0 ) * ( 1.0 + offs ) ), gamma );
	const float xb = offs / ( gamma - 1.0 );
	if ( x >= xb ) {
		y = pow( ( x + offs ) / ( 1.0 + offs ), gamma );
	} else {
		y = x * fs;
	}
	return y;
}
float moncurve_r( float y, float gamma, float offs ) {
	float x;
	const float yb = pow( offs * gamma / ( ( gamma - 1.0 ) * ( 1.0 + offs ) ), gamma );
	const float rs = pow( ( gamma - 1.0 ) / offs, gamma - 1.0 ) * pow( ( 1.0 + offs ) / gamma, gamma );
	if ( y >= yb ) {
		x = ( 1.0 + offs ) * pow( y, 1.0 / gamma ) - offs;
	} else {
		x = y * rs;
	}
	return x;
}
mat3x3 calc_sat_adjust_matrix( float sat, vec3 rgb2Y ) {
	mat3x3 M;
	M[ 0 ][ 0 ] = ( 1.0 - sat ) * rgb2Y.x + sat;
	M[ 1 ][ 0 ] = ( 1.0 - sat ) * rgb2Y.x;
	M[ 2 ][ 0 ] = ( 1.0 - sat ) * rgb2Y.x;
	M[ 0 ][ 1 ] = ( 1.0 - sat ) * rgb2Y.y;
	M[ 1 ][ 1 ] = ( 1.0 - sat ) * rgb2Y.y + sat;
	M[ 2 ][ 1 ] = ( 1.0 - sat ) * rgb2Y.y;
	M[ 0 ][ 2 ] = ( 1.0 - sat ) * rgb2Y.z;
	M[ 1 ][ 2 ] = ( 1.0 - sat ) * rgb2Y.z;
	M[ 2 ][ 2 ] = ( 1.0 - sat ) * rgb2Y.z + sat;
	return M;
}
const float pq_C = 10000.0;
const float pq_m1 = 0.1593017578125;
const float pq_m2 = 78.84375;
const float pq_c1 = 0.8359375;
const float pq_c2 = 18.8515625;
const float pq_c3 = 18.6875;
float pq_f( float pq ) {
	float Np = pow( pq, 1.0 / pq_m2 );
	float L = max( 0.0, Np - pq_c1 );
	L = L / ( pq_c2 - pq_c3 * Np );
	L = pow( L, 1.0 / pq_m1 );
	return L * pq_C;
}
float pq_r( float linearVal ) {
	float L = linearVal / pq_C;
	float Lm = pow( L, pq_m1 );
	float N = ( pq_c1 + pq_c2 * Lm ) / ( 1.0 + pq_c3 * Lm );
	N = pow( N, pq_m2 );
	return N;
}
vec3 pq_r_f3( vec3 linearColor ) {
	return vec3( pq_r( linearColor.x ), pq_r( linearColor.y ), pq_r( linearColor.z ) );
}
vec3 pq_f_f3( vec3 pq ) {
	return vec3( pq_f( pq.x ), pq_f( pq.y ), pq_f( pq.z ) );
}
const mat3x3 M = {
	vec3( 0.5, -1.0, 0.5 ),
	vec3( -1.0, 1.0, 0.5 ),
	vec3( 0.5, 0.0, 0.0 )
};
struct SplineMapPoint {
	float x;
	float y;
};
struct SegmentedSplineParams_c5 {
	float coefsLow[ 6 ];
	float coefsHigh[ 6 ];
	SplineMapPoint minPoint;
	SplineMapPoint midPoint;
	SplineMapPoint maxPoint;
	float slopeLow;
	float slopeHigh;
};
struct SegmentedSplineParams_c9 {
	float coefsLow[ 10 ];
	float coefsHigh[ 10 ];
	SplineMapPoint minPoint;
	SplineMapPoint midPoint;
	SplineMapPoint maxPoint;
	float slopeLow;
	float slopeHigh;
};
const SegmentedSplineParams_c5 RRT_PARAMS = {
	{ -4.0000000000, -4.0000000000, -3.1573765773, -0.4852499958, 1.8477324706, 1.8477324706 },
	{ -0.7185482425, 2.0810307172, 3.6681241237, 4.0000000000, 4.0000000000, 4.0000000000 },
	{ 0.18 * exp2( -15.0 ), 0.0001 },
	{ 0.18 , 4.8 },
	{ 0.18 * exp2( 18.0 ), 10000.0 },
	0.0,
	0.0
};
float segmented_spline_c5_fwd( float x ) {
	SegmentedSplineParams_c5 C = RRT_PARAMS;
	const int N_KNOTS_LOW = 4;
	const int N_KNOTS_HIGH = 4;
	float logx = log10( max( x, 6.10352e-5 ) );
	float logy;
	if ( logx <= log10( C.minPoint.x ) ) {
		logy = log10( C.minPoint.y );
	} else if ( ( logx > log10( C.minPoint.x ) ) && ( logx < log10( C.midPoint.x ) ) ) {
		float knot_coord = ( N_KNOTS_LOW - 1.0 ) * ( logx - log10( C.minPoint.x ) ) / ( log10( C.midPoint.x ) - log10( C.minPoint.x ) );
		int j = int( knot_coord );
		float t = knot_coord - j;
		vec3 cf = vec3( C.coefsLow[ j ], C.coefsLow[ j + 1 ], C.coefsLow[ j + 2 ] );
		vec3 monomials = vec3( t * t, t, 1.0 );
		logy = dot( monomials, MatrixMul( M, cf) );
	} else if ( ( logx >= log10( C.midPoint.x ) ) && ( logx < log10( C.maxPoint.x ) ) ) {
		float knot_coord = ( N_KNOTS_HIGH - 1.0 ) * ( logx - log10( C.midPoint.x ) ) / ( log10( C.maxPoint.x ) - log10( C.midPoint.x ) );
		int j = int( knot_coord );
		float t = knot_coord - j;
		vec3 cf = vec3( C.coefsHigh[ j ], C.coefsHigh[ j + 1 ], C.coefsHigh[ j + 2 ] );
		vec3 monomials = vec3( t * t, t, 1.0 );
		logy = dot( monomials, MatrixMul( M, cf ) );
	} else {
		logy = log10( C.maxPoint.y );
	}
	return pow10(logy);
}
SegmentedSplineParams_c9 ODT_48nits() {
	SegmentedSplineParams_c9 ODT = {
		{ -1.6989700043, -1.6989700043, -1.4779000000, -1.2291000000, -0.8648000000, -0.4480000000, 0.0051800000, 0.4511080334, 0.9113744414, 0.9113744414 },
		{ 0.5154386965, 0.8470437783, 1.1358000000, 1.3802000000, 1.5197000000, 1.5985000000, 1.6467000000, 1.6746091357, 1.6878733390, 1.6878733390 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( -6.5 ) ) , 0.02 },
		{ segmented_spline_c5_fwd( 0.18 ) , 4.8 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( 6.5 ) ) , 48.0 },
		0.0,
		0.04
	};
	return ODT;
}
SegmentedSplineParams_c9 ODT_1000nits( float minStops, float midPoint, float maxStops ) {
	SegmentedSplineParams_c9 ODT = {
		{ -2.3010299957, -2.3010299957, -1.9312000000, -1.5205000000, -1.0578000000, -0.4668000000, 0.1193800000, 0.7088134201, 1.2911865799, 1.2911865799 },
		{ 0.8089132070, 1.1910867930, 1.5683000000, 1.9483000000, 2.3083000000, 2.6384000000, 2.8595000000, 2.9872608805, 3.0127391195, 3.0127391195 },
		{ segmented_spline_c5_fwd( midPoint * exp2( minStops ) ) , 0.0001 },
		{ segmented_spline_c5_fwd( midPoint ) , 10.0 },
		{ segmented_spline_c5_fwd( midPoint * exp2( maxStops ) ) , 1000.0 },
		3.0,
		0.06
	};
	return ODT;
}
SegmentedSplineParams_c9 ODT_2000nits() {
	SegmentedSplineParams_c9 ODT = {
		{ -2.3010299957, -2.3010299957, -1.9312000000, -1.5205000000, -1.0578000000, -0.4668000000, 0.1193800000, 0.7088134201, 1.2911865799, 1.2911865799 },
		{ 0.8019952042, 1.1980047958, 1.5943000000, 1.9973000000, 2.3783000000, 2.7684000000, 3.0515000000, 3.2746293562, 3.3274306351, 3.3274306351 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( -12.0 ) ) , 0.0001 },
		{ segmented_spline_c5_fwd( 0.18 ) , 10.0 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( 11.0 ) ) , 2000.0 },
		3.0,
		0.12
	};
	return ODT;
}
SegmentedSplineParams_c9 ODT_4000nits() {
	SegmentedSplineParams_c9 ODT = {
		{ -2.3010299957, -2.3010299957, -1.9312000000, -1.5205000000, -1.0578000000, -0.4668000000, 0.1193800000, 0.7088134201, 1.2911865799, 1.2911865799 },
		{ 0.7973186613, 1.2026813387, 1.6093000000, 2.0108000000, 2.4148000000, 2.8179000000, 3.1725000000, 3.5344995451, 3.6696204376, 3.6696204376 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( -12.0 ) ) , 0.0001 },
		{ segmented_spline_c5_fwd( 0.18 ) , 10.0 },
		{ segmented_spline_c5_fwd( 0.18 * exp2( 12.0 ) ) , 4000.0 },
		3.0,
		0.3
	};
	return ODT;
}
float segmented_spline_c9_fwd( float x, SegmentedSplineParams_c9 C ) {
	const int N_KNOTS_LOW = 8;
	const int N_KNOTS_HIGH = 8;
	float logx = log10( max( x, 6.10352e-5 ) );
	float logy;
	if ( logx <= log10( C.minPoint.x ) ) {
		logy = logx * C.slopeLow + ( log10( C.minPoint.y ) - C.slopeLow * log10( C.minPoint.x ) );
	} else if ( ( logx > log10( C.minPoint.x ) ) && ( logx < log10( C.midPoint.x ) ) ) {
		float knot_coord = ( N_KNOTS_LOW - 1.0 ) * ( logx - log10( C.minPoint.x ) ) / ( log10( C.midPoint.x ) - log10( C.minPoint.x ) );
		int j = int( knot_coord );
		float t = knot_coord - j;
		vec3 cf = vec3( C.coefsLow[ j ], C.coefsLow[ j + 1 ], C.coefsLow[ j + 2 ] );
		vec3 monomials = vec3( t * t, t, 1.0 );
		logy = dot( monomials, MatrixMul( M, cf ) );
	} else if ( ( logx >= log10( C.midPoint.x ) ) && ( logx < log10( C.maxPoint.x ) ) ) {
		float knot_coord = ( N_KNOTS_HIGH - 1.0 ) * ( logx - log10( C.midPoint.x ) ) / ( log10( C.maxPoint.x ) - log10( C.midPoint.x ) );
		int j = int( knot_coord );
		float t = knot_coord - j;
		vec3 cf = vec3( C.coefsHigh[ j ], C.coefsHigh[ j + 1 ], C.coefsHigh[ j + 2 ] );
		vec3 monomials = vec3( t * t, t, 1.0 );
		logy = dot( monomials, MatrixMul( M, cf ) );
	} else {
		logy = logx * C.slopeHigh + ( log10( C.maxPoint.y ) - C.slopeHigh * log10( C.maxPoint.x ) );
	}
	return pow10( logy );
}
float glow_fwd( float ycIn, float glowGainIn, float glowMid ) {
	float glowGainOut;
	if ( ycIn <= 2.0 / 3.0 * glowMid ) {
		glowGainOut = glowGainIn;
	} else if ( ycIn >= 2.0 * glowMid ) {
		glowGainOut = 0.0;
	} else {
		glowGainOut = glowGainIn * ( glowMid / ycIn - 1.0 / 2.0 );
	}
	return glowGainOut;
}
float cubic_basis_shaper( float x, float w ) {
	const float M[ 4 ][ 4 ] = {
		{ -1.0 / 6.0, 3.0 / 6.0, -3.0 / 6.0, 1.0 / 6.0 },
		{ 3.0 / 6.0, -6.0 / 6.0, 3.0 / 6.0, 0.0 / 6.0 },
		{ -3.0 / 6.0, 0.0 / 6.0, 3.0 / 6.0, 0.0 / 6.0 },
		{ 1.0 / 6.0, 4.0 / 6.0, 1.0 / 6.0, 0.0 / 6.0 }
	};
	float knots[ 5 ] = {
		-w / 2.0,
		-w / 4.0,
		0.0,
		w / 4.0,
		w / 2.0
	};
	float y = 0.0;
	if ( ( x > knots[ 0 ] ) && ( x < knots[ 4 ] ) ) {
		float knot_coord = ( x - knots[ 0 ] ) * 4.0 / w;
		int j = int( knot_coord );
		float t = knot_coord - j;
		float monomials[4] = { t * t * t, t * t, t, 1.0 };
		if ( j == 3 ) {
			y = monomials[ 0 ] * M[ 0 ][ 0 ] + monomials[ 1 ] * M[ 1 ][ 0 ] +
			monomials[ 2 ] * M[ 2 ][ 0 ] + monomials[ 3 ] * M[ 3 ][ 0 ];
		} else if ( j == 2 ) {
			y = monomials[ 0 ] * M[ 0 ][ 1 ] + monomials[ 1 ] * M[ 1 ][ 1 ] +
			monomials[ 2 ] * M[ 2 ][ 1 ] + monomials[ 3 ] * M[ 3 ][ 1 ];
		} else if ( j == 1) {
			y = monomials[ 0 ] * M[ 0 ][ 2 ] + monomials[ 1 ] * M[ 1 ][ 2 ] +
			monomials[ 2 ] * M[ 2 ][ 2 ] + monomials[ 3 ] * M[ 3 ][ 2 ];
		} else if ( j == 0 ) {
			y = monomials[ 0 ] * M[ 0 ][ 3 ] + monomials[ 1 ] * M[ 1 ][ 3 ] +
			monomials[ 2 ] * M[ 2 ][ 3 ] + monomials[ 3 ] * M[ 3 ][ 3 ];
		} else {
			y = 0.0;
		}
	}
	return y * 3.0 / 2.0;
}
float sigmoid_shaper( float x ) {
	float t = max( 1.0 - abs( x / 2.0 ), 0.0 );
	float y = 1.0 + sign( x ) * ( 1.0 - t * t );
	return y / 2.0;
}
float center_hue( float hue, float centerH ) {
	float hueCentered = hue - centerH;
	if ( hueCentered < -180.0 ) {
		hueCentered = hueCentered + 360.0;
	} else if ( hueCentered > 180.0 ) {
		hueCentered = hueCentered - 360.0;
	}
	return hueCentered;
}
vec3 ACES_RRT( vec3 rgbIn ) {
	const float RRT_GLOW_GAIN = 0.05;
	const float RRT_GLOW_MID = 0.08;
	float saturation = rgb_2_saturation( rgbIn );
	float ycIn = rgb_2_yc( rgbIn );
	float s = sigmoid_shaper( ( saturation - 0.4 ) / 0.2 );
	float addedGlow = 1.0 + glow_fwd( ycIn, RRT_GLOW_GAIN * s, RRT_GLOW_MID );
	vec3 aces = addedGlow * rgbIn;
	const float RRT_RED_SCALE = 0.82;
	const float RRT_RED_PIVOT = 0.03;
	const float RRT_RED_HUE = 0.0;
	const float RRT_RED_WIDTH = 135.0;
	float hue = rgb_2_hue( aces );
	float centeredHue = center_hue( hue, RRT_RED_HUE );
	float hueWeight = cubic_basis_shaper( centeredHue, RRT_RED_WIDTH );
	aces.x = aces.x + hueWeight * saturation * ( RRT_RED_PIVOT - aces.x ) * ( 1.0 - RRT_RED_SCALE );
	aces = max( aces, 0.0 );
	vec3 rgbPre = MatrixMul( aces, AP0_2_AP1_MAT );
	rgbPre = clamp( rgbPre, 0.0, 65504.0 );
	const float RRT_SAT_FACTOR = 0.96;
	const mat3x3 RRT_SAT_MAT = calc_sat_adjust_matrix( RRT_SAT_FACTOR, AP1_RGB2Y );
	rgbPre = MatrixMul( rgbPre, RRT_SAT_MAT );
	vec3 rgbPost;
	rgbPost.x = segmented_spline_c5_fwd( rgbPre.x );
	rgbPost.y = segmented_spline_c5_fwd( rgbPre.y );
	rgbPost.z = segmented_spline_c5_fwd( rgbPre.z );
	vec3 rgbOces = MatrixMul( rgbPost, AP1_2_AP0_MAT );
	return rgbOces;
}
vec3 linearToLUTSpace( vec3 linearColor, float lutResolution ) {
	vec3 lutSpace = sqrt( sqrt( linearColor.xyz / 100.0 ) );
	lutSpace *= ( lutResolution - 1.0 ) / lutResolution;
	lutSpace += 0.5 / lutResolution;
	return saturate( lutSpace );
}
vec3 lutSpaceToLinear( vec3 lutSpace ) {
	return sqr( sqr( lutSpace.xyz ) ) * 100.0;
}
vec3 linearToLUTSpaceDisplayMapping( vec3 linearColor, float lutResolution ) {
	const float ln10k = log( 1000.0 );
	const float ln10k_bias = log( 10099.999 );
	vec3 lutSpace = ( log( linearColor.xyz + 0.001 ) + ln10k ) / ln10k_bias;
	lutSpace *= ( lutResolution - 1.0 ) / lutResolution;
	lutSpace += 0.5 / lutResolution;
	return saturate( lutSpace );
}
vec3 lutSpaceToLinearDisplayMapping( vec3 lutSpace ) {
	const float ln10k = log( 1000.0 );
	const float ln10k_bias = log( 10099.999 );
	vec3 lutSpaceToLinear = lutSpace.xyz * ln10k_bias - ln10k;
	return max( vec3( 0 ), exp( lutSpaceToLinear.xyz ) - 0.001 );
}
vec3 linearToOutputTransform( vec3 linearColor, float minNitsODT, float maxNitsODT ) {
	vec3 aces = MatrixMul( MatrixMul( MatrixMul( linearColor.rgb, sRGB_2_XYZ_MAT ), D65_2_D60_CAT ), XYZ_2_AP0_MAT );
	vec3 oces = ACES_RRT( aces );
	vec3 rgbPre = MatrixMul( oces, AP0_2_AP1_MAT );
	SegmentedSplineParams_c9 ODTUsing1000nits = ODT_1000nits( _viewUniforms.rp_name_hdrdisplayminstops, _viewUniforms.rp_name_hdrdisplaymidpoint, _viewUniforms.rp_name_hdrdisplaymaxstops );
	vec3 rgbPost;
	rgbPost.x = segmented_spline_c9_fwd( rgbPre.x, ODTUsing1000nits );
	rgbPost.y = segmented_spline_c9_fwd( rgbPre.y, ODTUsing1000nits );
	rgbPost.z = segmented_spline_c9_fwd( rgbPre.z, ODTUsing1000nits );
	vec3 linearCV = Y_2_linCV_f3( rgbPost.xyz, maxNitsODT, minNitsODT );
	vec3 XYZ = MatrixMul( linearCV, AP1_2_XYZ_MAT );
	linearCV = MatrixMul( XYZ, D60_2_D65_CAT );
	linearCV = MatrixMul( linearCV, XYZ_2_BT2020 );
	linearCV.xyz = max( vec3( 0.0 ), linearCV.xyz );
	linearCV.xyz = max( vec3( 0.0 ), linCV_2_Y_f3( linearCV.xyz, maxNitsODT, minNitsODT ) );
	return linearCV;
}
vec2 Warp( vec2 pos, vec2 warp ) {
	pos = pos * 2.0 - 1.0;
	pos *= vec2( 1.0 + ( pos.y * pos.y ) * warp.x, 1.0 + ( pos.x * pos.x ) * warp.y );
	return pos * 0.5 + 0.5;
}
vec3 VGAShadowmask( vec2 pos ) {
	const float maskDark = 0.5;
	const float maskLight = 1.5;
	pos.xy = floor( pos.xy * vec2( 1.0, 0.5 ) );
	pos.x += pos.y * 3.0;
	vec3 mask = vec3( maskDark, maskDark, maskDark );
	pos.x = fract( pos.x / 6.0 );
	if( pos.x < 0.333 ) {
		mask.r = maskLight;
	} else if ( pos.x < 0.666 ) {
		mask.g = maskLight;
	} else {
		mask.b = maskLight;
	}
	return mask;
}
vec3 ApertureGrille( vec2 pos ) {
	const float maskDark = 0.5;
	const float maskLight = 1.5;
	pos.x = fract( pos.x / 3.0 );
	vec3 mask = vec3( maskDark, maskDark, maskDark );
	if( pos.x < 0.333 ) {
		mask.r = maskLight;
	} else if ( pos.x < 0.666 ) {
		mask.g = maskLight;
	} else {
		mask.b = maskLight;
	}
	return mask;
}
vec3 RGBtoHSV( vec3 c ) {
	const vec4 K = vec4( 0.0, -1.0 / 3.0, 2.0 / 3.0, -1.0 );
	const vec4 p = mix( vec4( c.bg, K.wz ), vec4( c.gb, K.xy ), step( c.b, c.g ) );
	const vec4 q = mix( vec4( p.xyw, c.r ), vec4( c.r, p.yzx ), step( p.x, c.r ) );
	const float d = q.x - min( q.w, q.y );
	const float e = 1.0e-4;
	return vec3( abs( q.z + ( q.w - q.y ) / ( 6.0 * d + e ) ), d / ( q.x + e ), q.x );
}
float whiteNoise( vec2 v ) {
	return ( _slang_tex2Dlod(texture_mononoise, samp_linearrepeatsampler, vec4( v, 0.0, 0.0 ) ).x - 0.5 ) * 2.0;
}
float blueNoise( vec2 v ) {
	return ( _slang_tex2Dlod(texture_bluenoise, samp_linearrepeatsampler, vec4( v, 0.0, 0.0 ) ).x - 0.5 ) * 2.0;
}const float bias = 1.0;
const float scale = 0.99;
vec3 rainToneMap( vec3 linearHDR ) {
	return saturate( linearHDR / ( bias + scale * fmax3( linearHDR.x, linearHDR.y, linearHDR.z ) ) );
}
vec3 rainToneMapInverse( vec3 toneMapped ) {
	return toneMapped * ( bias / ( 1.0 - scale * fmax3( toneMapped.x, toneMapped.y, toneMapped.z ) ) );
}
float SawToothWave( float b, float t ) {
	return smoothstep( 0.0, b, t ) * smoothstep( 1.0, b, t );
}
vec3 N13( float p ) {
	vec3 p3 = fract( p * vec3( .1031, .11369, .13787 ) );
	p3 += dot( p3, p3.yzx + 19.19 );
	return fract( vec3( ( p3.x + p3.y ) * p3.z, ( p3.x + p3.z ) * p3.y, ( p3.y + p3.z ) * p3.x ) );
}
vec3 rainDrops( vec2 uv, float t, float dropRadiusFalloff, float dropDeformationScale, float dropWobbleScale ) {
	vec2 cellAspect = vec2( 1.0, 1.0 );
	vec2 cellUV = uv * cellAspect;
	vec2 cellId = floor( cellUV );
	vec3 noise1 = N13( cellId.x * 107.45 + cellId.y * 3543.654 );
	cellId = floor( cellUV );
	cellUV = fract( cellUV ) - 0.5;
	const float fade = SawToothWave( 0.002, fract( t * noise1.z ) );
	vec2 cellUVDist = cellUV;
	const float wobbleNoise = mix( 1.0, saturate( fract( sin( t * 10 + 494.3 ) * 23.3 ) ), saturate( dropWobbleScale * fade * fade * 0.5 ) );
	cellUVDist.x += sin( cellUVDist.x * 5.384 + cellId.x ) * dropDeformationScale * wobbleNoise;
	cellUVDist.y += sin( cellUVDist.y * 13.25 + cellId.y ) * dropDeformationScale * wobbleNoise;
	const vec2 pos = ( noise1.xy - 0.5 ) * 0.5;
	const vec2 offs = ( cellUVDist - pos ) / cellAspect;
	const float d = length( offs );
	const float dropSize = 0.2;
	const float alpha = smoothstep( dropSize, dropSize * dropRadiusFalloff, d ) * saturate( 1.0 - fract( noise1.z * 10.0 ) ) * fade;
	return vec3( offs.x, offs.y, alpha );
}
void main() {
	{
		ivec2 pixelLocation = ivec2( gl_GlobalInvocationID.xy );
		vec2 texcoord = ( pixelLocation.xy + 0.5 ) * _instanceUniforms.rp_name_instancefragmentpositiontoviewtexture.zw;
		vec3 outputColor;
		{
			float aspectRatio = _viewUniforms.rp_name_viewaspectratio;
			float invAspectRatio = 1.0 / aspectRatio;
			vec2 centerToTexcoord = texcoord - vec2( 0.5, 0.5 );
			float texcoordDistFromCenter = length( centerToTexcoord );
			if ( _viewUniforms.rp_name_rendermode == 3 ) {
				texcoord = floor( texcoord * vec2( 320, 240 ) ) / vec2( 320, 240 );
			} else if ( _viewUniforms.rp_name_rendermode == 5 ) {
				texcoord = Warp( texcoord, vec2( 1.0/64.0, 1.0/24.0 ) * 0.5 );
				texcoord.x += blueNoise( vec2( _viewUniforms.rp_name_time, texcoord.y * 40.0 ) ) * _instanceUniforms.rp_name_rendermodevhstapeparams2.z * 0.001;
			} else if ( _viewUniforms.rp_name_rendermode == 6 ) {
				vec2 targetRes = 1.0 / ( _instanceUniforms.rp_name_instancefragmentpositiontoviewtexture.zw * 4.0 );
				texcoord = floor( texcoord * targetRes ) / targetRes;
			} else if ( _viewUniforms.rp_name_rendermode == 7 ) {
				vec2 targetRes = 1.0 / ( _instanceUniforms.rp_name_instancefragmentpositiontoviewtexture.zw * 4.0 );
				texcoord = floor( texcoord * targetRes ) / targetRes;
			}
			vec3 linearHDR;
			vec2 distortedTc;
			{
				vec2 sceneDistortion = 0.02 * ( _slang_tex2Dlod(texture_postdistortionmap, samp_linearclampsampler, vec4( texcoord.xy, 0.0, 0.0 ) ).xy - vec2( 127.0 / 255.0 ) );
				sceneDistortion.x *= invAspectRatio;
				float distortionMask = _slang_tex2Dlod(texture_postdistortionmap, samp_linearclampsampler, vec4( texcoord.xy + sceneDistortion, 0.0, 0.0 ) ).z;
				distortedTc = texcoord + ( sceneDistortion * distortionMask );
				{
					float underWaterBlendRatio = _instanceUniforms.rp_name_underwaterblendratio;
					if ( underWaterBlendRatio > 0.0 ) {
						float aboveWater = float( underWaterBlendRatio < 1.0 );
						vec2 uv = texcoord;
						uv.x *= aspectRatio;
						uv.x *= ( 1.0 + 0.4 * aboveWater);
						uv.y -= aboveWater * _viewUniforms.rp_name_time * 2.0;
						uv *= 6.0;
						uv += _viewUniforms.rp_name_time * 1.5;
						vec2 tcOffset = 0.004 * vec2( sin( uv.x - uv.y ) * sin( uv.y ), cos( uv.x + uv.y ) * cos( uv.y ) );
						tcOffset.x *= invAspectRatio;
						tcOffset *= ( 1.0 + aboveWater * 3000.0 * tcOffset.x );
						distortedTc += underWaterBlendRatio * tcOffset;
					}
				};
				float doubleVision = _viewUniforms.rp_name_doublevision;
				bool radialOrGaussianBlur = _viewUniforms.rp_name_numradialblurs != 0.0 || _viewUniforms.rp_name_scaleablegaussianblurparms.z != 0.0;
				if ( radialOrGaussianBlur || doubleVision != 0.0 ) {
					if ( doubleVision != 0.0 ) {
						float eyeCrossX = 1.0 - 0.1 * doubleVision;
						float eyeCrossOffset = 0.1 * doubleVision;
						float tcXBase = distortedTc.x * eyeCrossX + 0.75 * eyeCrossOffset;
						float tcXStep = 0.25 * eyeCrossOffset;
						float blurredWeight = 0.0;
						if ( radialOrGaussianBlur ) {
							blurredWeight = _slang_tex2Dlod(texture_radialgaussianblurkernelmap, samp_linearclampsampler, vec4( tcXBase, distortedTc.y, 0.0, 0.0 ) ).w;
						}
						linearHDR = vec3( 0.0 );
						if ( blurredWeight != 0.0 ) {
							vec3 viewColorL = _slang_tex2Dlod(texture_radialgaussianblurmap, samp_linearclampsampler, vec4( tcXBase + tcXStep, distortedTc.y, 0.0, 0.0 ) ).xyz;
							vec3 viewColorR = _slang_tex2Dlod(texture_radialgaussianblurmap, samp_linearclampsampler, vec4( tcXBase - tcXStep, distortedTc.y, 0.0, 0.0 ) ).xyz;
							linearHDR += ( blurredWeight * 0.5 ) * ( viewColorL + viewColorR );
						}
						if ( blurredWeight != 1.0 ) {
							vec3 viewColorL = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( tcXBase + tcXStep, distortedTc.y, 0.0, 0.0 ) ).xyz;
							vec3 viewColorR = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( tcXBase - tcXStep, distortedTc.y, 0.0, 0.0 ) ).xyz;
							linearHDR += ( ( 1.0 - blurredWeight ) * 0.5 ) * ( viewColorL + viewColorR );
						}
					} else {
						float blurredWeight = 0.0;
						if ( radialOrGaussianBlur ) {
							blurredWeight = _slang_tex2Dlod(texture_radialgaussianblurkernelmap, samp_linearclampsampler, vec4( distortedTc, 0.0, 0.0 ) ).w;
						}
						linearHDR = vec3( 0.0 );
						if ( blurredWeight != 0.0 ) {
							linearHDR += blurredWeight * _slang_tex2Dlod(texture_radialgaussianblurmap, samp_linearclampsampler, vec4( distortedTc, 0.0, 0.0 ) ).xyz;
						}
						if ( blurredWeight != 1.0 ) {
							linearHDR += ( 1.0 - blurredWeight ) * _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( distortedTc, 0.0, 0.0 ) ).xyz;
						}
					}
				} else {
					linearHDR = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( distortedTc, 0, 0 ) ).xyz;
				}
				if ( _instanceUniforms.rp_name_chromaticaberrationscaleinstance != 0.0 && _viewUniforms.rp_name_rendermode != 3 ) {
					float chromaticAberration = _instanceUniforms.rp_name_chromaticaberrationscaleinstance * pow( texcoordDistFromCenter, _instanceUniforms.rp_name_chromaticaverrationpowerinstance - 1.0 );
					if ( chromaticAberration != 0.0 ) {
						vec2 chromaticAberrationStep = chromaticAberration * centerToTexcoord;
						linearHDR.x = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( distortedTc - chromaticAberrationStep, 0, 0 ) ).x;
						linearHDR.y = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( distortedTc, 0, 0 ) ).y;
						linearHDR.z = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( distortedTc + chromaticAberrationStep, 0, 0 ) ).z;
					}
				}
			}
			uint toneMapFlags = asuint( _instanceUniforms.rp_name_tonemapflags );
			if (RENODX_DIFFUSE_WHITE_NITS > 0.f) {
				toneMapFlags &= ~1u;
			}
			if ( ( toneMapFlags & 0x10 ) != 0 ) {
				vec4 rainColorAlphaPremult = _slang_tex2Dlod(texture_viewcolorrainmap, samp_linearclampsampler, vec4( distortedTc, 0.0, 0.0 ) );
				rainColorAlphaPremult.xyz = rainToneMapInverse( rainColorAlphaPremult.xyz );
				linearHDR = ( 1.0 - rainColorAlphaPremult.w ) * linearHDR + rainColorAlphaPremult.xyz;
			}
			if ( _instanceUniforms.rp_name_visorraindropparams0.x > 0.0 )
			{
				vec4 visorRainDrops = _slang_tex2Dlod(texture_visorraindropmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) );
				linearHDR = mix( linearHDR, visorRainDrops.xyz, saturate( visorRainDrops.w ) );
			}
			if ( _viewUniforms.rp_name_rendermode == 5 ) {
				{
					vec4 channelBlur = _slang_tex2Dlod(texture_channelblurmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) ).rgba;
					linearHDR.rb = mix( linearHDR.rb, channelBlur.xy, _instanceUniforms.rp_name_rendermodevhstapeparams0.w );
				}
				{
					float rgbDistortOpacity = _instanceUniforms.rp_name_rendermodevhstapeparams1.z * 10;
					float rgbDistortStrength = _instanceUniforms.rp_name_rendermodevhstapeparams1.y;
					{
						float barMaskStrength = 10.0;
						float barMaskPower = 4.0;
						float barMaskTiling = 0.1;
						float barMaskSpeed = 0.003;
						float barMaskVertical = fract( texcoord.y * barMaskTiling + _viewUniforms.rp_name_framenumber.x * barMaskSpeed );
						vec2 barMaskVec = vec2( vec2( 0.5, 0.5 ) - vec2( 0.5, barMaskVertical ) );
						rgbDistortOpacity *= saturate( pow( dot( barMaskVec, barMaskVec ), barMaskPower ) ) * barMaskStrength;
						rgbDistortStrength *= mix( 0.6, 1.0, blueNoise( vec2( _viewUniforms.rp_name_time * 0.02, _viewUniforms.rp_name_time * 0.0312 ) ) );
						rgbDistortStrength *= saturate( texcoord.y - 0.66 );
					}
					{
						float vhsGlitchOffs = 0.0;
						vhsGlitchOffs += blueNoise( vec2( _viewUniforms.rp_name_time * 0.225, texcoord.y * _instanceUniforms.rp_name_rendermodevhstapeparams3.x * 100.0 ) ) * rgbDistortStrength;
						vhsGlitchOffs += blueNoise(vec2( _viewUniforms.rp_name_framenumber.x * 0.76, texcoord.y * 25.0 ) ) * rgbDistortStrength ;
						float chromaShift = min( ( vhsGlitchOffs * 0.5 ) + 0.002, 0.01 ) * _instanceUniforms.rp_name_rendermodevhstapeparams1.w;
						vec2 uvR = vec2( texcoord.x - vhsGlitchOffs - chromaShift, texcoord.y );
						vec2 uvG = vec2( texcoord.x - vhsGlitchOffs, texcoord.y );
						vec2 uvB = vec2( texcoord.x - vhsGlitchOffs + chromaShift, texcoord.y );
						vec3 rgbDistort = vec3( 0.0, 0.0, 0.0 );
						rgbDistort.r = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( uvR, 0, 0 ) ).r;
						rgbDistort.g = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( uvG, 0, 0 ) ).g;
						rgbDistort.b = _slang_tex2Dlod(texture_viewcolormap, samp_linearclampsampler, vec4( uvB, 0, 0 ) ).b;
						linearHDR.xyz = mix( linearHDR.xyz, rgbDistort, saturate( rgbDistortOpacity ) );
					}
				}
			}
			vec4 toneMapParms = _instanceUniforms.rp_name_tonemapparms;
			float autoExposure = _slang_tex2Dlod(texture_tonemapcurrexposuremap, samp_linearclampsampler, vec4( vec2( 0.5 ), 0.0, 0.0 ) ).x;
			float exposureOverride = toneMapParms.w;
			autoExposure = exposureOverride != 0.0 ? exposureOverride : autoExposure;
			if ( _viewUniforms.rp_name_showlightmeter > 0 ) {
				ivec2 fragmentIndex = ivec2( pixelLocation.xy );
				ivec2 centerFragment = ivec2( _viewUniforms.rp_name_renderviewsize.xy / 2.0 );
				if ( fragmentIndex.x == centerFragment.x && fragmentIndex.y == centerFragment.y ) { lightmeterbuffer[ 0 ] = vec4( linearHDR.xyz, autoExposure );
				}
				float lightMeterLocation = 1 - saturate( length( vec2( centerFragment - fragmentIndex ) ) / 4.0 );
				linearHDR += vec3( lightMeterLocation * 10.0 ) * abs( sin( _viewUniforms.rp_name_time.x * 4.0 ) );
			}
			vec3 bloom = _slang_tex2Dlod(texture_bloommap, samp_linearclampsampler, vec4( distortedTc, 0.0, 0.0 ) ).xyz;
			vec3 cineLensflares = _slang_tex2Dlod(texture_cinelensflaresmap, samp_linearclampsampler, vec4( distortedTc.xy, 0, 0 ) ).xyz;
			vec3 lensDirt = _slang_tex2Dlod(texture_bloomdustmap, samp_linearrepeatsampler, vec4( 1.4 * texcoord.xy * vec2( 1.0, invAspectRatio ), 0.0, 0 ) ).rgb;
			if ( _instanceUniforms.rp_name_fullscreenlumdeltathreshold > 0.0 ) {
				float lumScale = fullscreenlumscalebuffer[ 1 ];
				linearHDR *= lumScale;
				bloom *= lumScale;
			}
			linearHDR.xyz += bloom * lensDirt * toneMapParms.z;
			linearHDR.xyz += cineLensflares.xyz * ( lensDirt * 0.5 + 0.5 ) * 0.1;
			linearHDR.xyz = autoExposure * ( linearHDR.xyz * toneMapParms.x + bloom.xyz * toneMapParms.y );
			if ( _instanceUniforms.rp_name_outputcolorgradingscreenshot > 0 ) {
				imageStore( ib_colorgradingscreenshotrw, pixelLocation.xy, vec4( linearHDR.xyz, 1.0 ) );
			}
			if ( _viewUniforms.rp_name_usehdrcalibrationimage > 0 ) {
				linearHDR = _slang_tex2Dlod(texture_hdrcalibrationimagemap, samp_linearclampsampler, vec4( distortedTc.xy, 0, 0 ) ).xyz;
			}
			if ( _instanceUniforms.rp_name_usecolorgrading > 0 ) {
				float dither = fract( _slang_texelFetch(texture_bluenoise, ivec2( pixelLocation.xy ) & 511, 0 ).x + float( uint( _viewUniforms.rp_name_framenumber.x ) %8 ) * 1.61803398875 );
				dither = ( dither - 0.5 ) / 255.0;
				vec3 lutSpaceCoords = linearToLUTSpace( linearHDR.xyz, _viewUniforms.rp_name_tonemaplookuptableresolution );
				lutSpaceCoords.xyz = max( vec3( 0.0 ), lutSpaceCoords.xyz + dither.xxx );
				linearHDR = ( _slang_tex3Dlod(texture_colorgradingmaplut, samp_linearclampsampler, vec4( lutSpaceCoords.xyz, 0.0 ) ).xyz );
			}
			float vignetting = saturate( pow( texcoordDistFromCenter, _instanceUniforms.rp_name_vignettepowerinstance ) * _instanceUniforms.rp_name_vignettescaleinstance );
			linearHDR.xyz = mix( linearHDR.xyz, _viewUniforms.rp_name_vignettecolor.xyz, vignetting );
			{
				uint augmentHighlightFlags = asuint( _instanceUniforms.rp_name_augmenthighlightflags );
				if ( ( augmentHighlightFlags & 0x7 ) != 0 ) {
					ivec2 packedStencilPixelLocation = ivec2( pixelLocation.x >> 1, pixelLocation.y );
					uint packedStencil = uint( imageLoad( ib_viewstencilcopyimage, packedStencilPixelLocation ).r * 255.0 );
					uint stencilCopy = ( packedStencil >> ( ( pixelLocation.x & 1 ) * 4 ) ) & 0xF;
					uint augmentOutlineId = stencilCopy & 0x7;
					vec4 desaturateColor = _instanceUniforms.rp_name_desaturate;
					bool allowIgnoreDesaturate = bool( ( augmentHighlightFlags >> 3 ) & 1 );
					desaturateColor.w *= float( !allowIgnoreDesaturate || augmentOutlineId == 0x0 || augmentOutlineId == 0x6 );
					float luma = GetLuma( linearHDR.xyz );
					linearHDR.xyz = mix( linearHDR.xyz, luma * desaturateColor.xyz, desaturateColor.w );
					bool augmentEnable = bool( ( augmentHighlightFlags >> 1 ) & 1 );
					bool augmentAuraEnable = bool( ( augmentHighlightFlags >> 2 ) & 1 );
					{
						if ( augmentAuraEnable && augmentOutlineId == 0 ) {
							vec4 augmentAuraColor = _slang_tex2Dlod(texture_augmenthighlightaurasilhouettesmap, samp_linearclampsampler, vec4( texcoord.xy, 0, 0 ) );
							linearHDR.xyz = ( 1.0 - augmentAuraColor.w ) * linearHDR.xyz + augmentAuraColor.xyz;
						}
						if ( augmentOutlineId >= 1 && augmentOutlineId <= 4 ) {
							linearHDR.xyz = augmenthighlightcolorsbuffer[ augmentOutlineId - 1 ].xyz;
						}
						bool fill = ( ( stencilCopy & 0x8 ) != 0 );
						linearHDR.xyz = mix( linearHDR.xyz, _instanceUniforms.rp_name_augmenthighlightfillcolor.xyz, float( fill ) * _instanceUniforms.rp_name_augmenthighlightfillcolor.w );
					}
				}
				if ( _viewUniforms.rp_name_pingparms.w > 0.0 ) {
					float ndcZ = ( 1.0 - _slang_tex2Dlod(texture_upscaledopaquedepth, samp_nearestclampsampler, vec4( distortedTc.xy, 0.0, 0.0 ) ).x );
					vec3 worldPosCentered = GetCenteredWorldPosition( distortedTc.xy, GetLinearDepth( ndcZ, false ) );
					vec3 worldPosCenteredRight = vec3( subgroupShuffleXor( worldPosCentered.x, 1 ), subgroupShuffleXor( worldPosCentered.y, 1 ), subgroupShuffleXor( worldPosCentered.z, 1 ) );
					vec3 worldPosCenteredDown = vec3( subgroupShuffleXor( worldPosCentered.x, 8 ), subgroupShuffleXor( worldPosCentered.y, 8 ), subgroupShuffleXor( worldPosCentered.z, 8 ) );
					vec3 ddxWorldPos = worldPosCenteredRight - worldPosCentered;
					vec3 ddyWorldPos = worldPosCenteredDown - worldPosCentered;
					vec3 worldPos = worldPosCentered + vec3( ( _viewUniforms.rp_name_globalvieworigin_x ), ( _viewUniforms.rp_name_globalvieworigin_y ), ( _viewUniforms.rp_name_globalvieworigin_z ) ).xyz;
					float pingColorWeight;
					{
						float gridPeriod = 0.25;
						float gridLineThickness = 0.02;
						vec3 gridColorWeights;
						{
							vec3 xyz = worldPos;
							float period = gridPeriod;
							float dutyCycle = gridLineThickness / gridPeriod;
							vec3 gradXyzLengths = sqrt( ddxWorldPos * ddxWorldPos + ddyWorldPos * ddyWorldPos );
							{
								float C = 1.2;
								vec3 slope = max( vec3( 0.0 ), C * ( 1.0 / gradXyzLengths - 2.0 / period ) );
								vec3 phase = fract( xyz / period );
								vec3 distFromAnchor = period * ( 0.5 * dutyCycle - abs( phase - 0.5 ) );
								gridColorWeights = saturate( 0.5 + slope * distFromAnchor );
							};
						}
						vec3 globalNormal = normalize( cross( ddxWorldPos, ddyWorldPos ) );
						vec3 gridColorWeightScale = sqrt( 1.0 - globalNormal * globalNormal );
						gridColorWeightScale = max( vec3( 0.0 ), ( gridColorWeightScale - 0.2 ) / 0.8 );
						gridColorWeights *= gridColorWeightScale;
						pingColorWeight = fmax3( gridColorWeights.x, gridColorWeights.y, gridColorWeights.z );
					}
					{
						vec3 pingCenter = _viewUniforms.rp_name_pingparms.xyz;
						float distanceToPingCenter = length( worldPos - pingCenter );
						float pingRadius = _viewUniforms.rp_name_pingparms.w;
						float distanceDiff = distanceToPingCenter - pingRadius;
						float solidColorFadeOutDistance = 5.0;
						float gridFactor = saturate( -distanceDiff / solidColorFadeOutDistance );
						pingColorWeight = 1.0 - gridFactor * ( 1.0 - pingColorWeight );
						float fadeInDistance = 0.1;
						float noFadeDistance = 5.0;
						float fadeOutDistance = 20.0;
						float fadeOutFactor = saturate( 1.0 + min( ( distanceDiff + noFadeDistance ) / fadeOutDistance, -distanceDiff / fadeInDistance ) );
						pingColorWeight *= ( fadeOutFactor * fadeOutFactor );
						float distanceToViewOrigin = length( worldPosCentered );
						pingColorWeight *= saturate( ( distanceToViewOrigin - 1.0 ) / 4.0 );
						pingColorWeight *= saturate( ( 5000.0 - distanceToPingCenter ) / 4000.0 );
					}
					vec3 pingColor = vec3( 1.0, 0.32, 0.0 );
					linearHDR.xyz = mix( linearHDR.xyz, pingColor, pingColorWeight );
				}
				if ( _instanceUniforms.rp_name_fasttravelscreen.w != 0.0 ) {
					float phase1 = fract( _viewUniforms.rp_name_time.x );
					float phase2 = fract( _viewUniforms.rp_name_time.x + 0.5 );
					float flowLerp = abs( 1.0 - phase1 / 0.5 );
					vec2 flowMap = _slang_tex2Dlod(texture_fasttravelmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) ).xy;
					flowMap = flowMap * 2.0 - 1.0;
					float fastTravMap1 = _slang_tex2Dlod(texture_fasttravelmap, samp_linearclampsampler, vec4( texcoord + flowMap * phase1, 0, 0 ) ).z;
					float fastTravMap2 = _slang_tex2Dlod(texture_fasttravelmap, samp_linearclampsampler, vec4( texcoord + flowMap * phase2, 0, 0 ) ).z;
					flowLerp = mix( fastTravMap1 , fastTravMap2, saturate( flowLerp ) );
					vec3 fastTravMapFinal = flowLerp.xxx;
					fastTravMapFinal *= _instanceUniforms.rp_name_fasttravelscreen.xyz;
					linearHDR.xyz = mix( linearHDR.xyz, fastTravMapFinal, saturate( _instanceUniforms.rp_name_fasttravelscreen.w ) );
				}
				vec4 masksTintColorAlphaPremult = vec4( 0 );
				vec4 masksColorAlphaPremult = vec4( 0 );
				{
					if ( _instanceUniforms.rp_name_numscreenoverlaymasks > 0.0 ) {
						float MAX_WAVE_DIST = 3.0;
						vec2 ndcAbs = abs( 2.0 * texcoord - 1.0 );
						ndcAbs.x = max( 0.0, 1.0 - ( 1.0 - ndcAbs.x ) / invAspectRatio );
						float TILE_SIZE = 1.0 / 24.0;
						vec2 ndcAbsTileCenter = ( floor( ndcAbs / TILE_SIZE ) + 0.5 ) * TILE_SIZE;
						masksTintColorAlphaPremult = vec4( 0.0 );
						masksColorAlphaPremult = vec4( 0.0 );
						for( int i = 0; i < 4; ++i ) {
							vec4 maskParms = screenoverlaymaskparmsbuffer[ i ];
							uint maskTintColorPacked = asuint( maskParms.x );
							if ( maskTintColorPacked == 0 ) {
								break;
							}
							float power = maskParms.y;
							float waveDist = maskParms.z;
							float ndcYScale = maskParms.w;
							float dist = pow( pow( ndcAbs.x, power ) + pow( ndcAbs.y * ndcYScale, power ), 1.0 / power );
							vec4 maskTintColor = unpackR8G8B8A8( maskTintColorPacked );
							maskTintColor.xyz = SRGBlinear( maskTintColor.xyz );
							float distNear0Fade = min( 1.0, dist * 5.0 );
							maskTintColor.w *= distNear0Fade;
							float thicknessScale = 1.0 + saturate( 2.0 - power ) * ( 1.41421356237309504880 - 1.0 );
							float distDiff = ( dist - waveDist ) / thicknessScale;
							{
								float A = 0.3;
								float B = 0.4;
								float bloomAlpha = max( 0.0, 1.0 - max( distDiff / A, -distDiff / B ) );
								bloomAlpha *= bloomAlpha;
								bloomAlpha *= bloomAlpha;
								bloomAlpha *= 0.5;
								float lineAlpha = saturate( 1.2 - abs( distDiff ) * 50.0 );
								float alpha = ( bloomAlpha + lineAlpha ) * maskTintColor.w;
								masksColorAlphaPremult.w = ( 1.0 - alpha ) * masksColorAlphaPremult.w + alpha;
								masksColorAlphaPremult.xyz = ( 1.0 - alpha ) * masksColorAlphaPremult.xyz + ( maskTintColor.xyz * alpha );
							}
							{
								float distTileCenter = pow( pow( ndcAbsTileCenter.x, power ) + pow( ndcAbsTileCenter.y * ndcYScale, power ), 1.0 / power );
								float distDiffTileCenter = ( distTileCenter - waveDist ) / thicknessScale;
								float alpha = max( 0.0, 1.0 - abs( distDiffTileCenter ) / 0.055 ) * maskTintColor.w;
								masksColorAlphaPremult.xyz += ( maskTintColor.xyz * alpha );
							}
							{
								float C = 0.02;
								float D = 0.6 + max( 0.0, power - 8.0 ) * 0.25;
								float tintAlpha = max( 0.0, 1.0 - max( distDiff / C, -distDiff / D ) );
								tintAlpha *= tintAlpha;
								tintAlpha *= tintAlpha;
								float alpha = tintAlpha * maskTintColor.w;
								masksTintColorAlphaPremult.w = ( 1.0 - alpha ) * masksTintColorAlphaPremult.w + alpha;
								masksTintColorAlphaPremult.xyz = ( 1.0 - alpha ) * masksTintColorAlphaPremult.xyz + ( maskTintColor.xyz * alpha );
							}
						}
					}
				};
				vec4 screenOverlayTintColor = _viewUniforms.rp_name_screenoverlay0tintcolor;
				vec4 screenOverlayParms0 = _viewUniforms.rp_name_screenoverlay0parms0;
				vec4 screenOverlayParms1 = _viewUniforms.rp_name_screenoverlay0parms1;
				{
					if ( screenOverlayTintColor.w != 0.0 ) {
						vec4 overlayColor;
						float flowPeriod = screenOverlayParms0.z;
						float flowMapScale = screenOverlayParms0.w;
						vec2 colorMapTiling = screenOverlayParms1.xy;
						if ( flowMapScale != 0.0 ) {
							vec2 flowedTcA;
							vec2 flowedTcB;
							float flowLerpAB;
							{
								float phaseA = fract( _viewUniforms.rp_name_time.x / flowPeriod );
								float phaseB = fract( 0.5 + _viewUniforms.rp_name_time.x / flowPeriod );
								flowLerpAB = abs( 1.0 - 2.0 * phaseA );
								vec3 flowVectorAlpha = _slang_tex2Dlod(texture_screenoverlay0flowmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) ).xyw;
								vec2 flowVector = flowMapScale * flowVectorAlpha.z * ( flowVectorAlpha.xy * 2.0 - 1.0 );
								flowVector.x *= invAspectRatio;
								flowedTcA = texcoord - ( phaseA - 0.5 ) * flowVector;
								flowedTcB = texcoord - ( phaseB - 0.5 ) * flowVector;
							};
							overlayColor = mix(
							_slang_tex2Dlod(texture_screenoverlay0colormap, samp_screenoverlay0colormapsampler, vec4( flowedTcA * colorMapTiling, 0, 0 ) ),
							_slang_tex2Dlod(texture_screenoverlay0colormap, samp_screenoverlay0colormapsampler, vec4( flowedTcB * colorMapTiling, 0, 0 ) ),
							flowLerpAB );
						} else {
							overlayColor = _slang_tex2Dlod(texture_screenoverlay0colormap, samp_screenoverlay0colormapsampler, vec4( texcoord * colorMapTiling, 0, 0 ) );
						}
						float useColorMapAsAlphaOnly = float( screenOverlayParms1.w < 0.0 );
						overlayColor = mix( overlayColor, vec4( 1.0, 1.0, 1.0, overlayColor.x ), useColorMapAsAlphaOnly );
						overlayColor.w *= min( 1.0, screenOverlayParms0.x * pow( 2.0 * texcoordDistFromCenter, screenOverlayParms0.y ) );
						overlayColor.w *= abs( screenOverlayTintColor.w );
						overlayColor.xyz *= screenOverlayTintColor.xyz;
						float colorScale = abs( screenOverlayParms1.w );
						overlayColor.xyz *= colorScale;
						vec3 overlayColorAlphaPremult = overlayColor.xyz * overlayColor.w;
						bool revealedByAnimatedMasks = bool( screenOverlayParms1.z );
						if ( revealedByAnimatedMasks ) {
							overlayColor.w *= masksTintColorAlphaPremult.w;
							overlayColorAlphaPremult *= masksTintColorAlphaPremult.xyz;
						}
						float dstAlpha = 1.0 - float( screenOverlayTintColor.w > 0.0 ) * overlayColor.w;
						linearHDR.xyz = dstAlpha * linearHDR.xyz + overlayColorAlphaPremult;
					}
				};
				screenOverlayTintColor = _viewUniforms.rp_name_screenoverlay1tintcolor;
				screenOverlayParms0 = _viewUniforms.rp_name_screenoverlay1parms0;
				screenOverlayParms1 = _viewUniforms.rp_name_screenoverlay1parms1;
				{
					if ( screenOverlayTintColor.w != 0.0 ) {
						vec4 overlayColor;
						float flowPeriod = screenOverlayParms0.z;
						float flowMapScale = screenOverlayParms0.w;
						vec2 colorMapTiling = screenOverlayParms1.xy;
						if ( flowMapScale != 0.0 ) {
							vec2 flowedTcA;
							vec2 flowedTcB;
							float flowLerpAB;
							{
								float phaseA = fract( _viewUniforms.rp_name_time.x / flowPeriod );
								float phaseB = fract( 0.5 + _viewUniforms.rp_name_time.x / flowPeriod );
								flowLerpAB = abs( 1.0 - 2.0 * phaseA );
								vec3 flowVectorAlpha = _slang_tex2Dlod(texture_screenoverlay1flowmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) ).xyw;
								vec2 flowVector = flowMapScale * flowVectorAlpha.z * ( flowVectorAlpha.xy * 2.0 - 1.0 );
								flowVector.x *= invAspectRatio;
								flowedTcA = texcoord - ( phaseA - 0.5 ) * flowVector;
								flowedTcB = texcoord - ( phaseB - 0.5 ) * flowVector;
							};
							overlayColor = mix(
							_slang_tex2Dlod(texture_screenoverlay1colormap, samp_screenoverlay1colormapsampler, vec4( flowedTcA * colorMapTiling, 0, 0 ) ),
							_slang_tex2Dlod(texture_screenoverlay1colormap, samp_screenoverlay1colormapsampler, vec4( flowedTcB * colorMapTiling, 0, 0 ) ),
							flowLerpAB );
						} else {
							overlayColor = _slang_tex2Dlod(texture_screenoverlay1colormap, samp_screenoverlay1colormapsampler, vec4( texcoord * colorMapTiling, 0, 0 ) );
						}
						float useColorMapAsAlphaOnly = float( screenOverlayParms1.w < 0.0 );
						overlayColor = mix( overlayColor, vec4( 1.0, 1.0, 1.0, overlayColor.x ), useColorMapAsAlphaOnly );
						overlayColor.w *= min( 1.0, screenOverlayParms0.x * pow( 2.0 * texcoordDistFromCenter, screenOverlayParms0.y ) );
						overlayColor.w *= abs( screenOverlayTintColor.w );
						overlayColor.xyz *= screenOverlayTintColor.xyz;
						float colorScale = abs( screenOverlayParms1.w );
						overlayColor.xyz *= colorScale;
						vec3 overlayColorAlphaPremult = overlayColor.xyz * overlayColor.w;
						bool revealedByAnimatedMasks = bool( screenOverlayParms1.z );
						if ( revealedByAnimatedMasks ) {
							overlayColor.w *= masksTintColorAlphaPremult.w;
							overlayColorAlphaPremult *= masksTintColorAlphaPremult.xyz;
						}
						float dstAlpha = 1.0 - float( screenOverlayTintColor.w > 0.0 ) * overlayColor.w;
						linearHDR.xyz = dstAlpha * linearHDR.xyz + overlayColorAlphaPremult;
					}
				};
				screenOverlayTintColor = _viewUniforms.rp_name_screenoverlay2tintcolor;
				screenOverlayParms0 = _viewUniforms.rp_name_screenoverlay2parms0;
				screenOverlayParms1 = _viewUniforms.rp_name_screenoverlay2parms1;
				{
					if ( screenOverlayTintColor.w != 0.0 ) {
						vec4 overlayColor;
						float flowPeriod = screenOverlayParms0.z;
						float flowMapScale = screenOverlayParms0.w;
						vec2 colorMapTiling = screenOverlayParms1.xy;
						if ( flowMapScale != 0.0 ) {
							vec2 flowedTcA;
							vec2 flowedTcB;
							float flowLerpAB;
							{
								float phaseA = fract( _viewUniforms.rp_name_time.x / flowPeriod );
								float phaseB = fract( 0.5 + _viewUniforms.rp_name_time.x / flowPeriod );
								flowLerpAB = abs( 1.0 - 2.0 * phaseA );
								vec3 flowVectorAlpha = _slang_tex2Dlod(texture_screenoverlay2flowmap, samp_linearclampsampler, vec4( texcoord, 0, 0 ) ).xyw;
								vec2 flowVector = flowMapScale * flowVectorAlpha.z * ( flowVectorAlpha.xy * 2.0 - 1.0 );
								flowVector.x *= invAspectRatio;
								flowedTcA = texcoord - ( phaseA - 0.5 ) * flowVector;
								flowedTcB = texcoord - ( phaseB - 0.5 ) * flowVector;
							};
							overlayColor = mix(
							_slang_tex2Dlod(texture_screenoverlay2colormap, samp_screenoverlay2colormapsampler, vec4( flowedTcA * colorMapTiling, 0, 0 ) ),
							_slang_tex2Dlod(texture_screenoverlay2colormap, samp_screenoverlay2colormapsampler, vec4( flowedTcB * colorMapTiling, 0, 0 ) ),
							flowLerpAB );
						} else {
							overlayColor = _slang_tex2Dlod(texture_screenoverlay2colormap, samp_screenoverlay2colormapsampler, vec4( texcoord * colorMapTiling, 0, 0 ) );
						}
						float useColorMapAsAlphaOnly = float( screenOverlayParms1.w < 0.0 );
						overlayColor = mix( overlayColor, vec4( 1.0, 1.0, 1.0, overlayColor.x ), useColorMapAsAlphaOnly );
						overlayColor.w *= min( 1.0, screenOverlayParms0.x * pow( 2.0 * texcoordDistFromCenter, screenOverlayParms0.y ) );
						overlayColor.w *= abs( screenOverlayTintColor.w );
						overlayColor.xyz *= screenOverlayTintColor.xyz;
						float colorScale = abs( screenOverlayParms1.w );
						overlayColor.xyz *= colorScale;
						vec3 overlayColorAlphaPremult = overlayColor.xyz * overlayColor.w;
						bool revealedByAnimatedMasks = bool( screenOverlayParms1.z );
						if ( revealedByAnimatedMasks ) {
							overlayColor.w *= masksTintColorAlphaPremult.w;
							overlayColorAlphaPremult *= masksTintColorAlphaPremult.xyz;
						}
						float dstAlpha = 1.0 - float( screenOverlayTintColor.w > 0.0 ) * overlayColor.w;
						linearHDR.xyz = dstAlpha * linearHDR.xyz + overlayColorAlphaPremult;
					}
				};
				linearHDR.xyz = ( 1.0 - masksColorAlphaPremult.w ) * linearHDR.xyz + masksColorAlphaPremult.xyz;
				{
					int numVignettes = int( _instanceUniforms.rp_name_numscreenvignettes );
					for ( int i = 0; i < numVignettes; ++i ) {
						vec4 parms = screenvignetteparmsbuffer[ i ];
						float vignette = saturate( pow( texcoordDistFromCenter, parms.z ) * parms.y );
						vec3 colorSRGB = unpackR8G8B8A8( asuint( parms.x ) ).xyz;
						vec3 color = SRGBlinear( colorSRGB );
						linearHDR.xyz = mix( linearHDR.xyz, color, vignette );
					}
				};
				if ( _viewUniforms.rp_name_eminterference.x > 0.0 ) {
					vec4 emiTex = _slang_tex2Dlod(texture_emdistortionmap, samp_linearclampsampler, vec4( texcoord.xy * vec2( 1.3, 1.3 ) + floor( vec2( _viewUniforms.rp_name_time.x * 15.0, _viewUniforms.rp_name_time.x * 20.0 ) ) * 0.3, 0, 0 ) );
					linearHDR.xyz = mix( linearHDR.xyz, emiTex.xyz, saturate( _viewUniforms.rp_name_eminterference.x ) ) * vec3( 1.0, 0.2, 0.1 );
				}
				if ( _instanceUniforms.rp_name_fadecolor.w > 0.0 ) {
					linearHDR.xyz = mix( linearHDR.xyz, _instanceUniforms.rp_name_fadecolor.xyz, saturate( _instanceUniforms.rp_name_fadecolor.w ) );
				}
			};
			linearHDR = max( linearHDR.xyz, vec3( 0.0 ) );
			if ( _viewUniforms.rp_name_rendermode == 1 || _viewUniforms.rp_name_rendermode == 2 || _viewUniforms.rp_name_rendermode == 4 || _viewUniforms.rp_name_rendermode == 5 ) {
				float renderModeVigneting = 0.0;
				float renderModeSaturation = 1.0;
				float renderModeBrightness = 1.0;
				float renderModeContrast = 1.01;
				vec3 renderModeTint = vec3( 1.0 );
				if ( _viewUniforms.rp_name_rendermode == 1 ) {
					renderModeSaturation = 0.75;
					renderModeBrightness = ( toneMapFlags & 0x1 ) == 0 ? 2.0 : 1.25;
				} else if ( _viewUniforms.rp_name_rendermode == 2 ) {
					renderModeContrast = ( toneMapFlags & 0x1 ) == 0 ? 1.015 : 1.01;
					renderModeVigneting = 1.0;
					renderModeSaturation = 0.8;
					renderModeBrightness = ( toneMapFlags & 0x1 ) == 0 ? 2.5 : 1.5;
					renderModeTint = vec3( 0.8, 0.9, 1.0 );
				} else if ( _viewUniforms.rp_name_rendermode == 4 ) {
					renderModeSaturation = 0.0;
					renderModeContrast = 1.0;
				} else if ( _viewUniforms.rp_name_rendermode == 5 ) {
					renderModeBrightness = ( toneMapFlags & 0x1 ) == 0 ? 2.0 : 1.25;
					renderModeSaturation = 0.7;
					renderModeContrast = _instanceUniforms.rp_name_rendermodevhstapeparams1.x;
					renderModeVigneting = 1.0;
				}
				linearHDR.xyz *= renderModeTint;
				linearHDR *= saturate( smoothstep( 0.1, 0.7, 1.0 - length( texcoord.xy - 0.5 ) * renderModeVigneting ) );
				linearHDR.xyz = mix( GetLuma( linearHDR.xyz ).xxx, linearHDR.xyz, vec3( renderModeSaturation ) );
				linearHDR.xyz *= renderModeBrightness;
				linearHDR.xyz = max( vec3( 0.0 ), mix( vec3( 0.5 ), linearHDR.xyz, vec3( renderModeContrast ) ) );
			}
			if ( _viewUniforms.rp_name_rendermode == 5 ) {
				vec2 noiseUV = vec2( texcoord.x * _viewUniforms.rp_name_viewaspectratio, texcoord.y ) + ( ivec2( _viewUniforms.rp_name_randomint.xy ) & 1023 ) / 1023.0;
				float screenNoise = saturate( _slang_tex2Dlod(texture_mononoise, samp_linearrepeatsampler, vec4( noiseUV * 4.3, 0.0, 0.0 ) ).x );
				screenNoise *= saturate ( _slang_tex2Dlod(texture_mononoise, samp_linearrepeatsampler, vec4( noiseUV * 0.073, 0.0, 0.0 ) ).x + 0.65 );
				linearHDR *= mix ( 1.0, screenNoise, _instanceUniforms.rp_name_rendermodevhstapeparams2.y );
			} else if ( _viewUniforms.rp_name_rendermode == 7 ) {
				vec3 palette_handheld[ 5 ] = {
					vec3( 15.0/255.0, 56.0/255.0, 15.0/255.0 ),
					vec3( 48.0/255.0, 98.0/255.0, 48.0/255.0 ),
					vec3( 139.0/255.0, 172.0/255.0, 15.0/255.0 ),
					vec3( 155.0/255.0, 188.0/255.0, 15.0/255.0 ),
					vec3( 202.0/255.0, 220.0/255.0, 159.0/255.0 )
				};
				float luma = saturate ( GetLuma( linearSRGB ( linearSRGB ( linearHDR.xyz ) ) ) );
				int index = int( ( luma - 0.01 ) * 5.0 );
				float quantizedLuma = saturate( floor( saturate( luma ) * 8.0 ) / 8.0 + 0.3 );
				linearHDR.xyz = palette_handheld[ index ];
				linearHDR.xyz = linearHDR.xyz * quantizedLuma;
				linearHDR.xyz = SRGBlinear( linearHDR.xyz );
			} else if ( _viewUniforms.rp_name_rendermode == 6 ) {
				vec3 hsv = RGBtoHSV( linearHDR.xyz );
				float hueQuantization = 8.0;
				hsv.x = floor( hsv.r * hueQuantization ) / hueQuantization + ( 1.0 / hueQuantization ) * 0.5;
				float satQuantization = 4.0;
				hsv.y = floor( hsv.y * satQuantization ) / satQuantization + ( 1.0 / satQuantization ) * 0.5;
				hsv.y = mix ( hsv.y, 0.9, 0.4 );
				float valQuantization = 16.0;
				hsv.z *= 1.4;
				linearHDR = HSVtoRGB( hsv );
			}
			outputColor = linearHDR;
			if ( ( toneMapFlags & 0x1 ) == 0 ) {
				{
					float lum = GetLuma( linearHDR.xyz );
					float saturation = _viewUniforms.rp_name_colorcorrectionfilter.w;
					linearHDR.xyz = max( vec3( 0 ), mix( vec3( lum ), linearHDR.xyz * _viewUniforms.rp_name_colorcorrectionfilter.xyz, saturation ) );
					float ShoStren = _viewUniforms.rp_name_colorcorrectioncurve0.x;
					float LinStren = _viewUniforms.rp_name_colorcorrectioncurve0.y;
					float LinAngle = 0.1;
					float ToeStren = 0.2;
					float ToeNum = _viewUniforms.rp_name_colorcorrectioncurve0.z;
					float ToeDenom = 0.3;
					DoomHableParams hable_params;
					if (_viewUniforms.rp_name_colorcorrectioncurve1.z > 0.f && ShoStren > 0.f) {
						hable_params.A = ShoStren;
						hable_params.B = LinStren;
						hable_params.CB = _viewUniforms.rp_name_colorcorrectioncurve1.x;
						hable_params.DE = _viewUniforms.rp_name_colorcorrectioncurve1.y;
						hable_params.DF = ToeStren * ToeDenom;
						hable_params.EF = _viewUniforms.rp_name_colorcorrectioncurve0.w;
						hable_params.white_scale = _viewUniforms.rp_name_colorcorrectioncurve1.z;
					} else {
						hable_params.A = 0.15f;
						hable_params.B = 0.50f;
						hable_params.CB = 0.05f;
						hable_params.DE = 0.004f;
						hable_params.DF = 0.06f;
						hable_params.EF = 0.06666667f;
						hable_params.white_scale = 1.3790642f;
					}
					vec3 tonemapped_hdr = ToneMapDoomSDRToHDR(linearHDR, hable_params);
					outputColor = renodx::color::srgb::EncodeSafe(tonemapped_hdr);
				};
			} else {
				{
					float lum = GetLuma( linearHDR.xyz );
					float saturation = _viewUniforms.rp_name_colorcorrectionfilter.w;
					linearHDR.xyz = mix( vec3( lum ), linearHDR.xyz * _viewUniforms.rp_name_colorcorrectionfilter.xyz, saturation );
					linearHDR.xyz = max( vec3( 0 ), mix( GetLuma( linearHDR.xyz ).xxx, linearHDR.xyz, _viewUniforms.rp_name_hdrdisplaysaturation ) );
					vec3 lutSpaceCoords = linearToLUTSpaceDisplayMapping( linearHDR.xyz, _viewUniforms.rp_name_tonemaplookuptableresolution );
					outputColor = _slang_tex3Dlod(texture_tonemaplookuptablemap, samp_linearclampsampler, vec4( lutSpaceCoords.xyz, 0.0 ) ).xyz;
				};
			}
			if ( _viewUniforms.rp_name_rendermode == 3 ) {
				outputColor.xyz = floor( outputColor.xyz * 16 ) / 16;
			}
			float dither = (_viewUniforms.rp_name_forcesubpixeloffset == 0 && (RENODX_TONE_MAP_TYPE == DOOM_TM_VANILLA || RENODX_DIFFUSE_WHITE_NITS <= 0.f)) ? ( ( BayerDither4x4( pixelLocation.xy, uint( _viewUniforms.rp_name_framenumber.x ) ) * 2.0 - 1.0 ) / 255.0 ) : 0.0;
			outputColor = max( vec3( 0.0 ), outputColor.xyz + dither.xxx );
		};
		imageStore( ib_computepostprocesstarget, pixelLocation.xy, vec4( outputColor.x, outputColor.y, outputColor.z, 1.0 ) );
	}
}

#include "include/common.hlsl"
#include "include/noise.hlsl"
#include "include/standard_material.hlsl"

// animated materials for weapons and abilities:
//   default: glowing crystal/plasma with noise flowing through it
//   VORTEX: black hole, dark core with a spinning accretion disk around the rim
//   SHIELD: hexagonal energy shield

[[vk::binding( 0, DescriptorSet_RenderPass )]] StructuredBuffer< ViewUniforms > u_View;

struct DrawCallPushConstants {
	vk::BufferPointer< Float3x4 > model_transform;
	vk::BufferPointer< float4 > material_color;
};
[[vk::push_constant]] DrawCallPushConstants u_DrawCall;

struct VertexInput {
	[[vk::location( VertexAttribute_Position )]] float3 position : POSITION;
	[[vk::location( VertexAttribute_Normal )]] float3 normal : NORMAL;
	[[vk::location( VertexAttribute_TexCoord )]] float2 uv : TEXCOORD0;
};

struct VertexOutput {
	float4 position : SV_Position;
	float3 world_position : POSITION0;
	float3 model_position : POSITION1; // world scale, but moves with the model
	float3 normal : NORMAL;
	float2 uv : TEXCOORD0;
};

VertexOutput VertexMain( VertexInput input ) {
	float3x4 M = u_DrawCall.model_transform.Get().m;

	VertexOutput output;
	output.world_position = mul34( M, float4( input.position, 1.0f ) ).xyz;
	output.model_position = mul( ( float3x3 ) M, input.position );
	output.position = mul( u_View[ 0 ].P, mul34( u_View[ 0 ].V, float4( output.world_position, 1.0f ) ) );
	output.normal = sign( determinant( ( float3x3 ) M ) ) * mul( Adjugate( M ), input.normal );
	output.uv = input.uv;
	return output;
}

float4 Energy( VertexOutput v, float3 normal, float3 view_dir, float4 color, float time ) {
	float ndv = abs( dot( normal, view_dir ) );
	float fresnel = pow( 1.0f - ndv, 2.0f );

	float3 p = v.model_position * 0.9f;
	float flow = FBM( p + float3( 0.0f, time * 0.7f, time * 1.9f ) );
	float veins = smoothstep( 0.12f, 0.0f, abs( flow - 0.5f ) );
	float pulse = 0.85f + 0.15f * sin( time * 5.0f );

	float3 rgb = color.rgb * ( 0.35f + 1.1f * flow ) * pulse;
	rgb += color.rgb * fresnel * 1.6f;
	rgb += lerp( color.rgb, 1.0f, 0.65f ) * veins * 0.9f;

	return float4( rgb, color.a * saturate( 0.82f + fresnel ) );
}

float4 Vortex( VertexOutput v, float3 normal, float3 view_dir, float4 color, float time ) {
	// basis facing the camera so the disk always reads as a circle
	float3 right = normalize( cross( view_dir, float3( 0.0f, 0.0f, 1.0f ) ) + float3( 1e-4f, 0.0f, 0.0f ) );
	float3 up = cross( right, view_dir );
	float2 p = float2( dot( normal, right ), dot( normal, up ) );
	float r = saturate( length( p ) ); // 0 in the middle, 1 on the silhouette

	const float horizon = 0.42f;

	// spin faster towards the middle
	float angle = time * 2.6f + 2.4f / ( r + 0.15f );
	float s, c;
	sincos( angle, s, c );
	float2 swirled = float2( p.x * c - p.y * s, p.x * s + p.y * c );

	float streaks = FBM( float3( swirled * 4.5f, r * 3.0f + time * 1.5f ) );
	float arms = 0.5f + 0.5f * sin( atan2( swirled.y, swirled.x ) * 3.0f );
	float disk = smoothstep( 0.25f, 0.85f, streaks * 0.75f + arms * 0.45f );
	disk *= smoothstep( horizon, horizon + 0.07f, r );

	float photon_ring = exp( -pow( ( r - horizon ) * 22.0f, 2.0f ) );
	float fade = 1.0f - smoothstep( 0.55f, 1.0f, r );

	float3 hot = lerp( color.rgb, 1.0f, 0.55f );
	float3 rgb = lerp( color.rgb, hot, exp( -( r - horizon ) * 6.0f ) ) * disk * 2.2f + hot * photon_ring * 2.0f;

	float black = 1.0f - smoothstep( horizon - 0.02f, horizon + 0.25f, r );
	float alpha = max( black, max( photon_ring, saturate( disk * 0.9f + 0.25f ) * fade ) );
	return float4( rgb, alpha * color.a );
}

// xy: hex cell, z: distance to the edge of the cell
float3 HexGrid( float2 p ) {
	const float2 size = float2( 1.0f, 1.7320508f );
	float4 cell = floor( float4( p, p - float2( 0.5f, 1.0f ) ) / size.xyxy ) + 0.5f;
	float4 offset = float4( p - cell.xy * size, p - ( cell.zw + 0.5f ) * size );
	bool first = dot( offset.xy, offset.xy ) < dot( offset.zw, offset.zw );
	float2 local = abs( first ? offset.xy : offset.zw );
	float2 id = first ? cell.xy : cell.zw + 0.5f;
	return float3( id, 0.5f - max( dot( local, size * 0.5f ), local.x ) );
}

float4 Shield( VertexOutput v, float3 normal, float3 view_dir, float4 color, float time ) {
	float ndv = abs( dot( normal, view_dir ) );
	float fresnel = pow( 1.0f - ndv, 2.5f );

	float3 hex = HexGrid( v.uv * float2( 14.0f, 16.0f ) );
	float edge = smoothstep( 0.09f, 0.02f, hex.z );
	float cell_flicker = Hash31( float3( hex.xy, floor( time * 3.0f ) ) );
	cell_flicker = cell_flicker * cell_flicker * cell_flicker;

	float scan = frac( v.uv.y * 1.2f - time * 0.55f );
	scan = pow( scan, 10.0f );

	float2 from_border = min( v.uv, 1.0f - v.uv );
	float border = smoothstep( 0.05f, 0.0f, min( from_border.x, from_border.y ) );

	float strength = 0.05f + 0.55f * edge + 0.16f * cell_flicker + 0.45f * scan * ( 0.3f + edge ) + 0.5f * fresnel + 0.9f * border;

	// about to break
	float weak = 1.0f - color.a;
	strength *= 1.0f - weak * 0.6f * step( 0.55f, Hash31( float3( hex.xy, floor( time * 14.0f ) ) ) );

	float3 rgb = lerp( color.rgb, 1.0f, 0.35f * edge * scan + 0.3f * border );
	return float4( rgb, strength );
}

float4 FragmentMain( VertexOutput v ) : FragmentShaderOutput_Albedo {
	float4 color = u_DrawCall.material_color.Get();
	float3 normal = normalize( v.normal );
	float3 view_dir = normalize( u_View[ 0 ].camera_pos - v.world_position );
	float time = u_View[ 0 ].time;

#if defined( VORTEX )
	return Vortex( v, normal, view_dir, color, time );
#elif defined( SHIELD )
	return Shield( v, normal, view_dir, color, time );
#else
	return Energy( v, normal, view_dir, color, time );
#endif
}

#include "include/common.hlsl"
#include "include/noise.hlsl"
#include "include/standard_material.hlsl"

[[vk::binding( 0, DescriptorSet_RenderPass )]] StructuredBuffer< ViewUniforms > u_View;

struct VFXVertex {
	[[vk::location( VertexAttribute_Position )]] float3 position : POSITION;
	[[vk::location( VertexAttribute_Color )]] float4 color : COLOR;
	[[vk::location( VertexAttribute_TexCoord )]] float2 uv : TEXCOORD0;
};

struct VertexOutput {
	float4 position : SV_Position;
	float4 color : COLOR;
	float2 uv : TEXCOORD0;
};

VertexOutput VertexMain( VFXVertex input ) {
	VertexOutput output;
	output.position = mul( u_View[ 0 ].P, mul34( u_View[ 0 ].V, float4( input.position, 1.0f ) ) );
	output.uv = input.uv;
	output.color = sRGBToLinear( input.color );
	return output;
}

// one arc of lightning wandering around the middle of the beam
float Filament( float2 p, float seed, float time ) {
	float wander = ValueNoise( float3( p.x * 1.6f - time * 9.0f, seed, time * 4.0f ) ) - 0.5f;
	wander += ( ValueNoise( float3( p.x * 6.0f, seed + 9.0f, time * 14.0f ) ) - 0.5f ) * 0.35f;
	return 0.018f / ( abs( p.y - wander * 1.3f ) + 0.018f );
}

float4 FragmentMain( VertexOutput v ) : FragmentShaderOutput_Albedo {
	float time = u_View[ 0 ].time;
	float fade = v.color.a; // 1 when it's fired, 0 when it's gone
	float2 p = float2( v.uv.x, v.uv.y * 2.0f - 1.0f ); // x is in beam widths

	float envelope = saturate( 1.0f - p.y * p.y );
	envelope *= envelope;

	// the core burns out first and leaves the lightning behind
	float core_width = 0.02f + 0.14f * fade * fade;
	float core = exp( -pow( p.y / core_width, 2.0f ) ) * fade;
	float glow = exp( -abs( p.y ) * 5.0f ) * ( 0.45f + 0.55f * FBM( float3( p.x * 0.8f - time * 12.0f, p.y * 2.0f, time * 2.0f ) ) );
	float arcs = Filament( p, 1.0f, time ) + Filament( p, 5.0f, time ) + Filament( p, 11.0f, time );

	float3 rgb = v.color.rgb * ( glow * 1.3f + arcs * 0.55f ) + ( 1.0f - 0.5f * ( 1.0f - v.color.rgb ) ) * core * 2.0f;
	return float4( rgb, envelope * fade );
}

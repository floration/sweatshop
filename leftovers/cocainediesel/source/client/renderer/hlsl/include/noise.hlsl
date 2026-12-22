#pragma once

float Hash31( float3 p ) {
	p = frac( p * 0.1031f );
	p += dot( p, p.zyx + 31.32f );
	return frac( ( p.x + p.y ) * p.z );
}

float ValueNoise( float3 p ) {
	float3 i = floor( p );
	float3 f = frac( p );
	f = f * f * ( 3.0f - 2.0f * f );

	float bottom = lerp(
		lerp( Hash31( i ), Hash31( i + float3( 1.0f, 0.0f, 0.0f ) ), f.x ),
		lerp( Hash31( i + float3( 0.0f, 1.0f, 0.0f ) ), Hash31( i + float3( 1.0f, 1.0f, 0.0f ) ), f.x ),
		f.y );
	float top = lerp(
		lerp( Hash31( i + float3( 0.0f, 0.0f, 1.0f ) ), Hash31( i + float3( 1.0f, 0.0f, 1.0f ) ), f.x ),
		lerp( Hash31( i + float3( 0.0f, 1.0f, 1.0f ) ), Hash31( i + float3( 1.0f, 1.0f, 1.0f ) ), f.x ),
		f.y );
	return lerp( bottom, top, f.z );
}

float FBM( float3 p ) {
	return ValueNoise( p ) * 0.55f + ValueNoise( p * 2.1f + 7.3f ) * 0.3f + ValueNoise( p * 4.3f + 13.7f ) * 0.15f;
}

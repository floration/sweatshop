// Gradient noise and fBm. Lattice hashing uses integer coordinates so results
// match bit-for-bit between CPU and GPU up to floating point rounding.
#ifndef UBX_CORE_NOISE_H
#define UBX_CORE_NOISE_H
#include "hash.h"

UBX_NS_BEGIN

UBX_FN vec3 ubx_grad3(uint seed, int x, int y, int z) {
    uint h = ubx_hash4(seed, uint(x), uint(y), uint(z));
    // 12 edge directions of a cube, picked uniformly-ish from the hash.
    uint k = h % 12u;
    float a = (k & 1u) != 0u ? -1.0 : 1.0;
    float b = (k & 2u) != 0u ? -1.0 : 1.0;
    if (k < 4u) return vec3(a, b, 0.0);
    if (k < 8u) return vec3(a, 0.0, b);
    return vec3(0.0, a, b);
}

UBX_FN float ubx_quintic(float t) { return t * t * t * (t * (t * 6.0 - 15.0) + 10.0); }

// Perlin gradient noise, range roughly [-1, 1].
UBX_FN float ubx_noise3(uint seed, vec3 p) {
    vec3 fl = floor(p);
    int ix = int(fl.x);
    int iy = int(fl.y);
    int iz = int(fl.z);
    vec3 f = p - fl;
    float u = ubx_quintic(f.x);
    float v = ubx_quintic(f.y);
    float w = ubx_quintic(f.z);
    float n000 = dot(ubx_grad3(seed, ix, iy, iz), f);
    float n100 = dot(ubx_grad3(seed, ix + 1, iy, iz), f - vec3(1.0, 0.0, 0.0));
    float n010 = dot(ubx_grad3(seed, ix, iy + 1, iz), f - vec3(0.0, 1.0, 0.0));
    float n110 = dot(ubx_grad3(seed, ix + 1, iy + 1, iz), f - vec3(1.0, 1.0, 0.0));
    float n001 = dot(ubx_grad3(seed, ix, iy, iz + 1), f - vec3(0.0, 0.0, 1.0));
    float n101 = dot(ubx_grad3(seed, ix + 1, iy, iz + 1), f - vec3(1.0, 0.0, 1.0));
    float n011 = dot(ubx_grad3(seed, ix, iy + 1, iz + 1), f - vec3(0.0, 1.0, 1.0));
    float n111 = dot(ubx_grad3(seed, ix + 1, iy + 1, iz + 1), f - vec3(1.0, 1.0, 1.0));
    float x00 = mix(n000, n100, u);
    float x10 = mix(n010, n110, u);
    float x01 = mix(n001, n101, u);
    float x11 = mix(n011, n111, u);
    return mix(mix(x00, x10, v), mix(x01, x11, v), w);
}

// Fractional Brownian motion, normalised to roughly [-1, 1].
UBX_FN float ubx_fbm3(uint seed, vec3 p, int octaves, float lacunarity, float gain) {
    float sum = 0.0;
    float amp = 1.0;
    float norm = 0.0;
    for (int i = 0; i < octaves; ++i) {
        sum += amp * ubx_noise3(seed + uint(i) * 1013u, p);
        norm += amp;
        amp *= gain;
        p = p * lacunarity;
    }
    return sum / norm;
}

UBX_NS_END

#endif

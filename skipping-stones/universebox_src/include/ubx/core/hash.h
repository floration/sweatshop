// Deterministic hashing / random numbers, bit-identical on CPU and GPU.
#ifndef UBX_CORE_HASH_H
#define UBX_CORE_HASH_H
#include "lang.h"

UBX_NS_BEGIN

// PCG-style integer hash (Jarzynski & Olano 2020, "Hash Functions for GPU Rendering").
UBX_FN uint ubx_pcg(uint v) {
    uint state = v * 747796405u + 2891336453u;
    uint word = ((state >> ((state >> 28u) + 4u)) ^ state) * 277803737u;
    return (word >> 22u) ^ word;
}

UBX_FN uint ubx_hash2(uint a, uint b) { return ubx_pcg(a ^ ubx_pcg(b)); }
UBX_FN uint ubx_hash3(uint a, uint b, uint c) { return ubx_pcg(a ^ ubx_pcg(b ^ ubx_pcg(c))); }
UBX_FN uint ubx_hash4(uint a, uint b, uint c, uint d) {
    return ubx_pcg(a ^ ubx_pcg(b ^ ubx_pcg(c ^ ubx_pcg(d))));
}

// Uniform float in [0,1) from 24 high-quality bits.
UBX_FN float ubx_u01(uint h) { return float(h >> 8u) * (1.0 / 16777216.0); }

// Simple stream RNG: state advances by one PCG round per draw.
UBX_FN float ubx_rand(UBX_INOUT(uint) state) {
    state = ubx_pcg(state);
    return ubx_u01(state);
}

UBX_NS_END

#endif

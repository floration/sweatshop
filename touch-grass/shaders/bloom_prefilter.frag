#version 450
#extension GL_GOOGLE_include_directive : enable
#include "bloom_common.glsl"
// Stage 10 bloom, level 1: full res -> half, Karis-weighted (see bloom_common.glsl).
void main() { outC = vec4(downsample13(true), 1.0); }

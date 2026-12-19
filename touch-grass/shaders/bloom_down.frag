#version 450
#extension GL_GOOGLE_include_directive : enable
#include "bloom_common.glsl"
// Stage 10 bloom, levels 2..n: halve again (see bloom_common.glsl).
void main() { outC = vec4(downsample13(false), 1.0); }

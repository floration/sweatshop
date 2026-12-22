#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 1) flat in uint vF;
void main() { if ((vF & 2u) != 0u) { float a = texture(tAlb, vec3(vUv, vF == 6u ? 21. : 15.)).a; if (a < .42) discard; } }

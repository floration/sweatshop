#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 uv; layout(location = 1) flat in int mat;
void main() { if (mat >= 32 && texture(cardTex, vec3(uv, float(mat - 32))).a < 0.4) discard; }

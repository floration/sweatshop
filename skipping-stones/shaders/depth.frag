#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vT; layout(location = 1) flat in uint vM;
void main() { if (vM == 255u) discard; if (vM == uint(M_NEEDLE) || vM == uint(M_TREE)) { float l = vM == uint(M_TREE) ? L_TREE : L_NEEDLE, m = textureQueryLod(tAlb, vT).x; if (texture(tAlb, vec3(vT, l)).a * (1. + m * .22) < .45) discard; } }

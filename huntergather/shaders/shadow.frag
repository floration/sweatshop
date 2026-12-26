#version 450
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 1) flat in uint vCard;
void main() { if (vCard == 1u && texture(tex, vec3(vUv.x, 1.0 - vUv.y, float(L_CARD))).a < 0.5) discard; }

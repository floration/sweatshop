#version 450
#include "common.glsl"
#include "xform.glsl"
layout(location = 0) out vec2 vUv; layout(location = 1) flat out uint vCard;
void main() { vUv = aUv; vCard = aM.y == 2u ? 1u : 0u; gl_Position = u.svp * vec4(place(local(), u.cam.w), 1); }

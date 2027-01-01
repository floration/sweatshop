#version 450
#include "common.glsl"
#include "xform.glsl"
layout(location = 0) out vec2 vUv; layout(location = 1) flat out uint vCard;
void main() { vUv = aUv; vCard = aM.y == 2u ? 1u : 0u; vec4 w = vec4(place(local(), u.cam.w), 1); gl_Position = gl_InstanceIndex == 1 ? u.svp2 * w : u.svp * w; }      // 1: the wide map

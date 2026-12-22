#version 460
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location = 0) in vec2 vUv; layout(location = 0) out vec4 oC;
void main() { vec4 p = U.ivp * vec4(vUv * 2. - 1., .5, 1.); vec3 d = normalize(p.xyz / p.w - U.cam.xyz); oC = vec4(skyColor(d, U.sun.xyz, U.mode.x < .5), 1.); }

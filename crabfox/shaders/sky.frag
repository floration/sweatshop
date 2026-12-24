#version 450
#extension GL_GOOGLE_include_directive : enable
#define USE_SKYTEX
#include "common.glsl"
layout(location=0) in vec2 ndc; layout(location=0) out vec4 o;
void main() {
    vec3 d = normalize(v.camF.xyz + v.camR.xyz * ndc.x * v.camR.w - v.camU.xyz * ndc.y * v.camU.w);
    o = vec4(skyCol(d), 1.0);
}

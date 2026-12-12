#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 pos; layout(location=1) in vec3 nrm; layout(location=2) in vec4 col;
layout(location=0) out vec3 wp; layout(location=1) out vec3 n; layout(location=2) out vec4 c;
void main() { wp = pos; n = nrm; c = col; gl_Position = v.vp * vec4(pos, 1.0); }

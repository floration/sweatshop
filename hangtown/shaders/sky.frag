#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 dir; layout(location=0) out vec4 o; void main() { o = vec4(skyCol(normalize(dir)), 1); }

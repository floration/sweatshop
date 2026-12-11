#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 dir; layout(location=0) out vec4 o;
void main() { vec3 d = normalize(dir); if (thermal()) { float n = vnoise(d.xz/(abs(d.y)+0.3)*3.0, 256, 7); o = vec4(vec3(0.05 + 0.03*n + 0.05*exp(-abs(d.y)*6.0)), 1); } else o = vec4(skyCol(d), 1); }

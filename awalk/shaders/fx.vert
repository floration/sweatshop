#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 ip; layout(location = 1) in vec4 ic; layout(location = 2) in vec4 iuv;   // uv, kind, additive
layout(location = 0) out vec3 rel; layout(location = 1) out vec4 col; layout(location = 2) out vec4 uv;
void main() { rel = ip - u.cam.xyz; col = ic; uv = iuv; gl_Position = u.vp * vec4(rel, 1.0); }

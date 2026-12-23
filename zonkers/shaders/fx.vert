#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 uvt; layout(location=2) in vec4 col;
layout(location=0) out vec3 uv; layout(location=1) out vec4 c; layout(location=2) out float t;
void main() { uv = uvt; c = col; t = v.cam.w; gl_Position = v.vp * vec4(rel, 1); }

#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 uvt; layout(location=2) in vec4 col;
layout(location=0) out vec3 uv; layout(location=1) out vec4 c; layout(location=2) out vec3 r;
void main() { uv = uvt; c = col; r = rel; gl_Position = proj(rel); }

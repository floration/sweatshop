#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec2 P; layout(location = 1) in vec2 U; layout(location = 2) in vec4 C; layout(location = 3) in vec4 Q; layout(location = 4) in uint T;
layout(location = 0) out vec2 uv; layout(location = 1) out vec4 col; layout(location = 2) flat out vec4 q; layout(location = 3) flat out uint ty;
void main() { uv = U; col = C; q = Q; ty = T; gl_Position = vec4(P / f * 2.0 - 1.0, 0, 1); }

#version 460
#include "common.glsl"
layout(location = 0) in vec3 p; layout(location = 1) in vec4 n; layout(location = 2) in vec2 t; layout(location = 3) in vec4 c;
layout(location = 0) out vec3 wp; layout(location = 1) out vec2 uv; layout(location = 2) out vec4 col;
void main() { wp = p; uv = t; col = c; gl_Position = S.vp * vec4(p, 1); }

#version 460
layout(push_constant) uniform PC { vec4 a, b; } pc;
layout(location = 0) in vec2 p; layout(location = 1) in vec2 t; layout(location = 2) in vec4 c; layout(location = 3) in vec3 k;
layout(location = 0) out vec2 uv; layout(location = 1) out vec4 col; layout(location = 2) flat out vec3 kk;
void main() { uv = t; col = c; kk = k; gl_Position = vec4(p / pc.a.xy * 2 - 1, 0, 1); }

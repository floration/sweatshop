#version 460
layout(location = 0) in vec2 p; layout(location = 1) in vec2 u; layout(location = 2) in vec4 c; layout(location = 3) in vec4 b;
layout(location = 0) out vec2 vu; layout(location = 1) out vec4 vc; layout(location = 2) flat out vec4 vb;
layout(push_constant) uniform PC { vec4 a; } pc;
void main() { gl_Position = vec4(p / pc.a.xy * 2.0 - 1.0, 0.0, 1.0); vu = u; vc = c; vb = b; }

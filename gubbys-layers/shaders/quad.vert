#version 450
layout(location = 0) in vec4 pu;
layout(location = 1) in vec4 col;
layout(location = 2) in vec4 par;
layout(location = 3) in vec2 ext;
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 c;
layout(location = 2) out vec4 p;
layout(location = 3) out vec2 e;
layout(push_constant) uniform PC { vec4 s; } pc;   // size in pixels, time, scale
void main() { uv = pu.zw; c = col; p = par; e = ext; gl_Position = vec4(pu.xy / pc.s.xy * 2.0 - 1.0, 0.0, 1.0); }

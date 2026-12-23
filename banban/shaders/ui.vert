#version 450
layout(location = 0) in vec4 pu;
layout(location = 1) in vec4 col;
layout(location = 2) in vec4 par;
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 c;
layout(location = 2) out vec4 p;
layout(push_constant) uniform PC { mat4 vp; vec4 cam; vec4 p; vec4 q; } pc;
void main() { uv = pu.zw; c = col; p = par; gl_Position = vec4(pu.xy / pc.p.xy * 2.0 - 1.0, 0.0, 1.0); }

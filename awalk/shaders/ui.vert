#version 460
layout(location = 0) in vec2 p; layout(location = 1) in vec2 iuv; layout(location = 2) in vec4 c;
layout(push_constant) uniform P { vec4 res; } pc; layout(location = 0) out vec2 uv; layout(location = 1) out vec4 col;
void main() { uv = iuv; col = c; gl_Position = vec4(p / pc.res.xy * 2.0 - 1.0, 0.0, 1.0); }

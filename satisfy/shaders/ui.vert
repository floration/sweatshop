#version 460
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in uint layer;
layout(location = 3) in vec4 color;
layout(push_constant) uniform P { vec4 size; } pc;
layout(location = 0) out vec2 vUv; layout(location = 1) flat out uint vL; layout(location = 2) out vec4 vC;
void main() { vUv = uv; vL = layer; vC = color; gl_Position = vec4(pos / pc.size.xy * 2.0 - 1.0, 0, 1); }

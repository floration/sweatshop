#version 450
layout(location = 0) in vec2 pos;
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 c;
layout(push_constant) uniform PC { uint view; uint flag; float f0, f1; vec4 p; } pc;
void main() { c = col; gl_Position = vec4(pos / vec2(pc.f0, pc.f1) * 2.0 - 1.0, 0.0, 1.0); }

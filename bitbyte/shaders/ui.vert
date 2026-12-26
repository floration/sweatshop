#version 450
layout(push_constant) uniform PC { layout(offset = 120) vec2 res; } U;
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inCol;
layout(location = 0) out vec4 vCol;
void main() { gl_Position = vec4(inPos / U.res * 2.0 - 1.0, 0.0, 1.0); vCol = inCol; }

#version 450
// Everything is projected on the CPU, so the shader only passes it on.
layout(location = 0) in vec4 pos;
layout(location = 1) in float tone;
layout(location = 0) flat out float t;
void main() { gl_Position = pos; t = tone; }

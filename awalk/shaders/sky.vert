#version 460
layout(location = 0) out vec2 q;
void main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2); q = p * 2.0 - 1.0; gl_Position = vec4(q, 1.0, 1.0); }

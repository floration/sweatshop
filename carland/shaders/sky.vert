#version 450
// the depth buffer runs backwards (1 at the eye, 0 at the far end), so the sky sits at 0
void main() { vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2); gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0); }

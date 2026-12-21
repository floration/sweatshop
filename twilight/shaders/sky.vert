#version 450
layout(location = 0) out vec2 vP;
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2) * 2.0 - 1.0;
    vP = p; gl_Position = vec4(p, 1.0, 1.0);
}

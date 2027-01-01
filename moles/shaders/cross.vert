#version 450
// the square the crosshair fits into, 17x17 of its own pixels, anywhere on the screen
layout(push_constant) uniform P { vec4 dark, bright; vec2 at, screen; float size; } p;
void main() {
    const vec2 C[6] = vec2[6](vec2(0, 0), vec2(1, 0), vec2(0, 1), vec2(0, 1), vec2(1, 0), vec2(1, 1));
    vec2 v = p.at + (C[gl_VertexIndex] * 17.0 - 8.0) * p.size;
    gl_Position = vec4(v / p.screen * 2.0 - 1.0, 0.0, 1.0);
}

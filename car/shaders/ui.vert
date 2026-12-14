#version 450
layout(location = 0) in vec2 inPos;
layout(location = 1) in vec4 inCol;
layout(push_constant) uniform PC { vec4 sz; } pc;
layout(location = 0) out vec4 col;
void main() {
    gl_Position = vec4(inPos / pc.sz.xy * 2.0 - 1.0, 0.0, 1.0);
    col = inCol;
}

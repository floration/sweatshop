#version 450
// Everything that is not the sky: one alpha-blended triangle list in virtual pixels (height 720, y down).
layout(push_constant) uniform PC { vec4 a; vec4 b; } pc;   // a.xy = virtual screen size
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 0) out vec2 ouv;
layout(location = 1) out vec4 ocol;
void main() {
    ouv = uv; ocol = col;
    gl_Position = vec4(pos / pc.a.xy * 2.0 - 1.0, 0.0, 1.0);
}

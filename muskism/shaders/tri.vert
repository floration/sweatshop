#version 450
// Every shape and letter: one triangle list in virtual pixels (720 tall, y down).
layout(push_constant) uniform PC { vec4 a; } pc;   // a.xy = virtual screen size
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 3) in vec2 ms;    // x: SDF edge (<0 = flat shape), y: extra softness
layout(location = 0) out vec2 ouv;
layout(location = 1) out vec4 ocol;
layout(location = 2) out vec2 oms;
void main() {
    ouv = uv; ocol = col; oms = ms;
    gl_Position = vec4(pos / pc.a.xy * 2.0 - 1.0, 0.0, 1.0);
}

#version 450
// every 2D thing in the game: a triangle list in 640x480 scene pixels
layout(location = 0) in vec2 pos;
layout(location = 1) in vec2 uv;
layout(location = 2) in vec4 col;
layout(location = 3) in vec2 ex;     // x: what to draw (mode), y: a per-mode parameter
layout(push_constant) uniform PC { vec2 res; float time; float stage; float scroll; float flash; float p0; float p1; } pc;
layout(location = 0) out vec2 vuv;
layout(location = 1) out vec4 vcol;
layout(location = 2) flat out vec2 vex;
layout(location = 3) out vec2 vpos;
void main() {
    vuv = uv; vcol = col; vex = ex; vpos = pos;
    gl_Position = vec4(pos / pc.res * 2.0 - 1.0, 0.0, 1.0);
}

#version 450
// Everything 2D: photon lines, glass, labels. Positions arrive in window pixels, y down.
layout(location = 0) in vec2 pos;
layout(location = 1) in vec4 col;
layout(location = 0) out vec4 vcol;
layout(push_constant) uniform P { vec4 res; } pc;
void main() {
    vcol = col;
    gl_Position = vec4(pos / pc.res.xy * 2.0 - 1.0, 0.0, 1.0);
}

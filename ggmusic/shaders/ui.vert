#version 450
// One vertex format for everything: position (pixels), local uv, a gradient colour, a flat extra colour, and the shape params.
layout(push_constant) uniform P { vec4 res; vec4 skyTop; vec4 skyBot; vec4 sun; } p;
layout(location = 0) in vec4 a0;
layout(location = 1) in vec4 a1;
layout(location = 2) in vec4 a2;
layout(location = 3) in vec4 a3;
layout(location = 0) out vec2 uv;
layout(location = 1) out vec4 col;
layout(location = 2) flat out vec4 col2;
layout(location = 3) flat out vec4 prm;
layout(location = 4) out vec2 px;
void main() {
    uv = a0.zw; col = a1; col2 = a2; prm = a3; px = a0.xy;
    gl_Position = vec4(a0.xy / p.res.xy * 2.0 - 1.0, 0.0, 1.0);
}

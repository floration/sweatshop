#version 450
// Flat shapes pass straight through; text samples a signed distance field so it is crisp at any size
// and can be outlined, shadowed or glowed just by moving the edge threshold.
layout(set = 0, binding = 0) uniform sampler2D font;
layout(location = 0) in vec2 uv;
layout(location = 1) in vec4 col;
layout(location = 2) in vec2 ms;
layout(location = 0) out vec4 o;
void main() {
    float d = texture(font, uv).r;
    float w = max(fwidth(d) * 0.75, ms.y);
    float a = ms.x < 0.0 ? 1.0 : smoothstep(ms.x - w, ms.x + w, d);
    o = vec4(col.rgb, col.a * a);
}

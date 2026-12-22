#version 460
layout(set = 0, binding = 3) uniform sampler2D font;
layout(location = 0) in vec2 uv; layout(location = 1) in vec4 col; layout(location = 2) flat in vec3 k;
layout(location = 0) out vec4 o;
void main() {
    float a = 1; vec3 c = col.rgb; int mode = int(k.x);
    if (mode == 1) { // glyph. k.y: pen radius in glyph units, k.z: softness (0 crisp)
        float d = (1 - texture(font, uv).r) * 2.2, w = max(fwidth(d), 1e-4); a = k.z > 0 ? pow(clamp(1 - (d - k.y) / k.z, 0, 1), 2) : clamp((k.y - d) / w + 0.5, 0, 1); }
    else if (mode == 2) { // rounded box. uv: pixels from the middle, k.yz: half size, k.x fraction * 1000: corner radius
        float r = fract(k.x) * 1000; vec2 q = abs(uv) - k.yz + r; float d = length(max(q, 0)) + min(max(q.x, q.y), 0) - r; a = clamp(0.5 - d, 0, 1); }
    else if (mode == 3) { // ring or disc. uv -1..1, k.y: inner radius, k.z: how much of the turn is filled
        float d = length(uv), w = fwidth(d); a = clamp((1 - d) / w, 0, 1) * (k.y > 0 ? clamp((d - k.y) / w, 0, 1) : 1); if (k.z < 1) { float an = atan(uv.x, -uv.y) / 6.2831853; if (an < 0) an += 1; a *= an <= k.z ? 1 : 0; } }
    else if (mode == 4) { float d = length(uv); a = exp(-d * d * 4) * smoothstep(1.0, 0.7, d); }
    o = vec4(c, col.a * a);
}

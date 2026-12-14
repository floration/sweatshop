// shared uniform block (mirrors struct Uniforms in render.h)
layout(std140, binding = 0) uniform U {
    vec4 cam, right, up, fwd, res, world, sun, fx, fx2, tint, counts;
    vec4 prop[96];
    vec4 prop2[96];
} u;

float hash2i(int x, int y) {
    uint h = uint(x) * 374761393u + uint(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16;
    return float(h & 0xffffffu) / 16777216.0;
}
float vnoise(vec2 p) {
    vec2 fl = floor(p); ivec2 i = ivec2(fl); vec2 f = p - fl;
    vec2 w = f * f * (3.0 - 2.0 * f);
    float a = hash2i(i.x, i.y), b = hash2i(i.x + 1, i.y), c = hash2i(i.x, i.y + 1), d = hash2i(i.x + 1, i.y + 1);
    return mix(mix(a, b, w.x), mix(c, d, w.x), w.y);
}
float hashf(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }

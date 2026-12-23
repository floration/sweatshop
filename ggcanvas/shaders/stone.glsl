// stone.glsl - what the interface is built of: pastel marble and granite, a trace of grain, and blocks.
// Colors here are as they go to the screen, not linear light.
float sHash(ivec2 p) { uvec2 q = uvec2(p) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; n ^= n >> 15; n *= 2246822519u; return float(n >> 8) / 16777215.0; }
float sNoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(sHash(i), sHash(i + ivec2(1, 0)), f.x), mix(sHash(i + ivec2(0, 1)), sHash(i + ivec2(1, 1)), f.x), f.y); }
float sFbm(vec2 p) { float v = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { v += a * sNoise(p); p = mat2(1.62, 1.18, -1.18, 1.62) * p + 11.3; a *= 0.5; } return v / 0.9375; }
float grain(vec2 px) { return (sHash(ivec2(px)) + sHash(ivec2(px) + 7919) - 1.0) * 0.016; }

// One block, seen from above at a slant: the handle of a slider. c: middle of its top, w: half its width, h: its height.
// Flat faces, each with its own soft gradient: light on top, warm on the left, cool on the right.
bool block(vec2 p, vec2 c, float w, float h, vec3 tint, inout vec4 o) {
    const float ax = abs(p.x - c.x) / w; if (ax > 1.0) return false; const float y = p.y - c.y, k = 0.5 * w * (1.0 - ax); if (y < -k || y > k + h) return false; vec3 col;
    if (y < k) col = tint * mix(vec3(1.0), vec3(1.03, 1.02, 0.99), 0.5 + 0.5 * ((p.x - c.x) / w + 2.0 * y / w));
    else { const float down = clamp((y - k) / 90.0, 0.0, 1.0); col = p.x < c.x ? tint * mix(vec3(0.92, 0.83, 0.83), vec3(0.97, 0.86, 0.80), down) : tint * mix(vec3(0.74, 0.68, 0.79), vec3(0.84, 0.75, 0.82), down); }
    o = vec4(min(col, vec3(1)), 1); return true;
}

// stone.glsl - what the interface is built of: pastel marble and granite, a trace of grain, and small isometric buildings.
// Colors here are as they go to the screen, not linear light.
float sHash(ivec2 p) { uvec2 q = uvec2(p) * uvec2(1597334673u, 3812015801u); uint n = (q.x ^ q.y) * 1597334673u; n ^= n >> 15; n *= 2246822519u; return float(n >> 8) / 16777215.0; }
float sNoise(vec2 p) { ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(sHash(i), sHash(i + ivec2(1, 0)), f.x), mix(sHash(i + ivec2(0, 1)), sHash(i + ivec2(1, 1)), f.x), f.y); }
float sFbm(vec2 p) { float v = 0.0, a = 0.5; for (int i = 0; i < 4; i++) { v += a * sNoise(p); p = mat2(1.62, 1.18, -1.18, 1.62) * p + 11.3; a *= 0.5; } return v / 0.9375; }
float grain(vec2 px) { return (sHash(ivec2(px)) + sHash(ivec2(px) + 7919) - 1.0) * 0.016; }

// One block standing on the ground, seen from above at a slant. c: middle of its top, w: half its width, h: its height.
// Flat faces, each with its own soft gradient: light on top, warm on the left, cool on the right.
bool block(vec2 p, vec2 c, float w, float h, vec3 tint, inout vec4 o) {
    const float ax = abs(p.x - c.x) / w; if (ax > 1.0) return false; const float y = p.y - c.y, k = 0.5 * w * (1.0 - ax); if (y < -k || y > k + h) return false; vec3 col;
    if (y < k) { const vec2 g = vec2((p.x - c.x) / w + 2.0 * y / w, 2.0 * y / w - (p.x - c.x) / w); col = tint * mix(vec3(1.0), vec3(1.03, 1.02, 0.99), 0.5 + 0.5 * g.x); if (w > 12.0) { const vec2 q = abs(fract(g * 1.5 + 0.5) - 0.5); col *= 1.0 - 0.05 * step(0.46, max(q.x, q.y)); } }
    else { const float down = clamp((y - k) / 90.0, 0.0, 1.0); col = p.x < c.x ? tint * mix(vec3(0.92, 0.83, 0.83), vec3(0.97, 0.86, 0.80), down) : tint * mix(vec3(0.74, 0.68, 0.79), vec3(0.84, 0.75, 0.82), down); }
    o = vec4(min(col, vec3(1)), 1); return true;
}
// An archway or a window in the left (-1) or right (1) face of such a block. at: along the face 0 to 1, and how far below its top
void arch(vec2 p, vec2 c, float w, float side, vec2 at, vec2 size, inout vec4 o) {
    const float u = (side < 0.0 ? p.x - c.x + w : p.x - c.x) / w; if (u < 0.0 || u > 1.0) return; const float ax = abs(p.x - c.x) / w, y = p.y - c.y - 0.5 * w * (1.0 - ax) - at.y, d = (u - at.x) * w / size.x; if (abs(d) > 1.0) return;
    const float top = size.x * 1.2 * (1.0 - sqrt(1.0 - d * d)); if (y < top || y > size.y) return; o.rgb = mix(vec3(0.36, 0.29, 0.44), vec3(0.72, 0.58, 0.68), smoothstep(0.0, size.y, y)); if (d < -0.45) o.rgb *= 1.18;
}
void dome(vec2 p, vec2 c, float r, vec3 tint, inout vec4 o) { const vec2 d = (p - c) / r; if (dot(d, d) > 1.0 || d.y > 0.45 * sqrt(max(1.0 - d.x * d.x, 0.0))) return; o = vec4(tint * mix(vec3(1.04, 1.0, 0.98), vec3(0.76, 0.70, 0.82), smoothstep(-0.7, 0.9, d.x + 0.3 * d.y)), 1); }
// A little palace, about 90 wide and 130 high. It stands on (0, 0); up is negative.
vec4 palace(vec2 p, vec3 tint, vec3 roof) {
    vec4 o = vec4(0); if (abs(p.x) > 50.0 || p.y < -160.0 || p.y > 26.0) return o;
    block(p, vec2(-13, -108), 12.0, 96.0, tint, o); arch(p, vec2(-13, -108), 12.0, -1.0, vec2(0.5, 9.0), vec2(2.2, 11.0), o); arch(p, vec2(-13, -108), 12.0, 1.0, vec2(0.5, 9.0), vec2(2.2, 11.0), o); dome(p, vec2(-13, -110), 8.5, roof, o); if (abs(p.x + 13.0) < 0.6 && p.y < -117.0 && p.y > -127.0) o = vec4(roof * 0.8, 1);
    block(p, vec2(19, -88), 9.0, 80.0, tint * vec3(1.0, 0.97, 0.98), o); arch(p, vec2(19, -88), 9.0, -1.0, vec2(0.5, 8.0), vec2(1.7, 9.0), o); block(p, vec2(19, -91), 6.0, 3.0, roof, o); block(p, vec2(19, -94), 3.4, 3.0, roof, o);
    block(p, vec2(0, -56), 32.0, 56.0, tint, o); arch(p, vec2(0, -56), 32.0, -1.0, vec2(0.62, 20.0), vec2(6.0, 30.0), o); arch(p, vec2(0, -56), 32.0, 1.0, vec2(0.36, 10.0), vec2(2.2, 11.0), o); arch(p, vec2(0, -56), 32.0, 1.0, vec2(0.62, 10.0), vec2(2.2, 11.0), o);
    block(p, vec2(-33, -20), 14.0, 24.0, tint, o); block(p, vec2(-33, -23), 9.0, 3.0, tint, o); block(p, vec2(-33, -26), 5.0, 3.0, roof, o);
    block(p, vec2(30, -30), 15.0, 34.0, tint, o); arch(p, vec2(30, -30), 15.0, 1.0, vec2(0.5, 9.0), vec2(3.2, 18.0), o); for (int i = 0; i < 4; i++) block(p, vec2(12.0 - float(i) * 3.4, 2.0 + float(i) * 4.2), 7.0, 6.0, tint, o);
    return o;
}

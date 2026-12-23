#version 460
// view.frag - the studio: canvas and palette under the lights of the scene.
#include "common.glsl"
#include "look.glsl"
layout(location = 0) out vec4 o;
layout(push_constant) uniform PC { vec4 a; } pc;
#include "stone.glsl"
// Behind the easel: an evening sky, a few small lights in it, and palaces in the haze, near and far
vec3 sky(vec2 p) {
    const float S = clamp(min(g.scr.x / 1600.0, g.scr.y / 900.0), 0.7, 3.0), y = p.y / g.scr.y; vec3 c = mix(mix(vec3(0.735, 0.745, 0.835), vec3(0.850, 0.790, 0.840), smoothstep(0.0, 0.45, y)), vec3(0.945, 0.845, 0.800), smoothstep(0.35, 0.92, y));
    { const vec2 q = p / (S * 74.0); const ivec2 i = ivec2(floor(q)); const vec2 d = abs(fract(q) - 0.2 - 0.6 * vec2(sHash(i), sHash(i + 91))); const float r = 0.012 + 0.03 * sHash(i + 13); if (sHash(i + 55) < 0.45) c = mix(c, vec3(1.0, 0.96, 0.90), 0.75 * (1.0 - smoothstep(r * 0.8, r + 0.012, d.x + d.y)) * (1.0 - y)); }
    const float left = 226.0 * S, right = g.scr.x - 356.0 * S, foot = g.scr.y - 96.0 * S; if (p.y > foot - 330.0 * S) for (int k = 0; k < 5; k++) {
        const float big = k < 3 ? 1.15 : 1.9, x = k == 0 ? left + 118.0 * S : k == 1 ? right - 150.0 * S : k == 2 ? mix(left, right, 0.5) : k == 3 ? left + 34.0 * S : right - 40.0 * S; if (abs(p.x - x) > 52.0 * S * big) continue; vec4 s = vec4(0);
        for (int i = 0; i < 4; i++) { const vec4 q = palace(((p + (vec2(i & 1, i >> 1) - 0.5) * 0.5 - vec2(x, foot)) / (S * big)) + vec2(0, k < 3 ? -26 : 8), k < 3 ? vec3(0.95, 0.89, 0.91) : vec3(0.985, 0.915, 0.880), k == 4 ? vec3(0.66, 0.80, 0.80) : vec3(0.93, 0.68, 0.62)); s += vec4(q.rgb * q.a, q.a) * 0.25; }
        if (s.a > 0.0) c = mix(c, mix(s.rgb / s.a, c, k < 3 ? 0.62 : 0.22 + 0.4 * smoothstep(foot - 90.0 * S, foot, p.y)), s.a);
    }
    return c + grain(p);
}
void main() {
    vec2 p = gl_FragCoord.xy; vec3 col; bool plain = pc.a.x > 0.5;
    // a piece of the picture for a file, starting at pixel pc.a.yz, with pc.a.w pixels to a cell each way
    if (plain) { near = pc.a.w > 1.5 ? 1.0 : 0.0; col = shade((p + pc.a.yz) / pc.a.w + vec2(g.reg[0].xy), 0); }
    else {
        vec2 c = (p - g.cv.yz) / g.cv.x, e = vec2(g.reg[0].zw - g.reg[0].xy) / Z, q = (p - g.pv.yz) / g.pv.x, pe = vec2(g.reg[1].zw - g.reg[1].xy) / Z;
        col = pow(sky(p), vec3(2.2)); float f = pe.x / 512.0; vec2 d = max(abs(c - e * 0.5 - vec2(10.0, 14.0) * 1.2 * f) - e * 0.5, 0.0); col *= 1.0 - 0.55 * exp(-length(d) / (26.0 * f)); if (g.light.w < 0.5) col *= vec3(0.16, 0.10, 0.34);
        if (all(greaterThanEqual(c, vec2(0))) && all(lessThan(c, e))) col = area(c * Z + vec2(g.reg[0].xy), 0, Z / g.cv.x);
        if (all(greaterThanEqual(q, vec2(0))) && all(lessThan(q, pe))) col = area(q * Z + vec2(g.reg[1].xy), 1, Z / g.pv.x);
    }
    o = vec4(encode(col), 1.0); o.rgb += (hash2(ivec2(p)) - 0.5) / 255.0;
}

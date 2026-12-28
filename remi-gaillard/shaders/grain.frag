#version 450
// The skin of concrete, asphalt and roughcast plaster, 1.28 m of each, drawn once when the game starts. Real sizes: a grain of sand is one texel, the stones
// in asphalt are 5 to 12 mm. Every pattern repeats at the edge. Out: slope xy, how light or dark, height
layout(push_constant) uniform P { vec4 k; } pc;      // which one, texels along an edge
layout(location = 0) out vec4 o;
uint pcg(uint v) { uint s = v * 747796405u + 2891336453u; uint w = ((s >> ((s >> 28u) + 4u)) ^ s) * 277803737u; return (w >> 22u) ^ w; }
float hs(ivec2 c, int per, uint seed) { c = ((c % per) + per) % per; return float(pcg(uint(c.x) * 73856093u ^ uint(c.y) * 19349663u ^ seed * 83492791u)) / 4294967296.0; }
float ns(vec2 u, int per, uint seed) { vec2 p = u * float(per), f = fract(p); ivec2 i = ivec2(floor(p)); f = f * f * (3.0 - 2.0 * f); return mix(mix(hs(i, per, seed), hs(i + ivec2(1, 0), per, seed), f.x), mix(hs(i + ivec2(0, 1), per, seed), hs(i + ivec2(1, 1), per, seed), f.x), f.y); }
// stones: x distance to the middle, y how far in from the gap to the next, z w two numbers of its own
vec4 st(vec2 u, int per, uint seed) {
    vec2 p = u * float(per); ivec2 i = ivec2(floor(p)); float a = 9.0, b = 9.0; ivec2 id = i; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { ivec2 c = i + ivec2(x, y); vec2 q = vec2(c) + 0.12 + 0.76 * vec2(hs(c, per, seed), hs(c, per, seed + 1u)) - p; float d = length(q); if (d < a) { b = a; a = d; id = c; } else b = min(b, d); }
    return vec4(a, b - a, hs(id, per, seed + 2u), hs(id, per, seed + 3u));
}
vec2 skin(vec2 u) {      // height, tone
    int m = int(pc.k.x + 0.5);
    if (m == 0) {      // concrete: cement and sand, stones of the mix where the skin has worn off, and small holes where air was
        float worn = smoothstep(0.42, 0.68, ns(u, 5, 1u) * 0.6 + ns(u, 13, 2u) * 0.4), cloud = ns(u, 23, 3u) * 0.5 + ns(u, 61, 4u) * 0.3 + ns(u, 147, 5u) * 0.2, fine = ns(u, 340, 6u); vec4 s = st(u, 300, 7u), g = st(u, 104, 11u), h = st(u, 64, 15u);
        float hi = 0.45 + 0.30 * (cloud - 0.5) + 0.34 * (fine - 0.5) + 0.20 * (s.z - 0.5) * smoothstep(0.0, 0.3, s.y), t = 0.50 + 0.42 * (cloud - 0.5) + 0.40 * (s.z - 0.5) + 0.30 * (fine - 0.5);
        float on = step(0.50, g.w) * smoothstep(0.06, 0.24, g.y) * worn; t = mix(t, 0.20 + 0.62 * g.z + 0.16 * (fine - 0.5), on * 0.62); hi += on * 0.10; float r = 0.05 + 0.22 * h.z * h.z, pit = step(0.66, h.w) * smoothstep(r, r * 0.55, h.x + 0.10 * (fine - 0.5)); return vec2(hi - 0.55 * pit, mix(t, 0.10, pit * 0.75));
    }
    if (m == 1) {      // asphalt: broken stones of every grey, packed close, black between them
        vec4 a = st(u, 118, 21u), b = st(u, 236, 25u); float fine = ns(u, 410, 29u), big = ns(u, 9, 30u) * 0.6 + ns(u, 27, 31u) * 0.4, A = step(0.36, a.w) * smoothstep(0.05, 0.30, a.y), B = step(0.22, b.w) * smoothstep(0.04, 0.34, b.y) * 0.62;
        float hA = A * (0.55 + 0.40 * a.z), hB = B * (0.55 + 0.40 * b.z), hi = max(hA, hB) + 0.10 * (fine - 0.5), t = 0.13 + 0.10 * fine; if (hA > hB) t = mix(t, 0.24 + 0.62 * a.z * a.z + 0.14 * (fine - 0.5), smoothstep(0.1, 0.5, hA)); else t = mix(t, 0.22 + 0.44 * b.z * b.z + 0.10 * (fine - 0.5), smoothstep(0.05, 0.3, hB)); return vec2(hi, t * (0.82 + 0.36 * big));
    }
    // roughcast: lime and coarse sand thrown at the wall
    vec4 a = st(u, 190, 41u), b = st(u, 360, 45u); float big = ns(u, 17, 49u) * 0.5 + ns(u, 47, 50u) * 0.5, fine = ns(u, 440, 51u), hA = step(0.30, a.w) * smoothstep(0.0, 0.42, a.y) * (0.35 + 0.65 * a.z), hB = smoothstep(0.0, 0.40, b.y) * (0.10 + 0.40 * b.z), hi = max(hA, hB) * 0.8 + 0.16 * big; return vec2(hi, 0.34 + 0.24 * hi + 0.16 * (b.z - 0.5) + 0.16 * (big - 0.5) + 0.14 * (fine - 0.5));
}
void main() {
    vec2 u = gl_FragCoord.xy / pc.k.y; float e = 1.0 / pc.k.y; vec2 h = skin(u), n = vec2(h.x - skin(u + vec2(e, 0.0)).x, h.x - skin(u + vec2(0.0, e)).x); o = vec4(clamp(n * 0.9, -0.5, 0.5) + 0.5, clamp(h.y, 0.0, 1.0), clamp(h.x, 0.0, 1.0));
}

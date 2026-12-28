// what the houses, the painted court, the clay and the streets are made of. Patterns sit in the world, so no two walls look the same.
// P: place, n: normal, uv: meters on the thing itself, q: meters on the wall (along, up), f: size of a pixel in q
float tkeep(vec2 fw, float freq) { return clamp(1.5 - max(fw.x, fw.y) * freq * 1.6, 0.0, 1.0); }
float box2(vec2 p, vec2 h) { vec2 q = abs(p) - h; return max(q.x, q.y); }

// ---- the concrete court in the favela: every few years somebody painted it again, and never all of it
float courtLines(vec2 p, float f) {
    const vec2 H = vec2(7.0, 12.0); float l = arect(p, H, 0.045, f), g = H.y - abs(p.y); l = max(l, abs(p.x) < H.x ? aline(p.y, 0.045, f) : 0.0);
    l = max(l, g > 0.0 ? aline(length(vec2(max(abs(p.x) - 1.5, 0.0), g)) - 4.6, 0.045, f) : 0.0); return max(l, aline(length(p) - 2.3, 0.045, f));
}
float cracks(vec2 p, float f) {      // the borders between plates about 1.6 m wide
    vec2 q = p / 1.6, id = floor(q); float a = 9.0, b = 9.0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 c = id + vec2(x, y); float d = length(c + vec2(h21(c + 13.5), h21(c + 57.5)) - q); if (d < a) { b = a; a = d; } else b = min(b, d); } float w = 0.006 + f * 0.7; return smoothstep(w, 0.0, (b - a) * 0.8) * min(1.0, 0.012 / w);
}
void court(vec2 p, float f, vec2 fw, inout Surf s) {
    const vec3 GREEN = vec3(0.37, 0.43, 0.36), BLUE = vec3(0.13, 0.34, 0.51), YELLOW = vec3(0.77, 0.59, 0.22), WHITE = vec3(0.86, 0.86, 0.81), BARE = vec3(0.47, 0.465, 0.44); float g = 12.0 - abs(p.y), r = length(p);
    float big = fbm(p * 0.55 + 3.0), mid = fbm(p * 1.7 + 21.0), fine = vnoise(p * 11.0) * 0.6 + vnoise(p * 27.0) * 0.4, k2 = tkeep(fw, 11.0), wear = big * 0.45 + mid * 0.35 + mix(0.5, fine, k2) * 0.20, e = 0.02 + f * 0.6;
    bool in_ = abs(p.x) < 7.0 && g > 0.0; vec3 c = mix(BARE * 0.80, GREEN * 0.92, 0.45);
    if (in_) {
        c = GREEN * (0.90 + 0.25 * big); float old = smoothstep(0.545 - e, 0.545 + e, fbm(p * 0.8 + 60.0) * 0.7 + mix(0.5, fine, k2) * 0.3) * smoothstep(3.6, 4.4, abs(p.x) + 0.8 * big); c = mix(c, YELLOW * 0.86, old * 0.85);      // yellow from the last time, along the sides
        if (length(vec2(max(abs(p.x) - 1.5, 0.0), g)) < 4.6) c = BLUE * (0.88 + 0.30 * mid); if (r < 2.3) c = YELLOW * (0.88 + 0.22 * mid);
        c = mix(c, BLUE * 0.9, 0.55 * arect(p, vec2(4.5, 9.0), 0.03, f) * step(0.42, mid));      // volleyball, long ago
    }
    float line = courtLines(p, f); c = mix(c, WHITE, line * (1.0 - 0.75 * smoothstep(0.50, 0.60, wear))); float chip = smoothstep(0.575 - e, 0.575 + e, wear + 0.05 * smoothstep(5.0, 0.0, r)); c = mix(c, BARE * (0.86 + 0.24 * mix(0.5, fine, k2)), chip * 0.9);
    vec2 j = 0.5 - abs(fract(p / vec2(3.5, 4.0) + vec2(0.5, 0.0)) - 0.5); float gap = max(aline(j.x * 3.5, 0.008, f), aline(j.y * 4.0, 0.008, f)); c *= 1.0 - 0.6 * gap - 0.45 * cracks(p + 0.10 * vec2(vnoise(p * 5.0), vnoise(p * 5.0 + 40.0)), f) * smoothstep(0.50, 0.60, big);
    c *= 0.74 + 0.36 * smoothstep(0.25, 0.65, fbm(p * 0.35 + 71.0)); c *= 1.0 + (vnoise(p * 95.0) - 0.5) * 0.30 * tkeep(fw, 95.0); s.alb = lin(c); s.rough = mix(0.52, 0.85, chip); s.spec = 0.8;
}

// ---- red clay, and the lines of a tennis court round the middle of uv
void clay(vec2 uv, vec2 g, float f, vec2 fw, inout Surf s) {
    vec2 a = abs(uv); float l = arect(uv, vec2(11.885, 5.485), 0.04, f); l = max(l, a.x < 11.885 ? aline(a.y - 4.115, 0.035, f) : 0.0); l = max(l, a.y < 4.115 ? aline(a.x - 6.40, 0.035, f) : 0.0); l = max(l, a.x < 6.40 ? aline(uv.y, 0.035, f) : 0.0);
    s.alb *= 0.84 + 0.30 * fbm(g * 0.5) + 0.10 * (vnoise(vec2(g.x * 0.6, g.y * 7.0)) - 0.5); s.alb *= 1.0 + (vnoise(g * 70.0) - 0.5) * 0.30 * tkeep(fw, 70.0); s.alb = mix(s.alb, vec3(0.72, 0.70, 0.66), l * 0.9); s.rough = 0.9; s.spec = 0.5;
}

// ---- walls
void blocks(vec2 q, vec2 f, inout Surf s) {      // hollow clay blocks laid in a hurry
    const vec2 B = vec2(0.27, 0.17); q.y += (vnoise(vec2(q.x * 0.9, floor(q.y / B.y) * 3.0)) - 0.5) * 0.012; vec2 c = q / B; float row = floor(c.y); c.x += mod(row, 2.0) * 0.5 + h01(uint(int(row) + 900)) * 0.22; vec2 e = (0.5 - abs(fract(c) - 0.5)) * B, id = floor(c); float a = h21(id + 0.5), b = h21(id + 77.5), k = tkeep(f, 6.0);
    vec3 br = s.alb * mix(1.0, 0.72 + 0.52 * a, 0.35 + 0.65 * k) * mix(vec3(1.0), vec3(1.05, 0.92, 0.84), b * 0.8); br *= 1.0 - 0.14 * tkeep(f, 45.0) * step(0.5, fract(q.y * 38.0)); br *= 1.0 + (vnoise(q * 40.0) - 0.5) * 0.25 * tkeep(f, 40.0);
    float w = 0.011 + 0.007 * vnoise(q * 13.0), l = max(aline(e.x, w, f.x), aline(e.y, w, f.y)); l = max(l, smoothstep(0.70, 0.78, vnoise(q * 6.0) * 0.6 + vnoise(q * 17.0) * 0.4) * 0.8 * k); s.alb = mix(br, vec3(0.30, 0.285, 0.25), l * 0.85);
    s.alb *= 0.70 + 0.52 * fbm(q * 0.42 + 5.0); s.alb *= 1.0 - 0.30 * smoothstep(0.58, 0.85, vnoise(vec2(q.x * 3.0, q.y * 0.35))); s.rough = 0.85; s.spec = 0.6;
}
void plaster(vec2 q, vec2 f, inout Surf s) {      // painted once, rained on ever since
    float big = fbm(q * 0.55), run = vnoise(vec2(q.x * 5.0, q.y * 0.40)) * 0.6 + vnoise(vec2(q.x * 13.0, q.y * 0.7)) * 0.4, m = fbm(q * 0.8 + 33.0) * 0.75 + vnoise(q * 8.0) * 0.25, e = 0.012 + max(f.x, f.y);
    s.alb *= 0.80 + 0.34 * big; s.alb = mix(s.alb, s.alb * vec3(0.52, 0.50, 0.46), smoothstep(0.56, 0.86, run) * 0.65); float off = smoothstep(0.655 - e, 0.655 + e, m); s.alb = mix(s.alb, vec3(0.27, 0.262, 0.24) * (0.75 + 0.5 * vnoise(q * 21.0)), off * 0.9);
    s.alb *= 1.0 + (vnoise(q * 60.0) - 0.5) * 0.14 * tkeep(f, 60.0); s.rough = 0.85; s.spec = 0.6;
}
void painted(vec2 q, vec2 f, inout Surf s) {      // the wall round the court: thick blue paint that comes off in flakes, and the marks of a thousand balls
    float m = fbm(q * vec2(0.9, 1.4) + 11.0) * 0.72 + vnoise(q * 9.0) * 0.20 + vnoise(q * 23.0) * 0.08 + 0.05 * smoothstep(0.35, 0.0, q.y), e = 0.008 + max(f.x, f.y) * 0.8, off = smoothstep(0.665 - e, 0.665 + e, m), under = smoothstep(0.685 - e, 0.685 + e, m);
    s.alb *= 0.82 + 0.34 * fbm(q * 0.7); vec3 c = mix(s.alb, vec3(0.50, 0.53, 0.51), off); s.alb = mix(c, vec3(0.30, 0.29, 0.265), under * 0.85); vec2 id = floor(q / 0.55), o = (vec2(h21(id + 3.5), h21(id + 91.5)) * 0.5 + 0.25) * 0.55; float d = length(q - id * 0.55 - o), r = 0.085 + 0.025 * h21(id + 7.5);
    s.alb *= 1.0 - 0.34 * step(0.55, h21(id + 40.5)) * smoothstep(r, r * 0.35, d) * smoothstep(0.35, 0.75, vnoise(q * 34.0)) * h21(id + 11.5) * tkeep(f, 12.0); s.alb *= 1.0 - 0.22 * smoothstep(0.62, 0.9, vnoise(vec2(q.x * 7.0, q.y * 0.6))); s.rough = 0.42 + 0.4 * off; s.spec = 0.8;
}

// ---- concrete
void poured(vec2 q, vec2 f, inout Surf s) {      // cast between boards: their edges, the holes of the ties, and what the rain has washed down since
    float big = fbm(q * 0.45 + 17.0), k = tkeep(f, 6.0), row = floor(q.y / 0.16), a = h01(uint(int(row) + 700 + 40 * int(floor(q.x / 2.4 + h01(uint(int(row) + 300)))))); s.alb *= 0.80 + 0.36 * big; s.alb *= mix(1.0, 0.92 + 0.15 * a, k); s.alb *= 1.0 - 0.22 * aline((0.5 - abs(fract(q.y / 0.16) - 0.5)) * 0.16, 0.004, f.y) * k;
    vec2 g = vec2(2.4, 1.92), c = (0.5 - abs(fract(q / g) - 0.5)) * g; s.alb *= 1.0 - 0.34 * max(aline(c.x, 0.007, f.x), aline(c.y, 0.007, f.y)); vec2 t = (fract(q / vec2(1.2, 0.96) + 0.5) - 0.5) * vec2(1.2, 0.96); float r = length(t - vec2(0.0)); s.alb *= 1.0 - 0.55 * smoothstep(0.020 + f.x, 0.014, r) * tkeep(f, 12.0);
    float run = vnoise(vec2(q.x * 3.6, q.y * 0.22)) * 0.6 + vnoise(vec2(q.x * 11.0, q.y * 0.5)) * 0.4; s.alb = mix(s.alb, s.alb * vec3(0.55, 0.54, 0.51), smoothstep(0.56, 0.84, run) * 0.6); s.alb *= 1.0 + (vnoise(q * 38.0) - 0.5) * 0.16 * tkeep(f, 38.0) + (vnoise(q * 110.0) - 0.5) * 0.14 * tkeep(f, 110.0); s.rough = 0.86; s.spec = 0.6;
}
const mat2 TURN = mat2(0.80, 0.60, -0.60, 0.80);
float rough5(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += vnoise(p) * a; p = TURN * p * 2.13 + 17.3; a *= 0.52; } return s / 0.985; }      // every layer turned, so that the squares it is made of never line up
float grains(vec2 p, float cell, float f, out float tone) {      // the stones and pores in the skin of it, one in a cell or none
    vec2 q = p / cell, id = floor(q); float r = h21(id + 0.5); vec2 o = vec2(h21(id + 31.5), h21(id + 77.5)) * 0.6 + 0.2; float w = f / cell; tone = h21(id + 9.5); return smoothstep(0.34 * r + 0.08 + w, 0.34 * r + 0.02 - w * 0.5, length((fract(q) - o) * vec2(1.0, 0.75 + 0.5 * tone))) * step(0.45, r) * clamp(1.6 - w * 2.6, 0.0, 1.0);
}
// a floor slab, power-troweled and then left outdoors: grey on grey, cement skin worn off where people ride, the stones showing through, hairline cracks,
// dirt in the saw cuts. Nothing on it has a clean edge
void slab(vec2 p, float up, vec2 f, vec3 P, inout Surf s) {
    float px = max(f.x, f.y), wide = rough5(p * 0.21 + 9.0), mid = rough5(p * 1.1 + 40.0), small = rough5(p * 7.0 + 3.0), k7 = tkeep(f, 14.0); vec3 base = mix(vec3(dot(s.alb, vec3(0.33))), s.alb, 0.75);
    vec2 c = (0.5 - abs(fract(p / 4.0 + 0.5) - 0.5)) * 4.0, id = floor(p / 4.0 + 0.5); float edge = min(c.x, c.y) + (small - 0.5) * 0.03, plate = h21(id + 5.5), top = step(0.98, up);
    base *= (0.86 + 0.22 * wide) * (0.94 + 0.10 * plate * top) * (0.87 + 0.26 * mid) * (1.0 + (small - 0.5) * 0.22 * k7);
    float worn = smoothstep(0.50, 0.66, wide * 0.55 + mid * 0.45); base = mix(base, base * vec3(1.09, 1.07, 1.03), worn);
    float t, u, g1 = grains(p, 0.021, px, t), g2 = grains(TURN * p + 4.7, 0.0075, px, u); base = mix(base, base * mix(vec3(0.62, 0.60, 0.58), vec3(1.30, 1.27, 1.20), t), g1 * (0.25 + 0.50 * worn)); base = mix(base, base * mix(0.45, 1.25, u), g2 * 0.50);
    base *= 1.0 + (vnoise(p * 210.0) - 0.5) * 0.24 * tkeep(f, 210.0) + (vnoise(TURN * p * 83.0) - 0.5) * 0.16 * tkeep(f, 83.0);
    float stain = smoothstep(0.56, 0.74, rough5(p * 0.55 + 90.0)); base *= 1.0 - 0.17 * stain; base *= 1.0 - 0.16 * smoothstep(0.62, 0.70, rough5(p * 1.7 + 170.0)) * smoothstep(0.35, 0.65, small);      // where water stood
    vec2 q = p * 0.34 + (vec2(rough5(p * 0.9), rough5(p * 0.9 + 50.0)) - 0.5) * 0.55 + (vec2(vnoise(p * 9.0), vnoise(p * 9.0 + 7.0)) - 0.5) * 0.028; float r = abs(vnoise(q) - 0.5), grad = max(length(vec2(vnoise(q + vec2(0.02, 0.0)) - vnoise(q - vec2(0.02, 0.0)), vnoise(q + vec2(0.0, 0.02)) - vnoise(q - vec2(0.0, 0.02)))) * 25.0 * 0.34, 0.12), d = r / grad, w = 0.0016 + 0.0028 * mid, cr = smoothstep(w + px, w * 0.3, d) * min(1.0, w * 2.2 / px) * smoothstep(0.47, 0.60, rough5(p * 0.27 + 130.0)); base *= 1.0 - 0.68 * cr;
    float cut = top * max(aline(c.x, 0.0045, px), aline(c.y, 0.0045, px)); base *= 1.0 - 0.72 * cut; base *= 1.0 - 0.20 * top * smoothstep(0.16, 0.0, edge) * (0.4 + 0.6 * mid);
    for (int i = 0; i < 3; i++) { float a = 0.4 + float(i) * 1.27; vec2 m = vec2(p.x * cos(a) + p.y * sin(a), p.y * cos(a) - p.x * sin(a)); m.y += 0.9 * vnoise(p * 0.45 + float(i) * 9.0); float y = floor(m.y / 1.3), x = m.x / 2.6 + h01(uint(int(y) + 90 + i * 50)) * 3.0; float on_ = step(0.74, h21(vec2(floor(x), y) + 0.5)) * smoothstep(0.0, 0.3, fract(x)) * smoothstep(1.0, 0.6, fract(x)); base *= 1.0 - 0.20 * on_ * smoothstep(0.022 + px, 0.006, abs(fract(m.y / 1.3) * 1.3 - 0.6)) * smoothstep(0.30, 0.70, vnoise(m * vec2(5.0, 90.0)) * 0.5 + small * 0.5); }      // wheels
    s.alb = base; s.rough = 0.80 - 0.16 * worn * (1.0 - g1) + 0.10 * stain; s.spec = 0.55; float kn = tkeep(f, 40.0);
    if (kn > 0.0) { vec2 e = vec2(0.004, 0.0); float h0 = vnoise(p * 55.0) + 0.6 * vnoise(p * 130.0), hx = vnoise((p + e.xy) * 55.0) + 0.6 * vnoise((p + e.xy) * 130.0), hy = vnoise((p + e.yx) * 55.0) + 0.6 * vnoise((p + e.yx) * 130.0); vec2 b = vec2(h0 - hx, h0 - hy) * 0.20 * kn; if (up > 0.7) s.n = normalize(s.n + vec3(b.x, 0.0, b.y)); }
}
// what the rain does to it: darker and shiny, and in the hollows it stands. Drops make rings
vec2 rings(vec2 p, float t) {
    vec2 n = vec2(0.0); for (int i = 0; i < 2; i++) { vec2 q = p / 0.23 + float(i) * 7.31, id = floor(q); float ph = t * 1.15 + h21(id + float(i) * 40.0 + 0.5), k = fract(ph), turn = floor(ph); vec2 o = vec2(h21(id + turn * 3.0 + 11.5), h21(id + turn * 5.0 + 71.5)) * 0.5 + 0.25, d = fract(q) - o; float l = length(d), r = k * 0.42; n += d / max(l, 1e-3) * sin((l - r) * 60.0) * smoothstep(0.09, 0.0, abs(l - r)) * (1.0 - k) * (1.0 - k); } return n;
}
void wetted(vec2 p, float up, vec2 f, vec3 P, float amount, inout Surf s) {
    float in_ = open_(P) * amount * smoothstep(0.5, 0.9, up); if (in_ <= 0.0) return; float px = max(f.x, f.y), lvl = vnoise((p + 1.3 * vec2(vnoise(p * 0.55 + 3.0), vnoise(p * 0.55 + 70.0))) * 0.42 + 200.0) * 0.62 + vnoise(TURN * p * 1.05 + 40.0) * 0.26 + vnoise(p * 3.1) * 0.08 + vnoise(TURN * p * 11.0) * 0.04 + 0.012 * tkeep(f, 40.0) * vnoise(p * 40.0), pool = smoothstep(0.585, 0.597 + px * 0.5, lvl) * step(0.985, up) * step(P.y, 0.02) * smoothstep(0.6, 0.95, in_), damp = in_ * (0.72 + 0.28 * smoothstep(0.40, 0.56, lvl));
    s.alb *= mix(1.0, 0.50, damp); s.rough = mix(s.rough, 0.34 - 0.10 * smoothstep(0.45, 0.56, lvl), damp); s.spec = mix(s.spec, 1.0, damp); if (pool <= 0.0) return;
    vec2 r = rings(p, U.cam.w) * tkeep(f, 9.0) * 0.10 + (vec2(vnoise(p * 3.0 + U.cam.w * 0.7), vnoise(p * 3.0 - U.cam.w * 0.6 + 9.0)) - 0.5) * 0.010; s.alb *= mix(1.0, 0.45, pool); s.rough = mix(s.rough, 0.045, pool); s.spec = mix(s.spec, 0.6, pool); s.n = normalize(mix(s.n, vec3(r.x, 1.0, r.y), pool));
    vec3 V = normalize(U.cam.xyz - P), n = normalize(vec3(r.x, 1.0, r.y)), R = reflect(-V, n); R.y = max(R.y, 0.02); float F = 0.05 + 0.95 * pow(1.0 - clamp(dot(V, n), 0.0, 1.0), 2.6), seen = open_(P + R * (6.0 / R.y)); s.alb = mix(s.alb, mix(vec3(0.085, 0.083, 0.078), vec3(0.62, 0.66, 0.70), seen * smoothstep(0.02, 0.16, R.y)), pool * F);      // the sky in it, or the dark underside of the road
}

// ---- roofs
void zinc(vec2 uv, vec2 fw, vec3 T, vec3 P, inout Surf s) {
    float k = tkeep(fw, 5.0), a = uv.x * 41.9; s.n = normalize(s.n + T * cos(a) * 0.60 * k); s.alb *= 1.0 - 0.30 * k * smoothstep(0.2, -1.0, sin(a)); vec2 g = P.xz; float rust = smoothstep(0.52, 0.74, fbm(g * 0.8 + 50.0) * 0.6 + vnoise(vec2(uv.x * 6.0, uv.y * 0.5)) * 0.4) * step(0.07, s.alb.g); s.alb = mix(s.alb, vec3(0.16, 0.070, 0.030) * (0.7 + 0.6 * vnoise(g * 9.0)), rust * 0.75);
    s.alb *= 1.0 - 0.5 * aline((0.5 - abs(fract(uv.y / 1.9) - 0.5)) * 1.9, 0.012, fw.y); s.alb *= 0.84 + 0.3 * fbm(g * 0.5); s.rough = 0.42 + 0.35 * rust;
}
void tiles(vec2 uv, vec2 fw, vec3 P, inout Surf s) {
    vec2 c = uv / vec2(0.24, 0.32); c.x += mod(floor(c.y), 2.0) * 0.5; float k = tkeep(fw, 3.0), a = h21(c); s.alb *= mix(1.0, (0.78 + 0.44 * a) * (0.72 + 0.40 * smoothstep(0.0, 0.35, fract(c.y))) * (1.0 - 0.25 * aline(0.5 - abs(fract(c.x) - 0.5), 0.05, fw.x / 0.24)), k); s.alb *= 0.78 + 0.42 * fbm(P.xz * 0.45 + P.y * 0.3); s.rough = 0.75; s.spec = 0.7;
}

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
void slab(vec2 p, float up, vec2 f, inout Surf s) {      // troweled smooth, ridden on for twenty years: saw cuts, cracks, stains, wheel and rubber marks
    float px = max(f.x, f.y), big = fbm(p * 0.32 + 9.0), mid = fbm(p * 1.3 + 40.0); s.alb *= 0.76 + 0.44 * big; s.alb *= 0.93 + 0.14 * mid; vec2 c = (0.5 - abs(fract(p / 4.0 + 0.5) - 0.5)) * 4.0, id = floor(p / 4.0 + 0.5); s.alb *= 0.93 + 0.13 * h21(id + 5.5);
    float cut = up > 0.98 ? max(aline(c.x, 0.006, px), aline(c.y, 0.006, px)) : 0.0; s.alb *= 1.0 - 0.60 * cut; s.alb *= 1.0 - 0.55 * cracks(p * 0.62 + 0.10 * vec2(vnoise(p * 4.0), vnoise(p * 4.0 + 40.0)), px) * smoothstep(0.52, 0.62, big);
    float mark = 0.0; for (int i = 0; i < 2; i++) { float a = 0.5 + float(i) * 1.9; vec2 q = vec2(p.x * cos(a) + p.y * sin(a), p.y * cos(a) - p.x * sin(a)) + 0.5 * vec2(0.0, vnoise(p * 0.7 + float(i) * 9.0)); float y = floor(q.y / 0.55), on_ = step(0.72, h21(vec2(floor(q.x / 1.7 + h01(uint(int(y) + 90)) * 3.0), y) + 0.5)); mark = max(mark, on_ * aline(fract(q.y / 0.55) * 0.55 - 0.27, 0.014, px) * vnoise(q * vec2(3.0, 40.0))); }
    s.alb *= 1.0 - 0.45 * mark; s.alb *= 1.0 - 0.38 * smoothstep(0.60, 0.72, fbm(p * 0.75 + 90.0)); s.alb *= 1.0 + (vnoise(p * 60.0) - 0.5) * 0.13 * tkeep(f, 60.0) + (vnoise(p * 150.0) - 0.5) * 0.13 * tkeep(f, 150.0); s.rough = mix(0.50, 0.74, mid); s.spec = 0.8;
}

// ---- roofs
void zinc(vec2 uv, vec2 fw, vec3 T, vec3 P, inout Surf s) {
    float k = tkeep(fw, 5.0), a = uv.x * 41.9; s.n = normalize(s.n + T * cos(a) * 0.60 * k); s.alb *= 1.0 - 0.30 * k * smoothstep(0.2, -1.0, sin(a)); vec2 g = P.xz; float rust = smoothstep(0.52, 0.74, fbm(g * 0.8 + 50.0) * 0.6 + vnoise(vec2(uv.x * 6.0, uv.y * 0.5)) * 0.4) * step(0.07, s.alb.g); s.alb = mix(s.alb, vec3(0.16, 0.070, 0.030) * (0.7 + 0.6 * vnoise(g * 9.0)), rust * 0.75);
    s.alb *= 1.0 - 0.5 * aline((0.5 - abs(fract(uv.y / 1.9) - 0.5)) * 1.9, 0.012, fw.y); s.alb *= 0.84 + 0.3 * fbm(g * 0.5); s.rough = 0.42 + 0.35 * rust;
}
void tiles(vec2 uv, vec2 fw, vec3 P, inout Surf s) {
    vec2 c = uv / vec2(0.24, 0.32); c.x += mod(floor(c.y), 2.0) * 0.5; float k = tkeep(fw, 3.0), a = h21(c); s.alb *= mix(1.0, (0.78 + 0.44 * a) * (0.72 + 0.40 * smoothstep(0.0, 0.35, fract(c.y))) * (1.0 - 0.25 * aline(0.5 - abs(fract(c.x) - 0.5), 0.05, fw.x / 0.24)), k); s.alb *= 0.78 + 0.42 * fbm(P.xz * 0.45 + P.y * 0.3); s.rough = 0.75; s.spec = 0.7;
}

// what the houses, the painted court, the clay and the streets are made of. Patterns sit in the world, so no two walls look the same.
// P: place, n: normal, uv: meters on the thing itself, q: meters on the wall (along, up), f: size of a pixel in q
float tkeep(vec2 fw, float freq) { return clamp(1.5 - max(fw.x, fw.y) * freq * 1.6, 0.0, 1.0); }
float box2(vec2 p, vec2 h) { vec2 q = abs(p) - h; return max(q.x, q.y); }

// ---- the concrete court in the favela: every few years somebody painted it again, and never all of it
float courtLines(vec2 p, float f) {
    const vec2 H = vec2(7.0, 12.0); float l = arect(p, H, 0.045, f), g = H.y - abs(p.y); l = max(l, abs(p.x) < H.x ? aline(p.y, 0.045, f) : 0.0);
    l = max(l, g > 0.0 ? aline(length(vec2(max(abs(p.x) - 1.5, 0.0), g)) - 4.6, 0.045, f) : 0.0); return max(l, aline(length(p) - 2.3, 0.045, f));
}
// ---- the skin of things, from grain.frag: 0 concrete, 1 asphalt, 2 roughcast. Two samples, one turned, taking turns in patches so that nobody sees it repeat.
// x how light, y height, zw which way it slopes
layout(set = 0, binding = 13) uniform sampler2DArray grainT;
layout(set = 0, binding = 12) uniform sampler2D mirror;      // the level upside down, for the wet floor of the underpass
const mat2 TURN = mat2(0.80, 0.60, -0.60, 0.80);
vec4 skinAt(vec2 q, float kind) { vec4 a = texture(grainT, vec3(q / 1.28, kind)), b = texture(grainT, vec3(TURN * q / 1.51 + 0.37, kind)); float k = smoothstep(0.36, 0.64, vnoise(q * 1.1 + kind * 7.0)); return vec4(mix(a.zw, b.zw, k), mix(a.xy - 0.5, (b.xy - 0.5) * TURN, k)); }
void slope(inout Surf s, vec2 d) { vec3 n = s.n; bool flat_ = abs(n.y) > 0.7; vec3 T = flat_ ? vec3(1.0, 0.0, 0.0) : normalize(vec3(-n.z, 0.0, n.x)), B = flat_ ? vec3(0.0, 0.0, 1.0) : vec3(0.0, 1.0, 0.0); s.n = normalize(n + T * d.x + B * d.y); }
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
    vec2 j = 0.5 - abs(fract(p / vec2(3.5, 4.0) + vec2(0.5, 0.0)) - 0.5); float gap = max(aline(j.x * 3.5, 0.008, f), aline(j.y * 4.0, 0.008, f)); c *= 1.0 - 0.45 * gap; vec4 sk = skinAt(p, 0.0);
    c *= 0.74 + 0.36 * smoothstep(0.25, 0.65, fbm(p * 0.35 + 71.0)); s.alb = lin(c) * mix(1.0, 0.25 + 1.5 * sk.x, 0.45 + 0.55 * chip); s.rough = mix(0.52, 0.88, chip); s.spec = 0.8; slope(s, sk.zw * mix(0.45, 0.9, chip));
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
    vec4 sk = skinAt(q, 2.0); s.alb *= mix(1.0, sk.x * 2.0, 0.45); slope(s, sk.zw * 0.45); s.rough = 0.85; s.spec = 0.6;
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
    float run = vnoise(vec2(q.x * 3.6, q.y * 0.22)) * 0.6 + vnoise(vec2(q.x * 11.0, q.y * 0.5)) * 0.4; s.alb = mix(s.alb, s.alb * vec3(0.55, 0.54, 0.51), smoothstep(0.56, 0.84, run) * 0.6); vec4 sk = skinAt(q, 0.0); s.alb *= 0.35 + 1.3 * sk.x; slope(s, sk.zw * 0.7); s.rough = 0.86; s.spec = 0.6;
}
float rough5(vec2 p) { float s = 0.0, a = 0.5; for (int i = 0; i < 5; i++) { s += vnoise(p) * a; p = TURN * p * 2.13 + 17.3; a *= 0.52; } return s / 0.985; }      // every layer turned, so that the squares it is made of never line up
float grains(vec2 p, float cell, float f, out float tone) {      // the stones and pores in the skin of it, one in a cell or none
    vec2 q = p / cell, id = floor(q); float r = h21(id + 0.5); vec2 o = vec2(h21(id + 31.5), h21(id + 77.5)) * 0.6 + 0.2; float w = f / cell; tone = h21(id + 9.5); return smoothstep(0.34 * r + 0.08 + w, 0.34 * r + 0.02 - w * 0.5, length((fract(q) - o) * vec2(1.0, 0.75 + 0.5 * tone))) * step(0.45, r) * clamp(1.6 - w * 2.6, 0.0, 1.0);
}
// a floor slab, power-troweled and then left outdoors: grey on grey, cement skin worn off where people ride, the stones showing through.
// Nothing is drawn on it, no crack and no line but where two pours meet
void slab(vec2 p, float up, vec2 f, vec3 P, inout Surf s) {
    float px = max(f.x, f.y), wide = rough5(p * 0.21 + 9.0), mid = rough5(p * 1.1 + 40.0), small = rough5(p * 7.0 + 3.0), k7 = tkeep(f, 14.0); vec3 base = mix(vec3(dot(s.alb, vec3(0.33))), s.alb, 0.75);
    vec2 c = (0.5 - abs(fract(p / 4.0 + 0.5) - 0.5)) * 4.0, id = floor(p / 4.0 + 0.5); float edge = min(c.x, c.y) + (small - 0.5) * 0.03, plate = h21(id + 5.5), top = step(0.98, up);
    base *= (0.86 + 0.22 * wide) * (0.94 + 0.10 * plate * top) * (0.87 + 0.26 * mid) * (1.0 + (small - 0.5) * 0.22 * k7);
    float worn = smoothstep(0.50, 0.66, wide * 0.55 + mid * 0.45); base = mix(base, base * vec3(1.09, 1.07, 1.03), worn);
    vec4 sk = skinAt(p, 0.0), broad = skinAt(p * 0.19 + 5.0, 0.0); base *= (0.22 + 1.56 * sk.x) * (0.72 + 0.56 * broad.x);      // the grain itself, and the same once more five times as big, so that it is not smooth from further off either
    float stain = smoothstep(0.56, 0.74, rough5(p * 0.55 + 90.0)); base *= 1.0 - 0.17 * stain; base *= 1.0 - 0.16 * smoothstep(0.62, 0.70, rough5(p * 1.7 + 170.0)) * smoothstep(0.35, 0.65, small);      // where water stood
    float cut = top * max(aline(c.x + (small - 0.5) * 0.004, 0.004, px), aline(c.y + (small - 0.5) * 0.004, 0.004, px)); base *= 1.0 - 0.42 * cut * (0.5 + 0.5 * small); base *= 1.0 - 0.16 * top * smoothstep(0.20, 0.0, edge) * (0.4 + 0.6 * mid);      // where one pour ends and the next begins
    s.alb = base; s.rough = 0.82 - 0.10 * worn + 0.08 * stain; s.spec = 0.55; slope(s, sk.zw * 0.9);
}
// what the rain does to it: darker and shiny, and in the hollows it stands. Drops make rings
vec2 rings(vec2 p, float t) {
    vec2 n = vec2(0.0); for (int i = 0; i < 2; i++) { vec2 q = p / 0.23 + float(i) * 7.31, id = floor(q); float ph = t * 1.15 + h21(id + float(i) * 40.0 + 0.5), k = fract(ph), turn = floor(ph); vec2 o = vec2(h21(id + turn * 3.0 + 11.5), h21(id + turn * 5.0 + 71.5)) * 0.5 + 0.25, d = fract(q) - o; float l = length(d), r = k * 0.42; n += d / max(l, 1e-3) * sin((l - r) * 60.0) * smoothstep(0.09, 0.0, abs(l - r)) * (1.0 - k) * (1.0 - k); } return n;
}
void wetted(vec2 p, float up, vec2 f, vec3 P, float amount, inout Surf s) {
    float in_ = open_(P) * smoothstep(0.5, 0.9, up), x = abs(p.x), deep = min(x - 1.5, 12.2 - x) + (vnoise(p * 0.8 + 9.0) - 0.5) * 2.4, wet = P.y > 6.4 ? in_ : max(in_, (1.0 - smoothstep(0.0, 3.4, deep)) * 0.72 * smoothstep(0.5, 0.9, up)); wet *= amount; if (wet <= 0.0) return;      // carried in under the bridges too, by feet and wheels
    vec4 sk = skinAt(p, 0.0); float lvl = vnoise((p + 1.3 * vec2(vnoise(p * 0.55 + 3.0), vnoise(p * 0.55 + 70.0))) * 0.42 + 200.0) * 0.60 + vnoise(TURN * p * 1.05 + 40.0) * 0.28 + vnoise(p * 3.1) * 0.12;
    // the water fills the pores first, then only the highest grains stick out, and in the hollows it stands: one surface, no edge drawn round it
    float flat_ = step(0.985, up) * step(P.y, 0.02), fill = clamp((lvl - 0.44) * 5.5 + (0.5 - sk.y) * 0.9, 0.0, 1.0) * smoothstep(0.45, 0.95, wet) * mix(0.45, 1.0, flat_), pool = smoothstep(0.75, 1.0, fill) * flat_;
    s.alb *= mix(vec3(1.0), vec3(0.36, 0.35, 0.33), wet * (0.80 + 0.20 * fill)); s.rough = mix(s.rough, mix(0.36, 0.07, fill), wet); s.spec = mix(s.spec, 1.15, wet);
    vec2 r = rings(p, U.cam.w) * tkeep(f, 9.0) * 0.16 * in_ + (vec2(vnoise(p * 3.0 + U.cam.w * 0.7), vnoise(p * 3.0 - U.cam.w * 0.6 + 9.0)) - 0.5) * 0.012 + (vec2(vnoise(p * 14.0 + 3.0), vnoise(p * 14.0 + 50.0)) - 0.5) * 0.05 * (1.0 - pool), d = sk.zw * mix(0.75, 0.05, fill) + r * (0.3 + 0.7 * fill); vec3 up_ = normalize(mix(s.n, vec3(0.0, 1.0, 0.0), flat_)); s.n = normalize(mix(s.n, normalize(up_ + vec3(d.x, 0.0, d.y)), wet));
    if (flat_ < 0.5 || U.sh.w < -0.5) return;
    // what stands around, upside down (render.h draws it). The grain turns every bit of the surface a little another way, mostly up and down for the eye: that is what pulls lights into long streaks
    vec2 size = vec2(textureSize(mirror, 0)), F2 = normalize(U.camF.xz), hi = (U.fog.zw * 0.5 - 2.0) / size; vec3 V = normalize(U.cam.xyz - P); vec2 q = gl_FragCoord.xy * 0.5 / size, one = U.fog.zw * 0.5 / size; float far_ = dot(d, F2), side = dot(d, vec2(-F2.y, F2.x)), blur = mix(1.0, 0.10, fill), lod = mix(3.2, 0.3, fill);
    q += one * vec2(side * 0.9 * max(V.y, 0.15) / U.camR.w, far_ * 0.9 / U.camU.w); vec3 sum = vec3(0.0); float k = 0.0; for (int i = -3; i <= 3; i++) { float e = float(i) / 3.0, w = 1.0 - 0.75 * e * e; sum += w * textureLod(mirror, clamp(q + vec2(0.0, one.y * e * blur * 0.10 / U.camU.w), 1.0 / size, hi), lod).rgb; k += w; }
    MIR = vec4(sum / k, wet);
}
// ---- a window with somebody's curtains behind it. uv: meters on the pane. w: how far the curtains are drawn from the left and where the right one begins, in twentieths of a meter
void panes(vec2 uv, float w, vec2 fw, vec3 P, inout Surf s) {
    float l = mod(w, 64.0) / 20.0, r = floor(w / 64.0) / 20.0, wave = 0.018 * sin(uv.y * 2.3 + w), e = 0.006 + fw.x; vec3 cloth = s.alb, n = s.n, V = normalize(U.cam.xyz - P), I = -V;
    float a = uv.x + wave, in_ = max(1.0 - smoothstep(l - e, l + e, a), r > 0.01 ? smoothstep(r - e, r + e, a) : 0.0) * step(0.01, l + r), fold = uv.x * 62.0 + 2.6 * vnoise(vec2(uv.x * 9.0, uv.y * 0.5 + w)), k = tkeep(fw, 9.0);
    vec3 room = vec3(0.020, 0.019, 0.017) * (0.5 + 1.1 * smoothstep(0.0, 1.6, uv.y)); s.alb = mix(room, cloth * mix(0.62, 0.44 + 0.36 * sin(fold), k) * (0.75 + 0.25 * smoothstep(0.0, 1.2, uv.y)), in_); s.wrap = 0.5;
    vec2 c = floor(uv / vec2(0.36, 0.31)), t = (vec2(h21(c + w), h21(c + w + 50.0)) - 0.5) * 0.022 + (vec2(vnoise(uv * 5.0 + w), vnoise(uv * 5.0 + w + 30.0)) - 0.5) * 0.020; vec3 m = n; slope(s, t); m = s.n; vec3 R = reflect(I, m); s.rough = 0.04; s.spec = 1.5;      // old glass, every pane sits a little differently
    if (!hof()) return; vec3 far_ = vec3(R.x > 0.0 ? 17.0 : -17.0, 0.0, R.z > 0.0 ? 19.0 : -16.0), d = (far_ - P) / (abs(R) + 1e-3) * sign(far_ - P + 1e-4); float along = min(abs(far_.x - P.x) / max(abs(R.x), 1e-3), abs(far_.z - P.z) / max(abs(R.z), 1e-3)); vec3 h = P + R * along;      // the house across the yard, or the sky over it
    float top = h.z > 18.5 ? 3.0 : h.z > 5.0 ? 3.0 : 10.0; vec3 sky = mix(vec3(1.25, 1.30, 1.36), vec3(0.55, 0.75, 1.10), smoothstep(0.35, 0.65, fbm(R.xz / (R.y + 0.3) * 1.4))), house = vec3(0.30, 0.31, 0.29) * (R.x * U.sun.x + R.z * U.sun.z < 0.0 ? 1.15 : 0.55); vec2 g = fract(vec2(h.x + h.z, h.y - 1.7) / vec2(5.2, 2.75)); house = mix(house, vec3(0.05), step(0.30, g.x) * step(g.x, 0.72) * step(g.y, 0.6)); if (h.y < 0.0) house = vec3(0.09, 0.12, 0.05);
    MIR = vec4(mix(house, sky, smoothstep(top - 0.2, top + 0.2, h.y)), 1.0);
}

// ---- roofs
void zinc(vec2 uv, vec2 fw, vec3 T, vec3 P, inout Surf s) {
    float k = tkeep(fw, 5.0), a = uv.x * 41.9; s.n = normalize(s.n + T * cos(a) * 0.60 * k); s.alb *= 1.0 - 0.30 * k * smoothstep(0.2, -1.0, sin(a)); vec2 g = P.xz; float rust = smoothstep(0.52, 0.74, fbm(g * 0.8 + 50.0) * 0.6 + vnoise(vec2(uv.x * 6.0, uv.y * 0.5)) * 0.4) * step(0.07, s.alb.g); s.alb = mix(s.alb, vec3(0.16, 0.070, 0.030) * (0.7 + 0.6 * vnoise(g * 9.0)), rust * 0.75);
    s.alb *= 1.0 - 0.5 * aline((0.5 - abs(fract(uv.y / 1.9) - 0.5)) * 1.9, 0.012, fw.y); s.alb *= 0.84 + 0.3 * fbm(g * 0.5); s.rough = 0.42 + 0.35 * rust;
}
void tiles(vec2 uv, vec2 fw, vec3 T, vec3 P, inout Surf s) {      // every tile is bent, lies on the one below it and throws a shadow there
    vec2 c = uv / vec2(0.22, 0.33); float row = floor(c.y), y = fract(c.y), k = tkeep(fw, 4.0), a = h21(c), b = h21(c + 40.5); s.n = normalize(s.n + T * cos(c.x * 6.2831853) * 0.55 * k); s.alb *= mix(0.86, (0.70 + 0.46 * a) * (1.0 - 0.62 * smoothstep(0.86, 1.0, y)) * (1.0 - 0.45 * smoothstep(0.72, 1.0, -cos(c.x * 6.2831853) * 0.5 + 0.5)), k); s.alb = mix(s.alb, s.alb * vec3(0.72, 0.80, 0.82), step(0.86, b) * 0.7 * k);
    float old = rough5(P.xz * 0.5 + P.y * 0.35); s.alb *= 0.70 + 0.52 * old; s.alb = mix(s.alb, vec3(0.085, 0.080, 0.055), 0.45 * smoothstep(0.55, 0.75, rough5(uv * vec2(1.6, 0.6) + 20.0))); s.rough = 0.72; s.spec = 0.7;
}

//# module mats
// Surface materials collected from the games. Lighting, shadows and fog are left to the program: these only give the color,
// the relief, how rough and how metallic a point is, and the light it gives off.

const float PI = 3.14159265;

// ---- shared helpers
uint hashu(uvec3 v) { uint h = v.x * 0x27d4eb2du ^ v.y * 0x165667b1u ^ v.z * 0x9e3779b1u; h ^= h >> 15; h *= 0x85ebca6bu; h ^= h >> 13; h *= 0xc2b2ae35u; h ^= h >> 16; return h; }
float hi(ivec3 v) { return float(hashu(uvec3(v)) >> 8) / 16777216.0; }
float hc(vec2 c, int s) { return hi(ivec3(int(floor(c.x)), int(floor(c.y)), s)); }
float sat(float x) { return clamp(x, 0.0, 1.0); }
// a smooth step that also works with the edges the other way round
float ss(float a, float b, float x) { float t = clamp((x - a) / (b - a), 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
// flat coordinates on whichever side of the object this point is
vec2 face(vec3 q) { vec3 a = abs(gO); if (a.y > a.x && a.y > a.z) return q.xz; return a.x > a.z ? q.zy : q.xy; }

float n2(vec2 q, int sd) {
    vec2 i = floor(q), f = q - i; f = f * f * (3.0 - 2.0 * f);
    float a = hc(i, sd), b = hc(i + vec2(1.0, 0.0), sd), c = hc(i + vec2(0.0, 1.0), sd), d = hc(i + vec2(1.0, 1.0), sd);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}
float fr2(vec2 q, int sd) { return n2(q, sd) * 0.55 + n2(q * 2.07, sd + 1) * 0.28 + n2(q * 4.3, sd + 2) * 0.17; }
float fb2(vec2 q, int oct, int sd) { float r = 0.0, a = 0.5, n = 0.0; for (int i = 0; i < oct; i++) { r += a * n2(q, sd + i * 31); n += a; a *= 0.55; q *= 2.0; } return r / n; }
float v3(vec3 q, float sd) { return vnoise(q + sd * vec3(17.1, 9.7, 23.3)); }
float f3(vec3 q, int oct, float sd) { float r = 0.0, a = 0.5, n = 0.0; for (int i = 0; i < oct; i++) { r += a * v3(q, sd + float(i)); n += a; a *= 0.55; q *= 2.0; } return r / n; }
float wf(vec3 q) { return vnoise(q) * 0.5 + vnoise(q * 2.03 + 5.0) * 0.27 + vnoise(q * 4.1 + 9.0) * 0.15 + vnoise(q * 8.3) * 0.08; }
// nearest, second nearest and the cell's number, with the distances brought down to what they are in the flat
vec3 w3(vec3 q) { vec3 c = cells(q); return vec3(c.x * 0.82, c.y * 0.82, c.z); }
vec3 hue(float t) { return 0.5 + 0.5 * cos(6.2832 * (t + vec3(0.0, 0.33, 0.67))); }
float seg(vec2 q, vec2 a, vec2 b) { vec2 d = b - a; float t = clamp(dot(q - a, d) / dot(d, d), 0.0, 1.0); return length(q - a - d * t); }
// how much of x lies between lo and hi of its unit, with an edge w wide
float bar(float x, float lo, float hi_, float w) { float f = fract(x); return ss(lo - w, lo + w, f) * (1.0 - ss(hi_ - w, hi_ + w, f)); }
float edge2(vec2 f) { return min(min(f.x, 1.0 - f.x), min(f.y, 1.0 - f.y)); }

vec2 cpt(vec2 c, float jit, int s) { return vec2(0.5) + (vec2(hc(c, s), hc(c, s + 7)) - 0.5) * jit; }
// x: distance to the middle of the cell, y: to its edge, zw: the way to the middle. id: which cell
vec4 vor(vec2 q, float jit, int s, out vec2 id) {
    vec2 i = floor(q), f = q - i, mr = vec2(0.0), mg = vec2(0.0); float b = 1000.0, e = 9.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = vec2(float(x), float(y)); vec2 r = g + cpt(i + g, jit, s) - f; float l = dot(r, r); if (l < b) { b = l; mr = r; mg = g; } }
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { vec2 g = mg + vec2(float(x), float(y)); vec2 r = g + cpt(i + g, jit, s) - f; vec2 k = r - mr; if (dot(k, k) > 0.00001) e = min(e, dot(0.5 * (mr + r), normalize(k))); }
    id = i + mg; return vec4(sqrt(b), e, mr.x, mr.y);
}
void pebble(vec2 q, float prob, float rad, int s, vec3 c0, vec3 c1, inout vec3 col, inout float h) {
    vec2 id; vec4 v = vor(q, 0.8, s, id); if (hc(id, s + 3) > prob) return;
    float a = atan(v.w, v.z), R = rad * (0.55 + 0.6 * hc(id, s + 4)) * (1.0 + 0.13 * sin(a * 3.0 + hc(id, s) * 6.0) + 0.08 * sin(a * 5.0)), d = v.x / R;
    if (d >= 1.0) { col *= mix(0.55, 1.0, ss(1.0, 1.2, d)); return; }
    float k = sqrt(1.0 - d * d); col = mix(c0, c1, hc(id, s + 5)) * (0.75 + 0.35 * k) * (0.85 + 0.3 * n2(q * 6.0, s)); h = max(h, 0.5 + 0.5 * k);
}
// strokes laid on a jittered grid, many layers deep. x: how far along the stroke, y: across, z: its own number, w: how deep down
vec4 strokes(vec2 uv, int layers, float len0, float wid, int s) {
    for (int l = 0; l < layers; l++) {
        int s1 = s + l * 9; vec2 q = uv + vec2(hi(ivec3(l, 1, s)), hi(ivec3(l, 2, s))) * 40.0; vec2 i = floor(q), f = q - i; float best = -1.0; vec4 r = vec4(0.0);
        for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
            vec2 g = vec2(float(x), float(y)), k = i + g; vec2 d = f - g - vec2(hc(k, s1 + 1), hc(k, s1 + 2)); float an = hc(k, s1 + 3) * 2.0 * PI; vec2 dir = vec2(cos(an), sin(an));
            float ln = len0 * (0.6 + 0.7 * hc(k, s1 + 4)), t = dot(d, dir) / ln, ac = dot(d, vec2(-dir.y, dir.x)) - 0.12 * ln * t * t * (hc(k, s1 + 5) - 0.5) * 4.0;
            float w = wid * pow(max(sin(PI * clamp(t * 0.85 + 0.12, 0.0, 1.0)), 0.0), 0.7), pr = hc(k, s1 + 6);
            if (t > 0.0 && t < 1.0 && abs(ac) < w && pr > best) { best = pr; r = vec4(t, ac / w, hc(k, s1 + 8), float(l) / float(layers)); }
        }
        if (best >= 0.0) return r;
    }
    return vec4(0.0, 0.0, 0.0, 2.0);
}

// ---------------------------------------------------------------- stone and ground

//# node old_stone | Weathered stone | Stone and ground | wrap
//# about Blotchy old stone with small dark pits.
//# use surface
//# knob scale Scale 0.2 4 1
//# knob blotch Blotches 0 2 1
//# knob pits Pits 0 1 0.7
//# color tint Stone 0.62 0.58 0.50
//# out height number
//# out rough number
vec4 old_stone(vec3 p, float scale, float blotch, float pits, vec3 tint, out float height, out float rough) {
    vec3 q = p * scale; float t = wf(q * 7.0), k = ss(0.66, 0.78, vnoise(q * 46.0)) * pits;
    vec3 c = tint * (0.98 + 0.72 * (t - 0.5) * blotch); c = mix(c, c * 0.42, k);
    height = sat(0.15 + 0.7 * t - 0.3 * k); rough = 0.9;
    return vec4(max(c, vec3(0.0)), 1.0);
}

//# node asphalt | Asphalt | Stone and ground | breakit
//# about Close-up asphalt with pale stones set in dark tar.
//# use surface
//# knob scale Scale 0.05 1.5 0.3
//# knob stones Stones 0 1 0.85
//# knob wet Wetness 0 1 0
//# color tar Tar 0.040 0.040 0.042
//# color dark Dark_stones 0.10 0.098 0.095
//# color pale Pale_stones 0.30 0.285 0.265
//# out height number
//# out rough number
vec4 asphalt(vec3 p, float scale, float stones, float wet, vec3 tar, vec3 dark, vec3 pale, out float height, out float rough) {
    vec3 q = p * scale; vec3 wob = vec3(f3(q * 24.0, 2, 1.0), f3(q * 24.0, 2, 2.0), f3(q * 24.0, 2, 3.0)) * 0.38;
    vec3 w = w3(q * 95.0 + wob), s = w3(q * 199.5 + 5.0); float n = f3(q * 16.0, 5, 3.0);
    float st = ss(0.55, 0.25, w.x) * step(0.22, w.z), s2 = ss(0.6, 0.25, s.x) * step(0.4, s.z);
    float h = 0.30 + 0.35 * st * (0.5 + 0.5 * w.z) + 0.18 * s2 + 0.2 * f3(q * 180.0, 2, 8.0);
    vec3 c = mix(tar, mix(dark, pale, pow(fract(w.z * 7.7), 2.2)), st * stones);
    c = mix(c, vec3(0.13, 0.125, 0.12) * (0.6 + fract(s.z * 9.0)), s2 * 0.55 * (1.0 - st)); c *= 0.75 + 0.5 * n;
    float pool = wet * (1.0 - 0.6 * ss(0.4, 0.75, h));
    height = sat(h); rough = mix(mix(0.80, 0.92, n), 0.08, pool);
    return vec4(c * 1.12 * (1.0 - 0.45 * wet), 1.0);
}

//# node moor | Moorland | Stone and ground | dingle
//# about Pale grass and moss on flat parts, bare earth and rock where it is steep.
//# use surface
//# knob scale Scale 2 40 12
//# knob rocky Rocky 0 2 1
//# knob frost Frost 0 1 0
//# color moss Moss 0.30 0.34 0.20
//# color sward Pale_grass 0.60 0.55 0.40
//# color bracken Bracken 0.42 0.32 0.22
//# color heather Heather 0.24 0.21 0.19
//# color earth Earth 0.30 0.26 0.21
//# color rock Rock 0.45 0.44 0.42
//# out height number
//# out rough number
vec4 moor(vec3 p, float scale, float rocky, float frost, vec3 moss, vec3 sward, vec3 bracken, vec3 heather, vec3 earth, vec3 rock, out float height, out float rough) {
    vec3 q = p * scale; float slope = (1.0 - gN.y) * rocky;
    float a1 = vnoise(q * 0.045 + 3.0), a2 = vnoise(q * 0.21 + 7.0), a3 = vnoise(q * 1.1 + 3.0), a4 = vnoise(q * 4.3);
    vec3 c = mix(moss, sward, ss(0.3, 0.7, a2 * 0.7 + a3 * 0.3));
    c = mix(c, bracken, ss(0.55, 0.75, a1) * ss(0.05, 0.25, slope));
    c = mix(c, heather, ss(0.6, 0.8, a2 * 0.5 + a1 * 0.5) * 0.8);
    c = mix(c, earth, ss(0.3, 0.55, slope));
    float rk = ss(0.45, 0.7, slope + (a3 - 0.5) * 0.3); c = mix(c, rock * (0.8 + 0.3 * a3), rk);
    c *= 1.0 + (a4 - 0.5) * 0.3 + (a3 - 0.5) * 0.2;
    c = mix(c, vec3(0.70, 0.72, 0.76), frost * ss(0.85, 0.97, gN.y) * ss(0.55, 0.85, vnoise(q * 1.7 + 11.0)) * (0.6 + 0.4 * a4));
    height = sat(0.5 * a3 + 0.3 * a4 + 0.2 * rk); rough = mix(1.0, 0.85, rk);
    return vec4(c, 1.0);
}

//# node granite | Granite | Stone and ground | constructor
//# about Salt and pepper granite.
//# use surface
//# knob scale Scale 0.05 1.5 0.3
//# knob pale Pale_grains 0 1 0.14
//# knob dark Dark_grains 0 1 0.10
//# knob polish Polish 0 1 0
//# color tint Stone 0.58 0.56 0.54
//# color salt Pale_color 0.92 0.90 0.86
//# out height number
//# out rough number
vec4 granite(vec3 p, float scale, float pale, float dark, float polish, vec3 tint, vec3 salt, out float height, out float rough) {
    vec3 q = p * scale; float g = rnd3(floor(q * 300.0)), a = vnoise(q * 9.0), b = vnoise(q * 60.0);
    vec3 c = tint * (0.78 + 0.3 * a);
    if (g > 1.0 - pale) c = mix(c, salt, 0.6); else if (g < dark) c *= 0.45;
    c *= 0.9 + 0.12 * b;
    height = sat(0.35 * a + 0.4 * b + 0.25 * g) * (1.0 - polish); rough = mix(0.85, 0.08, polish);
    return vec4(c, 1.0);
}

//# node marble | Marble | Stone and ground | constructor
//# about White marble with soft gray veins.
//# use surface
//# knob scale Scale 0.1 3 0.6
//# knob width Vein_width 0.01 0.6 0.08
//# knob depth Vein_strength 0 1 0.6
//# knob swirl Swirl 0 10 4
//# color tint Stone 0.90 0.89 0.86
//# color vein Veins 0.50 0.52 0.55
//# out height number
//# out rough number
vec4 marble(vec3 p, float scale, float width, float depth, float swirl, vec3 tint, vec3 vein, out float height, out float rough) {
    vec3 q = p * scale * 7.0; float k = abs(sin(q.x * 1.3 + q.y * 0.7 + q.z * 0.5 + swirl * vnoise(q * 0.8)));
    float v = ss(width, 0.0, k) * depth; vec3 c = tint * (0.93 + 0.07 * vnoise(p * scale * 30.0));
    height = 0.5 - 0.1 * v; rough = 0.18 + 0.1 * v;
    return vec4(mix(c, vein, v), 1.0);
}

//# node flagstones | Mossy flagstones | Stone and ground | awalk
//# about Worn, uneven paving stones with moss in the gaps.
//# use surface
//# knob scale Scale 0.1 1.5 0.35
//# knob gap Gap_width 0.2 3 1
//# knob cracks Cracks 0 1 0.42
//# knob uneven Uneven_shapes 0 1 0.8
//# color dark Dark_stone 0.235 0.225 0.205
//# color pale Pale_stone 0.42 0.40 0.365
//# color dirt Dirt 0.085 0.070 0.050
//# color moss Moss 0.17 0.18 0.055
//# out height number
//# out rough number
vec4 flagstones(vec3 p, float scale, float gap, float cracks, float uneven, vec3 dark, vec3 pale, vec3 dirt, vec3 moss, out float height, out float rough) {
    vec2 uv = face(p) * scale, id, id2; float fine = fb2(uv * 64.0, 3, 932);
    vec2 q = uv + (vec2(fb2(uv * 7.0, 4, 30), fb2(uv * 7.0, 4, 531)) - 0.5) * 0.035;
    vec4 v = vor(q * vec2(6.0, 7.0), uneven, 31, id); float t = hc(id, 32), e = v.y + (fb2(uv * 40.0, 3, 33) - 0.5) * 0.045, k = ss(0.025 * gap, 0.075 * gap, e);
    vec3 c = mix(dark, pale, t) * mix(vec3(1.0), vec3(1.06, 1.0, 0.90), hc(id, 34)); c *= (0.62 + 0.76 * fb2(uv * 12.0 + t * 20.0, 6, 35)) * (0.86 + 0.28 * fine);
    vec4 cr = vor((uv + (vec2(fb2(uv * 12.0, 4, 36), fb2(uv * 12.0, 4, 537)) - 0.5) * 0.05) * 13.0, 1.0, 37, id2);
    float ck = step(0.55, hc(id, 38)) * ss(0.03, 0.008, cr.y) * k; c *= 1.0 - cracks * ck;
    vec3 m = mix(dirt, moss, ss(0.35, 0.6, fb2(uv * 6.0, 4, 39))) * (0.55 + 0.9 * fine);
    height = sat(k * (0.55 + 0.3 * t + 0.12 * ss(0.04, 0.17, e)) - 0.25 * cracks * ck + 0.05 * fine); rough = mix(1.0, 0.8, k);
    return vec4(mix(m, c, k), 1.0);
}

//# node gravel | Dirt and gravel | Stone and ground | awalk
//# about Packed dirt with pebbles of three sizes lying in it.
//# use surface
//# knob scale Scale 0.1 1.5 0.35
//# knob small Small_stones 0 1 0.32
//# knob middle Middle_stones 0 1 0.20
//# knob big Big_stones 0 1 0.16
//# color dirt Dirt 0.50 0.465 0.43
//# color dark Dark_stones 0.38 0.36 0.34
//# color pale Pale_stones 0.67 0.63 0.57
//# out height number
//# out rough number
vec4 gravel(vec3 p, float scale, float small, float middle, float big, vec3 dirt, vec3 dark, vec3 pale, out float height, out float rough) {
    vec2 uv = face(p) * scale; float bg = fb2(uv * 3.0, 5, 906);
    vec3 c = dirt * (0.60 + 0.80 * fb2(uv * 7.0, 6, 60)) * (0.75 + 0.5 * hc(uv * 400.0, 77)); float h = 0.2 + 0.2 * bg;
    c = mix(c, c * vec3(0.72, 0.68, 0.62), ss(0.5, 0.62, bg));
    pebble(uv * 90.0, small, 0.36, 61, dark, pale, c, h); pebble(uv * 42.0, middle, 0.36, 62, dark, pale, c, h); pebble(uv * 15.0, big, 0.33, 63, dark, pale, c, h);
    height = sat(h); rough = 0.95;
    return vec4(c, 1.0);
}

//# node strata | Layered red rock | Stone and ground | awalk
//# about Canyon rock in wavy bands, stained by running water.
//# use surface
//# knob scale Scale 0.1 1.5 0.35
//# knob wave Waviness 0 5 1.7
//# knob stain Stains 0 1 0.38
//# knob cracks Cracks 0 1 0.5
//# color c0 Dark_band 0.42 0.34 0.32
//# color c1 Red_band 0.50 0.43 0.40
//# color c2 Middle_band 0.60 0.52 0.465
//# color c3 Pale_band 0.78 0.71 0.63
//# color tint Tint 1 0.68 0.52
//# out height number
//# out rough number
vec4 strata(vec3 p, float scale, float wave, float stain, float cracks, vec3 c0, vec3 c1, vec3 c2, vec3 c3, vec3 tint, out float height, out float rough) {
    vec3 q = p * scale; float y = q.y * 11.0 + (f3(q * 2.0, 5, 81.0) - 0.5) * wave; float b = floor(y), f = y - b, y2 = y * 5.0; int bi = int(b);
    float t = hi(ivec3(bi, 5, 85)), u = hi(ivec3(int(floor(y2)), 6, 86)); vec3 c = t < 0.35 ? c1 : t < 0.72 ? c2 : t < 0.88 ? c3 : c0;
    c *= 0.85 + 0.30 * u; c *= 1.0 - 0.40 * ss(0.90, 0.98, f);
    c *= 1.0 - stain * ss(0.52, 0.70, f3(q * vec3(30.0, 2.0, 30.0), 5, 87.0));
    vec3 w = w3((q + (f3(q * 6.0, 3, 88.0) - 0.5) * 0.06) * vec3(5.0, 6.0, 5.0)); float ck = ss(0.06, 0.012, w.y - w.x); c *= 1.0 - cracks * ck;
    float a = hi(ivec3(bi, 5, 82)), d = hi(ivec3(bi + 1, 5, 82));
    height = sat((mix(a, d, ss(0.86, 0.97, f)) * 0.95 + u * 0.20 + f3(q * vec3(14.0, 3.0, 14.0), 5, 83.0) * 0.50) * 0.6 - 0.25 * cracks * ck); rough = 0.92;
    return vec4(c * tint, 1.0);
}

float drf(vec2 q) { return vnoise(vec3(q, 1.5)) * 0.62 + vnoise(vec3(q * 2.7 + 5.1, 1.5)) * 0.24 + vnoise(vec3(q * vec2(0.22, 0.17) + 9.0, 1.5)) * 1.3; }
//# node snow | Wind-carved snow | Stone and ground | skiibal
//# about Snow with long wind ridges, sparkles, and rock showing where it is too steep.
//# use surface
//# knob scale Scale 0.5 20 4
//# knob drift Ridges 0 3 1
//# knob bare Bare_rock 0 1 0.7
//# knob glitter Glitter 0 1 0.5
//# color tint Snow 0.885 0.90 0.925
//# color dark Dark_rock 0.23 0.22 0.25
//# color pale Pale_rock 0.44 0.41 0.41
//# out height number
//# out rough number
vec4 snow(vec3 p, float scale, float drift, float bare, float glitter, vec3 tint, vec3 dark, vec3 pale, out float height, out float rough) {
    vec3 q = p * scale; vec2 w = face(q); float h = drf(vec2(w.x * 0.34 + w.y * 0.13, w.y * 0.95 - w.x * 0.36));
    vec3 c = tint * (1.0 + (h - 1.05) * 0.10 * drift);
    float lim = mix(1.7, 0.15, bare), k = bare > 0.001 ? ss(lim, lim + 0.07, 1.0 - gN.y + (vnoise(q * 0.42) - 0.5) * 0.16 + (vnoise(q * 1.9 + 7.0) - 0.5) * 0.07) : 0.0;
    vec3 rk = mix(dark, pale, vnoise(vec3(q.y * 1.3, (q.x + q.z) * 0.22, 2.0)) * 0.7 + 0.3 * vnoise(q * 3.1)); c = mix(c, rk, k);
    float s = rnd3(floor(q * 14.0) + floor(dot(gV, vec3(31.0, 17.0, 23.0)))); c += step(1.0 - 0.012 * glitter, s) * (1.0 - k) * 0.9;
    height = sat(mix(0.5 + (h - 1.05) * 0.6 * drift, 0.1 + 0.4 * vnoise(q * 3.1), k)); rough = mix(0.75, 0.95, k);
    return vec4(c, 1.0);
}

float soft2(vec2 q, float f, int s) { return n2(q * f, s) - 0.5; }
// the jagged borders between scattered plates, with stretches left out so they start and stop
float crack2(vec2 q0, float f, float wide, int s, float pm) {
    float here = ss(0.46, 0.6, n2(q0 * f * 0.9, s + 2)); if (here <= 0.0) return 0.0;
    vec2 q = q0 * f + (vec2(n2(q0 * f * 6.0, s), n2(q0 * f * 6.0, s + 1)) - 0.5) * 0.22, c = floor(q), a = vec2(9.0), b = vec2(9.0); float da = 1000.0, db = 1000.0;
    for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 k = c + vec2(float(i), float(j)); vec2 r = k + vec2(hc(k, s), hc(k, s + 1)) - q; float d = dot(r, r); if (d < da) { db = da; b = a; da = d; a = r; } else if (d < db) { db = d; b = r; } }
    float d = dot(0.5 * (a + b), normalize(b - a + vec2(0.00001, 0.0))) / f, e = wide * here + pm;
    return (1.0 - ss(wide * 0.3 * here, e, d)) * min(1.0, wide * 1.6 / e) * here;
}
// x: how much of a stone covers this spot, y: how light it is
vec2 chips(vec2 q0, float f, float share, int s) {
    vec2 q = q0 * f, c = floor(q); float a = hc(c, s); if (a > share) return vec2(0.0);
    vec2 o = vec2(hc(c, s + 1), hc(c, s + 2)); float r = 0.16 + 0.2 * fract(a * 57.0); vec2 d = q - c - mix(vec2(r), vec2(1.0 - r), o);
    return vec2(1.0 - ss(r - 0.06, r + 0.02, length(d)), fract(a * 131.0) - 0.5);
}
//# node tarmac | Worn road | Stone and ground | carland
//# about An old road with wheel tracks, oil stains and cracks.
//# use surface
//# knob scale Scale 0.5 12 3
//# knob wear Wheel_tracks 0 1 0.7
//# knob cracks Cracks 0 1 0.55
//# knob width Crack_width 0.3 5 1
//# knob oil Oil 0 1 0.3
//# knob lane Lane_width 1 8 3.5
//# color tint Road 0.22 0.22 0.225
//# out height number
//# out rough number
vec4 tarmac(vec3 p, float scale, float wear, float cracks, float width, float oil, float lane, vec3 tint, out float height, out float rough) {
    vec2 q = face(p) * scale; float pm = px * scale, blot = fr2(q * 0.33, 7), grit = 0.42 * soft2(q, 14.0, 8) + 0.5 * soft2(q, 38.0, 32);
    float m = 1.0 + 0.34 * (n2(q * 0.045, 9) - 0.5) + 0.42 * (blot - 0.5) + 0.30 * soft2(q, 3.1, 31) + grit;
    vec2 st = chips(q, 22.0, 0.16, 33); m += st.x * (0.45 + 0.5 * st.y);
    float u = fract(q.x / lane), dt = min(abs(u - 0.26), abs(u - 0.74)), rg = 0.03 * (n2(q * 1.3, 34) - 0.5);
    float track = 1.0 - ss(0.03, 0.13, dt + rg), mid = 1.0 - ss(0.0, 0.13, abs(u - 0.5) + rg), seam = 1.0 - ss(0.0, 0.09, min(u, 1.0 - u) + rg);
    m *= 1.0 - wear * (0.27 * track * (0.6 + 0.8 * n2(q * 0.5, 35)) + 0.2 * mid * ss(0.35, 0.8, n2(q * 0.8, 36))); m *= 1.0 + 0.16 * wear * seam;
    float ck = max(crack2(q, 0.3, 0.018 * width, 38, pm), 0.8 * crack2(q, 1.7, 0.01 * width, 41, pm)); m *= 1.0 - cracks * ck;
    float stain = ss(0.74, 0.84, n2(q * 0.9, 44)); m *= 1.0 - oil * stain;
    height = sat(0.6 + 0.35 * grit + 0.2 * st.x - 0.6 * cracks * ck); rough = clamp(0.92 - 0.12 * wear * track - 0.35 * stain * oil, 0.05, 1.0);
    return vec4(tint * max(m, 0.15) * mix(vec3(1.05, 1.0, 0.93), vec3(0.96, 1.0, 1.05), blot), 1.0);
}

//# node moon_dust | Moon dust | Stone and ground | karamati
//# about Soft gray dust full of round craters with bright rims.
//# use surface
//# knob scale Scale 1 20 5
//# knob share Crater_share 0 1 0.55
//# knob size Crater_size 0.1 0.6 0.3
//# color base Dust 0.80 0.79 0.76
//# color deep Crater 0.50 0.49 0.54
//# out height number
//# out rough number
vec4 moon_dust(vec3 p, float scale, float share, float size, vec3 base, vec3 deep, out float height, out float rough) {
    vec3 q = p * scale, w = w3(q * 0.6); float on = step(1.0 - share, w.z), nz = vnoise(q * 2.0);
    float rim = (1.0 - ss(0.27, 0.37, abs(w.x - size * 1.2) * 4.0)) * on, pit = (1.0 - ss(size - 0.03, size + 0.03, w.x)) * on;
    float m = sat(pit * 0.6 + rim * 0.4 + nz * 0.3);
    height = sat(0.55 + 0.3 * rim * (1.0 - pit) - 0.45 * on * ss(size, size * 0.4, w.x) + 0.12 * (nz - 0.5)); rough = 1.0;
    return vec4(mix(base, deep, m), 1.0);
}

float netRaw(vec2 q0, float t) {
    vec2 q = q0 * 0.22; q += vec2(sin(q.y * 1.3 + t * 0.8), sin(q.x * 1.1 - t * 0.6)) * 0.9; q += vec2(sin(q.y * 2.3 - t * 0.5), sin(q.x * 2.1 + t * 0.7)) * 0.35;
    return pow(1.0 - min(abs(sin(q.x * 2.0)), abs(sin(q.y * 2.0))), 4.0);
}
// read from a coarse grid, blended between, and stepped in time, like a small texture on an old console
float net(vec2 q, float t) {
    const float TX = 1.15; t = floor(t * 12.0) / 12.0; vec2 g = q / TX - 0.5, i = floor(g), f = g - i;
    float a = netRaw((i + vec2(0.5, 0.5)) * TX, t), b = netRaw((i + vec2(1.5, 0.5)) * TX, t), c = netRaw((i + vec2(0.5, 1.5)) * TX, t), d = netRaw((i + vec2(1.5, 1.5)) * TX, t);
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y) * 1.25;
}
//# node seabed | Sunlit sea bed | Stone and ground | crabfox
//# about Rippled sand under water with a net of sunlight crawling over it.
//# use surface
//# knob scale Scale 2 40 14
//# knob light Sunlight 0 2 0.6
//# knob speed Speed 0 4 1
//# color dark Dark_sand 0.22 0.26 0.26
//# color pale Pale_sand 0.42 0.44 0.36
//# color ray Light_color 0.35 0.80 0.90
//# out height number
//# out rough number
vec4 seabed(vec3 p, float scale, float light, float speed, vec3 dark, vec3 pale, vec3 ray, out float height, out float rough) {
    vec2 q = face(p) * scale; float rip = sin(q.y * 0.45 + sin(q.x * 0.07) * 2.5) * 0.5 + 0.5;
    vec3 c = mix(dark, pale, rip * (0.6 + 0.4 * n2(q * 0.05, 9)));
    height = rip; rough = 0.9;
    return vec4(c + ray * net(q, time * speed) * light, 1.0);
}

//# node fields | Farm fields | Stone and ground | flie
//# about A patchwork of farmland seen from the air.
//# use surface
//# knob scale Scale 0.5 10 2.5
//# knob rows Rows 0 80 26
//# knob hedge Hedge_width 0.005 0.15 0.03
//# color wheat Wheat 0.78 0.68 0.36
//# color crop Crop 0.46 0.58 0.24
//# color soil Plowed_soil 0.55 0.42 0.28
//# color pasture Pasture 0.36 0.52 0.20
//# color border Hedge 0.24 0.36 0.14
//# out height number
//# out rough number
vec4 fields(vec3 p, float scale, float rows, float hedge, vec3 wheat, vec3 crop, vec3 soil, vec3 pasture, vec3 border, out float height, out float rough) {
    vec2 q = face(p) * scale; q.y += floor(q.x) * 0.37; vec2 c = floor(q), f = q - c; float r = hc(c, 41);
    vec3 fc = r < 0.25 ? wheat : r < 0.45 ? crop : r < 0.6 ? soil : r < 0.8 ? pasture : vec3(0.62, 0.66, 0.30);
    float e = ss(0.0, hedge, f.x) * ss(1.0, 1.0 - hedge, f.x) * ss(0.0, hedge, f.y) * ss(1.0, 1.0 - hedge, f.y), ln = sin((r > 0.5 ? f.x : f.y) * floor(rows + 0.5) * 6.2831853);
    vec3 a = mix(border, fc * (0.92 + 0.08 * ln), e); a *= 0.86 + 0.22 * n2(q * 2.9, 3) + 0.08 * (n2(q * 29.0, 4) - 0.5);
    height = sat(mix(0.7 + 0.3 * n2(q * 40.0, 5), 0.25 + 0.08 * ln, e)); rough = 1.0;
    return vec4(a, 1.0);
}

// ---------------------------------------------------------------- wood and plants

//# node knotty | Knotty wood | Wood and plants | breakit
//# about Raw wood with grain, pores and knots.
//# use surface
//# knob scale Scale 0.1 3 0.7
//# knob rings Grain_lines 2 40 13
//# knob knots Knots 0 1 0.5
//# knob contrast Contrast 0 1 0.6
//# color tint Wood 0.80 0.56 0.33
//# color knot Knot_color 0.13 0.085 0.055
//# out height number
//# out rough number
vec4 knotty(vec3 p, float scale, float rings, float knots, float contrast, vec3 tint, vec3 knot, out float height, out float rough) {
    vec2 u = face(p) * scale, c = floor(u); float kn = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 g = c + vec2(float(x), float(y)); if (hc(g, 13) > knots) continue; vec2 dk = (u - g - vec2(hc(g, 11), hc(g, 12))) * vec2(2.2, 9.0); kn += exp(-dot(dk, dk) * 3.0); }
    float wp = fb2(u * vec2(2.0, 5.0), 4, 1) * 0.22 + 0.05 * fb2(u * vec2(3.0, 30.0), 2, 6), r1 = fract(u.y * rings + wp * 13.0 + kn * 2.2), rg = ss(0.0, 0.75, r1) * ss(1.0, 0.92, r1);
    float fib = fb2(u * vec2(7.0, 260.0), 3, 3), por = ss(0.70, 0.85, fb2(u * vec2(22.0, 340.0), 2, 7));
    vec3 a = mix(vec3(0.46, 0.43, 0.38), vec3(0.25, 0.20, 0.155), rg * contrast) * (0.72 + 0.5 * fib); a *= 1.0 - 0.45 * por; a *= tint * 1.5;
    a = mix(a, knot, ss(0.55, 1.0, kn));
    height = sat(0.6 - 0.12 * rg + 0.22 * fib - 0.25 * por); rough = sat(0.45 + 0.4 * (0.55 + 0.35 * fib));
    return vec4(a, 1.0);
}

//# node bark | Tree bark | Wood and plants | breakit
//# about Deeply split bark running up a trunk.
//# use surface
//# knob scale Scale 0.1 2 0.5
//# knob split Crack_width 0.05 1 0.3
//# knob stretch Stretch 1 10 5
//# color deep Crack_color 0.05 0.04 0.032
//# color tint Bark 0.27 0.225 0.18
//# out height number
//# out rough number
vec4 bark(vec3 p, float scale, float split, float stretch, vec3 deep, vec3 tint, out float height, out float rough) {
    vec3 u = p * scale; float n = f3(u * vec3(26.0, 3.0, 26.0), 5, 1.0), wb = f3(u * 6.0, 3, 5.0) * 0.05;
    vec3 w = w3((u + wb) * vec3(20.0, 20.0 / stretch, 20.0)); float c = ss(0.02, split, w.y - w.x);
    height = sat(c * 0.7 + 0.3 * n); rough = 0.95;
    return vec4(mix(deep, tint, c * (0.5 + 0.6 * n)) * 1.2, 1.0);
}

//# node grass | Mown grass | Wood and plants | breakit
//# about Many small blades of grass lying over each other.
//# use surface
//# knob scale Scale 0.1 2 0.4
//# knob dry Dry_patches 0 1 0.8
//# knob width Blade_width 0.1 0.6 0.3
//# color deep Shadow 0.035 0.040 0.014
//# color green Green 0.10 0.155 0.035
//# color hay Dry_blades 0.25 0.24 0.09
//# out height number
//# out rough number
vec4 grass(vec3 p, float scale, float dry, float width, vec3 deep, vec3 green, vec3 hay, out float height, out float rough) {
    vec2 u = face(p) * scale; float b = 0.0, id = 0.0;
    for (int k = 0; k < 7; k++) { vec2 q = u * vec2(46.0 + float(k) * 5.0, 15.0) + vec2(0.0, float(k) * 0.37), c = floor(q), f = q - c; float r = hc(c, k), bend = (r - 0.5) * 0.9 * f.y, w = (1.0 - f.y) * width + 0.0001; float v = ss(w, w * 0.3, abs(f.x - 0.5 - bend)) * (f.y * 0.7 + 0.3) * (0.6 + 0.4 * r); if (v > b) { b = v; id = r; } }
    float n = fb2(u * 5.0, 4, 3); vec3 c = mix(deep, mix(green, hay, sat(id * id * dry + 0.2 * n)), b); c *= mix(vec3(1.0), vec3(1.35, 1.15, 0.7), fb2(u * 0.4, 5, 41) * dry);
    height = b; rough = 0.95;
    return vec4(c, 1.0);
}

//# node melon | Watermelon rind | Wood and plants | breakit
//# about Dark ragged stripes running from end to end of a melon.
//# use surface
//# knob stripes Stripes 3 24 11 1
//# knob ragged Raggedness 0 3 1
//# knob fill Stripe_width 0 1 0.5
//# color dark Stripe 0.018 0.075 0.022
//# color pale Pale_skin 0.24 0.40 0.12
//# color light Light_skin 0.36 0.50 0.20
//# color stem Stem_spot 0.26 0.20 0.10
//# out height number
//# out rough number
vec4 melon(vec3 p, float stripes, float ragged, float fill, vec3 dark, vec3 pale, vec3 light, vec3 stem, out float height, out float rough) {
    vec2 d = normalize(p.yz + vec2(0.00001, 0.0)); float an = atan(d.x, d.y) / (2.0 * PI) * floor(stripes + 0.5);
    float wob = 0.55 * (vnoise(vec3(p.x * 7.8, d * 3.5)) - 0.5) + 0.35 * (vnoise(vec3(p.x * 20.0, d * 8.8)) - 0.5), st = abs(fract(an + wob * 0.8 * ragged) - 0.5) * 2.0;
    float lim = mix(0.90, 0.16, fill), dk = ss(lim - 0.09, lim + 0.09, st); vec3 c = mix(mix(pale, light, vnoise(vec3(p.x * 30.0, d * 24.0))), dark, dk);
    c = mix(c, stem, ss(0.94, 0.99, abs(p.x)));
    height = 0.5 + 0.1 * vnoise(p * 20.0) - 0.05 * dk; rough = 0.32;
    return vec4(c, 1.0);
}

//# node pineapple | Pineapple skin | Wood and plants | breakit
//# about Diamond-shaped scales in spirals, each with a dark eye.
//# use surface
//# knob around Scales_around 5 30 13 1
//# knob rows Rows 2 20 7
//# knob eye Eye_size 0 0.35 0.13
//# color tint Scales 0.78 0.50 0.13
//# color edge Edges 0.30 0.27 0.08
//# color dark Gaps 0.12 0.07 0.03
//# color spot Eyes 0.24 0.12 0.05
//# out height number
//# out rough number
vec4 pineapple(vec3 p, float around, float rows, float eye, vec3 tint, vec3 edge, vec3 dark, vec3 spot, out float height, out float rough) {
    float an = atan(p.z, p.x) / (2.0 * PI) * floor(around + 0.5), y = p.y * rows; vec2 f = fract(vec2(an + y * 0.5, an - y * 0.5)) - 0.5, e = abs(f); float ed = max(e.x, e.y), n = vnoise(p * 25.0);
    vec3 c = mix(tint, edge, ss(0.25, 0.48, ed)); c = mix(c, dark, ss(0.43, 0.49, ed)); float k = ss(eye + 0.001, eye * 0.54, length(f)); c = mix(c, spot, k); c *= 0.75 + 0.5 * n;
    height = sat(0.95 - 0.75 * ss(0.2, 0.5, ed) + 0.1 * k - 0.1 * n); rough = 0.6;
    return vec4(c, 1.0);
}

//# node flower_lawn | Flower lawn | Wood and plants | claudette
//# about A lawn sprinkled with small yellow, white and pink flowers.
//# use surface
//# knob scale Scale 0.5 12 4
//# knob share Flowers 0 0.5 0.05
//# knob size Flower_size 0.05 0.4 0.18
//# color tint Grass 0.33 0.58 0.22
//# color f0 First_flower 0.95 0.90 0.30
//# color f1 Second_flower 0.95 0.95 0.95
//# color f2 Third_flower 0.95 0.45 0.65
//# out height number
//# out rough number
vec4 flower_lawn(vec3 p, float scale, float share, float size, vec3 tint, vec3 f0, vec3 f1, vec3 f2, out float height, out float rough) {
    vec2 q = face(p) * scale; float g = hc(q * 20.0, 17); vec3 c = tint * (0.8 + 0.3 * n2(q * 0.7, 16) + 0.1 * g); float h = 0.3 + 0.2 * g;
    vec2 cl = floor(q * 3.0), f = q * 3.0 - cl - 0.5;
    if (hc(cl, 18) > 1.0 - share && length(f) < size) { float k = hc(cl, 19); c = k < 0.33 ? f0 : k < 0.66 ? f1 : f2; h = 0.9; }
    height = h; rough = 0.95;
    return vec4(c, 1.0);
}

//# node osb | Chipboard | Wood and plants | constructor
//# about Building board pressed from big flat wood chips.
//# use surface
//# knob scale Scale 0.1 2 0.45
//# knob contrast Contrast 0 2 1
//# knob longer Chip_length 0.4 4 1
//# color tint Wood 0.79 0.60 0.36
//# out height number
//# out rough number
vec4 osb(vec3 p, float scale, float contrast, float longer, vec3 tint, out float height, out float rough) {
    vec2 uv = face(p) * scale; float best = 0.0, shade = 1.0;
    for (int k = 0; k < 3; k++) {
        float a = float(k) * 2.1 + 1.7, ca = cos(a), sa = sin(a); vec2 q = vec2(uv.x * ca - uv.y * sa, uv.x * sa + uv.y * ca) * vec2(14.0 / longer, 46.0) + vec2(float(k) * 7.3, 0.0);
        q.x += hi(ivec3(int(floor(q.y)), k, 31)) * 3.0; float hv = hc(q, 32 + k); if (hv > best) { best = hv; shade = 0.93 + (0.42 * hc(q, 40 + k) - 0.21) * contrast; }
    }
    float g = hc(uv * 160.0, 41); height = sat(0.2 + 0.6 * best + 0.1 * g); rough = 0.8;
    return vec4(tint * shade * (0.9 + 0.15 * g), 1.0);
}

//# node straw | Straw bale | Wood and plants | constructor
//# about Tightly packed straw held by two bands of twine.
//# use surface
//# knob scale Scale 0.1 2 0.35
//# knob twine Twine_place 0 1 0.5
//# knob width Twine_width 0 0.1 0.02
//# color tint Straw 0.86 0.74 0.40
//# color cord Twine_color 0.35 0.28 0.20
//# out height number
//# out rough number
vec4 straw(vec3 p, float scale, float twine, float width, vec3 tint, vec3 cord, out float height, out float rough) {
    vec3 q = p * scale; float n = vnoise(vec3(q.x * 8.0, q.y * 160.0, q.z * 160.0)), g = rnd3(floor(q * 200.0)); vec3 c = tint * (0.75 + 0.35 * n + 0.1 * g); float h = 0.2 + 0.6 * n;
    float d = abs(abs(p.x) - twine); if (d < width) { c = cord * (0.85 + 0.3 * vnoise(p * 60.0)); h = 0.1; } else h *= ss(width * 0.5, width * 4.0 + 0.001, d) * 0.6 + 0.4;
    height = sat(h); rough = 1.0;
    return vec4(c, 1.0);
}

//# node litter | Forest floor | Wood and plants | awalk
//# about Dead leaves and needles on dark soil, with moss coming through.
//# use surface
//# knob scale Scale 0.1 1.5 0.35
//# knob leaves Leaves 0 1 0.58
//# knob moss Moss 0 1 0.85
//# color soil Soil 0.075 0.055 0.034
//# color dark Dark_leaves 0.17 0.095 0.040
//# color pale Pale_leaves 0.34 0.19 0.060
//# color green Moss_color 0.075 0.115 0.028
//# out height number
//# out rough number
vec4 litter(vec3 p, float scale, float leaves, float moss, vec3 soil, vec3 dark, vec3 pale, vec3 green, out float height, out float rough) {
    vec2 uv = face(p) * scale; float fine = fb2(uv * 64.0, 3, 947), bg = fb2(uv * 3.0, 5, 917);
    vec4 s = strokes(uv * 26.0, 4, 1.05, 0.21, 170), nd = strokes(uv * 34.0, 3, 1.8, 0.035, 1175); vec3 c = soil * (0.6 + 0.8 * fine); float h = 0.1;
    if (nd.w < 1.0) { c = mix(vec3(0.16, 0.105, 0.052), vec3(0.27, 0.175, 0.085), nd.z) * (1.0 - 0.55 * nd.w); h = 0.35; }
    if (s.w < 0.75 && s.z > 1.0 - leaves) { c = mix(dark, pale, fract(s.z * 9.0)); if (s.z > 0.86) c = vec3(0.13, 0.15, 0.045); c *= (0.72 + 0.35 * s.x) * (1.0 - 0.5 * ss(0.16, 0.04, abs(s.y))) * (1.0 - 0.5 * s.w); h = 0.8 - 0.35 * s.w - 0.1 * abs(s.y); }
    c *= 0.7 + 0.6 * bg; float m = ss(0.56, 0.66, fb2(uv * 5.0, 4, 179)) * moss; c = mix(c, green * (0.5 + 1.0 * fine), m);
    height = sat(mix(h, 0.5 + 0.4 * fine, m * 0.6)); rough = 0.95;
    return vec4(c, 1.0);
}

//# node jungle | Jungle leaves | Wood and plants | mindfuck-sp
//# about Three layers of leaf blades over deep shadow.
//# use surface
//# knob scale Scale 0.5 12 3.5
//# knob slim Leaf_slimness 1.2 6 2.7
//# knob size Leaf_size 0.1 0.49 0.46
//# color tint Leaves 0.30 0.52 0.18
//# out height number
//# out rough number
vec4 jungle(vec3 p, float scale, float slim, float size, vec3 tint, out float height, out float rough) {
    vec2 q = face(p) * scale; vec3 c = tint * 0.28 * (0.7 + 0.3 * n2(q * 0.4, 54)); float h = 0.05;
    for (int ii = 0; ii < 3; ii++) {
        int i = 2 - ii; vec2 u = q * (0.9 + 0.55 * float(i)) + vec2(float(i) * 13.7, float(i) * 5.1); float nr = float(ii);
        for (int j = 0; j < 2; j++) {
            vec2 w = u + vec2(0.5 * float(j), 0.37 * float(j)), cl = floor(w), f = w - cl - 0.5; float an = hc(cl, 600 + i * 7 + j) * 6.283, ca = cos(an), sa = sin(an); vec2 r = vec2(ca * f.x - sa * f.y, sa * f.x + ca * f.y); float lf = length(r * vec2(slim, 1.0));
            if (lf < size) { vec3 lc = tint * (0.55 + 0.3 * nr) * (0.55 + 0.45 * hc(cl, 700 + i)); if (abs(r.x) < 0.025) lc *= 0.6; c = lc * (0.85 + 0.3 * (size - lf)); h = 0.2 + 0.28 * nr + 0.3 * (size - lf) - (abs(r.x) < 0.025 ? 0.05 : 0.0); }
        }
    }
    height = sat(h); rough = 0.6;
    return vec4(c, 1.0);
}

//# node parquet | Parquet | Wood and plants | wrap
//# about A polished floor of short wood strips in turning squares.
//# use surface
//# knob scale Scale 0.3 6 1.4
//# knob strips Strips 2 8 4 1
//# knob vary Color_variation 0 2 1
//# knob gap Gap_width 0 0.05 0.01
//# color tint Wood 0.45 0.26 0.13
//# out height number
//# out rough number
vec4 parquet(vec3 p, float scale, float strips, float vary, float gap, vec3 tint, out float height, out float rough) {
    vec2 q = face(p) * scale * 2.0, i = floor(q), f = q - i; if (mod(i.x + i.y, 2.0) > 0.5) f = f.yx;
    float n = floor(strips + 0.5), r = floor(f.x * n), id = rnd2(i * 4.1 + r); vec3 c = tint * (0.94 + 0.4 * (id - 0.5) * vary); float gr = vnoise(vec3(f.x * 20.0, f.y * 3.0, id * 40.0)); c *= 0.9 + 0.16 * gr;
    float g = min(abs(fract(f.x * n + 0.5) - 0.5) / (2.0 * n), min(f.y, 1.0 - f.y) * 0.5), k = ss(0.0, gap + px * scale, g); c *= mix(0.6, 1.0, k);
    height = sat(0.2 + 0.6 * k + 0.1 * gr); rough = 0.3;
    return vec4(c, 1.0);
}

//# node cabinet | Cabinet wood | Wood and plants | pinny
//# about Smooth varnished wood with soft wavy grain.
//# use surface
//# knob scale Scale 2 80 20
//# knob wave Waviness 0 8 3
//# knob grain Grain 0 1 0.25
//# color tint Wood 0.36 0.20 0.11
//# out rough number
vec4 cabinet(vec3 p, float scale, float wave, float grain, vec3 tint, out float rough) {
    vec3 q = p * scale; float g = sin(q.x * 0.9 + sin(q.y * 0.21) * wave + sin(q.z * 1.7) * 0.6) * 0.5 + 0.5; g = g * grain + (1.0 - grain) * (sin(q.y * 2.3 + q.x * 0.3) * 0.15 + 0.85);
    rough = 0.35;
    return vec4(tint * g, 1.0);
}

// ---------------------------------------------------------------- metal

//# node scratched | Scratched steel | Metal | breakit
//# about Brushed steel with smudges and long scratches.
//# use surface
//# knob scale Scale 0.1 4 0.8
//# knob brushed Brushing 0 2 1
//# knob scratches Scratches 0 1 0.6
//# knob wear Dullness 0 1 0.3
//# color tint Metal 0.60 0.60 0.62
//# out height number
//# out rough number
//# out metal number
vec4 scratched(vec3 p, float scale, float brushed, float scratches, float wear, vec3 tint, out float height, out float rough, out float metal) {
    vec2 u = face(p) * scale; float br = fb2(u * vec2(3.0, 420.0), 3, 1), n = fb2(u * 6.0, 5, 3), sc = 0.0;
    for (int i = 0; i < 9; i++) { vec2 a = vec2(hi(ivec3(i, 0, 4)), hi(ivec3(i, 1, 4))), d = vec2(hi(ivec3(i, 0, 8)), hi(ivec3(i, 1, 8))) - 0.5; vec2 q = fract(u - a + 0.5) - 0.5; sc = max(sc, ss(0.0016 + px * scale, 0.0003, seg(q, -d * 0.32, d * 0.32)) * hi(ivec3(i, 2, 2))); }
    float a = 0.80 + 0.25 * n + 0.15 * (br - 0.5) * brushed + 0.075, r = clamp(0.05 + 0.55 * n + 0.15 * br * brushed, 0.0, 1.0);
    height = sat(0.55 + 0.12 * (br - 0.5) * brushed - 0.3 * sc * scratches + 0.05 * n); rough = sat(0.30 + 0.30 * r + 0.15 * wear); metal = 1.0;
    return vec4(tint * mix(1.0, a, 0.4) * (1.0 + 0.4 * sc * scratches), 1.0);
}

//# node chipped | Chipped paint | Metal | breakit
//# about Car paint flaking off bare steel, dusty toward the bottom.
//# use surface
//# knob scale Scale 0.05 1 0.25
//# knob wear Wear 0 1 0.45
//# knob dust Dust 0 1 0.3
//# color paint Paint 0.70 0.06 0.08
//# color steel Bare_metal 0.41 0.40 0.39
//# color dirt Dust_color 0.24 0.21 0.17
//# out height number
//# out rough number
//# out metal number
vec4 chipped(vec3 p, float scale, float wear, float dust, vec3 paint, vec3 steel, vec3 dirt, out float height, out float rough, out float metal) {
    vec3 q = p * scale; float ch = vnoise(q * 45.0) * 0.5 + vnoise(q * 120.0 + 31.0) * 0.5, w = ss(0.62, 0.70, ch * 0.75 + wear * 0.62 - 0.10), n = f3(q * 15.0, 5, 3.0);
    vec3 fl = paint * (1.0 + 0.10 * (vnoise(q * 900.0) - 0.5)), c = mix(fl, steel * (0.80 + 0.4 * n), w);
    float du = ss(0.35, 0.65, f3(q * 9.0 + 5.0, 4, 6.0)) * ss(0.8, -1.0, p.y) * dust * (1.0 - w); c = mix(c, dirt, du);
    height = 1.0 - 0.6 * w; rough = mix(mix(0.22, 0.42 + 0.2 * n, w), 0.9, du); metal = w * 0.9;
    return vec4(c, 1.0);
}

//# node corrugated | Rusty corrugated sheet | Metal | breakit
//# about Wavy metal sheet with rust patches and streaks.
//# use surface
//# knob scale Scale 0.1 3 0.5
//# knob ribs Ribs 2 30 9
//# knob rust Rust 0 1 0.6
//# knob streaks Streaks 0 1 0.12
//# color tint Metal 0.62 0.65 0.66
//# color rustc Rust_color 0.45 0.24 0.12
//# out height number
//# out rough number
//# out metal number
vec4 corrugated(vec3 p, float scale, float ribs, float rust, float streaks, vec3 tint, vec3 rustc, out float height, out float rough, out float metal) {
    vec2 u = face(p) * scale; float w = 0.5 + 0.5 * sin(u.x * 6.2831 * ribs), n = fb2(u * vec2(4.0, 7.0), 6, 1), st = ss(0.52, 0.75, fb2(u * vec2(26.0, 2.0), 4, 4));
    float k = sat(ss(0.75 - 0.25 * rust, 0.91 - 0.25 * rust, n) * rust + st * streaks); vec3 c = mix(tint * 0.8 * (0.80 + 0.3 * n), rustc, k);
    height = w; rough = sat(0.45 + 0.3 * n + 0.3 * k); metal = 0.6 * (1.0 - k);
    return vec4(c * (0.85 + 0.15 * w), 1.0);
}

//# node patina | Old copper | Metal | constructor
//# about Bright copper with blotches of green.
//# use surface
//# knob scale Scale 0.1 4 0.8
//# knob amount Green_amount 0 1 0.5
//# knob soft Edge_softness 0.02 0.5 0.25
//# color tint Copper 0.78 0.47 0.32
//# color green Green 0.38 0.62 0.52
//# out height number
//# out rough number
//# out metal number
vec4 patina(vec3 p, float scale, float amount, float soft, vec3 tint, vec3 green, out float height, out float rough, out float metal) {
    vec3 q = p * scale; float n = vnoise(q * 4.0) * 0.75 + vnoise(q * 11.0) * 0.17 + vnoise(q * 34.0) * 0.08, lo = 0.95 - amount, k = ss(lo, lo + soft, n);
    height = sat(0.4 + 0.3 * k + 0.15 * k * vnoise(q * 60.0)); rough = mix(0.28, 0.85, k); metal = 1.0 - k;
    return vec4(mix(tint, green * (0.9 + 0.2 * vnoise(q * 34.0)), k), 1.0);
}

//# node hull | Hull plates | Metal | spak
//# about Square spaceship plates with seams and a rivet in each corner.
//# use surface
//# knob scale Scale 0.2 5 1.1
//# knob seam Seam_width 0.002 0.1 0.025
//# knob vary Color_variation 0 3 1
//# knob rivets Rivet_size 0 0.06 0.018
//# knob gloss Roughness 0.05 1 0.45
//# color tint Metal 0.72 0.74 0.78
//# out height number
//# out rough number
//# out metal number
vec4 hull(vec3 p, float scale, float seam, float vary, float rivets, float gloss, vec3 tint, out float height, out float rough, out float metal) {
    vec2 q = face(p) * scale * 2.0, c = floor(q), f = q - c; float w = px * scale * 2.0 + 0.002, k = ss(seam - w, seam + w, edge2(f)), tone = rnd2(c + 13.0);
    float rv = rivets > 0.0005 ? 1.0 - ss(rivets - w, rivets + w, length(abs(f - 0.5) - vec2(0.41))) : 0.0;
    vec3 a = tint * (0.985 + 0.17 * (tone - 0.5) * vary); a *= mix(0.55, 1.0, k) * (1.0 - rv * 0.25);
    height = sat(0.65 * k + 0.05 * tone * vary + 0.25 * rv); rough = clamp(gloss + (tone - 0.5) * 0.18 * vary, 0.05, 1.0); metal = 1.0;
    return vec4(a, 1.0);
}

//# node foil | Gold foil | Metal | spak
//# about Crinkled gold foil like the wrapping on a satellite.
//# use surface
//# knob scale Scale 0.2 4 1
//# knob crinkle Crinkles 0 2 1
//# knob gloss Roughness 0 1 0.32
//# color tint Foil 0.95 0.68 0.26
//# out height number
//# out rough number
//# out metal number
vec4 foil(vec3 p, float scale, float crinkle, float gloss, vec3 tint, out float height, out float rough, out float metal) {
    vec3 q = p * 6.0 * scale; float n = vnoise(q) * 0.6 + vnoise(q * 2.7) * 0.3 + vnoise(q * 7.0) * 0.1, f = 1.0 - abs(2.0 * vnoise(q + 11.0) - 1.0), g = 1.0 - abs(2.0 * vnoise(q * 2.3 + 23.0) - 1.0);
    height = sat(0.5 + (0.45 * n + 0.35 * f + 0.2 * g - 0.6) * crinkle); rough = sat(gloss + n * 0.3); metal = 1.0;
    return vec4(tint * (0.85 + n * 0.3), 1.0);
}

//# node frozen | Frozen mercury | Metal | mercury
//# about Liquid metal under a coat of glittering frost.
//# use surface
//# knob scale Scale 0.1 3 0.6
//# knob ice Frost 0 1 1
//# knob sparkle Sparkle 0 3 1
//# color tint Metal 0.80 0.86 0.92
//# color frost Frost_color 0.62 0.78 0.88
//# out height number
//# out rough number
//# out metal number
//# out glow color
vec4 frozen(vec3 p, float scale, float ice, float sparkle, vec3 tint, vec3 frost, out float height, out float rough, out float metal, out vec4 glow) {
    vec3 q = p * 9.0 * scale; float a = vnoise(q * 1.7), v1 = pow(1.0 - abs(2.0 * vnoise(q * 0.8 + 7.0) - 1.0), 6.0), v2 = pow(1.0 - abs(2.0 * vnoise(q * 2.3 + 3.0) - 1.0), 8.0);
    float fr = clamp(0.35 + 0.5 * v1 + 0.45 * v2, 0.0, 1.0) * ice, k = sat(0.35 * ice + 0.45 * fr); vec3 fc = mix(frost, tint * 0.75 + 0.12, 0.55); fc += vec3(0.3, 0.75, 1.0) * pow(1.0 - clamp(dot(gN, gV), 0.0, 1.0), 3.0) * 0.35;
    float sp = step(0.985, rnd3(floor(p * 46.0))) * (0.5 + 0.5 * sin(time * 3.0 + p.x * 40.0)) * ice * sparkle;
    height = sat(0.35 + (0.35 * fr + 0.25 * (a - 0.5)) * ice); rough = mix(0.03, 0.55, k); metal = 1.0 - k; glow = vec4(vec3(sp), 1.0);
    return vec4(mix(tint, fc, k), 1.0);
}

// ---------------------------------------------------------------- cloth and skin

//# node plush | Plush | Cloth and skin | wrap
//# about Soft toy fur with short upright hairs.
//# use surface
//# knob scale Scale 0.2 3 1
//# knob nap Hair_contrast 0 2 1
//# knob longer Hair_length 0.3 6 1
//# color tint Fur 0.72 0.46 0.26
//# out height number
//# out rough number
vec4 plush(vec3 p, float scale, float nap, float longer, vec3 tint, out float height, out float rough) {
    float t = vnoise(p * vec3(26.0, 60.0 / longer, 26.0) * scale), k = 0.97 + 0.5 * (t - 0.5) * nap;
    height = t; rough = 1.0;
    return vec4(tint * k, 1.0);
}

//# node weave | Woven cloth | Cloth and skin | breakit
//# about Coarse cloth where threads go over and under each other.
//# use surface
//# knob threads Threads 4 100 26
//# knob fuzz Fuzz 0 1 0.2
//# knob shade Thread_shading 0 1 0.55
//# color warp First_threads 0.55 0.12 0.12
//# color weft Second_threads 0.55 0.12 0.12
//# out height number
//# out rough number
vec4 weave(vec3 p, float threads, float fuzz, float shade, vec3 warp, vec3 weft, out float height, out float rough) {
    vec2 q = face(p) * threads; float a = abs(sin(q.x * 6.2831)), b = abs(sin(q.y * 6.2831)), k = mod(floor(q.x * 2.0) + floor(q.y * 2.0), 2.0), h = mix(a, b, k) * (1.0 - fuzz) + fuzz * fb2(q * 3.1, 2, 1);
    height = sat(h); rough = 0.97;
    return vec4(mix(warp, weft, k) * 1.7 * 0.65 * (1.1 - shade + shade * h), 1.0);
}

//# node skin | Skin | Cloth and skin | breakit
//# about Close-up skin with fine creases and a warmer flush in places.
//# use surface
//# knob scale Scale 0.05 2 0.4
//# knob crease Creases 0 1 1
//# knob flush Flush 0 1 0.4
//# color deep Crease_color 0.62 0.42 0.33
//# color tint Skin 0.77 0.55 0.41
//# color red Flush_color 0.72 0.35 0.25
//# out height number
//# out rough number
vec4 skin(vec3 p, float scale, float crease, float flush, vec3 deep, vec3 tint, vec3 red, out float height, out float rough) {
    vec3 q = p * scale; vec3 w = w3(q * 34.0 + 0.34 * f3(q * 20.0, 2, 3.0)), s = w3(q * 80.0 + 4.0); float cr = ss(0.0, 0.22, w.y - w.x), c2 = ss(0.0, 0.25, s.y - s.x), n = f3(q * 5.0, 5, 2.0);
    vec3 c = mix(tint, mix(deep, tint, cr), crease) * (0.85 + 0.3 * n); c = mix(c, red, ss(0.55, 0.8, f3(q * 4.0, 3, 9.0)) * flush);
    height = sat(0.1 + (0.5 * cr + 0.3 * c2) * crease + 0.1 * n); rough = 0.50 + 0.04 * n;
    return vec4(c, 1.0);
}

//# node bandage | Bloody bandage | Cloth and skin | cooking-hanma
//# about White gauze with blood soaking through.
//# use surface
//# knob scale Scale 0.5 10 3
//# knob threads Threads 10 200 60
//# knob soak Blood 0 1 0.5
//# color cloth Cloth 0.86 0.82 0.74
//# color blood Blood_color 0.25 0.01 0.01
//# out height number
//# out rough number
vec4 bandage(vec3 p, float scale, float threads, float soak, vec3 cloth, vec3 blood, out float height, out float rough) {
    vec2 w = face(p); float wv = sin((w.x + w.y) * threads) * 0.5 + 0.5; vec3 q = p * scale; float n = vnoise(q + 18.0) * 0.5 + vnoise(q * 2.03 + 19.0) * 0.3 + vnoise(q * 4.1 + 20.0) * 0.2;
    float lo = 0.95 - soak, bl = ss(lo, lo + 0.25, n); height = wv; rough = mix(1.0, 0.3, bl);
    return vec4(mix(cloth * (0.9 + 0.1 * wv), blood, bl), 1.0);
}

//# node sandbag | Sackcloth | Cloth and skin | constructor
//# about Coarse woven sack, darker toward its edges.
//# use surface
//# knob threads Threads 5 120 36
//# knob holes Weave_strength 0 1 0.2
//# knob bulge Edge_darkness 0 1 0.35
//# color tint Cloth 0.66 0.60 0.45
//# out height number
//# out rough number
vec4 sandbag(vec3 p, float threads, float holes, float bulge, vec3 tint, out float height, out float rough) {
    vec2 uv = face(p), q = min(abs(uv), vec2(1.0)), t = fract(uv * threads); float b = 1.0 - bulge * pow(max(q.x, q.y), 4.0), k = step(0.5, t.x) * step(0.5, t.y), n = n2(uv * 5.0, 74);
    height = sat(0.35 + 0.35 * k + 0.3 * n); rough = 1.0;
    return vec4(tint * b * (0.85 + holes * k + 0.1 * n), 1.0);
}

// ---------------------------------------------------------------- built

//# node bricks | Brick wall | Built | breakit
//# about Rough clay bricks in shifted rows with sandy mortar.
//# use surface
//# knob scale Scale 0.1 3 0.65
//# knob joint Mortar_width 0 4 1
//# knob vary Color_variation 0 2 1
//# knob rougher Pits 0 1 0.6
//# color tint Brick 0.62 0.40 0.32
//# color mortar Mortar 0.47 0.45 0.41
//# out height number
//# out rough number
vec4 bricks(vec3 p, float scale, float joint, float vary, float rougher, vec3 tint, vec3 mortar, out float height, out float rough) {
    vec2 u = face(p) * scale; vec3 g3 = p * scale / 0.35; float n = f3(g3 * 8.0, 4, 1.0), g = f3(g3 * 60.0, 2, 5.0); vec3 pw = w3(g3 * 26.0); float pit = ss(0.22, 0.05, pw.x) * step(0.55, pw.z);
    float al = u.x / 0.215, y = u.y / 0.075, row = floor(y); al += 0.5 * mod(row, 2.0); vec2 c = vec2(fract(al), fract(y)), q = min(c, 1.0 - c) * vec2(0.215, 0.075); float h = hc(vec2(al, row), 5), w = px * scale;
    vec3 a = tint * 0.68 * (0.55 + 0.7 * n) * (0.8 + 0.4 * g); a = mix(a, a * 0.3, pit * rougher); a *= 1.0 + (mix(0.62, 1.30, h) - 1.0) * vary;
    float hh = sat(0.45 * n + 0.35 * g - 0.5 * pit * rougher + 0.3), mt = joint > 0.01 ? 1.0 - ss(0.0045 * joint, 0.0062 * joint + w, min(q.x, q.y) + (hh - 0.5) * 0.003) : 0.0;
    height = sat(mix(0.55 + 0.45 * hh, 0.1 + 0.2 * g, mt)); rough = 0.92;
    return vec4(mix(a * 1.4, mortar * (0.65 + 0.5 * hh), mt), 1.0);
}

//# node shingles | Roof shingles | Built | breakit
//# about Overlapping gritty roof tabs in shifted rows.
//# use surface
//# knob scale Scale 0.1 3 0.6
//# knob grit Grit 0 1 0.8
//# knob vary Color_variation 0 1 0.45
//# knob gap Gap_width 0 0.15 0.03
//# color tint Shingles 0.42 0.34 0.30
//# out height number
//# out rough number
vec4 shingles(vec3 p, float scale, float grit, float vary, float gap, vec3 tint, out float height, out float rough) {
    vec2 u = face(p) * scale; float y = u.y * 7.0, ro = floor(y), fy = y - ro, x = u.x * 6.0 + mod(ro, 2.0) * 0.5 + 0.12 * hc(vec2(ro, 1.0), 2), fx = fract(x);
    float gp = ss(gap + 0.008, gap - 0.008, min(fx, 1.0 - fx)) * step(0.12, fy), ed = ss(0.0, 0.07, fy), gr = hc(u * 260.0, 3), n = fb2(u * 9.0, 4, 3), tn = hc(vec2(x, ro), 5);
    vec3 c = tint * 1.6 * (0.845 + vary * (tn - 0.5)) * (0.95 + grit * (gr - 0.5)) * (0.8 + 0.4 * n) * 0.8; c *= (1.0 - 0.75 * gp) * mix(0.45, 1.0, ed);
    height = sat((1.0 - fy) * 0.75 * ed - 0.4 * gp + 0.15 * gr * grit + 0.1); rough = 0.95;
    return vec4(c, 1.0);
}

//# node field_wall | Field stone wall | Built | awalk
//# about A wall of rounded field stones with dark gaps and moss.
//# use surface
//# knob scale Scale 0.1 1.5 0.35
//# knob gap Gap_width 0.2 3 1
//# knob moss Moss 0 1 0.6
//# color dark Dark_stones 0.44 0.43 0.41
//# color pale Pale_stones 0.72 0.68 0.60
//# color mortar Gaps 0.085 0.080 0.065
//# color green Moss_color 0.34 0.39 0.19
//# out height number
//# out rough number
vec4 field_wall(vec3 p, float scale, float gap, float moss, vec3 dark, vec3 pale, vec3 mortar, vec3 green, out float height, out float rough) {
    vec2 uv = face(p) * scale, id; float fine = fb2(uv * 64.0, 3, 945); vec2 q = uv + (vec2(fb2(uv * 6.0, 4, 151), fb2(uv * 6.0, 4, 652)) - 0.5) * 0.035; vec4 v = vor(q * vec2(6.0, 11.0), 0.75, 152, id);
    vec3 c = mix(dark, pale, hc(id, 156)) * (0.8 + 0.4 * fine) * (0.7 + 0.3 * ss(0.0, 0.22, v.y)); float k = ss(0.02 * gap, 0.09 * gap, v.y); c = mix(mortar, c, k);
    float m = moss * ss(0.57, 0.66, fb2(uv * 6.0, 4, 157)); c = mix(c, green * (0.4 + 0.9 * fine), m);
    height = sat((ss(0.0, 0.22, v.y) * 1.2 + hc(id, 153) * 0.4 + fb2(uv * 32.0, 4, 155) * 0.25) * 0.55); rough = 0.92;
    return vec4(c, 1.0);
}

//# node board_concrete | Board-marked concrete | Built | mindfuck-sp
//# about Bunker concrete with plank marks, round holes and rain streaks.
//# use surface
//# knob scale Scale 0.3 6 1.6
//# knob boards Boards 1 10 3.3
//# knob holes Holes 0 1 0.25
//# knob streaks Streaks 0 1 0.16
//# color tint Concrete 0.58 0.57 0.54
//# out height number
//# out rough number
vec4 board_concrete(vec3 p, float scale, float boards, float holes, float streaks, vec3 tint, out float height, out float rough) {
    vec2 uv = face(p) * scale; float y = uv.y * boards, pl = fract(y), ph = hc(vec2(y, floor(uv.x * 0.5)), 11), a = vnoise(p * scale * 12.0);
    float ln = ss(0.92, 1.0, pl), t = 0.86 + 0.10 * ph + 0.08 * a - 0.10 * ln, k = ss(0.05, 0.04, length((fract(uv * vec2(0.5, 0.75)) - 0.5) * vec2(2.0, 1.33))); t -= holes * k;
    if (abs(gO.y) < 0.7) t -= streaks * n2(vec2(uv.x * 3.0, uv.y * 0.25), 12);
    height = sat(0.5 + 0.15 * ph + 0.1 * a - 0.2 * ln - 0.45 * k * step(0.001, holes)); rough = 0.9;
    return vec4(tint * t, 1.0);
}

//# node grimy_tiles | Grimy tiles | Built | cooking-hanma
//# about Glazed kitchen tiles with filth creeping out of the gaps.
//# use surface
//# knob scale Scale 0.1 3 0.5
//# knob gap Gap_width 0.01 0.2 0.06
//# knob filth Filth 0 1 0.5
//# color tint Tiles 0.86 0.88 0.84
//# color grime Grime 0.05 0.04 0.02
//# color smear Smears 0.09 0.005 0.005
//# out height number
//# out rough number
vec4 grimy_tiles(vec3 p, float scale, float gap, float filth, vec3 tint, vec3 grime, vec3 smear, out float height, out float rough) {
    vec2 w = face(p) * scale, q = w * 9.0, f = fract(q); float g = ss(0.0, gap, f.x) * ss(1.0, 1.0 - gap, f.x) * ss(0.0, gap, f.y) * ss(1.0, 1.0 - gap, f.y);
    vec3 c = tint * (0.93 + 0.07 * hc(q, 4)); c = mix(c * 0.55, c, g);
    float fm = n2(w * 2.5, 30) * 0.5 + n2(w * 5.075, 31) * 0.3 + n2(w * 10.25, 32) * 0.2, d = ss(0.55, 0.85, fm + (1.0 - g) * 0.3) * ss(0.0, 1.0, filth) * 0.85;
    c = mix(c, mix(grime, smear, ss(0.4, 0.7, vnoise(p * scale * 3.0 + 40.0))), d);
    height = 0.15 + 0.7 * g; rough = mix(mix(0.9, 0.12, g), 0.8, d);
    return vec4(c, 1.0);
}

//# node marble_floor | Marble checkers | Built | wrap
//# about Polished black and white marble squares.
//# use surface
//# knob scale Scale 0.3 8 1.5
//# knob veins Veins 0 2 1
//# knob gap Gap_width 0 0.05 0.012
//# color dark Dark_marble 0.055 0.060 0.062
//# color pale Pale_marble 0.80 0.77 0.71
//# out height number
//# out rough number
vec4 marble_floor(vec3 p, float scale, float veins, float gap, vec3 dark, vec3 pale, out float height, out float rough) {
    vec2 q = face(p) * scale, i = floor(q); bool d = mod(i.x + i.y, 2.0) > 0.5; float t = wf(p * scale * 2.2 + (d ? 9.0 : 0.0)), ve = ss(0.06, 0.0, abs(t - 0.5)) * veins;
    vec3 c = d ? dark + ve * 0.10 : pale - ve * 0.20 + (t - 0.5) * 0.12; float k = ss(0.0, gap + px * scale, edge2(q - i));
    height = 0.3 + 0.4 * k; rough = 0.1;
    return vec4(max(c * mix(0.7, 1.0, k), vec3(0.0)), 1.0);
}

//# node facade | Building front | Built | carland
//# about Rows of windows on an office, a glass tower or a brick block, some of them lit.
//# use surface
//# knob scale Meters 3 60 14
//# choice kind Kind Office|Glass_tower|Brick_block 0
//# knob night Night 0 1 0.6
//# knob lit Lit_windows 0 1 0.3
//# color tint Wall 0.62 0.58 0.52
//# color glass Glass 0.06 0.08 0.105
//# out height number
//# out rough number
//# out metal number
//# out glow color
vec4 facade(vec3 p, float scale, float kind, float night, float lit, vec3 tint, vec3 glass, out float height, out float rough, out float metal, out vec4 glow) {
    int k = int(kind + 0.5); vec2 m = face(p) * scale; glow = vec4(0.0, 0.0, 0.0, 1.0); metal = 0.0;
    if (gO.y > 0.7) { height = 0.5; rough = 0.95; return vec4(vec3(0.16, 0.16, 0.17) * (0.8 + 0.3 * n2(m * 0.4, 12)), 1.0); }
    float pitch = k == 1 ? 1.6 : k == 2 ? 3.6 : 3.0, u = m.x / pitch, y = m.y / 3.6, w = 0.004 + px * scale / 3.0;
    float win = k == 1 ? bar(u, 0.07, 1.1, w) * bar(y, 0.1, 1.1, w) : k == 2 ? bar(u, 0.3, 0.7, w) * bar(y, 0.25, 0.8, w) : bar(u, 0.12, 0.88, w) * bar(y, 0.22, 0.85, w);
    vec3 c = k == 1 ? tint * 0.9 : tint;
    if (k == 2) { float by = m.y * 6.0, br = floor(by), bx = m.x * 2.2 + mod(br, 2.0) * 0.5; c *= mix(0.7, 1.0, bar(bx, 0.06, 1.1, 0.02) * bar(by, 0.12, 1.1, 0.04)) * (0.85 + 0.2 * hc(vec2(bx, br), 13)); }
    float id = hc(vec2(u, y), 47), hu = fract(id * 13.7); vec3 warm = hu < 0.55 ? vec3(1.0, 0.68, 0.3) : hu < 0.88 ? vec3(1.0, 0.38, 0.14) : vec3(0.25, 0.9, 0.85);
    c = mix(c, glass * (0.85 + 0.6 * id), win); glow.rgb = warm * step(id, lit) * (0.55 + 0.75 * fract(id * 7.3)) * ss(0.15, 0.7, night) * win;
    height = 0.8 - 0.5 * win; rough = mix(0.85, 0.05, win);
    return vec4(c, 1.0);
}

//# node solar | Solar cells | Built | spak
//# about Dark blue solar cells in a bright metal grid.
//# use surface
//# knob scale Scale 0.1 4 0.8
//# knob grid Grid_width 0.01 0.2 0.05
//# knob lines Fine_lines 0 1 0.25
//# color cell Cells 0.025 0.045 0.13
//# color wire Grid 0.62 0.64 0.68
//# out height number
//# out rough number
//# out metal number
vec4 solar(vec3 p, float scale, float grid, float lines, vec3 cell, vec3 wire, out float height, out float rough, out float metal) {
    vec2 q = face(p) * scale / 0.16, i = floor(q); float w = 0.004 + px * scale / 0.16, k = ss(grid - w, grid + w, edge2(q - i)), fine = (1.0 - ss(0.04 - w, 0.04 + w, abs(fract(q.y * 4.0) - 0.5))) * lines;
    vec3 c = mix(wire, cell * (0.85 + 0.3 * rnd2(i)), k) + fine * 0.05;
    height = 0.7 - 0.3 * k; rough = mix(0.35, 0.12, k); metal = mix(0.9, 0.15, k);
    return vec4(c, 1.0);
}

//# node crt | Old screen | Built | mindfuck-sp
//# about A glowing tube screen with lines, noise and a rolling bar.
//# use surface
//# knob lines Lines 5 100 28
//# knob hiss Static 0 1 0.4
//# knob roll Rolling_bar 0 1 0.2
//# knob bright Brightness 0 4 1
//# color tint Glow 0.25 0.95 0.45
//# out rough number
//# out glow color
vec4 crt(vec3 p, float lines, float hiss,float roll, float bright, vec3 tint, out float rough, out vec4 glow) {
    vec2 uv = face(p); float sl = 0.65 + 0.35 * step(0.5, fract(uv.y * lines)), rl = 1.0 - roll + roll * sin(uv.y * 3.0 - time * 3.0), nz = hc(uv * 40.0, 100 + int(time * 20.0));
    glow = vec4(tint * (1.0 - hiss + hiss * nz) * sl * rl * (0.85 + 0.15 * sin(time * 31.0)) * bright, 1.0); rough = 0.1;
    return vec4(vec3(0.02), 1.0);
}

//# node texels | Blocky texture | Built | krang
//# about Chunky pixels of an old game: grass, dirt, stone, planks or leaves.
//# use surface
//# knob scale Pixels 4 64 14
//# choice kind Kind Grass|Dirt|Stone|Wood|Leaves 2
//# knob contrast Contrast 0 3 1
//# color tint Color 0.62 0.62 0.66
//# out height number
//# out rough number
vec4 texels(vec3 p, float scale, float kind, float contrast, vec3 tint, out float height, out float rough) {
    vec2 q = floor(face(p) * scale); float r = rnd2(q), r2 = rnd2(floor(q / 4.0) + 7.0), v = 1.0; int k = int(kind + 0.5); bool top = abs(gO.y) > max(abs(gO.x), abs(gO.z));
    if (k == 0) v = 0.9 + 0.12 * r + (r > 0.9 ? 0.12 : 0.0) - (r2 < 0.25 ? 0.07 : 0.0);
    else if (k == 1) { float s = rnd2(vec2(floor(q.y / 2.0), 3.0)); v = 0.84 + 0.14 * r + 0.1 * (s - 0.5); }
    else if (k == 2) { float row = floor(q.y / 4.0), bx = q.x + (mod(row, 2.0) > 0.5 ? 4.0 : 0.0); bool j = mod(q.y, 4.0) < 0.5 || mod(bx, 8.0) < 0.5; v = j ? 0.68 : 0.86 + 0.1 * rnd2(vec2(floor(bx / 8.0), row)) + 0.08 * r; }
    else if (k == 3) { vec2 w = top ? q.yx : q; float pv = rnd2(vec2(floor(w.x / 5.0), 1.0)), gr = rnd2(vec2(w.x, floor(w.y / 3.0))); v = mod(w.x, 5.0) < 0.5 ? 0.62 : 0.86 + 0.1 * pv + 0.07 * gr; }
    else v = r > 0.72 ? 1.16 : r < 0.28 ? 0.78 : 0.95;
    height = sat((v - 0.6) / 0.6); rough = 0.95;
    return vec4(tint * max(0.93 + (v - 0.93) * contrast, 0.0), 1.0);
}

// ---------------------------------------------------------------- strange

//# node pearl | Mother of pearl | Strange | wrap
//# about A shell sheen whose colors slide as you look from another side.
//# use surface
//# knob scale Scale 0.2 8 1
//# knob bands Color_change 0 4 0.9
//# knob strength Strength 0 1 0.62
//# color tint Shell 0.80 0.78 0.76
//# out rough number
vec4 pearl(vec3 p, float scale, float bands, float strength, vec3 tint, out float rough) {
    vec3 q = hue(dot(gN, gV) * bands + vnoise(p * 3.0 * scale) * 0.5);
    rough = 0.15;
    return vec4(mix(tint, tint * q * 1.9 + q * 0.05, strength), 1.0);
}

//# node opal | Black opal | Strange | wrap
//# about A dark stone full of colored flakes that flash as you move.
//# use surface
//# knob scale Scale 0.05 2 0.3
//# knob fire Fire 0 3 1
//# knob shift Color_shift 0 3 0.7
//# knob small Small_flakes 0 1 0.22
//# color base Stone 0.012 0.016 0.035
//# out height number
//# out rough number
vec4 opal(vec3 p, float scale, float fire, float shift, float small, vec3 base, out float height, out float rough) {
    vec3 q0 = p * scale, a = cells(q0 * 24.0 + vnoise(q0 * 9.0) * 1.5), b = cells(q0 * 41.0 + 5.0); float fc = dot(gN, gV);
    vec3 w = hue(0.18 + a.z * 0.55 + fc * shift), w2 = hue(0.3 + b.z * 0.5 + fc * shift * 1.57); float g = ss(0.2, 0.9, fract(a.z * 7.3) + 0.35 * sin(dot(gV, vec3(9.0, 7.0, 11.0)) + a.z * 20.0));
    vec3 c = mix(base, w * w * 0.85 * fire, sat(g * ss(0.0, 0.25, a.y - a.x))) + w2 * w2 * small * step(0.55, b.z);
    height = 0.5; rough = 0.06;
    return vec4(c, 1.0);
}

//# node glaze | Crackled glaze | Strange | wrap
//# about Old glazed pottery covered in fine dark cracks.
//# use surface
//# knob scale Scale 0.3 8 1.3
//# knob width Crack_width 0.005 0.2 0.05
//# knob depth Crack_strength 0 1 0.7
//# color tint Glaze 0.58 0.74 0.66
//# out height number
//# out rough number
vec4 glaze(vec3 p, float scale, float width, float depth, vec3 tint, out float height, out float rough) {
    float t = wf(p * 3.0 * scale + 7.0), k = ss(width, 0.0, abs(t - 0.5)) * depth; vec3 c = tint * (0.9 + 0.2 * t);
    height = 0.6 - 0.25 * k; rough = 0.16;
    return vec4(mix(c, c * 0.62, k), 1.0);
}

//# node coil | Heating coil | Strange | mercury
//# about Glowing hot bends of wire on a black plate.
//# use surface
//# knob scale Scale 0.2 4 0.8
//# knob turns Turns 2 20 8
//# knob bend Bend 0 4 1.5
//# knob heat Heat 0 2 1
//# color plate Plate 0.05 0.04 0.04
//# color hot Glow 1 0.17 0.015
//# out height number
//# out rough number
//# out metal number
//# out glow color
vec4 coil(vec3 p, float scale, float turns, float bend, float heat, vec3 plate, vec3 hot, out float height, out float rough, out float metal, out vec4 glow) {
    vec2 w = face(p) * scale; float cz = sin(w.y * PI * turns + bend * sin(w.x * PI)), c = ss(0.35, 0.85, cz), b = 0.8 + 0.2 * sin(time * 2.3 + w.x);
    height = 0.2 + 0.7 * ss(0.2, 1.0, cz); rough = 0.6; metal = 0.0; glow = vec4((hot * c * 3.0 * b + vec3(1.0, 0.25, 0.03) * 0.10) * heat, 1.0);
    return vec4(plate, 1.0);
}

//# node portal | Whirling portal | Strange | mercury
//# about Glowing spiral arms turning around a bright middle.
//# use surface
//# knob scale Scale 0.3 4 1.1
//# knob arms Arms 1 9 3 1
//# knob twist Twist 0 20 7
//# knob speed Speed -10 10 4
//# knob power Power 0 2 1
//# color base Dark 0.012 0.012 0.020
//# color tint Glow 0.50 0.32 1
//# out rough number
//# out glow color
vec4 portal(vec3 p, float scale, float arms, float twist, float speed, float power, vec3 base, vec3 tint, out float rough, out vec4 glow) {
    vec2 v = face(p) * scale; float r = length(v) + 0.001, a = 0.5 + 0.5 * sin(atan(v.y, v.x) * floor(arms + 0.5) + twist * log(r + 0.12) + time * speed); a = a * a * a;
    glow = vec4(tint * (a * ss(1.15, 0.2, r) * 1.3 + 0.9 * exp(-r * r * 14.0)) * power, 1.0); rough = 0.12;
    return vec4(base, 1.0);
}

//# node crumble | Crumbling plates | Strange | mercury
//# about Sandy plates coming apart, with light in the cracks.
//# use surface
//# knob scale Scale 0.3 6 1.6
//# knob open Crack_width 0 1 0.5
//# knob light Glow 0 5 1.6
//# color tint Plates 0.40 0.30 0.19
//# color hot Glow_color 1 0.35 0.06
//# out height number
//# out rough number
//# out metal number
//# out glow color
vec4 crumble(vec3 p, float scale, float open, float light, vec3 tint, vec3 hot, out float height, out float rough, out float metal, out vec4 glow) {
    vec3 q = p * scale * 2.6; q += 0.35 * vec3(vnoise(q * 1.3), vnoise(q * 1.3 + 9.0), vnoise(q * 1.3 + 21.0)); vec3 w = cells(q); float e = w.y - w.x, cr = ss(0.05 + 0.14 * open, 0.01, e);
    height = sat(ss(0.0, 0.2, e) * 0.7 + 0.2 * w.z); rough = 0.85; metal = 0.0; glow = vec4(hot * cr * open * light, 1.0);
    return vec4(tint * (0.75 + 0.35 * w.z) * (1.0 - 0.85 * cr) * (1.0 - 0.35 * open), 1.0);
}

//# node lava | Lava | Strange | awalk
//# about A dark crust with the melt moving under it.
//# use surface
//# knob scale Scale 0.3 6 1.5
//# knob cracks Crack_width 0.1 3 1
//# knob melt Open_melt 0 1 0.4
//# knob speed Speed 0 5 1
//# knob bright Brightness 0 3 1
//# color crust Crust 0.090 0.070 0.064
//# color hot Cracks 1 0.226 0.021
//# color hotter Melt 1 0.30 0.032
//# out height number
//# out rough number
//# out metal number
//# out glow color
vec4 lava(vec3 p, float scale, float cracks, float melt, float speed, float bright, vec3 crust, vec3 hot, vec3 hotter, out float height, out float rough, out float metal, out vec4 glow) {
    vec3 q = p * scale; float t = time * speed; vec3 dr = vec3(t * 0.022, t * 0.012, 0.0); float r1 = f3(q * 1.2 + dr, 3, 1.0), b1 = f3(q * 1.5 + dr, 3, 5.0), b2 = f3(q * 4.6 + r1 * 1.2 - t * 0.02, 3, 9.0), r2 = f3(q * 4.6 - t * 0.02, 2, 12.0);
    float cr = ss(0.035 * cracks, 0.0, abs(b1 - 0.5)) + 0.55 * ss(0.03 * cracks, 0.0, abs(b2 - 0.5)), lo = 0.85 - 0.6 * melt, h = ss(lo, lo + 0.1, r1 * 0.7 + r2 * 0.3), ash = f3(q * 14.0, 4, 15.0);
    glow = vec4((hot * 4.2 * cr + hotter * 5.0 * h + vec3(0.30, 0.045, 0.008)) * bright, 1.0); height = sat(0.35 + 0.6 * ash - 0.3 * cr - 0.4 * h); rough = 0.85; metal = 0.0;
    return vec4(crust * (0.5 + ash), 1.0);
}

float mapH(vec2 q) { return fbm(vec3(q, 4.7), 4); }
//# node paper_map | War map | Strange | warr
//# about An inked paper map with height lines, little woods and water.
//# use surface
//# knob scale Scale 0.3 6 1.3
//# knob lines Height_lines 4 80 26
//# knob detail Symbol_size 0.3 4 1
//# knob woods Woods 0 1 0.45
//# knob water Water 0 1 0.42
//# color paper Paper 0.80 0.72 0.55
//# color ink Ink 0.22 0.13 0.08
//# color sea Water_ink 0.12 0.25 0.50
//# out rough number
vec4 paper_map(vec3 p, float scale, float lines, float detail, float woods, float water, vec3 paper, vec3 ink, vec3 sea, out float rough) {
    vec2 f = face(p), q = f * scale, uv = f * 60.0 / detail; float e = max(px, 0.0005) * scale, h = mapH(q), hh = h * lines;
    float dx = (mapH(q + vec2(e, 0.0)) - h) * lines, dy = (mapH(q + vec2(0.0, e)) - h) * lines, fw = max(length(vec2(dx, dy)), 0.001);
    vec3 c = paper * (0.95 + rnd2(floor(f * 90.0)) * 0.06 + rnd2(floor(f * 15.0)) * 0.05), i = ink;
    float k = (1.0 - ss(0.4, 1.2, abs(fract(hh + 0.5) - 0.5) / fw)) * (mod(floor(hh + 0.5), 4.0) < 0.5 ? 0.55 : 0.3);
    if (h < water) { if (sin(uv.y * 1.6 + sin(uv.x * 0.6) * 1.5) > 0.85) k = max(k, 0.35); i = sea; c = mix(c, c * vec3(0.78, 0.90, 1.0), 0.6); }
    else if (vnoise(vec3(q * 2.3, 9.0)) < woods * 0.9) { float r = length(fract(uv / 3.0) - 0.5); if (r > 0.22 && r < 0.34) k = max(k, 0.5); }
    rough = 0.95;
    return vec4(mix(c, i, k), 1.0);
}

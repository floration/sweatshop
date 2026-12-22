#version 460
// bake.frag - paints every texture in the game once, at start-up: seamless 1024 px surfaces, and cut-out cards with a whole
// plant on each. Colour in rgb. Alpha is height on surfaces, glass on the building fronts, and the cut-out on cards.
layout(location = 0) in vec2 q; layout(location = 0) out vec4 o;
layout(constant_id = 0) const int LAYER = 0; layout(constant_id = 1) const int CARD = 0;     // one small program per picture
const float PI = 3.14159265;
uint pcg(uint v) { v = v * 747796405u + 2891336453u; uint w = ((v >> ((v >> 28u) + 4u)) ^ v) * 277803737u; return (w >> 22u) ^ w; }
float H(int a, int b, int s) { return float(pcg(uint(a) * 0x9E3779B1u ^ uint(b) * 0x85EBCA77u ^ (uint(s) + 9u) * 0xC2B2AE3Du)) / 4294967295.0; }
int wr(int a, int p) { return (a + p * 64) % p; }
float sat(float x) { return clamp(x, 0.0, 1.0); }
float lum(vec3 c) { return dot(c, vec3(0.3, 0.6, 0.1)); }

// ---- noise that wraps after per cells
float vn(vec2 p, ivec2 per, int s) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); f = f * f * f * (f * (f * 6.0 - 15.0) + 10.0);
    int x0 = wr(i.x, per.x), x1 = wr(i.x + 1, per.x), y0 = wr(i.y, per.y), y1 = wr(i.y + 1, per.y);
    return mix(mix(H(x0, y0, s), H(x1, y0, s), f.x), mix(H(x0, y1, s), H(x1, y1, s), f.x), f.y);
}
float fb(vec2 uv, ivec2 per, int oct, int s) { float a = 0.5, r = 0.0, n = 0.0; for (int i = 0; i < oct; i++) { r += a * vn(uv * vec2(per), per, s + i * 31); n += a; a *= 0.55; per *= 2; } return r / n; }
float fb(vec2 uv, int per, int oct, int s) { return fb(uv, ivec2(per), oct, s); }
vec2 warp(vec2 uv, int per, float k, int s) { return uv + (vec2(fb(uv, per, 4, s), fb(uv, per, 4, s + 501)) - 0.5) * k; }
struct Cell { float f1, e; vec2 r; int x, y; };     // distance to the middle, distance to the edge, the way to the middle, which cell
Cell vor(vec2 p, ivec2 per, float jit, int s) {
    ivec2 i = ivec2(floor(p)); vec2 f = fract(p); Cell c; float b = 1e9; vec2 mr = vec2(0.0); ivec2 mg = ivec2(0);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { ivec2 g = ivec2(x, y); int a = wr(i.x + x, per.x), d = wr(i.y + y, per.y); vec2 r = vec2(g) + 0.5 + (vec2(H(a, d, s), H(a, d, s + 7)) - 0.5) * jit - f; float l = dot(r, r); if (l < b) { b = l; mr = r; mg = g; c.x = a; c.y = d; } }
    float e = 9.0;
    for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) { ivec2 g = mg + ivec2(x, y); int a = wr(i.x + g.x, per.x), d = wr(i.y + g.y, per.y); vec2 r = vec2(g) + 0.5 + (vec2(H(a, d, s), H(a, d, s + 7)) - 0.5) * jit - f; vec2 k = r - mr; if (dot(k, k) > 1e-5) e = min(e, dot(0.5 * (mr + r), normalize(k))); }
    c.f1 = sqrt(b); c.e = e; c.r = mr; return c;
}
const vec2 LD = vec2(-0.55, -0.83);     // where the light in the paintings comes from: up and to the left

// ---- strokes laid on a jittered grid, many layers deep. x: how far along the stroke, y: across, z: its own number, w: how deep down
vec4 strokes(vec2 uv, int per, int layers, float L, float W, float up, int s) {
    for (int l = 0; l < layers; l++) {
        vec2 p = uv * float(per) + vec2(H(l, 1, s), H(l, 2, s)) * float(per); ivec2 i = ivec2(floor(p)); vec2 f = fract(p); float best = -1.0; vec4 r = vec4(0.0);
        for (int y = -2; y <= 2; y++) for (int x = -2; x <= 2; x++) {
            int a = wr(i.x + x, per), b = wr(i.y + y, per); vec2 c = vec2(x, y) + vec2(H(a, b, s + l * 9 + 1), H(a, b, s + l * 9 + 2)) - f; float an = mix(H(a, b, s + l * 9 + 3) * 2.0 * PI, -0.5 * PI + (H(a, b, s + l * 9 + 3) - 0.5) * 2.2, up);
            vec2 d = -c, dir = vec2(cos(an), sin(an)); float len = L * (0.6 + 0.7 * H(a, b, s + l * 9 + 4)), t = dot(d, dir) / len, ac = dot(d, vec2(-dir.y, dir.x)) - 0.12 * len * t * t * (H(a, b, s + l * 9 + 5) - 0.5) * 4.0; float w = W * pow(max(sin(PI * clamp(t * 0.85 + 0.12, 0.0, 1.0)), 0.0), 0.7);
            float pr = H(a, b, s + l * 9 + 6); if (t > 0.0 && t < 1.0 && abs(ac) < w && pr > best) { best = pr; r = vec4(t, ac / w, H(a, b, s + l * 9 + 8), float(l) / float(layers)); } }
        if (best >= 0.0) return r;
    }
    return vec4(0.0, 0.0, 0.0, 2.0);
}
void stones(vec2 uv, int per, float prob, float rad, int s, vec3 c0, vec3 c1, inout vec3 col, inout float h) {
    Cell v = vor(uv * float(per), ivec2(per), 0.8, s); if (H(v.x, v.y, s + 3) > prob) return;
    float a = atan(v.r.y, v.r.x), R = rad * (0.55 + 0.6 * H(v.x, v.y, s + 4)) * (1.0 + 0.13 * sin(a * 3.0 + H(v.x, v.y, s) * 6.0) + 0.08 * sin(a * 5.0)); float d = v.f1 / R;
    vec2 sh = v.r + LD * 0.16 * R / rad; if (length(sh) / R < 1.05 && d >= 1.0) col *= 0.55;
    if (d < 1.0) { float k = sqrt(1.0 - d * d), l = 0.55 + 0.45 * dot(normalize(vec3(-v.r / R, k)), normalize(vec3(LD, 0.7))); col = mix(c0, c1, H(v.x, v.y, s + 5)) * (0.45 + 0.75 * l) * (0.85 + 0.3 * vn(uv * 256.0, ivec2(256), s)); h = max(h, 0.5 + 0.5 * k); }
}

// ---- heights for the surfaces that get their light from their own shape
float slabs(vec2 uv, ivec2 per, float k, int s) { Cell v = vor(uv * vec2(per), per, 0.95, s); vec2 t = vec2(H(v.x, v.y, s + 11), H(v.x, v.y, s + 12)) - 0.5; return (dot(v.r, t) * 1.5 + H(v.x, v.y, s + 13) * 0.8) * k; }
float height(int m, vec2 uv) {
    if (m == 7) { vec2 p = warp(uv, 4, 0.10, 71); return slabs(p, ivec2(3, 4), 1.0, 1) + slabs(warp(uv, 9, 0.03, 72), ivec2(8, 10), 0.42, 2) + slabs(uv, ivec2(21, 25), 0.17, 3) + fb(uv, 24, 5, 73) * 0.28; }
    if (m == 8) { float y = uv.y * 11.0 + (fb(uv, 2, 5, 81) - 0.5) * 1.7; int b = int(floor(y)); float f = fract(y), a = H(wr(b, 11), 5, 82), c = H(wr(b + 1, 11), 5, 82); float y2 = y * 5.0; int b2 = int(floor(y2)); return mix(a, c, smoothstep(0.86, 0.97, f)) * 0.95 + H(wr(b2, 55), 6, 82) * 0.20 + fb(uv, ivec2(14, 3), 5, 83) * 0.50 + slabs(uv, ivec2(7, 12), 0.22, 84); }
    if (m == 10) { vec2 p = warp(uv, 5, 0.05, 101); Cell v = vor(p * vec2(9.0, 3.0), ivec2(9, 3), 0.95, 102); return smoothstep(0.0, 0.30, v.e) * 0.8 + fb(uv, ivec2(40, 5), 4, 103) * 0.6; }
    if (m == 15) { vec2 p = warp(uv, 6, 0.035, 151); Cell v = vor(p * vec2(6.0, 11.0), ivec2(6, 11), 0.75, 152); return smoothstep(0.0, 0.22, v.e) * 1.2 + H(v.x, v.y, 153) * 0.4 + slabs(uv, ivec2(20, 24), 0.18, 154) + fb(uv, 32, 4, 155) * 0.25; }
    if (m == 16) { vec2 p = warp(uv, 5, 0.09, 161); Cell v = vor(p * 7.0, ivec2(7), 0.95, 162); return smoothstep(0.0, 0.10, v.e) * 0.5 + fb(uv, 6, 6, 163) * 1.1 + smoothstep(0.35, 0.10, fb(uv, 48, 3, 164)) * -0.5; }
    return 0.0;
}
float shade(int m, vec2 uv, float k, out float h) { float e = 1.5 / 1024.0; h = height(m, uv); vec2 g = vec2(height(m, uv + vec2(e, 0.0)) - h, height(m, uv + vec2(0.0, e)) - h) / e; vec3 n = normalize(vec3(-g * k, 1.0)); return dot(n, normalize(vec3(LD, 0.95))); }

vec3 brick(vec2 uv, int rows, int cols, int s, out float h) {     // about 0.5 grey, to be tinted
    float y = uv.y * float(rows); int r = int(floor(y)); float x = uv.x * float(cols) + float(r % 2) * 0.5; int c = wr(int(floor(x)), cols); vec2 f = vec2(fract(x), fract(y)); vec2 d = min(f, 1.0 - f) * vec2(1.0, float(cols) / float(rows) * 1.0) ;
    float m = smoothstep(0.018, 0.045, min(d.x, d.y)); h = m; float t = H(c, r, s); vec3 b = mix(vec3(0.50, 0.42, 0.38), vec3(0.62, 0.55, 0.50), t) * (0.75 + 0.5 * fb(uv, 48, 3, s + 1)); if (t > 0.88) b *= 0.62; b *= 0.9 + 0.25 * smoothstep(0.25, 0.05, f.y) - 0.25 * smoothstep(0.75, 0.95, f.y);
    return mix(vec3(0.58, 0.56, 0.52) * (0.8 + 0.3 * fb(uv, 64, 2, s + 2)), b, m);
}

vec4 surface(int m, vec2 uv) {
    vec3 c = vec3(0.5); float h = 0.5, big = fb(uv, 3, 5, 900 + m), fine = fb(uv, 64, 3, 930 + m), px = H(int(uv.x * 1024.0), int(uv.y * 1024.0), 77);
    if (m == 0) {          // asphalt close up, 4 m
        Cell v = vor(uv * 120.0, ivec2(120), 0.9, 1); float t = H(v.x, v.y, 2); float k = smoothstep(0.02, 0.20, v.e); c = mix(vec3(0.36, 0.355, 0.35), vec3(0.66, 0.65, 0.62), t * t); if (t > 0.94) c = vec3(0.86, 0.83, 0.77); if (t < 0.10) c = vec3(0.26, 0.26, 0.28); c = mix(vec3(0.27, 0.27, 0.28), c, 0.35 + 0.65 * k); c *= 0.80 + 0.40 * big; c *= 0.9 + 0.2 * px; h = k * (0.5 + 0.5 * t);
    } else if (m == 1) {   // what years of lorries do to it, 15 m, around 0.5
        c = vec3(0.5) * (0.80 + 0.40 * big) * (0.90 + 0.20 * fb(uv, 14, 4, 10));
        for (int i = 0; i < 6; i++) { vec2 d = abs(fract(uv - vec2(H(i, 1, 20), H(i, 2, 20)) + 0.5) - 0.5) - vec2(0.05 + 0.11 * H(i, 3, 20), 0.07 + 0.14 * H(i, 4, 20)); float a = max(d.x, d.y) + (fb(uv, 40, 2, 21) - 0.5) * 0.006; if (a < 0.0) c = vec3(0.5) * (0.62 + 0.62 * H(i, 5, 20)) * (0.92 + 0.16 * fine); c *= 1.0 - 0.55 * smoothstep(0.0045, 0.002, abs(a)); }
        vec2 p = warp(uv, 6, 0.09, 22); Cell v = vor(p * 4.0, ivec2(4), 1.0, 23); float mk = smoothstep(0.42, 0.55, fb(uv, 4, 3, 24)); float tar = smoothstep(0.60, 0.64, fb(uv, 3, 2, 25)); c = mix(c, vec3(0.27, 0.27, 0.28), 0.60 * tar * smoothstep(0.022, 0.014, v.e + (fine - 0.5) * 0.01)); c *= 1.0 - 0.38 * mk * (1.0 - tar) * smoothstep(0.009, 0.003, v.e);
        Cell a2 = vor(warp(uv, 16, 0.03, 26) * 26.0, ivec2(26), 0.95, 27); c *= 1.0 - 0.32 * smoothstep(0.62, 0.70, fb(uv, 5, 4, 28)) * smoothstep(0.05, 0.02, a2.e);
        for (int i = 0; i < 5; i++) { vec2 d = fract(uv - vec2(H(i, 7, 20), H(i, 8, 20)) + 0.5) - 0.5; c *= 1.0 - 0.35 * smoothstep(0.035, 0.0, length(d * vec2(1.4, 0.7)) + (fb(uv, 20, 3, 29) - 0.5) * 0.03); } h = 0.5;
    } else if (m == 2) {   // worn flagstones, moss in the joints, 5 m
        vec2 p = warp(uv, 7, 0.035, 30); Cell v = vor(p * vec2(6.0, 7.0), ivec2(6, 7), 0.80, 31); float t = H(v.x, v.y, 32), e = v.e + (fb(uv, 40, 3, 33) - 0.5) * 0.045; float k = smoothstep(0.025, 0.075, e);
        c = mix(vec3(0.235, 0.225, 0.205), vec3(0.42, 0.40, 0.365), t) * mix(vec3(1.0), vec3(1.06, 1.0, 0.90), H(v.x, v.y, 34)); c *= 0.62 + 0.76 * fb(uv, 12, 6, 35 + v.x); c *= 0.86 + 0.28 * fine; vec2 dir = normalize(v.r + 1e-4); c *= 1.0 - 0.42 * dot(dir, LD) * smoothstep(0.17, 0.04, e);
        Cell cr = vor(warp(uv, 12, 0.05, 36) * 13.0, ivec2(13), 1.0, 37); c *= 1.0 - 0.42 * step(0.55, H(v.x, v.y, 38)) * smoothstep(0.03, 0.008, cr.e) * k; vec3 moss = mix(vec3(0.085, 0.070, 0.050), vec3(0.17, 0.18, 0.055), smoothstep(0.35, 0.6, fb(uv, 6, 4, 39))) * (0.55 + 0.9 * fine);
        c = mix(moss, c, k); h = k * (0.7 + 0.3 * t);
    } else if (m == 3 || m == 4) {   // grass, green or dry, 4 m
        bool dry = m == 4; vec4 s = strokes(uv, 44, 12, 1.55, 0.115, 0.35, 40 + m); vec3 g0 = dry ? vec3(0.21, 0.155, 0.065) : vec3(0.055, 0.095, 0.018), g1 = dry ? vec3(0.47, 0.375, 0.17) : vec3(0.20, 0.285, 0.060), g2 = dry ? vec3(0.20, 0.23, 0.075) : vec3(0.36, 0.34, 0.11);
        if (s.w > 1.0) { c = dry ? vec3(0.15, 0.105, 0.060) : vec3(0.050, 0.055, 0.022); h = 0.0; } else { c = mix(g0, g1, sat(0.25 + 0.75 * s.x)); if (s.z > 0.80) c = mix(c, g2, 0.75); c *= (0.70 + 0.6 * fract(s.z * 7.0)) * (1.0 - 0.62 * s.w) * (1.0 - 0.25 * s.y); h = 1.0 - s.w * 0.9; }
        c *= 0.70 + 0.60 * big; float cl = fb(uv, 9, 3, 47); c = mix(c, c * (dry ? vec3(0.80, 0.95, 0.70) : vec3(1.18, 1.04, 0.80)), smoothstep(0.5, 0.65, cl)); if (!dry) { float fl = step(0.9965, px) * step(0.55, cl); c = mix(c, vec3(0.75, 0.70, 0.30), fl); }
    } else if (m == 5) {   // sand, 5 m
        float w = fb(uv, 3, 4, 50), r = sin(2.0 * PI * (17.0 * uv.y + 2.0 * uv.x * 1.0 + 3.2 * w)); float a = smoothstep(0.30, 0.60, fb(uv, 4, 3, 51)); c = vec3(0.53, 0.375, 0.225) * (0.92 + 0.13 * r * a) * (0.80 + 0.40 * big); c *= 0.86 + 0.28 * px; h = 0.4 + 0.15 * r * a; stones(uv, 30, 0.07, 0.26, 52, vec3(0.36, 0.25, 0.17), vec3(0.62, 0.50, 0.38), c, h); stones(uv, 70, 0.10, 0.30, 53, vec3(0.30, 0.21, 0.14), vec3(0.62, 0.50, 0.38), c, h);
    } else if (m == 6) {   // dirt and gravel, about 0.5, 4 m
        c = vec3(0.50, 0.465, 0.43) * (0.60 + 0.80 * fb(uv, 7, 6, 60)) * (0.75 + 0.5 * px); h = 0.2 + 0.2 * big; c = mix(c, c * vec3(0.72, 0.68, 0.62), smoothstep(0.5, 0.62, big)); stones(uv, 90, 0.32, 0.36, 61, vec3(0.36, 0.34, 0.32), vec3(0.66, 0.62, 0.57), c, h); stones(uv, 42, 0.20, 0.36, 62, vec3(0.38, 0.36, 0.34), vec3(0.68, 0.64, 0.58), c, h); stones(uv, 15, 0.16, 0.33, 63, vec3(0.42, 0.40, 0.37), vec3(0.66, 0.62, 0.56), c, h);
    } else if (m == 7) {   // broken rock, about 0.5, 12 m
        float l = shade(7, uv, 0.050, h); c = mix(vec3(0.46, 0.45, 0.45), vec3(0.60, 0.565, 0.52), fb(uv, 5, 5, 74)) * (0.18 + 1.05 * max(l, 0.0)); Cell v = vor(warp(uv, 4, 0.10, 71) * vec2(3.0, 4.0), ivec2(3, 4), 0.95, 1); c *= 1.0 - 0.45 * smoothstep(0.030, 0.006, v.e + (fine - 0.5) * 0.03) * smoothstep(0.42, 0.60, fb(uv, 6, 3, 77)); Cell v2 = vor(warp(uv, 9, 0.03, 72) * vec2(8.0, 10.0), ivec2(8, 10), 0.95, 2); c *= 1.0 - 0.30 * smoothstep(0.05, 0.01, v2.e) * smoothstep(0.40, 0.62, fb(uv, 9, 3, 78)); c *= 0.80 + 0.40 * fb(uv, ivec2(18, 3), 4, 75); c = mix(c, vec3(0.42, 0.44, 0.28) * lum(c) * 2.0, 0.55 * smoothstep(0.58, 0.68, fb(uv, 7, 4, 76))); h *= 0.45;
    } else if (m == 8) {   // red rock in layers, about 0.5, 16 m
        float l = shade(8, uv, 0.045, h); float y = uv.y * 11.0 + (fb(uv, 2, 5, 81) - 0.5) * 1.7; int b = wr(int(floor(y)), 11); float t = H(b, 5, 85); c = t < 0.35 ? vec3(0.50, 0.43, 0.40) : t < 0.72 ? vec3(0.60, 0.52, 0.465) : t < 0.88 ? vec3(0.78, 0.71, 0.63) : vec3(0.42, 0.34, 0.32); c *= 0.85 + 0.30 * H(wr(int(floor(y * 5.0)), 55), 6, 86); c *= 0.22 + 0.98 * max(l, 0.0); c *= 1.0 - 0.40 * smoothstep(0.90, 0.98, fract(y)); float st = fb(uv, ivec2(30, 2), 5, 87); c *= mix(1.0, 0.62, smoothstep(0.52, 0.70, st)); Cell v = vor(warp(uv, 6, 0.06, 88) * vec2(5.0, 6.0), ivec2(5, 6), 0.9, 89); c *= 1.0 - 0.5 * smoothstep(0.028, 0.006, v.e); h *= 0.5;
    } else if (m == 9) { float d = fb(uv, ivec2(4, 7), 5, 90); c = vec3(0.80, 0.845, 0.92) * (0.86 + 0.22 * d) * (0.96 + 0.08 * px); if (px > 0.997) c = vec3(1.0); h = d;
    } else if (m == 10) { float l = shade(10, uv, 0.03, h); c = mix(vec3(0.36, 0.33, 0.31), vec3(0.66, 0.60, 0.55), sat(h * 0.8)) * (0.35 + 0.85 * max(l, 0.0)); c = mix(c, vec3(0.40, 0.46, 0.30) * lum(c) * 2.0, smoothstep(0.55, 0.70, fb(uv, 3, 4, 104)) * 0.6);
    } else if (m == 11) {  // weatherboards, about 0.5, 3 m
        float y = uv.y * 14.0; int b = int(floor(y)); float f = fract(y); vec2 g = uv + vec2(H(b, 1, 110), 0.0); float gr = fb(vec2(g.x, uv.y), ivec2(3, 112), 4, 111); c = vec3(0.56, 0.54, 0.51) * (0.78 + 0.22 * H(b, 2, 110)) * (0.72 + 0.56 * gr); c *= 1.0 - 0.55 * smoothstep(0.88, 0.99, f) - 0.35 * smoothstep(0.10, 0.0, f); float jx = abs(fract(uv.x * 2.0 + H(b, 3, 110)) - 0.5); c *= 1.0 - 0.6 * smoothstep(0.004, 0.001, jx); c *= 0.86 + 0.28 * big; h = 1.0 - f;
    } else if (m == 12) {  // roof shingles, about 0.5, 3 m
        float y = uv.y * 11.0; int r = int(floor(y)); float x = uv.x * 12.0 + 0.5 * float(r % 2) + 0.12 * (H(r, 1, 120) - 0.5); int k = wr(int(floor(x)), 12); vec2 f = vec2(fract(x), fract(y)); c = vec3(0.54, 0.52, 0.50) * (0.62 + 0.62 * H(k, r, 121)) * (0.76 + 0.48 * fb(uv, ivec2(80, 20), 3, 122)); c *= 1.0 - 0.60 * smoothstep(0.05, 0.02, min(f.x, 1.0 - f.x)); c *= 0.55 + 0.6 * smoothstep(0.0, 0.35, f.y) - 0.45 * smoothstep(0.90, 0.99, f.y); c = mix(c, vec3(0.33, 0.38, 0.20), 0.45 * smoothstep(0.56, 0.68, big)); h = f.y;
    } else if (m == 13) {  // concrete, about 0.5, 5 m
        c = vec3(0.52, 0.51, 0.49) * (0.74 + 0.52 * fb(uv, 4, 6, 130)) * (0.92 + 0.16 * px); float st = fb(uv, ivec2(22, 1), 4, 131); c *= mix(1.0, 0.66, smoothstep(0.50, 0.68, st) * smoothstep(0.35, 0.6, fb(uv, 3, 3, 132))); Cell v = vor(uv * 38.0, ivec2(38), 0.9, 133); if (H(v.x, v.y, 134) > 0.86) c *= 1.0 - 0.45 * smoothstep(0.16, 0.08, v.f1); Cell k = vor(warp(uv, 7, 0.08, 135) * 3.0, ivec2(3), 1.0, 136); c *= 1.0 - 0.5 * smoothstep(0.008, 0.002, k.e) * smoothstep(0.45, 0.55, fb(uv, 4, 2, 137)); h = 0.5;
    } else if (m == 14) { c = brick(uv, 28, 9, 140, h); c *= 0.82 + 0.36 * big;
    } else if (m == 15) {  // a wall of field stones, about 0.5, 3 m
        float l = shade(15, uv, 0.022, h); vec2 p = warp(uv, 6, 0.035, 151); Cell v = vor(p * vec2(6.0, 11.0), ivec2(6, 11), 0.75, 152); c = mix(vec3(0.44, 0.43, 0.41), vec3(0.72, 0.68, 0.60), H(v.x, v.y, 156)) * (0.28 + 0.92 * max(l, 0.0)) * (0.8 + 0.4 * fine); c = mix(vec3(0.085, 0.080, 0.065), c, smoothstep(0.02, 0.09, v.e)); c = mix(c, vec3(0.34, 0.39, 0.19) * (0.4 + 0.9 * fine), 0.6 * smoothstep(0.57, 0.66, fb(uv, 6, 4, 157)));
    } else if (m == 16) { float l = shade(16, uv, 0.05, h); c = vec3(0.50, 0.475, 0.465) * (0.22 + 1.0 * max(l, 0.0)) * (0.72 + 0.56 * big); Cell v = vor(warp(uv, 5, 0.09, 161) * 7.0, ivec2(7), 0.95, 162); c *= 1.0 - 0.7 * smoothstep(0.05, 0.01, v.e); if (px > 0.985) c *= 1.5; h *= 0.5;
    } else if (m == 17) {  // what's on the ground under trees, 4 m
        vec4 s = strokes(uv, 26, 7, 1.05, 0.21, 0.0, 170); vec4 nd = strokes(uv, 34, 5, 1.8, 0.035, 0.0, 175); c = vec3(0.075, 0.055, 0.034) * (0.6 + 0.8 * fine); h = 0.1; if (nd.w < 1.0) { c = mix(vec3(0.16, 0.105, 0.052), vec3(0.27, 0.175, 0.085), nd.z) * (1.0 - 0.55 * nd.w); h = 0.35; }
        if (s.w < 0.75 && s.z > 0.42) { c = mix(vec3(0.17, 0.095, 0.040), vec3(0.34, 0.19, 0.060), fract(s.z * 9.0)); if (s.z > 0.86) c = vec3(0.13, 0.15, 0.045); c *= (0.72 + 0.35 * s.x) * (1.0 - 0.5 * smoothstep(0.16, 0.04, abs(s.y))) * (1.0 - 0.5 * s.w); h = 0.7; } c *= 0.7 + 0.6 * big; c = mix(c, vec3(0.075, 0.115, 0.028) * (0.5 + 1.0 * fine), smoothstep(0.56, 0.66, fb(uv, 5, 4, 179)) * 0.85);
    } else if (m >= 18 && m <= 21) {   // building fronts: four by four bays. Alpha is glass
        ivec2 b = ivec2(floor(uv * 4.0)); vec2 f = fract(uv * 4.0); float r1 = H(b.x, b.y, 180 + m), r2 = H(b.x, b.y, 190 + m), bh; h = 0.0; vec3 frame = vec3(0.72, 0.71, 0.68); vec2 lo = vec2(0.22, 0.17), hi = vec2(0.78, 0.76);
        if (m == 18) c = brick(uv, 44, 14, 181, bh) * (0.85 + 0.3 * big); else if (m == 19) { c = vec3(0.46, 0.47, 0.49) * (0.85 + 0.3 * big); lo = vec2(0.035, 0.14); hi = vec2(0.965, 0.93); frame = vec3(0.30, 0.31, 0.33); }
        else if (m == 20) { float y = uv.y * 40.0, g = fract(y); c = vec3(0.56, 0.55, 0.53) * (0.84 + 0.16 * H(int(y), 2, 182)) * (0.8 + 0.4 * fb(uv, ivec2(6, 90), 3, 183)); c *= 1.0 - 0.45 * smoothstep(0.80, 0.98, g); lo = vec2(0.30, 0.22); hi = vec2(0.70, 0.76); } else { c = brick(uv, 36, 12, 184, bh) * 0.8; lo = vec2(0.05, 0.26); hi = vec2(0.95, 0.88); frame = r1 > 0.5 ? vec3(0.10, 0.16, 0.13) : vec3(0.28, 0.11, 0.07); }
        vec2 d2 = max(lo - f, f - hi); float d = max(d2.x, d2.y);
        if (m == 20 && f.y > lo.y && f.y < hi.y && ((f.x > lo.x - 0.17 && f.x < lo.x - 0.04) || (f.x < hi.x + 0.17 && f.x > hi.x + 0.04))) c = vec3(0.10, 0.17, 0.19) * (0.7 + 0.5 * step(0.35, fract(f.y * 22.0)));
        if (m == 18) { if (f.y < lo.y && f.y > lo.y - 0.07 && abs(f.x - 0.5) < 0.33) c = frame * 0.85; } if (f.y > hi.y && f.y < hi.y + 0.055 && abs(f.x - 0.5) < (hi.x - lo.x) * 0.5 + 0.05 && m != 19) c = frame * 1.05; if (f.y > hi.y + 0.055 && f.y < hi.y + 0.10 && abs(f.x - 0.5) < 0.33 && m == 18) c *= 0.62;
        if (d < 0.0) {
            float mu = m == 19 ? min(abs(f.x - 0.5), 9.0) : m == 21 ? min(abs(f.x - 0.36), abs(f.x - 0.68)) : min(abs(f.x - 0.5), abs(f.y - 0.46)); bool bar = d > -0.022 || mu < 0.010;
            if (bar) c = frame * (d > -0.022 && f.y < lo.y + 0.03 ? 0.55 : 1.0); else { h = 1.0; float g = (f.y - lo.y) / (hi.y - lo.y); c = mix(vec3(0.115, 0.150, 0.185), vec3(0.030, 0.038, 0.046), g); c += vec3(0.05, 0.06, 0.07) * step(0.72, fract((f.x + f.y * 0.6) * 1.7 + r1));
                if (m != 19 && m != 21) { if (r2 > 0.45 && f.x < lo.x + 0.13 || r2 > 0.62 && f.x > hi.x - 0.13) c = vec3(0.42, 0.38, 0.32) * (0.65 + 0.35 * sin(f.x * 190.0)); if (r1 > 0.72 && g < 0.45) c = vec3(0.46, 0.43, 0.36) * (0.75 + 0.25 * step(0.5, fract(f.y * 60.0))); } else if (m == 19 && r1 > 0.6 && g < 0.2 + 0.5 * r2) c = vec3(0.23, 0.24, 0.25) * (0.8 + 0.2 * step(0.5, fract(f.y * 48.0)));
                if (m == 21) { vec2 s = vec2(f.x * 9.0, 0.0); float t = H(int(s.x) + b.x * 9, b.y, 187); if (g > 0.95 - 0.55 * t && fract(s.x) > 0.12 && fract(s.x) < 0.88) c = mix(vec3(0.35, 0.10, 0.06), vec3(0.45, 0.40, 0.18), fract(t * 5.0)) * (0.5 + 0.5 * g); } } }
        if (m == 21 && f.y < 0.25) { if (f.y > 0.06) { vec3 aw = r2 > 0.66 ? vec3(0.45, 0.06, 0.05) : r2 > 0.33 ? vec3(0.05, 0.20, 0.14) : vec3(0.08, 0.13, 0.30); c = mix(aw, vec3(0.72, 0.70, 0.64), step(0.5, fract(f.x * 7.0))) * (0.55 + 2.2 * (f.y - 0.06)); if (f.y > 0.225) c *= 0.55; } } else if (m == 21 && f.y < 0.30 && d < 0.0) c *= 0.5;
        if (m == 18 && r2 < 0.14 && f.x > 0.36 && f.x < 0.64 && f.y > 0.60 && f.y < 0.80) { h = 0.0; c = vec3(0.50, 0.50, 0.48) * (0.6 + 0.4 * step(0.4, fract(f.y * 34.0))); if (f.y > 0.78) c *= 0.4; }
        if (m != 19) c *= 1.0 - 0.18 * smoothstep(0.5, 0.75, fb(uv, ivec2(26, 2), 4, 186)) * (1.0 - h);
    } else if (m == 22) {  // painted steel that has been outside a while, about 0.5
        c = vec3(0.52) * (0.86 + 0.28 * big) * (0.94 + 0.12 * fine); vec4 s = strokes(uv, 12, 3, 1.9, 0.010, 0.0, 220); if (s.w < 1.0) c *= 1.18; float ru = smoothstep(0.62, 0.72, fb(uv, 7, 5, 221)); c = mix(c, vec3(0.36, 0.20, 0.11) * (0.5 + fine), ru * 0.75); h = 1.0 - ru;
    } else {               // clouds: r the shape, g the shape again a little nearer the sun, b wisps
        float s[2]; for (int k = 0; k < 2; k++) { vec2 p = uv + (k == 1 ? vec2(0.012, -0.018) : vec2(0.0)); float n = 0.0, a = 0.5, t = 0.0; int per = 5; for (int i = 0; i < 5; i++) { Cell v = vor(warp(p, per, 0.35 / float(per), 230 + i) * float(per), ivec2(per), 1.0, 240 + i); n += a * (1.0 - v.f1); t += a; a *= 0.52; per *= 2; } s[k] = sat((n / t - 0.30) * 1.7) * 0.60 + 0.55 * (fb(p, 3, 5, 250) - 0.18); } c = vec3(sat(s[0]), sat(s[1]), fb(uv, ivec2(3, 9), 6, 251)); c *= c; h = 1.0; return vec4(c, h);
    }
    return vec4(max(c, vec3(0.0)), sat(h));
}

// ------------------------------------------------------------------ plants. x 0..1 left to right, y 0..1 up from the ground
float R(int i, int k) { return H(i, k, 4000 + LAYER * 17); }
bool leaf(vec2 p, vec2 c, float a, float L, float W, out float t, out float ac) { vec2 d = p - c; float ca = cos(a), sa = sin(a); t = (d.x * ca + d.y * sa) / L; ac = (-d.x * sa + d.y * ca) / W; return t > 0.0 && t < 1.0 && abs(ac) < pow(sin(PI * clamp(t * 0.86 + 0.1, 0.0, 1.0)), 0.75); }
float seg(vec2 p, vec2 a, vec2 b, float ra, float rb) { vec2 d = b - a; float t = clamp(dot(p - a, d) / dot(d, d), 0.0, 1.0); return length(p - a - d * t) - mix(ra, rb, t); }
vec3 wood(vec2 p, vec3 c, float across) { return c * (0.45 + 0.75 * sat(0.6 - across * 0.6)) * (0.65 + 0.7 * vn(p * vec2(150.0, 26.0), ivec2(4096), 5)); }
// a heap of leafy balls, nearest first. Returns alpha
float crown(vec2 p, int nb, vec2 mid, vec2 ext, float rad, int per, float L, float W, vec3 dark, vec3 lite, vec3 odd, inout vec3 col) {
    for (int b = 0; b < nb; b++) {
        float a = R(b, 1) * 2.0 * PI, q = sqrt(float(b) + 0.5) / sqrt(float(nb)); a = float(b) * 2.39996 + R(b, 1); vec2 bc = mid + vec2(cos(a), sin(a)) * q * ext; float br = rad * (0.72 + 0.5 * R(b, 2)) * (1.0 - 0.25 * q); vec2 d = (p - bc) / br; if (dot(d, d) > 2.2) continue;
        float ly = 0.5 + 0.5 * (bc.y - mid.y) / max(ext.y + rad, 0.01);
        for (int i = 0; i < per; i++) { int id = b * 211 + i; float rr = sqrt(R(id, 3)), an = R(id, 4) * 2.0 * PI; vec2 n = vec2(cos(an), sin(an)) * rr; float t, ac; vec2 far = p - bc - n * br * 0.98; if (dot(far, far) > L * L * 1.7) continue; if (leaf(p, bc + n * br * 0.98, an + (R(id, 5) - 0.5) * 2.4, L * (0.7 + 0.6 * R(id, 6)), W, t, ac)) {
                float l = 0.42 + 0.42 * dot(n, vec2(-0.45, 0.89)) + 0.25 * (ly - 0.5) + 0.30 * (R(id, 7) - 0.5) - 0.13 * float(i) / float(per); vec3 c = mix(dark, lite, sat(l)); if (R(id, 8) > 0.90) c = mix(c, odd, 0.6); col = c * (1.0 - 0.25 * smoothstep(0.25, 0.0, abs(ac))) * (0.85 + 0.25 * t); return 1.0; } }
        if (length(d) < 0.80 + 0.10 * sin(atan(d.y, d.x) * 7.0)) { col = dark * (0.55 + 0.4 * dot(d, vec2(-0.45, 0.89))); return 1.0; }
    }
    return 0.0;
}
float fir(vec2 p, float x0, float y0, float hh, float w, int tiers, int n, vec3 dark, vec3 lite, int s, inout vec3 col) {
    float yy = (p.y - y0) / hh; if (abs(p.x - x0) > w * 1.35 || yy > 1.03 || yy < -0.14) return 0.0;
    // whorl by whorl from the top down, and only the few whorls that can reach this pixel
    int per = n / tiers; for (int k = min(tiers - 1, int((yy + 0.24) * float(tiers))); k >= 0; k--) { float yk = (float(k) + 0.95) / float(tiers); if (yk > yy + 0.24) continue; if (yk < yy - 0.01) break; float half_ = w * pow(1.0 - yk * 0.965, 0.82) * (0.78 + 0.40 * R(k + s * 77, 9)); if (abs(p.x - x0) > half_ + 0.05 * hh) continue;
      for (int i = 0; i < per; i++) { int id = k * 257 + i + s * 5003; float x = R(id, 2) * 2.0 - 1.0; x = sign(x) * pow(abs(x), 0.75); float ax = abs(x);
        if (abs(p.x - x0 - x * half_) > 0.075 * hh) continue; vec2 c = vec2(x0 + x * half_, y0 + hh * (yk - (ax * ax * 0.075 + 0.012 * ax + R(id, 3) * 0.040) * (1.25 - yk))); float a = -0.5 * PI + x * 1.05 + (R(id, 4) - 0.5) * 0.7; float tt, ac; if (leaf(p, c, a, 0.047 * hh * (0.75 + 0.5 * R(id, 5)) * (1.2 - 0.5 * yk), 0.0098 * w / 0.44, tt, ac) && abs(ac) < 0.42 + 0.55 * abs(fract(tt * 7.0 - abs(ac) * 0.8) * 2.0 - 1.0)) { float l = 0.55 - R(id, 3) * 0.42 + 0.30 * tt + 0.22 * (R(id, 6) - 0.5) - 0.16 * x + 0.10 * yk - 0.20 * float(i) / float(per); col = mix(dark, lite, sat(l * 1.25 - 0.16)) * (0.62 + 0.6 * abs(fract(tt * 7.0 - abs(ac) * 0.8 + 0.5) * 2.0 - 1.0)); return 1.0; } } }
    float y = (p.y - y0) / hh; if (y > 0.02 && y < 0.97) { float ph = fract(y * float(tiers)); float e = w * pow(1.0 - y * 0.965, 0.82) * (0.62 - 0.38 * ph); if (abs(p.x - x0) < e) { col = dark * 0.50; return 1.0; } }
    return 0.0;
}
vec4 plant(int m, vec2 p) {
    vec3 c = vec3(0.10, 0.13, 0.04); float a = 0.0; vec3 G0 = vec3(0.020, 0.048, 0.014), G1 = vec3(0.120, 0.205, 0.052);
    if (m == 0) { c = vec3(0.06, 0.11, 0.032); a = fir(p, 0.5, 0.06, 0.93, 0.44, 17, 3600, G0, G1, 0, c); float w = 0.022 * (1.05 - p.y); if (a < 0.5 && abs(p.x - 0.5) < w && p.y < 0.95) { c = wood(p, vec3(0.20, 0.135, 0.085), (p.x - 0.5) / w); a = 1.0; } }
    else if (m == 1) { c = vec3(0.055, 0.10, 0.032); a = fir(p, 0.5, 0.33, 0.665, 0.44, 21, 3800, vec3(0.018, 0.042, 0.014), vec3(0.105, 0.180, 0.050), 0, c); float w = 0.075 * (1.04 - p.y) + 0.05 * exp(-p.y * 22.0); if (a < 0.5 && abs(p.x - 0.5) < w && p.y < 0.96) { c = wood(p * vec2(0.35, 1.0), vec3(0.30, 0.155, 0.085), (p.x - 0.5) / w); a = 1.0; } for (int i = 0; i < 9 && a < 0.5; i++) { float y = 0.20 + 0.017 * float(i), s = R(i, 40) > 0.5 ? 1.0 : -1.0; if (seg(p, vec2(0.5, y), vec2(0.5 + s * 0.16 * R(i, 41), y - 0.012), 0.006, 0.002) < 0.0) { c = vec3(0.13, 0.085, 0.055); a = 1.0; } } }
    else if (m == 2 || m == 3 || m == 10) {
        bool fall = m == 3; if (fall) c = vec3(0.34, 0.17, 0.035); else c = vec3(0.10, 0.15, 0.04); vec3 d0 = fall ? vec3(0.13, 0.050, 0.012) : vec3(0.022, 0.045, 0.010), d1 = fall ? vec3(0.62, 0.33, 0.055) : vec3(0.205, 0.300, 0.070), d2 = fall ? vec3(0.50, 0.14, 0.03) : vec3(0.32, 0.36, 0.09);
        a = crown(p, 19, vec2(0.5, 0.62), vec2(0.33, 0.25), 0.150, 230, 0.026, 0.0088, d0, d1, d2, c); if (a < 0.5) { float s = min(seg(p, vec2(0.5, -0.02), vec2(0.495, 0.42), 0.034, 0.020), min(seg(p, vec2(0.495, 0.30), vec2(0.30, 0.58), 0.016, 0.007), seg(p, vec2(0.497, 0.34), vec2(0.70, 0.60), 0.016, 0.007))); s = min(s, seg(p, vec2(0.5, 0.0), vec2(0.54, -0.03), 0.045, 0.01)); if (s < 0.0) { c = wood(p, vec3(0.23, 0.175, 0.125), (p.x - 0.5) * 22.0); a = 1.0; } } }
    else if (m == 4) { c = vec3(0.05, 0.085, 0.030); for (int b = 0; b < 17 && a < 0.5; b++) { float y = 0.90 - 0.050 * float(b), pr = pow(sin(PI * clamp(y * 0.93 + 0.05, 0.0, 1.0)), 0.6); a = crown(p, 3, vec2(0.5 + 0.10 * (R(b, 30) - 0.5), y), vec2(0.17 * pr, 0.02), 0.20 * pr * 0.75 + 0.03, 70, 0.040, 0.012, vec3(0.013, 0.030, 0.011), vec3(0.100, 0.155, 0.050), vec3(0.14, 0.18, 0.06), c); } if (a < 0.5 && abs(p.x - 0.5) < 0.05 && p.y < 0.12) { c = vec3(0.14, 0.10, 0.07); a = 1.0; } }
    else if (m == 5) { c = vec3(0.10, 0.14, 0.04); a = crown(p, 15, vec2(0.5, 0.36), vec2(0.34, 0.22), 0.185, 105, 0.052, 0.018, vec3(0.022, 0.042, 0.011), vec3(0.185, 0.255, 0.065), vec3(0.34, 0.32, 0.10), c); }
    else if (m == 6 || m == 11) {  // a clump of grass, and the same with lupins in it
        bool fl = m == 11; c = vec3(0.17, 0.21, 0.07); if (fl) for (int i = 0; i < 9 && a < 0.5; i++) { float x = 0.18 + 0.64 * (float(i) + R(i, 20)) / 9.0, h = 0.62 + 0.33 * R(i, 21); for (int k = 0; k < 46; k++) { float t = float(k) / 46.0, y = h - t * 0.34, w = 0.036 * (0.25 + 1.05 * t); vec2 o2 = vec2(x + (x - 0.5) * 0.25 * y + (R(i * 60 + k, 22) * 2.0 - 1.0) * w, y); if (length((p - o2) * vec2(1.0, 1.25)) < 0.0135) { c = mix(vec3(0.20, 0.10, 0.42), vec3(0.52, 0.34, 0.74), R(i * 60 + k, 23)) * (0.75 + 0.5 * (p.y - o2.y) / 0.0135 * 0.5 + 0.1); a = 1.0; break; } } }
        for (int i = 0; i < 120 && a < 0.5; i++) { float x = 0.5 + (R(i, 1) - 0.5) * 0.62, h = (0.35 + 0.62 * R(i, 2)) * (fl ? 0.72 : 1.0), ln = (x - 0.5) * 0.95 + (R(i, 3) - 0.5) * 0.36, t = p.y / h; if (t < 0.0 || t > 1.0) continue; float cx = x + ln * t * t * 0.62, w = 0.0125 * (1.0 - pow(t, 1.8)) + 0.0008; if (abs(p.x - cx) < w) { float l = 0.30 + 0.70 * t; c = mix(vec3(0.060, 0.085, 0.022), R(i, 4) > 0.62 ? vec3(0.47, 0.42, 0.17) : vec3(0.27, 0.36, 0.10), l) * (0.75 + 0.5 * R(i, 5)) * (p.x < cx ? 1.1 : 0.85); a = 1.0; } } }
    else if (m == 7) {             // a palm frond, stalk along x
        c = vec3(0.13, 0.19, 0.05); if (abs(p.y - 0.5) < 0.012 * (1.15 - p.x) && p.x < 0.985) { c = vec3(0.30, 0.31, 0.12); a = 1.0; } for (int i = 0; i < 120 && a < 0.5; i++) { float t = (float(i / 2) + 0.5) / 60.0, s = i % 2 == 0 ? 1.0 : -1.0, L = 0.47 * sin(PI * clamp(t * 0.80 + 0.16, 0.0, 1.0)) + 0.02, tt, ac; if (leaf(p, vec2(0.02 + t * 0.93, 0.5), s * (1.12 - 0.45 * t + 0.10 * (R(i, 1) - 0.5)), L, 0.0135, tt, ac)) { c = mix(vec3(0.060, 0.105, 0.022), vec3(0.26, 0.33, 0.085), sat(0.25 + 0.55 * R(i, 2) + 0.3 * tt)) * (0.75 + 0.35 * abs(ac)); if (R(i, 3) > 0.9) c = mix(c, vec3(0.40, 0.31, 0.13), 0.7); a = 1.0; } } }
    else if (m == 8) {             // swamp cypress: a swollen foot, flat clouds of green, moss hanging off them
        c = vec3(0.13, 0.16, 0.065); for (int b = 0; b < 15 && a < 0.5; b++) { float y = 0.93 - 0.033 * float(b), s = b % 2 == 0 ? 1.0 : -1.0, r = (0.07 + 0.030 * float(b)) * (0.75 + 0.4 * R(b, 30)); r = min(r, 0.34); a = crown(p, 6, vec2(0.5 + s * r * 0.75, y), vec2(r * 0.70, 0.012), 0.062, 60, 0.032, 0.0105, vec3(0.030, 0.045, 0.014), vec3(0.205, 0.250, 0.085), vec3(0.30, 0.28, 0.10), c); if (a < 0.5) for (int k = 0; k < 15; k++) { int id = b * 40 + k; float x = 0.5 + s * r * (0.1 + 1.35 * R(id, 31)), L = 0.05 + 0.13 * R(id, 32), t = (y - p.y) / L; if (t > 0.0 && t < 1.0 && abs(p.x - x - 0.006 * sin(t * 9.0 + float(k))) < 0.0075 * (1.0 - t * 0.8)) { c = mix(vec3(0.17, 0.18, 0.13), vec3(0.34, 0.36, 0.27), R(id, 33)) * (1.0 - 0.3 * t); a = 1.0; break; } } }
        float w = 0.020 * (1.1 - p.y) + 0.085 * exp(-p.y * 13.0); if (a < 0.5 && abs(p.x - 0.5) < w * (1.0 + 0.18 * sin(p.x * 160.0) * exp(-p.y * 9.0)) && p.y < 0.93) { c = wood(p, vec3(0.27, 0.235, 0.195), (p.x - 0.5) / w); a = 1.0; } }
    else if (m == 9) {             // joshua tree
        const vec2 T[8] = vec2[8](vec2(0.20, 0.66), vec2(0.34, 0.84), vec2(0.50, 0.90), vec2(0.66, 0.80), vec2(0.80, 0.63), vec2(0.42, 0.62), vec2(0.62, 0.58), vec2(0.28, 0.50)); const vec2 B[8] = vec2[8](vec2(0.40, 0.42), vec2(0.42, 0.52), vec2(0.50, 0.50), vec2(0.58, 0.52), vec2(0.60, 0.40), vec2(0.46, 0.44), vec2(0.54, 0.40), vec2(0.42, 0.36));
        c = vec3(0.17, 0.20, 0.09); for (int b = 0; b < 8 && a < 0.5; b++) for (int i = 0; i < 85; i++) { int id = b * 100 + i; float an = R(id, 1) * 2.0 * PI, tt, ac; if (sin(an) < -0.82) continue; if (leaf(p, T[b] + vec2(cos(an), sin(an)) * 0.015, an, 0.098 * (0.7 + 0.4 * R(id, 2)), 0.0058, tt, ac)) { c = mix(vec3(0.060, 0.080, 0.032), vec3(0.32, 0.36, 0.165), sat(0.30 + 0.35 * sin(an) + 0.45 * R(id, 3))) * (0.75 + 0.35 * tt); a = 1.0; break; } }
        if (a < 0.5) { float s = seg(p, vec2(0.5, -0.02), vec2(0.5, 0.42), 0.042, 0.030); for (int b = 0; b < 8; b++) { s = min(s, seg(p, vec2(0.5, 0.30), B[b], 0.026, 0.024)); s = min(s, seg(p, B[b], T[b], 0.024, 0.020)); } if (s < 0.004 * sin(p.y * 260.0)) { c = wood(p, vec3(0.26, 0.195, 0.135), s < -0.015 ? 0.0 : 0.7); a = 1.0; } } }
    else if (m == 12) {            // desert scrub: twigs and dusty leaves
        c = vec3(0.25, 0.235, 0.12); for (int i = 0; i < 620 && a < 0.5; i++) { float an = 0.14 + R(i, 1) * (PI - 0.28), r = sqrt(R(i, 2)); vec2 o2 = vec2(0.5, 0.02) + vec2(cos(an) * 0.44, sin(an) * 0.62) * r * (0.75 + 0.3 * R(i / 9, 3)); float tt, ac; if (leaf(p, o2, an + (R(i, 4) - 0.5) * 1.6, 0.040, 0.010, tt, ac)) { c = mix(vec3(0.085, 0.080, 0.036), vec3(0.42, 0.39, 0.20), sat(0.15 + 0.55 * r * sin(an) + 0.40 * R(i, 5))); a = 1.0; } } for (int i = 0; i < 44 && a < 0.5; i++) { float an = 0.18 + R(i, 7) * (PI - 0.36); if (seg(p, vec2(0.5, 0.0), vec2(0.5, 0.02) + vec2(cos(an) * 0.42, sin(an) * 0.60) * (0.5 + 0.5 * R(i, 8)), 0.0070, 0.0022) < 0.0) { c = vec3(0.19, 0.145, 0.10) * (0.6 + 0.6 * R(i, 9)); a = 1.0; } } }
    else {                         // 13: the edge of a wood, repeating sideways
        c = vec3(0.055, 0.095, 0.030); for (int k = 0; k < 15 && a < 0.5; k++) { float x = fract(float(k) * 0.381966 + 0.08 * R(k, 50)), h = 0.60 + 0.36 * R(k, 51); vec2 pp = vec2(fract(p.x - x + 0.5), p.y); if (R(k, 52) > 0.42) a = fir(pp, 0.5, 0.0, h, 0.105, 13, 300, G0, G1, k, c); else a = crown(pp, 7, vec2(0.5, h * 0.60), vec2(0.050, h * 0.24), 0.075, 55, 0.022, 0.0075, vec3(0.024, 0.046, 0.011), R(k, 53) > 0.72 ? vec3(0.50, 0.29, 0.06) : vec3(0.185, 0.265, 0.062), vec3(0.32, 0.34, 0.09), c); if (a > 0.5) c *= 1.0 - 0.035 * float(k); }
        float e = 0.20 + 0.10 * vn(vec2(p.x * 24.0, 0.5), ivec2(24, 4), 3); if (a < 0.5 && p.y < e) { c = vec3(0.022, 0.034, 0.012) * (0.6 + 0.9 * vn(p * 90.0, ivec2(90), 9)); a = 1.0; } }
    return vec4(max(c, vec3(0.0)), a);
}
void main() {
    vec2 uv = q * 0.5 + 0.5; if (CARD == 0) { o = surface(LAYER, uv); return; }
    vec2 p = vec2(uv.x, 1.0 - uv.y); o = plant(LAYER, p); if (LAYER != 13 && (min(p.x, 1.0 - p.x) < 0.004 || p.y > 0.994)) o.a = 0.0;
}

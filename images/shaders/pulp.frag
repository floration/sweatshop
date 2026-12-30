#version 460
#extension GL_GOOGLE_include_directive : require
#define FRAG
#define WIDE
#include "common.glsl"
layout(location = 0) in vec2 uv;
layout(location = 1) in vec3 vW;
layout(location = 2) in vec3 vN;
layout(location = 0) out vec4 o;
// A cheap magazine from 1957, cut up with scissors: thick paint, few tones, and the dots of the printing press over everything.

float n2(vec2 p, float s) { return vnoise(vec3(p, s)); }
float fb(vec2 p, float s) { return n2(p, s) * 0.52 + n2(p * 2.1 + 3.1, s) * 0.27 + n2(p * 4.3 + 7.7, s) * 0.14 + n2(p * 8.9, s) * 0.07; }
vec2 rot(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(c * p.x + s * p.y, -s * p.x + c * p.y); }
float box(vec2 p, vec2 c, vec2 b, float r) { vec2 e = abs(p - c) - b + r; return length(max(e, 0.0)) + min(max(e.x, e.y), 0.0) - r; }
float ell(vec2 p, vec2 c, vec2 r) { p -= c; float k0 = length(p / r), k1 = length(p / (r * r)); return k0 * (k0 - 1.0) / max(k1, 1e-4); }
float cap(vec2 p, vec2 a, vec2 b, float ra, float rb) { vec2 q = p - a, d = b - a; float h = clamp(dot(q, d) / dot(d, d), 0.0, 1.0); return length(q - d * h) - mix(ra, rb, h); }
float quad(vec2 p, vec2 a, vec2 b, vec2 c, vec2 d) { vec2 v[4] = vec2[](a, b, c, d); float m = 1e9, s = 1.0; for (int i = 0, j = 3; i < 4; j = i, i++) { vec2 e = v[j] - v[i], w = p - v[i], q = w - e * clamp(dot(w, e) / dot(e, e), 0.0, 1.0); m = min(m, dot(q, q)); bvec3 k = bvec3(p.y >= v[i].y, p.y < v[j].y, e.x * w.y > e.y * w.x); if (all(k) || all(not(k))) s = -s; } return s * sqrt(m); }
float smin(float a, float b, float k) { float h = max(k - abs(a - b), 0.0) / k; return min(a, b) - h * h * k * 0.25; }
// paint in four tones with brushy borders
vec3 tones(vec3 a, vec3 b, vec3 c, vec3 d, float v, vec2 p) { v += (n2(p * vec2(9.0, 5.0), 2.0) - 0.5) * 0.30 + (n2(p * 31.0, 3.0) - 0.5) * 0.12; float w = 0.035; vec3 r = mix(a, b, smoothstep(0.25 - w, 0.25 + w, v)); r = mix(r, c, smoothstep(0.52 - w, 0.52 + w, v)); return mix(r, d, smoothstep(0.80 - w, 0.80 + w, v)); }
void put(inout vec3 c, inout float d, float e, vec3 k) { c = mix(c, k, inkAA(e)); d = min(d, e); }
void ink(inout vec3 c, float e, vec3 k) { c = mix(c, k, inkAA(e)); }
const vec3 LINE = vec3(0.10, 0.06, 0.08);

// the press: a screen of dots per ink, each at its own angle
vec3 press(vec3 c) {
    c = clamp(c, 0.0, 1.0); vec2 f = gl_FragCoord.xy / (g.misc.w / 720.0) * 1.75; vec3 k = 1.0 - c; const float A[3] = float[](0.26, 1.31, 0.0); vec3 r;
    for (int i = 0; i < 3; i++) { vec2 q = rot(f, A[i]); float t = 0.5 + 0.25 * (cos(q.x) + cos(q.y)); r[i] = smoothstep(t - 0.16, t + 0.16, k[i]); } vec3 q = 1.0 - mix(k, r, 0.30); return mix(q, q * vec3(1.0, 0.975, 0.90), 0.8);
}
float limb(vec2 p, vec2 a, vec2 b, float r, inout float best, inout float lat) { vec2 q = p - a, d = normalize(b - a); float e = cap(p, a, b, r, r); if (e < best) { best = e; lat = (dot(p - a, vec2(d.y, -d.x))) / r; } return e; }
float seg(vec2 p, vec2 a, vec2 b) { return cap(p, a, b, 0.0, 0.0); }

vec3 paint(int k, vec2 p, out float d) {
    vec3 c = vec3(1); d = 1e9; float nz = n2(p * 6.0, 1.0);
    if (k == 0) {
        float lat = 0.0; limb(p, vec2(0, -0.3), vec2(0, 3.15), 0.33, d, lat); limb(p, vec2(0.1, 1.25), vec2(0.88, 1.40), 0.19, d, lat); limb(p, vec2(0.92, 1.42), vec2(0.96, 2.45), 0.21, d, lat); limb(p, vec2(-0.1, 1.72), vec2(-0.82, 1.85), 0.17, d, lat); limb(p, vec2(-0.86, 1.88), vec2(-0.88, 2.75), 0.19, d, lat); d = max(d, -p.y);
        float rib = 0.5 + 0.5 * cos(lat * 10.0); c = tones(vec3(0.02, 0.14, 0.09), vec3(0.06, 0.31, 0.12), vec3(0.28, 0.52, 0.14), vec3(0.86, 0.88, 0.42), 0.62 - 0.42 * lat - 0.42 * (1.0 - rib) + 0.05, p); ink(c, 0.012 - abs(fract(p.y * 5.0 + n2(vec2(lat * 5.0, p.y * 2.0), 3.0)) - 0.5) * 0.0 + (rib > 0.9 ? length(vec2((1.0 - rib) * 0.3, fract(p.y * 5.0) * 0.2 - 0.1)) - 0.035 : 1.0), vec3(0.95, 0.93, 0.70));
    } else if (k == 1) {
        // a red car, seen from the side, sun on the roof
        float body = smin(box(p, vec2(0, 0.66), vec2(2.05, 0.30), 0.24), box(p, vec2(-0.05, 0.80), vec2(1.95, 0.20), 0.18), 0.1), cab = quad(p, vec2(-1.05, 0.90), vec2(-0.62, 1.52), vec2(0.55, 1.55), vec2(1.10, 0.90)) - 0.08; float fin = quad(p, vec2(-2.05, 0.75), vec2(-2.18, 1.24), vec2(-1.0, 0.98), vec2(-1.0, 0.75)) - 0.02;
        vec3 red = tones(vec3(0.30, 0.02, 0.05), vec3(0.62, 0.03, 0.05), vec3(0.88, 0.09, 0.07), vec3(1.0, 0.62, 0.45), (p.y - 0.30) * 0.85 + 0.10 * sin(p.x * 3.0) + 0.05, p); put(c, d, min(min(body, cab), fin), red);
        float win = quad(p, vec2(-0.82, 0.98), vec2(-0.50, 1.42), vec2(0.44, 1.44), vec2(0.82, 0.98)); ink(c, win, tones(vec3(0.05, 0.12, 0.18), vec3(0.16, 0.38, 0.46), vec3(0.50, 0.80, 0.84), vec3(0.98, 0.98, 0.90), 0.35 + 0.5 * sin((p.x + p.y) * 7.0), p)); ink(c, box(p, vec2(-0.02, 1.2), vec2(0.045, 0.30), 0.0), red);
        ink(c, abs(p.y - 0.72 - 0.02 * p.x) - 0.022 + step(1.9, abs(p.x)), vec3(0.97, 0.94, 0.84)); ink(c, box(p, vec2(0, 0.42), vec2(2.0, 0.045), 0.04), vec3(0.80, 0.80, 0.76)); put(c, d, box(p, vec2(2.02, 0.48), vec2(0.17, 0.09), 0.07), vec3(0.85, 0.86, 0.82)); put(c, d, box(p, vec2(-2.05, 0.48), vec2(0.17, 0.09), 0.07), vec3(0.78, 0.80, 0.78)); put(c, d, ell(p, vec2(1.98, 0.80), vec2(0.10, 0.14)), vec3(0.98, 0.95, 0.74)); ink(c, ell(p, vec2(-2.02, 0.98), vec2(0.06, 0.10)), vec3(1.0, 0.72, 0.15));
        for (int i = 0; i < 2; i++) { vec2 w = p - vec2(i == 0 ? -1.22 : 1.25, 0.36); put(c, d, length(w) - 0.36, vec3(0.07, 0.06, 0.09)); ink(c, abs(length(w) - 0.245) - 0.045, vec3(0.96, 0.93, 0.86)); ink(c, length(w) - 0.17, tones(vec3(0.3), vec3(0.55), vec3(0.8), vec3(1.0), 0.5 + w.y * 2.0 - w.x, p)); ink(c, abs(length(w - vec2(0, 0.03)) - 0.44) - 0.018 + step(w.y, 0.05), LINE); } ink(c, seg(p, vec2(-0.02, 0.92), vec2(0.02, 0.50)) - 0.010, LINE); ink(c, box(p, vec2(0.25, 0.86), vec2(0.10, 0.018), 0.01), vec3(0.95));
    } else if (k == 2) {
        // somebody waving at the sky, from behind
        vec3 skin = tones(vec3(0.45, 0.18, 0.10), vec3(0.74, 0.38, 0.20), vec3(0.94, 0.62, 0.38), vec3(1.0, 0.84, 0.62), 0.62 - p.x * 0.8 + nz * 0.1, p), jean = tones(vec3(0.17, 0.30, 0.36), vec3(0.38, 0.54, 0.58), vec3(0.66, 0.78, 0.78), vec3(0.92, 0.96, 0.92), 0.55 + 0.35 * sin(p.x * 11.0 + p.y * 2.0), p), shirt = tones(vec3(0.34, 0.04, 0.26), vec3(0.66, 0.06, 0.32), vec3(0.90, 0.20, 0.42), vec3(1.0, 0.70, 0.74), 0.50 + 0.36 * sin(p.x * 13.0 + p.y * 7.0), p);
        put(c, d, cap(p, vec2(-0.11, 0.86), vec2(-0.17, 0.10), 0.125, 0.075), jean); put(c, d, cap(p, vec2(0.12, 0.86), vec2(0.17, 0.10), 0.125, 0.075), jean); put(c, d, box(p, vec2(-0.19, 0.05), vec2(0.12, 0.05), 0.04), vec3(0.93, 0.90, 0.80)); put(c, d, box(p, vec2(0.20, 0.05), vec2(0.12, 0.05), 0.04), vec3(0.93, 0.90, 0.80));
        put(c, d, cap(p, vec2(0.24, 1.40), vec2(0.50, 1.78), 0.065, 0.050), skin); put(c, d, cap(p, vec2(0.50, 1.78), vec2(0.62, 2.16), 0.048, 0.036), skin); put(c, d, ell(p, vec2(0.645, 2.23), vec2(0.055, 0.065)), skin); for (int i = 0; i < 4; i++) put(c, d, cap(p, vec2(0.625 + 0.022 * float(i), 2.26), vec2(0.575 + 0.055 * float(i), 2.385 - 0.02 * abs(float(i) - 1.5)), 0.016, 0.013), skin);
        put(c, d, cap(p, vec2(-0.25, 1.38), vec2(-0.38, 0.98), 0.062, 0.045), skin); put(c, d, cap(p, vec2(-0.38, 0.98), vec2(-0.21, 0.86), 0.045, 0.040), skin);
        put(c, d, smin(quad(p, vec2(-0.19, 0.84), vec2(-0.24, 1.42), vec2(0.24, 1.42), vec2(0.19, 0.84)) - 0.035, cap(p, vec2(-0.21, 1.41), vec2(0.27, 1.44), 0.09, 0.09), 0.05), shirt); ink(c, box(p, vec2(0, 0.845), vec2(0.23, 0.032), 0.01), vec3(0.98, 0.95, 0.86)); put(c, d, cap(p, vec2(0, 1.45), vec2(0, 1.60), 0.065, 0.06), skin); put(c, d, ell(p, vec2(0.02, 1.70), vec2(0.115, 0.145)), skin);
        vec3 hair = tones(vec3(0.34, 0.17, 0.05), vec3(0.68, 0.42, 0.12), vec3(0.93, 0.72, 0.30), vec3(1.0, 0.94, 0.70), 0.5 + 0.45 * sin(p.x * 34.0 + 5.0 * sin(p.y * 7.0)), p); put(c, d, smin(ell(p, vec2(-0.02, 1.74), vec2(0.155, 0.165)), ell(p, vec2(-0.08, 1.52), vec2(0.13, 0.20)), 0.08) + 0.014 * sin(p.y * 30.0), hair); ink(c, abs(seg(p, vec2(0.565, 1.98), vec2(0.625, 1.955))) - 0.018, vec3(0.97, 0.95, 0.88));
    } else if (k == 3) {
        put(c, d, box(p, vec2(-0.75, 1.2), vec2(0.07, 1.3), 0.0), tones(vec3(0.2), vec3(0.42), vec3(0.7), vec3(0.95), 0.6 - (p.x + 0.75) * 5.0, p)); put(c, d, box(p, vec2(0.62, 1.2), vec2(0.07, 1.3), 0.0), tones(vec3(0.2), vec3(0.42), vec3(0.7), vec3(0.95), 0.6 - (p.x - 0.62) * 5.0, p)); d = max(d, -p.y);
        float ar = quad(p, vec2(-1.45, 3.0), vec2(-1.0, 3.42), vec2(1.15, 3.42), vec2(1.15, 3.02)); put(c, d, ar - 0.03, tones(vec3(0.70, 0.35, 0.02), vec3(0.93, 0.60, 0.05), vec3(1.0, 0.80, 0.20), vec3(1.0, 0.95, 0.66), 0.55 + (p.y - 3.2), p)); put(c, d, box(p, vec2(0, 2.32), vec2(1.32, 0.58), 0.10), tones(vec3(0.03, 0.22, 0.28), vec3(0.04, 0.38, 0.44), vec3(0.10, 0.56, 0.58), vec3(0.6, 0.86, 0.8), 0.50 + (p.y - 2.3) * 0.5, p)); ink(c, abs(box(p, vec2(0, 2.32), vec2(1.22, 0.48), 0.06)) - 0.022, vec3(1.0, 0.95, 0.80));
        vec2 b = vec2(mod(p.x + 0.07, 0.24) - 0.12, p.y - 3.22); if (abs(p.x) < 1.05) ink(c, length(b) - 0.048, vec3(1.0, 0.98, 0.86)); vec2 q = (p - vec2(-0.98, 2.04)) / 0.56; float l = 9.0;
        l = min(l, min(min(seg(q, vec2(0, 0), vec2(0, 1)), seg(q, vec2(0, 1), vec2(0.28, 0.45))), min(seg(q, vec2(0.28, 0.45), vec2(0.56, 1)), seg(q, vec2(0.56, 1), vec2(0.56, 0))))); l = min(l, abs(ell(q, vec2(1.08, 0.5), vec2(0.27, 0.48)))); l = min(l, min(seg(q, vec2(1.52, 1), vec2(2.08, 1)), seg(q, vec2(1.80, 1), vec2(1.80, 0)))); l = min(l, min(seg(q, vec2(2.28, 0), vec2(2.28, 1)), min(seg(q, vec2(2.28, 1), vec2(2.72, 1)), min(seg(q, vec2(2.28, 0.52), vec2(2.62, 0.52)), seg(q, vec2(2.28, 0), vec2(2.72, 0)))))); l = min(l, min(seg(q, vec2(2.95, 1), vec2(2.95, 0)), seg(q, vec2(2.95, 0), vec2(3.4, 0)))); ink(c, l - 0.105, vec3(0.50, 0.03, 0.10)); ink(c, l - 0.070, vec3(1.0, 0.95, 0.84)); put(c, d, box(p, vec2(-0.07, 1.42), vec2(0.62, 0.17), 0.03), vec3(0.95, 0.90, 0.76)); ink(c, abs(p.y - 1.42) - 0.035 + step(0.46, abs(p.x + 0.07)) + step(0.12, mod(p.x, 0.17)), vec3(0.72, 0.08, 0.10));
    } else if (k == 4) {
        float b = box(p, vec2(0, 0.98), vec2(2.05, 0.66), 0.55); vec3 si = tones(vec3(0.24, 0.29, 0.36), vec3(0.50, 0.58, 0.63), vec3(0.78, 0.84, 0.84), vec3(1.0, 0.99, 0.94), 0.5 + 0.40 * sin(p.y * 6.2 - 1.6), p); put(c, d, b, si); ink(c, box(p, vec2(0, 0.78), vec2(2.05, 0.085), 0.0), vec3(0.10, 0.52, 0.56)); for (int i = 0; i < 5; i++) ink(c, abs(p.x + 1.6 - 0.8 * float(i)) - 0.008 + step(0.60, abs(p.y - 0.98)), vec3(0.30, 0.36, 0.42));
        for (int i = 0; i < 2; i++) { float w = box(p, vec2(i == 0 ? -1.05 : 1.15, 1.18), vec2(0.36, 0.22), 0.07); ink(c, w - 0.045, vec3(0.93, 0.93, 0.88)); ink(c, w, tones(vec3(0.05, 0.12, 0.18), vec3(0.95, 0.62, 0.20), vec3(1.0, 0.80, 0.40), vec3(1.0, 0.96, 0.76), 0.45 + (p.y - 1.18) * 2.0, p)); ink(c, abs(p.x - (i == 0 ? -1.05 : 1.15)) - 0.015 + step(0.0, w), vec3(0.9)); } float dr = box(p, vec2(0.16, 0.92), vec2(0.27, 0.50), 0.06); ink(c, abs(dr) - 0.018, vec3(0.22, 0.26, 0.32)); ink(c, box(p, vec2(0.16, 1.18), vec2(0.15, 0.15), 0.04), vec3(0.12, 0.24, 0.30)); ink(c, length(p - vec2(0.36, 0.86)) - 0.028, vec3(0.1)); put(c, d, box(p, vec2(2.22, 0.34), vec2(0.22, 0.04), 0.02), vec3(0.2)); vec2 w = p - vec2(-0.72, 0.30); put(c, d, length(w) - 0.30, vec3(0.07, 0.06, 0.09)); ink(c, length(w) - 0.15, vec3(0.86, 0.86, 0.82)); ink(c, abs(length(w) - 0.36) - 0.02 + step(w.y, 0.0), vec3(0.25, 0.3, 0.36)); put(c, d, box(p, vec2(1.75, 0.18), vec2(0.04, 0.19), 0.0), vec3(0.2));
    } else if (k == 5) {
        put(c, d, box(p, vec2(0, 0.10), vec2(0.62, 0.11), 0.03), vec3(0.62, 0.58, 0.52)); vec3 r = tones(vec3(0.36, 0.02, 0.05), vec3(0.68, 0.05, 0.06), vec3(0.90, 0.14, 0.09), vec3(1.0, 0.72, 0.55), 0.62 - p.x * 0.75, p); put(c, d, box(p, vec2(0, 0.98), vec2(0.44, 0.84), 0.10), r); ink(c, box(p, vec2(0, 0.62), vec2(0.31, 0.32), 0.04), vec3(0.97, 0.92, 0.78)); ink(c, abs(length(p - vec2(0, 0.62)) - 0.17) - 0.035, vec3(0.06, 0.36, 0.46)); ink(c, seg(p, vec2(-0.09, 0.54), vec2(0.10, 0.72)) - 0.03, vec3(0.80, 0.08, 0.08)); ink(c, box(p, vec2(0, 1.42), vec2(0.31, 0.24), 0.05), vec3(0.98, 0.97, 0.90)); ink(c, abs(length(p - vec2(0, 1.36)) - 0.17) - 0.010 + step(p.y, 1.36), LINE); ink(c, seg(p, vec2(0, 1.36), vec2(0.09, 1.49)) - 0.012, vec3(0.8, 0.05, 0.05));
        put(c, d, box(p, vec2(0, 1.88), vec2(0.13, 0.08), 0.02), vec3(0.75)); put(c, d, length(p - vec2(0, 2.14)) - 0.235, tones(vec3(0.72, 0.62, 0.50), vec3(0.93, 0.84, 0.66), vec3(1.0, 0.96, 0.84), vec3(1.0), 0.6 - p.x + (p.y - 2.14), p)); ink(c, box(p, vec2(0, 2.14), vec2(0.15, 0.045), 0.02), vec3(0.80, 0.08, 0.08)); float ho = min(cap(p, vec2(0.46, 1.25), vec2(0.66, 0.80), 0.030, 0.030), min(cap(p, vec2(0.66, 0.80), vec2(0.66, 0.40), 0.030, 0.030), cap(p, vec2(0.66, 0.40), vec2(0.50, 0.28), 0.030, 0.030))); put(c, d, ho, vec3(0.08, 0.07, 0.10)); ink(c, box(p, vec2(0.46, 1.27), vec2(0.06, 0.12), 0.02), vec3(0.8));
    } else if (k == 6) {
        // a longhorn
        vec3 br = tones(vec3(0.24, 0.09, 0.05), vec3(0.50, 0.21, 0.08), vec3(0.74, 0.38, 0.15), vec3(0.98, 0.76, 0.46), 0.30 + (p.y - 0.7) * 0.7 + nz * 0.1, p); vec3 wh = vec3(0.97, 0.93, 0.84), cw = mix(br, wh, inkAA((0.60 - fb(p * 1.9 + 4.0, 6.0)) * 0.3)); for (int i = 0; i < 4; i++) { float x = float[](-1.15, -0.82, 0.38, 0.68)[i]; put(c, d, cap(p, vec2(x, 0.80), vec2(x + (i % 2 == 0 ? -0.04 : 0.05), 0.08), 0.12, 0.055), i % 2 == 0 ? br * 0.72 : cw); ink(c, box(p, vec2(x + (i % 2 == 0 ? -0.04 : 0.05), 0.05), vec2(0.08, 0.06), 0.02), LINE); }
        put(c, d, smin(smin(box(p, vec2(-0.25, 1.02), vec2(1.02, 0.36), 0.30), ell(p, vec2(0.55, 1.12), vec2(0.42, 0.42)), 0.12), cap(p, vec2(0.62, 1.20), vec2(1.12, 1.42), 0.28, 0.17), 0.15), cw); put(c, d, cap(p, vec2(-1.24, 1.25), vec2(-1.42, 0.55), 0.040, 0.030), br); put(c, d, ell(p, vec2(-1.44, 0.48), vec2(0.06, 0.13)), LINE); float hd = cap(p, vec2(1.20, 1.46), vec2(1.52, 1.10), 0.175, 0.110); put(c, d, cap(p, vec2(1.05, 1.50), vec2(0.82, 1.42), 0.07, 0.03), br); put(c, d, hd, br); ink(c, cap(p, vec2(1.24, 1.42), vec2(1.52, 1.10), 0.055, 0.10), wh); ink(c, length(p - vec2(1.56, 1.09)) - 0.022, LINE); ink(c, length(p - vec2(1.22, 1.42)) - 0.032, LINE);
        float hn = min(min(cap(p, vec2(1.10, 1.60), vec2(0.72, 1.66), 0.055, 0.045), cap(p, vec2(0.72, 1.66), vec2(0.50, 1.84), 0.045, 0.012)), min(cap(p, vec2(1.26, 1.60), vec2(1.62, 1.62), 0.055, 0.045), cap(p, vec2(1.62, 1.62), vec2(1.84, 1.82), 0.045, 0.012))); put(c, d, hn, tones(vec3(0.5, 0.36, 0.22), vec3(0.80, 0.68, 0.48), vec3(0.96, 0.90, 0.74), vec3(1.0), 0.5 + (p.y - 1.65) * 3.0, p));
    } else if (k == 7) {
        float top = 2.32 + 0.07 * (floor(n2(vec2(p.x * 2.2, 0), 4.0) * 4.0) - 2.0), side = abs(p.x + 0.1) - 1.35 - 0.10 * (n2(vec2(p.y * 3.0, sign(p.x)), 5.0) - 0.5) - max(0.0, 0.95 - p.y) * 1.15; d = max(max(p.y - top, side * 0.75), -p.y); float st = n2(vec2(p.x * 3.4, p.y * 0.35), 7.0) * 0.65 + n2(vec2(p.x * 9.0, p.y * 1.1), 8.0) * 0.35, ba = n2(vec2(p.x * 0.4, p.y * 7.0), 9.0); float v = st * 1.15 - 0.20 - p.x * 0.16 + (ba - 0.5) * 0.25; if (p.y < 0.95) v = 0.30 + 0.6 * n2(rot(p, sign(p.x) * 0.75) * vec2(2.0, 9.0), 3.0) - p.x * 0.10; c = tones(vec3(0.30, 0.15, 0.36), vec3(0.54, 0.34, 0.58), vec3(0.80, 0.58, 0.72), vec3(1.0, 0.86, 0.82), v, p); ink(c, abs(p.y - 0.95 - 0.05 * sin(p.x * 5.0)) - 0.018, vec3(0.32, 0.16, 0.36));
    } else if (k == 8) {
        for (int i = 0; i < 9; i++) { float a = -1.15 + 0.29 * float(i); vec2 r = h2(vec2(i, 3)); vec2 t = vec2(sin(a), cos(a)) * (0.42 + 0.26 * r.x); float e = cap(p, vec2(a * 0.10, 0.0), t, 0.030, 0.008); e = min(e, cap(p, t * 0.55, t * 0.55 + vec2(sin(a + 0.6), cos(a + 0.6)) * 0.2, 0.018, 0.006)); put(c, d, e, tones(vec3(0.32, 0.10, 0.04), vec3(0.58, 0.26, 0.07), vec3(0.82, 0.52, 0.16), vec3(1.0, 0.85, 0.45), r.y + p.y * 0.5, p)); }
    } else {
        // a dust devil
        float y = clamp(p.y / 3.2, 0.0, 1.0), sw = 0.12 * sin(y * 7.0 - g.misc.x * 4.0) * y, w = 0.10 + 0.72 * pow(y, 1.4); d = max(abs(p.x - sw) - w * (0.90 + 0.10 * sin(p.y * 13.0 - g.misc.x * 9.0)), max(p.y - 3.2, -p.y)); float v = 0.5 + 0.5 * sin(p.y * 11.0 + (p.x - sw) / w * 2.2 - g.misc.x * 10.0); c = tones(vec3(0.52, 0.32, 0.12), vec3(0.76, 0.53, 0.24), vec3(0.93, 0.76, 0.46), vec3(1.0, 0.95, 0.80), v * 0.8 + 0.1 - 0.2 * (p.x - sw) / w, p);
    }
    return c;
}
vec3 sand(vec2 p, float dist) {
    float v = fb(p * 0.35, 2.0), st = n2(vec2(p.x * 1.4 + p.y * 0.3, p.y * 5.0), 4.0); float s = clamp(1.0 - dist / 34.0, 0.0, 1.0); vec3 c = tones(vec3(0.58, 0.34, 0.12), vec3(0.77, 0.52, 0.20), vec3(0.90, 0.69, 0.33), vec3(0.98, 0.86, 0.55), 0.20 + v * 0.62 + (st - 0.5) * 0.45 * s, p * 0.4);
    if (s > 0.0) { vec2 k = floor(p / 0.75), r = h2(k); vec2 q = p - (k + 0.2 + 0.6 * r) * 0.75; float m = step(0.62, n2(k * 0.21, 5.0) * 0.7 + r.x * 0.5); float e = length(q * vec2(1.0, 2.0)) - 0.10 * m; c = mix(c, vec3(0.42, 0.20, 0.07), inkAA(e + 0.05 * n2(q * 30.0, 2.0)) * s * m); float peb = length(q - 0.16) - 0.030 * r.y; c = mix(c, vec3(1.0, 0.93, 0.74), inkAA(peb) * s); }
    // the road
    float road = abs(p.x * 0.35 + p.y + 2.2 * sin(p.x * 0.11)) - 1.25; float tr = min(abs(road + 0.35), abs(road + 1.95)); c = mix(c, c * vec3(1.10, 1.10, 1.05) + 0.03, inkAA(road)); c = mix(c, vec3(0.66, 0.43, 0.17), inkAA(tr - 0.10 + 0.1 * n2(p * 2.0, 3.0)) * 0.7); return c;
}
// noise around the horizon: it runs on a circle, so it has no seam
vec2 RND; float ro(float k, float y, float s) { return vnoise(vec3(RND * k + s * 7.0, y + s)); }
float rofb(float k, float y, float s) { return ro(k, y, s) * 0.52 + ro(k * 2.1, y * 2.1, s + 1.0) * 0.27 + ro(k * 4.3, y * 4.3, s + 2.0) * 0.14 + ro(k * 8.9, y * 8.9, s + 3.0) * 0.07; }
vec3 sky(vec3 r) {
    RND = normalize(r.xz + vec2(1e-5, 0.0)); float az = abs(atan(r.x, r.z)), el = r.y / max(length(r.xz), 1e-3); vec2 p = vec2(az * 2.4, el * 2.6); vec3 c = tones(vec3(0.55, 0.88, 0.86), vec3(0.42, 0.84, 0.88), vec3(0.28, 0.77, 0.88), vec3(0.20, 0.68, 0.86), 0.18 + el * 1.0, p * 0.6);
    // heaps of cloud with a hard edge
    float n = rofb(2.76, p.y * 2.3, 3.0) * 1.05 + 0.16 * ro(12.0, p.y * 9.0, 6.0) - 0.10 * abs(el - 0.34); float cl = 0.575 - n; float under = rofb(2.76, p.y * 2.3 + 0.30, 3.0) * 1.05 + 0.16 * ro(12.0, p.y * 9.0 + 0.6, 6.0); if (el > 0.0) c = mix(c, tones(vec3(0.78, 0.86, 0.80), vec3(0.93, 0.92, 0.80), vec3(1.0, 0.98, 0.88), vec3(1.0, 1.0, 0.96), 0.55 + (n - under) * 3.2, p), inkAA(cl));
    // lilac mountains all around
    float h0 = 0.055 + 0.13 * pow(ro(2.6, 0.0, 1.0), 1.6) + 0.022 * ro(14.0, 0.0, 2.0), h1b = 0.030 + 0.10 * pow(ro(3.4, 0.0, 5.0), 1.5) + 0.016 * ro(19.0, 0.0, 8.0); vec2 R0 = RND;
    vec2 m = vec2(az * 15.0, el * 60.0); RND = rot(R0, el * 1.4); float s0 = ro(15.0, m.y * 0.22, 3.0); RND = rot(R0, -el * 1.6); float s1 = ro(19.5, m.y * 0.25, 6.0); c = mix(c, tones(vec3(0.50, 0.44, 0.66), vec3(0.62, 0.54, 0.74), vec3(0.75, 0.66, 0.80), vec3(0.92, 0.82, 0.86), s0, m * 0.1), inkAA(el - h0)); c = mix(c, tones(vec3(0.36, 0.22, 0.44), vec3(0.54, 0.36, 0.58), vec3(0.72, 0.52, 0.70), vec3(0.95, 0.78, 0.80), s1 * 1.05, m * 0.1), inkAA(el - h1b)); return mix(c, vec3(0.86, 0.66, 0.34), inkAA(el - 0.004));
}
void main() {
    int m = pc.i.x; vec3 c; float px = g.misc.w / 720.0;
    if (m == 0) { vec2 s = gl_FragCoord.xy; vec3 r = normalize(g.up.xyz * (g.frame.y - s.y) / g.frame.z + g.right.xyz * (s.x - g.frame.x) / g.frame.z + g.cam.xyz * 0.0 + g.fwd.xyz); o = vec4(press(sky(r)), 1); return; }
    if (m == 1) { float dist = length(vW - g.cam.xyz); o = vec4(press(mix(sand(vW.xz, dist), vec3(0.86, 0.66, 0.34), smoothstep(18.0, 70.0, dist) * 0.8)), 1); return; }
    if (m == 6) { float d = length(uv * vec2(1.0, 1.0)) - 2.6; float a = inkAA(d) * 0.50; if (a <= 0.0) discard; o = vec4(press(vec3(0.36, 0.17, 0.20)), a); return; }
    if (m == 5) {
        // light made of dots
        vec2 q = rot(gl_FragCoord.xy / px * 0.62, 0.78); float t = 0.5 + 0.25 * (cos(q.x) + cos(q.y)), v = (0.10 + 0.42 * uv.y) * pc.h.w * (0.85 + 0.15 * sin(uv.y * 40.0 + g.misc.x * 22.0)); float a = smoothstep(t - 0.05, t + 0.05, v + 0.12); if (a < 0.02) discard; o = vec4(1.0, 0.95, 0.62, a * 0.85); return;
    }
    if (m == 4) {
        float a = uv.x / 6.2831853, t = uv.y; vec3 n = normalize(vN), l = normalize(vec3(-0.62, 0.55, -0.5)); float v = 0.48 + 0.38 * dot(n, l) + 0.02 * n.y; vec2 p = vec2(a * 24.0, t * 2.0);
        vec3 A = vec3(0.09, 0.11, 0.15), B = vec3(0.33, 0.38, 0.42), C = vec3(0.68, 0.71, 0.69), D = vec3(0.98, 0.96, 0.86); c = tones(A, B, C, D, v, p * 0.5);
        if (t < 3.0) { c = tones(A * 0.8, A, B * 0.8, C, 0.36, p); float k = fract(a * 14.0) - 0.5; vec2 q = vec2(k * 6.2831853 / 14.0 * 0.88, (t - 1.5) * 0.52); float e = length(q) - 0.150; c = mix(c, vec3(0.05, 0.05, 0.08), inkAA(e - 0.03)); float on = 0.75 + 0.25 * sin(g.misc.x * 5.0 + floor(a * 14.0) * 1.7) + pc.h.w * 0.4; c = mix(c, mix(vec3(0.86, 0.36, 0.08), vec3(1.0, 0.78, 0.36), smoothstep(0.12, 0.0, length(q - 0.03)) * on), inkAA(e)); if (t < 1.0) { c = mix(c, tones(B, C, C, D, 0.5 + 0.5 * sin(a * 25.1), p), inkAA(abs(t - 0.62) - 0.22)); c = mix(c, mix(vec3(0.75, 0.86, 0.86), vec3(1.0, 0.97, 0.7), pc.h.w), inkAA(t - 0.36)); } }
        else if (t < 5.0) {
            // panels with grids, dials and rows of small lights
            float u = t - 3.0, side = a * 16.0; float row = u < 1.0 ? floor(u * 2.0) : 2.0; vec2 cell = vec2(fract(side + 0.5 * row) - 0.5, fract(u * 2.0) - 0.5); float id = floor(side + 0.5 * row) + 16.0 * row; vec2 r = h2(vec2(id, 2.0)); c = mix(c, c * (0.45 + 0.75 * r.x), 0.85); float w = 0.06; float ln = 0.5 - max(abs(cell.x), abs(cell.y)); vec2 s = cell * vec2(9.0, 5.0); vec3 lamp = vec3(1.0, 0.94, 0.74);
            if (r.y < 0.35) c = mix(c, lamp, inkAA(length((fract(s) - 0.5) * vec2(1.0, 1.0)) - 0.24) * step(max(abs(cell.x), abs(cell.y)), 0.36)); else if (r.y < 0.6) c = mix(c, A, inkAA(0.10 - abs(fract(s.y * 1.5) - 0.5)) * step(max(abs(cell.x), abs(cell.y)), 0.38)); else if (r.y < 0.8) c = mix(c, lamp * vec3(0.8, 0.75, 0.6), inkAA(abs(length(vec2(fract(cell.x * 3.0) - 0.5, cell.y * 1.6)) - 0.30) - 0.07)); c = mix(c, A * 0.6, inkAA(ln - w * 0.5));
        } else { c = mix(c, A, inkAA(abs(fract(a * 24.0) - 0.5) - 0.03) * 0.7); if (t > 8.0) c = mix(c, tones(vec3(0.10, 0.36, 0.42), vec3(0.25, 0.62, 0.66), vec3(0.62, 0.88, 0.84), D, v, p), 0.85); }
        o = vec4(press(c), 1); return;
    }
    float d; int k = pc.i.y; c = paint(k, uv, d); float cut = k == 7 ? 0.075 : 0.055; float e = d - cut + 0.015 * n2(uv * 5.0, 9.0); e = max(e, -uv.y - 0.02);
    if (m == 3) { float a = inkAA(e) * 0.46; if (a <= 0.0) discard; o = vec4(press(vec3(0.36, 0.17, 0.20)), a); return; }
    bool back = dot(vN, g.cam.xyz - vW) < 0.0; float alpha = inkAA(e); vec3 paper = vec3(0.99, 0.965, 0.88);
    if (pc.i.z == 1) {
        // a hole in the picture: blank paper with a dashed line to cut along; it calls when you carry the right piece
        float call = float(pc.i.w), dash = fract((uv.x + uv.y) * 2.4 + g.misc.x * call * 0.8); c = paper * (0.96 + 0.05 * n2(uv * 40.0, 2.0)); float line = abs(e + 0.075) - 0.020; if (dash < 0.55) c = mix(c, back ? vec3(0.70, 0.66, 0.58) : mix(vec3(0.35, 0.28, 0.30), vec3(0.92, 0.10, 0.12), call), inkAA(line)); if (back) c *= 0.88;
    } else { c = mix(paper, c, inkAA(d)); if (back) { float g1 = dot(c, vec3(0.3, 0.6, 0.1)); c = mix(paper * 0.90, vec3(g1) * vec3(0.95, 0.92, 0.84), 0.16); if (abs(fract(uv.y * 5.0) - 0.5) < 0.09 && fract(uv.x * 0.7 + floor(uv.y * 5.0) * 0.37) > 0.12) c = mix(c, vec3(0.45, 0.42, 0.40), inkAA(d + 0.15) * 0.55); } }
    if (pc.h.w < 1.0) { vec2 q = rot(gl_FragCoord.xy / px * 0.9, 0.78); float t = 0.5 + 0.25 * (cos(q.x) + cos(q.y)); alpha *= smoothstep(t - 0.1, t + 0.1, pc.h.w); }
    if (alpha < 0.03) discard; o = vec4(press(c), alpha);
}

#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
// The backdrop: a deep gradient with slow silk ribbons, dust, and one thing of its own for every section of the game.
layout(location = 0) in vec2 uv; layout(location = 0) out vec4 o;
float fbm(vec2 p) { float s = 0, a = 0.5; for (int i = 0; i < 4; i++) { s += a * noise(p); p = mat2(1.6, 1.2, -1.2, 1.6) * p; a *= 0.5; } return s; }
float bokeh(vec2 q, float t, float rise, float dens, float size) {   // out of focus lights that drift
    float s = 0; for (int i = 0; i < 2; i++) { vec2 g = q * (2.2 + 1.7 * float(i)) + vec2(t * 0.02 * float(1 + i), t * rise * (0.7 + 0.5 * float(i))); vec2 id = floor(g), f = fract(g) - 0.5; float h = hash(id + float(i) * 19), r = size * (0.5 + h * 0.8), d = length(f - (vec2(hash(id + 3), hash(id + 8)) - 0.5) * 0.5); s += step(1 - dens, hash(id + 13)) * smoothstep(r, r - 0.05, d) * (0.35 + 0.65 * smoothstep(r - 0.12, r, d)) * (0.6 + 0.4 * sin(t * (0.4 + h) + h * 40)); } return s;
}
vec3 scenery(int id, vec2 p, float asp, float t) {
    vec2 q = vec2((p.x - 0.5) * asp, p.y - 0.5); vec3 k = u.thC.rgb;
    if (id == 0) return k * bokeh(q, t, 0.05, 0.45, 0.30) * 0.050;                                                          // Cast: soft lights rising
    if (id == 1) { vec2 w = q * 2.0 + vec2(t * 0.03, -t * 0.05); float a = fbm(w + 2.0 * fbm(w * 0.8 + 3)), b = fbm(w * 1.2 + 9 + 2.0 * fbm(w + 5 - t * 0.02)); return vec3(1, .10, .35) * smoothstep(0.45, 0.85, a) * 0.20 + vec3(.05, .30, 1) * smoothstep(0.45, 0.85, b) * 0.22; }   // Pigment: ink in water
    if (id == 2) { float x = q.x + 0.25 * fbm(vec2(q.x * 1.2 + t * 0.04, t * 0.05)), c = fbm(vec2(x * 5.0, t * 0.10)), s = noise(vec2(x * 34.0, t * 0.35)); float y = q.y + 0.42 - 0.35 * c; return mix(vec3(.05, 1, .55), vec3(.25, .45, 1), smoothstep(0.0, -0.35, y)) * (y < 0 ? exp(y * 4.5) : exp(-y * 22)) * (0.45 + 0.55 * s) * smoothstep(0.25, 0.7, c) * 0.42; }   // Cryo: aurora
    if (id == 3) { float f = fbm(vec2(q.x * 3.0, q.y * 2.0 + t * 0.22) + fbm(q * 4.0 + t * 0.1)); return vec3(1, .30, .05) * pow(clamp(q.y + 0.62, 0, 1.2), 3) * f * 0.36; }   // Alloy: a furnace somewhere below
    if (id == 4) { vec2 a = vec2(-0.55 + 0.08 * sin(t * 0.17), 0.10 * cos(t * 0.13)), b = vec2(0.55 + 0.08 * cos(t * 0.15), 0.10 * sin(t * 0.19)); float ph = (atan(q.y - a.y, q.x - a.x) - atan(q.y - b.y, q.x - b.x)) / PI * 9.0, d = abs(fract(ph) - 0.5) / max(fwidth(ph), 1e-3); if (fwidth(ph) > 0.6) d = 9; return k * smoothstep(1.6, 0.2, d) * (0.08 + 0.12 * pow(0.5 + 0.5 * sin(length(q - a) * 9 - t * 1.4), 4)); }   // Flux: field lines between two poles
    if (id == 5) { float r = length(q * vec2(1, 1.5)) + 1e-3, a = atan(q.y * 1.5, q.x), s = 0.5 + 0.5 * sin(a * 2 + log(r) * 5.5 + t * 0.16); float n = fbm(q * 5 + 4); vec2 g = q * 46; float st = step(0.975, hash(floor(g))) * smoothstep(0.30, 0.0, length(fract(g) - 0.5)); return k * pow(s, 3) * n * exp(-r * 2.0) * 0.55 + vec3(1, .9, 1) * (exp(-r * 13) * 0.25 + st * (0.10 + 0.30 * s) * (0.6 + 0.4 * sin(t * 2 + g.x))); }   // Warp: a slow galaxy
    if (id == 6) { vec2 g = q * 3.2 + vec2(t * 0.018, t * 0.03), i0 = floor(g), fr = fract(g); float d1 = 9, d2 = 9; vec2 ic = vec2(0); for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) { vec2 oo = vec2(x, y); float e = length(oo + vec2(hash(i0 + oo), hash(i0 + oo + 31)) - fr); if (e < d1) { d2 = d1; d1 = e; ic = i0 + oo; } else d2 = min(d2, e); } float h = hash(ic + 7); return k * (smoothstep(0.05, 0.0, d2 - d1) * 0.05 + step(0.55, h) * (h - 0.5) * 0.10 * smoothstep(0.02, 0.10, d2 - d1)); }   // Brittle: cracked glass far away
    if (id == 7) { float r = length(q * vec2(1, 1.35)), w = fract(t * 0.25), s = 0; for (int i = 0; i < 4; i++) { float R = (float(i) + w) * 0.32; s += exp(-abs(r - R) * 60) * (1 - R / 1.3); } float tk = abs(fract(atan(q.y * 1.35, q.x) / (2 * PI) * 60) - 0.5); return k * (max(s, 0) * 0.13 + smoothstep(0.42, 0.47, tk) * smoothstep(0.012, 0.0, abs(r - 0.62)) * 0.12); }   // Pulse: rings that keep time with the shutters
    if (id == 8) { float a = q.x + q.y * 0.55, s = 0; for (int i = 0; i < 3; i++) s += smoothstep(0.55, 1.0, noise(vec2(a * (2.5 + 2.0 * float(i)) + t * 0.03 * float(i + 1), float(i) * 7 + t * 0.05))); return k * (s * smoothstep(0.55, -0.6, q.y) * 0.075 + bokeh(q * 1.6, t, -0.02, 0.35, 0.16) * 0.05); }   // Vault: shafts of light and gold dust
    if (id == 9) { vec2 w = q * 2.6 + vec2(0, t * 0.04); float v = 1 - abs(2 * fbm(w + 1.4 * fbm(w * 0.9 + t * 0.03)) - 1); return mix(vec3(1, .12, .01), vec3(1, .42, .08), smoothstep(0.92, 1.0, v)) * (pow(v, 26) * 0.16 + pow(v, 7) * 0.05) * smoothstep(-0.85, 0.5, q.y); }   // Crucible: molten veins
    float r = length(q + vec2(0, 0.62)), a = atan(q.x, q.y + 0.62), ry = noise(vec2(a * 9 + t * 0.05, 1)) * 0.6 + noise(vec2(a * 23 - t * 0.08, 4)) * 0.4; return mix(k, vec3(.75, .85, 1), 0.4) * (pow(ry, 2.0) * exp(-r * 1.5) * 0.55 + bokeh(q, t, 0.04, 0.4, 0.24) * 0.05);   // Zenith: daylight from above
}
void main() {
    float t = u.misc.x, asp = pc.a.x; vec2 p = uv; vec3 c = mix(u.thB.rgb * 1.15, u.thA.rgb, smoothstep(0.0, 1.0, length((p - vec2(0.62, 0.30)) * vec2(0.9, 1.15))));
    c += u.thC.rgb * 0.05 * exp(-dot((p - vec2(0.5, 0.42)) * vec2(1.6, 2.6), (p - vec2(0.5, 0.42)) * vec2(1.6, 2.6))); c += scenery(int(u.misc.y + 0.5), p, asp, t) * u.misc.z;
    for (int i = 0; i < 7; i++) {
        float k = float(i), x = p.x * asp;
        float y = 0.60 + 0.012 * k + (0.075 + 0.006 * k) * sin(x * 1.55 + t * 0.21 + k * 0.23) + 0.035 * sin(x * 3.3 - t * 0.33 + k * 0.42) + 0.012 * sin(x * 7.1 + t * 0.5 + k * 0.9);
        float d = p.y - y, th = 0.0016 + 0.0012 * (1 + sin(x * 2.2 + k * 1.3 + t * 0.4)); float crest = 0.45 + 0.55 * sin(x * 1.9 - t * 0.27 + k * 0.8);
        c += u.thC.rgb * exp(-abs(d) / th) * 0.10 * crest; c += u.thC.rgb * (d > 0 ? exp(-d * 13) : exp(d * 90)) * 0.020 * (0.6 + 0.4 * crest);
    }
    for (int i = 0; i < 2; i++) { vec2 q = p * vec2(asp, 1) * (9.0 + 7.0 * float(i)) + vec2(t * 0.09, -t * (0.05 + 0.03 * float(i))); vec2 id = floor(q), f = fract(q) - 0.5; float h = hash(id + float(i) * 37); vec2 off = (vec2(hash(id + 5), hash(id + 9)) - 0.5) * 0.7; float d = length(f - off); c += u.thC.rgb * smoothstep(0.045, 0.0, d) * step(0.80, h) * (0.5 + 0.5 * sin(t * (0.6 + h) + h * 60)) * 0.35; }
    o = vec4(max(c, 0), 1);
}

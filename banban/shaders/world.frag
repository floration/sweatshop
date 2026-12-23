#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 3) uniform sampler2DArray tiles;
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 wn;
layout(location = 2) in vec3 lp;
layout(location = 3) in vec3 ln;
layout(location = 4) in vec3 uv;
layout(location = 5) in vec4 c;
layout(location = 6) flat in int id;
layout(location = 7) flat in int kd;
layout(location = 0) out vec4 o;
const float WH = 0.45;
bool wallAt(uint k, ivec2 g) { int m = int(lev[k].info.x) + 2; if (g.x < 0 || g.y < 0 || g.x >= m || g.y >= m) return false; int b = g.y * m + g.x; return (lev[k].walls[b >> 5] >> (b & 31) & 1u) != 0u; }
// Hard shadows, the way that machine did them with volumes: a ray from the surface to the sun through the board's grid and its boxes.
float sun(vec3 p, vec3 l, uint k, int skip) {
    float half_ = float(lev[k].info.x + 2u) * 0.5; vec2 g = p.xz + half_; ivec2 cell = ivec2(floor(g)); vec2 inv_ = 1.0 / (abs(l.xz) + 1e-6); ivec2 st = ivec2(sign(l.xz)); vec2 t = (mix(fract(g), 1.0 - fract(g), step(0.0, l.xz))) * inv_; float at = 0.0;
    if (p.y > -0.02) for (int i = 0; i < 6; i++) { float y = p.y + l.y * at; if (y > WH) break; if (wallAt(k, cell)) return 0.0; if (t.x < t.y) { at = t.x; t.x += inv_.x; cell.x += st.x; } else { at = t.y; t.y += inv_.y; cell.y += st.y; } }
    uint a = lev[k].info.y, n = lev[k].info.z; for (uint i = 0u; i < n; i++) { if (int(i) == skip) continue; vec3 bc = box[(a + i) * 2u].xyz, bh = box[(a + i) * 2u + 1u].xyz; vec3 iv = 1.0 / (l + vec3(1e-7)); vec3 t0 = (bc - bh - p) * iv, t1 = (bc + bh - p) * iv; vec3 mn = min(t0, t1), mx = max(t0, t1); float e = max(mn.x, max(mn.y, mn.z)), f = min(mx.x, min(mx.y, mx.z)); if (f > max(e, 0.0)) return 0.0; }
    return 1.0;
}
float contact(vec3 p, uint k, int skip) {
    float ao = 1.0, half_ = float(lev[k].info.x + 2u) * 0.5; vec2 g = p.xz + half_, f = fract(g); ivec2 cl = ivec2(floor(g)); float h = clamp(1.0 - p.y / WH, 0.0, 1.0);
    if (wallAt(k, cl + ivec2(1, 0))) ao *= 1.0 - 0.38 * h * exp((f.x - 1.0) * 7.0); if (wallAt(k, cl - ivec2(1, 0))) ao *= 1.0 - 0.38 * h * exp(-f.x * 7.0); if (wallAt(k, cl + ivec2(0, 1))) ao *= 1.0 - 0.38 * h * exp((f.y - 1.0) * 7.0); if (wallAt(k, cl - ivec2(0, 1))) ao *= 1.0 - 0.38 * h * exp(-f.y * 7.0);
    uint a = lev[k].info.y, n = lev[k].info.z; for (uint i = 0u; i < n; i++) { if (int(i) == skip) continue; vec3 bc = box[(a + i) * 2u].xyz, bh = box[(a + i) * 2u + 1u].xyz; if (box[(a + i) * 2u].w > 0.5 && p.y > 0.03) continue; /* a raised floor only darkens the floor beside it */ vec3 d = max(abs(p - bc) - bh, 0.0); ao *= 1.0 - 0.45 * exp(-length(d) * 9.0 / max(bh.x * 2.2, 0.1)); }
    return ao;
}
float sq(vec2 p, float r) { vec2 d = abs(p); return max(d.x, d.y) - r; }
float ln_(float d, float w) { float a = fwidth(d) + 1e-4; return 1.0 - smoothstep(w - a, w + a, abs(d)); }
float fil(float d) { float a = fwidth(d) + 1e-4; return 1.0 - smoothstep(-a, a, d); }
vec3 skyAt(vec3 r, vec3 hz) { float t = clamp(r.y * 0.5 + 0.5, 0.0, 1.0); return mix(mix(vec3(0.20, 0.17, 0.24), hz, smoothstep(0.25, 0.5, t)), vec3(0.98, 0.99, 1.0), smoothstep(0.5, 0.85, t)); }
void main() {
    Inst I = inst[id]; uint k = uint(I.misc.x); Lev L = lev[k]; int own = int(I.misc.y); float A = I.misc.z, B = I.misc.w, time = pc.cam.w; vec3 n = normalize(ln), l = L.light.xyz; vec3 alb = c.rgb, glow = vec3(0.0); float gloss = 0.0, alpha = 1.0; vec2 q = uv.xy - 0.5;
    float th = L.light.w * 32.0;
    if (uv.z >= -0.5) { vec4 t = texture(tiles, vec3(uv.xy, th + uv.z)); alb *= t.rgb; if (kd == 6) { if (t.a < 0.5) discard; } }
    if (kd == 1 || kd == 8) gloss = c.a; if (kd == 8) alb *= I.tint.rgb; if (kd == 7) gloss = 0.45;
    if (kd == 2) { // a place for a crate. A: how full
        float a = 0.0; vec3 e = mix(vec3(1.0, 0.86, 0.10), vec3(0.25, 1.0, 0.45), A); float z = fract(-time * 0.35); for (int i = 0; i < 3; i++) { float r = 0.42 * pow(0.62, float(i) + z * (1.0 - A)); float v = i == 0 ? 1.0 - z * (1.0 - A) * 0.0 : 1.0; a = max(a, ln_(sq(q, r), 0.028 * (r / 0.42) + 0.006) * v); } float corner = ln_(sq(q, 0.44), 0.035); a = max(a, corner);
        alpha = max(a, fil(sq(q, 0.44)) * 0.5); alb = mix(vec3(0.10, 0.07, 0.16), e, a); glow = e * a * 0.55; }
    if (kd == 3) { // your place. The face on it is how you have to stand. A: matched
        vec3 e = mix(vec3(1.0, 0.50, 0.08), vec3(0.25, 1.0, 0.45), A); float pl = 0.5 + 0.5 * sin(time * 3.0); float fr = ln_(sq(q, 0.42), 0.035); vec2 f = vec2(abs(q.x) - 0.16, q.y - 0.12); float eye = fil(length(f * vec2(1.0, 0.72)) - 0.105); float pu = fil(length((f - vec2(0.0, 0.03)) * vec2(1.0, 0.8)) - 0.05); float brow = ln_(sq(q, 0.30 + 0.05 * pl), 0.012);
        float a = max(max(fr, eye), brow); alpha = max(a, fil(sq(q, 0.42)) * 0.72); alb = mix(vec3(0.16, 0.07, 0.10), mix(e, vec3(1.0), eye), a); alb = mix(alb, vec3(0.05), pu); glow = mix(e, vec3(1.0), eye) * a * (1.0 - pu) * (0.35 + 0.25 * pl); }
    if (kd == 4) { // turntable. A: +1 clockwise, -1 counter
        float r = length(q); if (r > 0.46) discard; vec2 d = q / max(r, 1e-4); float an = atan(q.y, q.x) * A; float gr = 0.5 + 0.5 * sin(r * 260.0); float fw = fwidth(r) * 260.0; gr = mix(gr, 0.5, clamp(fw * 0.4, 0.0, 1.0)); alb = vec3(0.07, 0.07, 0.10) * (0.7 + 0.6 * gr); float s = fract((an - time * 2.2) / 6.28318 * 3.0); float band = fil(abs(r - 0.30) - 0.055 * smoothstep(0.0, 0.1, s) * (s < 0.52 ? 1.0 : clamp((0.80 - s) / 0.28, 0.0, 1.0) * 2.0)); vec3 e = A > 0.0 ? vec3(0.15, 0.95, 1.0) : vec3(1.0, 0.35, 0.85); band *= step(s, 0.80);
        alb = mix(alb, e, band); glow = e * band * 0.6; float lab = fil(r - 0.13); alb = mix(alb, e, lab); alb = mix(alb, vec3(0.95), fil(r - 0.03)); alb = mix(alb, vec3(0.85), ln_(r - 0.44, 0.012)); gloss = 0.5; float sh = pow(abs(dot(d, normalize(vec2(cos(time * 0.0 + 0.7), 0.7)))), 14.0); alb += sh * 0.25 * (1.0 - lab); }
    if (kd == 5) { // mirror
        float fr = fil(-sq(q, 0.40)); vec2 g = q; float b = smoothstep(0.02, 0.03, fract((q.x + q.y * 0.6) * 1.1 + time * 0.12)); float st = smoothstep(0.55, 0.60, b * fract((q.x + q.y * 0.6) * 1.1 + time * 0.12)); vec3 m = mix(vec3(0.55, 0.78, 0.95), vec3(0.88, 0.97, 1.0), st); float tri = max(abs(q.y) - (0.27 - abs(q.x)) * 0.9, 0.05 - abs(q.x)); vec3 e = q.x > 0.0 ? vec3(1.0, 0.30, 0.55) : vec3(0.20, 0.45, 1.0); float t = fil(tri); float mid = fil(abs(q.x) - 0.012) * fil(abs(q.y) - 0.34); alb = mix(mix(m, e, t), vec3(0.1, 0.12, 0.3), mid); alb = mix(alb, vec3(0.85, 0.80, 0.55), fr); glow = alb * 0.25; gloss = 0.6; if (sq(q, 0.46) > 0.0) discard; }
    if (kd == 9) { // button plate. A: held down
        float r = length(q); if (r > 0.47) discard; vec3 e = mix(vec3(1.0, 0.20, 0.14), vec3(0.25, 1.0, 0.45), A); alb = mix(vec3(0.20, 0.19, 0.26), vec3(0.62, 0.62, 0.70), fil(abs(r - 0.43) - 0.035)); float an = atan(q.y, q.x) / 6.28318 * 12.0; float ring = fil(abs(r - 0.345) - 0.026) * step(fract(an), mix(0.6, 1.0, A)); alb = mix(alb, e, ring); glow = e * ring * 0.7; gloss = 0.3; }
    if (kd == 10) { // bed, pillow to the north, with a moon on the blanket
        float ed = sq(q, 0.45); if (ed > 0.0) discard; alb = mix(vec3(0.17, 0.22, 0.66), vec3(0.24, 0.31, 0.80), step(0.5, fract((q.x + q.y) * 6.0))); float fold = fil(-q.y - 0.10) ; vec2 pl = abs(q - vec2(0.0, -0.27)) - vec2(0.27, 0.075); float pd = length(max(pl, 0.0)) + min(max(pl.x, pl.y), 0.0) - 0.05; alb = mix(alb, vec3(0.80, 0.84, 0.95), 1.0 - fold); alb = mix(alb, vec3(0.62, 0.66, 0.84), fil(abs(q.y + 0.10) - 0.018)); alb = mix(alb, vec3(1.0), fil(pd)); alb = mix(alb, vec3(0.60, 0.64, 0.80), ln_(pd, 0.010));
        vec2 m = q - vec2(0.0, 0.16); float mo = fil(length(m) - 0.165) * (1.0 - fil(length(m - vec2(0.075, -0.045)) - 0.140)); vec3 e = vec3(1.0, 0.88, 0.35); alb = mix(alb, e, mo); glow = e * mo * (0.35 + 0.25 * sin(time * 2.0)); alb = mix(alb, vec3(0.42, 0.24, 0.13), fil(-(ed + 0.035))); }
    if (kd == 11 || kd == 12) { // the edge you can walk over: arrows that run off the side
        vec2 f = kd == 11 ? uv.xy : uv.yx; float s = kd == 11 ? fract(f.x * 2.0 + abs(f.y - 0.5) * 1.1 - time * 0.9) : fract(f.x * 2.0) - 0.05; float a = fil(abs(s - 0.45) - 0.20) * fil(abs(f.y - 0.5) - (kd == 11 ? 0.40 : 0.30)); float rail = fil(abs(abs(f.y - 0.5) - 0.455) - 0.022); vec3 e = vec3(0.20, 1.0, 0.72); alb = mix(vec3(0.05, 0.16, 0.20), e, max(a * 0.85, rail)); glow = e * max(a * 0.42, rail * 0.35); gloss = 0.25; }
    float haze = L.haze.a; vec3 P = lp + n * 0.012; float nl = max(dot(n, l), 0.0), sh = nl > 0.0 ? sun(P, l, k, own) : 0.0; float ao = lp.y > -0.05 ? contact(P, k, own) : 1.0;
    if (L.info.w > 0u && sh > 0.0) { uint pk = (L.info.w & 0xffffu) - 1u; vec4 h = vec4(P, 1.0); vec3 pp = vec3(dot(L.par[0], h), dot(L.par[1], h), dot(L.par[2], h)); vec3 pl = normalize(vec3(dot(L.par[0].xyz, l), dot(L.par[1].xyz, l), dot(L.par[2].xyz, l))); sh *= sun(pp, pl, pk, int(L.info.w >> 16)); }
    // lit in gamma space with a hemisphere and one sun, like the hardware
    vec3 amb = mix(vec3(0.40, 0.36, 0.50), vec3(0.62, 0.66, 0.76), n.y * 0.5 + 0.5); vec3 col = alb * (amb * ao + vec3(0.86, 0.80, 0.66) * nl * sh);
    vec3 v = normalize(pc.cam.xyz - wp), N = normalize(wn); vec3 r = reflect(-v, N);
    if (gloss > 0.0) { float fr = 0.12 + 0.88 * pow(1.0 - max(dot(N, v), 0.0), 4.0); col = mix(col, skyAt(r, L.haze.rgb), clamp(gloss * fr, 0.0, 1.0)); vec3 sl = normalize(vec3(-0.45, 0.80, 0.40)); col += gloss * pow(max(dot(r, sl), 0.0), 40.0) * 0.8 * max(sh, 0.3); }
    if (kd != 8) col *= I.tint.rgb; col += glow + alb * I.tint.a;
    float lum = dot(col, vec3(0.3, 0.55, 0.15)); col = mix(col, mix(vec3(lum), col, 0.75), min(haze * 1.6, 1.0)); col = mix(col, L.haze.rgb, haze); float dist = length(pc.cam.xyz - wp); float fog = 1.0 - exp(-max(dist - 30.0, 0.0) * 0.0035); if (haze > 0.0) col = mix(col, L.haze.rgb, fog);
    o = vec4(col, alpha);
}

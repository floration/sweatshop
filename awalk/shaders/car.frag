#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(push_constant) uniform P { vec4 r0, r1, r2; vec4 paint, paint2, p0, p1; } pc;
layout(location = 0) in vec3 rel; layout(location = 1) in vec3 nrm; layout(location = 2) in vec3 lp; layout(location = 3) in vec4 f0; layout(location = 4) in vec4 f1; layout(location = 5) flat in int mat; layout(location = 6) in vec3 ln;
layout(location = 0) out vec4 o;
// f0: glass, lamp, black trim, door line. f1: second colour, outside the wheel openings, lamp core, bonnet line. All signed distances in metres, inside positive.
// p0: metallic, matte, damage, light level (tunnel). p1: headlights, brake, siren phase (<0 none), racing stripes on
float cov(float x) { return sat(x / max(fwidth(x), 1e-5) + 0.5); }
float gap(float x, float w) { float f = max(fwidth(x), 1e-5); return sat((w - abs(x)) / f + 0.5) * sat(w * 2.0 / f); }
vec3 env(vec3 r, float rough) {
    if (u.misc2.x > 0.5) return min(studio(r), vec3(1.1));     // a whole flat face can mirror a lamp at once
    vec3 c = skyBase(r);
    float az = atan(r.x, -r.z) / 6.2831853; float tree = texture(noiseTex, vec2(az * 6.0, 0.31)).r * 0.16 + 0.015;
    c = mix(c, u.ground.rgb * 0.35 + u.horizon.rgb * 0.06, smoothstep(tree + 0.03 + rough, tree - rough, r.y) * 0.85);
    if (u.misc.y > 0.05 && r.y > 0.05) { float cl = texture(noiseTex, r.xz / (r.y + 0.25) * 0.09).r; c = mix(c, u.horizon.rgb * 1.25 + u.sunCol.rgb * 0.05, smoothstep(0.5, 0.72, cl) * 0.5); }
    return c * mix(0.12, 1.0, pc.p0.w) + (1.0 - pc.p0.w) * vec3(1.0, 0.6, 0.28) * smoothstep(0.10, 0.0, abs(abs(r.x) - 0.45)) * step(0.3, r.y) * 1.6;
}
void main() {
    if (mat == 0) { float keep = cov(f1.y); if (keep < 0.1) discard; gl_SampleMask[0] = keep > 0.85 ? 15 : keep > 0.6 ? 7 : keep > 0.35 ? 5 : 1; } else gl_SampleMask[0] = 15;   // the wheel openings
    vec3 n = normalize(nrm); vec3 v = -normalize(rel); if (dot(n, v) < 0.0 && mat != 0) n = -n; float lit = pc.p0.w;
    float sh = shadowAt(rel, n) * lit; float nl = max(dot(n, u.sun.xyz), 0.0), nv = max(dot(n, v), 0.0); vec3 h = normalize(u.sun.xyz + v); float nh = max(dot(n, h), 0.0);
    vec3 amb = u.misc2.x > 0.5 ? mix(vec3(0.09), vec3(0.46, 0.475, 0.52), n.y * 0.5 + 0.5) : hemi(n) * mix(0.25, 1.0, lit) + (1.0 - lit) * vec3(0.28, 0.17, 0.08);
    amb *= mix(0.60, 1.0, smoothstep(0.0, 0.50, lp.y));
    amb += u.sunCol.rgb * vec3(0.95, 0.85, 0.75) * 0.09 * (0.6 - 0.4 * n.y) * lit;   // light bounced up off the road
    float base0 = u.misc2.x > 0.5 ? 0.11 : 0.075;
    vec3 a = vec3(0.02); float metal = 0.0, coat = 0.0, spec = 0.2, gloss = 60.0; vec3 emi = vec3(0.0); vec3 sunC = u.sunCol.rgb;
    float siren = pc.p1.z;
    if (mat == 0) {
        float glass = cov(f0.x), lamp = cov(f0.y), trim = cov(f0.z), liv = cov(f1.x), stripe = pc.p1.w * cov(0.10 - abs(abs(lp.x) - 0.17)) * step(0.3, ln.y + abs(ln.z)), core = cov(f1.z);
        vec3 base = mix(pc.paint.rgb, pc.paint2.rgb, max(liv, stripe));
        float dm = fract(pc.p0.z); if (dm > 0.01) { vec4 s = texture(noiseTex, vec2(lp.z * 0.30, lp.y * 7.0 + lp.x * 2.6)), s2 = texture(noiseTex, vec2(lp.z * 0.23 + lp.x * 0.1, lp.y * 0.5));
            float v = s.r * 0.70 + s2.a * 0.40, e = 0.92 - dm * 0.21, pr = smoothstep(e, e + 0.03, v), sc = smoothstep(e + 0.05, e + 0.09, v); base = mix(base, base * 0.6 + 0.07, pr * 0.7); base = mix(base, vec3(0.34, 0.345, 0.36), sc * 0.9); n = normalize(n + (s2.rgb - 0.5) * dm * 0.55); coat -= sc * 0.6; }
        metal = pc.p0.x; coat += 1.0 - pc.p0.y; a = base; spec = 0.0;
        float ln1 = max(gap(f0.w, 0.0045), gap(f1.w, 0.0045)) * (1.0 - glass); a *= 1.0 - 0.88 * ln1; coat *= 1.0 - ln1;
        a = mix(a, vec3(0.032), trim); metal *= 1.0 - trim; coat *= 1.0 - trim * 0.75;
        if (trim > 0.0) { vec2 g = abs(fract(vec2(lp.x + lp.y, lp.x - lp.y) * 22.0) - 0.5); a += trim * 0.035 * smoothstep(0.36, 0.46, max(g.x, g.y)) * step(0.3, abs(ln.z)); }
        // painted on: shading into the panel gaps, sun on the edges next to them, road dust along the sills
        float gp = min(abs(f0.w), abs(f1.w)), body = (1.0 - trim) * (1.0 - glass); a *= 1.0 - 0.20 * smoothstep(0.030, 0.0, gp) * body; a *= 1.0 + 0.16 * smoothstep(0.006, 0.0, abs(gp - 0.011)) * body;
        a *= mix(1.0, mix(0.72, 1.05, smoothstep(0.18, 0.80, lp.y)), body); if (u.misc2.x < 0.5) { vec4 dn = texture(noiseTex, vec2(lp.z * 0.55 + lp.x * 0.3, lp.y * 0.9)); float du = smoothstep(0.62, 0.16, lp.y + (dn.r - 0.5) * 0.35) * (0.35 + 0.4 * dn.a) * (1.0 - glass) * (1.0 - lamp); a = mix(a, u.ground.rgb * 0.45 + vec3(0.07, 0.06, 0.05), du * 0.55); coat *= 1.0 - 0.6 * du; metal *= 1.0 - 0.5 * du; }
        float uf = smoothstep(-0.62, -0.88, ln.y) * step(lp.y, 0.45); if (uf > 0.0) {     // underneath, for when it's upside down: ribbed floor pan, sump, driveshaft, exhaust and silencer, axles
            vec3 R = normalize(vec3(pc.r0.x, pc.r1.x, pc.r2.x)), F = normalize(vec3(pc.r0.z, pc.r1.z, pc.r2.z)); float x = lp.x, z = lp.z, nx_ = 0.0, nz_ = 0.0, mt = 0.0; vec3 q = vec3(0.075, 0.073, 0.070) * (0.7 + 0.6 * texture(noiseTex, lp.xz * 0.9).r);
            float rb = fract(z * 4.5); if (abs(abs(x) - 0.48) < 0.20 && abs(z) < 1.05) { nz_ = (rb < 0.18 ? 1.0 : rb > 0.32 && rb < 0.50 ? -1.0 : 0.0) * 0.55; q *= rb > 0.18 && rb < 0.32 ? 1.35 : 1.0; }
            if (abs(abs(x) - 0.78) < 0.045) { q *= 1.5; nx_ = (abs(x) - 0.78) * sign(x) * 14.0; }
            float ax = min(abs(z - 1.32), abs(z + 1.32)); if (ax < 0.10) { q = vec3(0.11); nz_ = ((abs(z - 1.32) < 0.2 ? z - 1.32 : z + 1.32)) * 8.0; mt = 0.4; }
            if (abs(x) < 0.075 && z < 0.85 && z > -1.30) { q = vec3(0.20); nx_ = x * 11.0; mt = 0.6; }
            if (abs(x - 0.20) < 0.045 && z < 1.0 && z > -1.75) { q = vec3(0.23, 0.17, 0.12); nx_ = (x - 0.20) * 18.0; mt = 0.6; }
            if (max(abs(x) / 0.55, abs(z + 1.80) / 0.17) < 1.0) { q = vec3(0.24, 0.22, 0.20); nz_ = (z + 1.80) * 5.0; mt = 0.6; }
            if (max(abs(x) / 0.26, abs(z - 1.10) / 0.36) < 1.0) { q = vec3(0.14); nx_ = 0.0; nz_ = 0.45 * sin(z * 70.0); mt = 0.5; }
            float occ_ = smoothstep(0.0, 0.03, abs(abs(x) - 0.92)); a = mix(a, q * mix(0.6, 1.0, occ_), uf); n = normalize(n + (R * nx_ + F * nz_) * uf); metal = mix(metal, mt, uf); coat *= 1.0 - 0.85 * uf; spec = mix(spec, 0.25, uf); nl = max(dot(n, u.sun.xyz), 0.0); amb = mix(amb, hemi(n) * mix(0.25, 1.0, lit) + u.sunCol.rgb * 0.06 * lit, uf * 0.8); }
        if (glass > 0.01) {     // seats, a dash and a driver's side wheel, seen through the tint
            vec3 ld = -(v.x * pc.r0.xyz + v.y * pc.r1.xyz + v.z * pc.r2.xyz); vec3 in_ = vec3(0.012, 0.013, 0.016);
            for (int i = 0; i < 2; i++) { float zs = i == 0 ? -0.30 : 0.46, tz = (zs - lp.z) / (abs(ld.z) < 1e-3 ? 1e-3 : ld.z); vec3 p = lp + ld * tz; if (tz < 0.0 || abs(p.x) > 0.70) continue; float sx = abs(p.x) - 0.36;
                if (i == 0) { float b = min(0.215 - abs(sx) - 0.12 * max(p.y - 0.80, 0.0), 0.94 - p.y), hd = min(0.105 - abs(sx), 0.075 - abs(p.y - 1.02)); float s = sat(max(b, hd) * 60.0); in_ = mix(in_, vec3(0.115, 0.085, 0.062) * (0.45 + 0.75 * smoothstep(0.5, 1.0, p.y)) * (0.75 + 0.4 * step(0.06, abs(sx))), s); }
                else { float s = sat((0.80 + 0.05 * sat(1.0 - abs(p.x + 0.36) * 4.0) - p.y) * 60.0); in_ = mix(in_, vec3(0.040, 0.041, 0.045), s); float w = abs(length(vec2(p.x + 0.36, p.y - 0.82)) - 0.16); in_ = mix(in_, vec3(0.020), sat((0.014 - w) * 90.0)); } }
            if (pc.paint.w > 0.5 && u.misc2.x < 0.5) {     // somebody at the wheel, behind or in front of the seats depending on where you look from
                float tz = (-0.10 - lp.z) / (abs(ld.z) < 1e-3 ? 1e-3 : ld.z); vec3 p = lp + ld * tz; if (tz > 0.0) { vec2 q = vec2(p.x + 0.36, p.y); bool cop = siren >= 0.0; float hd = 0.105 - length((q - vec2(0.0, 1.03)) * vec2(1.12, 0.92)), sh2 = min(0.225 - abs(q.x) - 0.35 * max(q.y - 0.80, 0.0), 0.90 - q.y); vec3 sk = vec3(0.30, 0.18, 0.115), top = cop ? vec3(0.025, 0.035, 0.075) : pc.paint.rgb * 0.35 + 0.03; vec3 dc = hd > sh2 ? (q.y > 1.055 ? (cop ? vec3(0.02, 0.025, 0.05) : vec3(0.035, 0.022, 0.015)) : ld.z < 0.0 ? sk : vec3(0.05, 0.032, 0.022)) : top; if (ld.z < 0.0 && hd > 0.0 && abs(q.y - 1.045) < 0.014) dc = vec3(0.01); float hide = ld.z > 0.0 ? step(0.94, q.y) * step(0.105, length((q - vec2(0.0, 1.02)) * vec2(1.0, 1.3))) : 1.0; in_ = mix(in_, dc, sat(max(hd, sh2) * 60.0) * max(hide, 0.0)); } }
            a = mix(a, in_, glass); float fr_ = 1.0 - cov(f0.x - 0.016); a = mix(a, vec3(0.012), glass * fr_);
            float dg = fract(pc.p0.z); if (dg > 0.45) { vec2 cq = vec2(lp.x + lp.z * 0.35, lp.y * 1.3 + lp.z * 0.6); float w1 = texture(noiseTex, cq * 0.42).b, w2 = texture(noiseTex, cq * 1.15 + 0.37).b, cr = max(smoothstep(0.045, 0.0, abs(w1 - 0.5)), 0.6 * smoothstep(0.035, 0.0, abs(w2 - 0.5))) * smoothstep(0.45, 0.85, dg); a = mix(a, vec3(0.42, 0.45, 0.47), cr * glass * 0.75); } }
        metal *= 1.0 - glass; coat = mix(coat, 1.0, glass);
        if (lamp > 0.01) { vec2 q = vec2(abs(lp.x), lp.y); float rib = 0.55 + 0.45 * step(0.30, fract(q.x * 38.0)), rim = 1.0 - cov(f0.y - 0.009), bowl = smoothstep(0.0, 0.035, f1.z); vec3 la = lp.z > 0.0 ? mix(vec3(0.115, 0.125, 0.145) * rib, vec3(0.62, 0.65, 0.70) * (0.55 + 0.45 * bowl), core) : vec3(0.30, 0.012, 0.010) * rib * mix(0.75, 1.5, step(0.5, fract(q.y * 42.0))); la = mix(la, vec3(0.015), rim * 0.9); a = mix(a, la, lamp); }
        metal *= 1.0 - lamp; coat = mix(coat, 1.0, lamp);
        if (lp.z > 0.0) { emi = vec3(1.0, 0.96, 0.88) * (core * (0.5 + 9.0 * pc.p1.x) + lamp * (0.05 + 0.6 * pc.p1.x)) ;
            if (siren >= 0.0) { float w = step(0.5, fract(siren * 2.0 + (lp.x > 0.0 ? 0.5 : 0.0))); emi += lamp * w * vec3(3.0); } }
        else emi = vec3(1.0, 0.035, 0.02) * (core * (0.35 + 1.8 * pc.p1.x + 9.0 * pc.p1.y) + lamp * (0.03 + 0.2 * pc.p1.x + 1.3 * pc.p1.y));
    } else if (mat == 1) { a = vec3(0.045); vec4 t = texture(noiseTex, lp.zy * 3.0); a *= 0.7 + 0.6 * t.r; spec = 0.10; gloss = 14.0; float r = length(lp.yz), an = atan(lp.z, lp.y) / 6.2831853;
        if (abs(lp.x) < 0.43) { float g = step(0.30, abs(fract(an * 40.0 + abs(lp.x) * 2.2) - 0.5) * 2.0) * step(0.06, abs(abs(lp.x) - 0.15)); a *= 0.35 + 0.95 * g; }     // tread
        else { a *= 0.85 + 0.4 * step(0.5, fract(r * 24.0)) * step(0.88, r); float w = step(abs(r - 0.835), 0.028) * step(abs(fract(an * 2.0) - 0.5), 0.16) * step(0.35, fract(an * 44.0)); a = mix(a, vec3(0.42), w * 0.8); } }     // tyre, with something written on the wall
    else if (mat == 2) { float r = length(lp.yz); a = pc.paint2.rgb * mix(0.45, 1.05, smoothstep(0.10, 0.60, r)); metal = 0.75; coat = 0.35; spec = 0.6; }                                                                          // rim
    else if (mat == 3) { a = vec3(0.55, 0.56, 0.58); metal = 1.0; coat = 0.2; }                                                                              // bright metal
    else if (mat == 4) { a = vec3(0.034); spec = 0.25; gloss = 40.0; coat = 0.12; }                                                                         // black plastic, carbon
    else if (mat == 5 || mat == 6) { bool red = mat == 5; vec3 c = red ? vec3(1.0, 0.03, 0.03) : vec3(0.04, 0.14, 1.0); a = c * 0.15; coat = 0.6; if (siren >= 0.0) { float p = fract(siren + (red ? 0.0 : 0.5)); float f = step(p, 0.42) * step(0.35, fract(p * 9.0)); emi = c * (0.4 + 22.0 * f); } }
    else if (mat == 7) { a = vec3(0.010, 0.012, 0.015); coat = 1.0; }
    else if (mat == 8) { a = pc.paint.rgb; metal = pc.p0.x; coat = 1.0 - pc.p0.y; }                                                                          // painted part
    else if (mat == 9) { a = vec3(0.30, 0.30, 0.32); metal = 0.8; coat = 0.1; spec = 0.5; }                                                                  // brake disc
    else if (mat == 10) { a = vec3(0.004); amb *= 0.3; sh = 0.0; }                                                                                          // wheel well
    else if (mat == 11) { a = vec3(0.65, 0.07, 0.02); coat = 0.3; }                                                                                           // caliper
    else if (mat == 12) { a = vec3(0.80); coat = 0.3; }                                                                                                       // white box
    else if (mat == 13) { a = vec3(0.1); emi = vec3(0.35, 0.65, 1.0) * 2.5; }                                                                                 // thin glow strip
    else if (mat == 14) {      // number plate: a blue band and six characters off a 3 by 5 grid
        vec2 q = f0.xy; a = vec3(0.74, 0.73, 0.68); if (abs(ln.z) > 0.5) { vec2 g = vec2((q.x * -sign(ln.z) + 0.84) / 1.68 * 6.0, (q.y + 0.62) / 1.12); float k = floor(g.x), cx = (fract(g.x) - 0.12) / 0.76 * 3.0, cy = g.y * 5.0; if (g.x > 0.0 && g.x < 6.0 && cx > 0.0 && cx < 3.0 && cy > 0.0 && cy < 5.0) { const int GL[24] = int[24](075557, 026227, 071747, 071717, 055711, 074717, 074757, 071122, 075757, 075717, 025755, 034443, 074647, 055755, 055655, 044447, 075744, 072222, 055552, 055255, 071247, 055557, 074644, 011157); float seed = floor(dot(pc.paint.rgb, vec3(91.0, 57.0, 33.0))) + k * 7.0, h_ = fract(sin(seed * 12.9 + 4.1) * 4375.5); int gi = k < 3.0 ? 10 + int(h_ * 13.99) : int(h_ * 9.99); if (((GL[gi] >> (3 * int(cy) + 2 - int(cx))) & 1) == 1) a = vec3(0.03, 0.04, 0.10); } if (q.y > 0.66) a = vec3(0.05, 0.12, 0.38); if (max(abs(q.x) * 1.0, abs(q.y)) > 0.93) a = vec3(0.04); } coat = 0.2; }
    else if (mat >= 15) {      // things out of a disaster: 15 rock and concrete, 16 bark, 17 layered sandstone, 18 a building front, 20 deck planks. p1.x is how hot they glow
        float sc = length(vec3(pc.r0.x, pc.r1.x, pc.r2.x)); vec3 q = lp * sc, w = pow(abs(ln), vec3(4.0)); w /= w.x + w.y + w.z; coat = 0.0; spec = 0.05; amb = hemi(n) + u.sunCol.rgb * 0.06; float hot = pc.p1.x, hh = 0.5; vec3 t;
        if (mat == 16) { float an = atan(lp.x, lp.z) / 6.2831853; vec4 b = texture(matTex, vec3(an * 4.0, lp.y * 0.16, M_BARK)), b2 = texture(matTex, vec3(an * 9.0, lp.y * 0.05, M_BARK)); t = b.rgb * (0.5 + b2.r * 1.2); hh = b.a; }
        else if (mat == 18) { vec2 g = abs(ln.x) > 0.5 ? q.zy : q.xy; vec2 c2 = vec2(g.x / 2.29, g.y / 3.5), id = floor(c2), fr2 = fract(c2); float win = step(0.16, fr2.x) * step(fr2.x, 0.84) * step(0.26, fr2.y) * step(fr2.y, 0.80) * step(abs(ln.y), 0.5), h1 = fract(sin(dot(id, vec2(12.9898, 78.233))) * 43758.5); vec4 b = texture(matTex, vec3(g * 0.17, M_CONC)); t = b.rgb * mix(0.85, 1.1, step(0.5, fr2.y)); float gone = step(h1, 0.30); vec3 pane = gone > 0.5 ? vec3(0.010) : vec3(0.045, 0.055, 0.065); t = mix(t, pane / max(pc.paint.rgb, vec3(0.05)) * 0.5, win); coat = win * (1.0 - gone); if (u.skyTop.w > 0.3 && h1 > 0.72 && fract(u.cam.w * (1.0 + h1 * 3.0) + h1 * 9.0) > 0.25) emi += win * vec3(1.0, 0.68, 0.34) * 1.1; float ck = texture(noiseTex, g * 0.035).b; t *= 1.0 - 0.75 * smoothstep(0.035, 0.0, abs(ck - 0.5)); }
        else { float lay = mat == 17 ? M_STRATA : mat == 20 ? M_PLANK : M_ROCK, k = mat == 17 ? 0.085 : mat == 20 ? 0.45 : 0.28; vec4 b = texture(matTex, vec3(q.zy * k, lay)) * w.x + texture(matTex, vec3(q.xz * k, mat == 17 ? M_ROCK : lay)) * w.y + texture(matTex, vec3(q.xy * k, lay)) * w.z; t = b.rgb; hh = b.a; if (mat == 17) t *= 0.80 + 0.45 * smoothstep(0.35, 0.65, texture(noiseTex, vec2(lp.y * 0.045, 0.3)).r); if (mat == 20) t *= vec3(0.55, 0.40, 0.26) / max(pc.paint.rgb, vec3(0.05)); }
        a = pc.paint.rgb * t * (mat == 18 ? 1.25 : 2.05); a *= mix(0.72, 1.12, smoothstep(0.25, 0.75, hh));
        if (hot > 0.01) { vec3 z = mat == 16 ? vec3(lp.x, lp.y * 0.35, lp.z) * 0.55 : q * 0.33; float c1 = texture(noiseTex, z.xy + z.z * 0.7).b, c2 = texture(noiseTex, z.zy * 1.7 - z.x).r, vein = smoothstep(mat == 16 ? 0.16 : 0.03 + 0.09 * c2, 0.0, abs(c1 - 0.5)) * (0.4 + c2), fl = 0.75 + 0.25 * sin(u.cam.w * 9.0 + c2 * 30.0); if (mat == 16) { fl *= 0.55 * smoothstep(0.42, 0.62, texture(noiseTex, vec2(lp.y * 0.031, lp.x * 0.05 + 0.4)).r); } a *= 1.0 - 0.65 * min(hot, 1.0); emi += (vec3(1.0, 0.20, 0.025) * vein * 7.0 + vec3(1.0, 0.45, 0.10) * pow(vein, 4.0) * 9.0 + vec3(0.7, 0.10, 0.01) * smoothstep(0.42, 0.75, c2) * 1.6) * min(hot, 1.4) * fl; } }
    vec3 r = reflect(-v, n); float fr = pow(1.0 - nv, 5.0);
    vec3 sp = vec3(0.0); vec3 ll = localLights(rel, n, v, mix(30.0, 220.0, coat), sp);
    vec3 e = env(r, 0.02), e2 = metal > 0.01 ? env(normalize(r + n * 0.9), 0.25) : vec3(0.0);
    vec3 nx = dFdx(n), ny = dFdy(n); float bend = min(dot(nx, nx) + dot(ny, ny), 1.0), tight = 1.0 / (1.0 + bend * 260.0); e = mix(vec3(dot(e, vec3(0.33))) * 0.5 + 0.10 * hemi(n), e, tight);   // a fillet thinner than a pixel must not sparkle
    vec3 c = a * (1.0 - metal * 0.78) * (amb + sunC * nl * sh + ll);
    c += a * metal * (e2 * 0.85 + sunC * sh * pow(nh, 22.0) * 0.55 + sp * 0.5 + amb * 0.25);
    float occ = smoothstep(0.02, 0.45, lp.y);
    c += e * coat * (base0 + 0.70 * fr) * occ + coat * sunC * sh * nl * (pow(nh, 900.0 * tight + 40.0) * 14.0 * tight * tight + pow(nh, 90.0 * tight + 10.0) * 0.16) + sp * (coat * 0.5 + spec * 0.4);
    c += sunC * sh * nl * spec * pow(nh, gloss) * 0.4;
    c = c + emi; if (pc.paint2.w > 0.01) { float f = texture(noiseTex, vec2(lp.z * 0.7 + u.cam.w * 3.1, lp.y * 0.9 - u.cam.w * 2.3)).b; c += vec3(0.25, 0.65, 1.0) * smoothstep(0.06, 0.0, abs(f - 0.45)) * 7.0 * pc.paint2.w; }
    o = vec4(safe(fogged(c, rel), vec3(0.0, 60.0, 0.0)), 1.0);
}

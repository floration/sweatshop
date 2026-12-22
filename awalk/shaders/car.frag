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
    if (u.misc2.x > 0.5) return studio(r);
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
    vec3 amb = u.misc2.x > 0.5 ? mix(vec3(0.10), vec3(0.62, 0.64, 0.70), n.y * 0.5 + 0.5) : hemi(n) * mix(0.25, 1.0, lit) + (1.0 - lit) * vec3(0.28, 0.17, 0.08);
    amb *= mix(0.60, 1.0, smoothstep(0.0, 0.50, lp.y));
    amb += u.sunCol.rgb * vec3(0.95, 0.85, 0.75) * 0.09 * (0.6 - 0.4 * n.y) * lit;   // light bounced up off the road
    float base0 = u.misc2.x > 0.5 ? 0.11 : 0.045;
    vec3 a = vec3(0.02); float metal = 0.0, coat = 0.0, spec = 0.2, gloss = 60.0; vec3 emi = vec3(0.0); vec3 sunC = u.sunCol.rgb;
    float siren = pc.p1.z;
    if (mat == 0) {
        float glass = cov(f0.x), lamp = cov(f0.y), trim = cov(f0.z), liv = cov(f1.x), stripe = pc.p1.w * cov(0.10 - abs(abs(lp.x) - 0.17)) * step(0.3, ln.y + abs(ln.z)), core = cov(f1.z);
        vec3 base = mix(pc.paint.rgb, pc.paint2.rgb, max(liv, stripe));
        float dm = pc.p0.z; if (dm > 0.01) { vec4 s = texture(noiseTex, vec2(lp.z * 0.9, lp.y * 2.3 + lp.x * 0.4)), s2 = texture(noiseTex, vec2(lp.z * 0.23 + lp.x * 0.1, lp.y * 0.5));
            float sc = smoothstep(0.80 - dm * 0.30, 0.86 - dm * 0.30, s.r * 0.55 + s2.a * 0.55); base = mix(base, vec3(0.16, 0.155, 0.15), sc * 0.85); n = normalize(n + (s2.rgb - 0.5) * dm * 0.55); coat -= sc * 0.6; }
        metal = pc.p0.x; coat += 1.0 - pc.p0.y; a = base; spec = 0.0;
        float ln1 = max(gap(f0.w, 0.0045), gap(f1.w, 0.0045)) * (1.0 - glass); a *= 1.0 - 0.88 * ln1; coat *= 1.0 - ln1;
        a = mix(a, vec3(0.032), trim); metal *= 1.0 - trim; coat *= 1.0 - trim * 0.75;
        if (trim > 0.0) { vec2 g = abs(fract(vec2(lp.x + lp.y, lp.x - lp.y) * 22.0) - 0.5); a += trim * 0.035 * smoothstep(0.36, 0.46, max(g.x, g.y)) * step(0.3, abs(ln.z)); }
        a = mix(a, vec3(0.010, 0.012, 0.015), glass); metal *= 1.0 - glass; coat = mix(coat, 1.0, glass);
        a = mix(a, lp.z > 0.0 ? vec3(0.10, 0.11, 0.13) : vec3(0.16, 0.008, 0.008), lamp); metal *= 1.0 - lamp; coat = mix(coat, 1.0, lamp);
        if (lp.z > 0.0) { emi = vec3(1.0, 0.96, 0.88) * (core * (0.5 + 9.0 * pc.p1.x) + lamp * (0.05 + 0.6 * pc.p1.x)) ;
            if (siren >= 0.0) { float w = step(0.5, fract(siren * 2.0 + (lp.x > 0.0 ? 0.5 : 0.0))); emi += lamp * w * vec3(3.0); } }
        else emi = vec3(1.0, 0.035, 0.02) * (core * (0.35 + 1.8 * pc.p1.x + 9.0 * pc.p1.y) + lamp * (0.03 + 0.2 * pc.p1.x + 1.3 * pc.p1.y));
    } else if (mat == 1) { a = vec3(0.045); vec4 t = texture(noiseTex, lp.zy * 3.0); a *= 0.7 + 0.6 * t.r; spec = 0.10; gloss = 14.0; }                       // tyre
    else if (mat == 2) { a = pc.paint2.rgb; metal = 0.85; coat = 0.35; spec = 0.6; }                                                                          // rim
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
    o = vec4(fogged(c, rel), 1.0);
}

#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wpIn;
vec3 wp;   // where the material is sampled: the world, or your own hand's space for what you hold
layout(location = 1) in vec3 nIn;
layout(location = 2) flat in uint type;
layout(location = 3) in float ao;
layout(location = 4) in float light;
layout(location = 5) in float ex;
layout(location = 6) flat in uint exFlat;
layout(location = 7) in float glow;
layout(location = 8) in vec3 lc;
layout(location = 9) flat in uint lf;
layout(location = 10) in float occ;
layout(location = 0) out vec4 o;

// muscle on a body: bundles of fibre running down the limb (its own y), dark where two bundles meet
// x: height of the bundle, y: the fine fibres in it, z: the seam between bundles
vec3 fibres(vec3 p) {
    vec3 w = p + vec3(vnoise(p * vec3(1.0, 0.7, 1.0)), 0.0, vnoise(p * vec3(1.0, 0.7, 1.0) + 9.0)) * 0.30;
    float a = vnoise(w * vec3(3.2, 0.35, 3.2)), b = vnoise(w * vec3(11.0, 0.7, 11.0) + 4.0), c = vnoise(w * vec3(27.0, 1.6, 27.0));
    return vec3(1.0 - smoothstep(0.22, 0.0, abs(a)), b * 0.6 + c * 0.4, smoothstep(0.10, 0.0, abs(a)));
}
// 0 along the wrinkles of loose skin
float crease(vec3 p) { p += 0.45 * vec3(vnoise(p * 0.9 + 3.0), vnoise(p * 0.9 + 8.0), vnoise(p * 0.9 + 15.0)); return abs(vnoise(p.yzx * vec3(2.9, 1.7, 1.9) + p * 0.6) + 0.35 * vnoise(p * 4.7)); }
// surface relief per material, used to bend the normal: pores, lumps, folds, fibres
float bumpH(uint t, vec3 p) {
    if (lf == 1u) {
        if (t == 51u || t == 4u || t == 53u) { vec3 f = fibres(t == 53u ? p * 1.6 : p); return f.x * 0.55 + f.y * 0.30 + vnoise(p * 2.0) * 0.3; }
        if (t == 55u) return -smoothstep(0.12, 0.0, crease(p)) * 0.40 - smoothstep(0.35, 0.8, vnoise(p * 15.0)) * 0.30 + vnoise(p * 4.0) * 0.22;
        if (t == 22u) return -smoothstep(0.16, 0.0, abs(vnoise(p * vec3(1.4, 3.0, 1.4)))) * 0.5 + vnoise(p * 5.0) * 0.15;
    }
    if (t == 1u) return -smoothstep(0.25, 0.36, vnoise(p * 0.31 + 3.0) * 0.75 + vnoise(p * 1.9) * 0.2 + vnoise(p * 6.0) * 0.06) * 1.3 + vnoise(p * 2.5) * 0.35 -smoothstep(0.45, 0.8, vnoise(p * 13.0)) * 0.35 - smoothstep(0.85, 1.0, 1.0 - abs(vnoise(p * vec3(1.3, 3.0, 1.3)))) * 0.5;
    if (t == 2u || t == 9u) return fbm2(p * 1.7) * 0.8;
    if (t == 3u || t == 7u) return 1.0 - abs(vnoise(p * 2.6)) * 1.4;
    if (t == 4u) return sin(dot(p, vec3(1.0, 0.25, 0.6)) * 26.0 + vnoise(p * 1.5) * 6.0) * 0.18;
    if (t == 23u) return vnoise(p * 1.8) * 1.1 + vnoise(p * 5.0) * 0.4;
    if (t == 20u || t == 18u || t == 22u) return sin(p.x * 5.0 + vnoise(p * 1.3) * 4.0) * sin(p.z * 4.0 + p.y * 3.0) * 0.45;
    if (t == 19u) return -smoothstep(0.12, 0.0, abs(vnoise(p * 2.2))) * 0.7;
    if (t == 24u || t == 16u) return vnoise(p * 1.5) * 0.3;
    if (t == 51u) return sin(dot(p, vec3(0.5, 1.0, 0.4)) * 34.0 + fbm2(p * 2.0) * 5.0) * 0.10 + vnoise(p * 4.0) * 0.45;
    if (t == 26u) return vnoise(p * 1.2) * 0.5;
    if (t == 44u || t == 45u) return vnoise(p * 9.0) * 0.3;
    return vnoise(p * 3.0) * 0.25;
}
// torn skin: above 0.3 the skin is gone and the muscle shows
float tearN(vec3 p) { return vnoise(p * 0.31 + 3.0) * 0.75 + vnoise(p * 1.9) * 0.2 + vnoise(p * 6.0) * 0.06; }
// nearest pustule: vector to its middle, and a random number for it
vec4 pustule(vec3 p) {
    vec3 i = floor(p), f = fract(p); vec4 b = vec4(9.0, 9.0, 9.0, 0.0);
    for (int z = -1; z <= 1; z++) for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec3 o = vec3(x, y, z); float id = hash13(i + o); vec3 r = o + 0.2 + 0.6 * vec3(id, hash13(i + o + 17.0), hash13(i + o + 41.0)) - f; if (dot(r, r) < dot(b.xyz, b.xyz)) b = vec4(r, id); }
    return b;
}
// maggots wriggling over a surface. x: how much maggot (0..1), y: along the body (0..1), z: roundness
vec3 maggots(vec2 p, float t, float scale) {
    p *= scale; vec2 i = floor(p), f = fract(p); vec3 best = vec3(0.0);
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) {
        vec2 o = vec2(x, y); float h = hash13(vec3(i + o, 3.0)), h2 = hash13(vec3(i + o, 9.0));
        float a = h * 6.283 + sin(t * (1.5 + h2 * 2.0) + h * 40.0) * 0.7; vec2 dir = vec2(cos(a), sin(a)); float L = 0.30 + 0.08 * sin(t * (4.0 + h2 * 3.0) + h * 20.0);
        vec2 r = f - (o + 0.5 + vec2(sin(t * 0.6 + h * 30.0), cos(t * 0.5 + h2 * 30.0)) * 0.3);
        float u = dot(r, dir), w = dot(r, vec2(-dir.y, dir.x)) + sin(u * 9.0 + t * 5.0 + h * 9.0) * 0.05; float k = clamp(u / L, -1.0, 1.0);
        float d = length(vec2(u - k * L, w)) / (0.135 * (1.0 - 0.35 * k)); if (d < 1.0 && sqrt(1.0 - d * d) > best.z) best = vec3(1.0, k * 0.5 + 0.5, sqrt(1.0 - d * d)); }
    return best;
}
vec3 maggotCol(vec3 m) { vec3 c = vec3(0.93, 0.87, 0.68) * (0.45 + 0.6 * m.z) * (0.86 + 0.14 * sin(m.y * 40.0)); return mix(c, vec3(0.16, 0.06, 0.03), smoothstep(0.90, 0.97, m.y)); }
// purple-blue vessels that swell with each heartbeat
float veins(vec3 p) { float v = abs(vnoise(p * 0.9) + 0.5 * vnoise(p * 2.1 + 7.0)); return smoothstep(0.07, 0.0, v); }

float rn_() { return rain(); }

void main() {
    vec3 n = normalize(nIn);
    float t = pc.cam.w, pu = pulse(), fv = fever();
    vec3 toCam = pc.cam.xyz - wpIn; float d = length(toCam); vec3 v = toCam / max(d, 1e-4); wp = wpIn;
    vec3 sx = dFdx(wpIn), sy = dFdy(wpIn), lx = dFdx(lc), ly = dFdy(lc);
    if (lf == 1u) wp = lc;
    else if (d < 0.95 && type != 33u && type != 52u && (type < 48u || type > 50u) && (type != 14u || exFlat == 200u)) wp = vec3(dot(toCam, pc.right.xyz), dot(toCam, pc.up.xyz), dot(toCam, pc.fwd.xyz)) * (type == 51u ? 7.0 : 4.5) + 5.0;
    vec3 alb = vec3(1.0); float wet = 0.5, emit = 0.0, alpha = 1.0, vein = 0.0, slimeK = 1.0, refl = 0.0, maggotK = 0.0;
    vec3 an = lf == 1u ? abs(normalize(cross(lx, ly) + vec3(1e-9))) : abs(nIn);
    vec2 uv = an.x > 0.5 ? wp.zy : (an.y > 0.5 ? wp.xz : wp.xy);
    vec2 fuv = fract(uv);

    if (type == 40u) { o = vec4(0.05, 0.0, 0.0, 1.0); return; }
    if (type == 41u) { float c = abs(fbm(wp * 2.2 + 7.0)); if (c > ex * 0.2) discard; o = vec4(0.18, 0.0, 0.02, 0.9); return; }
    if (type == 46u) { o = vec4(0.32, 0.0, 0.02, 0.55); return; }
    if (type == 47u) { o = vec4(vec3(0.7, 0.9, 0.3) * (1.2 + 0.4 * sin(t * 6.0 + wp.x * 9.0)), 0.75); return; }

    // relief
    if (d < 40.0 && type != 13u && type != 21u && type != 12u && type != 14u && type != 32u && type != 33u && type != 35u && type != 52u && (type < 48u || type > 50u)) {
        vec3 T = normalize(cross(n, abs(n.y) < 0.9 ? vec3(0, 1, 0) : vec3(1, 0, 0))), B = cross(n, T);
        vec3 mT = T, mB = B; float k = 0.06 * (1.0 - d / 40.0);
        if (lf == 1u) {   // which way T and B run in the material's own space
            vec3 N = cross(sx, sy); float dn = max(dot(N, N), 1e-20);
            mT = lx * (dot(cross(T, sy), N) / dn) + ly * (dot(cross(sx, T), N) / dn); mB = lx * (dot(cross(B, sy), N) / dn) + ly * (dot(cross(sx, B), N) / dn);
            mT /= max(length(mT), 1e-4); mB /= max(length(mB), 1e-4); k *= smoothstep(0.30, 0.04, max(length(lx), length(ly))) * 1.25;
        }
        float e = 0.035, h0 = bumpH(type, wp), hT = bumpH(type, wp + mT * e), hB = bumpH(type, wp + mB * e);
        n = normalize(n - (T * (hT - h0) + B * (hB - h0)) / e * k);
    }

    if (lf == 1u && (type == 51u || type == 4u)) {   // skinned muscle: bundles, fibres, marbled fat, a skin of white fascia over the high parts
        vec3 f = fibres(wp); alb = mix(vec3(0.40, 0.025, 0.045), vec3(0.74, 0.15, 0.14), clamp(0.5 + f.y * 1.1, 0.0, 1.0)); alb = mix(alb, vec3(0.20, 0.0, 0.02), f.z * 0.75);
        float fa = smoothstep(0.18, 0.55, vnoise(wp * vec3(1.5, 0.8, 1.5) + 3.0) + f.y * 0.35); alb = mix(alb, vec3(0.86, 0.66, 0.62), fa * 0.42);
        float mb = smoothstep(0.50, 0.62, vnoise(wp * vec3(5.0, 1.3, 5.0) + 11.0)); alb = mix(alb, vec3(0.94, 0.80, 0.56), mb * 0.75);
        float br = smoothstep(0.35, 0.75, vnoise(wp * 1.3 + 21.0)); alb = mix(alb, alb * vec3(0.45, 0.25, 0.40), br * 0.7);
        vein = smoothstep(0.045, 0.0, abs(vnoise(wp * vec3(2.4, 1.2, 2.4) + 7.0) + 0.3 * vnoise(wp * 6.0))) * 0.55; wet = 1.5 - mb * 0.5; slimeK = 0.5;
    } else if (type == 55u) {   // dead skin that hasn't been told
        alb = mix(vec3(0.80, 0.64, 0.54), vec3(0.62, 0.50, 0.46), smoothstep(-0.3, 0.5, fbm2(wp * 0.9)));
        float liv = smoothstep(0.02, 0.55, fbm2(wp * 0.7 + 13.0) + 0.2 * vnoise(wp * 5.0)); alb = mix(alb, vec3(0.42, 0.20, 0.31), liv * 0.62);
        alb = mix(alb, vec3(0.64, 0.60, 0.36), smoothstep(0.25, 0.6, vnoise(wp * 1.1 + 31.0)) * 0.35);
        float rash = smoothstep(0.1, 0.6, vnoise(wp * 1.4 + 9.0)) * smoothstep(0.35, 0.65, vnoise(wp * 9.0)); alb = mix(alb, vec3(0.70, 0.13, 0.13), rash * 0.65);
        alb *= 1.0 - smoothstep(0.35, 0.8, vnoise(wp * 15.0)) * 0.28; alb *= 1.0 - smoothstep(0.07, 0.0, crease(wp)) * 0.28;
        float vv = abs(vnoise(wp * 1.6 + 2.0) + 0.4 * vnoise(wp * 4.0)); alb = mix(alb, vec3(0.28, 0.20, 0.36), smoothstep(0.07, 0.0, vv) * 0.50);
        float tn = vnoise(wp * 0.9 + 40.0) + 0.25 * vnoise(wp * 4.0); if (tn > 0.50) { vec3 f = fibres(wp); alb = mix(alb, vec3(0.30, 0.02, 0.04), smoothstep(0.50, 0.56, tn)); alb = mix(alb, vec3(0.58, 0.08, 0.09) * (0.9 + 0.5 * f.y), smoothstep(0.58, 0.63, tn)); wet = 1.6; }   // worn through
        else wet = 0.55;
        alb = mix(alb, alb * vec3(0.85, 0.35, 0.35), occ * 0.7); slimeK = 0.35;
    } else if ((type == 8u || type == 5u) && exFlat == 77u && lf == 1u) {   // a tooth or a claw: brown and bloody at the root, clean at the point
        float s = clamp(lc.y, 0.0, 1.0), k = vnoise(vec3(lc.xz * 7.0, lc.y * 3.0) + 3.0); alb = mix(vec3(0.86, 0.76, 0.52), vec3(0.95, 0.91, 0.78), s); if (type == 5u) alb *= vec3(0.80, 0.72, 0.60);
        alb = mix(alb, vec3(0.38, 0.22, 0.09), smoothstep(0.50, 0.05, s + k * 0.20) * 0.85); alb = mix(alb, vec3(0.42, 0.02, 0.04), smoothstep(0.20, 0.0, s + k * 0.10)); alb *= 1.0 - 0.35 * smoothstep(0.06, 0.0, abs(vnoise(vec3(lc.xz * 9.0, lc.y * 1.2)))); wet = 1.4; slimeK = 0.0;
    } else if (type == 1u) {           // skin: pores, moles, creases, blotches, stubble
        alb = vec3(0.80, 0.52, 0.48);
        alb = mix(alb, vec3(0.64, 0.28, 0.32), smoothstep(0.0, 0.6, fbm(wp * 0.35)) * 0.7);
        alb *= 1.0 - smoothstep(0.45, 0.8, vnoise(wp * 13.0)) * 0.35;
        float mole = smoothstep(0.86, 0.9, vnoise(wp * 1.7 + 3.0)); alb = mix(alb, vec3(0.25, 0.12, 0.09), mole);
        float rash = smoothstep(0.3, 0.8, vnoise(wp * 0.8 + 9.0)) * smoothstep(0.55, 0.75, vnoise(wp * 7.0)); alb = mix(alb, vec3(0.85, 0.2, 0.2), rash * 0.6);
        alb *= 1.0 - smoothstep(0.9, 0.98, 1.0 - abs(vnoise(wp * vec3(1.3, 3.0, 1.3)))) * 0.35;
        vein = veins(wp) * 0.6; wet = 0.45;
        if (d < 45.0) {   // boils that swell with the heartbeat, some with a ripe white head
            vec4 pz = pustule(wp * 0.85); float on = step(0.55, pz.w), R = (0.20 + 0.22 * fract(pz.w * 7.0)) * (1.0 + pu * 0.12), q = length(pz.xyz) / R;
            if (on > 0.5 && q < 1.8) { alb = mix(alb, vec3(0.78, 0.16, 0.18), smoothstep(1.8, 0.8, q) * 0.75);
                if (q < 1.0) { n = normalize(n - normalize(pz.xyz + 1e-4) * q * 0.9); alb = mix(alb, vec3(0.95, 0.90, 0.55), smoothstep(0.55, 0.40, q)); wet = 1.6; emit += smoothstep(0.5, 0.2, q) * 0.12; } }
        }
        float tn = tearN(wp);   // torn open: skin edge, a rim of fat, raw muscle underneath
        if (tn > 0.2) {
            alb = mix(alb, vec3(0.45, 0.04, 0.06), smoothstep(0.20, 0.27, tn) * 0.8);
            alb = mix(alb, vec3(0.96, 0.80, 0.42) * (0.8 + 0.3 * vnoise(wp * 9.0)), smoothstep(0.255, 0.27, tn));
            float fib = sin(dot(wp, vec3(1.0, 0.25, 0.6)) * 30.0 + fbm2(wp * 1.5) * 6.0);
            vec3 raw = mix(vec3(0.46, 0.02, 0.05), vec3(0.78, 0.18, 0.18), 0.5 + 0.5 * fib); raw = mix(raw, vec3(0.9, 0.8, 0.75), smoothstep(0.75, 0.95, fib) * smoothstep(0.1, 0.5, vnoise(wp * 1.1)) * 0.7);
            float in_ = smoothstep(0.305, 0.335, tn); alb = mix(alb, raw, in_); wet = mix(wet, 2.2, smoothstep(0.22, 0.32, tn)); maggotK = in_ * smoothstep(0.42, 0.5, tn);
        }
    } else if (type == 2u) {    // flesh: raw, marbled, oozing
        float m = fbm(wp * 0.9 + fbm(wp * 2.1) * 1.5);
        alb = mix(vec3(0.55, 0.06, 0.10), vec3(0.92, 0.42, 0.44), smoothstep(-0.1, 0.4, m));
        alb = mix(alb, vec3(0.95, 0.88, 0.72), smoothstep(0.42, 0.5, m) * 0.5);
        alb = mix(alb, vec3(0.3, 0.0, 0.02), smoothstep(0.55, 0.8, vnoise(wp * 3.0 + 5.0)) * 0.6);
        vein = veins(wp * 1.3); wet = 1.9; maggotK = smoothstep(0.55, 0.65, vnoise(wp * 0.4 + 20.0));
    } else if (type == 3u) {    // fat: greasy globules
        float c = cells(wp * 2.6);
        alb = mix(vec3(0.98, 0.88, 0.52), vec3(0.80, 0.50, 0.18), smoothstep(0.35, 0.75, c));
        alb = mix(alb, vec3(0.9, 0.35, 0.25), smoothstep(0.6, 0.9, vnoise(wp * 2.0)) * 0.4);
        wet = 1.2;
    } else if (type == 4u) {    // muscle: striated fibre and tendon
        float s = sin(dot(wp, vec3(1.0, 0.25, 0.6)) * 26.0 + fbm(wp * 1.5) * 6.0);
        alb = vec3(0.50, 0.05, 0.07) * (0.7 + 0.3 * s);
        alb = mix(alb, vec3(0.92, 0.85, 0.80), smoothstep(0.55, 0.7, fbm(wp * vec3(0.4, 2.0, 0.4))) * 0.7);
        wet = 1.0;
    } else if (type == 5u || type == 6u) {   // bone: pits, cracks, stains
        alb = vec3(0.90, 0.85, 0.72) * (0.9 + 0.1 * vnoise(wp * 3.0));
        alb *= 1.0 - smoothstep(0.1, 0.03, cells(wp * 4.5)) * 0.45;
        alb *= 1.0 - smoothstep(0.03, 0.0, abs(fbm(wp * 0.8))) * (lf == 1u ? 0.16 : 0.6);
        alb = mix(alb, vec3(0.55, 0.38, 0.2), smoothstep(0.4, 0.8, vnoise(wp * 0.7 + 2.0)) * 0.35);
        alb = mix(alb, vec3(0.5, 0.05, 0.05), smoothstep(0.75, 0.85, vnoise(wp * 2.5 + 8.0)) * 0.6);
        if (type == 6u) alb *= vec3(0.45, 0.40, 0.34);
        wet = 0.2; slimeK = 0.4;
    } else if (type == 7u) {    // marrow: spongy, bloody
        float c = cells(wp * 4.0);
        alb = mix(vec3(0.28, 0.02, 0.03), vec3(0.85, 0.32, 0.12), smoothstep(0.2, 0.5, c)); wet = 1.3;
    } else if (type == 8u) {    // teeth: enamel, plaque, rotten bits, gums
        alb = vec3(0.97, 0.95, 0.86) - vec3(0.0, 0.05, 0.22) * smoothstep(0.0, 0.8, fbm(wp * 1.2));
        alb = mix(alb, vec3(0.25, 0.18, 0.08), smoothstep(0.75, 0.85, vnoise(wp * 2.2 + 4.0)));
        float g = 1.0 - fract(wp.y); if (an.y < 0.5 && lf == 0u) alb = mix(alb, vec3(0.8, 0.3, 0.38), smoothstep(0.82, 0.95, g) * 0.8);
        wet = 1.3;
    } else if (type == 9u) {    // vein: flesh threaded with fat blue vessels that pump
        float m = fbm(wp * 0.9);
        alb = mix(vec3(0.6, 0.12, 0.16), vec3(0.88, 0.45, 0.45), smoothstep(-0.1, 0.4, m));
        float v1 = abs(fbm(wp * 1.6)), v2 = abs(vnoise(wp * 4.0));
        alb = mix(alb, vec3(0.22, 0.10, 0.45) * (1.0 + pu * 0.6), smoothstep(0.08, 0.02, v1)); alb = mix(alb, vec3(0.35, 0.14, 0.5), smoothstep(0.06, 0.0, v2) * 0.8);
        wet = 1.2;
    } else if (type == 10u) {   // gristle
        alb = vec3(0.72, 0.80, 0.84) * (0.85 + 0.15 * sin(dot(wp, vec3(3.0, 9.0, 4.0)) + fbm(wp * 2.0) * 4.0));
        alb = mix(alb, vec3(0.85, 0.55, 0.6), smoothstep(0.2, 0.6, fbm(wp * 0.5)) * 0.45); wet = 1.2;
    } else if (type == 11u) {   // pus: a taut sac of it, clotted inside, capillaries over the top
        vec3 nn = normalize(nIn), q = wp * 2.2 - nn * 0.35 + vec3(0.0, t * 0.06, 0.0); float c = cells(q * 1.3), face = max(dot(nn, v), 0.0);
        alb = mix(vec3(0.97, 0.92, 0.62), vec3(0.72, 0.66, 0.22), smoothstep(0.15, 0.7, c)); alb = mix(alb, vec3(0.50, 0.42, 0.12), smoothstep(0.35, 0.7, vnoise(q * 1.7 + 4.0)) * 0.6);
        alb = mix(vec3(0.80, 0.22, 0.18), alb, smoothstep(0.15, 0.65, face)); alb = mix(alb, vec3(0.62, 0.05, 0.08), smoothstep(0.07, 0.0, abs(fbm(wp * 1.7))) * 0.75);
        alb = mix(alb, vec3(0.55, 0.16, 0.10), smoothstep(0.1, 0.6, vnoise(wp * 1.1 + 9.0)) * 0.45); alb *= vec3(0.70, 0.62, 0.55);
        emit = (0.16 + 0.05 * sin(t * 2.0 + wp.x)) * smoothstep(0.1, 0.8, face); wet = 2.2; slimeK = 0.9;
    } else if (type == 36u) {   // boil: stretched skin over a ripe head
        vec3 nn = normalize(nIn), pole = exFlat == 200u ? normalize(v + vec3(0.0, 0.35, 0.0)) : vec3(0.0, 1.0, 0.0); float a = acos(clamp(dot(nn, pole), -1.0, 1.0)) + vnoise(nn * 2.3 + float(exFlat)) * 0.16, th = 0.62 + pu * 0.08;
        alb = mix(vec3(0.72, 0.10, 0.14), vec3(0.80, 0.42, 0.40), smoothstep(1.0, 1.7, a)); alb = mix(alb, vec3(0.42, 0.05, 0.16), smoothstep(0.09, 0.0, abs(vnoise(nn * 4.0) + 0.4 * vnoise(nn * 9.0))) * 0.8);
        float mot = vnoise(nn * 5.0 + 2.0) * 0.6 + vnoise(nn * 13.0) * 0.4; alb = mix(alb, vec3(0.34, 0.05, 0.10), smoothstep(0.0, 0.6, mot) * 0.65); alb = mix(alb, vec3(0.86, 0.58, 0.50), smoothstep(0.15, 0.6, -mot) * 0.55); alb *= 1.0 - 0.45 * smoothstep(0.35, 0.6, vnoise(nn * 26.0));
        vec3 head = mix(vec3(0.90, 0.86, 0.62), vec3(0.80, 0.74, 0.28), smoothstep(0.1, 0.6, cells(nn * 3.0 + 7.0 + vec3(0.0, t * 0.05, 0.0)))); float hk = smoothstep(th + 0.06, th - 0.22, a + mot * 0.12); alb = mix(alb, head, hk); alb = mix(alb, vec3(0.20, 0.10, 0.04), smoothstep(0.13, 0.08, a));
        emit = hk * 0.10 + pu * 0.05; wet = 1.7; slimeK = 0.8;
    } else if (type == 35u) {   // egg: lit from inside, with the grub turning over in it
        vec3 nn = normalize(nIn), sd = normalize(cross(vec3(0.02, 1.0, 0.01), v)), up = cross(v, sd); float id = float(exFlat) * 0.37, face = max(dot(nn, v), 0.0); vec2 q = vec2(dot(nn, sd), dot(nn, up)) * 1.25;
        float an2 = id + sin(t * 0.7 + id * 5.0) * 0.5 + smoothstep(0.7, 1.0, sin(t * 2.3 + id * 9.0)) * 0.5; q = mat2(cos(an2), -sin(an2), sin(an2), cos(an2)) * q; float ba = atan(q.y, q.x), br = length(q), along = clamp((ba + 2.6) / 4.6, 0.0, 1.0);
        float body = abs(br - 0.42) - (0.20 - 0.11 * along) * (0.92 + 0.08 * sin(ba * 13.0)); if (ba < -2.6 || ba > 2.0) body = 0.4; body = min(body, length(q - vec2(-0.40, -0.26)) - 0.26);
        float eyeS = length(q - vec2(-0.47, -0.19)) - 0.055; alb = mix(vec3(0.95, 0.42, 0.16), vec3(0.62, 0.10, 0.06), smoothstep(0.9, 0.2, face)); alb *= vec3(0.80, 0.66, 0.60); emit = 0.40 * smoothstep(0.1, 0.8, face) + pu * 0.15;
        float bk = smoothstep(0.05, -0.05, body); alb = mix(alb, vec3(0.40, 0.09, 0.07) * (0.8 + 0.35 * sin(ba * 13.0)), bk * 0.9); emit *= 1.0 - bk * 0.6; alb = mix(alb, vec3(0.02, 0.0, 0.0), smoothstep(0.02, -0.02, eyeS));
        alb = mix(alb, vec3(0.45, 0.02, 0.05), smoothstep(0.07, 0.0, abs(vnoise(nn * 2.6 + id) + 0.5 * vnoise(nn * 6.0 + id))) * 0.85); wet = 3.2; slimeK = 0.3; refl = 0.12;
    } else if (type == 37u) {   // a face, pushing out of the meat
        float id = float(exFlat), op = faceOpen(d, id), near = exFlat >= 200u ? 1.0 : smoothstep(13.0, 5.0, d), R = exFlat >= 200u ? float(exFlat - 200u) * 0.01 : 0.88;
        vec3 nn = normalize(nIn), sd, up; vec3 fp = facePose(nn, wpIn - nn * R, id, sd, up); vec2 p = fp.xy; float front = smoothstep(0.05, 0.4, fp.z), e = 0.012, hh = faceH(p, op);
        vec2 gr = vec2(faceH(p + vec2(e, 0.0), op) - faceH(p - vec2(e, 0.0), op), faceH(p + vec2(0.0, e), op) - faceH(p - vec2(0.0, e), op)) / (2.0 * e);
        n = normalize(nn - (sd * gr.x + up * gr.y) * front * 0.85 + sd * vnoise(nn * 17.0 + id) * 0.08);
        alb = mix(vec3(1.0, 0.80, 0.68), vec3(0.78, 0.44, 0.44), smoothstep(-0.2, 0.5, fbm(nn * 2.2 + id))); alb = mix(alb, vec3(0.42, 0.34, 0.40), smoothstep(0.2, 0.6, vnoise(nn * 3.0 + id * 1.7)) * 0.6); alb *= 1.0 - 0.25 * smoothstep(0.4, 0.8, vnoise(nn * 40.0));
        alb = mix(alb, vec3(0.34, 0.12, 0.20), smoothstep(0.05, 0.0, abs(vnoise(nn * 3.4 + id) + 0.4 * vnoise(nn * 9.0))) * 0.6); alb *= 1.0 - 0.75 * smoothstep(0.02, -0.18, hh); wet = 1.3;
        vec2 q = vec2(abs(p.x) - 0.27, p.y - 0.14); float lid = 0.012 + 0.070 * near * (1.0 - smoothstep(0.96, 1.0, sin(t * 0.9 + id * 3.0))), e2 = length(q / vec2(0.115, lid)); alb = mix(alb, vec3(0.40, 0.03, 0.06), smoothstep(1.9, 1.0, e2) * 0.8);
        float tear = smoothstep(0.022, 0.008, abs(q.x + vnoise(vec3(p.y * 6.0, id, p.x > 0.0 ? 1.0 : 5.0)) * 0.04)) * step(p.y, 0.12) * smoothstep(-0.75, -0.3, p.y) * step(0.35, fract(id * 0.61)); alb = mix(alb, vec3(0.28, 0.0, 0.02), tear * 0.9); wet += tear * 1.5;
        if (e2 < 1.0) { alb = mix(vec3(0.90, 0.85, 0.72), vec3(0.75, 0.10, 0.10), smoothstep(0.55, 1.0, e2) * 0.7 + smoothstep(0.08, 0.0, abs(vnoise(nn * 30.0))) * 0.4); alb = mix(alb, vec3(0.01), smoothstep(0.030, 0.024, length(q + vec2(vnoise(vec3(floor(t * 2.0), id, 1.0)) * 0.02, 0.0)))); wet = 3.0; n = nn; }
        float m = faceMouth(p, op); alb = mix(alb, vec3(0.50, 0.08, 0.10), smoothstep(1.55, 1.05, m) * 0.7);
        if (m < 1.0) { float my = (p.y + 0.40 + op * 0.07) / (0.035 + 0.21 * op); alb = mix(vec3(0.015, 0.0, 0.0), vec3(0.30, 0.01, 0.03), smoothstep(0.5, 1.0, m)); float jw = fract(p.x * 17.0 + (my > 0.0 ? 0.0 : 0.4)), ln = 0.42 + 0.22 * hash13(vec3(floor(p.x * 17.0 + (my > 0.0 ? 0.0 : 0.4)), id, step(0.0, my)));
            if (abs(my) > ln && jw > 0.10 && jw < 0.92 && op > 0.12) { alb = mix(vec3(0.86, 0.78, 0.52), vec3(0.40, 0.22, 0.10), smoothstep(0.75, 0.98, abs(my))); wet = 2.4; } }
        vec3 raw = mix(vec3(0.42, 0.03, 0.06), vec3(0.74, 0.24, 0.22), 0.5 + 0.5 * sin(fp.z * 34.0 + vnoise(nn * 4.0) * 5.0)); float edge = smoothstep(0.42, 0.18, fp.z + vnoise(nn * 5.0 + id) * 0.12); alb = mix(alb, raw, edge); wet += edge; slimeK = 0.4;
    } else if (type == 54u) {   // the sac you are born from, seen from inside. ex: how far you have torn it
        vec3 r = normalize(wpIn - pc.cam.xyz); float a = acos(clamp(dot(r, normalize(pc.fwd.xyz)), -1.0, 1.0)) + vnoise(r * 5.0) * 0.28 + vnoise(r * 17.0) * 0.08, edge = ex * ex * 1.5 - 0.12; if (a < edge) discard;
        float k = fbm(r * 3.0 + vec3(0.0, t * 0.05, 0.0)), vv = abs(fbm(r * 2.3 + 5.0)), v2 = abs(vnoise(r * 9.0)); alb = mix(vec3(0.62, 0.12, 0.10), vec3(0.95, 0.42, 0.26), smoothstep(-0.3, 0.4, k)); alb = mix(alb, vec3(0.28, 0.0, 0.04), smoothstep(0.06, 0.0, vv)); alb = mix(alb, vec3(0.45, 0.02, 0.06), smoothstep(0.05, 0.0, v2) * 0.6);
        alb = mix(alb, vec3(0.80, 0.45, 0.36), smoothstep(0.10, 0.0, a - edge)); alb *= 0.45; emit = 0.35 + pu * 0.30 + 0.3 * max(r.y, 0.0); wet = 0.5;
    } else if (type == 53u) {   // the hide of something enormous: skin grown over meat, rotting off it
        vec3 q = wp * (lf == 1u ? 1.5 : 0.55); float k = fbm(q * 0.5 + 3.0), s = lf == 1u ? fibres(q).y * 1.6 - fibres(q).z : sin(dot(q, vec3(0.3, 1.0, 0.25)) * 9.0 + fbm2(q) * 6.0);
        alb = mix(vec3(0.40, 0.03, 0.05), vec3(0.72, 0.18, 0.17), 0.5 + 0.5 * s); alb = mix(alb, vec3(0.90, 0.80, 0.62), smoothstep(0.62, 0.8, vnoise(q * 1.7 + 9.0)) * 0.7); vec3 sk = mix(vec3(0.68, 0.42, 0.38), vec3(0.42, 0.22, 0.30), smoothstep(-0.2, 0.4, fbm(q * 1.3))); alb = mix(alb, sk, smoothstep(0.02, 0.08, k)); alb = mix(alb, vec3(0.25, 0.0, 0.03), smoothstep(0.05, 0.0, abs(k - 0.03)) * 0.8);
        vein = veins(q * 1.4); wet = 1.8; maggotK = smoothstep(-0.12, -0.2, k);
    } else if (type == 52u) {   // Great Eye. exFlat: how badly it is hurt
        vec3 nn = normalize(nIn), c = wpIn - nn * 5.6; float hu = float(exFlat) / 255.0;
        vec3 dart = vec3(vnoise(vec3(floor(t * 1.3), 4.0, 1.0)), 0.0, vnoise(vec3(floor(t * 1.3), 2.0, 9.0))) * 0.05, g = normalize(normalize(pc.cam.xyz - c) + dart), up = normalize(vec3(0.02, 1.0, 0.01) - g * g.y), sd = cross(up, g);
        float r = acos(clamp(dot(nn, g), -1.0, 1.0)); vec2 q = vec2(dot(nn, sd), dot(nn, up)); float az = atan(q.y, q.x);
        alb = mix(vec3(0.94, 0.88, 0.76), vec3(0.88, 0.46, 0.38), clamp(smoothstep(0.7, 1.6, r) + hu * 0.6, 0.0, 1.0)); alb = mix(alb, vec3(0.80, 0.72, 0.36), smoothstep(0.1, 0.5, fbm(nn * 2.0 + 4.0)) * 0.6);
        float v1 = abs(fbm(nn * 3.2)), v2 = abs(vnoise(nn * 14.0) + 0.4 * vnoise(nn * 33.0)), v3 = abs(vnoise(nn * 6.0 + 3.0)); float vk = smoothstep(0.035, 0.0, v1) + smoothstep(0.10, 0.0, v2) * (0.35 + hu * 0.6) + smoothstep(0.05, 0.0, v3) * 0.6; alb = mix(alb, mix(vec3(0.70, 0.02, 0.05), vec3(0.95, 0.05, 0.08), pu), clamp(vk, 0.0, 1.0) * smoothstep(0.42, 0.75, r));
        float dil = 0.15 + pu * 0.03 + smoothstep(22.0, 7.0, d) * 0.09, fib = sin(az * 90.0 + vnoise(nn * 30.0) * 4.0) * 0.5 + sin(az * 37.0 + r * 30.0) * 0.5; vec3 ir = mix(vec3(0.75, 0.48, 0.10), vec3(0.24, 0.34, 0.16), smoothstep(0.2, 0.40, r)) * (0.75 + 0.35 * fib); ir = mix(ir, vec3(0.45, 0.02, 0.02), hu * 0.6); ir = mix(ir, vec3(0.03, 0.02, 0.02), smoothstep(0.36, 0.44, r));
        alb = mix(alb, ir, smoothstep(0.46, 0.43, r)); alb = mix(alb, vec3(0.004), smoothstep(dil + 0.012, dil, r + 0.012 * vnoise(vec3(az * 3.0, 1.0, 2.0)))); wet = 3.2; slimeK = 0.25; refl = 0.22;
        float ph = fract(t * 0.11), bl = max(1.0 - smoothstep(0.006, 0.035, abs(ph - 0.5)), hu > 0.55 ? 0.35 : 0.0), top = mix(0.62 + 0.03 * sin(t * 0.7), -0.15, bl), bot = mix(-0.60, -0.17, bl), cv = q.x * q.x * 0.35, lid = max(q.y - (top - cv), (bot + cv) - q.y); if (r > 1.6) lid = max(lid, 0.2);
        if (lid > 0.0) { alb = mix(vec3(0.80, 0.10, 0.14), mix(vec3(0.72, 0.42, 0.38), vec3(0.45, 0.16, 0.20), smoothstep(-0.2, 0.5, fbm(wp * 0.8))), smoothstep(0.01, 0.06, lid)); alb *= 1.0 - 0.45 * smoothstep(0.6, 1.0, sin(lid * 60.0 + vnoise(nn * 8.0) * 2.0)); n = normalize(n - up * cos(lid * 60.0 + vnoise(nn * 8.0) * 2.0) * 0.25); wet = 1.6; refl = 0.0; vein = veins(wp) * 0.8; }
        else alb *= 0.45 + 0.55 * smoothstep(0.0, -0.10, lid);
    } else if (type == 12u) {   // hair strands, greasy
        float s = fract((wp.x * 13.0 + wp.z * 7.0) * 0.55 + vnoise(wp * 3.0) * 0.4);
        if (s > 0.42 - ex * 0.22) discard;
        alb = mix(vec3(0.08, 0.05, 0.03), vec3(0.26, 0.15, 0.09), ex); wet = 0.8;
    } else if (type >= 48u && type <= 50u) {   // splats: ex is 1 in the middle, 0 at the rim
        float sh = ex + vnoise(wp * 3.1) * 0.30 + vnoise(wp * 9.0) * 0.14; if (sh < 0.30) discard;
        float rim = smoothstep(0.52, 0.30, sh); vec3 T = normalize(cross(n, vec3(0.3, 0.2, 0.9))); n = normalize(n + T * vnoise(wp * 7.0) * 0.25 + (rim * 0.4) * cross(n, T) * vnoise(wp * 5.0));
        if (type == 48u) alb = mix(vec3(0.36, 0.0, 0.02), vec3(0.14, 0.0, 0.01), rim);
        else if (type == 49u) { alb = mix(vec3(0.88, 0.86, 0.36), vec3(0.62, 0.55, 0.12), rim); alb = mix(alb, vec3(0.7, 0.1, 0.1), smoothstep(0.5, 0.7, vnoise(wp * 5.0)) * 0.6); emit = 0.12; }
        else { alb = mix(vec3(0.62, 0.50, 0.20), vec3(0.42, 0.30, 0.10), rim); float ck = vnoise(wp * 13.0); alb = mix(alb, vec3(0.75, 0.22, 0.18), smoothstep(0.35, 0.5, ck)); alb = mix(alb, vec3(0.92, 0.85, 0.6), smoothstep(0.35, 0.5, vnoise(wp * 11.0 + 5.0))); }
        wet = 2.6; alpha = smoothstep(0.30, 0.38, sh) * 0.95; slimeK = 0.0; refl = 0.35;
    } else if (type == 13u) {   // blood: thick, with skins of clot drifting on it
        float r = vnoise(vec3(wp.xz * 0.6, t * 0.4)) + vnoise(vec3(wp.xz * 1.7, t * 0.9)) * 0.5;
        alb = vec3(0.34, 0.0, 0.02) * (0.8 + 0.3 * r);
        n = normalize(n + vec3(r * 0.08, 0.0, vnoise(vec3(wp.zx * 0.8, t * 0.5)) * 0.08));
        wet = 2.4; alpha = 0.93; slimeK = 0.0; refl = 0.8;
        vec2 dr = wp.xz + vec2(t * 0.12, t * 0.07); float clot = fbm(vec3(dr * 0.45, t * 0.03)) + vnoise(vec3(dr * 3.0, 2.0)) * 0.1; float ck = smoothstep(0.12, 0.2, clot);
        alb = mix(alb, mix(vec3(0.55, 0.07, 0.08), vec3(0.10, 0.0, 0.01), smoothstep(0.2, 0.4, clot)), ck); refl *= 1.0 - ck * 0.8; n = normalize(n + vec3(vnoise(vec3(dr * 5.0, 1.0)), 0.0, vnoise(vec3(dr * 5.0, 7.0))) * 0.35 * ck);
        float fo = smoothstep(0.09, 0.12, clot) * smoothstep(0.17, 0.13, clot); alb = mix(alb, vec3(0.85, 0.45, 0.42), fo * step(0.0, vnoise(vec3(dr * 9.0, 3.0))));
    } else if (type == 14u && lf == 2u) {   // an eyeball in a head: the iris is painted round its own forward axis
        vec3 e = normalize(lc); float r = acos(clamp(e.z, -1.0, 1.0)), az = atan(e.y, e.x), dil = 0.17 + pu * 0.04;
        alb = mix(vec3(0.93, 0.88, 0.76), vec3(0.84, 0.40, 0.34), smoothstep(0.75, 1.7, r)); alb = mix(alb, vec3(0.80, 0.70, 0.38), smoothstep(0.1, 0.6, vnoise(e * 2.3 + 5.0)) * 0.5);
        float v1 = abs(vnoise(e * 4.0) + 0.4 * vnoise(e * 9.0)), v2 = abs(vnoise(e * 13.0 + 3.0)); alb = mix(alb, vec3(0.68, 0.03, 0.05), (smoothstep(0.08, 0.0, v1) + smoothstep(0.09, 0.0, v2) * 0.5) * smoothstep(0.50, 1.0, r));
        vec3 ir = mix(vec3(0.72, 0.62, 0.36), vec3(0.24, 0.33, 0.30), smoothstep(0.18, 0.44, r)) * (0.75 + 0.45 * vnoise(vec3(cos(az) * 11.0, sin(az) * 11.0, r * 4.0))); ir = mix(ir, vec3(0.03, 0.02, 0.02), smoothstep(0.42, 0.52, r));
        alb = mix(alb, ir, smoothstep(0.55, 0.51, r)); alb = mix(alb, vec3(0.004), smoothstep(dil + 0.03, dil, r)); wet = 3.2; slimeK = 0.0; refl = 0.18;
    } else if (type == 14u && exFlat == 200u) {   // a creature's (or a dropped) eye
        alb = vec3(0.95, 0.93, 0.88); float vv = abs(fbm(wp * 6.0)); alb = mix(alb, vec3(0.8, 0.1, 0.1), smoothstep(0.05, 0.0, vv)); wet = 2.0;
    } else if (type == 14u) {   // eye: the pupil follows you
        // a real ball: the centre is one radius back along the normal
        vec3 nn = normalize(nIn), c = wp - nn * 0.68; float id = float(exFlat) / 190.0;
        vec3 dart = vec3(vnoise(vec3(floor(t * 1.7 + id * 9.0), id * 50.0, 1.0)), 0.0, vnoise(vec3(floor(t * 1.7 + id * 9.0), id * 50.0, 9.0))) * 0.12;   // twitchy
        vec3 g = normalize(normalize(pc.cam.xyz - c) + dart), up = normalize(vec3(0.02, 1.0, 0.01) - g * g.y), sd = cross(up, g);
        float r = acos(clamp(dot(nn, g), -1.0, 1.0)); vec2 q = vec2(dot(nn, sd), dot(nn, up));
        float vv = abs(fbm(nn * 2.6 + id * 30.0)), v2 = abs(vnoise(nn * 9.0 + id * 11.0));
        alb = mix(vec3(0.95, 0.90, 0.78), vec3(0.92, 0.55, 0.45), smoothstep(0.7, 1.4, r));
        alb = mix(alb, vec3(0.75, 0.03, 0.06), (smoothstep(0.075, 0.0, vv) + smoothstep(0.10, 0.0, v2) * 0.5) * smoothstep(0.45, 1.0, r));
        vec3 ir = id < 0.33 ? vec3(0.30, 0.55, 0.30) : (id < 0.66 ? vec3(0.65, 0.42, 0.08) : vec3(0.35, 0.50, 0.70)); float dil = 0.20 + pu * 0.06 + smoothstep(9.0, 2.0, d) * 0.10;
        ir *= 0.65 + 0.35 * sin(atan(q.y, q.x) * 34.0 + vnoise(nn * 20.0) * 3.0); ir = mix(ir, vec3(0.05), smoothstep(0.46, 0.52, r));
        alb = mix(alb, ir, smoothstep(0.54, 0.51, r)); alb = mix(alb, vec3(0.005), smoothstep(dil + 0.03, dil, r));
        wet = 3.0; slimeK = 0.3; refl = 0.25;
        float ph = fract(t * (0.10 + 0.10 * id) + id * 7.0), bl = 1.0 - smoothstep(0.004, 0.022, abs(ph - 0.5));   // blink
        float top = mix(0.60 - 0.2 * fv * 0.0 + 0.05 * sin(t * 0.7 + id * 20.0), -0.12, bl), bot = mix(-0.58, -0.14, bl); float cv = q.x * q.x * 0.35;
        float lid = max(q.y - (top - cv), (bot + cv) - q.y); if (r > 1.5) lid = max(lid, 0.2);
        if (lid > 0.0) { alb = mix(vec3(0.80, 0.10, 0.14), mix(vec3(0.74, 0.42, 0.38), vec3(0.5, 0.18, 0.22), smoothstep(-0.2, 0.5, vnoise(wp * 5.0))), smoothstep(0.02, 0.09, lid)); alb *= 1.0 - 0.4 * smoothstep(0.75, 1.0, sin(lid * 45.0)); wet = 1.4; refl = 0.0; vein = veins(wp * 2.0) * 0.6; }
        else alb *= 0.55 + 0.45 * smoothstep(0.0, -0.12, lid);
    } else if (type == 33u) {   // gob: a round mouth in the ground, rings of teeth, opens as you come near
        vec3 nn = normalize(nIn); float a = acos(clamp(nn.y, -1.0, 1.0)), az = atan(nn.z, nn.x), id = float(exFlat) * 0.7, near = smoothstep(9.0, 2.5, d);
        float op = mix(0.30, 0.78, near) + (0.05 + 0.10 * near) * sin(t * (1.6 + 5.0 * near) + id) + pu * 0.05;
        if (a > op) { float w2 = sin(az * 26.0 + vnoise(nn * 4.0 + id) * 3.0), lp = smoothstep(op + 0.42, op, a);
            alb = mix(vec3(0.70, 0.36, 0.34), vec3(0.72, 0.06, 0.10), smoothstep(op + 0.5, op + 0.25, a)) * (0.78 + 0.22 * w2 * lp); alb = mix(alb, vec3(0.95, 0.5, 0.5), smoothstep(op + 0.07, op, a) * 0.5); n = normalize(n + vec3(-sin(az), 0.0, cos(az)) * w2 * 0.25 * lp); wet = 2.6; vein = veins(wp * 2.0) * 0.5; }
        else { float q = a / op; alb = mix(vec3(0.02, 0.0, 0.0), vec3(0.42, 0.02, 0.05), q * q) * (0.7 + 0.3 * sin(q * 22.0 - t * 4.0)); wet = 1.6;
            for (int k = 0; k < 3; k++) { float rk = 1.0 - float(k) * 0.24, N = 13.0 - float(k) * 3.0, u = abs(fract((az / 6.2832) * N + float(k) * 0.37) - 0.5) * 2.0, len = 0.30 - float(k) * 0.05, y = (rk - q) / len;
                if (y > 0.0 && y < 1.0 - u * u * 1.0 && u < 0.85) { alb = mix(vec3(0.95, 0.90, 0.70), vec3(0.55, 0.35, 0.12), smoothstep(0.35, 0.0, y)) * (1.0 - 0.28 * float(k)) * (1.0 - u * 0.4); wet = 2.6; break; } } }
        slimeK = 0.6;
    } else if (type == 32u) {   // sinew: three wet strands, ao tapers the loose end
        float tp = sqrt(clamp(ao, 0.0, 1.0)), w1 = 9.0; for (int k = 0; k < 3; k++) { float cx = 0.22 + 0.28 * float(k) + vnoise(vec3(wp.y * 1.3, float(k) * 7.0, floor(wp.x) + floor(wp.z) * 3.0)) * 0.13; float th = (0.030 + 0.045 * hash13(vec3(floor(wp.xz + 0.01), float(k)))) * (0.75 + 0.35 * vnoise(vec3(wp.y * 5.0, float(k), 0.0))) * tp; w1 = min(w1, abs(ex - cx) / max(th, 1e-4)); }
        if (w1 > 1.0) discard;
        alb = mix(vec3(0.72, 0.10, 0.13), vec3(0.92, 0.62, 0.55), smoothstep(-0.2, 0.7, vnoise(vec3(wp.xz * 2.0, wp.y * 4.0)))) * (1.0 - w1 * w1 * 0.6); n = normalize(v + vec3(0.0, 0.25, 0.0)); wet = 2.4; slimeK = 0.0;
    } else if (type == 34u) {   // a solid mass of maggots
        vec3 a1 = maggots(uv + 0.13, t, 3.1), a2 = maggots(uv * 1.07 + 4.7, t * 0.8 + 5.0, 3.7), a3 = maggots(uv * 0.93 + 9.1, t * 1.2, 4.6); alb = vec3(0.24, 0.05, 0.03);
        if (a3.x > 0.0) alb = maggotCol(a3) * 0.55; if (a2.x > 0.0) alb = maggotCol(a2) * 0.8; if (a1.x > 0.0) alb = maggotCol(a1);
        wet = 1.8; slimeK = 0.4;
    } else if (type == 51u) {   // skinned: wet fibre over white tendon
        float s = sin(dot(wp, vec3(0.5, 1.0, 0.4)) * 34.0 + fbm2(wp * 2.0) * 5.0); alb = mix(vec3(0.45, 0.02, 0.05), vec3(0.80, 0.20, 0.18), 0.5 + 0.5 * s); alb = mix(alb, vec3(0.93, 0.84, 0.74), smoothstep(0.35, 0.6, vnoise(wp * 3.0)) * 0.6); vein = veins(wp * 3.0) * 0.6; wet = d < 0.95 ? 0.8 : 2.2;
    } else if (type == 15u) {   // bone brick
        vec2 b = uv * vec2(1.0, 2.0); b.x += step(1.0, mod(floor(b.y), 2.0)) * 0.5;
        vec2 f = fract(b); float mortar = step(f.x, 0.06) + step(f.y, 0.1);
        alb = vec3(0.86, 0.80, 0.66) * (0.9 + 0.1 * vnoise(wp * 5.0));
        alb = mix(alb, vec3(0.45, 0.06, 0.08), clamp(mortar, 0.0, 1.0)); wet = 0.25; slimeK = 0.3;
    } else if (type == 16u) {   // bladder: taut piss-yellow membrane with capillaries
        alb = vec3(0.88, 0.76, 0.36) * (0.9 + 0.1 * vnoise(wp * 2.0));
        alb = mix(alb, vec3(0.7, 0.1, 0.1), smoothstep(0.05, 0.0, abs(fbm(wp * 1.8))));
        float edge = max(abs(fuv.x - 0.5), abs(fuv.y - 0.5)); alb *= 1.0 - smoothstep(0.42, 0.5, edge) * 0.4;
        emit = 0.15; wet = 1.8;
    } else if (type == 17u) {   // heart
        float vv = abs(fbm(wp * 1.5));
        alb = mix(vec3(0.6, 0.04, 0.07), vec3(0.25, 0.10, 0.45), smoothstep(0.07, 0.0, vv));
        alb = mix(alb, vec3(0.95, 0.85, 0.6), smoothstep(0.55, 0.7, fbm(wp * 0.7 + 4.0)) * 0.6);
        emit = 0.15 + pu * 0.7; wet = 1.6;
    } else if (type == 18u) {   // stomach: rugae folds and bile
        float f = sin(wp.x * 6.0 + fbm(wp * 1.4) * 5.0) * sin(wp.z * 5.0 + wp.y * 3.0);
        alb = mix(vec3(0.78, 0.42, 0.40), vec3(0.5, 0.62, 0.2), smoothstep(0.2, 0.7, fbm(wp * 0.8 + 2.0)));
        alb *= 0.72 + 0.28 * f; wet = 1.6; vein = veins(wp) * 0.5;
    } else if (type == 19u) {   // brain
        float s = abs(fbm(wp * 2.2)), s2 = abs(vnoise(wp * 5.0));
        alb = vec3(0.92, 0.62, 0.66) * (1.0 - smoothstep(0.06, 0.0, s) * 0.5 - smoothstep(0.05, 0.0, s2) * 0.3);
        emit = 0.2 + 0.2 * sin(t * 3.0 + wp.y * 2.0); wet = 1.5;
    } else if (type == 20u) {   // gut wall: mucosa, greenish, slick
        float f = sin(wp.x * 5.0 + vnoise(wp * 1.3) * 4.0) * sin(wp.z * 4.0 + wp.y * 3.0);
        alb = mix(vec3(0.74, 0.44, 0.40), vec3(0.45, 0.55, 0.22), smoothstep(0.0, 0.7, fbm(wp * 0.6)));
        alb *= 0.7 + 0.3 * f; vein = veins(wp * 1.2) * 0.7; wet = 2.4; slimeK = 1.6; maggotK = smoothstep(0.5, 0.6, vnoise(wp * 0.35 + 20.0));
    } else if (type == 21u) {   // bile: acid green, bubbling
        float r = vnoise(vec3(wp.xz * 0.8, t * 0.6)) + vnoise(vec3(wp.xz * 2.3, t * 1.3)) * 0.5;
        float bub = smoothstep(0.75, 0.9, vnoise(vec3(wp.xz * 3.0, t * 2.0)));
        alb = mix(vec3(0.30, 0.45, 0.04), vec3(0.7, 0.85, 0.2), bub) * (0.85 + 0.25 * r);
        n = normalize(n + vec3(r * 0.1, 0.0, vnoise(vec3(wp.zx * 0.9, t * 0.7)) * 0.1));
        emit = 0.18 + bub * 0.35; wet = 2.2; alpha = 0.9; slimeK = 0.0; refl = 0.45;
        float scum = fbm(vec3(wp.xz * 0.5 + t * 0.05, t * 0.04)); alb = mix(alb, vec3(0.62, 0.50, 0.22), smoothstep(0.12, 0.2, scum) * 0.85); alb = mix(alb, vec3(0.85, 0.82, 0.55), smoothstep(0.10, 0.13, scum) * smoothstep(0.18, 0.14, scum));
    } else if (type == 22u) {   // intestine: pink rings
        float rings = lf == 1u ? vnoise(wp * vec3(1.2, 2.6, 1.2)) - occ * 1.5 : sin(dot(wp, vec3(0.8, 2.2, 0.6)) * 5.0 + vnoise(wp * 2.0) * 2.0);
        alb = mix(vec3(0.86, 0.50, 0.52), vec3(0.62, 0.28, 0.32), rings * 0.5 + 0.5);
        alb = mix(alb, vec3(0.6, 0.6, 0.3), smoothstep(0.5, 0.9, vnoise(wp * 1.1)) * 0.3);
        vein = veins(wp * 1.5) * 0.8; wet = 1.9; slimeK = 1.5;
    } else if (type == 23u) {   // tumor: lumpy, necrotic
        float l = vnoise(wp * 1.8) * 0.6 + vnoise(wp * 5.0) * 0.4;
        alb = mix(vec3(0.42, 0.28, 0.42), vec3(0.78, 0.55, 0.62), smoothstep(-0.4, 0.5, l));
        alb = mix(alb, vec3(0.08, 0.05, 0.06), smoothstep(0.7, 0.85, vnoise(wp * 2.4 + 1.0)));
        alb = mix(alb, vec3(0.85, 0.82, 0.4), smoothstep(0.8, 0.9, vnoise(wp * 4.0 + 6.0)) * 0.8);
        vein = veins(wp * 1.1); wet = 1.8; maggotK = smoothstep(0.35, 0.45, vnoise(wp * 0.4 + 20.0));
    } else if (type == 24u) {   // cyst: shiny pus-filled membrane
        alb = mix(vec3(0.95, 0.9, 0.62), vec3(0.85, 0.6, 0.45), smoothstep(0.0, 0.6, vnoise(wp * 1.4)));
        alb = mix(alb, vec3(0.75, 0.1, 0.12), smoothstep(0.05, 0.0, abs(fbm(wp * 1.3))));
        emit = 0.16 + pu * 0.12; wet = 2.2;
    } else if (type == 25u) {   // nerve: fibres with signals racing up them
        float fib = sin(dot(wp, vec3(7.0, 1.0, 5.0)) + vnoise(wp * 3.0) * 3.0);
        alb = mix(vec3(0.50, 0.22, 0.20), vec3(0.80, 0.52, 0.44), 0.5 + 0.5 * fib);
        alb = mix(alb, vec3(0.45, 0.12, 0.2), smoothstep(0.6, 0.9, abs(fib)) * 0.35);
        float sig = pow(0.5 + 0.5 * sin(wp.y * 3.0 - t * 9.0 + wp.x * 0.5), 12.0);
        emit = 0.05 + sig * 0.7; alb = mix(alb, vec3(1.0, 0.80, 0.68), sig * 0.4 * step(0.0, fib + 0.3)); wet = 1.6;
    } else if (type == 26u) {   // liver: dark, glossy lobes
        alb = vec3(0.36, 0.06, 0.06) * (0.8 + 0.3 * vnoise(wp * 1.2));
        alb = mix(alb, vec3(0.5, 0.4, 0.1), smoothstep(0.7, 0.85, vnoise(wp * 3.0)) * 0.4); wet = 2.0;
    } else if (type == 27u) {   // womb
        float f = abs(vnoise(wp * 1.6));
        alb = mix(vec3(0.85, 0.35, 0.45), vec3(0.5, 0.05, 0.15), smoothstep(0.15, 0.0, f));
        emit = 0.25 + pu * 0.4; vein = veins(wp * 1.4); wet = 1.8;
    } else if (type == 28u) {   // ichor
        alb = vec3(0.35, 1.0, 0.6) * (0.8 + 0.2 * sin(t * 4.0 + wp.y * 9.0)); emit = 1.0; wet = 1.0;
    } else if (type == 42u) {   // pupil
        alb = vec3(0.02); wet = 2.5; if (exFlat == 255u) { alb = vec3(0.10, 0.0, 0.01) * (0.6 + 0.4 * sin(wp.y * 24.0 + vnoise(wp * 5.0) * 3.0)); wet = 0.12; slimeK = 0.0; }   // 255: a throat
    } else if (type == 43u) {   // fly: black, iridescent
        alb = vec3(0.02, 0.025, 0.02) + vec3(0.0, 0.08, 0.06) * max(dot(n, v), 0.0); wet = 2.5; slimeK = 0.0;
    } else if (type == 44u) {   // tick: engorged chitin
        float band = step(0.5, fract(dot(wp, vec3(0.0, 6.0, 0.0)) + vnoise(wp * 4.0) * 0.3));
        alb = mix(vec3(0.16, 0.06, 0.12), vec3(0.32, 0.10, 0.20), band); wet = 2.0;
    } else if (type == 45u) {   // leech: slick black-green
        alb = mix(vec3(0.05, 0.08, 0.04), vec3(0.22, 0.25, 0.08), smoothstep(-0.3, 0.6, vnoise(wp * 4.0))); wet = 2.8;
    }

    // throbbing veins
    if (vein > 0.0) { float flow = 0.5 + 0.5 * sin(dot(wp, vec3(0.7, 0.3, 0.6)) * 1.5 - t * 5.0); alb = mix(alb, mix(vec3(0.22, 0.08, 0.38), vec3(0.6, 0.02, 0.08), pu * flow), vein * (0.7 + pu * 0.3)); emit += vein * pu * flow * 0.35; }
    // maggots at work in the open wounds
    if (maggotK > 0.02 && d < 24.0) { vec3 m = maggots(uv, t, 4.2); if (m.x > 0.0 && maggotK > 0.5) { alb = maggotCol(m); wet = 1.6; vein = 0.0; } else alb *= 1.0 - 0.35 * maggotK; }
    // blood (or bile) standing in the hollows
    if (lf == 0u && (type == 1u || type == 2u || type == 5u || type == 20u || type == 23u) && nIn.y > 0.75 && light > 0.3) {
        float pl = vnoise(vec3(wp.xz * 0.42, 4.0)) + vnoise(vec3(wp.xz * 1.7, 8.0)) * 0.25 + rn_() * 0.35; float k = smoothstep(0.50, 0.56, pl) * smoothstep(0.75, 0.95, nIn.y);
        if (k > 0.0) { vec3 pc_ = type == 20u ? vec3(0.42, 0.46, 0.06) : vec3(0.26, 0.0, 0.015); alb = mix(alb, pc_, k * 0.93); n = normalize(mix(n, normalize(vec3(vnoise(vec3(wp.xz * 2.0, t * 0.8)) * 0.05, 1.0, vnoise(vec3(wp.zx * 2.0, t * 0.8)) * 0.05)), k)); wet = mix(wet, 2.6, k); refl = k * 0.75; emit *= 1.0 - k; slimeK *= 1.0 - k; }
        else alb *= 1.0 - 0.45 * smoothstep(0.36, 0.5, pl);
    }
    // mucus running down walls and pooling on tops
    float slime = 0.0;
    if (slimeK > 0.0) {
        float streak = smoothstep(0.25, 0.75, vnoise(vec3(wp.x * 1.4 + wp.z * 1.1, wp.y * 0.3 + t * 0.35, wp.z * 1.4 - wp.x * 0.7)));
        float pool = smoothstep(0.35, 0.65, vnoise(wp * 0.6 + vec3(0.0, t * 0.05, 0.0)));
        slime = mix(pool, streak, 1.0 - abs(n.y)) * slimeK * (0.6 + rain() * 0.6);
        alb = mix(alb, alb * vec3(0.8, 0.85, 0.6), slime * 0.3); wet += slime * 1.5;
    }

    // lighting: a dim red sky-heart, the hemisphere, glowing pus nearby, and your own lantern
    vec3 L = normalize(vec3(0.35, 0.55, -0.75) + vec3(0.0, 0.6, 0.0));
    float aot = type == 32u ? 1.0 : 0.25 + 0.75 * ao, gls = 1.0, shp = 1.0;
    if (occ > 0.0) { aot *= 1.0 - 0.78 * occ; alb *= mix(vec3(1.0), vec3(0.72, 0.34, 0.34), occ); wet *= 1.0 - 0.7 * occ; }   // blood settles in the creases
    if (lf == 1u) { float gn = vnoise(wp * 3.1 + 17.0) * 0.6 + vnoise(wp * 9.0) * 0.4; gls = 0.30 + 1.1 * smoothstep(-0.25, 0.45, gn); shp = mix(0.45, 1.5, smoothstep(-0.3, 0.5, gn)); }   // wet in some places, tacky in others
    float sun = max(dot(n, L), 0.0);
    float hemi = 0.55 + 0.45 * n.y;
    float w = won(), rn = rain();
    vec3 amb = mix(vec3(0.55, 0.30, 0.28), vec3(0.75, 0.6, 0.55), w) * hemi * 0.6;
    amb = mix(amb, vec3(0.6, 0.12, 0.08) * hemi * 0.6, fv * 0.6);
    vec3 sunc = mix(vec3(1.0, 0.72, 0.62), vec3(1.1, 0.95, 0.8), w) * (0.62 + pu * 0.18) * (1.0 - rn * 0.45);
    float lr = 1.0 + lampLvl() * 0.6;
    float lam = 0.85 * lr / (1.0 + 0.03 * d * d / lr);
    vec3 gl = vec3(1.0, 0.82, 0.35) * glow * glow * 0.95;
    vec3 lit = (amb + sunc * sun) * light * aot + vec3(1.0, 0.55, 0.42) * lam * (0.35 + 0.65 * max(dot(n, v), 0.0)) * aot + gl * aot;
    lit += vec3(0.26, 0.055, 0.05) * deep() * (0.45 + 0.55 * hemi) * (0.8 + pu * 0.9) * aot;   // down there the meat itself glows with each beat
    vec3 col = alb * lit + alb * emit;
    col += alb * alb * vec3(0.45, 0.04, 0.04) * (0.25 + 0.4 * light) * (1.0 - sun * 0.5);   // light soaking through meat
    vec3 h = normalize(L + v);
    col += vec3(1.0, 0.85, 0.8) * pow(max(dot(n, h), 0.0), 60.0 * shp) * wet * gls * 0.4 * light;
    if (lf == 2u) col += vec3(1.0, 0.85, 0.75) * smoothstep(0.985, 0.992, dot(n, normalize(v + pc.up.xyz * 0.42 - pc.right.xyz * 0.34))) * 0.75 * (0.3 + light);   // a small window of light, off to one side
    else col += vec3(1.0, 0.8, 0.7) * pow(max(dot(n, v), 0.0), 80.0 * shp) * wet * gls * lam * (lf == 1u ? 0.40 : 0.7);
    col += vec3(1.0, 0.75, 0.6) * pow(1.0 - max(dot(n, v), 0.0), 4.0) * wet * 0.08 * (light + lam);
    col += gl * pow(max(dot(n, v), 0.0), 30.0) * wet * 0.3;
    if (refl > 0.01) { float fr = 0.06 + 0.94 * pow(1.0 - max(dot(n, v), 0.0), 4.0); vec3 rd = reflect(-v, n); rd.y = abs(rd.y); col = mix(col, skyColor(rd) * (0.3 + 0.9 * light), clamp(refl * fr, 0.0, 0.9)); }
    // fog
    float fogD = mix(105.0, 70.0, max(fv, rn * 0.8)); fogD = mix(fogD, 44.0, deep());
    float f = 1.0 - exp(-pow(d / fogD, 2.2) * 2.2);
    if (f > 0.004) col = mix(col, skyColor(-v), clamp(f, 0.0, 1.0));
    col = col / (1.0 + col * 0.12);
    o = vec4(col, alpha);
}

#version 450
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(location = 0) in vec3 wp;
layout(location = 1) in vec3 nIn;
layout(location = 2) flat in uint type;
layout(location = 3) in float ao;
layout(location = 4) in float light;
layout(location = 5) in float ex;
layout(location = 6) flat in uint exFlat;
layout(location = 7) in float glow;
layout(location = 0) out vec4 o;

// surface relief per material, used to bend the normal: pores, lumps, folds, fibres
float bumpH(uint t, vec3 p) {
    if (t == 1u) return vnoise(p * 2.5) * 0.35 - smoothstep(0.45, 0.8, vnoise(p * 13.0)) * 0.35 - smoothstep(0.85, 1.0, 1.0 - abs(vnoise(p * vec3(1.3, 3.0, 1.3)))) * 0.5;
    if (t == 2u || t == 9u) return fbm2(p * 1.7) * 0.8;
    if (t == 3u || t == 7u) return 1.0 - abs(vnoise(p * 2.6)) * 1.4;
    if (t == 4u) return sin(dot(p, vec3(1.0, 0.25, 0.6)) * 26.0 + vnoise(p * 1.5) * 6.0) * 0.18;
    if (t == 23u) return vnoise(p * 1.8) * 1.1 + vnoise(p * 5.0) * 0.4;
    if (t == 20u || t == 18u || t == 22u) return sin(p.x * 5.0 + vnoise(p * 1.3) * 4.0) * sin(p.z * 4.0 + p.y * 3.0) * 0.45;
    if (t == 19u) return -smoothstep(0.12, 0.0, abs(vnoise(p * 2.2))) * 0.7;
    if (t == 24u || t == 16u) return vnoise(p * 1.5) * 0.3;
    if (t == 26u) return vnoise(p * 1.2) * 0.5;
    if (t == 44u || t == 45u) return vnoise(p * 9.0) * 0.3;
    return vnoise(p * 3.0) * 0.25;
}
// purple-blue vessels that swell with each heartbeat
float veins(vec3 p) { float v = abs(vnoise(p * 0.9) + 0.5 * vnoise(p * 2.1 + 7.0)); return smoothstep(0.07, 0.0, v); }

void main() {
    vec3 n = normalize(nIn);
    float t = pc.cam.w, pu = pulse(), fv = fever();
    vec3 toCam = pc.cam.xyz - wp; float d = length(toCam); vec3 v = toCam / max(d, 1e-4);
    vec3 alb = vec3(1.0); float wet = 0.5, emit = 0.0, alpha = 1.0, vein = 0.0, slimeK = 1.0;
    vec3 an = abs(nIn);
    vec2 uv = an.x > 0.5 ? wp.zy : (an.y > 0.5 ? wp.xz : wp.xy);
    vec2 fuv = fract(uv);

    if (type == 40u) { o = vec4(0.05, 0.0, 0.0, 1.0); return; }
    if (type == 41u) { float c = abs(fbm(wp * 2.2 + 7.0)); if (c > ex * 0.2) discard; o = vec4(0.18, 0.0, 0.02, 0.9); return; }
    if (type == 46u) { o = vec4(0.32, 0.0, 0.02, 0.55); return; }
    if (type == 47u) { o = vec4(vec3(0.7, 0.9, 0.3) * (1.2 + 0.4 * sin(t * 6.0 + wp.x * 9.0)), 0.75); return; }

    // relief
    if (d < 40.0 && type != 13u && type != 21u && type != 12u) {
        vec3 T = normalize(cross(n, abs(n.y) < 0.9 ? vec3(0, 1, 0) : vec3(1, 0, 0))), B = cross(n, T);
        float e = 0.035, h0 = bumpH(type, wp), hT = bumpH(type, wp + T * e), hB = bumpH(type, wp + B * e);
        float k = 0.06 * (1.0 - d / 40.0);
        n = normalize(n - (T * (hT - h0) + B * (hB - h0)) / e * k);
    }

    if (type == 1u) {           // skin: pores, moles, creases, blotches, stubble
        alb = vec3(0.80, 0.52, 0.48);
        alb = mix(alb, vec3(0.64, 0.28, 0.32), smoothstep(0.0, 0.6, fbm(wp * 0.35)) * 0.7);
        alb *= 1.0 - smoothstep(0.45, 0.8, vnoise(wp * 13.0)) * 0.35;
        float mole = smoothstep(0.86, 0.9, vnoise(wp * 1.7 + 3.0)); alb = mix(alb, vec3(0.25, 0.12, 0.09), mole);
        float rash = smoothstep(0.3, 0.8, vnoise(wp * 0.8 + 9.0)) * smoothstep(0.55, 0.75, vnoise(wp * 7.0)); alb = mix(alb, vec3(0.85, 0.2, 0.2), rash * 0.6);
        alb *= 1.0 - smoothstep(0.9, 0.98, 1.0 - abs(vnoise(wp * vec3(1.3, 3.0, 1.3)))) * 0.35;
        vein = veins(wp) * 0.6; wet = 0.45;
    } else if (type == 2u) {    // flesh: raw, marbled, oozing
        float m = fbm(wp * 0.9 + fbm(wp * 2.1) * 1.5);
        alb = mix(vec3(0.55, 0.06, 0.10), vec3(0.92, 0.42, 0.44), smoothstep(-0.1, 0.4, m));
        alb = mix(alb, vec3(0.95, 0.88, 0.72), smoothstep(0.42, 0.5, m) * 0.5);
        alb = mix(alb, vec3(0.3, 0.0, 0.02), smoothstep(0.55, 0.8, vnoise(wp * 3.0 + 5.0)) * 0.6);
        vein = veins(wp * 1.3); wet = 1.1;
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
        alb *= 1.0 - smoothstep(0.03, 0.0, abs(fbm(wp * 0.8))) * 0.6;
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
        float g = 1.0 - fract(wp.y); if (an.y < 0.5) alb = mix(alb, vec3(0.8, 0.3, 0.38), smoothstep(0.82, 0.95, g) * 0.8);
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
    } else if (type == 11u) {   // pus: bubbling glow
        float c = cells(wp * 3.0 + vec3(0.0, t * 0.25, 0.0));
        alb = mix(vec3(0.96, 0.95, 0.45), vec3(0.6, 0.68, 0.12), smoothstep(0.2, 0.6, c));
        emit = 0.6 + 0.2 * sin(t * 2.0 + wp.x); wet = 1.6;
    } else if (type == 12u) {   // hair strands, greasy
        float s = fract((wp.x * 13.0 + wp.z * 7.0) * 0.55 + vnoise(wp * 3.0) * 0.4);
        if (s > 0.42 - ex * 0.22) discard;
        alb = mix(vec3(0.08, 0.05, 0.03), vec3(0.26, 0.15, 0.09), ex); wet = 0.8;
    } else if (type == 13u || type == 48u) {   // blood (and blood splats)
        float r = vnoise(vec3(wp.xz * 0.6, t * 0.4)) + vnoise(vec3(wp.xz * 1.7, t * 0.9)) * 0.5;
        alb = vec3(0.34, 0.0, 0.02) * (0.8 + 0.3 * r);
        n = normalize(n + vec3(r * 0.08, 0.0, vnoise(vec3(wp.zx * 0.8, t * 0.5)) * 0.08));
        wet = 2.2; alpha = type == 48u ? 0.92 * clamp(ex * 3.0, 0.0, 1.0) : 0.88; slimeK = 0.0;
        if (type == 48u) { float sh = vnoise(wp * 2.6) + vnoise(wp * 8.0) * 0.35; if (sh < -0.25) discard; alpha *= smoothstep(-0.25, 0.0, sh); alb *= 0.7 + 0.3 * smoothstep(0.4, -0.2, sh); }
    } else if (type == 14u && exFlat == 200u) {   // a creature's (or a dropped) eye
        alb = vec3(0.95, 0.93, 0.88); float vv = abs(fbm(wp * 6.0)); alb = mix(alb, vec3(0.8, 0.1, 0.1), smoothstep(0.05, 0.0, vv)); wet = 2.0;
    } else if (type == 14u) {   // eye: the pupil follows you
        vec3 c = floor(wp - nIn * 0.02) + 0.5;
        vec3 T = an.y > 0.5 ? vec3(1, 0, 0) : (an.x > 0.5 ? vec3(0, 0, 1) : vec3(1, 0, 0));
        vec3 nn = normalize(nIn); vec3 B = cross(nn, T);
        vec3 tc = normalize(pc.cam.xyz - c);
        vec2 look = vec2(dot(tc, T), dot(tc, B)) * 0.22;
        vec2 q = vec2(dot(wp - c, T), dot(wp - c, B)) - look;
        float r = length(q);
        alb = vec3(0.95, 0.92, 0.85);
        float vv = abs(fbm(wp * 2.5)); alb = mix(alb, vec3(0.8, 0.05, 0.08), smoothstep(0.07, 0.0, vv) * smoothstep(0.12, 0.42, r));
        alb = mix(alb, vec3(0.9, 0.6, 0.55), smoothstep(0.35, 0.5, r) * 0.6);
        if (dot(tc, nn) > -0.2) {
            float dil = 0.10 + pu * 0.03;
            alb = mix(alb, mix(vec3(0.25, 0.55, 0.30), vec3(0.6, 0.45, 0.1), smoothstep(0.05, 0.25, r)) * (0.8 + 0.2 * sin(atan(q.y, q.x) * 20.0)), smoothstep(0.27, 0.25, r));
            alb = mix(alb, vec3(0.01), smoothstep(dil + 0.02, dil, r));
        }
        wet = 2.2; slimeK = 0.5;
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
        alb *= 0.7 + 0.3 * f; vein = veins(wp * 1.2) * 0.7; wet = 1.8; slimeK = 1.6;
    } else if (type == 21u) {   // bile: acid green, bubbling
        float r = vnoise(vec3(wp.xz * 0.8, t * 0.6)) + vnoise(vec3(wp.xz * 2.3, t * 1.3)) * 0.5;
        float bub = smoothstep(0.75, 0.9, vnoise(vec3(wp.xz * 3.0, t * 2.0)));
        alb = mix(vec3(0.30, 0.45, 0.04), vec3(0.7, 0.85, 0.2), bub) * (0.85 + 0.25 * r);
        n = normalize(n + vec3(r * 0.1, 0.0, vnoise(vec3(wp.zx * 0.9, t * 0.7)) * 0.1));
        emit = 0.25 + bub * 0.4; wet = 1.8; alpha = 0.85; slimeK = 0.0;
    } else if (type == 22u) {   // intestine: pink rings
        float rings = sin(dot(wp, vec3(0.8, 2.2, 0.6)) * 5.0 + vnoise(wp * 2.0) * 2.0);
        alb = mix(vec3(0.86, 0.50, 0.52), vec3(0.62, 0.28, 0.32), rings * 0.5 + 0.5);
        alb = mix(alb, vec3(0.6, 0.6, 0.3), smoothstep(0.5, 0.9, vnoise(wp * 1.1)) * 0.3);
        vein = veins(wp * 1.5) * 0.8; wet = 1.9; slimeK = 1.5;
    } else if (type == 23u) {   // tumor: lumpy, necrotic
        float l = vnoise(wp * 1.8) * 0.6 + vnoise(wp * 5.0) * 0.4;
        alb = mix(vec3(0.42, 0.28, 0.42), vec3(0.78, 0.55, 0.62), smoothstep(-0.4, 0.5, l));
        alb = mix(alb, vec3(0.08, 0.05, 0.06), smoothstep(0.7, 0.85, vnoise(wp * 2.4 + 1.0)));
        alb = mix(alb, vec3(0.85, 0.82, 0.4), smoothstep(0.8, 0.9, vnoise(wp * 4.0 + 6.0)) * 0.8);
        vein = veins(wp * 1.1); wet = 1.1;
    } else if (type == 24u) {   // cyst: shiny pus-filled membrane
        alb = mix(vec3(0.95, 0.9, 0.62), vec3(0.85, 0.6, 0.45), smoothstep(0.0, 0.6, vnoise(wp * 1.4)));
        alb = mix(alb, vec3(0.75, 0.1, 0.12), smoothstep(0.05, 0.0, abs(fbm(wp * 1.3))));
        emit = 0.16 + pu * 0.12; wet = 2.2;
    } else if (type == 25u) {   // nerve: fibres with signals racing up them
        float fib = sin(dot(wp, vec3(7.0, 1.0, 5.0)) + vnoise(wp * 3.0) * 3.0);
        alb = mix(vec3(0.62, 0.50, 0.36), vec3(0.80, 0.66, 0.48), 0.5 + 0.5 * fib);
        alb = mix(alb, vec3(0.45, 0.12, 0.2), smoothstep(0.6, 0.9, abs(fib)) * 0.35);
        float sig = pow(0.5 + 0.5 * sin(wp.y * 3.0 - t * 9.0 + wp.x * 0.5), 12.0);
        emit = 0.06 + sig * 1.1; alb = mix(alb, vec3(1.0, 0.95, 0.7), sig * 0.5); wet = 1.6;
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
        alb = vec3(0.02); wet = 2.5;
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
    float aot = 0.35 + 0.65 * ao;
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
    vec3 col = alb * lit + alb * emit;
    col += alb * alb * vec3(0.45, 0.04, 0.04) * (0.25 + 0.4 * light) * (1.0 - sun * 0.5);   // light soaking through meat
    vec3 h = normalize(L + v);
    col += vec3(1.0, 0.85, 0.8) * pow(max(dot(n, h), 0.0), 60.0) * wet * 0.4 * light;
    col += vec3(1.0, 0.8, 0.7) * pow(max(dot(n, v), 0.0), 80.0) * wet * lam * 0.7;
    col += vec3(1.0, 0.75, 0.6) * pow(1.0 - max(dot(n, v), 0.0), 4.0) * wet * 0.08 * (light + lam);
    col += gl * pow(max(dot(n, v), 0.0), 30.0) * wet * 0.3;
    // fog
    float fogD = mix(105.0, 70.0, max(fv, rn * 0.8));
    float f = 1.0 - exp(-pow(d / fogD, 2.2) * 2.2);
    if (f > 0.004) col = mix(col, skyColor(-v), clamp(f, 0.0, 1.0));
    col = col / (1.0 + col * 0.12);
    o = vec4(col, alpha);
}

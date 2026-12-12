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
layout(location = 0) out vec4 o;

void main() {
    vec3 n = normalize(nIn);
    float t = pc.cam.w, pu = pulse();
    vec3 alb = vec3(1.0); float wet = 0.3, emit = 0.0, alpha = 1.0;
    vec3 an = abs(n);
    vec2 uv = an.x > 0.5 ? wp.zy : (an.y > 0.5 ? wp.xz : wp.xy);
    vec2 fuv = fract(uv);

    if (type == 1u) {           // skin: pores, creases, blotches
        alb = vec3(0.86, 0.60, 0.50);
        alb = mix(alb, vec3(0.78, 0.42, 0.40), smoothstep(0.1, 0.6, fbm(wp * 0.35)) * 0.6);
        float pore = smoothstep(0.12, 0.05, cells(wp * 6.0)); alb *= 1.0 - pore * 0.35;
        float cr = 1.0 - abs(vnoise(wp * vec3(1.3, 3.0, 1.3))); alb *= 1.0 - smoothstep(0.9, 0.98, cr) * 0.3;
        wet = 0.2;
    } else if (type == 2u) {    // flesh: marbled
        float m = fbm(wp * 0.9 + fbm(wp * 2.1) * 1.5);
        alb = mix(vec3(0.62, 0.12, 0.16), vec3(0.92, 0.48, 0.48), smoothstep(-0.1, 0.4, m));
        alb = mix(alb, vec3(0.95, 0.85, 0.7), smoothstep(0.42, 0.5, m) * 0.5);
        wet = 0.65;
    } else if (type == 3u) {    // fat: lumpy globules
        float c = cells(wp * 2.6);
        alb = mix(vec3(0.98, 0.88, 0.52), vec3(0.85, 0.58, 0.22), smoothstep(0.35, 0.75, c));
        alb *= 0.9 + 0.1 * vnoise(wp * 8.0);
        wet = 0.55;
    } else if (type == 4u) {    // muscle: striated fibre
        float s = sin(dot(wp, vec3(1.0, 0.25, 0.6)) * 26.0 + fbm(wp * 1.5) * 6.0);
        alb = vec3(0.52, 0.06, 0.08) * (0.72 + 0.28 * s);
        float tendon = smoothstep(0.55, 0.7, fbm(wp * vec3(0.4, 2.0, 0.4)));
        alb = mix(alb, vec3(0.9, 0.82, 0.78), tendon * 0.7);
        wet = 0.6;
    } else if (type == 5u || type == 6u) {   // bone: pits and hairline cracks
        alb = vec3(0.90, 0.86, 0.74) * (0.9 + 0.1 * vnoise(wp * 3.0));
        alb *= 1.0 - smoothstep(0.1, 0.03, cells(wp * 4.5)) * 0.4;
        alb *= 1.0 - smoothstep(0.03, 0.0, abs(fbm(wp * 0.8))) * 0.5;
        if (type == 6u) alb *= vec3(0.45, 0.40, 0.34);
        wet = 0.12;
    } else if (type == 7u) {    // marrow: spongy
        float c = cells(wp * 4.0);
        alb = mix(vec3(0.30, 0.04, 0.04), vec3(0.85, 0.35, 0.14), smoothstep(0.2, 0.5, c));
        wet = 0.7;
    } else if (type == 8u) {    // teeth: glossy enamel with a gum line
        alb = vec3(0.97, 0.95, 0.88) - vec3(0.0, 0.03, 0.12) * smoothstep(0.0, 0.8, fbm(wp * 1.2));
        float g = 1.0 - fract(wp.y); if (an.y < 0.5) alb = mix(alb, vec3(0.85, 0.4, 0.45), smoothstep(0.85, 0.95, g) * 0.6);
        wet = 1.0;
    } else if (type == 9u) {    // vein: flesh threaded with fat blue vessels
        float m = fbm(wp * 0.9);
        alb = mix(vec3(0.62, 0.14, 0.18), vec3(0.88, 0.45, 0.45), smoothstep(-0.1, 0.4, m));
        float v = abs(fbm(wp * 1.6)); float v2 = abs(vnoise(wp * 4.0));
        alb = mix(alb, vec3(0.22, 0.12, 0.42), smoothstep(0.07, 0.02, v)); alb = mix(alb, vec3(0.35, 0.16, 0.5), smoothstep(0.06, 0.0, v2) * 0.8);
        wet = 0.7;
    } else if (type == 10u) {   // gristle
        alb = vec3(0.72, 0.80, 0.84) * (0.85 + 0.15 * sin(dot(wp, vec3(3.0, 9.0, 4.0)) + fbm(wp * 2.0) * 4.0));
        alb = mix(alb, vec3(0.85, 0.6, 0.65), smoothstep(0.2, 0.6, fbm(wp * 0.5)) * 0.4);
        wet = 0.8;
    } else if (type == 11u) {   // pus: bubbling glow
        float c = cells(wp * 3.0 + vec3(0.0, t * 0.2, 0.0));
        alb = mix(vec3(0.95, 0.95, 0.45), vec3(0.65, 0.72, 0.18), smoothstep(0.2, 0.6, c));
        emit = 0.55 + 0.15 * sin(t * 2.0 + wp.x); wet = 0.9;
    } else if (type == 12u) {   // hair strands
        float s = fract((wp.x * 13.0 + wp.z * 7.0) * 0.55 + vnoise(wp * 3.0) * 0.4);
        if (s > 0.42 - ex * 0.22) discard;
        alb = mix(vec3(0.10, 0.06, 0.04), vec3(0.28, 0.16, 0.10), ex); wet = 0.3;
    } else if (type == 13u) {   // blood
        float r = vnoise(vec3(wp.xz * 0.6, t * 0.4)) + vnoise(vec3(wp.xz * 1.7, t * 0.9)) * 0.5;
        alb = vec3(0.38, 0.01, 0.03) * (0.85 + 0.25 * r);
        n = normalize(n + vec3(r * 0.08, 0.0, vnoise(vec3(wp.zx * 0.8, t * 0.5)) * 0.08));
        wet = 1.6; alpha = 0.86;
    } else if (type == 14u && exFlat == 200u) {   // a creature's (or a dropped) eye: plain sclera
        alb = vec3(0.95, 0.93, 0.88); wet = 1.4;
    } else if (type == 14u) {   // eye: the pupil follows you
        vec3 c = floor(wp - n * 0.02) + 0.5;
        vec3 T = an.y > 0.5 ? vec3(1, 0, 0) : (an.x > 0.5 ? vec3(0, 0, 1) : vec3(1, 0, 0));
        vec3 B = cross(n, T);
        vec3 tc = normalize(pc.cam.xyz - c);
        vec2 look = vec2(dot(tc, T), dot(tc, B)) * 0.22;
        vec2 q = vec2(dot(wp - c, T), dot(wp - c, B)) - look;
        float r = length(q);
        alb = vec3(0.95, 0.93, 0.88);
        float vv = abs(fbm(wp * 2.5)); alb = mix(alb, vec3(0.8, 0.1, 0.1), smoothstep(0.05, 0.0, vv) * smoothstep(0.15, 0.45, r));
        if (dot(tc, n) > -0.2) {
            alb = mix(alb, mix(vec3(0.25, 0.55, 0.30), vec3(0.6, 0.45, 0.1), smoothstep(0.05, 0.25, r)) * (0.8 + 0.2 * sin(atan(q.y, q.x) * 20.0)), smoothstep(0.27, 0.25, r));
            alb = mix(alb, vec3(0.02), smoothstep(0.12, 0.10, r));
        }
        wet = 1.4;
    } else if (type == 15u) {   // bone brick
        vec2 b = uv * vec2(1.0, 2.0); b.x += step(1.0, mod(floor(b.y), 2.0)) * 0.5;
        vec2 f = fract(b); float mortar = step(f.x, 0.06) + step(f.y, 0.1);
        alb = vec3(0.86, 0.80, 0.66) * (0.9 + 0.1 * vnoise(wp * 5.0));
        alb = mix(alb, vec3(0.45, 0.12, 0.12), clamp(mortar, 0.0, 1.0));
        wet = 0.15;
    } else if (type == 16u) {   // bladder: taut membrane with capillaries
        alb = vec3(0.88, 0.78, 0.40) * (0.9 + 0.1 * vnoise(wp * 2.0));
        float v = abs(fbm(wp * 1.8)); alb = mix(alb, vec3(0.7, 0.12, 0.1), smoothstep(0.05, 0.0, v));
        float edge = max(abs(fuv.x - 0.5), abs(fuv.y - 0.5)); alb *= 1.0 - smoothstep(0.42, 0.5, edge) * 0.4;
        emit = 0.12; wet = 1.2;
    } else if (type == 17u) {   // heart
        float v = abs(fbm(wp * 1.5));
        alb = mix(vec3(0.62, 0.05, 0.08), vec3(0.25, 0.10, 0.45), smoothstep(0.07, 0.0, v));
        alb = mix(alb, vec3(0.95, 0.85, 0.6), smoothstep(0.55, 0.7, fbm(wp * 0.7 + 4.0)) * 0.6);
        emit = 0.15 + pu * 0.6; wet = 1.0;
    } else if (type == 18u) {   // stomach: rugae folds and bile
        float f = sin(wp.x * 6.0 + fbm(wp * 1.4) * 5.0) * sin(wp.z * 5.0 + wp.y * 3.0);
        alb = mix(vec3(0.78, 0.45, 0.42), vec3(0.55, 0.65, 0.25), smoothstep(0.2, 0.7, fbm(wp * 0.8 + 2.0)));
        alb *= 0.75 + 0.25 * f; wet = 1.0;
    } else if (type == 19u) {   // brain
        float s = abs(fbm(wp * 2.2)); float s2 = abs(vnoise(wp * 5.0));
        alb = vec3(0.92, 0.62, 0.66) * (1.0 - smoothstep(0.06, 0.0, s) * 0.5 - smoothstep(0.05, 0.0, s2) * 0.3);
        emit = 0.15 + 0.15 * sin(t * 3.0 + wp.y * 2.0); wet = 0.9;
    } else if (type == 20u) {   // ichor
        alb = vec3(0.35, 1.0, 0.6) * (0.8 + 0.2 * sin(t * 4.0 + wp.y * 9.0)); emit = 1.0; wet = 1.0;
    } else if (type == 30u) {   // selection outline
        o = vec4(0.05, 0.0, 0.0, 1.0); return;
    } else if (type == 31u) {   // cracks while chewing a block
        float c = abs(fbm(wp * 2.2 + 7.0)); float th = ex * 0.18;
        if (c > th) discard;
        o = vec4(0.15, 0.0, 0.02, 0.85); return;
    } else if (type == 32u) {   // pupil
        alb = vec3(0.02); wet = 2.0;
    }

    // lighting: a dim red sky-heart, the hemisphere, and your own bioluminescent lantern
    vec3 L = normalize(vec3(0.35, 0.55, -0.75) + vec3(0.0, 0.6, 0.0));
    vec3 toCam = pc.cam.xyz - wp; float d = length(toCam); vec3 v = toCam / max(d, 1e-4);
    float aot = 0.4 + 0.6 * ao;
    float sun = max(dot(n, L), 0.0);
    float hemi = 0.55 + 0.45 * n.y;
    float w = won();
    vec3 amb = mix(vec3(0.55, 0.30, 0.28), vec3(0.75, 0.6, 0.55), w) * hemi * 0.6;
    vec3 sunc = mix(vec3(1.0, 0.72, 0.62), vec3(1.1, 0.95, 0.8), w) * (0.62 + pu * 0.18);
    float lam = 1.6 / (1.0 + 0.035 * d * d);
    vec3 lit = (amb + sunc * sun) * light * aot + vec3(1.0, 0.55, 0.42) * lam * (0.35 + 0.65 * max(dot(n, v), 0.0)) * aot;
    vec3 col = alb * lit + alb * emit;
    vec3 h = normalize(L + v);
    col += vec3(1.0, 0.85, 0.8) * pow(max(dot(n, h), 0.0), 48.0) * wet * 0.45 * light;
    col += vec3(1.0, 0.8, 0.7) * pow(max(dot(n, v), 0.0), 60.0) * wet * lam * 0.6;
    // fog
    float fogD = 105.0;
    float f = 1.0 - exp(-pow(d / fogD, 2.2) * 2.2);
    if (f > 0.004) col = mix(col, skyColor(-v), clamp(f, 0.0, 1.0));
    col = col / (1.0 + col * 0.12);
    o = vec4(col, alpha);
}

#version 450
#extension GL_GOOGLE_include_directive : enable
// Texture x surface colour x light, then fog towards whatever the sky is doing in that direction.
// Kinds: 0 lit, 1 plain (billboards: the light around it, no direction), 2 glowing (shines by itself, colour / 3),
//        3 fir boughs (cut out by the texture's alpha; alpha = how much sun gets in), 4 snow (alpha = how much of the sun reaches it).
//        For 0..2 alpha scales the fog.
//        5 people and what they carry (alpha = how much of the sun reaches them): the layer says what it's made of.
// Alpha out is how much a pixel glows (see bloom.frag).
#include "sky.glsl"
layout(set = 0, binding = 0) uniform sampler2DArray tex;
layout(push_constant) uniform PC { mat4 vp; vec4 fog; vec4 cam; vec4 extra; } pc;
layout(location = 0) in vec2 uv;
layout(location = 1) flat in uvec2 lk;
layout(location = 2) in vec4 col;
layout(location = 3) in vec3 rel;
layout(location = 4) in vec3 nrm;
layout(location = 0) out vec4 o;
const uint CORD = 1u, BARK = 3u, ROCK = 4u, PACKED = 7u, FLAT = 2u, WOOD = 5u, CLOTH = 10u, PUFF = 11u, FUR = 12u, METAL = 13u, GRIP = 14u, PAINT = 15u;   // texture layers with something extra going on (enum in engine.h)

// how things shine. x: highlight, y: how tight it is, z: how much of the sky and snow it mirrors
vec3 sheen(uint layer) {
    return layer == METAL ? vec3(0.62, 46.0, 0.40) : layer == FLAT ? vec3(0.55, 80.0, 0.24) : layer == PAINT ? vec3(0.30, 34.0, 0.10) : layer == WOOD ? vec3(0.20, 26.0, 0.05)
         : layer == GRIP ? vec3(0.13, 14.0, 0.03) : layer == PUFF ? vec3(0.13, 12.0, 0.03) : vec3(0.0, 8.0, 0.0);
}

// untouched snow is carved by the wind: long low ridges across it, broken up, over gentler dunes. x: height, yz: slope
vec3 drifts(vec2 w) {
    vec2 q = vec2(w.x * 0.34 + w.y * 0.13, w.y * 0.95 - w.x * 0.36), e = vec2(0.22, 0.0);
    #define DR(p) (vnoise(p) * 0.62 + vnoise((p) * 2.7 + 5.1) * 0.24 + vnoise((p) * vec2(0.22, 0.17) + 9.0) * 1.3)
    float h = DR(q), a = DR(q + e.xy), b = DR(q + e.yx); vec2 s = vec2(a - h, b - h) / 0.22;
    return vec3(h, s.x * 0.34 - s.y * 0.36, s.x * 0.13 + s.y * 0.95);
}

void main() {
    uint kind = lk.y, layer = lk.x; float dist = length(rel); vec3 dir = rel / max(dist, 1e-4);
    vec4 tx = texture(tex, vec3(uv, float(layer))); if (tx.a < 0.5) discard;
    vec3 c = tx.rgb * col.rgb; float glow = 0.0, fogA = kind >= 3u ? 1.0 : col.a;
    if (kind == 2u) {
        c *= 3.0; float m = max(c.r, max(c.g, c.b)); glow = clamp(m - 0.55, 0.0, 1.0) * mix(0.35, 0.85, g.amb.w); fogA *= 0.55;   // lights carry through the haze
    } else {
        vec3 n = normalize(nrm + vec3(0.0, 1e-4, 0.0)), L; vec2 w = rel.xz + pc.cam.xz + pc.extra.xz; float vis = kind >= 3u ? col.a : 1.0, ice = 0.0, snowy = kind == 4u ? 1.0 : 0.0;
        if (kind == 4u) {
            float nearK = 1.0 / (1.0 + dist * dist / 900.0); vec2 slope = vec2(0.0); float tone = 0.0;
            if (layer == CORD) {   // groomed: uv is metres / 6 across and along the run, so the machine's lines follow the bends
                float u = uv.x * 6.0, v = uv.y * 6.0, lane = abs(fract(u / 5.4 + 0.5) - 0.5) * 5.4;
                float fine = smoothstep(0.42, 0.14, fwidth(u) / 0.30); slope.x += cos(u * 20.9) * 0.26 * fine; tone -= 0.05 * smoothstep(0.22, 0.05, lane); slope.x += (fract(u / 5.4 + 0.5) > 0.5 ? 1.0 : -1.0) * 0.18 * smoothstep(0.40, 0.10, lane);   // corduroy, and the seam between passes
                float wear = vnoise(vec2(u * 0.35, v * 0.05)); tone -= 0.07 * smoothstep(0.45, 0.85, wear); slope += (vec2(vnoise(vec2(u, v) * 1.7), vnoise(vec2(u, v) * 1.7 + 40.0)) - 0.5) * 0.55 * smoothstep(0.35, 0.8, wear) * nearK;   // skied-out patches
                for (int i = 0; i < 4; i++) {   // whoever was here before you
                    float k = float(i), at = 5.5 * sin(v / (6.5 + 2.3 * k) + k * 2.1) * (0.55 + 0.45 * sin(v / 71.0 + k)) + (k - 1.5) * 3.4, x = abs(abs(u - at) - 0.17);
                    float on = smoothstep(0.42, 0.60, vnoise(vec2(v / 60.0 + k * 13.0, k))) * smoothstep(90.0, 30.0, dist), wd = 0.055 + dist * 0.0016; tone -= 0.17 * on * smoothstep(wd * 1.7, wd * 0.6, x) * min(1.0, 0.055 / wd * 1.6);
                }
            } else if (layer == FLAT) {   // a frozen lake: dark clear ice, white cracks through it, snow blown over it in patches
                snowy = 0.0; float a = abs(vnoise(w * 0.16) - 0.5), b = abs(vnoise(w * 0.42 + 31.0) - 0.5), wd = 0.006 + dist * 0.00035, crack = max(smoothstep(wd * 2.0, wd * 0.5, a), 0.7 * smoothstep(wd * 3.4, wd, b) * nearK) * min(1.0, 0.02 / wd);
                float dust = smoothstep(0.60, 0.82, vnoise(w * vec2(0.05, 0.11) + 7.0) * 0.75 + vnoise(w * 0.5) * 0.25); ice = 1.0 - dust;
                c = mix(mix(vec3(0.16, 0.33, 0.42), vec3(0.30, 0.52, 0.60), vnoise(w * 0.09 + 3.0)), vec3(0.80, 0.92, 0.98), crack * 0.8); c = mix(c, vec3(0.93, 0.96, 1.0), dust); slope = (vec2(vnoise(w * 1.3), vnoise(w * 1.3 + 17.0)) - 0.5) * 0.10 * nearK;
            } else if (layer != PACKED) { vec3 dr = drifts(w); slope = dr.yz * 0.36 * (0.25 + 0.75 * nearK) * smoothstep(420.0, 60.0, dist); tone = (dr.x - 1.05) * 0.10; }
            n = normalize(n - vec3(slope.x, 0.0, slope.y));
            c *= vec3(0.885, 0.90, 0.925) * (1.0 + tone);
            // where it's too steep to hold snow the rock comes through, in ragged bands
            float bare = smoothstep(0.20, 0.27, 1.0 - nrm.y + (vnoise(w * 0.42) - 0.5) * 0.16 + (vnoise(w * 1.9) - 0.5) * 0.07);
            if (bare > 0.0) { float y = rel.y + pc.cam.y; c = mix(c, mix(vec3(0.23, 0.22, 0.25), vec3(0.44, 0.41, 0.41), vnoise(vec2(y * 1.3, (w.x + w.y) * 0.22)) * 0.7 + 0.3 * vnoise(w * 3.1)) * vec3(pc.extra.y, 1.0, pc.extra.w), bare); snowy = 1.0 - bare; }
            if (dist > 200.0) c *= mix(1.0, 0.45 + 1.1 * vnoise(w * 0.21), clamp(1.0 - col.g, 0.0, 1.0));   // far woods are ragged, not a flat tint
        } else if (kind == 0u && (layer == ROCK || layer == BARK)) {   // snow settles on whatever faces up
            float s = smoothstep(0.52, 0.64, n.y + (vnoise((w + rel.y + pc.cam.y) * 2.3) - 0.5) * 0.42); c = mix(c, vec3(0.90, 0.92, 0.96), s); snowy = s;
        } else if (kind == 3u) {   // the underside of a bough is dark and has no snow on it
            if (dot(n, dir) > 0.10) { c = min(c, vec3(0.16, 0.24, 0.20)) * 0.6; vis *= 0.4; }
        }
        // the clouds' shadows slide over the slope
        float cs = 1.0; if (kind != 1u && g.keyCol.w > 0.01) cs = 1.0 - 0.52 * g.keyCol.w * smoothstep(0.50, 0.74, vnoise(w * 0.0065 + vec2(g.misc.x * 0.020, g.misc.x * 0.008)) * 0.72 + vnoise(w * 0.021 + g.misc.x * 0.026) * 0.28) * (1.0 - g.amb.w);
        if (kind == 1u) L = (g.amb.rgb * 0.92 + g.keyCol.rgb * 0.45 + g.aur.rgb) / vec3(0.739, 0.785, 0.897);
        else {
            float wave = 0.75 + 0.25 * sin(g.misc.x * 0.6 + w.x * 0.03 + w.y * 0.021), ndl = dot(n, g.key.xyz);
            if (kind == 3u) ndl = ndl * 0.65 + 0.35;   // light gets in among the needles
            if (kind == 5u && (layer == CLOTH || layer == PUFF || layer == FUR)) ndl = ndl * 0.80 + 0.20;   // and wraps round soft things
            L = g.amb.rgb * (0.55 + 0.45 * (0.5 + 0.5 * n.y)) * (kind == 3u ? 0.55 + 0.45 * col.a : 1.0) + g.keyCol.rgb * max(ndl, 0.0) * vis * cs + g.aur.rgb * (0.35 + 0.65 * max(n.y, 0.0)) * wave;
            if (kind == 5u) L += g.keyCol.rgb * (0.20 * max(0.35 - n.y, 0.0) * (0.4 + 0.6 * vis) * cs);   // the snow throws light back up at them
        }
        for (int i = 0; i < int(g.misc.z); i++) {
            vec3 v = g.lp[i].xyz - rel; float r = g.lp[i].w, d2 = dot(v, v); if (d2 > r * r) continue;
            float d = sqrt(d2), a = 1.0 - d / r; L += g.lc[i].rgb * (a * a * (kind == 1u ? 0.7 : 0.35 + 0.65 * max(dot(n, v / max(d, 1e-3)), 0.0)));
        }
        // the lamp on your helmet
        float cone = smoothstep(0.80, 0.975, dot(dir, g.camF.xyz)), reach = 1.0 / (1.0 + dist * dist / 900.0);
        L += vec3(1.0, 0.93, 0.80) * g.aur.w * cone * reach * smoothstep(0.7, 3.0, dist) * (kind == 1u ? 0.5 : 0.45 + 0.55 * abs(dot(n, dir)));
        vec3 bare = c; c *= L * (1.0 + 0.12 * snowy);
        if (kind == 5u) {
            vec3 m = sheen(layer); float rim = pow(1.0 - clamp(dot(n, -dir), 0.0, 1.0), 4.0);
            if (m.x > 0.0) {
                float worn = 0.35 + 0.95 * tx.g; vec3 r = reflect(dir, n), hv = normalize(g.key.xyz - dir), snow = g.amb.rgb * 0.80 + g.keyCol.rgb * 0.45 * (0.4 + 0.6 * vis);
                vec3 e = mix(snow, hazeCol(normalize(vec3(r.x, max(r.y, 0.02), r.z))), smoothstep(-0.12, 0.12, r.y)); if (layer == METAL) e *= 0.35 + 0.65 * bare / max(max(bare.r, max(bare.g, bare.b)), 0.02);   // (gold mirrors gold)
                c = c * (1.0 - m.z * 0.45) + e * (m.z * worn * (0.32 + 0.68 * rim)) + g.keyCol.rgb * (m.x * worn * pow(max(dot(n, hv), 0.0), m.y) * vis * cs);
            } else c += (g.amb.rgb * 0.35 + g.keyCol.rgb * 0.20 * vis) * bare * rim;   // light catching the fluff at the edges
            c = soft(c, 0.70, 0.28);
        }
        if (kind == 4u) {
            // looking towards a low sun, snow shines
            vec3 hv = normalize(g.key.xyz - dir); c += g.keyCol.rgb * (0.30 * pow(max(dot(n, hv), 0.0), 22.0) * vis * cs * snowy);
            if (ice > 0.0) { vec3 r = reflect(dir, n); float fr = 0.10 + 0.75 * pow(1.0 - clamp(dot(n, -dir), 0.0, 1.0), 4.0); c = mix(c, hazeCol(normalize(vec3(r.x, max(r.y, 0.03), r.z))), fr * ice) + g.keyCol.rgb * (1.4 * pow(max(dot(n, hv), 0.0), 160.0) * vis * cs * ice); }   // it mirrors the sky
            c = soft(c, 0.66, 0.33);
            // and it glitters where the light catches it
            if (dist < 45.0) { vec3 q = floor((rel + pc.cam.xyz) * 14.0); float s = hash12(q.xz + floor(dot(dir, vec3(31.0, 17.0, 23.0)))); if (s > 0.9955) { float k = (1.0 - dist / 45.0) * vis * snowy; c += g.keyCol.rgb * k * 1.1 + g.aur.rgb * k; } }
        }
    }
    vec3 fc = hazeCol(dir) + g.sunCol.rgb * 0.22 * exp(-acos(clamp(dot(dir, g.sun.xyz), -1.0, 1.0)) * 4.5) * smoothstep(-3.0, 0.5, g.sun.w); fc = veil(fc, 1.12 - 0.45 * max(dir.y, 0.0));
    float d = dist * pc.fog.w, f = (1.0 - exp(-d * d)) * fogA;
    c = mix(c, fc, f); c += (hash12(gl_FragCoord.xy + fract(g.misc.x) * 61.0) - 0.5) / 220.0;
    o = vec4(clamp(c, 0.0, 1.0), glow * (1.0 - f * 0.5));
}

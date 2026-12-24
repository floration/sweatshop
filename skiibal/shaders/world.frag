#version 450
#extension GL_GOOGLE_include_directive : enable
// Texture x surface colour x light, then fog towards whatever the sky is doing in that direction.
// Kinds: 0 lit, 1 plain (billboards: the light around it, no direction), 2 glowing (shines by itself, colour / 3),
//        3 fir boughs (cut out by the texture's alpha; alpha = how much sun gets in), 4 snow (alpha = how much of the sun reaches it).
//        For 0..2 alpha scales the fog.
//        5 people and what they carry (alpha = how much of the sun reaches them): the layer says what it's made of.
//        7 molten lava (uv in metres across and along; red = how fast it runs, green = 1 at its edges, alpha = how hot it still is).
//        6 glacier ice (uv in metres; alpha = how much daylight comes through it). 8 is added to any of them inside an ice cave.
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

// glacier ice is scooped into shallow bowls by the wind, with sharp ridges between them
float scoops(vec2 p) { return abs(vnoise(p) * 2.0 - 1.0) * 0.62 + abs(vnoise(p * 2.3 + 7.0) * 2.0 - 1.0) * 0.26 + vnoise(p * 0.31 + 3.0) * 0.5; }

void main() {
    // kinds with 8 added are inside an ice cave: daylight only comes in at its two ends and through the thin roof of its hall
    uint kind = lk.y & 7u, layer = lk.x; bool cave = lk.y >= 8u; float dist = length(rel); vec3 dir = rel / max(dist, 1e-4);
    float open = 1.0, hall = 0.0; vec3 ambL = g.amb.rgb, keyL = g.keyCol.rgb, aurL = g.aur.rgb, deep = vec3(0.0);
    float heat = 0.0, em = 0.0;   // heat: this cave is made of basalt with lava in it. em: a crack with the glow showing through
    if (cave || kind == 6u) {
        vec4 cv = g.cave[0]; float cd = 1e6, hh = 0.0; for (int i = 0; i < 4; i++) { float d = abs(rel.z - g.cave[i].z); if (g.cave[i].w > 0.0 && d < cd) { cd = d; cv = g.cave[i]; hh = g.heat[i]; } }
        heat = hh < 0.0 ? 1.0 : hh > 0.0 ? 1.0 - smoothstep(0.80, 1.0, cd / hh) : 0.0;
      if (cave) {
        float hz = (rel.z - cv.z) / max(cv.w, 1.0); open = exp(-max(min(rel.z - cv.x, cv.y - rel.z) - 1.0, 0.0) / 11.0); hall = exp(-hz * hz);
        vec3 through = (g.amb.rgb + g.keyCol.rgb * 0.8) * vec3(0.42, 0.80, 1.0); deep = through * 0.17 + vec3(0.014, 0.028, 0.044);
        deep = mix(deep, vec3(0.120, 0.046, 0.026), heat);
        ambL = mix(deep * 1.25 + through * 0.50 * hall * (1.0 - heat) + vec3(0.34, 0.165, 0.105) * heat, ambL, open); keyL *= open * open; aurL *= open;
      }
    }
    vec4 tx = texture(tex, vec3(uv, float(layer))); if (tx.a < 0.5) discard;
    vec3 c = tx.rgb * col.rgb; float glow = 0.0, fogA = kind >= 3u ? 1.0 : col.a;
    if (kind == 2u) {
        c *= 3.0; float m = max(c.r, max(c.g, c.b)); glow = clamp(m - 0.55, 0.0, 1.0) * mix(0.35, 0.85, g.amb.w); fogA *= 0.55;   // lights carry through the haze
    } else if (kind == 7u && layer == PUFF) {   // smoke and steam: a ragged cloud on a card, thinning out in a dither, lit by whatever burns under it
        float id = floor(uv.x / 4.0 + 0.5); vec2 q = vec2(uv.x - id * 4.0, uv.y), s = vec2(id * 7.3, id * 3.1 - g.misc.x * 0.55); float r = length(q), n = vnoise(q * 1.7 + s) * 0.65 + vnoise(q * 3.9 + s * 1.7) * 0.35;
        uvec2 px = uvec2(gl_FragCoord.xy) & 3u; uint b = px.x ^ px.y; float by = (float(((b & 1u) << 3) | ((px.y & 1u) << 2) | (b & 2u) | ((px.y & 2u) >> 1)) + 0.5) / 16.0;
        if (clamp((1.0 - r) * 3.4 + (n - 0.62) * 4.0, 0.0, 1.0) * col.a < by) discard;
        vec3 L = ambL + keyL * (0.30 + 0.35 * clamp(n * 2.0 - 0.5, 0.0, 1.0)); for (int i = 0; i < int(g.misc.z); i++) { float d = length(g.lp[i].xyz - rel), a = 1.0 - d / g.lp[i].w; if (a > 0.0) L += g.lc[i].rgb * (a * a * 0.55); }
        c = soft(col.rgb * (0.72 + 0.5 * n) * L, 0.75, 0.25); fogA = 1.0;
    } else if (kind == 7u) {   // molten rock: dark plates of crust adrift on it, the heat in the cracks between them, running hotter down the middle
        float run = g.misc.x * (0.25 + 2.6 * col.r) * step(0.02, col.r); vec2 q = vec2(uv.x, uv.y - run) * vec2(0.95, 0.62) + (col.r < 0.02 ? vec2(sin(g.misc.x * 0.21), cos(g.misc.x * 0.17)) * 0.5 : vec2(0.0)); q += (vec2(vnoise(q * 0.9 + 3.0), vnoise(q * 0.9 + 23.0)) - 0.5) * 1.3;
        float a = abs(vnoise(q * 1.5) * 2.0 - 1.0), b = abs(vnoise(q * 3.3 + 9.0) * 2.0 - 1.0), far = smoothstep(25.0, 110.0, dist), crack = mix(1.0 - smoothstep(0.03, 0.55, min(a, b * 1.35)), 0.55, far * 0.7), pulse = 0.88 + 0.12 * sin(g.misc.x * 2.1 + q.x * 2.0 + q.y);
        float T = col.a * pulse * clamp(0.30 + 0.85 * crack + 0.22 * (1.0 - col.g), 0.0, 1.25); c = mix(vec3(0.045, 0.032, 0.032), vec3(0.62, 0.060, 0.012), smoothstep(0.08, 0.38, T)); c = mix(c, vec3(1.0, 0.36, 0.035), smoothstep(0.34, 0.72, T)); c = mix(c, vec3(1.0, 0.84, 0.36), smoothstep(0.80, 1.18, T));
        c += vec3(0.05) * ambL * (1.0 - smoothstep(0.1, 0.4, T)); glow = smoothstep(0.28, 1.0, T) * 0.75; fogA = 0.6;
    } else {
        vec3 n = normalize(nrm + vec3(0.0, 1e-4, 0.0)), L; vec2 w = rel.xz + pc.cam.xz + pc.extra.xz; float vis = kind >= 3u ? col.a : 1.0, ice = 0.0, snowy = kind == 4u ? 1.0 : 0.0; vec3 spark = vec3(0.0);
        if (kind == 6u) {   // glacier ice: blue where it's deep, pale along the ridges, with old bubbles, cracks and bands of grit in it
            vis = 1.0; float nearK = 1.0 / (1.0 + dist * dist / 1600.0); vec2 q = uv * vec2(0.42, 0.30), e = vec2(0.12, 0.0);
            float h = scoops(q), ha = scoops(q + e.xy), hb = scoops(q + e.yx); vec3 t = normalize(abs(n.z) < 0.9 ? vec3(0.0, 0.0, 1.0) - n * n.z : vec3(1.0, 0.0, 0.0) - n * n.x), b = cross(t, n);
            float wd = 0.012 + dist * 0.0008, crack = smoothstep(wd * 2.2, wd * 0.4, abs(vnoise(uv * vec2(0.23, 0.11) + 11.0) - 0.5)) * min(1.0, 0.03 / wd), grit = smoothstep(0.60, 0.80, vnoise(vec2(uv.x * 1.25 + vnoise(uv * 0.2) * 1.5, uv.y * 0.045)));
            c = mix(vec3(0.10, 0.36, 0.52), vec3(0.62, 0.88, 0.97), smoothstep(0.25, 1.05, h + 0.35 * (vnoise(uv * 3.1) - 0.5) * nearK)) * col.rgb; c = mix(c, vec3(0.82, 0.95, 1.0), crack * 0.55); c = mix(c, vec3(0.13, 0.17, 0.20), grit * 0.42);
            n = normalize(n + (b * (ha - h) + t * (hb - h)) / 0.12 * 0.34 * nearK); ice = 1.0 - heat;
            if (heat > 0.0) {   // or basalt, black and rough, split by glowing cracks
                vec3 r = mix(vec3(0.050, 0.044, 0.048), vec3(0.235, 0.185, 0.170), smoothstep(0.25, 1.05, h + 0.45 * (vnoise(uv * 3.1) - 0.5) * nearK)) * col.rgb; c = mix(c, r * (1.0 - 0.45 * grit), heat);
                float w2 = 0.020 + dist * 0.0007, v1 = abs(vnoise(uv * vec2(0.23, 0.15) + 11.0) - 0.5), v2 = abs(vnoise(uv * vec2(0.61, 0.47) + 31.0) - 0.5), live = smoothstep(0.42, 0.68, vnoise(uv * 0.075 + vec2(4.0, g.misc.x * 0.03)));
                em = heat * live * max(smoothstep(w2 * 2.6, w2 * 0.4, v1), 0.75 * smoothstep(w2 * 2.4, w2 * 0.5, v2)) * (0.75 + 0.25 * sin(g.misc.x * 1.7 + uv.x * 0.4 + uv.y * 0.3)); }
        }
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
            { float ash = heat * (1.0 - open); if (ash > 0.0) { c = mix(c, (snowy > 0.5 ? c * vec3(0.33, 0.275, 0.27) : vec3(0.11, 0.092, 0.09) * (0.7 + 0.8 * vnoise(w * 0.8))) * (0.85 + 0.3 * vnoise(w * 2.3)), ash); snowy *= 1.0 - ash; ice *= 1.0 - ash; } }   // in a lava cave you ski on ash
            // where it's too steep to hold snow the rock comes through, in ragged bands
            float bare = smoothstep(0.20, 0.27, 1.0 - nrm.y + (vnoise(w * 0.42) - 0.5) * 0.16 + (vnoise(w * 1.9) - 0.5) * 0.07); if (cave) bare = 0.0;
            if (bare > 0.0) { float y = rel.y + pc.cam.y; c = mix(c, mix(vec3(0.23, 0.22, 0.25), vec3(0.44, 0.41, 0.41), vnoise(vec2(y * 1.3, (w.x + w.y) * 0.22)) * 0.7 + 0.3 * vnoise(w * 3.1)) * vec3(pc.extra.y, 1.0, pc.extra.w), bare); snowy = 1.0 - bare; }
            if (dist > 200.0) c *= mix(1.0, 0.45 + 1.1 * vnoise(w * 0.21), clamp(1.0 - col.g, 0.0, 1.0));   // far woods are ragged, not a flat tint
        } else if (kind == 0u && (layer == ROCK || layer == BARK)) {   // snow settles on whatever faces up
            float s = smoothstep(0.52, 0.64, n.y + (vnoise((w + rel.y + pc.cam.y) * 2.3) - 0.5) * 0.42); c = mix(c, vec3(0.90, 0.92, 0.96), s); snowy = s;
        } else if (kind == 3u) {   // the underside of a bough is dark and has no snow on it
            if (dot(n, dir) > 0.10) { c = min(c, vec3(0.16, 0.24, 0.20)) * 0.6; vis *= 0.4; }
        }
        // the clouds' shadows slide over the slope
        float cs = 1.0; if (kind != 1u && g.keyCol.w > 0.01) cs = 1.0 - 0.52 * g.keyCol.w * smoothstep(0.50, 0.74, vnoise(w * 0.0065 + vec2(g.misc.x * 0.020, g.misc.x * 0.008)) * 0.72 + vnoise(w * 0.021 + g.misc.x * 0.026) * 0.28) * (1.0 - g.amb.w);
        if (kind == 1u) L = (ambL * 0.92 + keyL * 0.45 + aurL) / vec3(0.739, 0.785, 0.897);
        else {
            float wave = 0.75 + 0.25 * sin(g.misc.x * 0.6 + w.x * 0.03 + w.y * 0.021), ndl = dot(n, g.key.xyz);
            if (kind == 3u) ndl = ndl * 0.65 + 0.35;   // light gets in among the needles
            if (kind == 5u && (layer == CLOTH || layer == PUFF || layer == FUR)) ndl = ndl * 0.80 + 0.20;   // and wraps round soft things
            L = ambL * (0.55 + 0.45 * (0.5 + 0.5 * n.y)) * (kind == 3u ? 0.55 + 0.45 * col.a : 1.0) + keyL * max(ndl, 0.0) * vis * cs + aurL * (0.35 + 0.65 * max(n.y, 0.0)) * wave;
            if (kind == 6u) L += (g.amb.rgb * 0.9 + g.keyCol.rgb * 0.9 + g.aur.rgb) * vec3(0.50, 0.86, 1.0) * (col.a * (1.0 - heat));   // the day, coming through it
            if (heat > 0.0 && kind != 5u) L += vec3(0.62, 0.30, 0.18) * (heat * (1.0 - open) * (kind == 6u ? 1.5 : 0.8) * (0.75 - 0.25 * n.y));   // lava lights a cave from the floor up
            if (kind == 5u && cave) L += (deep * 0.8 + mix(vec3(0.10, 0.13, 0.17), vec3(0.20, 0.115, 0.075), heat)) * (0.7 + 0.3 * n.y) * (1.0 - open);   // the glow of the ice all round, so nobody is a black cutout
            if (kind == 5u) L += keyL * (0.20 * max(0.35 - n.y, 0.0) * (0.4 + 0.6 * vis) * cs);   // the snow throws light back up at them
        }
        for (int i = 0; i < int(g.misc.z); i++) {
            vec3 v = g.lp[i].xyz - rel; float r = g.lp[i].w, d2 = dot(v, v); if (d2 > r * r) continue;
            float d = sqrt(d2), a = 1.0 - d / r; L += g.lc[i].rgb * (a * a * (kind == 1u ? 0.7 : 0.35 + 0.65 * max(dot(n, v / max(d, 1e-3)), 0.0)));
            if (ice > 0.0) spark += g.lc[i].rgb * (a * pow(max(dot(n, normalize(v / max(d, 1e-3) - dir)), 0.0), 38.0));   // wet ice glints at every lamp
        }
        // the lamp on your helmet
        float cone = smoothstep(0.80, 0.975, dot(dir, g.camF.xyz)), reach = 1.0 / (1.0 + dist * dist / 900.0);
        L += vec3(1.0, 0.93, 0.80) * g.aur.w * cone * reach * smoothstep(0.7, 3.0, dist) * (kind == 1u ? 0.5 : 0.45 + 0.55 * abs(dot(n, dir)));
        vec3 bare = c; c *= L * (1.0 + 0.12 * snowy);
        if (kind == 5u) {
            vec3 m = sheen(layer); float rim = pow(1.0 - clamp(dot(n, -dir), 0.0, 1.0), 4.0);
            if (m.x > 0.0) {
                float worn = 0.35 + 0.95 * tx.g; vec3 r = reflect(dir, n), hv = normalize(g.key.xyz - dir), snow = ambL * 0.80 + keyL * 0.45 * (0.4 + 0.6 * vis);
                vec3 e = mix(snow, mix(ambL * vec3(0.6, 0.9, 1.0), hazeCol(normalize(vec3(r.x, max(r.y, 0.02), r.z))), open), smoothstep(-0.12, 0.12, r.y)); if (layer == METAL) e *= 0.35 + 0.65 * bare / max(max(bare.r, max(bare.g, bare.b)), 0.02);   // (gold mirrors gold)
                c = c * (1.0 - m.z * 0.45) + e * (m.z * worn * (0.32 + 0.68 * rim)) + keyL * (m.x * worn * pow(max(dot(n, hv), 0.0), m.y) * vis * cs);
            } else c += (ambL * 0.35 + keyL * 0.20 * vis) * bare * rim;   // light catching the fluff at the edges
            c = soft(c, 0.70, 0.28);
        }
        if (kind == 6u) {
            float fr = pow(1.0 - clamp(abs(dot(n, -dir)), 0.0, 1.0), 3.5); vec3 hv = normalize(g.key.xyz - dir); c += mix(ambL * vec3(0.55, 0.9, 1.0), hazeCol(vec3(dir.x, 0.15, dir.z)), open) * fr * (0.45 - 0.33 * heat);
            c += (spark * 0.75 + keyL * (0.6 * pow(max(dot(n, hv), 0.0), 60.0)) + vec3(0.85, 0.95, 1.0) * g.aur.w * cone * reach * 0.55 * pow(max(dot(n, -dir), 0.0), 26.0)) * (1.0 - 0.85 * heat); c = soft(c, 0.70, 0.28);
            if (em > 0.0) { c = mix(c, mix(vec3(0.80, 0.12, 0.02), vec3(1.0, 0.62, 0.16), em), smoothstep(0.05, 0.55, em)); glow = em * 0.7; }
        }
        if (kind == 4u) {
            // looking towards a low sun, snow shines
            vec3 hv = normalize(g.key.xyz - dir); c += keyL * (0.30 * pow(max(dot(n, hv), 0.0), 22.0) * vis * cs * snowy);
            if (ice > 0.0) { vec3 r = reflect(dir, n); float fr = 0.10 + 0.75 * pow(1.0 - clamp(dot(n, -dir), 0.0, 1.0), 4.0); c = mix(c, mix(ambL * vec3(0.5, 0.85, 1.0), hazeCol(normalize(vec3(r.x, max(r.y, 0.03), r.z))), open), fr * ice) + spark * ice * 0.8 + keyL * (1.4 * pow(max(dot(n, hv), 0.0), 160.0) * vis * cs * ice); }   // it mirrors the sky
            c = soft(c, 0.66, 0.33);
            // and it glitters where the light catches it
            if (dist < 45.0) { vec3 q = floor((rel + pc.cam.xyz) * 14.0); float s = hash12(q.xz + floor(dot(dir, vec3(31.0, 17.0, 23.0)))); if (s > 0.9955) { float k = (1.0 - dist / 45.0) * vis * snowy; c += keyL * k * 1.1 + aurL * k; } }
        }
    }
    vec3 fc = hazeCol(dir) + g.sunCol.rgb * 0.22 * exp(-acos(clamp(dot(dir, g.sun.xyz), -1.0, 1.0)) * 4.5) * smoothstep(-3.0, 0.5, g.sun.w); fc = veil(fc, 1.12 - 0.45 * max(dir.y, 0.0));
    fc = mix(deep, fc, open);   // (the air in a cave is as dark as the cave)
    float d = dist * pc.fog.w, f = (1.0 - exp(-d * d)) * fogA;
    c = mix(c, fc, f); c += (hash12(gl_FragCoord.xy + fract(g.misc.x) * 61.0) - 0.5) / 220.0;
    o = vec4(clamp(c, 0.0, 1.0), glow * (1.0 - f * 0.5));
}

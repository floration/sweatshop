#version 450
#extension GL_GOOGLE_include_directive : enable
// The sky behind everything. The air, the Milky Way and the stars are UniverseBox's; on top of them go the sun's disc, the
// moon, the clouds, the northern lights and the odd shooting star. Alpha is how much a pixel glows (see bloom.frag).
#include "sky.glsl"
layout(set = 0, binding = 4) uniform sampler2D stars;
layout(set = 0, binding = 5) uniform sampler2DArray pan;
layout(location = 0) in vec2 uv;
layout(location = 0) out vec4 o;

float fbm(vec2 p, int n) { float s = 0.0, a = 0.5; for (int i = 0; i < n; i++) { s += vnoise(p) * a; a *= 0.5; p = mat2(1.6, 1.2, -1.2, 1.6) * p + 7.3; } return s; }

// Curtains of light hanging from about 100 km up: march up through thin sheets, each a bright winding line seen from below.
// Green at the hem where the air is thickest, violet and red towards the top.
vec3 aurora(vec3 d, float t) {
    if (d.y < 0.03) return vec3(0.0);
    vec3 acc = vec3(0.0); const int N = 32; float j = hash12(gl_FragCoord.xy);
    for (int i = 0; i < N; i++) {
        float k = (float(i) + j) / float(N), h = 1.0 + 1.25 * k;                  // height, hem = 1
        vec2 p = d.xz * h / (d.y + 0.10); p.y -= 1.4;                             // they hang to the north, over the way down
        vec2 w = p * 0.55 + vec2(t * 0.020, -t * 0.012);
        float bend = (fbm(w, 3) - 0.45) * 3.4, y = p.y * 0.85 + bend;
        float cell = fract(y * 0.62 + 0.5) - 0.5;                                 // winding lines, one after another
        float line = exp(-cell * cell * 380.0) + 0.22 * exp(-cell * cell * 40.0);
        float rays = 0.25 + 1.25 * vnoise(vec2(p.x * 7.0 + bend * 2.0 + t * 0.35, floor(y * 0.62 + 0.5) * 9.0 + t * 0.10));   // vertical rays running along them
        float patchy = 0.12 + 0.88 * smoothstep(0.20, 0.50, fbm(p * 0.33 + vec2(-t * 0.016, 4.0), 2));
        float fade = exp(-k * 2.6) * smoothstep(0.0, 0.06, k + 0.02);
        vec3 c = mix(vec3(0.10, 1.0, 0.42), vec3(0.20, 0.55, 0.95), smoothstep(0.10, 0.45, k)); c = mix(c, vec3(0.75, 0.18, 0.80), smoothstep(0.35, 0.90, k));
        acc += c * line * rays * patchy * fade;
    }
    return acc * (13.0 / float(N)) * smoothstep(0.03, 0.22, d.y);
}

// The mountains on the horizon (src/ranges.cpp surveyed them: what each pixel is, not what it looks like), lit for right now.
const float PAN_LO = -26.0, PAN_HI = 24.0;
vec4 ranges(vec3 d, float t, out float glow) {
    glow = 0.0; float el = degrees(asin(clamp(d.y, -1.0, 1.0))), v = (el - PAN_LO) / (PAN_HI - PAN_LO); if (v > 0.997 || g.misc.w <= 0.0) return vec4(0.0);
    vec2 q = vec2(atan(d.x, d.z) / (2.0 * PI) + 0.5, max(v, 0.001)); vec4 B = textureLod(pan, vec3(q, 1.0), 0.0); if (B.a < 0.02) return vec4(0.0);
    vec4 A = textureLod(pan, vec3(q, 0.0), 0.0), C = textureLod(pan, vec3(q, 2.0), 0.0);
    vec3 n = normalize(A.xyz * 2.0 - 1.0); float s = g.sun.w, alt = B.y, open = B.z;
    vec3 rock = mix(vec3(0.20, 0.20, 0.235), vec3(0.42, 0.39, 0.40), C.z), alb = mix(rock, vec3(0.90, 0.93, 0.98), smoothstep(0.30, 0.70, A.w));
    alb = mix(alb, mix(vec3(0.045, 0.085, 0.080), vec3(0.17, 0.24, 0.22), C.z), C.y);
    // a low sun only reaches the tops; the valley is already (or still) in shadow
    float lit = s < -1.2 ? 1.0 : smoothstep(-0.07, 0.10, alt - (0.40 - s * 0.055)), ndl = max(dot(n, g.key.xyz), 0.0);
    vec3 L = g.amb.rgb * (0.30 + 0.70 * open) * (0.62 + 0.38 * n.y) + g.keyCol.rgb * (ndl * 1.35 * lit * (0.55 + 0.45 * open)) + g.aur.rgb * 0.8;
    vec3 c = alb * L; vec2 dh = normalize(d.xz), sh = normalize(g.sun.xz);
    c += alb * vec3(0.62, 0.24, 0.22) * (smoothstep(0.30, 0.62, alt) * exp(-(s + 0.5) * (s + 0.5) / 9.0) * (0.55 - 0.45 * dot(dh, sh)) * (0.4 + 0.6 * open));   // alpenglow
    float up = smoothstep(-3.0, 0.5, s);
    if (C.w > 0.01) {   // the lake: dark ice that holds the sky
        vec3 r = normalize(vec3(d.x, max(-d.y, 0.03), d.z)); vec3 lc = soft(skyLut(r, 0.02), 0.45, 0.45) * 0.80 + g.sunCol.rgb * (0.55 * exp(-acos(clamp(dot(r, g.sun.xyz), -1.0, 1.0)) * 7.0) * up) + g.aur.rgb * 0.5;
        c = mix(c, lc, C.w * (0.60 + 0.25 * vnoise(vec2(q.x * 900.0, v * 420.0))));
    }
    vec3 hz = mix(hazeCol(d), skyLut(vec3(dh.x, 0.07, dh.y), 0.07), 0.40) + g.sunCol.rgb * (0.24 * exp(-acos(clamp(dot(d, g.sun.xyz), -1.0, 1.0)) * 4.5) * up); hz = soft(hz, 0.45, 0.45);
    // banks of mist lie in the valley and creep along it
    float mist = smoothstep(0.17, 0.05, alt) * smoothstep(0.42, 0.68, fbm(vec2(q.x * 46.0 + t * 0.012, v * 17.0 - t * 0.004), 4)) * 0.80, bot = smoothstep(-9.0, -22.0, el);
    c = mix(c, hz, 1.0 - (1.0 - B.x) * (1.0 - mist) * (1.0 - bot));
    float on = C.x * smoothstep(-0.5, -5.0, s) * (1.0 - bot); c += vec3(1.0, 0.66, 0.30) * on; glow = on * 0.7;
    return vec4(c, smoothstep(0.05, 0.95, B.a) * g.misc.w);
}

void main() {
    vec2 n = uv * 2.0 - 1.0; float t = g.misc.x;
    vec3 d = normalize(g.camF.xyz + g.camR.xyz * (n.x * g.camR.w) - g.camU.xyz * (n.y * g.camU.w));
    float air = max(g.key.w, g.camF.w), vk = 1.12 - 0.45 * max(d.y, 0.0), clear = 1.0 - min(1.0, air);
    float rg; vec4 mt = ranges(d, t, rg); if (mt.a > 0.996) { rg *= clear; o = vec4(clamp(veil(mt.rgb, vk) +(hash12(gl_FragCoord.xy + fract(t) * 61.0) - 0.5) / 160.0, 0.0, 1.0), clamp(rg, 0.0, 1.0)); return; }
    // the best colours sit in the last few degrees over the horizon, which is where the mountains are: stretch the low sky up over
    // the peaks (daynight.h lifts the sun to match)
    float el = asin(clamp(d.y, -1.0, 1.0)), x = max(el, 0.0) / (PI * 0.5), we = max(el, 0.0) * (0.42 + 0.58 * x);
    vec3 c = skyLut(vec3(normalize(d.xz + vec2(1e-5, 0.0)) * cos(we), sin(we)).xzy, 0.0); float glow = 0.0, night = g.amb.w;
    c = soft(c, 0.45, mix(0.50, 0.22, night));
    c = mix(hazeCol(d), c, smoothstep(-0.02, 0.05, d.y));

    // the stars turn about the pole, high in the north
    vec3 behind = vec3(0.0);
    if (g.night.w > 0.01 && d.y > 0.0) {
        vec3 ax = vec3(0.0, 0.906, 0.423); float a = g.misc.y; vec3 s = d * cos(a) + cross(ax, d) * sin(a) + ax * dot(ax, d) * (1.0 - cos(a));
        vec2 su = vec2(atan(s.x, -s.z) / (2.0 * PI) + 0.5, acos(clamp(s.y, -1.0, 1.0)) / PI);
        vec3 st = textureLod(stars, su, 0.0).rgb; float l = max(st.r, max(st.g, st.b));
        float tw = 1.0 - smoothstep(0.45, 0.8, l) * 0.45 * (0.5 + 0.5 * sin(t * 7.0 + hash12(floor(su * vec2(900.0, 450.0))) * 90.0));   // the bright ones twinkle
        behind = st * tw * g.night.w * smoothstep(0.0, 0.16, d.y); glow = smoothstep(0.55, 1.0, l) * 0.5 * g.night.w;
    }
    // a shooting star every so often
    { float k = floor(t / 5.0), f = fract(t / 5.0) * 5.0; if (night > 0.6 && f < 0.7 && hash12(vec2(k, 3.0)) > 0.35) {
        float a = (hash12(vec2(k, 5.0)) - 0.5) * 2.0; vec3 p0 = normalize(vec3(sin(a), 0.45 + 0.5 * hash12(vec2(k, 7.0)), cos(a))), dir = normalize(vec3(hash12(vec2(k, 9.0)) - 0.5, -0.45, 0.1));
        vec3 h = normalize(p0 + dir * f * 0.75), tl = normalize(p0 + dir * max(0.0, f * 0.75 - 0.16)), ab = h - tl; float q = clamp(dot(d - tl, ab) / max(dot(ab, ab), 1e-6), 0.0, 1.0);
        float m = smoothstep(0.0035, 0.0010, length(d - tl - ab * q)) * q * (1.0 - f / 0.7); behind += vec3(0.85, 0.95, 1.0) * m; glow = max(glow, m); } }

    // the moon: three quarters lit, with its seas
    float cm = dot(d, g.moon.xyz);
    if (g.moon.w > 0.01) {
        const float R = 0.036; vec3 mr = normalize(cross(vec3(0, 1, 0), g.moon.xyz)), mu = cross(g.moon.xyz, mr); vec2 q = vec2(dot(d, mr), dot(d, mu)) / R; float r = length(q);
        behind += vec3(0.42, 0.52, 0.75) * (0.30 * exp(-acos(clamp(cm, -1.0, 1.0)) * 11.0)) * g.moon.w;
        if (cm > 0.0 && r < 1.0) {
            vec3 nn = vec3(q, sqrt(1.0 - r * r)); float lit = smoothstep(-0.05, 0.35, dot(nn, normalize(vec3(0.75, 0.25, 0.62))));
            float sea = smoothstep(0.42, 0.62, fbm(q * 1.7 + 3.0, 3)), pit = vnoise(q * 9.0);
            vec3 mc = mix(vec3(0.97, 0.96, 0.90), vec3(0.62, 0.65, 0.72), sea * 0.8) * (0.90 + 0.10 * pit);
            behind = mix(behind, mc * lit + c * 0.4, smoothstep(1.0, 0.94, r) * g.moon.w); glow = max(glow * step(1.0, r), lit * 0.55 * g.moon.w);
        }
    }
    vec3 au = vec3(0.0); if (g.sunCol.w > 0.01) { au = soft(aurora(d, t) * g.sunCol.w, 0.30, 0.50); behind += au; glow = max(glow, min(0.45, dot(au, vec3(0.33)) * 0.8)); }

    // the sun
    float cs = dot(d, g.sun.xyz), ang = acos(clamp(cs, -1.0, 1.0)), up = smoothstep(-3.0, 0.5, g.sun.w);
    float disc = smoothstep(0.038, 0.034, ang), high = smoothstep(2.0, 12.0, g.sun.w);   // the glare spreads wide only when it is low
    vec3 halo = g.sunCol.rgb * (mix(0.55, 0.30, high) * exp(-ang * mix(16.0, 24.0, high)) + mix(0.22, 0.12, high) * exp(-ang * 4.5)) * up;
    behind += halo + mix(g.sunCol.rgb, vec3(1.0, 0.98, 0.92), 0.55) * disc * up; glow = max(glow, (disc * mix(1.0, 0.7, high) + mix(0.65, 0.18, high) * exp(-ang * mix(13.0, 22.0, high))) * up);

    // clouds: a high broken sheet, white by day, on fire when the sun is low, and in the way of the stars
    if (d.y > 0.015 && g.keyCol.w > 0.01) {
        vec2 p = d.xz / (d.y + 0.16) * 1.15 + vec2(t * 0.006, t * 0.002); float f = fbm(p * vec2(1.0, 1.9), 5), cover = 0.62 - 0.26 * g.keyCol.w;
        float dens = smoothstep(cover, cover + 0.26, f) * smoothstep(0.015, 0.14, d.y);
        if (dens > 0.0) {
            vec2 sd = normalize(g.sun.xz); float shade = clamp((fbm((p + sd * 0.16) * vec2(1.0, 1.9), 4) - f) * 3.0 + 0.5, 0.0, 1.0);   // the side facing the sun is the bright one
            float low = smoothstep(14.0, 2.0, g.sun.w) * smoothstep(-9.0, -1.0, g.sun.w), near = 0.35 + 0.65 * smoothstep(-0.4, 0.95, cs);
            vec3 base = mix(c * 0.92 + 0.04, vec3(0.97, 0.98, 1.0), 0.75 * smoothstep(2.0, 18.0, g.sun.w));
            vec3 fire = mix(vec3(0.62, 0.22, 0.42), vec3(1.0, 0.52, 0.22), smoothstep(-5.0, 4.0, g.sun.w));
            vec3 cc = mix(base, base * vec3(0.74, 0.79, 0.90), shade * 0.55); cc = mix(cc, fire, low * near * (1.0 - 0.60 * shade));
            cc = mix(cc, vec3(0.045, 0.060, 0.105) + g.amb.rgb * 0.22 + au * 0.25, night) ; cc += halo * 0.5;
            float a = dens * mix(0.85, 0.45, night); c = mix(c, cc, a); behind *= 1.0 - a * 0.9; glow *= 1.0 - a * 0.8;
        }
    }
    c = c + behind * (1.0 - min(c, vec3(1.0)) * 0.6);
    c = mix(min(c, vec3(1.0)), mt.rgb, mt.a); glow = mix(glow, rg, mt.a) * clear; c = veil(c, vk);
    c += (hash12(gl_FragCoord.xy + fract(t) * 61.0) - 0.5) / 160.0;   // a little grain: no bands across a dark sky
    o = vec4(clamp(c, 0.0, 1.0), clamp(glow, 0.0, 1.0));
}

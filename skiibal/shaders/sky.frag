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

// The volcano, behind all that: a tall cone with a broken rim, a little left of the way down. Most of the time it only steams.
// When it goes off (g.volc) there's a fountain of lava at the top, streams of it down the sides, and a cloud of ash with lightning in it.
const float VAZ = -0.17, VH = 15.5, VR = 1.5, VS = 10.5;   // which way, how high (degrees), half its crater, how it spreads out
vec4 volcano(vec3 d, float t, out float glow) {
    glow = 0.0; float X = degrees(atan(d.x, d.z) - VAZ), Y = degrees(asin(clamp(d.y, -1.0, 1.0))); if (abs(X) > 48.0 || Y < -3.0 || Y > 46.0 || d.z < 0.0) return vec4(0.0);
    float E = g.volc.x, F = g.volc.y, A = g.volc.z, aX = abs(X), p = max(aX - VR, 0.0); vec4 o = vec4(0.0);
    vec3 dh = vec3(sin(VAZ), 0.0, cos(VAZ)), dr = vec3(dh.z, 0.0, -dh.x);
    // the cloud
    float yy = Y - VH + 0.4, big = 3.0 + 25.0 * A; if (yy > -0.4 && yy < big * 1.15) {
        float cx = yy * yy * mix(0.10, 0.016, A) + 0.4 * sin(yy * 0.4 + t * 0.2), w = mix(0.35, 1.5, A) + yy * mix(0.22, 0.50, A) + 3.5 * A * smoothstep(big * 0.55, big, yy), n = fbm(vec2((X - cx) * 0.36 + g.volc.w, yy * 0.30 - t * mix(0.25, 0.75, E)), 4), n2 = fbm(vec2((X - cx) * 0.36 + g.volc.w - 0.35, yy * 0.30 + 0.35 - t * mix(0.25, 0.75, E)), 3);
        float dens = smoothstep(0.02, 0.38, 1.0 - abs(X - cx) / w + (n - 0.5) * 1.5) * smoothstep(big * 1.15, big * 0.7, yy) * mix(0.45, 0.96, A), sh = clamp(0.5 + (n - n2) * 2.6, 0.0, 1.0);
        vec3 ash = mix(vec3(0.80, 0.82, 0.86), mix(vec3(0.13, 0.115, 0.115), vec3(0.42, 0.385, 0.37), sh), smoothstep(0.02, 0.25, A)) * (g.amb.rgb * 1.05 + g.keyCol.rgb * (0.35 + 0.65 * sh));
        ash += vec3(1.0, 0.24, 0.045) * E * (0.95 * exp(-max(yy, 0.0) / 4.0) + 0.10) * (0.25 + 0.95 * n);
        float k = floor(t * 1.7), f = fract(t * 1.7); if (E > 0.3 && f < 0.16 && hash12(vec2(k, 11.0)) > 0.45) { float y0 = 4.0 + 9.0 * hash12(vec2(k, 13.0)), z = X - cx - (hash12(vec2(k, 17.0)) - 0.5) * w - (vnoise(vec2(yy * 1.1, k)) - 0.5) * 3.2 - (vnoise(vec2(yy * 4.0, k)) - 0.5) * 0.7, in_ = smoothstep(y0 + 5.0, y0 + 4.0, yy) * smoothstep(y0 - 4.0, y0 - 3.0, yy);
            ash += vec3(0.40, 0.38, 0.62) * exp(-abs(z) * 0.55) * in_; float bolt = smoothstep(0.17, 0.05, abs(z)) * in_; ash = mix(ash, vec3(0.93, 0.90, 1.0), bolt); glow = max(glow, bolt * 0.8); }
        o = vec4(ash, dens); }
    // the fountain
    if (E > 0.01 && aX < 9.0 && Y > VH - 2.0) {
        float core = exp(-X * X / (0.25 + 0.05 * yy * yy)) * smoothstep(5.5 * E + 1.5 * sin(t * 5.0) * E, 0.0, yy) * (0.55 + 0.75 * vnoise(vec2(X * 2.6, yy * 1.3 - t * 7.0))), sp = 0.0;
        for (int i = 0; i < 22; i++) { float fi = float(i), u = fract(t * (0.36 + 0.16 * hash12(vec2(fi, 1.0))) + hash12(vec2(fi, 2.0))), c = floor(t * (0.36 + 0.16 * hash12(vec2(fi, 1.0))) + hash12(vec2(fi, 2.0))); vec2 v = vec2((hash12(vec2(fi, c)) - 0.5) * 11.0, 11.0 + 9.0 * hash12(vec2(c, fi))), q = vec2(v.x * u, v.y * u - 17.0 * u * u); sp = max(sp, smoothstep(0.24, 0.07, length(vec2(X, yy) - q)) * (1.0 - u * 0.6)); }
        float h = clamp(max(core, sp) * E * 1.3, 0.0, 1.0); o = mix(o, vec4(mix(vec3(0.95, 0.20, 0.03), vec3(1.0, 0.83, 0.38), smoothstep(0.35, 0.95, h)), 1.0), smoothstep(0.08, 0.5, h)); glow = max(glow, h * 0.95); }
    // the cone
    float top = aX < VR ? VH - 0.55 * (1.0 - aX * aX / (VR * VR)) : VH * exp(-p / VS); top += (vnoise(vec2(X * 1.7, 3.0)) - 0.5) * 0.55 * smoothstep(0.4, 2.0, aX) + (vnoise(vec2(X * 4.5, 7.0)) - 0.5) * 0.25; float cov = smoothstep(-0.07, 0.07, top - Y);
    if (cov > 0.0) {
        float k = clamp(1.0 - Y / VH, 0.0, 1.0), hw = VR + VS * log(VH / max(Y, 0.5)), a = asin(clamp(X / hw, -1.0, 1.0)), g1 = vnoise(vec2(a * 9.0, k * 2.2 + 5.0)), g2 = vnoise(vec2(a * 23.0, k * 6.0)), gl = vnoise(vec2(a * 9.0 + 0.5, k * 2.2 + 5.0)) - g1;
        vec3 n = normalize(dr * (sin(a) * 0.8 + gl * 1.6 + (g2 - 0.5) * 0.5) - dh * (cos(a) * 0.8) + vec3(0.0, 0.62, 0.0));
        float snow = smoothstep(0.66, 0.50, k + (g1 - 0.5) * 0.55 + (g2 - 0.5) * 0.22) * (1.0 - smoothstep(0.62, 0.20, k + (g2 - 0.5) * 0.2) * F);   // the heat has the snow off the top of it
        vec3 c = mix(mix(vec3(0.115, 0.100, 0.105), vec3(0.235, 0.205, 0.200), g2), vec3(0.88, 0.91, 0.97), snow) * (g.amb.rgb * (0.72 + 0.28 * n.y) + g.keyCol.rgb * max(dot(n, g.key.xyz), 0.0) * 1.35 + g.aur.rgb * 0.8);
        c += vec3(1.0, 0.22, 0.04) * E * (0.55 * exp(-k * 7.0) + 0.05);
        vec3 hz = hazeCol(d); c = mix(c, hz, 0.22 + 0.45 * k); float gg = 0.0;
        if (F > 0.0) for (int i = 0; i < 6; i++) { float fi = float(i), s = hash12(vec2(fi, 41.0 + g.volc.w)), at = -1.05 + 0.42 * fi + 0.2 * (s - 0.5), reach = F * (0.45 + 0.55 * hash12(vec2(fi, 43.0))), wob = (vnoise(vec2(k * 9.0, fi * 7.0)) - 0.5) * 0.34 * smoothstep(0.0, 0.3, k) + (vnoise(vec2(k * 30.0, fi * 3.0)) - 0.5) * 0.06;
            float l = smoothstep(0.075, 0.020, abs(a - at - wob) * (0.55 + 0.9 * k)) * smoothstep(reach, reach - 0.05, k), hotk = clamp((0.45 + 0.75 * vnoise(vec2(k * 26.0 - t * 1.1, fi * 5.0))) * (0.45 + 0.55 * max(E, F * 0.4)) * (1.15 - 0.5 * k), 0.0, 1.0); if (l * hotk > gg) { gg = l * hotk; c = mix(c, mix(vec3(0.70, 0.07, 0.015), vec3(1.0, 0.60, 0.16), smoothstep(0.25, 0.85, hotk)), l); } }
        o = mix(o, vec4(c, 1.0), cov); glow = mix(glow, gg * 0.8, cov); }
    return o;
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
    if (g.misc.w > 0.0) { float vg; vec4 vo = volcano(d, t, vg); c = mix(min(c, vec3(1.0)), vo.rgb, vo.a); glow = max(glow * (1.0 - vo.a), vg); }
    c = mix(min(c, vec3(1.0)), mt.rgb, mt.a); glow = mix(glow, rg, mt.a) * clear; c = veil(c, vk);
    c += (hash12(gl_FragCoord.xy + fract(t) * 61.0) - 0.5) / 160.0;   // a little grain: no bands across a dark sky
    o = vec4(clamp(c, 0.0, 1.0), clamp(glow, 0.0, 1.0));
}

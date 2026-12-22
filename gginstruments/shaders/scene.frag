#version 460
#extension GL_GOOGLE_include_directive : require
#include "common.glsl"
layout(set = 0, binding = 1) uniform sampler2D shadowMap;
layout(location = 0) in vec3 wp; layout(location = 1) in vec3 lp; layout(location = 2) in vec3 wn; layout(location = 3) in vec3 ln; layout(location = 4) in vec4 col; layout(location = 5) flat in uint mt; layout(location = 6) in float lvl;
layout(location = 0) out vec4 o;

float shadow(vec3 p, vec3 n) {
    vec4 q = lvp * vec4(p + n * 0.02, 1); vec2 uv = q.xy * 0.5 + 0.5; if (any(lessThan(uv, vec2(0))) || any(greaterThan(uv, vec2(1))) || q.z > 1.0) return 1.0;
    float s = 0.0, a = h21(gl_FragCoord.xy) * 6.283; vec2 px = 1.0 / vec2(textureSize(shadowMap, 0)); for (int i = 0; i < 12; i++) { float r = sqrt((float(i) + 0.5) / 12.0) * 3.2, t = a + float(i) * 2.39996; s += step(q.z - 0.0009, texture(shadowMap, uv + vec2(cos(t), sin(t)) * r * px).r); } return s / 12.0;
}
// what polished things reflect: a dim room with two long soft lamps overhead
vec3 env(vec3 r) { vec3 c = mix(vec3(0.05, 0.055, 0.06), vec3(0.24, 0.27, 0.29), smoothstep(-0.4, 0.9, r.y)); if (r.y > 0.02) { vec2 q = r.xz / r.y; float a = smoothstep(0.42, 0.30, abs(q.x - 0.75)) * smoothstep(1.9, 1.6, abs(q.y)); float b = smoothstep(0.30, 0.20, abs(q.x + 1.1)) * smoothstep(1.5, 1.2, abs(q.y)); c += vec3(3.4, 3.1, 2.6) * a + vec3(1.0, 1.25, 1.5) * b; } return c; }
float fade(float f) { return clamp(1.4 - f * 1.6, 0.0, 1.0); }   // drop fine detail before it starts to shimmer

void main() {
    uint k = mt & 255u, tx = mt >> 16 & 255u; vec3 N = normalize(wn), Ve = normalize(cam.xyz - wp); if (dot(N, Ve) < 0.0 && k != M_ROOM) N = -N; vec3 al = col.rgb * col.rgb, em = vec3(0); float ro = 0.6, me = 0.0, ao = 1.0, F0 = 0.04;
    vec3 an = abs(ln); vec2 uv = an.y > 0.7 ? lp.xz : an.x > 0.7 ? lp.zy : lp.xy;
    if (k == M_FLAT) { o = vec4(al * (0.6 + 0.8 * lvl), col.a * par.y); return; }
    if (k == M_EMIT) { o = vec4(al * (0.25 + 5.0 * lvl), 1); return; }
    if (k == M_WOOD) { vec2 g = uv * vec2(3.0, 34.0); if (tx == 1u) g = uv.yx * vec2(3.0, 34.0); float r = fbm(g + fbm(uv * 5.0) * 2.0); al *= 0.72 + 0.55 * r; ro = 0.32; F0 = 0.045; }
    else if (k == M_CHROME) { me = 1.0; ro = 0.16; }
    else if (k == M_BRASS) { me = 1.0; ro = 0.26; float r = length(ln.xz); float g = fract(length(lp.xz - vec2(0)) * 260.0); al *= 0.9 + 0.16 * vn(vec2(length(lp.xz) * 90.0, 0.5)); N = normalize(N + vec3(normalize(lp.xz + 1e-4) * (g - 0.5) * 0.05, 0).xzy * fade(fwidth(length(lp.xz) * 260.0))); }
    else if (k == M_HEAD) { ro = 0.45; al *= 0.93 + 0.1 * fbm(uv * 60.0); em = al * lvl * 0.9; }
    else if (k == M_GLOSS) { ro = 0.07; F0 = 0.055; }
    else if (k == M_SPARK) { ro = 0.12; F0 = 0.06; float s = h21(floor(uv * 420.0)); al *= 0.75 + 0.6 * s; me = 0.25; }
    else if (k == M_TOLEX) { ro = 0.55; al *= 0.7 + 0.6 * vn(uv * 340.0); }
    else if (k == M_GRILLE) { float w = fwidth(uv.x) * 260.0; float g = 0.5 + 0.5 * sin(uv.x * 1700.0) * sin(uv.y * 1700.0); al *= mix(0.8, 0.45 + 0.9 * g, fade(w)); ro = 0.8; em = vec3(1.0, 0.55, 0.22) * lvl * 0.35; }
    else if (k == M_KEYS) { ro = 0.18; }
    else if (k == M_SKIN) { ro = 0.62; al *= 0.95 + 0.08 * fbm(uv * 40.0); }
    else if (k == M_ROOM) {
        vec2 u = an.y > 0.7 ? wp.xz : an.x > 0.7 ? wp.zy : wp.xy; float px = max(fwidth(u.x), fwidth(u.y)); ro = 0.75;
        if (tx == 1u) { float row = floor(u.x / 0.13), y = u.y + h21(vec2(row, 3.0)) * 2.4, b = floor(y / 1.9); float t = h21(vec2(row, b)); vec2 e = vec2(fract(u.x / 0.13), fract(y / 1.9)); al *= (0.74 + 0.42 * t) * (0.80 + 0.42 * fbm(vec2(u.x * 42.0 + t * 90.0, y * 2.6))); float gap = smoothstep(0.03, 0.0, min(e.x, 1.0 - e.x)) + smoothstep(0.002, 0.0, min(e.y, 1.0 - e.y)); al *= 1.0 - 0.55 * gap * fade(px * 14.0); ro = 0.30; F0 = 0.045; }
        else if (tx == 2u) { al *= 0.78 + 0.45 * mix(0.5, vn(u * 260.0), fade(px * 120.0)) + 0.12 * fbm(u * 3.0) - 0.06; ro = 0.95; }
        else if (tx == 3u) { vec2 q = u / vec2(0.225, 0.075); float r = floor(q.y); q.x += 0.5 * mod(r, 2.0); vec2 e = abs(fract(q) - 0.5); float mo = max(smoothstep(0.455, 0.485, e.x), smoothstep(0.38, 0.46, e.y)) * fade(px * 9.0); al *= 0.72 + 0.5 * h21(floor(q)) + 0.2 * (fbm(u * 30.0) - 0.5); al = mix(al, vec3(0.42, 0.40, 0.37), mo * 0.7); N = normalize(N + (vec3(h21(floor(q) + 3.0), h21(floor(q) + 9.0), 0.5) - 0.5) * 0.10 * fade(px * 9.0)); ro = 0.9; }
        else if (tx == 4u) { vec2 q = u / 0.30; float d = mod(floor(q.x) + floor(q.y), 2.0); vec2 f = fract(q); float s = d > 0.5 ? f.x : f.y, w = abs(fract(s * 3.0) - 0.5) * 2.0; al *= mix(0.62, 0.28 + 0.85 * w, fade(px * 5.0)); ro = 0.95; }
        else if (tx == 5u) { vec2 q = u / 0.15, e = abs(fract(q) - 0.5); float g = max(smoothstep(0.47, 0.49, e.x), smoothstep(0.47, 0.49, e.y)) * fade(px * 6.0); al *= 0.93 + 0.1 * h21(floor(q)); al = mix(al, al * 0.55, g); ro = mix(0.12, 0.8, g); F0 = 0.05; }
        else if (tx == 6u) { al *= 0.74 + 0.5 * fbm(u * 2.3) + 0.12 * (fbm(u * 40.0) - 0.5); ro = 0.82; }
        else if (tx == 7u) { float s = sin(u.x * 26.0 + 2.0 * vn(vec2(u.x * 3.0, 1.0))); al *= 0.62 + 0.45 * (0.5 + 0.5 * s); N = normalize(N + (an.x > 0.7 ? vec3(0, 0, 1) : vec3(1, 0, 0)) * cos(u.x * 26.0) * 0.5); ro = 0.92; }
        else if (tx == 8u) { vec2 q = u / vec2(1.2, 1.2), e = abs(fract(q) - 0.5); float g = max(smoothstep(0.17, 0.18, abs(fract(u.x / 0.40) - 0.5) - 0.28), smoothstep(0.465, 0.47, e.y)); al *= 0.55 + 0.7 * fbm(u * vec2(2.0, 24.0)) * 0.6 + 0.2; al *= 1.0 - 0.6 * g; ro = 0.42; }
        else if (tx == 9u) { vec2 q = u / vec2(1.1, 1.3), e = abs(fract(q) - 0.5); float g = max(step(0.465, e.x), step(0.47, e.y)); al = mix(mix(vec3(0.05, 0.08, 0.11), vec3(0.16, 0.24, 0.30), clamp(wp.y / dim.y, 0.0, 1.0)), vec3(0.62, 0.60, 0.55), g); ro = mix(0.06, 0.6, g); F0 = mix(0.09, 0.04, g); }
        else al *= 0.95 + 0.08 * fbm(u * 3.0);
        vec3 a = min(wp, dim.xyz - wp) + 0.02; vec3 w = 1.0 - exp(-max(a, 0.0) * 4.5); if (an.x < 0.7) ao *= 0.55 + 0.45 * w.x; if (an.y < 0.7) ao *= 0.55 + 0.45 * w.y; if (an.z < 0.7) ao *= 0.55 + 0.45 * w.z;
    }
    vec3 L = normalize(sun.xyz), H = normalize(L + Ve); float nl = max(dot(N, L), 0.0), nv = max(dot(N, Ve), 0.02), nh = max(dot(N, H), 0.0), sh = nl > 0.0 ? shadow(wp, N) : 0.0; float a2 = ro * ro; a2 *= a2; float dd = nh * nh * (a2 - 1.0) + 1.0, D = a2 / (3.1416 * dd * dd), G = 0.25 / mix(nl * nv, 1.0, ro * 0.5 + 0.1); vec3 f0 = mix(vec3(F0), al, me); vec3 Fr = f0 + (1.0 - f0) * pow(1.0 - max(dot(H, Ve), 0.0), 5.0);
    vec3 key = vec3(3.0, 2.72, 2.3) * sun.w, dif = al * (1.0 - me); vec3 hemi = mix(vec3(0.20, 0.17, 0.14), vec3(0.42, 0.46, 0.50), N.y * 0.5 + 0.5) * sun.w; float fill = max(dot(N, normalize(vec3(-L.x, 0.35, -L.z))), 0.0) * 0.28;
    vec3 c = dif * (key * nl * sh / 3.1416 * 1.9 + hemi * ao + fill * vec3(0.55, 0.68, 0.8)) + key * nl * sh * min(D * G, 14.0) * Fr;
    vec3 R = reflect(-Ve, N); vec3 Fe = f0 + (max(vec3(1.0 - ro), f0) - f0) * pow(1.0 - nv, 5.0); vec3 er = mix(env(R), vec3(0.20, 0.21, 0.22), smoothstep(0.15, 0.75, ro)); c += er * Fe * ao * (0.55 + 0.45 * sh) * sun.w;
    c += em + par.x * vec3(1.0, 0.62, 0.2) * pow(1.0 - nv, 2.2) * 0.9; o = vec4(c, 1);
}

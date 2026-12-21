#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(location=0) in vec3 rel; layout(location=1) in vec3 wn; layout(location=2) in vec3 lp; layout(location=3) in vec4 c;
layout(location=4) flat in vec4 tint; layout(location=5) flat in vec4 misc; layout(location=6) flat in vec4 ext;
layout(location=0) out vec4 o;
const float PI = 3.14159265;

float lineD(float x, float w) { return smoothstep(w, w*0.4, abs(x)); }
vec3 dirt(vec2 p) { float n = fbm(p*1.3), f = vnoise(p*9.0); return mix(vec3(0.42,0.28,0.17), vec3(0.55,0.39,0.25), n) * (0.85 + 0.25*f); }

vec3 field(vec3 wp, out float specK, out float gloss) {
    vec2 p = wp.xz; float r = length(p); float ang = atan(p.x, p.y);
    specK = 0.04; gloss = 6.0;
    float band = mod(floor(r/3.2), 2.0), sect = mod(floor((ang + PI)/(PI/12.0)), 2.0); float stripe = abs(band - sect);
    float n = fbm(p*0.35), fine = vnoise(p*14.0);
    vec3 g = mix(vec3(0.10,0.30,0.075), vec3(0.15,0.40,0.10), stripe*0.75 + n*0.25) * (0.88 + 0.22*fine);
    // worn lane between the toe and the pin
    float lane = smoothstep(1.6, 0.6, abs(p.x)) * step(0.0, p.y) * step(p.y, 16.0); g = mix(g, g*vec3(1.15,1.05,0.8), lane*0.35);
    vec3 a = g;
    // paths to the four lamps
    for (int i = 0; i < 4; i++) { float h = 1.5 + 3.0*float(i); float an = (h - 6.0)*PI/6.0; vec2 d = vec2(sin(an), cos(an)); float t = clamp(dot(p, d), 0.0, 15.0); float dd = length(p - d*t);
        a = mix(a, dirt(p), smoothstep(0.55, 0.4, dd) * 0.85); vec2 lc = d*15.0; float lr = length(p - lc); a = mix(a, dirt(p), smoothstep(1.45, 1.3, lr)); a = mix(a, vec3(0.9), lineD(lr - 1.3, 0.06)); }
    // the pin, the latch box, the toe
    a = mix(a, dirt(p)*1.1, smoothstep(1.62, 1.5, r)); a = mix(a, vec3(0.92), lineD(r - 1.5, 0.05)); a = mix(a, vec3(0.92), lineD(r - 0.35, 0.03)*step(r, 0.5));
    vec2 lb = abs(p - vec2(0.0, -3.6)) - vec2(1.0, 1.1); float box = max(lb.x, lb.y); a = mix(a, dirt(p)*0.95, step(box, 0.0)*0.8); a = mix(a, vec3(0.9), lineD(box, 0.05));
    float tr = length(p - vec2(0.0, 16.0)); a = mix(a, dirt(p), smoothstep(2.6, 2.4, tr));
    // the frame's footprint
    a = mix(a, vec3(0.9), lineD(p.y + 1.6, 0.03) * step(abs(p.x), 0.6));
    // rim: warning track, chalk circle, hour ticks
    if (r > 58.6) a = mix(vec3(0.36,0.17,0.10), vec3(0.45,0.22,0.13), fbm(p*2.0)) * (0.9 + 0.2*fine);
    a = mix(a, vec3(0.92), lineD(r - 58.6, 0.07));
    float hr = fract((ang + PI)/(PI/6.0) + 0.5) - 0.5; float tick = lineD(hr*r, 0.09) * step(52.0, r) * step(r, 58.6); a = mix(a, vec3(0.9), tick);
    float half_ = fract((ang + PI)/(PI/6.0)) - 0.5; a = mix(a, vec3(0.85), lineD(half_*r, 0.05) * step(56.5, r) * step(r, 58.6) * 0.7);
    if (r > 62.0) { a = vec3(0.07,0.075,0.08) * (0.9 + 0.2*fine); specK = 0.15; gloss = 20.0; }
    if (r > 58.6 && r < 62.0) { specK = 0.06; }
    return a;
}

void main() {
    vec3 N = normalize(wn); vec3 wp = rel + v.cam.xyz; float T = v.cam.w;
    int m = int(misc.x + 0.5);
    bool mag = c.r > 0.95 && c.g < 0.05 && c.b > 0.95;
    vec3 alb = mag ? ext.rgb : c.rgb * tint.rgb;
    float specK = 0.12, gloss = 16.0, wrap = 0.0, rimK = 0.0; vec3 emi = vec3(0);
    if (m == 1) { alb = field(wp, specK, gloss); }
    else if (m == 2) { float f = vnoise(lp.xy*90.0 + lp.z*40.0); alb *= 0.9 + 0.12*f; specK = 0.10; gloss = 10.0; rimK = 0.8; wrap = 0.15; }
    else if (m == 3) { specK = 0.22; gloss = 24.0; wrap = 0.35; rimK = 0.6; }
    else if (m == 4) { o = vec4(applyFog(alb * (1.2 + misc.y), rel), 1); return; }
    else if (m == 5) { if (c.r > 0.95 && c.g > 0.95) { float h = misc.w; vec3 pal[8] = vec3[](tint.rgb, ext.rgb, vec3(0.9), vec3(0.08), tint.rgb*0.8, vec3(0.7,0.15,0.1), vec3(0.15,0.3,0.7), vec3(0.85,0.75,0.2));
            alb = pal[int(h*8.0) & 7] * (0.75 + 0.4*hash1(h*3.7)); } specK = 0.02; gloss = 4.0; rimK = 0.2; emi = alb*0.32; }
    else if (m == 6) { // padded rim with sponsor panels
        float ang = atan(wp.x, wp.z); float seg = floor((ang + PI) / (PI/24.0)); float u = fract((ang + PI)/(PI/24.0)); float h = hash(ivec3(int(seg), 9, 2));
        vec3 base = mix(vec3(0.05,0.09,0.22), vec3(0.45,0.05,0.06), step(0.6, h)); base = mix(base, vec3(0.06,0.25,0.12), step(0.85, h));
        float logo = step(0.18, u) * step(u, 0.82) * step(0.45, wp.y) * step(wp.y, 1.05); float bars = step(0.5, fract(u*7.0 + h*3.0)) * step(0.62, wp.y) * step(wp.y, 0.88);
        alb = mix(base, vec3(0.92), logo * mix(0.25, 1.0, bars)); if (wp.y > 1.36) alb = vec3(0.8);
        if (N.y > 0.5) alb = vec3(0.75); if (length(wp.xz) > 62.2) alb = vec3(0.1,0.1,0.12); specK = 0.08; gloss = 10.0; }
    else if (m == 7) { float n = vnoise(wp.xz*0.8); alb *= 0.85 + 0.3*n; specK = 0.03; gloss = 4.0; emi = alb*0.16; }
    else if (m == 8) { specK = 0.6; gloss = 48.0; rimK = 0.3; }
    else if (m == 9) { vec2 q = wp.xz*vec2(1.0, 1.0); vec2 t = fract(q*vec2(2.5, 2.5)); float grout = min(min(t.x, 1.0 - t.x), min(t.y, 1.0 - t.y)); float tile = hash(ivec3(ivec2(floor(q*2.5)), 4));
        alb = vec3(0.20,0.21,0.23) * (0.8 + 0.35*tile) * (0.75 + 0.25*smoothstep(0.0, 0.06, grout)); float edge = max(abs(wp.x) - 0.74, max(3.56 - wp.z, wp.z - 9.44)); alb = mix(alb, vec3(0.9), smoothstep(-0.03, 0.0, edge));
        specK = 0.55; gloss = 60.0; }
    else if (m == 10) { vec3 q = normalize(lp); float s = abs(q.y - 0.35*sin(3.0*atan(q.z, q.x))); alb = mix(vec3(0.95,0.42,0.06), vec3(0.08,0.06,0.05), smoothstep(0.12, 0.07, s)); specK = 0.5; gloss = 40.0; rimK = 0.4; emi = alb*0.25; }
    else if (m == 11) { specK = 0.25; gloss = 30.0; }   // wood
    vec3 col = shade(alb, N, rel, specK, gloss, wrap, rimK) + emi;
    col += misc.z * vec3(1.0, 0.95, 0.85);
    o = vec4(applyFog(col, rel), 1);
}

#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp;
layout(location=0) out vec4 o;

float shadowAt() {
    vec3 s = sp.xyz / sp.w; vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0 || s.z > 1.0 || s.z < 0.0) return 1.0;
    float t = 1.0 / 2048.0, a = 0.0;
    a += texture(shadowMap, vec3(uv + vec2(-0.7, -0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 0.7, -0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2(-0.7,  0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 0.7,  0.7) * t, s.z));
    return a * 0.25;
}
vec3 pointLights(vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l / v.lp[i].w); s += v.lc[i].rgb * a * a * (0.35 + 0.65 * max(0.0, dot(N, d / max(l, 1e-3)))); }
    return s;
}
float h1(vec2 p, int s) { return hash(ivec3(ivec2(floor(p)), s)); }

void main() {
    // normals always face the eye: geometry is drawn two-sided and some of it is wound either way
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(wp), dFdy(wp)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 col = c; float spec = 0.0, shin = 24.0, emis = 0.0, light = 1.0; float t = v.cam.w;
    vec3 Vd = normalize(-rel);
    bool top = N.y > 0.7;
    float hz = abs(N.x) > abs(N.z) ? wp.z : wp.x;   // the horizontal coordinate along a wall
    if (mat == 1) {          // turf: a tile checker and a fine nap
        float ck = mod(floor(wp.x) + floor(wp.z), 2.0);
        col *= 0.95 + 0.07 * ck;
        col *= 0.9 + 0.2 * vnoise(wp.xz * 11.0, 3) - 0.06 * h1(wp.xz * 48.0, 4);
    } else if (mat == 2 || mat == 15) {   // water
        vec2 q = wp.xz;
        float w1 = sin(q.x * 3.1 + t * 1.7 + sin(q.y * 2.3 + t)) + sin(q.y * 2.7 - t * 1.3 + sin(q.x * 1.9));
        vec3 wn = normalize(vec3(cos(q.x * 3.1 + t * 1.7) * 0.08, 1.0, cos(q.y * 2.7 - t * 1.3) * 0.08)); N = wn;
        float fres = pow(1.0 - max(dot(Vd, N), 0.0), 3.0);
        col = mix(col, skyCol(reflect(-Vd, N)), 0.25 + 0.5 * fres);
        float foam = smoothstep(0.78, 0.95, vnoise(q * 2.5 + vec2(t * 0.3, -t * 0.2), 9) * 0.6 + w1 * 0.12 + 0.25);
        col = mix(col, vec3(0.95, 0.98, 1.0), foam * 0.35);
        spec = 1.2; shin = 90.0;
    } else if (mat == 3) {   // sand
        col *= 0.88 + 0.2 * h1(wp.xz * 34.0, 5) + 0.08 * vnoise(wp.xz * 3.0, 6);
    } else if (mat == 4) {   // ice
        float streak = vnoise(vec2(wp.x * 2.0 + wp.z * 7.0, wp.z * 0.8), 7);
        col *= 0.9 + 0.16 * streak; col += vec3(0.08, 0.1, 0.14) * smoothstep(0.7, 0.75, vnoise(wp.xz * 4.0, 8));
        spec = 0.9; shin = 60.0;
    } else if (mat == 5) {   // light sources: no shading
        emis = 1.0;
    } else if (mat == 6) {   // wooden planks
        float u = top ? wp.z : wp.y;
        float pl = fract(u * 4.0); float id = floor(u * 4.0);
        col *= 0.86 + 0.16 * hash(ivec3(int(id), int(floor((top ? wp.x : hz) * 0.7 + id * 0.37)), 12)) + 0.06 * sin((top ? wp.x : hz) * 21.0 + id * 3.0);
        col *= mix(0.6, 1.0, smoothstep(0.0, 0.07, pl) * smoothstep(1.0, 0.93, pl));
    } else if (mat == 7) {   // brick / stone blocks
        float u = top ? wp.x : hz, w = top ? wp.z : wp.y;
        float row = floor(w * 6.0); float uu = u * 3.0 + mod(row, 2.0) * 0.5;
        float m1 = smoothstep(0.0, 0.08, fract(w * 6.0)) * smoothstep(1.0, 0.92, fract(w * 6.0)), m2 = smoothstep(0.0, 0.05, fract(uu)) * smoothstep(1.0, 0.95, fract(uu));
        col *= 0.85 + 0.2 * hash(ivec3(int(floor(uu)), int(row), 13));
        col = mix(col * 0.55 + vec3(0.25), col, m1 * m2);
    } else if (mat == 8) {   // hedge
        vec2 q = top ? wp.xz : vec2(hz, wp.y);
        float lf = vnoise(q * 9.0, 14) * 0.6 + vnoise(q * 23.0, 15) * 0.4;
        col *= 0.55 + 0.75 * lf; col += vec3(0.05, 0.08, 0.0) * smoothstep(0.75, 0.9, lf);
    } else if (mat == 9) {   // inside the cup
        light = 0.35;
    } else if (mat == 10) {  // rubber tee mat
        col *= 0.9 + 0.12 * step(0.5, fract((wp.x + wp.z) * 6.0));
    } else if (mat == 11) {  // a lawn with flowers in it
        col *= 0.8 + 0.3 * vnoise(wp.xz * 0.7, 16) + 0.1 * h1(wp.xz * 20.0, 17);
        vec2 cell = floor(wp.xz * 3.0); float r = hash(ivec3(ivec2(cell), 18));
        if (r > 0.95) { vec2 f = fract(wp.xz * 3.0) - 0.5; if (length(f) < 0.18) { float k = hash(ivec3(ivec2(cell), 19)); col = k < 0.33 ? vec3(0.95, 0.9, 0.3) : k < 0.66 ? vec3(0.95, 0.95, 0.95) : vec3(0.95, 0.45, 0.65); } }
    } else if (mat == 12 || mat == 13) {   // glossy paint, the ball
        spec = mat == 13 ? 0.9 : 0.6; shin = mat == 13 ? 70.0 : 40.0;
    } else if (mat == 14) {  // concrete / rock
        col *= 0.82 + 0.25 * vnoise((top ? wp.xz : vec2(hz, wp.y)) * 5.0, 20);
    } else if (mat == 16) {  // night plaza: dark paving
        vec2 q = wp.xz * 0.5; float m1 = smoothstep(0.0, 0.04, fract(q.x)) * smoothstep(0.0, 0.04, fract(q.y));
        col *= (0.75 + 0.35 * hash(ivec3(ivec2(floor(q)), 22))) * mix(0.6, 1.0, m1);
        spec = 0.25; shin = 20.0;
    } else if (mat == 17) {  // neon tubes
        emis = 1.0; col *= 0.9 + 0.2 * sin(t * 2.5 + (wp.x + wp.z) * 0.7);
    } else if (mat == 18) {  // flat unlit (markers, confetti)
        emis = 1.0;
    } else if (mat == 19) {  // metal
        spec = 0.8; shin = 50.0;
    } else if (mat == 20) {  // night turf: felt with a glow at the seams
        float ck = mod(floor(wp.x) + floor(wp.z), 2.0);
        col *= 0.93 + 0.08 * ck; col *= 0.9 + 0.15 * vnoise(wp.xz * 13.0, 23);
        vec2 f = abs(fract(wp.xz) - 0.5); float seam = smoothstep(0.47, 0.5, max(f.x, f.y));
        col += vec3(0.05, 0.12, 0.25) * seam;
    }
    vec3 res;
    if (emis > 0.5) res = col;
    else {
        float sh = shadowAt();
        float ndl = max(dot(N, v.sun.xyz), 0.0);
        vec3 skyAmb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.5);
        vec3 amb = mix(v.ground.rgb, skyAmb, N.y * 0.5 + 0.5) * v.sun.w;
        float shade = mix(1.0, sh, v.sunCol.w);
        vec3 L = v.sunCol.rgb * ndl * shade + amb + pointLights(N);
        res = col * L * light;
        if (spec > 0.0) { vec3 hv = normalize(v.sun.xyz + Vd); res += v.sunCol.rgb * spec * pow(max(dot(N, hv), 0.0), shin) * shade; }
        if (mat == 13) res += col * (0.12 + 0.4 * v.skyTop.w) * (0.6 + 0.4 * max(dot(N, Vd), 0.0));   // the ball always reads, even at midnight
    }
    float d = length(rel);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 2.0));
    res = mix(res, v.fogCol.rgb, clamp(f, 0.0, 1.0));
    o = vec4(res, dot(rel, v.camF.xyz));
}

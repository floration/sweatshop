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
    a += texture(shadowMap, vec3(uv, s.z)) * 2.0;
    a += texture(shadowMap, vec3(uv + vec2(-1.2, -0.6) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 1.2,  0.6) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2(-0.6,  1.2) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 0.6, -1.2) * t, s.z));
    a /= 6.0;
    float edge = max(abs(uv.x - 0.5), abs(uv.y - 0.5)) * 2.0;
    return mix(a, 1.0, smoothstep(0.8, 1.0, edge));
}
vec3 pointLights(vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l / v.lp[i].w); s += v.lc[i].rgb * a * a * (0.3 + 0.7 * max(0.0, dot(N, d / max(l, 1e-3)))); }
    return s;
}
// wet ground mirrors the lamps and headlights: a stretched highlight from each light
vec3 wetGlints(vec3 N, vec3 Vd) {
    vec3 s = vec3(0); vec3 rr = reflect(-Vd, N);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); s += v.lc[i].rgb * pow(max(dot(rr, d / max(l, 1e-3)), 0.0), 40.0) * 2.0 / (1.0 + l * 0.02); }
    for (int i = 0; i < 2; i++) { if (v.hlp[i].w <= 0.0) continue; vec3 d = v.hlp[i].xyz - rel; float l = length(d); s += vec3(1.0, 0.93, 0.8) * pow(max(dot(rr, d / max(l, 1e-3)), 0.0), 30.0) * 3.0 * v.hlp[i].w / (1.0 + l * 0.05); }
    return s;
}
vec3 headlights(vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 2; i++) {
        if (v.hlp[i].w <= 0.0) continue;
        vec3 d = v.hlp[i].xyz - rel; float l = length(d); vec3 L = d / max(l, 1e-3);
        float cone = smoothstep(0.82, 0.97, dot(-L, v.hld[i].xyz));
        float att = 1.0 / (1.0 + l * l * 0.0016);
        s += vec3(1.0, 0.93, 0.8) * cone * att * v.hlp[i].w * 9.0 * (0.25 + 0.75 * max(dot(N, L), 0.0));
    }
    return s;
}
float h1(vec2 p, int s) { return hash(ivec3(ivec2(floor(p)), s)); }
vec3 env(vec3 r) { return skyCol(r, false); }

void main() {
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(rel), dFdy(rel)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 col = c; float spec = 0.0, shin = 24.0, refl = 0.0; vec3 emis = vec3(0.0); float t = v.cam.w; float night = v.skyTop.w;
    vec3 Vd = normalize(-rel); float dist = length(rel);
    bool top = N.y > 0.7;
    float hz = abs(N.x) > abs(N.z) ? wp.z : wp.x;   // the horizontal coordinate along a wall
    bool unlit = false;
    if (mat == 1) {          // terrain: rock on steep ground, grain and patches everywhere
        float slope = 1.0 - N.y;
        float big = fbm3(wp.xz * 0.02, 3), mid = vnoise(wp.xz * 0.21, 4), fine = h1(wp.xz * 3.0, 5);
        col *= 0.78 + 0.32 * big + 0.12 * mid;
        col *= 1.0 - 0.08 * fine * (1.0 - smoothstep(30.0, 120.0, dist));
        vec3 rock = mix(vec3(0.33, 0.31, 0.29), c * 0.7 + vec3(0.06), 0.35) * (0.75 + 0.4 * vnoise(vec2(hz, wp.y) * vec2(0.15, 0.6), 6));
        col = mix(col, rock, smoothstep(0.38, 0.55, slope + (mid - 0.5) * 0.12));
    } else if (mat == 2) {   // water
        vec2 q = wp.xz;
        vec3 wn = normalize(vec3(sin(q.x * 0.31 + t * 1.3) * 0.05 + sin(q.y * 0.9 + q.x * 0.4 - t * 1.9) * 0.03, 1.0, cos(q.y * 0.27 - t * 1.1) * 0.05 + sin(q.x * 0.8 - t * 1.7) * 0.03)); N = wn;
        float fres = 0.03 + 0.97 * pow(1.0 - max(dot(Vd, N), 0.0), 5.0);
        vec3 deep = vec3(0.01, 0.05, 0.07) * (v.sun.w + 0.3);
        col = mix(deep, env(reflect(-Vd, N)), clamp(fres, 0.0, 1.0)); unlit = true;
        vec3 hv = normalize(v.sun.xyz + Vd); col += v.sunCol.rgb * pow(max(dot(N, hv), 0.0), 300.0) * 6.0 * (1.0 - night);
    } else if (mat == 3) {   // asphalt
        col *= 0.88 + 0.2 * vnoise(wp.xz * 0.35, 7) + 0.1 * h1(wp.xz * 9.0, 8) * (1.0 - smoothstep(20.0, 80.0, dist));
        col *= 0.92 + 0.08 * vnoise(wp.xz * 0.05, 9);
        spec = 0.25; shin = 18.0; refl = 0.05;
    } else if (mat == 4) {   // road paint
        col *= 0.92 + 0.1 * vnoise(wp.xz * 2.0, 10); spec = 0.2; shin = 20.0;
    } else if (mat == 5) {   // concrete
        vec2 q = top ? wp.xz : vec2(hz, wp.y);
        col *= 0.88 + 0.16 * vnoise(q * 0.7, 11);
        vec2 f = abs(fract(q / 3.0) - 0.5); col *= mix(0.86, 1.0, smoothstep(0.47, 0.44, max(f.x, f.y)));
    } else if (mat == 6 || mat == 7 || mat == 21) {   // office facade, glass tower, brick block
        if (top) { col = vec3(0.16, 0.16, 0.17) * (0.8 + 0.3 * vnoise(wp.xz * 0.4, 12)); }
        else {
            float pitch = mat == 7 ? 1.6 : (mat == 21 ? 3.6 : 3.0), fh = 3.6;
            float u = hz / pitch, y = wp.y / fh; vec2 cell = floor(vec2(u, y)); vec2 f = fract(vec2(u, y));
            bool win = mat == 7 ? (f.x > 0.07 && f.y > 0.1) : (mat == 21 ? (f.x > 0.3 && f.x < 0.7 && f.y > 0.25 && f.y < 0.8) : (f.x > 0.12 && f.x < 0.88 && f.y > 0.22 && f.y < 0.85));
            if (mat == 21 && !win) { float br = floor(wp.y * 6.0); float bu = fract(hz * 2.2 + mod(br, 2.0) * 0.5); col *= mix(0.7, 1.0, step(0.06, bu) * step(0.12, fract(wp.y * 6.0))) * (0.85 + 0.2 * hash(ivec3(int(floor(hz * 2.2)), int(br), 13))); }
            if (win) {
                float id = hash(ivec3(ivec2(cell), int(floor(c.r * 97.0 + c.g * 31.0)) + 40));
                vec3 glass = mix(vec3(0.05, 0.07, 0.09), vec3(0.08, 0.1, 0.12) * 2.0, id * 0.5);
                float fres = 0.15 + 0.85 * pow(1.0 - max(dot(Vd, N), 0.0), 4.0);
                col = glass; refl = mat == 7 ? 0.65 * fres + 0.25 : 0.4 * fres + 0.1;
                spec = 1.2; shin = 120.0;
                float lit = step(id, 0.42) * smoothstep(0.15, 0.7, night);
                vec3 warm = mix(vec3(1.0, 0.75, 0.4), vec3(0.75, 0.85, 1.0), step(0.3, fract(id * 13.7)));
                emis = warm * lit * (1.2 + 1.0 * fract(id * 7.3));
            } else if (mat == 7) col *= 0.9;
        }
    } else if (mat == 8) {   // house siding
        col *= 0.9 + 0.1 * step(0.5, fract(wp.y * 3.3)) ; col *= 0.95 + 0.08 * vnoise(vec2(hz, wp.y) * 0.8, 14);
    } else if (mat == 9) {   // roof tiles
        float r = fract(wp.y * 3.0 + vnoise(wp.xz * 0.5, 15) * 0.2); col *= mix(0.72, 1.0, smoothstep(0.0, 0.25, r)) * (0.9 + 0.15 * h1(vec2(hz * 3.0, wp.y * 3.0), 16));
        spec = 0.1;
    } else if (mat == 10) {  // car paint: base coat under a clear coat
        float fres = 0.04 + 0.96 * pow(1.0 - max(dot(Vd, N), 0.0), 5.0);
        refl = 0.12 + 0.75 * fres; spec = 2.5; shin = 220.0;
    } else if (mat == 11) {  // tinted glass
        col = vec3(0.02, 0.025, 0.03); float fres = 0.04 + 0.96 * pow(1.0 - max(dot(Vd, N), 0.0), 5.0); refl = 0.35 + 0.6 * fres; spec = 3.0; shin = 300.0;
    } else if (mat == 12) {  // chrome and polished metal
        refl = 0.8; spec = 2.0; shin = 160.0;
    } else if (mat == 13) {  // rubber
        spec = 0.1; shin = 10.0;
    } else if (mat == 14) {  // lamps: always glowing
        emis = col * 5.0; col *= 0.3;
    } else if (mat == 15) {  // leaves
        float lf = vnoise(wp.xz * 1.7 + wp.y * 1.3, 17) * 0.6 + h1(wp.xz * 5.0 + wp.y, 18) * 0.4;
        col *= 0.65 + 0.55 * lf;
        emis = c * v.sunCol.rgb * 0.12 * max(dot(-Vd, v.sun.xyz), 0.0);   // sunlight through the leaves
    } else if (mat == 16) {  // bark, wood
        col *= 0.8 + 0.3 * vnoise(vec2(hz * 3.0, wp.y * 0.6), 19);
    } else if (mat == 17) {  // rock
        col *= 0.7 + 0.45 * vnoise((top ? wp.xz : vec2(hz, wp.y)) * 0.6, 20) + 0.1 * h1(wp.xz * 4.0 + wp.y, 21);
    } else if (mat == 18) {  // lamps that only light up at night
        emis = col * (0.15 + 7.0 * smoothstep(0.1, 0.6, night)); col *= 0.4;
    } else if (mat == 20) {  // neon
        emis = col * (5.0 + 1.0 * sin(t * 3.0 + wp.x * 0.1)) * (0.4 + 0.6 * smoothstep(0.0, 0.5, night)); col *= 0.2;
    } else if (mat == 22) {  // unlit flat colour (signs, markers)
        unlit = true;
    } else if (mat == 23) {  // a house window: dark glass by day, often lit at night
        float id = hash(ivec3(ivec2(floor(wp.xz * 0.25)), int(floor(wp.y)) + 70));
        col = vec3(0.04, 0.05, 0.06); refl = 0.35; spec = 1.0; shin = 100.0;
        emis = vec3(1.0, 0.72, 0.38) * step(id, 0.55) * smoothstep(0.15, 0.7, night) * 1.4;
    }
    // the weather: wet roads go dark and glossy with puddles, snow settles on the ground, roofs and trees
    float wetK = 0.0;
    if (v.camF.w > 0.001 && !unlit && mat != 2 && N.y > 0.6) {
        bool hard = mat == 3 || mat == 4 || mat == 5; wetK = v.camF.w * (hard ? 1.0 : 0.3);
        float puddle = smoothstep(0.58, 0.72, vnoise(wp.xz * 0.16, 31) * 0.7 + vnoise(wp.xz * 0.9, 32) * 0.3) * (hard ? 1.0 : 0.0);
        float fres = 0.04 + 0.96 * pow(1.0 - max(dot(Vd, N), 0.0), 5.0);
        col *= 1.0 - 0.45 * wetK; refl = max(refl, wetK * (0.1 + 0.55 * fres) + wetK * puddle * 0.4); spec = max(spec, 1.4 * wetK); shin = mix(shin, 150.0, wetK);
        N = normalize(mix(N, vec3(0.0, 1.0, 0.0), wetK * puddle));
    }
    if (v.hld[0].w > 0.001 && N.y > 0.7 && (mat == 1 || mat == 5 || mat == 8 || mat == 9 || mat == 15 || mat == 16 || mat == 17)) {
        float s = v.hld[0].w * smoothstep(0.7, 0.95, N.y) * (0.7 + 0.3 * vnoise(wp.xz * 0.45, 33)); col = mix(col, vec3(0.88, 0.9, 0.95), s);
    }
    vec3 res;
    if (unlit) res = col;
    else {
        float sh = shadowAt();
        float ndl = max(dot(N, v.sun.xyz), 0.0);
        vec3 skyAmb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.6);
        vec3 amb = mix(v.ground.rgb, skyAmb, N.y * 0.5 + 0.5) * v.sun.w;
        float shade = mix(1.0, sh, v.sunCol.w);
        vec3 L = v.sunCol.rgb * ndl * shade + amb + pointLights(N) + headlights(N);
        res = col * L;
        if (spec > 0.0) { vec3 hv = normalize(v.sun.xyz + Vd); res += v.sunCol.rgb * spec * pow(max(dot(N, hv), 0.0), shin) * shade * (shin + 8.0) / 80.0; }
        if (refl > 0.0) { vec3 r = reflect(-Vd, N); vec3 e = env(r); if (r.y < 0.0) e = mix(e, v.ground.rgb * v.sun.w * 2.0, smoothstep(0.0, -0.2, r.y)); res = mix(res, e * mix(0.55, 1.0, shade), refl); }
        res += emis;
        if (wetK > 0.0) res += wetGlints(N, Vd) * wetK;
    }
    res = applyFog(res, rel);
    o = vec4(res, dot(rel, v.camF.xyz));
}

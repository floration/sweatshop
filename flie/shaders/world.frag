#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp; layout(location=6) in float ex;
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
float band(float x, float a, float b) { return step(a, x) * step(x, b); }

void main() {
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(wp), dFdy(wp)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 col = c; float spec = 0.0, shin = 24.0, emis = 0.0; float t = v.cam.w;
    vec3 Vd = normalize(-rel); float dist = length(rel);
    float detail = 1.0 - smoothstep(600.0, 3000.0, dist);
    if (mat == 1) {          // terrain: vertex colour, plus a patchwork of fields where ex says farmland
        float farm = clamp(ex, 0.0, 1.0);
        if (farm > 0.01) {
            vec2 q = wp.xz / 260.0; vec2 cell = floor(q + vec2(0.0, floor(q.x) * 0.37)); float r = hash(ivec3(ivec2(cell), 41));
            vec3 fc = r < 0.25 ? vec3(0.78, 0.68, 0.36) : r < 0.45 ? vec3(0.46, 0.58, 0.24) : r < 0.6 ? vec3(0.55, 0.42, 0.28) : r < 0.8 ? vec3(0.36, 0.52, 0.2) : vec3(0.62, 0.66, 0.3);
            vec2 f = fract(q + vec2(0.0, floor(q.x) * 0.37)); float edge = smoothstep(0.0, 0.03, f.x) * smoothstep(1.0, 0.97, f.x) * smoothstep(0.0, 0.03, f.y) * smoothstep(1.0, 0.97, f.y);
            float rows = 0.92 + 0.08 * sin((r > 0.5 ? wp.x : wp.z) * 1.6) * detail;
            fc = mix(vec3(0.24, 0.36, 0.14), fc * rows, edge);
            col = mix(col, fc, farm);
        }
        col *= 0.86 + 0.22 * vnoise(wp.xz / 90.0, 3) + 0.08 * (vnoise(wp.xz / 9.0, 4) - 0.5) * detail;
    } else if (mat == 2) {   // the sea: c.r carries the depth, so the shallows go turquoise
        vec2 q = wp.xz;
        vec3 wn = normalize(vec3(sin(q.x * 0.21 + t * 1.3) * 0.05 + sin(q.y * 0.13 - t * 0.9) * 0.04 + (vnoise(q * 0.3 + t * 0.3, 9) - 0.5) * 0.08 * detail, 1.0,
                                 cos(q.y * 0.17 + t * 1.1) * 0.05 + (vnoise(q * 0.27 - t * 0.25, 10) - 0.5) * 0.08 * detail)); N = wn;
        float depth = c.r * 60.0;
        vec3 deep = vec3(0.05, 0.2, 0.32), shallow = vec3(0.15, 0.55, 0.55);
        col = mix(shallow, deep, smoothstep(0.0, 25.0, depth));
        float fres = pow(1.0 - max(dot(Vd, N), 0.0), 4.0);
        col = mix(col, skyCol(reflect(-Vd, N)), 0.15 + 0.6 * fres);
        float foam = smoothstep(2.0, 0.0, depth) * (0.5 + 0.5 * sin(t * 1.5 + depth * 6.0 + vnoise(q * 0.1, 8) * 6.0));
        col = mix(col, vec3(0.95, 0.97, 1.0), foam * 0.6);
        spec = 1.5; shin = 160.0;
    } else if (mat == 3 || mat == 4 || mat == 20) {   // runways: c.rg is (along, across) 0..1, c.b the length / 2550
        float L = c.b * 2550.0, Wd = mat == 20 ? 22.0 : 30.0; float u = c.r * L, w = (c.g - 0.5) * Wd;
        if (mat == 3) {
            col = vec3(0.24, 0.24, 0.25) * (0.9 + 0.15 * vnoise(wp.xz * 0.7, 5) * detail + 0.05 * h1(wp.xz * 3.0, 6) * detail);
            float paint = 0.0; float uu = min(u, L - u);
            paint += band(abs(w), Wd * 0.5 - 1.6, Wd * 0.5 - 0.7);                                  // edge lines
            paint += band(abs(w), 0.0, 0.45) * step(0.4, fract(u / 50.0)) * step(60.0, uu);          // centre dashes
            if (uu > 6.0 && uu < 36.0) { float k = fract((w + Wd * 0.5) / 3.0); paint += band(k, 0.2, 0.8) * band(abs(w), 2.0, Wd * 0.5 - 2.5); }   // piano keys
            if (uu > 300.0 && uu < 345.0) paint += band(abs(w), 3.5, 7.5);                         // aiming blocks
            col = mix(col, vec3(0.9, 0.9, 0.86), clamp(paint, 0.0, 1.0) * 0.9);
            col *= 1.0 - 0.18 * smoothstep(0.5, 1.0, vnoise(vec2(u * 0.05, w * 0.5), 7)) * band(abs(w), 0.0, 5.0);   // rubber on the touchdown zone
            spec = 0.25; shin = 30.0;
        } else if (mat == 4) {
            col = vec3(0.36, 0.56, 0.2) * (0.92 + 0.12 * step(0.5, fract(u / 24.0)));
            col *= 0.9 + 0.18 * vnoise(wp.xz * 0.5, 8) * detail;
            float uu = min(u, L - u); if (uu < 4.0 && abs(w) > 10.0) col = vec3(0.95);
        } else {
            col = vec3(0.6, 0.54, 0.44) * (0.85 + 0.25 * vnoise(wp.xz * 1.3, 9) * detail + 0.08 * h1(wp.xz * 6.0, 10) * detail);
        }
    } else if (mat == 5 || mat == 19) {   // glow: lights, beacons, mission rings
        emis = 1.0; if (mat == 19) col *= 0.75 + 0.25 * sin(t * 4.0);
    } else if (mat == 6) {   // gloss paint
        spec = 0.5; shin = 40.0;
    } else if (mat == 7) {   // doped fabric
        spec = 0.12; shin = 10.0;
    } else if (mat == 8) {   // bare aluminium
        spec = 1.0; shin = 60.0; col *= 0.9;
    } else if (mat == 9) {   // varnished wood
        spec = 0.3; shin = 25.0;
    } else if (mat == 10) {  // glazing
        float fres = pow(1.0 - max(dot(Vd, N), 0.0), 2.0);
        col = mix(vec3(0.08, 0.12, 0.16), skyCol(reflect(-Vd, N)) * 0.8, 0.3 + 0.6 * fres); spec = 1.5; shin = 120.0;
    } else if (mat == 11) {  // foliage
        col *= 0.8 + 0.35 * vnoise(wp.xz * 0.3 + wp.y * 0.2, 12);
    } else if (mat == 12) {  // walls
        col *= 0.92 + 0.08 * h1(vec2(wp.y * 0.4, (abs(N.x) > 0.5 ? wp.z : wp.x) * 0.25), 13);
    } else if (mat == 13) {  // roofs
        col *= 0.85 + 0.15 * step(0.5, fract(wp.y * 3.0));
    } else if (mat == 14) {  // the spinning propeller: a stippled, see-through disc
        ivec2 px = ivec2(gl_FragCoord.xy); if (((px.x + px.y) & 1) == 0 || ((px.x * 3 + px.y * 5) % 7) < 3) discard;
        col *= 0.8; spec = 0.0;
    } else if (mat == 15) {  // smoke and dust: ex is the opacity, dithered
        const float bayer[16] = float[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5);
        ivec2 px = ivec2(gl_FragCoord.xy); if (clamp(ex, 0.0, 1.0) * 16.0 < bayer[(px.y & 3) * 4 + (px.x & 3)] + 0.5) discard;
        emis = 0.45; N = normalize(-rel);
    } else if (mat == 16) {  // tyres
        spec = 0.1;
    } else if (mat == 17) {  // apron concrete
        vec2 q = wp.xz / 6.0; float j = smoothstep(0.0, 0.05, fract(q.x)) * smoothstep(0.0, 0.05, fract(q.y));
        col *= (0.88 + 0.12 * h1(q, 14)) * mix(0.8, 1.0, j * detail + (1.0 - detail));
    }
    vec3 res;
    if (emis > 0.99) res = col;
    else {
        float sh = shadowAt();
        float ndl = max(dot(N, v.sun.xyz), 0.0);
        vec3 skyAmb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.5);
        vec3 amb = mix(v.ground.rgb, skyAmb, N.y * 0.5 + 0.5) * v.sun.w;
        float shade = mix(1.0, sh, v.sunCol.w);
        vec3 L = v.sunCol.rgb * ndl * shade + amb + pointLights(N);
        res = col * L;
        if (spec > 0.0) { vec3 hv = normalize(v.sun.xyz + Vd); res += v.sunCol.rgb * spec * pow(max(dot(N, hv), 0.0), shin) * shade; }
        res = mix(res, col, emis);
    }
    vec4 cl = cloudRay(rel); res = mix(res, cl.rgb, cl.a);
    float f = 1.0 - exp(-pow(dist / v.fogCol.w, 2.0));
    vec3 fogc = mix(v.fogCol.rgb, v.fogCol.rgb * 0.9 + v.sunCol.rgb * 0.1, max(dot(-Vd, v.sun.xyz), 0.0));
    res = mix(res, fogc, clamp(f, 0.0, 1.0));
    o = vec4(res, dot(rel, v.camF.xyz));
}

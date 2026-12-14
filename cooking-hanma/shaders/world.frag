#version 450
// "Seventh-generation" lighting: linear-space Blinn-Phong with Fresnel, a soft key-light shadow, hemispheric ambient,
// a fake kitchen environment in every glossy thing, wrap-lit skin and a slow creep of filth as the horror rises.
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp;
layout(location=0) out vec4 o;

float shadowAt() {
    vec3 s = sp.xyz / sp.w; vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0 || s.z > 1.0 || s.z < 0.0) return 1.0;
    float t = 1.4 / 2048.0, a = 0.0;
    for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) a += texture(shadowMap, vec3(uv + vec2(x, y) * t, s.z));
    return a / 9.0;
}
float h1(vec2 p, int s) { return hash(ivec3(ivec2(floor(p)), s)); }

void main() {
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(wp), dFdy(wp)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 Vd = normalize(-rel); float t = v.cam.w; float hor = v.misc.y;
    vec3 col = toLin(c);
    float spec = 0.08, shin = 16.0, f0 = 0.03, envK = 0.0, emis = 0.0, wrap = 0.0, ao = 1.0;
    bool top = N.y > 0.7; float hz = abs(N.x) > abs(N.z) ? wp.z : wp.x;
    vec2 wq = top ? wp.xz : vec2(hz, wp.y);
    float dirt = 0.0;
    if (mat == 1 || mat == 22) {     // glazed wall tiles with grout
        vec2 q = wq * 9.0; vec2 f = fract(q); float g = smoothstep(0.0, 0.06, f.x) * smoothstep(1.0, 0.94, f.x) * smoothstep(0.0, 0.06, f.y) * smoothstep(1.0, 0.94, f.y);
        col *= 0.93 + 0.07 * h1(q, 4); col = mix(col * 0.55, col, g);
        spec = 0.6 * g; shin = 70.0; f0 = 0.05; envK = 0.6 * g;
        dirt = smoothstep(0.55, 0.85, fbm(wq * 2.5, 30) + (1.0 - g) * 0.3);
    } else if (mat == 2) {           // butcher-block wood
        float u = top ? wp.x : hz; float w = top ? wp.z : wp.y;
        float strip = floor(w * 28.0); float grain = sin(u * 90.0 + vnoise(vec2(u * 3.0, strip), 5) * 9.0) * 0.5 + 0.5;
        col *= 0.82 + 0.18 * hash(ivec3(int(strip), 0, 6)) + 0.08 * grain;
        col *= mix(0.75, 1.0, smoothstep(0.0, 0.08, fract(w * 28.0)));
        if (top) { float sc = smoothstep(0.985, 1.0, vnoise(vec2(wp.x * 400.0, wp.z * 6.0), 8)); col *= 1.0 - sc * 0.3; }   // knife scars
        spec = 0.25; shin = 30.0; envK = 0.08;
        dirt = smoothstep(0.6, 0.9, fbm(wq * 6.0, 31));
    } else if (mat == 3) {           // brushed steel
        float br = vnoise(vec2(wq.x * 3.0, wq.y * 300.0), 9);
        col *= 0.85 + 0.2 * br; spec = 1.2; shin = 90.0; f0 = 0.6; envK = 0.9;
    } else if (mat == 4) {           // skin
        wrap = 0.5; spec = 0.25; shin = 24.0; f0 = 0.03; envK = 0.05;
        col *= 0.96 + 0.06 * vnoise(wp.xz * 300.0 + wp.y * 200.0, 10);
    } else if (mat == 5) { emis = 1.0; }
    else if (mat == 6) {             // checker vinyl floor
        vec2 q = wp.xz * 2.5; float ck = mod(floor(q.x) + floor(q.y), 2.0);
        col = mix(col, vec3(0.04), ck * 0.85); spec = 0.5; shin = 50.0; envK = 0.3; f0 = 0.04;
        dirt = smoothstep(0.45, 0.8, fbm(wp.xz * 1.5, 32));
    } else if (mat == 7) {           // fresh vegetables: wet and glossy
        col *= 0.9 + 0.15 * vnoise(wp.xz * 120.0 + wp.y * 90.0, 11); spec = 0.7; shin = 60.0; f0 = 0.04; envK = 0.25; wrap = 0.25;
    } else if (mat == 8) {           // blood
        col = vec3(0.16, 0.0, 0.005) * (0.8 + 0.4 * vnoise(wp.xz * 80.0, 12)); spec = 1.5; shin = 120.0; f0 = 0.05; envK = 0.9;
    } else if (mat == 9) {           // cloth
        float wv = sin(wq.x * 900.0) * sin(wq.y * 900.0); col *= 0.92 + 0.08 * wv; wrap = 0.35; spec = 0.03;
        dirt = smoothstep(0.55, 0.85, fbm(wq * 8.0, 33));
    } else if (mat == 10) {          // eyes and glossy black
        spec = 2.0; shin = 200.0; f0 = 0.08; envK = 1.0;
    } else if (mat == 11) {          // simmering liquid
        vec2 q = wp.xz * 40.0; float sw = fbm(q + vec2(sin(t * 0.7), cos(t * 0.6)) * 2.0, 13);
        col *= 0.75 + 0.5 * sw; spec = 1.0; shin = 80.0; f0 = 0.05; envK = 0.5;
        N = normalize(N + vec3(sin(q.x * 2.0 + t * 2.0), 0.0, cos(q.y * 2.0 - t * 1.6)) * 0.08);
    } else if (mat == 12) { emis = 1.0; }
    else if (mat == 13) {            // glazed ceramic / plastic
        spec = 0.9; shin = 90.0; f0 = 0.05; envK = 0.45;
    } else if (mat == 14) {          // ceiling
        spec = 0.0; dirt = smoothstep(0.5, 0.8, fbm(wp.xz * 2.0, 34));
    } else if (mat == 15) {          // the window
        o = vec4(skyCol(normalize(rel)) * (1.0 - hor * 0.3), dot(rel, v.camF.xyz)); return;
    } else if (mat == 16) {          // egg shell
        col *= 0.95 + 0.05 * vnoise(wp.xz * 500.0 + wp.y * 300.0, 14) - 0.08 * step(0.97, h1(wp.xz * 900.0 + wp.y * 700.0, 15)); spec = 0.2; shin = 20.0;
    } else if (mat == 17) {          // raw flesh
        col *= 0.8 + 0.3 * fbm(wp.xz * 200.0 + wp.y * 150.0, 16); wrap = 0.6; spec = 1.1; shin = 70.0; f0 = 0.04; envK = 0.35;
    } else if (mat == 18) {          // cast iron
        col *= 0.8 + 0.2 * vnoise(wq * 200.0, 17); spec = 0.5; shin = 40.0; f0 = 0.2; envK = 0.25;
    } else if (mat == 19) {          // fingernail
        spec = 0.9; shin = 80.0; envK = 0.3; wrap = 0.3;
    } else if (mat == 20) {          // bandage, soaking through
        float wv = sin(wq.x * 700.0 + wq.y * 700.0) * 0.5 + 0.5; col *= 0.9 + 0.1 * wv;
        float bl = smoothstep(0.45, 0.7, fbm(wp.xz * 150.0 + wp.y * 120.0, 18)); col = mix(col, vec3(0.25, 0.01, 0.01), bl); wrap = 0.3; spec = bl * 0.8; shin = 60.0;
    } else if (mat == 21) {          // hair
        float st = sin(hz * 700.0 + wp.y * 90.0) * 0.5 + 0.5; col *= 0.75 + 0.3 * st; spec = 0.5; shin = 40.0;
    } else if (mat == 23) {          // a cook's knife edge: very shiny
        spec = 2.0; shin = 160.0; f0 = 0.7; envK = 1.1;
    }
    // filth creeps in: grime in the grout and on the wood, smears of something dark
    if (hor > 0.01 && dirt > 0.0) {
        vec3 grime = mix(vec3(0.05, 0.04, 0.02), vec3(0.09, 0.005, 0.005), smoothstep(0.4, 0.7, vnoise(wp.xz * 3.0 + wp.y * 2.0, 40)));
        float k = dirt * smoothstep(0.0, 1.0, hor) * 0.85; col = mix(col, grime, k); spec *= 1.0 - k * 0.5;
    }
    vec3 res;
    if (emis > 0.5) res = col * (mat == 12 ? 1.0 : 3.0);
    else {
        float sh = mix(1.0, shadowAt(), v.sunCol.w);
        vec3 L = v.sun.xyz; float ndl0 = dot(N, L);
        float ndl = max((ndl0 + wrap) / (1.0 + wrap), 0.0);
        vec3 sunC = toLin(v.sunCol.rgb) * 2.2;
        vec3 amb = mix(toLin(v.ground.rgb), toLin(v.fogCol.rgb), N.y * 0.5 + 0.5) * v.sun.w;
        vec3 diff = sunC * ndl * sh + amb;
        if (wrap > 0.3) diff += sunC * vec3(0.35, 0.06, 0.03) * max(0.0, 1.0 - abs(ndl0) * 2.5) * sh * wrap;   // a red edge where light falls off skin
        vec3 specC = vec3(0.0);
        vec3 hv = normalize(L + Vd); float fres = f0 + (1.0 - f0) * pow(1.0 - max(dot(N, Vd), 0.0), 5.0);
        specC += sunC * spec * pow(max(dot(N, hv), 0.0), shin) * (shin + 8.0) / 25.0 * max(ndl0, 0.0) * sh * (0.25 + fres);
        for (int i = 0; i < 16; i++) {
            if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l / v.lp[i].w); a *= a; vec3 ld = d / max(l, 1e-3);
            vec3 lc = toLin(v.lc[i].rgb) * 2.0;
            diff += lc * a * max((dot(N, ld) + wrap) / (1.0 + wrap), 0.0);
            vec3 h2 = normalize(ld + Vd); specC += lc * a * spec * pow(max(dot(N, h2), 0.0), shin) * (shin + 8.0) / 25.0 * (0.25 + fres);
        }
        res = col * diff * ao + specC;
        if (envK > 0.0) res += envCol(reflect(-Vd, N)) * envK * fres * mix(vec3(1.0), col * 2.0, f0 > 0.3 ? 0.6 : 0.0);
        if (mat == 4 || mat == 17) res += col * vec3(0.5, 0.12, 0.08) * 0.08;   // a touch of light scattered through skin
    }
    float d = length(rel);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 2.0));
    res = mix(res, toLin(v.fogCol.rgb) * 0.4, clamp(f, 0.0, 1.0));
    o = vec4(res, dot(rel, v.camF.xyz));
}

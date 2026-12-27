#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
// Every building material is shaded procedurally from the position inside its own piece (lc.xyz, x = the long
// axis, z = the thin one), which face it is (lc.w) and the piece's half size (hh.xyz, hh.w = a per-piece seed).
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp;
layout(location=6) in vec4 lc; layout(location=7) flat in vec4 hh; layout(location=8) flat in float ab;
layout(location=0) out vec4 o;

float shadowAt() {
    vec3 s = sp.xyz / sp.w; vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0 || s.z > 1.0 || s.z < 0.0) return 1.0;
    float t = 1.0 / 4096.0, a = 0.0;
    a += texture(shadowMap, vec3(uv + vec2(-0.7, -0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 0.7, -0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2(-0.7,  0.7) * t, s.z));
    a += texture(shadowMap, vec3(uv + vec2( 0.7,  0.7) * t, s.z));
    return a * 0.25;
}
vec3 pointLights(vec3 N) {
    vec3 s = vec3(0);
    for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 d = v.lp[i].xyz - rel; float l = length(d); float a = max(0.0, 1.0 - l / v.lp[i].w); s += v.lc[i].rgb * a * a * (0.3 + 0.7 * max(0.0, dot(N, d / max(l, 1e-3)))); }
    return s;
}
// How many meters one pixel covers here, and the surface position the grain is made from (h1 is always handed a multiple of it,
// which tells how fine the grain is). Grain finer than a pixel would only sparkle, so it fades to its average.
float g_px = 0.0; vec2 g_b = vec2(1.0);
float h1(vec2 p, int s) { float fr = length(p) / max(length(g_b), 1e-5); return mix(hash(ivec3(ivec2(floor(p)), s)), 0.5, smoothstep(0.35, 1.2, fr * g_px)); }
float bayer() { const float b[16] = float[16](0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5); ivec2 q = ivec2(gl_FragCoord.xy) & 3; return (b[q.y * 4 + q.x] + 0.5) / 16.0; }

void main() {
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(wp), dFdy(wp)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 col = c; float spec = 0.0, shin = 24.0, emis = 0.0; float t = v.cam.w; vec3 glow = vec3(0);
    vec3 Vd = normalize(-rel);
    vec3 L = lc.xyz; int fa = int(lc.w + 0.5); vec3 H = hh.xyz; int sd = int(hh.w * 1000.0);
    // the two axes lying in this face, and how far this point is from the face's nearest edge
    int ia = fa == 0 ? 1 : 0, ib = fa == 2 ? 1 : 2;
    vec2 uv = vec2(L[ia], L[ib]); float edge = min(H[ia] - abs(L[ia]), H[ib] - abs(L[ib]));
    float pr1 = hash(ivec3(sd, 1, 0)), pr2 = hash(ivec3(sd, 2, 0)), pr3 = hash(ivec3(sd, 3, 0));
    g_px = length(rel) * 2.0 * v.camU.w / v.misc.w / max(abs(dot(Vd, N)), 0.2); g_b = mat == 1 || mat == 14 ? wp.xz : uv;
    float jk = clamp(0.012 / max(g_px, 1e-5), 0.0, 1.0);   // joints and edges thinner than a pixel get paler, not dotted
    bool solid = (mat >= 2 && mat <= 10) || (mat >= 22 && mat <= 39);
    float alpha = 1.0; bool additive = false; bool blended = mat == 9 || mat == 11 || mat == 12 || mat == 15;
    if (mat == 1) {          // the dirt pad: packed earth, tire ruts, gravel
        col *= 0.8 + 0.3 * vnoise(wp.xz * 0.6, 3) + 0.12 * h1(wp.xz * 30.0, 4);
        if (h1(wp.xz * 14.0, 5) > 0.93) col = mix(col, vec3(0.62, 0.6, 0.56), 0.6);
    } else if (mat == 14) {  // grass
        col *= 0.75 + 0.35 * vnoise(wp.xz * 0.35, 6) + 0.15 * h1(wp.xz * 22.0, 7);
    } else if (mat == 2 || mat == 10) {   // sawn lumber (SPF) and plywood
        if (mat == 2 || fa == 2) {
            vec2 pith = vec2((pr1 - 0.5) * 2.0 * H.y, (pr2 > 0.5 ? 1.0 : -1.0) * (H.z + 0.01 + pr3 * 0.08));
            if (mat == 10) pith = vec2(pr1 * 3.0, H.z + 0.3 + pr2);
            vec2 q = vec2(L.y, L.z) - pith; float wav = 0.004 * sin(L.x * 2.7 + pr1 * 20.0) + 0.003 * vnoise(vec2(L.x * 1.5, L.y * 30.0), 8);
            float r = length(q) + wav; float ring = fract(r * (mat == 10 ? 26.0 : 42.0));
            col *= mix(1.0, 0.74, smoothstep(0.62, 0.92, ring)) * (0.92 + 0.12 * vnoise(vec2(L.x * 0.8, r * 60.0), 9));
            // a knot or two
            for (int k = 0; k < 2; k++) { float kx = (hash(ivec3(sd, 10 + k, 0)) - 0.5) * 1.8 * H.x; float ky = (hash(ivec3(sd, 12 + k, 0)) - 0.5) * 1.6 * H.y;
                if (hash(ivec3(sd, 14 + k, 0)) < 0.55) { float d = length(vec2((L.x - kx) * 0.6, (L.y - ky) * 1.3)); col = mix(col, vec3(0.36, 0.24, 0.12), smoothstep(0.016, 0.008, d) * (fa == 0 ? 0.0 : 0.85)); } }
            if (fa == 0) col *= 0.88;   // end grain drinks the light
        } else {   // plywood edge: the plies
            float ply = floor((L.z + H.z) / (2.0 * H.z) * 5.0); col *= mod(ply, 2.0) < 0.5 ? 0.95 : 0.78;
        }
        if (ab > 0.01) { float cr = vnoise(uv * 38.0 + t * 0.6, 21); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr) * (0.6 + 0.4 * sin(t * 7.0 + cr * 12.0)); }
    } else if (mat == 3) {   // OSB: pressed strands
        if (fa == 2) {
            float best = 0.0, shade = 1.0;
            for (int k = 0; k < 3; k++) { float a = float(k) * 2.1 + pr1 * 6.0; mat2 R = mat2(cos(a), sin(a), -sin(a), cos(a)); vec2 q = R * uv * vec2(14.0, 46.0) + vec2(float(k) * 7.3, 0.0);
                vec2 cell = floor(q); q.x += hash(ivec3(ivec2(cell.y, k), 31)) * 3.0; cell = floor(q); float hv = hash(ivec3(ivec2(cell), 32 + k)); if (hv > best) { best = hv; shade = 0.72 + 0.42 * hash(ivec3(ivec2(cell), 40 + k)); } }
            col *= shade; col *= 0.9 + 0.15 * h1(uv * 160.0, 41);
        } else col *= 0.8 + 0.25 * h1(uv * 220.0, 42);
        if (ab > 0.01) { float cr = vnoise(uv * 40.0 + t * 0.5, 22); glow = vec3(1.0, 0.3, 0.05) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr) * (0.6 + 0.4 * sin(t * 6.0 + cr * 9.0)); }
    } else if (mat == 4) {   // gypsum board: paper faces, chalky edges
        if (fa == 2) col *= 0.97 + 0.04 * vnoise(uv * 25.0, 43);
        else { col = vec3(0.82, 0.81, 0.78) * (0.9 + 0.12 * h1(uv * 300.0, 44)); if (abs(L.z) > H.z * 0.82) col = c * 0.95; }
    } else if (mat == 5) {   // concrete block: rough grey face, mortar joints, two cores through the bed faces
        col *= 0.82 + 0.26 * h1(uv * 260.0, 45) + 0.1 * vnoise(uv * 18.0, 46);
        if (fa == 1) { float cx = abs(abs(L.x) - H.x * 0.5); if (cx < H.x * 0.3 && abs(L.z) < H.z * 0.62) col *= 0.32; }
        if (edge < 0.0095) col = mix(col, vec3(0.7, 0.68, 0.63) * (0.85 + 0.2 * h1(uv * 400.0, 47)), 0.85 * jk);
    } else if (mat == 6) {   // brick (a big piece is a panel of laid brick: courses from the world height, running bond)
        col *= 0.85 + 0.25 * h1(uv * 240.0, 48) + 0.08 * vnoise(uv * 30.0, 49);
        if (max(H.x, max(H.y, H.z)) > 0.25 && abs(N.y) < 0.7) {
            float cy = wp.y / 0.0677, row = floor(cy); vec3 tg = normalize(cross(vec3(0.0, 1.0, 0.0), N)); float al = dot(wp, tg) / 0.2032 + 0.5 * mod(row, 2.0);
            col *= 0.8 + 0.35 * mix(hash(ivec3(int(floor(al)), int(row), 77)), 0.5, smoothstep(0.03, 0.09, g_px));
            if (fract(cy) < 0.13 || fract(al) < 0.045) col = mix(col, vec3(0.72, 0.7, 0.66) * (0.85 + 0.2 * h1(uv * 400.0, 50)), mix(jk * jk, 1.0, step(0.999, jk)));
        } else col *= 0.8 + 0.3 * pr1;
        if (edge < 0.0095) col = mix(col, vec3(0.72, 0.7, 0.66) * (0.85 + 0.2 * h1(uv * 400.0, 50)), 0.9 * jk);
    } else if (mat == 7) {   // concrete: aggregate speckle, little bug holes; wet concrete is dark and shiny
        col *= 0.86 + 0.16 * h1(uv * 320.0, 51) + 0.08 * vnoise(uv * 6.0, 52);
        if (h1(uv * 60.0, 53) > 0.985) col *= 0.55;
        if (ab > 0.01) { col *= 1.0 - 0.45 * ab; spec = 0.9 * ab; shin = 60.0; }
    } else if (mat == 8) {   // steel
        col *= 0.85 + 0.2 * vnoise(vec2(L.x * 3.0, (L.y + L.z) * 40.0), 54); spec = 0.7; shin = 40.0;
        if (ab > 0.01) glow = vec3(1.0, 0.25, 0.05) * ab * ab * 2.0;
    } else if (mat == 9) {   // glass: see-through (blended), reflects the sky
        float fres = pow(1.0 - max(dot(Vd, N), 0.0), 3.0);
        col = mix(col * 0.35, skyCol(reflect(-Vd, N)), 0.35 + 0.55 * fres); spec = 1.5; shin = 120.0;
        alpha = clamp(ab * 0.75 + 0.5 * fres, 0.0, 1.0);
        if (edge < 0.006) { col = c * 0.6; alpha = 1.0; }
    } else if (mat == 11) {  // fire, sparks, flashes: emissive and added on, round soft billboards when lc.w is 9
        alpha = 1.0;
        if (fa == 9) { float r = length(lc.xy); if (r > 1.0) discard; alpha = (1.0 - r * r); alpha *= alpha; }
        emis = 1.0; col *= 1.0; additive = true;
    } else if (mat == 12) {  // smoke and dust: soft puffs
        float r = length(lc.xy); if (r > 1.0) discard;
        alpha = clamp(ab * (1.0 - r * r) * (0.75 + 0.5 * vnoise(lc.xy * 2.5 + vec2(hh.w * 50.0), 55)), 0.0, 1.0);
        vec3 amb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.5) * v.sun.w * 1.3 + v.sunCol.rgb * 0.55 + pointLights(vec3(0, 1, 0));
        col = col * amb; emis = 2.0;
    } else if (mat == 13) {  // machine paint
        spec = 0.7; shin = 50.0; col *= 0.92 + 0.1 * vnoise(uv * 8.0, 56);
    } else if (mat == 15) {  // the placement ghost
        alpha = 0.42;
        if (edge < 0.012) { col = vec3(1.0); alpha = 0.9; } emis = 1.0; col *= 1.1;
    } else if (mat == 22) {  // corrugated steel: ribs along the length, galvanised spangle
        float rib = sin(L.y * 2.0 * 3.14159 / 0.0675) * (1.0 - smoothstep(0.012, 0.034, g_px));
        col *= 0.82 + 0.22 * rib * (fa == 2 ? 1.0 : 0.3) + 0.08 * vnoise(uv * 50.0, 60); spec = 0.8; shin = 30.0;
        if (ab > 0.01) glow = vec3(1.0, 0.25, 0.05) * ab * ab * 2.0;
    } else if (mat == 23) {  // granite: salt and pepper, chiselled faces
        float g = h1(uv * 300.0, 61); col *= 0.78 + 0.3 * vnoise(uv * 9.0, 62); if (g > 0.86) col = mix(col, vec3(0.92, 0.9, 0.86), 0.6); else if (g < 0.1) col *= 0.45;
        col *= 0.9 + 0.12 * vnoise(uv * 60.0, 63);
        if (edge < 0.012) col = mix(col, vec3(0.66, 0.64, 0.6) * (0.85 + 0.2 * h1(uv * 400.0, 64)), 0.8 * jk);
    } else if (mat == 24) {  // glass block: a thick clear pane with a waffle pattern and a mortar rim
        vec2 f = abs(fract(uv / 0.05) - 0.5); float wv = smoothstep(0.3, 0.5, max(f.x, f.y));
        float fres = pow(1.0 - max(dot(Vd, N), 0.0), 2.0);
        col = mix(col * (0.55 + 0.3 * wv), skyCol(reflect(-Vd, N)) * 0.9, 0.3 + 0.4 * fres); spec = 1.2; shin = 90.0;
        if (edge < 0.0095) col = mix(col, vec3(0.72, 0.7, 0.66) * (0.85 + 0.2 * h1(uv * 400.0, 65)), 0.9);
    } else if (mat == 25) {  // straw bale: stalks along the bale, two twine bands
        col *= 0.75 + 0.35 * vnoise(vec2(L.x * 8.0, (L.y + L.z) * 160.0), 66) + 0.1 * h1(uv * 200.0, 67);
        if (fa != 0 && abs(abs(L.x) - H.x * 0.5) < 0.012) col = vec3(0.35, 0.28, 0.2);
        if (ab > 0.01) { float cr = vnoise(uv * 30.0 + t * 0.8, 68); glow = vec3(1.0, 0.35, 0.06) * ab * ab * 3.5 * smoothstep(0.4, 0.8, cr); }
    } else if (mat == 26) {  // foam board: flat color, printed lines
        col *= 0.95 + 0.06 * h1(uv * 120.0, 69); if (fa == 2 && abs(fract(L.x / 0.3048) - 0.5) < 0.01) col *= 0.75;
        if (ab > 0.01) { col *= 1.0 - 0.7 * ab; glow = vec3(1.0, 0.4, 0.1) * ab * ab * 2.0 * smoothstep(0.5, 0.9, vnoise(uv * 25.0 + t, 70)); }
    } else if (mat == 27) {  // glulam: lumber with glue lines every 1-1/2"
        col *= 0.92 + 0.12 * vnoise(vec2(L.x * 0.8, L.y * 60.0 + pr1 * 9.0), 71);
        float lam = fract((L.y + H.y) / 0.0381); if (fa != 1) { if (lam < 0.05) col *= 0.62; col *= 0.94 + 0.1 * hash(ivec3(int((L.y + H.y) / 0.0381), sd, 72)); }
        if (fa == 0) col *= 0.88;
        if (ab > 0.01) { float cr = vnoise(uv * 38.0 + t * 0.6, 73); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat == 28) {  // sandbag: woven sack, rounded
        vec2 q = abs(uv) / vec2(H[ia], H[ib]); float bulge = 1.0 - 0.35 * pow(max(q.x, q.y), 4.0);
        col *= bulge * (0.85 + 0.2 * step(0.5, fract(uv.x * 220.0)) * step(0.5, fract(uv.y * 220.0)) + 0.1 * vnoise(uv * 12.0, 74));
    } else if (mat == 29) {  // aluminum: brushed along the extrusion, bright
        col *= 0.88 + 0.14 * vnoise(vec2(L.x * 2.0, (L.y + L.z) * 300.0), 80); spec = 1.0; shin = 60.0;
        if (ab > 0.01) glow = vec3(1.0, 0.35, 0.1) * ab * ab * 1.5;
    } else if (mat == 30) {  // marble: white with soft grey veins
        vec2 q = uv * 7.0 + vec2(pr1 * 20.0, pr2 * 20.0); float vn = abs(sin(q.x * 1.3 + q.y * 0.7 + 4.0 * vnoise(q * 0.8, 81)));
        col *= 0.93 + 0.07 * vnoise(uv * 30.0, 82); col = mix(col, vec3(0.5, 0.52, 0.55), smoothstep(0.08, 0.0, vn) * 0.6); spec = 0.6; shin = 70.0;
        if (edge < 0.004) col *= 0.85;
    } else if (mat == 31) {  // limestone: cream, fine pores, the odd fossil fleck
        col *= 0.88 + 0.12 * vnoise(uv * 12.0, 83) + 0.06 * h1(uv * 280.0, 84); if (h1(uv * 90.0, 85) > 0.99) col *= 0.7;
        if (edge < 0.008) col = mix(col, vec3(0.78, 0.75, 0.68) * (0.85 + 0.2 * h1(uv * 400.0, 86)), 0.85 * jk);
    } else if (mat == 32) {  // hollow clay tile: scored orange face, cells through the ends
        col *= 0.85 + 0.2 * pr1 + 0.1 * h1(uv * 200.0, 87); if (fa != 0 && fract(uv.y / 0.025) < 0.12) col *= 0.82;
        if (fa == 0) { vec2 cq = fract(vec2(L.y, L.z) / 0.05); if (cq.x > 0.2 && cq.x < 0.8 && cq.y > 0.2 && cq.y < 0.8) col *= 0.3; }
        if (edge < 0.0095) col = mix(col, vec3(0.72, 0.7, 0.66), 0.85);
    } else if (mat == 33) {  // pine log: rounded bark sides, rings on the ends
        if (fa == 0) { float r = length(vec2(L.y, L.z)); col = vec3(0.82, 0.68, 0.48) * (0.85 + 0.15 * step(0.5, fract(r * 60.0))); if (r > min(H.y, H.z) * 0.9) col = vec3(0.35, 0.25, 0.17); }
        else { float q = abs(L[fa == 1 ? 2 : 1]) / H[fa == 1 ? 2 : 1]; col *= (0.65 + 0.35 * sqrt(max(0.0, 1.0 - q * q))) * (0.75 + 0.35 * vnoise(vec2(L.x * 12.0, q * 8.0 + pr1 * 9.0), 88)); }
        if (ab > 0.01) { float cr = vnoise(uv * 30.0 + t * 0.6, 89); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat == 34) {  // CLT: big flat faces of boards, five plies on the edges
        if (fa == 2) { col *= 0.9 + 0.1 * hash(ivec3(int((L.y + H.y) / 0.14), sd, 90)) + 0.06 * vnoise(vec2(L.x * 1.5, L.y * 40.0), 91); if (fract((L.y + H.y) / 0.14) < 0.03) col *= 0.8; }
        else { float ply = floor((L.z + H.z) / (2.0 * H.z) * 5.0); col *= mod(ply, 2.0) < 0.5 ? 0.97 : 0.8; }
        if (ab > 0.01) { float cr = vnoise(uv * 30.0 + t * 0.6, 92); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat == 35) {  // copper: bright where new, blotches of green patina
        float pt = smoothstep(0.45, 0.7, vnoise(uv * 4.0 + vec2(pr1 * 10.0), 93)); col = mix(col, vec3(0.38, 0.62, 0.52), pt); spec = mix(1.0, 0.2, pt); shin = 40.0;
        if (ab > 0.01) glow = vec3(1.0, 0.3, 0.08) * ab * ab * 1.5;
    } else if (mat == 36) {  // upholstery: soft weave, darker toward the seams
        vec2 q = abs(uv) / vec2(H[ia], H[ib]); col *= 1.0 - 0.25 * pow(max(q.x, q.y), 6.0);
        col *= 0.88 + 0.1 * step(0.5, fract((uv.x + uv.y) * 90.0)) + 0.08 * vnoise(uv * 14.0, 94);
        if (ab > 0.01) { float cr = vnoise(uv * 30.0 + t * 0.8, 95); glow = vec3(1.0, 0.35, 0.06) * ab * ab * 3.5 * smoothstep(0.4, 0.8, cr); }
    } else if (mat == 37) {  // strip flooring: 3" boards with staggered ends
        if (fa == 2) { float bw = 0.0762, r = floor((L.y + H.y) / bw), al = (L.x + H.x) / 1.1 + hash(ivec3(int(r), sd, 96)); col *= 0.8 + 0.32 * hash(ivec3(int(r), int(floor(al)), 97));
            col *= 0.93 + 0.1 * vnoise(vec2(L.x * 2.0, L.y * 90.0), 98); if (fract((L.y + H.y) / bw) < 0.05 || fract(al) < 0.004) col *= 0.55; spec = 0.25; shin = 50.0; }
        if (ab > 0.01) { float cr = vnoise(uv * 38.0 + t * 0.6, 99); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat == 38) {  // casework: doors, cabinets, table tops; a wide front gets door lines and pulls
        col *= 0.93 + 0.08 * vnoise(vec2(L.x * 40.0, L.y * 4.0) + pr1 * 9.0, 100); spec = 0.2; shin = 40.0;
        if (min(H[ia], H[ib]) > 0.12 && min(H.y, H.z) > 0.12) {
            float n0 = max(1.0, floor(2.0 * H[ia] / 0.42 + 0.5)); float cw = 2.0 * H[ia] / n0, cx = fract((uv.x + H[ia]) / cw) * cw; float dx = min(cx, cw - cx), dy = H[ib] - abs(uv.y);
            float d = min(dx, dy); if (d < 0.004) col *= 0.45; else if (d > 0.05 && d < 0.056) col *= 0.75; }
        if (ab > 0.01) { float cr = vnoise(uv * 34.0 + t * 0.6, 101); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat == 39) {  // enamel, porcelain, screens: smooth and shiny
        col *= 0.97 + 0.03 * vnoise(uv * 6.0, 102); spec = 0.9; shin = 80.0; if (edge > 0.012 && edge < 0.016) col *= 0.85;
    } else if (mat >= 40 && mat <= 48) {   // cladding on a board or sheet: lap siding, shingles, board and batten. up = the piece's own axis that points up the wall or roof
        int up = (mat - 40) % 3, kind = (mat - 40) / 3; col *= 0.93 + 0.1 * vnoise(uv * 5.0 + vec2(pr1 * 9.0), 103);
        if (fa != up) { int sx = ia == up ? ib : ia; float hy = L[up] + H[up], x = L[sx] + H[sx];
            if (kind == 0) { float w = 2.0 * H[up] / max(1.0, floor(2.0 * H[up] / 0.127 + 0.5)), f = fract(hy / w), k = 1.0 - smoothstep(0.03, 0.09, g_px); col *= 1.0 - k * (0.42 * smoothstep(0.14, 0.0, min(f, 1.0 - f)) + 0.06 * f); }
            else if (kind == 1) { float r = floor(hy / 0.14), f = fract(hy / 0.14), al = x / 0.3 + 0.5 * mod(r, 2.0), k = 1.0 - smoothstep(0.04, 0.12, g_px);
                col *= mix(1.0, 0.74 + 0.44 * hash(ivec3(int(floor(al)), int(r), sd)), k); if (f < 0.1 || f > 0.9 || fract(al) < 0.04) col *= mix(1.0, 0.6, k); }
            else { float f = fract(x / 0.3), k = 1.0 - smoothstep(0.04, 0.12, g_px); col *= mix(1.0, 0.86 + 0.2 * hash(ivec3(int(floor(x / 0.3)), sd, 104)), k); if (f < 0.13) col *= 1.0 + 0.12 * k; else if (f < 0.17 || f > 0.97) col *= mix(1.0, 0.55, k); } }
        if (ab > 0.01) { float cr = vnoise(uv * 38.0 + t * 0.6, 105); glow = vec3(1.0, 0.32, 0.06) * ab * ab * 3.0 * smoothstep(0.45, 0.8, cr); }
    } else if (mat >= 49 && mat <= 51) {   // curtain wall: a band of windows for every story, bays five feet wide, a few rooms lit
        int up = mat - 49; float thin = min(H.x, min(H.y, H.z));
        if (fa != up && H[fa] < thin * 1.5 + 0.01 || H.z > 2.0) { int sx = ia == up ? ib : ia; if (fa == up) { col *= 0.4; } else {
            float hy = (L[up] + H[up]) / 3.81, x = (L[sx] + H[sx]) / 1.524, f = fract(hy), g = fract(x); int st = int(floor(hy)), by = int(floor(x));
            float kf = 1.0 - smoothstep(0.5, 2.4, g_px), kb = 1.0 - smoothstep(0.2, 0.9, g_px);   // from far off the lines run together
            float band = f < 0.24 ? 1.0 : 0.0, rib = g < 0.06 || g > 0.94 ? 1.0 : 0.0; float win = mix(0.76, 1.0 - band, kf);
            float fres = pow(1.0 - max(dot(Vd, N), 0.0), 3.0); vec3 sky = skyCol(reflect(-Vd, N)); float tone = mix(1.0, 0.82 + 0.36 * hash(ivec3(by, st, sd)), kb);
            vec3 pane = mix(col * 0.62 * tone, sky * (0.45 + 0.55 * col), 0.42 + 0.5 * fres); float lit = hash(ivec3(by / 2, st, sd + 7)); if (lit > 0.93) pane = mix(pane, vec3(1.0, 0.86, 0.55), 0.55 * kb);
            col = mix(mix(col * 0.42, vec3(0.75), 0.12), pane, win); col = mix(col, vec3(0.8, 0.81, 0.82) * (0.5 + 0.5 * col), rib * kb * 0.7); spec = 1.1 * win; shin = 90.0; } }
        else col *= 0.55;
    } else if (mat == 18) {  // rubber, tracks
        col *= 0.8 + 0.3 * step(0.5, fract(L.x * 7.0)); spec = 0.1;
    } else if (mat == 19) {  // wire rope
        spec = 0.6; shin = 30.0;
    } else if (mat == 20) {  // tree canopy
        col *= 0.6 + 0.6 * vnoise(uv * 3.0 + vec2(hh.w * 10.0), 57) * (0.7 + 0.5 * h1(uv * 9.0, 58));
    } else if (mat == 21) {  // bark
        col *= 0.75 + 0.35 * vnoise(vec2(uv.x * 30.0, uv.y * 3.0), 59);
    }
    // a little bevel darkening on the edges of every building piece, so stacked parts read
    if (solid && mat != 9) col *= mix(mix(1.0, 0.72, jk), 1.0, smoothstep(0.0, 0.007, edge));
    vec3 res;
    if (emis > 1.5) res = col;
    else if (emis > 0.5) res = col;
    else {
        float sh = shadowAt();
        float ndl = max(dot(N, v.sun.xyz), 0.0);
        vec3 skyAmb = mix(v.fogCol.rgb, v.skyTop.rgb, 0.5);
        vec3 amb = mix(v.ground.rgb, skyAmb, N.y * 0.5 + 0.5) * v.sun.w;
        float shade = mix(1.0, sh, v.sunCol.w);
        vec3 Lt = v.sunCol.rgb * ndl * shade + amb + pointLights(N);
        res = col * Lt;
        if (spec > 0.0) { vec3 hv = normalize(v.sun.xyz + Vd); res += v.sunCol.rgb * spec * pow(max(dot(N, hv), 0.0), shin) * shade; }
    }
    res += glow;
    float d = length(rel);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 2.0));
    res = mix(res, v.fogCol.rgb, clamp(f, 0.0, 1.0));
    if (blended) o = vec4(res * alpha, additive ? 0.0 : alpha);   // premultiplied: fire adds on, smoke and glass cover
    else o = vec4(res, dot(rel, v.camF.xyz));
}

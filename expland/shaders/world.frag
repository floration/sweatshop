#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp; layout(location=6) in vec4 op;
layout(location=0) out vec4 o;

// materials (src/world.h has the same list)
// 1 grass  2 asphalt  3 paving  4 wood siding  5 brick  6 concrete  7 glass curtain wall  8 roof shingles  9 glossy paint
// 10 unlit  11 dirt / rubble  12 rubber  13 matte  14 metal  15 leaves  16 road paint  17 stucco      +32: wall with a window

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
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(wp), dFdy(wp)); if (dot(Ng, rel) > 0.0) Ng = -Ng; if (dot(N, Ng) < 0.0) N = -N;
    vec3 col = c; float spec = 0.0, shin = 24.0, emis = 0.0; float t = v.cam.w;
    vec3 Vd = normalize(-rel);
    int m = mat; bool win = false; if (m >= 32) { m -= 32; win = true; }
    // the face's own axes, from the un-toppled position so patterns stay glued to the walls
    vec3 an = abs(normalize(n));
    bool top = an.y > 0.7;
    float bs = op.w;
    vec2 fq = top ? op.xz : vec2(an.x > an.z ? op.z : op.x, op.y);   // face coordinates in metres
    vec2 bq = fq / bs; vec2 bf = fract(bq); ivec3 cell = ivec3(floor(op.xyz / bs + 0.001));
    bool wall = m == 4 || m == 5 || m == 6 || m == 7 || m == 17;
    if (m == 1) {            // grass
        col *= 0.82 + 0.28 * vnoise(wp.xz * 0.9, 3) + 0.1 * h1(wp.xz * 9.0, 4);
        vec2 cl = floor(wp.xz * 2.0); if (hash(ivec3(ivec2(cl), 31)) > 0.985) col *= 1.25;
    } else if (m == 2) {     // asphalt
        col *= 0.85 + 0.25 * h1(wp.xz * 14.0, 5) + 0.1 * vnoise(wp.xz * 0.4, 6);
        spec = 0.12; shin = 12.0;
    } else if (m == 3) {     // paving slabs
        vec2 f = fract(wp.xz * 0.5); float g = smoothstep(0.0, 0.04, f.x) * smoothstep(0.0, 0.04, f.y);
        col *= (0.9 + 0.12 * h1(wp.xz * 0.5, 7)) * mix(0.75, 1.0, g);
    } else if (m == 4) {     // wood siding: overlapping boards
        float u = top ? fq.x : fq.y; float pl = fract(u * 4.0);
        col *= 0.88 + 0.12 * hash(ivec3(int(floor(u * 4.0)), cell.x + cell.z, 12)) - 0.18 * smoothstep(0.75, 1.0, pl);
    } else if (m == 5) {     // brick
        float row = floor(fq.y * 5.0); float uu = fq.x * 2.2 + mod(row, 2.0) * 0.5;
        if (top) { row = floor(fq.y * 5.0); }
        float m1 = smoothstep(0.0, 0.1, fract(fq.y * 5.0)) * smoothstep(1.0, 0.9, fract(fq.y * 5.0)), m2 = smoothstep(0.0, 0.06, fract(uu)) * smoothstep(1.0, 0.94, fract(uu));
        col *= 0.82 + 0.24 * hash(ivec3(int(floor(uu)), int(row), 13));
        col = mix(col * 0.5 + vec3(0.32, 0.3, 0.28), col, m1 * m2);
    } else if (m == 6) {     // concrete panels
        col *= 0.84 + 0.2 * vnoise(fq * 2.5, 20) + 0.06 * h1(fq * 30.0, 21);
        col *= 1.0 - 0.25 * (1.0 - smoothstep(0.0, 0.03, min(min(bf.x, 1.0 - bf.x), min(bf.y, 1.0 - bf.y))));
    } else if (m == 7) {     // glass curtain wall with mullions
        if (!top) {
            vec2 g = fract(fq / (bs * 0.5)); float mull = 1.0 - smoothstep(0.0, 0.06, min(min(g.x, 1.0 - g.x), min(g.y, 1.0 - g.y)));
            vec3 refl = skyCol(reflect(-Vd, N));
            vec3 gl = mix(col * 0.55, refl, 0.5);
            if (v.skyTop.w > 0.5 && hash(cell + ivec3(0, 0, 77)) > 0.45) gl = mix(gl, vec3(1.0, 0.86, 0.55), 0.85);
            col = mix(gl, vec3(0.75, 0.78, 0.8), mull);
            spec = 1.0; shin = 80.0;
            if (v.skyTop.w > 0.5 && mull < 0.5 && hash(cell + ivec3(0, 0, 77)) > 0.45) emis = 1.0;
        } else col *= 0.6;
    } else if (m == 8) {     // roof shingles
        vec2 q = top ? wp.xz : fq; float row = floor(q.y * 3.0);
        col *= 0.8 + 0.25 * hash(ivec3(int(floor(q.x * 3.0 + row * 0.5)), int(row), 14)) - 0.2 * smoothstep(0.8, 1.0, fract(q.y * 3.0));
    } else if (m == 9) {     // glossy paint
        spec = 0.8; shin = 60.0;
    } else if (m == 10) {    // lights
        emis = 1.0;
    } else if (m == 11) {    // dirt and rubble
        col *= 0.8 + 0.35 * vnoise(wp.xz * 3.0, 22) * h1(wp.xz * 11.0, 23);
    } else if (m == 12) {    // rubber
        spec = 0.1;
    } else if (m == 14) {    // metal
        spec = 0.9; shin = 40.0; col *= 0.9 + 0.1 * vnoise(wp.xz * 8.0 + wp.y, 24);
    } else if (m == 15) {    // leaves
        col *= 0.65 + 0.5 * vnoise(vec2(wp.x + wp.z, wp.y) * 3.0, 25) * (0.7 + 0.3 * h1(wp.xz * 7.0 + wp.y, 26));
    } else if (m == 17) {    // stucco
        col *= 0.9 + 0.12 * vnoise(fq * 6.0, 27) + 0.05 * h1(fq * 40.0, 28);
    }
    if (wall && m != 7) {    // blocks read as blocks: a soft groove at every block seam
        float e = min(min(bf.x, 1.0 - bf.x), min(bf.y, 1.0 - bf.y)) * bs;
        col *= 0.82 + 0.18 * smoothstep(0.0, 0.06, e);
    }
    if (win && !top) {       // a window in the middle of the block face
        vec2 w = bf; float inX = step(0.22, w.x) * step(w.x, 0.78), inY = step(0.25, w.y) * step(w.y, 0.82);
        float fr = step(0.17, w.x) * step(w.x, 0.83) * step(0.2, w.y) * step(w.y, 0.87);
        if (fr > 0.5) col = vec3(0.92, 0.9, 0.85);
        if (inX * inY > 0.5) {
            bool lit = v.skyTop.w > 0.5 && hash(cell + ivec3(0, 0, 91)) > 0.4;
            vec3 refl = skyCol(reflect(-Vd, N));
            col = mix(vec3(0.12, 0.16, 0.22), refl, 0.45);
            if (abs(w.x - 0.5) < 0.02) col *= 0.6;
            if (lit) { col = mix(vec3(1.0, 0.8, 0.45), vec3(1.0, 0.95, 0.7), hash(cell + ivec3(5, 0, 0))); emis = 1.0; }
            spec = 1.0; shin = 90.0;
        }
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
        res = col * L;
        if (spec > 0.0) { vec3 hv = normalize(v.sun.xyz + Vd); res += v.sunCol.rgb * spec * pow(max(dot(N, hv), 0.0), shin) * shade; }
    }
    float d = length(rel);
    float f = 1.0 - exp(-pow(d / v.fogCol.w, 2.0));
    res = mix(res, v.fogCol.rgb, clamp(f, 0.0, 1.0));
    o = vec4(res, dot(rel, v.camF.xyz));
}

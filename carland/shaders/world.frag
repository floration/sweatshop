#version 450
#extension GL_GOOGLE_include_directive : enable
#include "common.glsl"
#include "lighting.glsl"
layout(set=0,binding=1) uniform sampler2DShadow shadowMap;
layout(push_constant) uniform PC { vec4 off; vec4 texo; } pc;   // texo.w: 1 = per-vertex lighting
layout(location=0) in vec3 rel; layout(location=1) in vec3 n; layout(location=2) in vec3 wp; layout(location=3) in vec3 c; layout(location=4) flat in int mat; layout(location=5) in vec4 sp;
layout(location=6) in vec3 vFill; layout(location=7) in vec3 vSun; layout(location=8) in vec2 vSpec; layout(location=9) in vec3 vRefl;
layout(location=10) in float kind;   // on the ground: 1 grass, 0 earth, -1 paved. On a road: how far across it is, in half lanes
layout(location=0) out vec4 o;

// Ng: the flat normal of this triangle, toward the eye. The point is read a little off its surface, by as much as the
// blur below reaches across at this angle to the sun, so no surface ever shadows itself in stripes
float shadowAt(vec3 Ng) {
    float ndl = dot(Ng, v.sun.xyz); if (ndl <= 0.0) return 0.0;
    float t = 1.0 / float(textureSize(shadowMap, 0).x), texel = 2.0 * v.misc.y * t;
    vec3 s = (v.shadow * vec4(rel + Ng * (0.02 + texel * 2.6 * sqrt(max(1.0 - ndl * ndl, 0.0))), 1.0)).xyz; vec2 uv = s.xy * 0.5 + 0.5;
    if (uv.x < 0.0 || uv.y < 0.0 || uv.x > 1.0 || uv.y > 1.0 || s.z > 1.0 || s.z < 0.0) return 1.0;
    float a = 0.0; for (int y = -1; y <= 1; y++) for (int x = -1; x <= 1; x++) a += texture(shadowMap, vec3(uv + vec2(x, y) * t * 1.25, s.z)) * float((2 - abs(x)) * (2 - abs(y))); a /= 16.0;   // a smooth tent, so no stair steps in the edge
    float edge = max(abs(uv.x - 0.5), abs(uv.y - 0.5)) * 2.0;
    return mix(a, 1.0, smoothstep(0.8, 1.0, edge)) * smoothstep(0.0, mix(0.34, 0.06, smoothstep(0.2, 0.8, abs(Ng.y))), ndl);   // light that only grazes a wall fades out: that's where a shadow's edge is stretched into long ragged teeth
}
// Patterns are averaged over the area a pixel covers, so they fade to their mean colour in the distance instead of
// breaking up into moire. pulse: how much of a stretch w wide around x lies in the first d of its unit
float ipulse(float x, float d) { float i = floor(x); return i * d + min(x - i, d); }
float pulse(float x, float d, float w) { w = max(w, 0.002); float f = x - floor(x); return clamp((ipulse(f + w * 0.5, d) - ipulse(f - w * 0.5, d)) / w, 0.0, 1.0); }
float gone(float w) { return smoothstep(0.35, 1.1, w); }   // 1 once a pattern with this many units to a pixel is too fine to show
// the fine grain is read like an N64 texture: a small grid of texels blended between, never per-pixel speckle
float h1(vec2 p, int s) { vec2 i = floor(p - 0.5), f = p - 0.5 - i; float a = hash(ivec3(ivec2(i), s)), b = hash(ivec3(ivec2(i) + ivec2(1, 0), s)), c = hash(ivec3(ivec2(i) + ivec2(0, 1), s)), d = hash(ivec3(ivec2(i) + ivec2(1, 1), s));
    return f.x + f.y <= 1.0 ? a + (b - a) * f.x + (c - a) * f.y : d + (c - d) * (1.0 - f.x) + (b - d) * (1.0 - f.y); }   // N64 3-point filtering
float grain(vec2 p, int s, float w) { float g = gone(w); return g >= 1.0 ? 0.5 : mix(h1(p, s), 0.5, g); }   // w: how many texels a pixel covers
#include "surface.glsl"
vec3 env(vec3 r) { return skyCol(r, false); }

void main() {
#ifdef CAR_GLASS
    gl_SampleMask[0] = -1;   // build.bat compiles this file twice: the cars get this version, everything else the plain one (which keeps the early depth test)
#endif
    vec3 pw = fwidth(wp); float pm = max(pw.x, max(pw.y, pw.z));   // how much of the world this pixel covers
    float pt = pm * 0.55;   // the same for the ground textures, which are mostly seen at a slant: a little sharper
    vec3 N = normalize(n); vec3 Ng = cross(dFdx(rel), dFdy(rel)); Ng = dot(Ng, Ng) > 1e-20 ? normalize(Ng) : N; if (dot(Ng, rel) > 0.0) Ng = -Ng; if (mat == 26) Ng = N; else if (dot(N, Ng) < 0.0) N = -N;   // grass is lit like the ground it grows from, whichever way a blade faces
    vec3 col = c; float spec = 0.0, shin = 24.0, refl = 0.0; vec3 emis = vec3(0.0); float t = v.cam.w; float night = v.skyTop.w;
    vec3 Vd = normalize(-rel); float dist = length(rel);
    bool vtx = pc.texo.w > 0.5;
    float fr5 = vtx ? vSpec.y : pow(1.0 - clamp(dot(Vd, N), 0.0, 1.0), 5.0), fr4 = vtx ? vSpec.y : pow(1.0 - clamp(dot(Vd, N), 0.0, 1.0), 4.0);
    bool top = N.y > 0.7, alongZ = abs(N.x) > abs(N.z);
    float hz = alongZ ? wp.z : wp.x, hw = alongZ ? pw.z : pw.x;   // the horizontal coordinate along a wall, and how much of it a pixel covers
    bool unlit = false;
    if (mat == 1) {          // terrain: rock on steep ground, grain and patches everywhere
        float slope = 1.0 - N.y;
        float big = fbm3(wp.xz * 0.02, 3), mid = vnoise(wp.xz * 0.21, 4), steep = smoothstep(0.38, 0.55, slope + (mid - 0.5) * 0.12);
        col *= 0.78 + 0.32 * big + 0.12 * mid;
        col = unburnt(col); if (steep < 1.0) col = groundTex(col, wp.xz, pt, kind);
        vec3 rock = mix(vec3(0.2, 0.185, 0.17), unburnt(c) * 0.6 + vec3(0.03), 0.35) * (0.75 + 0.4 * vnoise(vec2(hz, wp.y) * vec2(0.15, 0.6), 6)) * (1.0 + 0.5 * soft(vec2(hz, wp.y * 2.2), 1.3, 22, pt) + 0.4 * speck(vec2(hz, wp.y), 7.0, 23, pt));
        col = mix(col, rock, steep);
    } else if (mat == 2) {   // water
        vec2 q = wp.xz;
        vec3 wn = normalize(vec3(sin(q.x * 0.31 + t * 1.3) * 0.05 + sin(q.y * 0.9 + q.x * 0.4 - t * 1.9) * 0.03, 1.0, cos(q.y * 0.27 - t * 1.1) * 0.05 + sin(q.x * 0.8 - t * 1.7) * 0.03));
        N = normalize(mix(wn, vec3(0.0, 1.0, 0.0), gone(pm * 0.3)));   // far ripples lie flat
        float fres = 0.03 + 0.97 * pow(1.0 - max(dot(Vd, N), 0.0), 5.0);
        vec3 deep = vec3(0.01, 0.05, 0.07) * (v.sun.w + 0.3);
        col = mix(deep, env(reflect(-Vd, N)), clamp(fres, 0.0, 1.0)); unlit = true;
        vec3 hv = normalize(v.sun.xyz + Vd); col += v.sunCol.rgb * pow(max(dot(N, hv), 0.0), 300.0) * 6.0 * (1.0 - night);
    } else if (mat == 3) {   // asphalt
        float wear = clamp((c.b - c.r) * 10.0 - 0.1, 0.0, 1.0), shine; col.b = min(col.b, col.r * 1.08);   // the mesh hides how worn a road is in its blue
        col = tarmac(col, wp.xz, pt, kind * 2.0, wear, shine);
        spec = 0.25 * shine; shin = 18.0; refl = 0.05 * shine;
    } else if (mat == 4) {   // road paint
        float worn = 0.5 + soft(wp.xz, 1.6, 10, pt) * 0.7 + soft(wp.xz, 9.0, 24, pt) * 0.6 + speck(wp.xz, 30.0, 25, pt) * 0.7;   // rubbed through to the road in places
        col = mix(col * (0.92 + 0.12 * vnoise(wp.xz * 0.7, 26)), vec3(0.06), smoothstep(0.72, 0.95, worn) * 0.7); spec = 0.2; shin = 20.0;
    } else if (mat == 24) {  // thin paint in a car park: sinks into the asphalt's colour once it's narrower than a pixel, or it would break into dashes
        col = mix(col, vec3(0.2), smoothstep(0.12, 0.5, pm)); spec = 0.0;
    } else if (mat == 5) {   // concrete, with a seam every 3 m
        vec2 q = top ? wp.xz : vec2(hz, wp.y), qw = (top ? pw.xz : vec2(hw, pw.y)) / 3.0 + 0.015;
        col = concrete(col * 0.97, q, pt, top);
        q = q / 3.0 + 0.045; col *= 1.0 - 0.14 * (1.0 - (1.0 - pulse(q.x, 0.09, qw.x)) * (1.0 - pulse(q.y, 0.09, qw.y)));
    } else if (mat == 6 || mat == 7 || mat == 21) {   // office facade, glass tower, brick block
        if (top) { col = vec3(0.16, 0.16, 0.17) * (0.8 + 0.3 * vnoise(wp.xz * 0.4, 12)); }
        else {
            float pitch = mat == 7 ? 1.6 : (mat == 21 ? 3.6 : 3.0), fh = 3.6;
            float u = hz / pitch, y = wp.y / fh, uw = hw / pitch, yw = pw.y / fh; vec2 cell = floor(vec2(u, y));
            // how much of the pixel is window
            float win = mat == 7 ? pulse(u - 0.07, 0.93, uw) * pulse(y - 0.1, 0.9, yw) : mat == 21 ? pulse(u - 0.3, 0.4, uw) * pulse(y - 0.25, 0.55, yw) : pulse(u - 0.12, 0.76, uw) * pulse(y - 0.22, 0.63, yw);
            if (mat == 7) col *= 0.9;
            else if (mat == 21 && win < 1.0) {
                float br = floor(wp.y * 6.0), bx = hz * 2.2 + mod(br, 2.0) * 0.5, bw = hw * 2.2, bh = pw.y * 6.0;
                col *= mix(0.7, 1.0, pulse(bx - 0.06, 0.94, bw) * pulse(wp.y * 6.0 - 0.12, 0.88, bh)) * (0.85 + 0.2 * mix(hash(ivec3(int(floor(hz * 2.2)), int(br), 13)), 0.5, gone(max(bw, bh))));
            }
            if (win > 0.0) {
                float id = hash(ivec3(ivec2(cell), int(floor(c.r * 97.0 + c.g * 31.0)) + 40)), far = gone(max(uw, yw));   // far: too small to tell apart, so every window is the average one
                vec3 glass = mix(vec3(0.05, 0.07, 0.09), vec3(0.08, 0.1, 0.12) * 2.0, mix(id, 0.5, far) * 0.5);
                float fres = 0.15 + 0.85 * fr4;
                col = mix(col, glass, win); refl = (mat == 7 ? 0.65 * fres + 0.25 : 0.4 * fres + 0.1) * win;
                spec = 1.2 * win; shin = 120.0;
                float hue = fract(id * 13.7);   // mostly warm amber, some deep orange-red, the odd teal
                vec3 warm = hue < 0.55 ? vec3(1.0, 0.68, 0.3) : hue < 0.88 ? vec3(1.0, 0.38, 0.14) : vec3(0.25, 0.9, 0.85);
                emis = mix(warm * step(id, 0.3) * (0.55 + 0.75 * fract(id * 7.3)), vec3(0.91, 0.61, 0.31) * 0.28, far) * smoothstep(0.15, 0.7, night) * win;
            }
        }
    } else if (mat == 8) {   // house siding
        col *= 1.0 - 0.1 * pulse(wp.y * 3.3, 0.5, pw.y * 3.3); col *= 0.95 + 0.08 * vnoise(vec2(hz, wp.y) * 0.8, 14);
    } else if (mat == 9) {   // roof tiles
        float rw = pw.y * 3.0, r = fract(wp.y * 3.0 + vnoise(wp.xz * 0.5, 15) * 0.2), line = smoothstep(0.0, 0.25, r) * (1.0 - smoothstep(1.0 - clamp(rw, 0.01, 0.5), 1.0, r));   // the hard edge between two rows is as soft as a pixel is wide
        col *= mix(0.72, 1.0, mix(line, 0.85, gone(rw * 1.5))) * (0.9 + 0.15 * grain(vec2(hz * 3.0, wp.y * 3.0), 16, max(hw, pw.y) * 3.0));
        spec = 0.1;
    } else if (mat == 10) {  // car paint: base coat under a clear coat
        float fres = 0.04 + 0.96 * fr5;
        refl = 0.12 + 0.75 * fres; spec = 2.5; shin = 220.0;
    } else if (mat == 11 || mat == 27) {  // tinted glass; 27 is a car's, which you can see through: it only covers half of each pixel's samples
#ifdef CAR_GLASS
        if (mat == 27) gl_SampleMask[0] = 0x9;
#endif
        col = vec3(0.02, 0.025, 0.03); float fres = 0.04 + 0.96 * fr5; refl = 0.35 + 0.6 * fres; spec = 3.0; shin = 300.0;
    } else if (mat == 12) {  // chrome and polished metal
        refl = 0.8; spec = 2.0; shin = 160.0;
    } else if (mat == 13) {  // rubber
        spec = 0.1; shin = 10.0;
    } else if (mat == 14) {  // lamps: always glowing
        emis = col * 5.0; col *= 0.3;
    } else if (mat == 15) {  // leaves
        float lf = mix(vnoise(wp.xz * 1.7 + wp.y * 1.3, 17), 0.5, gone(pm * 2.5)) * 0.6 + grain(wp.xz * 5.0 + wp.y, 18, pm * 6.0) * 0.4;
        col *= 0.65 + 0.55 * lf;
        emis = col * v.sunCol.rgb * (0.14 + 0.3 * smoothstep(-0.2, 0.9, dot(normalize(-Vd.xz + 1e-4), normalize(v.sun.xz + 1e-4))));   // sunlight through the leaves, most when looking towards the sun
    } else if (mat == 26) {  // grass, flowers, bushes: in the same light and dark patches as the ground
        col *= 0.78 + 0.32 * fbm3(wp.xz * 0.02, 3) + 0.12 * vnoise(wp.xz * 0.21, 4); col = unburnt(col) * mix(vec3(1.0), growth(wp.xz), 0.7);
    } else if (mat == 16) {  // bark, wood
        col *= 0.8 + 0.3 * mix(vnoise(vec2(hz * 3.0, wp.y * 0.6), 19), 0.5, gone(hw * 3.0));
    } else if (mat == 17) {  // rock
        col *= 0.7 + 0.45 * vnoise((top ? wp.xz : vec2(hz, wp.y)) * 0.6, 20) + 0.1 * grain(wp.xz * 4.0 + wp.y, 21, pm * 5.0);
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
    // what the weather has left on things: camF.w wet, hld[0].w snow lying, hld[1].w standing water
    float wetK = v.camF.w, snowK = v.hld[0].w, floodK = v.hld[1].w, gloss = 0.0;
    bool paved = mat == 3 || mat == 4 || mat == 24 || mat == 5, outdoors = paved || mat == 1 || mat == 26 || mat == 8 || mat == 9 || mat == 15 || mat == 16 || mat == 17 || mat == 6 || mat == 7 || mat == 21;
    if (outdoors && wetK + snowK + floodK > 0.004) {
        float fw = pow(1.0 - clamp(dot(Vd, N), 0.0, 1.0), 5.0);
        if (wetK > 0.0 && N.y > 0.3) { col *= 1.0 - wetK * (paved ? 0.42 : 0.25); if (paved) { gloss = wetK * 0.55; spec = max(spec, 0.8 * wetK); shin = 70.0; refl = max(refl, wetK * (0.05 + 0.5 * fw)); } }
        if (floodK > 0.01 && N.y > 0.96 && (paved || mat == 1)) {
            float pud = 0.5 + 0.4 * sin(wp.x * 0.11 + 1.3 * sin(wp.z * 0.07)) * sin(wp.z * 0.13 + 1.7 * sin(wp.x * 0.05)) + 0.1 * sin(wp.x * 0.31 + wp.z * 0.23);   // car.h's puddleN
            float d = clamp((pud - (1.02 - 0.62 * floodK)) / 0.2, 0.0, 1.0); d = smoothstep(0.0, 0.35, d);
            col = mix(col, vec3(0.022, 0.026, 0.028), d * 0.8); gloss = max(gloss, d); refl = mix(refl, 0.12 + 0.8 * fw, d); spec = mix(spec, 1.6, d); shin = mix(shin, 160.0, d);
        }
        if (snowK > 0.0) {
            float n = fbm3(wp.xz * 0.35, 120) * 0.7 + 0.3 * vnoise(wp.xz * 2.7, 124), lie = smoothstep(0.35, 0.8, N.y);
            if (mat == 3) { float u = fract(kind * 2.0), dt = min(abs(u - 0.26), abs(u - 0.74)); lie *= 1.0 - 0.85 * (1.0 - smoothstep(0.04, 0.15, dt + 0.06 * (n - 0.5))) * (1.0 - smoothstep(0.8, 1.0, snowK) * 0.5); }   // traffic keeps two ruts open in each lane
            float a = smoothstep(1.0 - snowK * 1.25, 1.25 - snowK * 1.2, n) * lie; if (mat == 26 || mat == 15) a = snowK * 0.75 * smoothstep(-0.2, 0.7, N.y);
            col = mix(col, vec3(0.70, 0.74, 0.80) * (0.92 + 0.12 * n), a); refl *= 1.0 - a; spec *= 1.0 - 0.7 * a; gloss *= 1.0 - a;
        }
    }
    vec3 res;
    if (unlit) res = col;
    else {
        float sh = shadowAt(Ng);
        float shade = mix(1.0, sh, v.sunCol.w);
        vec3 L = vtx ? vSun * shade + vFill : v.sunCol.rgb * max(dot(N, v.sun.xyz), 0.0) * shade + fillLight(rel, N);
        res = col * L;
        if (spec > 0.0) { float hl = vtx ? vSpec.x : pow(max(dot(N, normalize(v.sun.xyz + Vd)), 0.0), shin) * (shin + 8.0) / 80.0; res += v.sunCol.rgb * spec * hl * shade; }
        if (refl > 0.0) { vec3 r = vtx ? normalize(vRefl) : reflect(-Vd, N); vec3 e = env(r); if (r.y < 0.0) e = mix(e, v.ground.rgb * v.sun.w * 2.0, smoothstep(0.0, -0.2, r.y)); res = mix(res, e * mix(0.55, 1.0, shade), refl); }
        if (gloss > 0.05) {   // the lamps, smeared down a wet road
            vec3 R = reflect(-Vd, N); for (int i = 0; i < 16; i++) { if (v.lp[i].w <= 0.0) break; vec3 L = v.lp[i].xyz - rel; float d = length(L), k = max(dot(R, L / d), 0.0); if (k > 0.9) res += v.lc[i].rgb * pow(k, 90.0) * gloss * 0.9 / (1.0 + d * d * 0.004); }
        }
        res += emis;
    }
    res = applyFog(res, rel);
    o = vec4(res, dot(rel, v.camF.xyz));
}

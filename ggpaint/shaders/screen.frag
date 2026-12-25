#version 450
#extension GL_GOOGLE_include_directive : require
// The whole window in one pass: the layers are composited (shader paints animated live),
// then the CPU-drawn UI goes on top. Holes in the UI (alpha 0) show the canvas or a shader swatch.
#include "fx.glsl"

layout(location = 0) out vec4 outColor;
layout(binding = 0) uniform sampler2D uiTex;
layout(binding = 1) uniform sampler2DArray layCol;
layout(binding = 2) uniform sampler2DArray layFx;
struct Sw { vec4 rect; vec4 info; };
layout(binding = 3, std140) uniform U {
    vec4 view;     // canvas origin x,y in window px, zoom, time
    vec4 canvas;   // canvas w, h, layer count, swatch count
    vec4 clip;     // canvas viewport x0,y0,x1,y1 in window px
    vec4 misc;     // ui scale, grid on, checker size, unused
    vec4 layer[64];// x = opacity (0 = hidden), y = 1 if the layer has swaying grass, z = 1 if some of it may be in front of balloons; layer[0].w = 1 if any layer's z is
    Sw sw[80];     // shader swatches: rect x0,y0,x1,y1 (window px); info = id, base rgb
    vec4 ball[2560];   // 512 bouncy balls x 5 rows (see ballEval)
    vec4 pat[96];      // the 96 patterns, 2 rows per 16 bits (row 2k low byte, 2k+1 high byte); pattern 0 is solid
    vec4 swScale[20];  // each swatch's pattern magnification (swatch i: swScale[i / 4][i % 4]; 0 = 1x)
    vec4 neon[512];    // the neon signs' paints, 2 rows each: colour, background, shader id | scale - 1 << 8, second colour RGB565 | pattern << 16; flicker speed, faulty, how white-hot, seed
} u;

// the balloons (vkBalloons in vk.h): which tile lists which, and each one's place right now, colours, paint and splats
struct Bal { vec4 p; uvec4 c; uvec4 s; };   // p: middle x, y, radius, phase; c: colour, second colour, paint, seed (0..255) | when it was placed << 8; s: where its splats start + 1 (0 = none), half width, half height, their radius
layout(binding = 4, std430) readonly buffer BalBuf { uvec4 grid; Bal bal[256]; uint list[]; } bb;   // grid: tile size, tiles across, down, how many balloons
layout(binding = 6) uniform sampler2DArray layFr;   // Layer::ov
layout(binding = 5, std430) readonly buffer SkinBuf { uvec2 px[]; } skins;                          // colour, fx

bool patOn(int pat, vec2 q) {   // the pattern's dot at whole pixel q
    float row = mod(q.y, 8.0), col = mod(q.x, 8.0);
    float w = u.pat[clamp(pat, 0, 95)][int(floor(row / 2.0))], rv = mod(floor(w / (mod(row, 2.0) < 0.5 ? 1.0 : 256.0)), 256.0);
    return mod(floor(rv / exp2(7.0 - col)), 2.0) > 0.5;
}
// a scrolling-pattern paint at p: the foreground where the slid pattern is set, the background (RGB565) elsewhere
vec3 scrollShade(int id, vec2 p, float t, vec3 base, float c565, int pat) {
    return patOn(pat, p - fxScrollShift(id, t)) ? base : fxColor2(mod(c565, 256.0), floor(c565 / 256.0));
}

vec3 unpackRGB(float v) { return vec3(floor(v / 65536.0), mod(floor(v / 256.0), 256.0), mod(v, 256.0)) / 255.0; }
// ball bi at pixel ip and time t: rgb + 1, or 0 if the ball isn't covering that pixel right now.
// rows: 0 = centre x, centre y at rest, radius, bounce height; 1 = bounces per loop, squish, phase, pattern scale;
// 2 = colour, second colour (r<<16|g<<8|b), shader (id | s << 8 | seed << 16); 3 = pattern, 2 rows per 16 bits; 4 = balls under it
vec4 ballEval(int bi, ivec2 ip, float t) {
    vec4 r0 = u.ball[bi * 5], r1 = u.ball[bi * 5 + 1], r2 = u.ball[bi * 5 + 2], r3 = u.ball[bi * 5 + 3];
    float R = r0.z, uu = fract(fxStep(t, 60.0) / 60.0 * r1.x / FX_LOOP + r1.z);   /* time in 60ths, wrapped: loops exactly */
    float sy = ballSy(uu, r1.y), sx = 1.0 / sy;
    float cy = r0.y + R - ballLift(uu) * r0.w - R * sy;
    float dx = (float(ip.x) + 0.5 - r0.x) / (R * sx), dy = (float(ip.y) + 0.5 - cy) / (R * sy);
    if (dx * dx + dy * dy > 1.0) return vec4(0.0);
    float lx = floor((dx * R + R) / r1.w), ly = floor((dy * R + R) / r1.w), row = mod(ly, 8.0);
    float w = r3[int(row / 2.0)], rv = mod(floor(w / (mod(row, 2.0) < 0.5 ? 1.0 : 256.0)), 256.0);
    float bit = mod(floor(rv / exp2(7.0 - mod(lx, 8.0))), 2.0);
    if (bit < 0.5) return vec4(unpackRGB(r2.y), 1.0);
    vec3 A = unpackRGB(r2.x); int id = int(mod(r2.z, 256.0));
    if (id == 0) return vec4(A, 1.0);
    float s = mod(floor(r2.z / 256.0), 256.0), sd = floor(r2.z / 65536.0);
    if (!fxTwoColor(id)) s = mod(lx * 3.0 + ly, 256.0);
    return vec4(fxShade(id, vec2(lx, ly), fxStep(t, 60.0) / 60.0, A, s, sd), 1.0);   /* the ball's paint on wrapped 60ths too */
}

// a grass pixel's under colour (RGB565 in fx green/blue, "was empty" flag in fx alpha bit 6)
vec4 grassUnder(vec4 f) {
    float v = floor(f.g * 255.0 + 0.5) + 256.0 * floor(f.b * 255.0 + 0.5), a = floor(f.a * 255.0 + 0.5);
    if (int(f.r * 255.0 + 0.5) == FX_GRASSFX2) {   // RGB333, empty flag in alpha bit 6
        float w = mod(v, 512.0);
        return vec4(floor(w / 64.0) / 7.0, mod(floor(w / 8.0), 8.0) / 7.0, mod(w, 8.0) / 7.0, mod(floor(a / 64.0), 2.0) >= 1.0 ? 0.0 : 1.0);
    }
    if (int(f.r * 255.0 + 0.5) == FX_GRASSFX) {   // RGB444, empty flag in the top bit
        float w = mod(v, 4096.0);
        return vec4(floor(w / 256.0) / 15.0, mod(floor(w / 16.0), 16.0) / 15.0, mod(w, 16.0) / 15.0, a >= 128.0 ? 0.0 : 1.0);
    }
    vec3 rgb = vec3(floor(v / 2048.0) / 31.0, mod(floor(v / 32.0), 64.0) / 63.0, mod(v, 32.0) / 31.0);
    return vec4(rgb, mod(floor(a / 64.0), 2.0) >= 1.0 ? 0.0 : 1.0);
}
// a shaded grass pixel's colour, as grassShade in doc.h
vec3 grassShadeGPU(vec3 c, int id, int qx, int y, float t) {
    vec3 c8 = floor(c * 255.0 + 0.5);
    float q = mod(c8.r, 4.0) * 16.0 + mod(c8.g, 4.0) * 4.0 + mod(c8.b, 4.0), k = 0.3 + q / 63.0 * 1.1;
    vec3 base = min(floor(c8 / k + 0.5), vec3(255.0));
    float s = mod(float(qx) * 3.0 + float(y), 256.0), sd = 77.0;
    if (fxTwoColor(id)) {
        float c565 = floor(base.r / 16.0) * 2048.0 + floor(base.g / 8.0) * 32.0 + floor(base.b / 16.0);
        s = mod(c565, 256.0); sd = floor(c565 / 256.0);
    }
    vec3 o = fxShade(id, vec2(float(qx), float(y)), t, base / 255.0, s, sd);
    return min(floor(floor(o * 255.0 + 0.5) * k + 0.5), vec3(255.0)) / 255.0;
}
// what's in front of the balloons (Layer::ov in doc.h explains the bits)
uint ovAt(int i, ivec2 ip) { uvec4 b = uvec4(texelFetch(layFr, ivec3(ip, i), 0) * 255.0 + 0.5); return b.x | b.y << 8 | b.z << 16 | b.w << 24; }
uint gBorn = 0u;      // when the balloon balloonTop found was placed
int gSrc = 0, gId = 0; bool gSolid = false;   // layerPx: the column the colour came from (grass sways over), the pixel's fx, and if it's a bouncy ball or a flame
bool ovNewer(uint o) { return (o & 2047u) != 0u && (o & 2047u) >= gBorn; }
// layer i at pixel ip: swaying grass first (the tallest grass pixel blown onto this spot wins), then the paint itself
// sub: with alpha, light goes over this colour instead of the layer's
vec4 layerPx(int i, ivec2 ip, float t, bool grass, vec4 sub) {
    vec4 c = sub.a > 0.0 ? sub : texelFetch(layCol, ivec3(ip, i), 0);
    vec4 f = texelFetch(layFx, ivec3(ip, i), 0);
    int id = int(f.r * 255.0 + 0.5);
    gSrc = ip.x; gId = id; gSolid = false;
    float fv = floor(f.g * 255.0 + 0.5) + 256.0 * floor(f.b * 255.0 + 0.5), fa = floor(f.a * 255.0 + 0.5);
    int under = id == FX_BALL ? int(floor(fv / 512.0)) : 0;   /* a ball marker: what was under the ball */
    if (id == FX_BALL) {   // the newest ball here, then up to 3 older ones it overlaps (on top of any grass)
        int bi = int(mod(fv, 512.0));
        if (bi < int(u.misc.w)) {
            gSolid = true;
            vec4 b = ballEval(bi, ip, t); if (b.a > 0.0) return b;
            vec4 o = u.ball[bi * 5 + 4];
            for (int k = 0; k < 3; k++) { int oj = int(o[k]); if (oj < 0 || oj >= int(u.misc.w)) continue; b = ballEval(oj, ip, t); if (b.a > 0.0) return b; }
            gSolid = false;
        }
    }
    bool src = id == FX_GRASS || id == FX_GRASSFX || id == FX_GRASSFX2 || under == BALL_U_GRASS;
    bool blocked = id == FX_OVER || id == FX_EYE || id == FX_WIRE || id == FX_BOLT || id == FX_NEON || id == FX_NEON2 || (fa >= 128.0 && ((id >= 1 && id <= FX_COUNT) || id == FX_LASER || id == FX_MOLTEN));   /* painted after the grass */
    if (grass && !blocked) {
        float bestH = -1.0; vec4 bc = vec4(0.0);
        for (int dx = -GRASS_REACH; dx <= GRASS_REACH; dx++) {
            int qx = ip.x + dx;
            if (qx < 0 || float(qx) >= u.canvas.x) continue;
            vec4 qf = texelFetch(layFx, ivec3(qx, ip.y, i), 0);
            int qid = int(qf.r * 255.0 + 0.5);
            float v = floor(qf.g * 255.0 + 0.5) + 256.0 * floor(qf.b * 255.0 + 0.5);
            if (qid != FX_GRASS && qid != FX_GRASSFX && qid != FX_GRASSFX2 && !(qid == FX_BALL && int(floor(v / 512.0)) == BALL_U_GRASS)) continue;
            float qa = floor(qf.a * 255.0 + 0.5);
            float h = (qid == FX_GRASSFX ? mod(floor(qa / 2.0), 64.0) : mod(qa, 64.0)) * 2.0;
            if (grassSway(float(qx), float(ip.y), h, t) != float(-dx) || h <= bestH) continue;
            bestH = h; gSrc = qx; bc = texelFetch(layCol, ivec3(qx, ip.y, i), 0);
            if (qid == FX_GRASSFX || qid == FX_GRASSFX2) {
                int sid = qid == FX_GRASSFX ? int(floor(v / 4096.0) + 16.0 * mod(qa, 2.0)) : int(floor(v / 512.0));
                if (sid > 0) bc.rgb = grassShadeGPU(bc.rgb, sid, qx, ip.y, t);
            }
        }
        if (bestH >= 0.0) return bc;
        if (src) return vec4(0.0);   /* a gap the wind opened: see-through */
    }
    if (id == FX_GRASS || id == FX_GRASSFX || id == FX_GRASSFX2) return c;
    if (id == FX_BALL) {   // what's under the ball's box keeps doing what it did
        if (under >= 1 && under <= FX_COUNT) {
            float s = fa, sd = 77.0;
            if (fxTwoColor(under)) { s = 255.0; sd = 255.0; }   /* (the second colour isn't kept: white) */
            c.rgb = fxShade(under, vec2(ip), fxStep(t, 60.0) / 60.0, c.rgb, s, sd);
            return c;
        }
        if (under == BALL_U_MOLTEN) return vec4(moltenColor(float(ip.x), float(ip.y), t), 1.0);
        if (under == BALL_U_FLAME) {
            float heat = flameHeat(float(ip.x), float(ip.y), mod(fa, 32.0) * 4.0, floor(fa / 32.0) * 16.0 + 16.0, t);
            return heat > FLAME_EDGE ? vec4(flameColor(heat), 1.0) : c;
        }
        if (under == BALL_U_LASER) return vec4(clamp(laserColor(c.rgb, float(ip.x + ip.y), mod(fa, 16.0), t), 0.0, 1.0), c.a);
        return c;
    }
    if (id == FX_FLAME) {   // flickering fire, or what's under it where the flame doesn't reach just now
        float v = floor(f.g * 255.0 + 0.5) + 256.0 * floor(f.b * 255.0 + 0.5), a = floor(f.a * 255.0 + 0.5);
        float h = (floor(v / 4096.0) + 16.0 * mod(a, 4.0)) * 2.0, H = mod(floor(a / 4.0), 32.0) * 4.0;
        float heat = flameHeat(float(ip.x), float(ip.y), h, H, t);
        if (heat > FLAME_EDGE) { gSolid = true; return vec4(flameColor(heat), 1.0); }
        return c;   /* the layer keeps the colour under the flame */
    }
    if (id == FX_LASER) {
        return vec4(clamp(laserColor(c.rgb, fv, mod(fa, 16.0), t), 0.0, 1.0), c.a);
    }
    if (id == FX_MOLTEN) return vec4(moltenColor(float(ip.x), float(ip.y), t), 1.0);
    if (id == FX_RAYS) {   // god rays: light over the picture (or, over nothing, the light itself, see-through)
        float w = mod(fv, 4096.0);
        vec3 tint = vec3(floor(w / 256.0), mod(floor(w / 16.0), 16.0), mod(w, 16.0)) / 15.0;
        float k = floor(fv / 4096.0) + 16.0 * mod(fa, 4.0), seed = floor(fa / 4.0);
        float a = raysAmount(float(ip.x), float(ip.y), t, k / 63.0, seed);
        if (c.a <= 0.0) return vec4(tint, a);
        return vec4(raysOver(c.rgb, tint, a), c.a);
    }
    if (id == FX_BOLT) {   // lightning: light over what's under it
        float a = boltAmount(mod(fv, 16.0), mod(floor(fv / 16.0), 16.0), mod(floor(fv / 256.0), 4.0), mod(floor(fv / 1024.0), 4.0), mod(floor(fv / 4096.0), 8.0), t);
        if (a <= 0.0) return c;
        float v = floor(fv / 32768.0) + fa * 2.0;
        vec3 bc = vec3(floor(v / 64.0), mod(floor(v / 8.0), 8.0), mod(v, 8.0)) / 7.0;
        bc = mix(bc, vec3(1.0), clamp((a - 0.6) * 2.5, 0.0, 1.0));
        if (c.a <= 0.0) return vec4(bc, a);
        return vec4(mix(c.rgb, bc, a), c.a + (1.0 - c.a) * a);
    }
    if (id == FX_NEON || id == FX_NEON2) {   // a neon sign: the glass tube, or its light over what's round it
        float q = mod(fv, 64.0), v, hot = 0.82;
        vec3 tint;
        if (id == FX_NEON) {
            tint = vec3(mod(floor(fv / 64.0), 32.0), floor(fv / 2048.0), mod(fa, 32.0)) / 31.0;
            v = neonLight(mod(floor(fa / 32.0), 4.0), floor(fa / 128.0), float(ip.x), float(ip.y), t);
        } else {   // its paint: neonShade in doc.h
            int ri = int(mod(floor(fv / 64.0), 256.0));
            vec4 r0 = u.neon[ri * 2], r1 = u.neon[ri * 2 + 1];
            float tq = fxStep(t, 60.0) / 60.0, c565 = mod(r0.w, 65536.0);
            int sid = int(mod(r0.z, 256.0));
            if (mod(fa, 2.0) > 0.5) tint = unpackRGB(r0.y);
            else {
                tint = unpackRGB(r0.x);
                if (fxScrollId(sid)) tint = scrollShade(sid, vec2(ip), tq, tint, c565, int(floor(r0.w / 65536.0)));
                else if (sid > 0) {
                    float s = floor(fa / 2.0) * 2.0, sd = r1.w;
                    if (fxTwoColor(sid)) { s = mod(c565, 256.0); sd = floor(c565 / 256.0); }
                    tint = clamp(fxShade(sid, floor(vec2(ip) / (floor(r0.z / 256.0) + 1.0)), tq, tint, s, sd), 0.0, 1.0);
                }
            }
            float m = max(tint.r, max(tint.g, tint.b));   /* dark paint gives little light */
            if (m > 0.02) tint /= m;
            hot = r1.z;
            v = m * neonLight2(floor(fv / 16384.0), r1.y, r1.x, float(ip.x), float(ip.y), t);
        }
        if (q < 15.5) return vec4(neonTube(tint, q, v, hot), c.a);
        float a = neonGlow(q, v);
        if (c.a <= 0.0) return vec4(tint, a);
        return vec4(raysOver(c.rgb, tint, a), c.a + (1.0 - c.a) * a);
    }
    if (id == FX_WIRE) return vec4(wireColor(c.rgb, fv, fa * 8.0, t), c.a);   /* heartbeat wire: the beat sweeping along the chrome */
    if (id == FX_EYE) {   // a googly eye: its rim's soft edge over what's under it
        float R = mod(fv, 64.0) + 1.0, px = mod(floor(fv / 64.0), 128.0) - 64.0, py = floor(fv / 8192.0) + 8.0 * mod(fa, 16.0) - 64.0;
        float cov = eyeCover(px, py, R);
        vec3 e = eyeColor(px, py, R, mod(floor(fa / 16.0), 2.0), floor(fa / 32.0), t);
        if (c.a <= 0.0) return vec4(e, cov);
        return vec4(mix(c.rgb, e, cov), c.a + (1.0 - c.a) * cov);
    }
    if (c.a > 0.0 && fxScrollId(id)) { c.rgb = scrollShade(id, vec2(ip), t, c.rgb, fv, int(mod(fa, 128.0))); return c; }
    if (c.a > 0.0 && id > 0 && id <= FX_COUNT) {
        float sc = mod(fa, 128.0) + 1.0;   // the paint's scale (0 = 1x; bit 7 is "painted after the grass")
        c.rgb = fxShade(id, floor(vec2(ip) / sc), t, c.rgb, floor(f.g * 255.0 + 0.5), floor(f.b * 255.0 + 0.5));
    }
    return c;
}

vec3 rgb8(uint c) { return vec3(float(c & 255u), float(c >> 8 & 255u), float(c >> 16 & 255u)); }   // 0..255
// the topmost balloon at pixel ip (alpha 1), or alpha 0. The same as balloonPxC / balloonRubber / balloonPaint in doc.h, in
// 0..255 steps like the CPU. First it finds the balloon that shows here, looking only at this tile's; the shader paint runs
// once, for that one, so it doesn't matter how many are piled up behind it.
vec4 balloonTop(ivec2 ip, float t) {
    if (bb.grid.w == 0u) return vec4(0.0);
    uint ti = (uint(ip.y) / bb.grid.x) * bb.grid.y + uint(ip.x) / bb.grid.x, end = bb.list[ti + 1u];
    float tq = fxStep(t, 60.0) / 60.0, mul = 1.0, sa = 0.0, sc = 1.0;
    bool hit = false, shine = false;
    vec2 l = vec2(0.0); vec3 base = vec3(0.0), sk = vec3(0.0); uint paint = 0u, sfx = 0u, col2 = 0u, seed = 0u; int id0 = 0;
    for (uint k = bb.list[ti]; k < end; k++) {
        Bal b = bb.bal[bb.list[k]];
        float r = b.p.z, ry = r * 1.18, dx = float(ip.x) + 0.5 - b.p.x, dy = float(ip.y) + 0.5 - b.p.y, un = dx / r, v = dy / ry, d = un * un + v * v;
        bool whole = true; shine = false;   /* whole: drawn even over a see-through gap of the pattern */
        if (d <= 1.0) {
            float hx = un + 0.38, hy = v + 0.42;
            if ((1.0 - sqrt(d)) * r < 1.2) mul = 0.45;
            else if (hx * hx / 0.03 + hy * hy / 0.07 < 1.0) shine = true;
            else { mul = 1.05 - 0.35 * max(0.0, un * 0.55 + v * 0.85) - 0.15 * d * d; whole = false; }
        } else {
            float ky = dy - ry, kh = r * 0.16 + 1.0;
            if (ky >= -1.0 && ky <= kh && abs(dx) <= 1.0 + ky * 0.7) mul = 0.6;   /* the knot */
            else {
                float sy = ky - kh, len = r * 2.6;   /* the string */
                if (sy < 0.0 || sy > len) continue;
                float w = 6.2831853 * tq / FX_LOOP * 2.0, sx = sin(sy / max(4.0, r * 0.45) - w + b.p.w) * (r * 0.10) * (sy / len + 0.2);
                if (abs(dx - sx) <= 0.6) { gBorn = b.c.w >> 8; return vec4(vec3(80.0 / 255.0), 1.0); }
                continue;
            }
        }
        l = vec2(ip) - floor(b.p.xy + 0.5); paint = b.c.z; col2 = b.c.y; seed = b.c.w; gBorn = seed >> 8; base = rgb8(b.c.x); id0 = 0; sa = 0.0; sc = 1.0;
        bool gap = false;
        if (abs(un) <= 1.0 && abs(v) <= 1.4) {
            if (paint != 0u) {
                id0 = int(paint & 255u); sc = float(paint >> 16 & 127u) + 1.0;
                if (!fxScrollId(id0) && !patOn(int(paint >> 8 & 255u), floor(l / sc))) {   /* between the pattern's dots */
                    id0 = 0; if (col2 >> 24 > 0u) base = rgb8(col2); else gap = true;
                }
            }
            if (b.s.x != 0u) {
                float sr = uintBitsToFloat(b.s.w); vec2 sl = sr == r ? l : floor((l + 0.5) * (sr / r));
                int hw = int(b.s.y), hh = int(b.s.z); ivec2 q = ivec2(sl) + ivec2(hw, hh);
                if (q.x >= 0 && q.y >= 0 && q.x < 2 * hw && q.y < 2 * hh) {
                    uvec2 s = skins.px[b.s.x - 1u + uint(q.y * 2 * hw + q.x)];
                    sa = float(s.x >> 24); sk = rgb8(s.x); sfx = s.y;
                }
            }
        }
        if (gap) { if (sa >= 128.0) sa = 255.0; else if (whole) sa = 0.0; else continue; }
        hit = true; break;
    }
    if (!hit) return vec4(0.0);
    float c2 = float((col2 >> 3 & 31u) << 11 | (col2 >> 10 & 63u) << 5 | (col2 >> 19 & 31u));
    vec3 o = base;
    for (int pass = sa >= 255.0 ? 1 : 0; pass < (sa > 0.0 ? 2 : 1); pass++) {   // the rubber, then the splat on it (both only where the splat's edge is see-through)
        vec3 c = pass == 0 ? base : sk; int id = pass == 0 ? id0 : int(sfx & 255u);
        float lo = pass == 0 ? c2 : float(sfx >> 8 & 65535u), s = mod(lo, 256.0), sd = floor(lo / 256.0), z = pass == 0 ? sc : float(sfx >> 24 & 127u) + 1.0;
        if (pass == 0 && !fxTwoColor(id)) { s = mod(l.x * 3.0 + l.y, 256.0); sd = float(seed & 255u); }
        if (fxScrollId(id)) c = floor(scrollShade(id, l, tq, c / 255.0, lo, int(pass == 0 ? paint >> 8 & 127u : sfx >> 24 & 127u)) * 255.0 + 0.5);
        else if (id > 0 && id <= FX_COUNT) c = floor(clamp(fxShade(id, floor(l / z), tq, c / 255.0, s, sd), 0.0, 1.0) * 255.0 + 0.5);
        o = pass == 0 ? c : floor((c * sa + o * (255.0 - sa)) / 255.0);
    }
    o = shine ? floor(o + (255.0 - o) * 0.8) : min(floor(o * mul), vec3(255.0));
    return vec4(o / 255.0, 1.0);
}

void main() {
    vec2 fc = gl_FragCoord.xy;
    float s = u.misc.x;
    vec4 ui = texelFetch(uiTex, ivec2(floor(fc / s)), 0);
    if (ui.a >= 1.0) { outColor = vec4(ui.rgb, 1.0); return; }
    float t = u.view.w;
    vec3 under = vec3(0.5);
    bool done = false;
    int nsw = int(u.canvas.w);
    for (int i = 0; i < nsw; i++) {
        vec4 r = u.sw[i].rect;
        if (fc.x >= r.x && fc.y >= r.y && fc.x < r.z && fc.y < r.w) {
            vec2 p = floor((fc - vec2(r.x, r.y)) / s);
            int id = int(mod(u.sw[i].info.x, 256.0));
            float c2 = floor(u.sw[i].info.x / 256.0);   // a two-colour paint's background colour (RGB565)
            if (fxScrollId(id)) {   // info.y carries the pattern too: pattern * 2 + red
                float mag = max(u.swScale[i / 4][i % 4], 1.0);   /* the big preview shows the pattern magnified */
                under = scrollShade(id, floor(p / mag), t, vec3(mod(u.sw[i].info.y, 2.0), u.sw[i].info.z, u.sw[i].info.w), c2, int(floor(u.sw[i].info.y / 2.0)));
                done = true; break;
            }
            float ss = fxTwoColor(id) ? mod(c2, 256.0) : p.x / 2.0, sd = fxTwoColor(id) ? floor(c2 / 256.0) : 77.0;
            under = fxShade(id, p, t, vec3(u.sw[i].info.y, u.sw[i].info.z, u.sw[i].info.w), ss, sd);
            done = true;
            break;
        }
    }
    if (!done && fc.x >= u.clip.x && fc.y >= u.clip.y && fc.x < u.clip.z && fc.y < u.clip.w) {
        vec2 cp = (fc - vec2(u.view.x, u.view.y)) / u.view.z;
        ivec2 ip = ivec2(floor(cp));
        if (ip.x >= 0 && ip.y >= 0 && float(ip.x) < u.canvas.x && float(ip.y) < u.canvas.y) {
            vec4 bal = balloonTop(ip, t);
            bool fb = bal.a > 0.0;
            if (fb && u.layer[0].w < 0.5) { outColor = vec4(mix(bal.rgb, ui.rgb, ui.a), 1.0); return; }   /* the layers behind it don't need drawing */
            vec2 ck = floor(fc / (u.misc.z * s));
            vec3 acc = fb ? bal.rgb : mod(ck.x + ck.y, 2.0) < 1.0 ? vec3(1.0) : vec3(0.8);
            int n = int(u.canvas.z);
            // over a balloon only the paint that's newer than it is drawn (older paint above such paint shows the balloon again):
            // the same as frontOver in doc.h
            for (int i = 0; i < n; i++) {
                float op = u.layer[i].x;
                if (op <= 0.0) continue;
                bool has = fb && u.layer[i].z > 0.5, mine = false, light = false; uint o = 0u; vec4 sub = vec4(0.0);
                if (has) {
                    o = ovAt(i, ip); mine = ovNewer(o);
                    if (mine) {
                        vec4 f = texelFetch(layFx, ivec3(ip, i), 0); int id = int(f.r * 255.0 + 0.5);
                        light = id == FX_RAYS || id == FX_BOLT || id == FX_EYE || ((id == FX_NEON || id == FX_NEON2) && mod(floor(f.g * 255.0 + 0.5), 64.0) > 15.5);
                        if (light) {   /* it shines on the newer paint under it, and on the balloon where that doesn't cover it */
                            float cv = float(o >> 11 & 63u) / 63.0;
                            vec4 b = cv < 1.0 ? vec4(vec3(float(o >> 27), float(o >> 22 & 31u), float(o >> 17 & 31u)) / 31.0, 1.0) : texelFetch(layCol, ivec3(ip, i), 0);
                            sub = vec4(mix(acc, b.rgb, b.a * cv), 1.0);
                        }
                    }
                }
                vec4 c = layerPx(i, ip, t, u.layer[i].y > 0.5, sub);
                if (c.a <= 0.0) continue;
                if (fb) {
                    if (gSrc != ip.x) { if (!has || !ovNewer(ovAt(i, ivec2(gSrc, ip.y)))) c.rgb = bal.rgb; }   /* grass blown over from next to it */
                    else if (!mine) c.rgb = bal.rgb;
                    else {
                        c.a = float(o >> 11 & 63u) / 63.0;
                        if (light || gSolid) c.a = 1.0;
                        else if (c.a < 1.0 && (gId == 0 || gId == FX_OVER)) c.rgb = vec3(float(o >> 27), float(o >> 22 & 31u), float(o >> 17 & 31u)) / 31.0;
                    }
                }
                acc = mix(acc, c.rgb, c.a * op);
            }
            if (!fb && u.misc.y > 0.5 && u.view.z >= 6.0) {
                vec2 fr = cp - vec2(ip);
                if (fr.x * u.view.z < 1.0 || fr.y * u.view.z < 1.0) acc = mix(acc, vec3(0.5), 0.45);
            }
            under = acc;
        } else under = vec3(123.0 / 255.0);   // the concept's 7B7B7B workspace
    }
    outColor = vec4(mix(under, ui.rgb, ui.a), 1.0);
}

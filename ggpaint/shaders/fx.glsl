// Shader paints. This file is compiled twice: as GLSL into the screen shader (live, animated on the GPU)
// and as C++ (src/fxcpu.h) so exports and thumbnails can bake the exact same colours on the CPU.
// Keep it to the common subset: no swizzles, no abs() (use FABS), scalar sin/cos only, float literals.
#ifndef __cplusplus
#define FXFN
#define FABS abs
#endif

#define FX_COUNT 109   /* 104..109: more rainbows */
#define FX_SCROLL0 96   /* 96..103: the pattern scrolling in 8 directions (see fxScrollShift) */
#define FX_PAGE 32   /* shader wells per page in the paint bar */

// Every paint repeats exactly every FX_LOOP seconds (48 frames at 12 fps, 96 at 24), so a GIF of one loop is seamless.
// Smooth motion uses whole turns per loop (FX_W = one turn), steady scrolling moves a whole number of pattern
// periods per loop, and flicker steps happen 12 or 24 times a second and are wrapped to the loop.
#define FX_LOOP 4.0
#define FX_W 1.5707963268

// Grass (not a palette paint, the Grass tool's own): fx = 200 | under-colour RGB565 << 8 | (height / 2) << 24 | 1 << 30 if
// the under colour was empty. The pixel slides sideways by grassSway(x, height above the blade's root, t), and the
// spot it leaves shows the under colour. Whole turns per loop, so it loops too.
// Bouncy ball (the Ball tool's own): fx = 201 | ball number << 8 over the whole box the ball bounces through; the
// colour there is what's under it. Each ball's settings are a row of 5 vec4s (see ballEval in screen.frag / doc.h).
// u = where in one bounce (0..1): the first BALL_CONTACT of it is on the ground squashing, the rest is in the air.
#define FX_BALL 201
// The ball's box keeps what was under it moving: fx = 201 | ball number (9 bits) << 8 | under-code (7 bits) << 17 |
// extra << 24. Under-code 0 = plain colour, 1..95 = that shader (extra = its stroke distance; drawn at 1x), BALL_U_GRASS = a grass
// blade (extra bits 0-5 = height / 2, laid out like FX_GRASS's top byte), BALL_U_MOLTEN = lava, BALL_U_FLAME = flames
// (extra bits 0-4 = height above the base / 4, bits 5-7 = full height / 16 - 1), BALL_U_LASER = a laser beam
// (extra bits 0-3 = distance from the beam's middle).
#define BALL_U_GRASS 120
#define BALL_U_MOLTEN 121
#define BALL_U_FLAME 122
#define BALL_U_LASER 123
// Plain paint put down after the grass next to it (fx = 207): looks like fx 0, but grass can't sway over it. Shader
// paint, laser beams and lava painted after nearby grass get bit 31 set instead, for the same reason.
#define FX_OVER 207
#define BALL_CONTACT 0.14
FXFN float ballLift(float u) {
    if (u < BALL_CONTACT) return 0.0;
    float v = (u - BALL_CONTACT) / (1.0 - BALL_CONTACT);
    return 4.0 * v * (1.0 - v);
}
FXFN float ballSy(float u, float S) {   // vertical scale: squashed on landing, stretched when it's moving fast
    if (u < BALL_CONTACT) return max(0.45, 1.0 - S * 0.32 * sin(3.14159265 * u / BALL_CONTACT));
    float v = (u - BALL_CONTACT) / (1.0 - BALL_CONTACT), sp = FABS(1.0 - 2.0 * v);
    return 1.0 + S * 0.2 * sp * sp * sp;
}
#define FX_GRASS 200
// Grass painted with a shader: fx = 202 | under-colour RGB444 << 8 | shader id << 20 | (height / 2) << 25 | 1 << 31 if
// the under colour was empty. The blade's colour is run through the shader where the blade grows.
#define FX_GRASSFX 202
// Grass with a shader from pages 2-3 (id > 31): fx = 206 | under-colour RGB333 << 8 | shader id << 17 | (height / 2) << 24 |
// 1 << 30 if the under colour was empty (the top byte is laid out like FX_GRASS's).
#define FX_GRASSFX2 206
#define GRASS_REACH 14
FXFN float hash21(vec2 p);
FXFN float vnoise(vec2 p);
// x, y: the pixel; h: its height above the blade's root, so (x, y + h) is about where the blade grows from. Each little
// patch of ground (a noise blob ~25 px across) gets its own wind timing and its own gusts, so the field ripples in
// spots instead of whole rows swaying together. Only time is in whole turns per loop, so it still loops exactly.
FXFN float grassSway(float x, float y, float h, float t) {
    float rx = x * 0.04, ry = (y + h) * 0.04;
    float p1 = 12.566 * vnoise(vec2(rx, ry)), p2 = 12.566 * vnoise(vec2(rx * 1.7 + 31.0, ry * 1.7 + 17.0));
    float p3 = 12.566 * vnoise(vec2(rx * 0.6 + 71.0, ry * 0.6 + 5.0));
    float w = 0.62 * sin(FX_W * t + p1) + 0.38 * sin(2.0 * FX_W * t + p2);
    float gust = 0.5 + 0.5 * sin(FX_W * t + p3);
    gust = gust * gust;
    float v = (0.035 * h * sqrt(h) * (0.25 + 0.75 * gust)) * w + 0.012 * h * gust;
    return floor(clamp(v, -14.0, 14.0) + 0.5);
}

FXFN float hash21(vec2 p) {
    uint x = uint(int(floor(p.x))) * 1664525u + uint(int(floor(p.y))) * 1013904223u + 374761393u;
    x = x ^ (x >> 16); x = x * 2246822519u; x = x ^ (x >> 13); x = x * 3266489917u; x = x ^ (x >> 16);
    return float(x & 16777215u) / 16777216.0;
}

FXFN float vnoise(vec2 p) {
    float ix = floor(p.x), iy = floor(p.y), fx = p.x - ix, fy = p.y - iy;
    float a = hash21(vec2(ix, iy)), b = hash21(vec2(ix + 1.0, iy));
    float c = hash21(vec2(ix, iy + 1.0)), d = hash21(vec2(ix + 1.0, iy + 1.0));
    float ux = fx * fx * (3.0 - 2.0 * fx), uy = fy * fy * (3.0 - 2.0 * fy);
    return mix(mix(a, b, ux), mix(c, d, ux), uy);
}

// Flames (the Fire tool's own): fx = 203 | under-colour RGB444 << 8 | (height above the flame's base / 2) << 20 |
// (the flame's full height / 4) << 26 | 1 << 31 if the under colour was empty. Rising noise decides, for each pixel and
// moment, whether the flame reaches it (always near the base, only in leaping tongues near the top); where it doesn't,
// what was under it shows. flameHeat > FLAME_EDGE is fire. Defined after vnoiseY below.
#define FX_FLAME 203
#define FLAME_EDGE 0.25

// value noise that repeats every py cells in y (for flames that scroll a whole period per loop)
FXFN float vnoiseY(vec2 p, float py) {
    float ix = floor(p.x), iy = floor(p.y), fx = p.x - ix, fy = p.y - iy;
    float y0 = mod(iy, py), y1 = mod(iy + 1.0, py);
    float a = hash21(vec2(ix, y0)), b = hash21(vec2(ix + 1.0, y0));
    float c = hash21(vec2(ix, y1)), d = hash21(vec2(ix + 1.0, y1));
    float ux = fx * fx * (3.0 - 2.0 * fx), uy = fy * fy * (3.0 - 2.0 * fy);
    return mix(mix(a, b, ux), mix(c, d, ux), uy);
}

// how hot the flame is at pixel (x, y), h above its base, in a flame H tall, at time t (loops: the noise rises a
// whole number of periods per loop)
FXFN float flameHeat(float x, float y, float h, float H, float t) {
    float tq = mod(floor(t * 60.0 + 0.001), 60.0 * FX_LOOP) / 60.0;   /* wrapped 60ths: exactly the same one loop later, no edge pixel flips from rounding */
    float n = vnoiseY(vec2(x * 0.09, y * 0.07 + tq * 3.0), 3.0 * FX_LOOP) * 0.6 + vnoiseY(vec2(x * 0.21, y * 0.17 + tq * 6.0), 6.0 * FX_LOOP) * 0.4;
    float u = h / max(H, 1.0);
    return n * 1.4 + 0.32 - u * 1.35;
}
FXFN vec3 flameColor(float heat) {   // deep red at the ragged edges, orange, then a yellow-white core
    float k = clamp((heat - FLAME_EDGE) / 0.8, 0.0, 1.0);
    vec3 c = mix(vec3(0.72, 0.1, 0.03), vec3(1.0, 0.55, 0.06), clamp(k * 2.2, 0.0, 1.0));
    return mix(c, vec3(1.0, 0.94, 0.62), clamp(k * 2.0 - 1.0, 0.0, 1.0));
}

// molten lava (the Fire tool's lava, fx = 204): dark red crust with bright veins, the whole thing crawling downward
// (the noise slides exactly 8 and 16 periods per loop)
#define FX_MOLTEN 204
FXFN vec3 moltenColor(float x, float y, float t) {
    float n = vnoiseY(vec2(x * 0.04, y * 0.04 - t * 2.0), 8.0) * 0.6 + vnoiseY(vec2(x * 0.11, y * 0.11 - t * 4.0), 16.0) * 0.4;
    float vein = clamp(1.0 - FABS(n - 0.5) * 5.0, 0.0, 1.0);
    vec3 c = mix(vec3(0.38, 0.05, 0.02), vec3(1.0, 0.42, 0.04), smoothstep(0.3, 0.72, n));
    return mix(c, vec3(1.0, 0.88, 0.35), vein * vein * 0.9);
}

// the laser pointer's beam (fx = 205 | distance along the beam (16 bits) << 8 | how far from the middle of the beam
// (0 centre .. 15 edge) << 24; the colour is the beam's colour): a white-hot core, pulses running along the beam
// away from the pointer (3 per loop) and a faint 12-a-second flicker
#define FX_LASER 205
FXFN vec3 laserColor(vec3 base, float along, float q, float t) {
    float tw = t * 6.2831853 / FX_LOOP;
    float k = q / 15.0, p = 0.5 + 0.5 * sin(along * 0.12 - tw * 3.0);
    float fl = 0.88 + 0.12 * hash21(vec2(floor(along / 5.0), mod(floor(t * 12.0 + 0.001), 12.0 * FX_LOOP)));
    float core = clamp(1.0 - k * 2.2, 0.0, 1.0);
    vec3 c = base * (0.7 + 0.45 * p) * fl;
    return mix(c, vec3(1.0, 1.0, 1.0), core * (0.55 + 0.35 * p));
}

// the frame-step counter: n steps per second, wrapped so it repeats every loop
FXFN float fxStep(float t, float n) { return mod(floor(t * n + 0.001), n * FX_LOOP); }

// God rays (the God Rays tool): fx = 208 | light colour RGB444 << 8 | strength 0..63 << 20 | the ray's own random
// number 0..63 << 26; the pixel's colour is the picture under the light. The light breathes, soft streaks drift down
// it and specks of dust glint as they fall (time in 60ths, wrapped, so it loops exactly).
#define FX_RAYS 208
FXFN float raysAmount(float x, float y, float t, float k, float seed) {
    float tq = fxStep(t, 60.0) / 60.0, tw = tq * FX_W;
    /* breathing and streaks follow the picture, not the ray, so where rays cross they line up with no seam;
       the ray's own number only places its dust */
    float breathe = 0.78 + 0.22 * sin(tw + x * 0.004);
    float streak = vnoiseY(vec2(x * 0.045, y * 0.012 - tq), 4.0);
    float mote = step(0.993, hash21(vec2(floor(x / 2.0) + seed * 97.0, mod(floor((y - tq * 16.0) / 2.0), 32.0))));
    return clamp(k * breathe * (0.6 + 0.65 * streak) + k * mote * 1.2, 0.0, 1.0);
}
// the light over the picture: brightens it (screen) and tints it towards the light's colour, so a coloured ray
// still shows on white; it never goes darker than the light's own colour
FXFN vec3 raysOver(vec3 under, vec3 tint, float a) {
    vec3 o = vec3(1.0) - (vec3(1.0) - under) * (vec3(1.0) - tint * a);
    float lum = (under.x + under.y + under.z) / 3.0;   /* the lighter the picture, the more it takes the light's colour */
    return mix(o, tint, clamp(a * (0.3 + 0.75 * lum), 0.0, 1.0));
}

// Googly eyes (the Googly Eyes tool): fx = 209 | radius - 1 (6 bits) << 8 | x offset from the eye's middle + 64 (7 bits)
// << 14 | y offset + 64 (7 bits) << 21 | mode << 28 (0 the pupil rolls back and forth along the bottom, 1 it rolls round
// the rim) | its own phase 0..7 << 29. The pixel's colour is what's under the eye (it shows past the rim's soft edge).
// Heartbeat wire (the Heartbeat Wire tool): fx = 210 | distance along the wire (16 bits) << 8 | the wire's length / 8 << 24;
// the pixel's colour is the chrome, baked. Once a second a beat sweeps along it like a heart monitor's trace: the chrome
// flares white-hot at the sweep and dims back down behind it.
#define FX_WIRE 210
FXFN vec3 wireColor(vec3 c, float along, float L, float t) {
    float tq = fxStep(t, 60.0) / 60.0, head = fract(tq) * (L * 1.25 + 40.0) - 20.0, back = head - along;
    float g = back >= 0.0 ? exp(-back / (L * 0.3 + 30.0)) : exp(back * 0.6);
    float hot = exp(-back * back / 18.0);
    vec3 o = c * (0.82 + 0.35 * g) + vec3(0.85, 0.9, 1.0) * (hot * 0.8);
    return vec3(min(o.x, 1.0), min(o.y, 1.0), min(o.z, 1.0));
}
// Lightning (the Lightning tool): two different bolts are baked along the same ends (A and B) and they take turns:
// one strikes each second, so it seems to strike again along a new path. fx = 211 | A's distance 0..14 (15 = not here)
// << 8 | B's << 12 | A's fork level (0 main, 1 branch, 2 twig) << 16 | B's << 18 | phase 0..7 << 20 | the bolt's colour
// RGB333 << 23. The pixel's colour is what's under it. boltAmount gives how much light is on the pixel now (0..1).
#define FX_BOLT 211
FXFN float boltAmount(float qa, float qb, float la, float lb, float phase, float t) {
    float tq = fxStep(t, 60.0) / 60.0 + phase * 0.125, s = fract(tq);
    bool useB = mod(floor(tq), 2.0) > 0.5;
    float q = useB ? qb : qa, lv = useB ? lb : la;
    if (q > 14.5) return 0.0;
    float qn = q / 14.0;
    float shape = qn < 0.3 ? 1.0 : 0.6 * ((1.0 - qn) / 0.7) * ((1.0 - qn) / 0.7);
    float env = s < 0.05 ? 1.0 : (s < 0.09 ? 0.3 : (s < 0.14 ? 0.95 : 0.65 * exp(-(s - 0.14) * 7.0)));
    if (s > 0.7) env = 0.0;
    if (lv > 0.5) env *= s < 0.2 ? 1.0 : exp(-(s - 0.2) * 14.0 * lv);   /* the forks die away first */
    return clamp(shape * env, 0.0, 1.0);
}
// Neon sign (the Neon Sign tool): fx = 212 | q (6 bits) << 8 | the gas's colour RGB555 << 14 | phase 0..3 << 29 | faulty << 31.
// q 0..15 is the glass tube (0 its middle, 15 its edge), 16..63 the glow round it (16 strongest). Under the glow the
// pixel's colour is the picture it falls on. neonLight is how bright the sign is right now (0..1): it breathes gently,
// a faint ripple runs through the gas, and once a loop it stutters for a moment; a faulty one also cuts out in bursts.
#define FX_NEON 212
FXFN float neonLight(float ph, float bad, float x, float y, float t) {
    float tq = fxStep(t, 60.0) / 60.0, tw = tq * FX_W, k = fxStep(t, 12.0);
    float v = 0.94 + 0.045 * sin(tw + ph * 1.9) + 0.04 * sin(tw * 3.0 + x * 0.021 + y * 0.015 + ph * 2.7);
    v = v - 0.03 * hash21(vec2(k, ph + 11.0));
    float s = tq - (0.7 + ph * 0.8);
    if (s >= 0.0 && s < 0.07) v = v * 0.78;
    if (s >= 0.13 && s < 0.18) v = v * 0.86;
    if (bad > 0.5) {
        float k0 = 4.0 + ph * 2.0, k1 = 26.0 + ph * 3.0;
        bool burst = (k >= k0 && k < k0 + 8.0) || (k >= k1 && k < k1 + 11.0);
        if (burst && hash21(vec2(k, ph + 40.0)) < 0.55) v = v * 0.08;
    }
    return clamp(v, 0.0, 1.0);
}
// Neon with a pattern / shader paint and a flicker speed: fx = 213 | q << 8 | paint record 0..255 << 14 | phase 0..3 << 22 |
// background pixel of the pattern << 24 | distance along the tube / 2 (7 bits) << 25. The records (colours, shader,
// flicker) are a table: g_neonRecs in doc.h, u.neon in screen.frag. FX_NEON (212) is what the first version drew.
// neonRate: how many stutters a loop each speed setting gives. bad = the tube also cuts out in bursts.
#define FX_NEON2 213
FXFN float neonRate(float sp) {
    if (sp < 4.5) return floor(sp + 0.5);
    if (sp < 5.5) return 6.0;
    if (sp < 6.5) return 8.0;
    if (sp < 7.5) return 12.0;
    if (sp < 8.5) return 16.0;
    return sp < 9.5 ? 20.0 : 24.0;
}
FXFN float neonLight2(float ph, float bad, float sp, float x, float y, float t) {
    float n = neonRate(sp); if (n < 0.5) return 0.95;   /* speed 0: a steady light */
    float tq = fxStep(t, 60.0) / 60.0, tw = tq * FX_W;
    float v = 0.94 + 0.045 * sin(tw * (floor(n / 4.0) + 1.0) + ph * 1.9) + 0.04 * sin(tw * (floor(n / 2.0) + 3.0) + x * 0.021 + y * 0.015 + ph * 2.7);
    v = v - 0.03 * hash21(vec2(fxStep(t, 12.0), ph + 11.0));
    float len = FX_LOOP / n, c = floor(tq / len), s = tq - c * len - hash21(vec2(c, ph + 60.0)) * max(0.0, len - 0.25);   /* one stutter in each slice of the loop */
    if (s >= 0.0 && s < 0.09) v = v * 0.74;
    if (s >= 0.15 && s < 0.2) v = v * 0.86;
    if (bad > 0.5) {
        float len2 = FX_LOOP / (floor(n / 2.0) + 1.0), c2 = floor(tq / len2), s2 = tq / len2 - c2 - hash21(vec2(c2, ph + 80.0)) * 0.5;
        float hz = n > 11.0 ? 20.0 : 12.0;
        if (s2 >= 0.0 && s2 < 0.5 && hash21(vec2(fxStep(t, hz), ph + 40.0)) < 0.55) v = v * 0.08;
    }
    return clamp(v, 0.0, 1.0);
}
// hot: how white the middle of the glass is (less for a patterned or shaded tube, so its paint shows)
FXFN vec3 neonTube(vec3 tint, float q, float v, float hot) {   // the glass: a white-hot middle, the gas's colour at its sides; grey-tinted when it's out
    float k = q / 15.0, core = clamp(1.15 - k * 1.55, 0.0, 1.0);
    core = core * core * (3.0 - 2.0 * core);
    vec3 lit = mix(tint * (1.0 - 0.22 * k * k), vec3(1.0), core * hot);
    vec3 cold = tint * 0.25 + vec3(0.14 + 0.16 * core);
    return mix(cold, lit, v);
}
FXFN float neonGlow(float q, float v) { float g = (64.0 - q) / 48.0; return 0.62 * g * g * v; }   // the light on what's round it
#define FX_EYE 209
FXFN float eyeCover(float px, float py, float R) { return clamp(R + 0.5 - sqrt(px * px + py * py), 0.0, 1.0); }
FXFN vec3 eyeColor(float px, float py, float R, float mode, float phase, float t) {
    float tw = fxStep(t, 60.0) / 60.0 * FX_W, ph = phase * 0.7853982;
    float d = sqrt(px * px + py * py), rim = max(1.0, R * 0.09);
    float pr = R * 0.52, travel = max(0.0, R - rim - pr - 0.3);
    float ang = 1.5707963 + 1.25 * sin(tw * 2.0 + ph) + 0.18 * sin(tw * 6.0 + ph * 2.0);   /* swinging along the bottom, with a wobble */
    if (mode > 0.5) ang = tw * 2.0 + ph;                                                     /* round and round */
    float cx = travel * cos(ang), cy = travel * sin(ang);
    /* a clear drop of water over the whole eye: a dome that bends what's under it like a lens near its edge */
    float u = clamp(d / R, 0.0, 1.0), z = sqrt(max(0.0, 1.0 - u * u)), lens = 0.8 + 0.2 * z;
    float ox = px, oy = py; px = px * lens; py = py * lens;
    float sh = clamp(d / R, 0.0, 1.0);
    vec3 col = vec3(0.98, 0.98, 0.96) - vec3(0.2, 0.2, 0.16) * (sh * sh) * clamp(0.5 + py / R, 0.0, 1.0);   /* the white, a little shaded underneath */
    float qx = px - cx, qy = py - cy, dp = sqrt(qx * qx + qy * qy);
    col = mix(col, vec3(0.04, 0.04, 0.05), clamp(pr + 0.5 - dp, 0.0, 1.0));
    float gx = qx + pr * 0.38, gy = qy + pr * 0.38, gr = max(0.8, pr * 0.24);
    col = mix(col, vec3(1.0), clamp(gr + 0.5 - sqrt(gx * gx + gy * gy), 0.0, 1.0) * step(dp, pr));   /* a glint on the pupil */
    col = mix(col, vec3(0.05, 0.05, 0.06), clamp(d - (R - rim) + 0.5, 0.0, 1.0));                  /* the black rim */
    /* the drop's shine (stays put while the pupil rolls under it) */
    float e3 = (1.0 - z) * (1.0 - z) * (1.0 - z);
    col = mix(col, vec3(0.7, 0.78, 0.88), 0.03 + 0.07 * clamp(0.5 + oy / R, 0.0, 1.0));                /* the water's own faint sky-blue reflection */
    col = col * (1.0 - 0.35 * e3) + vec3(0.06, 0.09, 0.14) * e3;                                         /* a darker, bluish edge, like the side of a drop */
    float hx = ox / R + 0.34, hy = oy / R + 0.4, ha = hx * 0.8 + hy * 0.6, hb = hy * 0.8 - hx * 0.6;
    float big = clamp((1.0 - (ha * ha / 0.075 + hb * hb / 0.018)) * 3.0, 0.0, 1.0);
    col = mix(col, vec3(1.0), 0.85 * big);                                                               /* the window reflection, top left, crisp */
    float arc = clamp(1.0 - FABS(u - 0.84) / 0.05, 0.0, 1.0) * clamp(-(ox + oy) / R * 1.4, 0.0, 1.0);
    col = mix(col, vec3(1.0), 0.6 * arc);                                                                /* a thin bright edge along the top left */
    float sx = ox / R + 0.5, sy = oy / R + 0.28, spot = clamp(1.0 - (sx * sx + sy * sy) / 0.006, 0.0, 1.0);
    col = mix(col, vec3(1.0), spot);                                                                     /* a sharp sparkle */
    float bx = ox / R - 0.42, by = oy / R - 0.44, glow = clamp(1.0 - (bx * bx + by * by) / 0.02, 0.0, 1.0);
    float band = clamp(1.0 - FABS(u - 0.86) / 0.1, 0.0, 1.0) * clamp((ox + oy) / R, 0.0, 1.0);
    col = col + vec3(0.45, 0.5, 0.55) * (0.6 * glow * glow + 0.55 * band * band);                          /* light through the drop, bottom right */
    col = vec3(min(col.x, 1.0), min(col.y, 1.0), min(col.z, 1.0));
    return col;
}

FXFN vec3 hsv2rgb(float h, float s, float v) {
    float hh = fract(h) * 6.0;
    float r = clamp(FABS(hh - 3.0) - 1.0, 0.0, 1.0);
    float g = clamp(2.0 - FABS(hh - 2.0), 0.0, 1.0);
    float b = clamp(2.0 - FABS(hh - 4.0), 0.0, 1.0);
    return mix(vec3(1.0), vec3(r, g, b), s) * v;
}

FXFN vec3 rgb2hsv(vec3 c) {
    float mx = max(c.x, max(c.y, c.z)), mn = min(c.x, min(c.y, c.z)), d = mx - mn;
    float h = 0.0;
    if (d > 0.00001) {
        if (mx == c.x) h = (c.y - c.z) / d;
        else if (mx == c.y) h = 2.0 + (c.z - c.x) / d;
        else h = 4.0 + (c.x - c.y) / d;
        h = fract(h / 6.0 + 1.0);
    }
    return vec3(h, mx > 0.0 ? d / mx : 0.0, mx);
}

// Two-colour paints (March, Checker, Candy) use the foreground and the background colour. Their second colour is
// packed as RGB565 into the s and seed bytes (s = low byte), so those paints don't get a stroke distance or seed.
FXFN bool fxTwoColor(int id) { return id == 11 || id == 16 || id == 29 || (id >= 66 && id <= 74) || (id >= FX_SCROLL0 && id < FX_SCROLL0 + 8); }

// Scrolling patterns (ids 96..103, shown first in the shader bar): the stroke's pattern slides in one of 8 directions
// (k = id - 96: up, up-right, right, down-right, down, down-left, left, up-left), 8 px a second: 4 whole pattern
// periods per loop. fx = id | background RGB565 << 8 | pattern << 24 (no scale); the colour is the foreground.
// The pattern itself is looked up by the caller (screen.frag has the table in its uniforms, fxcpu.h has PATTERNS).
FXFN bool fxScrollId(int id) { return id >= FX_SCROLL0 && id < FX_SCROLL0 + 8; }
FXFN vec2 fxScrollShift(int id, float t) {
    int k = id - FX_SCROLL0;
    float dx = (k == 1 || k == 2 || k == 3) ? 1.0 : ((k == 5 || k == 6 || k == 7) ? -1.0 : 0.0);
    float dy = (k == 3 || k == 4 || k == 5) ? 1.0 : ((k == 7 || k == 0 || k == 1) ? -1.0 : 0.0);
    float d = floor(fxStep(t, 60.0) / 60.0 * 8.0 + 0.001);
    return vec2(dx * d, dy * d);
}
FXFN vec3 fxColor2(float s, float seed) {
    float v = s + seed * 256.0;
    return vec3(floor(v / 2048.0) / 31.0, mod(floor(v / 32.0), 64.0) / 63.0, mod(v, 32.0) / 31.0);
}

// Pages 2 and 3 of the shader bar (ids 32..95). tq is the time in 60ths of a second, wrapped to the loop, so every
// one of these is exactly the same one loop later; smooth motion uses whole turns (tw), scrolling whole periods.
FXFN vec3 fxShade2(int id, vec2 p, float tq, vec3 base, float s, float seed) {
    float tw = tq * FX_W;
    float L = base.x * 0.3 + base.y * 0.59 + base.z * 0.11;
    if (id == 32) {                                  // Sunset: warm sky bands drifting down
        float v = 0.5 + 0.5 * sin(p.y * 0.035 - tw * 2.0 + 0.6 * sin(p.x * 0.02 + tw));
        vec3 c = mix(vec3(0.35, 0.08, 0.45), mix(vec3(1.0, 0.35, 0.15), vec3(1.0, 0.85, 0.3), v * v), v);
        return mix(c, base, 0.2);
    }
    if (id == 33) {                                  // Ice: pale crystal facets, a glint sweeping across
        float n = floor(vnoise(vec2(p.x * 0.07, p.y * 0.07)) * 5.0) / 4.0;
        float g = pow(0.5 + 0.5 * sin((p.x + p.y) * 0.045 - tw * 2.0), 24.0);
        vec3 c = mix(vec3(0.55, 0.78, 0.95), vec3(0.95, 0.99, 1.0), n) * 0.8 + base * 0.2;
        return mix(c, vec3(1.0), g);
    }
    if (id == 34) {                                  // Toxic: glowing green sludge that churns
        float n = vnoise(vec2(p.x * 0.05 + 0.8 * cos(tw), p.y * 0.05 + 0.8 * sin(tw)));
        float b = vnoise(vec2(p.x * 0.15 - 0.6 * sin(tw * 2.0), p.y * 0.15 + 0.6 * cos(tw * 2.0)));
        vec3 c = mix(vec3(0.05, 0.25, 0.02), vec3(0.45, 1.0, 0.1), smoothstep(0.35, 0.75, n));
        return mix(c, vec3(0.85, 1.0, 0.5), clamp(pow(b, 6.0) * 1.5, 0.0, 1.0)) * 0.85 + base * 0.15;
    }
    if (id == 35) {                                  // Stars: the colour as a night sky full of twinkling stars
        float r = hash21(p);
        float k = 0.5 + 0.5 * sin(tw * 2.0 + r * 628.0);
        float b = step(0.996, hash21(vec2(p.x + 7.0, p.y)));
        return base * 0.12 + vec3(step(0.985, r) * k) + vec3(0.6, 0.7, 1.0) * (b * (1.0 - k));
    }
    if (id == 36) {                                  // Scanlines: an old monitor, a bright band rolling down it
        float line = 0.72 + 0.28 * step(1.0, mod(p.y, 2.0));
        float roll = pow(0.5 + 0.5 * sin(p.y * 0.04 - tw * 2.0), 8.0);
        return (base + vec3(roll * 0.22)) * line;
    }
    if (id == 37) {                                  // Lightning: storm-dark colour that flashes now and then (12 a second)
        float k = fxStep(tq, 12.0);
        float f = step(0.86, hash21(vec2(k, 7.0)));
        float bx = mod(p.x, 32.0) - 16.0 - 16.0 * (vnoise(vec2(p.y * 0.08, k)) - 0.5);
        float bolt = step(FABS(bx), 1.0);
        return mix(base * 0.25, vec3(1.0), f * (0.55 + 0.45 * bolt));
    }
    if (id == 38) {                                  // Tie-Dye: swirls of every colour spreading from tile centres
        float dx = mod(p.x, 96.0) - 48.0, dy = mod(p.y, 96.0) - 48.0;
        float d = sqrt(dx * dx + dy * dy);
        float h = d / 48.0 + 0.18 * sin(dx * 0.07 + tw) + 0.18 * sin(dy * 0.07 - tw) - tq / FX_LOOP;
        return mix(hsv2rgb(h, 0.8, 1.0), base, 0.15);
    }
    if (id == 39) {                                  // Lava Lamp: soft blobs of the colour rising through dark liquid (64 px a loop)
        float sum = 0.0;
        for (int i = 0; i < 3; i++) {
            float fi = float(i);
            float bx = 16.0 + fi * 16.0 + 6.0 * sin(tw * (fi + 1.0) + fi * 2.0);
            float by = mod(64.0 - fi * 21.0 - tq * 16.0, 64.0);
            float dx = mod(p.x, 64.0) - bx, dy = mod(p.y, 64.0) - by;
            dy = dy - 64.0 * floor(dy / 64.0 + 0.5);
            sum = sum + 60.0 / (dx * dx + dy * dy + 1.0);
        }
        float k = smoothstep(0.8, 1.2, sum);
        return mix(base * 0.18 + vec3(0.08, 0.0, 0.1), mix(base, vec3(1.0), 0.2), k);
    }
    if (id == 40) {                                  // Zebra: wavy black stripes over the colour
        float v = sin(p.x * 0.18 + 5.0 * vnoise(vec2(p.x * 0.02, p.y * 0.03)) + 0.4 * sin(tw + p.y * 0.02));
        return mix(base, vec3(0.04), step(0.25, v));
    }
    if (id == 41) {                                  // Leopard: dark rosettes on the colour
        float n = vnoise(vec2(p.x * 0.13, p.y * 0.13));
        float ring = step(0.6, n) * step(n, 0.7), spot = step(0.7, n);
        float sh = 0.92 + 0.08 * sin(tw + p.x * 0.05);
        return (base * ((1.0 - ring) * (1.0 - spot * 0.35)) + vec3(0.08, 0.05, 0.02) * ring) * sh;
    }
    if (id == 42) {                                  // Wood: grain rings in the colour, a sheen gliding over them
        float g = fract((p.y + 7.0 * vnoise(vec2(p.x * 0.02, p.y * 0.08))) * 0.11);
        vec3 c = base * (0.55 + 0.35 * smoothstep(0.0, 0.8, g) - 0.25 * step(0.85, g));
        return c + vec3(0.25) * pow(0.5 + 0.5 * sin(p.x * 0.03 - tw), 10.0);
    }
    if (id == 43) {                                  // Marble: veined stone that slowly flows
        float n = vnoise(vec2(p.x * 0.02 + 0.3 * cos(tw), p.y * 0.02 + 0.3 * sin(tw)));
        float v = FABS(sin(p.x * 0.025 + p.y * 0.015 + n * 9.0));
        return mix(base * 0.35, mix(base, vec3(1.0), 0.7), pow(v, 0.4));
    }
    if (id == 44) {                                  // Gold: polished metal, a glint sliding along
        float v = 0.5 + 0.5 * sin(p.y * 0.12 + 2.0 * sin(p.x * 0.04));
        vec3 gold = mix(vec3(0.45, 0.28, 0.05), vec3(1.0, 0.85, 0.35), v);
        float g = pow(0.5 + 0.5 * sin((p.x + p.y * 0.5) * 0.06 - tw * 2.0), 20.0);
        return mix(mix(gold, base, 0.15), vec3(1.0, 0.98, 0.85), g);
    }
    if (id == 45) {                                  // Holo: holographic foil shifting its rainbow
        float h = (p.x - p.y) * 0.004 + 0.12 * sin(p.x * 0.05 + tw) + 0.12 * sin(p.y * 0.06 - tw) + tq / FX_LOOP;
        return mix(hsv2rgb(h, 0.45, 1.0), base, 0.25);
    }
    if (id == 46) {                                  // Confetti: little squares of every colour falling (whole 64 px tiles a loop)
        float col = floor(p.x / 4.0);
        float sp = 1.0 + floor(hash21(vec2(col, 3.0)) * 3.0);
        float yy = p.y - tq * sp * 16.0 + floor(hash21(vec2(col, 9.0)) * 64.0);
        float cell = mod(floor(yy / 4.0), 16.0);
        float on = step(0.86, hash21(vec2(col, cell)));
        return mix(base, hsv2rgb(hash21(vec2(col, cell + 40.0)), 0.9, 1.0), on);
    }
    if (id == 47) {                                  // Snow: flakes drifting down over the colour
        float col = floor(p.x / 3.0);
        float yy = p.y - tq * 16.0 + floor(hash21(vec2(col, 1.0)) * 64.0);
        float cell = mod(floor(yy / 8.0), 8.0);
        float flake = step(0.8, hash21(vec2(col, cell))) * step(mod(yy, 8.0), 1.5);
        return mix(base, vec3(1.0), flake);
    }
    if (id == 48) {                                  // Clouds: soft clouds drifting through a sky of the colour
        float n = vnoise(vec2(p.x * 0.02 + 1.2 * cos(tw), p.y * 0.03 + 0.4 * sin(tw))) * 0.65 + vnoise(vec2(p.x * 0.06 - 0.8 * cos(tw), p.y * 0.06)) * 0.35;
        return mix(base, vec3(1.0), smoothstep(0.45, 0.75, n));
    }
    if (id == 49) {                                  // Smoke: grey wisps curling up out of the colour
        float n = vnoiseY(vec2(p.x * 0.04 + 0.5 * sin(p.y * 0.03 + tw), p.y * 0.04 + tq * 2.0), 8.0);
        float n2 = vnoiseY(vec2(p.x * 0.09, p.y * 0.09 + tq * 4.0), 16.0);
        return mix(base * 0.5, vec3(0.7, 0.7, 0.72), smoothstep(0.4, 0.8, n * 0.7 + n2 * 0.3));
    }
    if (id == 50) {                                  // Caustics: rippling light like the bottom of a pool
        float a = vnoise(vec2(p.x * 0.05 + 0.7 * cos(tw), p.y * 0.05 + 0.7 * sin(tw)));
        float b = vnoise(vec2(p.x * 0.05 - 0.7 * sin(tw) + 10.0, p.y * 0.05 + 0.7 * cos(tw) + 10.0));
        float c = pow(clamp(1.0 - FABS(a - b) * 6.0, 0.0, 1.0), 3.0);
        return base * 0.7 + vec3(0.6, 0.85, 1.0) * (c * 0.6);
    }
    if (id == 51) {                                  // Radar: a beam sweeping round each tile, once a loop
        float dx = mod(p.x, 64.0) - 32.0, dy = mod(p.y, 64.0) - 32.0;
        float d = sqrt(dx * dx + dy * dy), in_ = step(d, 30.0);
        float ca = cos(tw), sa = sin(tw);
        float along = dx * ca + dy * sa, side = dy * ca - dx * sa;
        float beam = step(0.0, along) * clamp(1.0 - FABS(side) / 2.5, 0.0, 1.0);
        float trail = step(0.0, along) * step(side, 0.0) * clamp(1.0 + side / (d * 0.6 + 1.0), 0.0, 1.0);
        float ring = step(FABS(mod(d, 10.0) - 5.0), 0.5);
        return base * 0.15 + base * ((beam + trail * 0.5 + ring * 0.3) * in_);
    }
    if (id == 52) {                                  // Kaleido: plasma mirrored into kaleidoscope tiles
        float x = FABS(mod(p.x, 64.0) - 32.0), y = FABS(mod(p.y, 64.0) - 32.0);
        float v = sin(x * 0.12 + tw) + sin(y * 0.1 - tw) + sin((x + y) * 0.08 + tw * 2.0) + sin(x * y * 0.004 - tw);
        return mix(hsv2rgb(v * 0.15 + tq / FX_LOOP, 0.8, 1.0), base, 0.2);
    }
    if (id == 53) {                                  // Trippy: tight bands of colour that bend and race
        float v = sin(p.x * 0.05 + tw) + sin(p.y * 0.07 - tw * 2.0) + sin((p.x - p.y) * 0.03 + tw);
        return hsv2rgb(v * 0.6 + tq * (2.0 / FX_LOOP), 1.0, 0.6 + 0.4 * sin(v * 6.0));
    }
    if (id == 54) {                                  // Swirl: twisted stripes spinning in each tile
        float dx = mod(p.x, 48.0) - 24.0, dy = mod(p.y, 48.0) - 24.0;
        float d = sqrt(dx * dx + dy * dy), a = tw + d * 0.06;
        float v = step(0.5, fract((dx * cos(a) - dy * sin(a)) / 10.0));
        return mix(base, mix(base, vec3(1.0), 0.6), v) * (1.0 - 0.4 * smoothstep(18.0, 24.0, d));
    }
    if (id == 55) {                                  // Blocks: square tiles lighting up in waves
        float v = 0.5 + 0.5 * sin(floor(p.x / 8.0) * 0.6 + floor(p.y / 8.0) * 0.35 - tw * 2.0);
        float edge = step(1.0, mod(p.x, 8.0)) * step(1.0, mod(p.y, 8.0));
        return base * ((0.35 + 0.75 * v) * (0.6 + 0.4 * edge));
    }
    if (id == 56) {                                  // Equalizer: bars bouncing, green to red
        float col = floor(p.x / 6.0);
        float k = 1.0 + floor(hash21(vec2(col, 2.0)) * 4.0);
        float h = 0.15 + 0.85 * (0.5 + 0.5 * sin(tw * k + hash21(vec2(col, 5.0)) * 6.2831853));
        float y = mod(p.y, 48.0) / 48.0;
        float lit = step(1.0 - h, y) * step(1.0, mod(p.x, 6.0)) * step(1.0, mod(p.y, 3.0));
        vec3 c = mix(vec3(1.0, 0.15, 0.1), mix(vec3(1.0, 0.9, 0.1), vec3(0.2, 1.0, 0.2), smoothstep(0.4, 0.7, y)), smoothstep(0.1, 0.35, y));
        return mix(base * 0.15, c, lit);
    }
    if (id == 57) {                                  // Marquee: bulbs chasing along, 8 steps a second
        float cx = floor(p.x / 6.0), cy = floor(p.y / 6.0);
        float dx = mod(p.x, 6.0) - 2.5, dy = mod(p.y, 6.0) - 2.5;
        float on = step(mod(cx + cy + fxStep(tq, 8.0), 3.0), 0.5);
        vec3 lamp = mix(base * 0.4, mix(base, vec3(1.0, 0.95, 0.6), 0.5), on);
        return mix(base * 0.2, lamp, step(dx * dx + dy * dy, 5.0));
    }
    if (id == 58) {                                  // Fireflies: glowing dots wandering over the dark colour
        float cx = floor(p.x / 32.0), cy = floor(p.y / 32.0);
        float h1 = hash21(vec2(cx, cy)), h2 = hash21(vec2(cx + 13.0, cy));
        float bx = 16.0 + 10.0 * sin(tw * (1.0 + floor(h1 * 2.0)) + h2 * 6.28);
        float by = 16.0 + 10.0 * cos(tw * (1.0 + floor(h2 * 2.0)) + h1 * 6.28);
        float dx = mod(p.x, 32.0) - bx, dy = mod(p.y, 32.0) - by;
        float g = exp(-(dx * dx + dy * dy) / 6.0) * (0.5 + 0.5 * sin(tw * 3.0 + h1 * 6.28));
        return base * 0.18 + vec3(0.85, 1.0, 0.3) * g;
    }
    if (id == 59) {                                  // Sonar: one ring spreading from each tile's middle per loop
        float dx = mod(p.x, 64.0) - 32.0, dy = mod(p.y, 64.0) - 32.0;
        float d = sqrt(dx * dx + dy * dy), u = tq / FX_LOOP;
        float ring = clamp(1.0 - FABS(d - u * 44.0) / 2.0, 0.0, 1.0) * (1.0 - u);
        return base * 0.3 + mix(base, vec3(1.0), 0.5) * ring;
    }
    if (id == 60) {                                  // Thermal: a heat camera's view of shifting warm blobs
        float n = vnoise(vec2(p.x * 0.025 + 0.6 * cos(tw), p.y * 0.025 + 0.6 * sin(tw))) * 0.7 + L * 0.3;
        vec3 c = mix(vec3(0.0, 0.0, 0.2), vec3(0.5, 0.0, 0.7), smoothstep(0.0, 0.3, n));
        c = mix(c, vec3(1.0, 0.2, 0.0), smoothstep(0.3, 0.55, n));
        c = mix(c, vec3(1.0, 0.9, 0.0), smoothstep(0.55, 0.75, n));
        return mix(c, vec3(1.0), smoothstep(0.8, 0.95, n));
    }
    if (id == 61) {                                  // X-Ray: a glowing negative, a scan line passing down (64 px a loop)
        float v = 1.0 - L * 0.6 - 0.4 * vnoise(vec2(p.x * 0.05, p.y * 0.05));
        float scan = clamp(1.0 - FABS(mod(p.y - tq * 16.0, 64.0) - 32.0) / 3.0, 0.0, 1.0);
        return vec3(0.55, 0.8, 1.0) * (0.3 + 0.6 * v) + vec3(scan * 0.5);
    }
    if (id == 62) {                                  // Night Vision: green, grainy (24 a second), faint scan lines
        float gr = hash21(vec2(p.x + fxStep(tq, 24.0) * 131.0, p.y));
        float v = (0.25 + 0.75 * L) * (0.8 + 0.3 * gr) * (0.85 + 0.15 * step(1.0, mod(p.y, 2.0)));
        return vec3(0.2, 1.0, 0.25) * v;
    }
    if (id == 63) {                                  // Sepia: an old film, flickering, with scratches
        float k = fxStep(tq, 12.0);
        float fl = (0.88 + 0.12 * hash21(vec2(k, 1.0))) * (0.8 + 0.35 * hash21(vec2(p.x + k * 71.0, p.y + k * 13.0)));
        float sc = step(0.997, hash21(vec2(p.x, k))) * step(0.3, hash21(vec2(k, 4.0)));
        return mix(vec3(0.44, 0.33, 0.2) * (L * fl * 1.6), vec3(0.95, 0.9, 0.8), sc);
    }
    if (id == 64) {                                  // VHS: tracking bands crawling up, colour bleed
        float band = step(0.92, fract(p.y / 90.0 + tq * (2.0 / FX_LOOP)));
        float jit = hash21(vec2(floor(p.y / 2.0), fxStep(tq, 24.0)));
        vec3 c = vec3(base.x * (0.9 + 0.1 * sin(p.x * 0.3)), base.y, base.z * (0.9 + 0.1 * cos(p.x * 0.3)));
        return mix(c * 0.95, vec3(jit), band * 0.7);
    }
    if (id == 65) {                                  // TV Snow: dancing static over the colour, 24 frames a second
        float k = fxStep(tq, 24.0);
        return mix(base, vec3(hash21(vec2(p.x + k * 613.0, p.y + k * 97.0))), 0.6);
    }
    if (id == 66) {                                  // Halftone (two colours): dots of the colour swelling in waves
        float r = 0.6 + 2.6 * (0.5 + 0.5 * sin(p.x * 0.04 + p.y * 0.03 - tw * 2.0));
        float dx = mod(p.x, 8.0) - 3.5, dy = mod(p.y, 8.0) - 3.5;
        return mix(fxColor2(s, seed), base, step(dx * dx + dy * dy, r * r));
    }
    if (id == 67) {                                  // Stripes (two colours): sliding sideways (4 a loop)
        return mix(base, fxColor2(s, seed), step(0.5, fract((p.x - tq * 16.0) / 16.0)));
    }
    if (id == 68) {                                  // Polka (two colours): bobbing dots
        float cx = floor(p.x / 12.0), cy = floor(p.y / 12.0);
        float dx = mod(p.x, 12.0) - 5.5, dy = mod(p.y, 12.0) - 5.5 - 1.5 * sin(tw * 2.0 + (cx + cy) * 1.1);
        return mix(fxColor2(s, seed), base, step(dx * dx + dy * dy, 14.0));
    }
    if (id == 69) {                                  // Zigzag (two colours): chevrons marching down (2 a loop)
        float z = FABS(mod(p.x, 16.0) - 8.0);
        return mix(base, fxColor2(s, seed), step(0.5, fract((p.y + z - tq * 8.0) / 16.0)));
    }
    if (id == 70) {                                  // Argyle (two colours): diamonds with glinting threads
        float x = mod(p.x, 24.0) - 12.0, y = mod(p.y, 32.0) - 16.0;
        vec3 c = mix(fxColor2(s, seed), base, step(FABS(x) / 12.0 + FABS(y) / 16.0, 1.0));
        float th = clamp(step(FABS(mod(p.x + p.y * 0.75, 24.0) - 12.0), 0.5) + step(FABS(mod(p.x - p.y * 0.75, 24.0) - 12.0), 0.5), 0.0, 1.0);
        float gl = 0.5 + 0.5 * sin(tw * 2.0 + (floor(p.x / 24.0) + floor(p.y / 32.0)) * 1.3);
        return mix(c, vec3(1.0), th * (0.35 + 0.45 * gl));
    }
    if (id == 71) {                                  // Tide (two colours): a wavy shoreline rolling back and forth
        float w = p.y + 10.0 * sin(p.x * 0.05 + tw) + 6.0 * sin(p.x * 0.11 - tw * 2.0);
        return mix(base, fxColor2(s, seed), step(0.5, fract(w / 40.0 + 0.15 * sin(tw))));
    }
    if (id == 72) {                                  // Blend (two colours): soft waves fading between them
        float v = 0.5 + 0.5 * sin(p.x * 0.03 + p.y * 0.02 - tw * 2.0 + sin(p.y * 0.04 + tw));
        return mix(base, fxColor2(s, seed), v);
    }
    if (id == 73) {                                  // Target (two colours): rings pouring out of tile centres (3 a loop)
        float dx = mod(p.x, 64.0) - 32.0, dy = mod(p.y, 64.0) - 32.0;
        float d = sqrt(dx * dx + dy * dy);
        return mix(base, fxColor2(s, seed), step(0.5, fract(d / 10.0 - tq * (3.0 / FX_LOOP))));
    }
    if (id == 74) {                                  // Ooze (two colours): blobs of one melting into the other
        float n = vnoise(vec2(p.x * 0.04 + 0.7 * cos(tw), p.y * 0.04 + 0.7 * sin(tw))) * 0.7 + vnoise(vec2(p.x * 0.1 - 0.5 * sin(tw * 2.0), p.y * 0.1)) * 0.3;
        return mix(fxColor2(s, seed), base, smoothstep(0.47, 0.53, n));
    }
    if (id == 75) {                                  // Magma: crusted lava crawling down
        return mix(moltenColor(p.x, p.y, tq), base, 0.2);
    }
    if (id == 76) {                                  // Inferno: rows of flames licking up over the dark colour
        float heat = flameHeat(p.x, p.y, 47.0 - mod(p.y, 48.0), 48.0, tq);
        return heat > FLAME_EDGE ? mix(flameColor(heat), base, 0.15) : base * 0.2;
    }
    if (id == 77) {                                  // Laser Grid: a neon grid with light running along it
        float g = clamp(step(mod(p.x, 16.0), 0.5) + step(mod(p.y, 16.0), 0.5), 0.0, 1.0);
        float run = pow(0.5 + 0.5 * sin((p.x + p.y) * 0.1 - tw * 4.0), 4.0);
        return base * 0.12 + mix(base, vec3(1.0), run * 0.6) * g;
    }
    if (id == 78) {                                  // Circuit: traces with pulses racing along them
        float cx = floor(p.x / 8.0), cy = floor(p.y / 8.0), lx = mod(p.x, 8.0), ly = mod(p.y, 8.0);
        float hz = step(0.5, hash21(vec2(cx, cy))), vt = step(0.55, hash21(vec2(cx + 7.0, cy)));
        float tr = hz * step(FABS(ly - 3.5), 0.6) + vt * step(FABS(lx - 3.5), 0.6);
        float pad = step(0.85, hash21(vec2(cx, cy + 5.0))) * step(FABS(lx - 3.5) + FABS(ly - 3.5), 2.0);
        float pulse = step(0.85, fract((p.x + p.y) / 64.0 - tq * (2.0 / FX_LOOP)));
        return mix(vec3(0.02, 0.12, 0.06), mix(base, vec3(1.0), pulse * 0.7), clamp(tr + pad, 0.0, 1.0));
    }
    if (id == 79) {                                  // Stained Glass: glowing panes in dark lead
        float row = floor(p.y / 12.0), xx = p.x + mod(row, 2.0) * 6.0;
        float lead = 1.0 - step(1.0, mod(xx, 12.0)) * step(1.0, mod(p.y, 12.0));
        float h = hash21(vec2(floor(xx / 12.0), row));
        vec3 c = mix(hsv2rgb(h, 0.75, 1.0), base, 0.35) * (0.7 + 0.3 * sin(tw + h * 6.2831853));
        return mix(c, vec3(0.08), lead);
    }
    if (id == 80) {                                  // Prism: hard bands of the spectrum sliding down
        float k = floor(fract(p.y / 70.0 + p.x * 0.002 - tq / FX_LOOP) * 7.0) / 7.0;
        return mix(hsv2rgb(k, 0.85, 1.0), base, 0.15);
    }
    if (id == 81) {                                  // Opal: milky pastel flashes
        float n = vnoise(vec2(p.x * 0.04 + 0.5 * cos(tw), p.y * 0.04 + 0.5 * sin(tw)));
        float n2 = vnoise(vec2(p.x * 0.09, p.y * 0.09));
        return mix(mix(base, vec3(1.0), 0.45), hsv2rgb(n * 2.0 + n2, 0.4, 1.0), 0.5);
    }
    if (id == 82) {                                  // Rust: orange-brown corrosion eating patches of the colour
        float n = vnoise(vec2(p.x * 0.05, p.y * 0.05)) * 0.6 + vnoise(vec2(p.x * 0.2, p.y * 0.2)) * 0.4;
        vec3 rust = mix(vec3(0.45, 0.17, 0.05), vec3(0.75, 0.38, 0.12), hash21(p));
        return mix(base, rust, smoothstep(0.45, 0.6, n)) * (0.95 + 0.05 * sin(tw + p.y * 0.05));
    }
    if (id == 83) {                                  // Slime: glossy wobbling goo
        float n = vnoise(vec2(p.x * 0.05 + 0.6 * cos(tw), p.y * 0.05 + 0.6 * sin(tw * 2.0)));
        return base * (0.55 + 0.55 * n) + vec3(clamp(pow(n, 8.0) * 2.5, 0.0, 1.0));
    }
    if (id == 84) {                                  // Jelly: wobbling bands of light through the colour
        float v = sin(p.x * 0.1 + 2.0 * sin(p.y * 0.08 + tw * 2.0));
        return mix(base * 0.7, mix(base, vec3(1.0), 0.5), 0.5 + 0.5 * v);
    }
    if (id == 85) {                                  // Fish Scales: rows of arcs with a rainbow shimmer
        float row = floor(p.y / 6.0), xx = p.x + mod(row, 2.0) * 5.0;
        float dx = mod(xx, 10.0) - 5.0, dy = mod(p.y, 6.0) + 1.0;
        float arc = step(FABS(sqrt(dx * dx + dy * dy) - 5.5), 0.8);
        vec3 sh = hsv2rgb((p.x + p.y) * 0.01 - tq / FX_LOOP, 0.35, 1.0);
        return mix(base * sh, base * 0.35, arc);
    }
    if (id == 86) {                                  // Honey: golden syrup oozing down
        float n = vnoiseY(vec2(p.x * 0.05, p.y * 0.05 - tq), 4.0);
        return mix(mix(vec3(0.55, 0.28, 0.02), vec3(1.0, 0.75, 0.2), n), base, 0.2) + vec3(0.3 * pow(n, 8.0));
    }
    if (id == 87) {                                  // Wormhole: rings rushing into each tile's centre
        float dx = mod(p.x, 64.0) - 32.0, dy = mod(p.y, 64.0) - 32.0;
        float d = sqrt(dx * dx + dy * dy) + 1.0;
        float v = fract(40.0 / d - tq * (2.0 / FX_LOOP));
        return hsv2rgb(v * 0.3 + tq / FX_LOOP, 0.7, smoothstep(0.0, 6.0, d)) * (0.6 + 0.4 * step(0.5, v)) + base * 0.15;
    }
    if (id == 88) {                                  // Sparks: hot specks shooting up
        float col = floor(p.x / 3.0);
        float sp = 2.0 + floor(hash21(vec2(col, 8.0)) * 3.0);
        float yy = p.y + tq * sp * 16.0 + floor(hash21(vec2(col, 4.0)) * 64.0);
        float cell = mod(floor(yy / 16.0), 4.0), f = mod(yy, 16.0) / 16.0;
        float on = step(0.7, hash21(vec2(col, cell))) * step(f, 0.35);
        return mix(base * 0.6, mix(vec3(1.0, 0.5, 0.1), vec3(1.0, 0.95, 0.6), clamp(1.0 - f * 2.8, 0.0, 1.0)), on);
    }
    if (id == 89) {                                  // Blink: on and off twice a second
        return base * (mod(fxStep(tq, 4.0), 2.0) < 0.5 ? 1.0 : 0.15);
    }
    if (id == 90) {                                  // Breathe: the colour's saturation swelling and fading
        return mix(vec3(L), base, 0.5 + 0.5 * sin(tw * 2.0));
    }
    if (id == 91) {                                  // Invert: the colour and its opposite, 4 swaps a second
        return mod(fxStep(tq, 4.0), 2.0) < 0.5 ? base : vec3(1.0) - base;
    }
    if (id == 92) {                                  // Dither Fade: dissolving to black and back through an ordered dither
        float x = mod(p.x, 4.0), y = mod(p.y, 4.0);
        float xa = mod(x, 2.0), xb = floor(x / 2.0), ya = mod(y, 2.0), yb = floor(y / 2.0);
        float b = 8.0 * mod(xa + ya, 2.0) + 4.0 * ya + 2.0 * mod(xb + yb, 2.0) + yb;
        return base * step((b + 0.5) / 16.0, 0.5 + 0.5 * cos(tw * 2.0));
    }
    if (id == 93) {                                  // Interference: bars of noise drifting up the colour
        float bar = step(0.75, fract(p.y / 120.0 + tq / FX_LOOP));
        float n = hash21(vec2(floor(p.x / 2.0) + fxStep(tq, 24.0) * 37.0, floor(p.y / 3.0)));
        return mix(base, vec3(n), bar * 0.75);
    }
    if (id == 94) {                                  // Spectrum: a rainbow running along the stroke itself
        return mix(hsv2rgb(s / 32.0 - tq * (2.0 / FX_LOOP), 1.0, 1.0), base, 0.1);
    }
    if (id == 95) {                                  // Bokeh: soft out-of-focus lights drifting
        vec3 c = base * 0.45;
        for (int i = 0; i < 2; i++) {
            float fi = float(i), T = 40.0 + fi * 16.0;
            float h = hash21(vec2(floor(p.x / T) + fi * 31.0, floor(p.y / T)));
            float bx = T * 0.5 + T * 0.25 * sin(tw + h * 6.2831853), by = T * 0.5 + T * 0.25 * cos(tw * (fi + 1.0) + h * 3.0);
            float dx = mod(p.x, T) - bx, dy = mod(p.y, T) - by;
            float r = T * 0.22, d = sqrt(dx * dx + dy * dy);
            c = c + mix(base, vec3(1.0), 0.6) * (clamp((r - d) / 2.0, 0.0, 1.0) * (0.35 + 0.15 * clamp(1.0 - d / r, 0.0, 1.0)));
        }
        return c;
    }
    // ---- more rainbows (goochie: a group of only rainbow shaders). Hue moves whole turns per loop. ----
    if (id == 104) {                                 // Rainbow Bands: hard stripes of the spectrum sliding diagonally (2 a loop)
        float k = floor(fract((p.x + p.y) / 84.0 - tq * (2.0 / FX_LOOP)) * 7.0) / 7.0;
        return hsv2rgb(k, 0.9, 1.0);
    }
    if (id == 105) {                                 // Rainbow Swirl: the colour wheel spinning in each tile, once a loop
        float T = 48.0, dx = mod(p.x, T) - T * 0.5 + 0.5, dy = mod(p.y, T) - T * 0.5 + 0.5;
        float d = sqrt(dx * dx + dy * dy), a = atan(dy, dx) / 6.2831853;
        return hsv2rgb(a + d / 40.0 - tq / FX_LOOP, 0.85, 1.0);
    }
    if (id == 106) {                                 // Rainbow Rings: rings of every colour pouring out of tile centres
        float T = 64.0, dx = mod(p.x, T) - T * 0.5 + 0.5, dy = mod(p.y, T) - T * 0.5 + 0.5;
        return hsv2rgb(sqrt(dx * dx + dy * dy) / 24.0 - tq * (2.0 / FX_LOOP), 0.85, 1.0);
    }
    if (id == 107) {                                 // Rainbow Glitter: a dim flowing rainbow full of glints of every colour (12 a second)
        float k = fxStep(tq, 12.0);
        float r = hash21(vec2(p.x + k * 13.0, p.y + k * 71.0));
        vec3 bg = hsv2rgb((p.x - p.y) / 300.0 + tq / FX_LOOP, 0.8, 0.45);
        return r > 0.93 ? hsv2rgb(hash21(vec2(p.y + k * 7.0, p.x)), 0.6, 1.0) : bg;
    }
    if (id == 108) {                                 // Rainbow Tiles: 8 px squares, each its own colour, all going round the wheel
        float cx = floor(p.x / 8.0), cy = floor(p.y / 8.0);
        return hsv2rgb((cx * 3.0 + cy * 5.0) / 16.0 + tq / FX_LOOP, 0.8, mod(cx + cy, 2.0) < 1.0 ? 1.0 : 0.8);
    }
    if (id == 109) {                                 // Rainbow Wave: wavy bands of the spectrum rolling down
        return hsv2rgb(p.y / 90.0 + 0.15 * sin(p.x * 0.05 + tq * FX_W) - tq * (2.0 / FX_LOOP), 0.85, 1.0);
    }
    return base;
}

// id: which paint (1..FX_COUNT). p: canvas pixel. t: seconds. base: the colour that was painted.
// s: distance along the stroke (in 4 px steps, wraps at 256). seed: a random byte per stroke.
FXFN vec3 fxShade(int id, vec2 p, float t, vec3 base, float s, float seed) {
    if (id >= 32) return fxShade2(id, p, fxStep(t, 60.0) / 60.0, base, s, seed);
    float tw = t * FX_W;                             // one full turn per loop
    if (id == 1) {                                   // Rainbow: flows along the stroke and across the picture (2 hue turns per loop)
        return hsv2rgb(s / 64.0 + (p.x + p.y) / 420.0 - t * (2.0 / FX_LOOP), 0.85, 1.0);
    }
    if (id == 2) {                                   // Strobe: hard flashing colours, 12 a second
        float k = fxStep(t, 12.0);
        return hsv2rgb(k * 0.61803 + seed / 255.0, 1.0, 1.0);
    }
    if (id == 3) {                                   // Waves: smooth bands of the painted colour
        float w = 0.5 + 0.5 * sin(p.x * 0.06 + 2.0 * sin(p.y * 0.04 + tw) - tw * 2.0);
        return mix(base * 0.3, mix(base, vec3(1.0), 0.45), w);
    }
    if (id == 4) {                                   // Plasma
        float v = sin(p.x * 0.045 + tw) + sin(p.y * 0.05 - tw) + sin((p.x + p.y) * 0.03 + tw)
                + sin(sqrt(p.x * p.x + p.y * p.y) * 0.04 - tw * 2.0);
        return hsv2rgb(v * 0.125 + t / FX_LOOP, 0.75, 1.0);
    }
    if (id == 5) {                                   // Sparkle: the colour, with twinkling glints
        float r = hash21(vec2(p.x, p.y + mod(floor(t * 12.0 + 0.001 + hash21(p) * 12.0), 12.0 * FX_LOOP) * 977.0));
        float gl = step(0.965, r);
        return mix(base * (0.8 + 0.2 * sin(tw * 2.0 + p.x * 0.1)), vec3(1.0), gl);
    }
    if (id == 6) {                                   // Fire: rising flames tinted by the colour (the noise scrolls exactly one period per loop)
        float n = vnoiseY(vec2(p.x * 0.06, p.y * 0.06 + t * 3.0), 3.0 * FX_LOOP) * 0.65 + vnoiseY(vec2(p.x * 0.15, p.y * 0.15 + t * 6.0), 6.0 * FX_LOOP) * 0.35;
        vec3 fire = vec3(clamp(n * 2.2 - 0.2, 0.0, 1.0), clamp(n * 2.2 - 0.9, 0.0, 1.0), clamp(n * 3.0 - 2.1, 0.0, 1.0));
        return mix(fire, fire * (base + vec3(0.3)), 0.35);
    }
    if (id == 7) {                                   // Pulse: the colour breathes (3 breaths per loop)
        float k = 0.5 + 0.5 * sin(tw * 3.0 + seed * 0.1);
        return mix(base * 0.35, mix(base, vec3(1.0), 0.5), k);
    }
    if (id == 8) {                                   // Static: TV snow tinted by the colour, 24 a second
        float g = hash21(vec2(p.x, p.y + fxStep(t, 24.0) * 1031.0));
        return mix(vec3(g), base * g * 1.4, 0.5);
    }
    if (id == 9) {                                   // Ocean: caustics
        float c = sin(p.x * 0.05 + tw) * sin(p.y * 0.06 - tw) + sin((p.x - p.y) * 0.04 + tw * 2.0) * 0.5;
        float v = pow(clamp(1.0 - FABS(c), 0.0, 1.0), 4.0);
        return mix(vec3(0.0, 0.22, 0.5), vec3(0.65, 0.95, 1.0), v);
    }
    if (id == 10) {                                  // Hue spin: the colour goes once round the colour wheel per loop
        vec3 h = rgb2hsv(base);
        return hsv2rgb(h.x + t / FX_LOOP + s / 128.0, max(h.y, 0.6), max(h.z, 0.5));
    }
    if (id == 11) {                                  // March: diagonal stripes of both colours that crawl along (10 stripes per loop)
        float b = step(0.5, fract(((p.x + p.y) * 0.5 - fxStep(t, 60.0) / 60.0 * 40.0) / 16.0));
        return mix(base, fxColor2(s, seed), b);
    }
    if (id == 12) {                                  // Shine: a glossy highlight sweeping over the colour (2 sweeps per loop)
        float g = fract((p.x + p.y) / 180.0 - t * (2.0 / FX_LOOP));
        float hl = smoothstep(0.0, 0.04, g) * (1.0 - smoothstep(0.04, 0.12, g));
        vec3 m = base * (0.78 + 0.22 * sin(p.y * 0.15 + p.x * 0.05));
        return mix(m, vec3(1.0, 0.98, 0.9), hl * 0.85);
    }
    if (id == 13) {                                  // Matrix: falling streaks in the colour
        float col = floor(p.x / 6.0);
        float sp = (2.0 + floor(hash21(vec2(col, 7.0)) * 4.0)) / FX_LOOP;   // 2..5 drops per loop
        float f = fract(p.y * 0.012 - t * sp + hash21(vec2(col, 3.0)));
        float gl = step(0.35, hash21(vec2(col, floor(p.y / 8.0) + fxStep(t, 12.0) * 61.0)));
        float b = pow(f, 3.0) * (0.35 + 0.65 * gl);
        return mix(base * b, vec3(1.0), step(0.985, f));
    }
    if (id == 14) {                                  // Lava: slow blobs (the two noise layers circle round, once and twice per loop)
        float n = vnoise(vec2(p.x * 0.02 + 0.9 * cos(tw), p.y * 0.02 + 0.9 * sin(tw)))
                + 0.5 * vnoise(vec2(p.x * 0.045 - 0.7 * sin(tw * 2.0), p.y * 0.045 + 0.7 * cos(tw * 2.0)));
        float v = smoothstep(0.52, 0.62, n * 0.67);
        return mix(base * 0.25, mix(base, vec3(1.0, 1.0, 0.8), 0.3), v);
    }
    if (id == 15) {                                  // Galaxy: nebula and twinkling stars
        float n = vnoise(vec2(p.x * 0.015 + 0.25 * cos(tw), p.y * 0.015 + 0.25 * sin(tw)));
        float n2 = vnoise(vec2(p.x * 0.04 - 0.2 * sin(tw), p.y * 0.04 + 0.2 * cos(tw)));
        vec3 c = mix(vec3(0.03, 0.0, 0.1), vec3(0.35, 0.08, 0.55), n) + base * (n2 * n2 * 0.6);
        float r = hash21(p);
        float st = step(0.992, r) * (0.6 + 0.4 * sin(tw * 2.0 + r * 100.0));
        return c + vec3(st);
    }
    if (id == 16) {                                  // Checker: scrolling checkerboard of both colours (moves 10 x 4 squares per loop)
        float tq = fxStep(t, 60.0) / 60.0;
        float c = mod(floor((p.x + tq * 20.0) / 8.0) + floor((p.y + tq * 8.0) / 8.0), 2.0);
        return mix(base, fxColor2(s, seed), c);
    }
    if (id == 17) {                                  // Glitch: blocks of the colour that jump channels
        float row = floor(p.y / 6.0);
        float g = hash21(vec2(row, fxStep(t, 6.0)));
        vec3 c = base * (0.85 + 0.15 * hash21(vec2(row, fxStep(t, 12.0) + 500.0)));
        if (g > 0.86) c = vec3(base.z, base.x, base.y);
        else if (g > 0.78) c = vec3(1.0) - base;
        return c * (0.85 + 0.15 * mod(p.y, 2.0));
    }
    if (id == 18) {                                  // Aurora: drifting curtains of light
        float v = 0.5 + 0.5 * sin(p.y * 0.03 + 2.5 * sin(p.x * 0.013 + tw) + tw);
        v = v * v * v;
        vec3 a = mix(vec3(0.1, 1.0, 0.5), vec3(0.6, 0.2, 1.0), 0.5 + 0.5 * sin(p.x * 0.01 + tw));
        return mix(vec3(0.02, 0.04, 0.12), a, v);
    }
    if (id == 19) {                                  // Neon: glowing bands of the colour sliding diagonally (2 per loop)
        float v = 0.5 + 0.5 * sin((p.x - p.y) * 0.08 + tw * 2.0);
        float g = pow(v, 10.0);
        return mix(base * 0.2, mix(base, vec3(1.0), 0.6), g) + base * (0.25 * v);
    }
    if (id == 20) {                                  // Disco: a grid of tiles that change colour 6 times a second
        float cx = floor(p.x / 10.0), cy = floor(p.y / 10.0);
        float h = hash21(vec2(cx + fxStep(t, 6.0) * 31.0, cy));
        float fx = mod(p.x, 10.0), fy = mod(p.y, 10.0);
        float edge = step(1.0, fx) * step(1.0, fy) * step(fx, 8.5) * step(fy, 8.5);
        return hsv2rgb(h, 0.85, 0.35 + 0.65 * edge);
    }
    if (id == 21) {                                  // Chrome: shiny bands that roll over the colour
        float v = 0.5 + 0.5 * sin(p.y * 0.09 + 2.2 * sin(p.x * 0.03 + tw) + tw * 2.0);
        vec3 sky = mix(vec3(0.25, 0.3, 0.45), vec3(1.0), v * v);
        vec3 ground = mix(vec3(0.25, 0.17, 0.08), vec3(0.85, 0.75, 0.6), v);
        return mix(mix(ground, sky, smoothstep(0.47, 0.53, v)), base, 0.25);
    }
    if (id == 22) {                                  // Rain: streaks running down over a darker colour
        float col = floor((p.x + p.y * 0.25) / 3.0);
        float sp = (3.0 + floor(hash21(vec2(col, 11.0)) * 3.0)) / FX_LOOP;   // whole drops per loop
        float f = fract(p.y * 0.02 - fxStep(t, 60.0) / 60.0 * sp + hash21(vec2(col, 5.0)));
        float drop = step(0.9, f) * step(0.55, hash21(vec2(col, 2.0)));
        return mix(base * 0.45, mix(base, vec3(0.85, 0.95, 1.0), 0.7), drop * f);
    }
    if (id == 23) {                                  // Electric: crackling arcs (noise circles round once per loop, flickers 12 a second)
        float n = vnoise(vec2(p.x * 0.07 + 1.3 * cos(tw), p.y * 0.07 + 1.3 * sin(tw)));
        float arc = pow(clamp(1.0 - FABS(n - 0.5) * 9.0, 0.0, 1.0), 2.0);
        float fl = 0.6 + 0.4 * hash21(vec2(fxStep(t, 12.0), 3.0));
        return mix(base * 0.15, mix(vec3(0.6, 0.85, 1.0), vec3(1.0), arc), arc * fl);
    }
    if (id == 24) {                                  // Shimmer: heat haze over the colour
        float w = sin(p.y * 0.2 + 3.0 * sin(p.x * 0.1 + tw * 3.0) + tw * 4.0);
        vec3 h = rgb2hsv(base);
        return hsv2rgb(h.x + w * 0.03, h.y, clamp(h.z * (0.8 + 0.2 * w), 0.0, 1.0));
    }
    if (id == 25) {                                  // Bubbles: rings floating up (the tiling repeats every 64 px, which they rise per loop)
        float yy = p.y + t * 16.0;
        float cx = floor(p.x / 16.0), cy = mod(floor(yy / 16.0), 4.0);
        float r = 3.0 + hash21(vec2(cx, cy)) * 4.0;
        float ox = 8.0 + (hash21(vec2(cx, cy + 9.0)) - 0.5) * 4.0 + 1.5 * sin(tw * 2.0 + cx);
        float dx = mod(p.x, 16.0) - ox, dy = mod(yy, 16.0) - 8.0;
        float d = sqrt(dx * dx + dy * dy);
        float ring = clamp(1.0 - FABS(d - r) * 0.9, 0.0, 1.0);
        float shine = step(d, r) * step(0.0, -dx - dy) * clamp(1.0 - d / r, 0.0, 1.0) * 0.4;
        return mix(base * 0.55, vec3(1.0), clamp(ring * 0.8 + shine, 0.0, 1.0));
    }
    if (id == 26) {                                  // Hypno: rings pouring out of every tile (4 rings per loop)
        float dx = mod(p.x, 64.0) - 32.0, dy = mod(p.y, 64.0) - 32.0;
        float d = sqrt(dx * dx + dy * dy);
        float v = step(0.5, fract(d / 8.0 - fxStep(t, 60.0) / 60.0 * (4.0 / FX_LOOP)));
        return mix(base, vec3(1.0) - base, v);
    }
    if (id == 27) {                                  // Camo: three shades of the colour in blotches that slowly shift
        float n = vnoise(vec2(p.x * 0.05 + 0.6 * cos(tw), p.y * 0.05 + 0.6 * sin(tw))) * 0.7 + vnoise(vec2(p.x * 0.13, p.y * 0.13)) * 0.3;
        float k = n < 0.4 ? 0.35 : (n < 0.58 ? 0.7 : 1.0);
        return base * k + vec3(0.06, 0.05, 0.0) * (1.0 - k);
    }
    if (id == 28) {                                  // Heartbeat: a double thump, once a second
        float k = fract(t);
        float b = exp(-k * 14.0) + 0.7 * exp(-FABS(k - 0.22) * 18.0);
        return mix(base * 0.5, mix(base, vec3(1.0), 0.55), clamp(b, 0.0, 1.0));
    }
    if (id == 29) {                                  // Candy: wide diagonal stripes of both colours (6 per loop)
        float tq = fxStep(t, 60.0) / 60.0;           // time in 60ths, wrapped: the hard edges land exactly the same every loop
        float v = step(0.5, fract((p.x + p.y) / 24.0 - tq * (6.0 / FX_LOOP)));
        float sh = 0.92 + 0.08 * sin(fract((p.x + p.y) / 24.0 - tq * (6.0 / FX_LOOP)) * 6.2831853);
        return mix(base, fxColor2(s, seed), v) * sh;
    }
    if (id == 30) {                                  // Ripples: rings spreading from tile centres (4 per loop)
        float dx = mod(p.x, 48.0) - 24.0, dy = mod(p.y, 48.0) - 24.0;
        float d = sqrt(dx * dx + dy * dy);
        float v = sin(d * 0.5 - tw * 4.0) * clamp(1.0 - d / 40.0, 0.0, 1.0);
        return base * (0.75 + 0.35 * v) + vec3(0.15) * max(v, 0.0);   // (the result is clamped by the caller)
    }
    if (id == 31) {                                  // Embers: charred colour with glowing cracks that flicker
        float n = vnoise(vec2(p.x * 0.08, p.y * 0.08)) * 0.7 + vnoise(vec2(p.x * 0.2, p.y * 0.2)) * 0.3;
        float crack = pow(clamp(1.0 - FABS(n - 0.5) * 7.0, 0.0, 1.0), 2.0);
        float fl = 0.65 + 0.35 * sin(tw * 3.0 + hash21(vec2(floor(p.x / 12.0), floor(p.y / 12.0))) * 6.2831853);
        vec3 glow = mix(vec3(1.0, 0.3, 0.0), vec3(1.0, 0.85, 0.3), crack) * (base * 0.3 + vec3(0.7));
        return mix(base * 0.12, glow, crack * fl);
    }
    return base;
}

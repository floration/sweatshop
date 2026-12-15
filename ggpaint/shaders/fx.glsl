// Shader paints. This file is compiled twice: as GLSL into the screen shader (live, animated on the GPU)
// and as C++ (src/fxcpu.h) so exports and thumbnails can bake the exact same colours on the CPU.
// Keep it to the common subset: no swizzles, no abs() (use FABS), scalar sin/cos only, float literals.
#ifndef __cplusplus
#define FXFN
#define FABS abs
#endif

#define FX_COUNT 18

// Every paint repeats exactly every FX_LOOP seconds (48 frames at 12 fps, 96 at 24), so a GIF of one loop is seamless.
// Smooth motion uses whole turns per loop (FX_W = one turn), steady scrolling moves a whole number of pattern
// periods per loop, and flicker steps happen 12 or 24 times a second and are wrapped to the loop.
#define FX_LOOP 4.0
#define FX_W 1.5707963268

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

// value noise that repeats every py cells in y (for flames that scroll a whole period per loop)
FXFN float vnoiseY(vec2 p, float py) {
    float ix = floor(p.x), iy = floor(p.y), fx = p.x - ix, fy = p.y - iy;
    float y0 = mod(iy, py), y1 = mod(iy + 1.0, py);
    float a = hash21(vec2(ix, y0)), b = hash21(vec2(ix + 1.0, y0));
    float c = hash21(vec2(ix, y1)), d = hash21(vec2(ix + 1.0, y1));
    float ux = fx * fx * (3.0 - 2.0 * fx), uy = fy * fy * (3.0 - 2.0 * fy);
    return mix(mix(a, b, ux), mix(c, d, ux), uy);
}

// the frame-step counter: n steps per second, wrapped so it repeats every loop
FXFN float fxStep(float t, float n) { return mod(floor(t * n + 0.001), n * FX_LOOP); }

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

// id: which paint (1..FX_COUNT). p: canvas pixel. t: seconds. base: the colour that was painted.
// s: distance along the stroke (in 4 px steps, wraps at 256). seed: a random byte per stroke.
FXFN vec3 fxShade(int id, vec2 p, float t, vec3 base, float s, float seed) {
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
    if (id == 11) {                                  // March: stripes that crawl along (10 stripes per loop)
        float b = step(0.5, fract((s * 4.0 + (p.x + p.y) * 0.5 - t * 40.0) / 16.0));
        return mix(base, base * 0.15, b);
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
    if (id == 16) {                                  // Checker: scrolling checkerboard (moves 10 x 4 squares per loop)
        float c = mod(floor((p.x + t * 20.0) / 8.0) + floor((p.y + t * 8.0) / 8.0), 2.0);
        return mix(base, vec3(1.0) - base, c);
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
    return base;
}

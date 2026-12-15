// Shader paints. This file is compiled twice: as GLSL into the screen shader (live, animated on the GPU)
// and as C++ (src/fxcpu.h) so exports and thumbnails can bake the exact same colours on the CPU.
// Keep it to the common subset: no swizzles, no abs() (use FABS), scalar sin/cos only, float literals.
#ifndef __cplusplus
#define FXFN
#define FABS abs
#endif

#define FX_COUNT 18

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
    if (id == 1) {                                   // Rainbow: flows along the stroke and across the picture
        return hsv2rgb(s / 64.0 + (p.x + p.y) / 420.0 - t * 0.5, 0.85, 1.0);
    }
    if (id == 2) {                                   // Strobe: hard flashing colours
        float k = floor(t * 10.0);
        return hsv2rgb(k * 0.61803 + seed / 255.0, 1.0, 1.0);
    }
    if (id == 3) {                                   // Waves: smooth bands of the painted colour
        float w = 0.5 + 0.5 * sin(p.x * 0.06 + 2.0 * sin(p.y * 0.04 + t * 1.3) - t * 2.5);
        return mix(base * 0.3, mix(base, vec3(1.0), 0.45), w);
    }
    if (id == 4) {                                   // Plasma
        float v = sin(p.x * 0.045 + t) + sin(p.y * 0.05 - t * 1.3) + sin((p.x + p.y) * 0.03 + t * 0.7)
                + sin(sqrt(p.x * p.x + p.y * p.y) * 0.04 - t * 2.0);
        return hsv2rgb(v * 0.125 + t * 0.1, 0.75, 1.0);
    }
    if (id == 5) {                                   // Sparkle: the colour, with twinkling glints
        float r = hash21(vec2(p.x, p.y + floor(t * 8.0 + hash21(p) * 8.0) * 977.0));
        float tw = step(0.965, r);
        return mix(base * (0.8 + 0.2 * sin(t * 3.0 + p.x * 0.1)), vec3(1.0), tw);
    }
    if (id == 6) {                                   // Fire: rising flames tinted by the colour
        float n = vnoise(vec2(p.x * 0.06, p.y * 0.06 + t * 2.2)) * 0.65 + vnoise(vec2(p.x * 0.15, p.y * 0.15 + t * 4.5)) * 0.35;
        vec3 fire = vec3(clamp(n * 2.2 - 0.2, 0.0, 1.0), clamp(n * 2.2 - 0.9, 0.0, 1.0), clamp(n * 3.0 - 2.1, 0.0, 1.0));
        return mix(fire, fire * (base + vec3(0.3)), 0.35);
    }
    if (id == 7) {                                   // Pulse: the colour breathes
        float k = 0.5 + 0.5 * sin(t * 4.0 + seed * 0.1);
        return mix(base * 0.35, mix(base, vec3(1.0), 0.5), k);
    }
    if (id == 8) {                                   // Static: TV snow tinted by the colour
        float g = hash21(vec2(p.x, p.y + mod(floor(t * 30.0), 97.0) * 1031.0));
        return mix(vec3(g), base * g * 1.4, 0.5);
    }
    if (id == 9) {                                   // Ocean: caustics
        float c = sin(p.x * 0.05 + t) * sin(p.y * 0.06 - t * 0.8) + sin((p.x - p.y) * 0.04 + t * 1.7) * 0.5;
        float v = pow(clamp(1.0 - FABS(c), 0.0, 1.0), 4.0);
        return mix(vec3(0.0, 0.22, 0.5), vec3(0.65, 0.95, 1.0), v);
    }
    if (id == 10) {                                  // Hue spin: the colour cycles round the colour wheel
        vec3 h = rgb2hsv(base);
        return hsv2rgb(h.x + t * 0.3 + s / 128.0, max(h.y, 0.6), max(h.z, 0.5));
    }
    if (id == 11) {                                  // March: stripes that crawl along
        float b = step(0.5, fract((s * 4.0 + (p.x + p.y) * 0.5 - t * 40.0) / 16.0));
        return mix(base, base * 0.15, b);
    }
    if (id == 12) {                                  // Shine: a glossy highlight sweeping over the colour
        float g = fract((p.x + p.y) / 180.0 - t * 0.35);
        float hl = smoothstep(0.0, 0.04, g) * (1.0 - smoothstep(0.04, 0.12, g));
        vec3 m = base * (0.78 + 0.22 * sin(p.y * 0.15 + p.x * 0.05));
        return mix(m, vec3(1.0, 0.98, 0.9), hl * 0.85);
    }
    if (id == 13) {                                  // Matrix: falling streaks in the colour
        float col = floor(p.x / 6.0);
        float sp = 0.4 + hash21(vec2(col, 7.0)) * 0.8;
        float f = fract(p.y * 0.012 - t * sp + hash21(vec2(col, 3.0)));
        float gl = step(0.35, hash21(vec2(col, floor(p.y / 8.0) + floor(t * 9.0) * 61.0)));
        float b = pow(f, 3.0) * (0.35 + 0.65 * gl);
        return mix(base * b, vec3(1.0), step(0.985, f));
    }
    if (id == 14) {                                  // Lava: slow blobs
        float n = vnoise(vec2(p.x * 0.02 + t * 0.3, p.y * 0.02 + t * 0.2)) + 0.5 * vnoise(vec2(p.x * 0.045 - t * 0.25, p.y * 0.045));
        float v = smoothstep(0.52, 0.62, n * 0.67);
        return mix(base * 0.25, mix(base, vec3(1.0, 1.0, 0.8), 0.3), v);
    }
    if (id == 15) {                                  // Galaxy: nebula and twinkling stars
        float n = vnoise(vec2(p.x * 0.015 + t * 0.05, p.y * 0.015));
        float n2 = vnoise(vec2(p.x * 0.04, p.y * 0.04 - t * 0.04));
        vec3 c = mix(vec3(0.03, 0.0, 0.1), vec3(0.35, 0.08, 0.55), n) + base * (n2 * n2 * 0.6);
        float r = hash21(p);
        float st = step(0.992, r) * (0.6 + 0.4 * sin(t * 3.0 + r * 100.0));
        return c + vec3(st);
    }
    if (id == 16) {                                  // Checker: scrolling checkerboard
        float c = mod(floor((p.x + t * 20.0) / 8.0) + floor((p.y + t * 10.0) / 8.0), 2.0);
        return mix(base, vec3(1.0) - base, c);
    }
    if (id == 17) {                                  // Glitch: blocks of the colour that jump channels
        float row = floor(p.y / 6.0);
        float g = hash21(vec2(row, floor(t * 7.0)));
        vec3 c = base * (0.85 + 0.15 * hash21(vec2(row, floor(t * 13.0))));
        if (g > 0.86) c = vec3(base.z, base.x, base.y);
        else if (g > 0.78) c = vec3(1.0) - base;
        return c * (0.85 + 0.15 * mod(p.y, 2.0));
    }
    if (id == 18) {                                  // Aurora: drifting curtains of light
        float v = 0.5 + 0.5 * sin(p.y * 0.03 + 2.5 * sin(p.x * 0.013 + t * 0.7) + t * 0.5);
        v = v * v * v;
        vec3 a = mix(vec3(0.1, 1.0, 0.5), vec3(0.6, 0.2, 1.0), 0.5 + 0.5 * sin(p.x * 0.01 + t * 0.3));
        return mix(vec3(0.02, 0.04, 0.12), a, v);
    }
    return base;
}

// Shader paints. This file is compiled twice: as GLSL into the screen shader (live, animated on the GPU)
// and as C++ (src/fxcpu.h) so exports and thumbnails can bake the exact same colours on the CPU.
// Keep it to the common subset: no swizzles, no abs() (use FABS), scalar sin/cos only, float literals.
#ifndef __cplusplus
#define FXFN
#define FABS abs
#endif

#define FX_COUNT 31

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
    float n = vnoiseY(vec2(x * 0.09, y * 0.07 + t * 3.0), 3.0 * FX_LOOP) * 0.6 + vnoiseY(vec2(x * 0.21, y * 0.17 + t * 6.0), 6.0 * FX_LOOP) * 0.4;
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
FXFN bool fxTwoColor(int id) { return id == 11 || id == 16 || id == 29; }
FXFN vec3 fxColor2(float s, float seed) {
    float v = s + seed * 256.0;
    return vec3(floor(v / 2048.0) / 31.0, mod(floor(v / 32.0), 64.0) / 63.0, mod(v, 32.0) / 31.0);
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

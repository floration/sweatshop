#pragma once
// Lab tools, set L: MOTION GRAPHICS / LOOPS. Each tool paints pixels with a stock shader paint (Pulse or Rainbow) and
// designs the per-pixel phase so that together they move: Pulse brightens each pixel 3 times per loop at the moment
// set by its seed byte (seed * 0.1 radians), and Rainbow shifts each pixel's hue by its stroke-distance byte. Phase by
// angle spins, phase by radius pours outward. Everything loops every 4 s (FX_LOOP), so "Save GIF" loops seamlessly.

static const float labL_TAU = 6.2831853f;
// Pulse (paint 7) whose bright moment is at phase ph (in turns; the bright crest moves towards lower ph as time goes on)
static inline u32 labL_pulse(float ph) {
    float f = ph - floorf(ph); int sd = (int)lroundf(f * 62.83185f); if (sd >= 63) sd = 0;
    return 7u | (u32)sd << 16;
}
// Rainbow (paint 1): one hue turn per 64 of s, and a given hue drifts towards higher ph over time
static inline u32 labL_rainbow(float ph) { int s = (int)floorf(ph * 64.f) & 255; return 1u | (u32)s << 8; }
static inline float labL_ang(float dx, float dy) { float a = atan2f(dy, dx) / labL_TAU; return a < 0 ? a + 1.f : a; }   // 0..1, clockwise on screen
static inline u32 labL_shade(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k)); }
static inline u32 labL_lift(u32 c, float k) { return lmix(c, HEX(0xFFFFFF), k); }

// ------------------------------------------------------------ 1. Pinwheel ------------------------------------------------------------
static void labL_pinStep(LabCtx& c) {
    float R = tmax(4.f, c.r); int v = c.variant; int m = v == 1 ? 8 : 4; float tw = 0.2f + c.str * 1.0f;
    u32 a = withA(c.c1, 255), b = withA(c.c2, 255);
    if (v == 2) {   // record: grooves with two sheens going round, a label in your colour
        ldisc(c.x, c.y, R, [&](int x, int y, float d) {
            float dx = x + .5f - c.x, dy = y + .5f - c.y, th = labL_ang(dx, dy);
            if (d < 0.05f) { lset(x, y, HEX(0x101010)); return; }
            if (d < 0.36f) { u32 lc = d > 0.33f ? labL_shade(a, 0.6f) : (fabsf(dy) < R * 0.03f && dx > 0 ? b : a); lsetfx(x, y, lc, labL_pulse(-2.f * th)); return; }
            float g = 0.5f + 0.5f * sinf(d * R * 1.7f); int l = (int)(22 + 16 * g + (d > 0.96f ? 25 : 0));
            lsetfx(x, y, lrgb(l, l, l + 4), labL_pulse(-2.f * th));
        });
        return;
    }
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, th = labL_ang(dx, dy);
        float s = th * m + d * tw, fr = s - floorf(s); int k = (int)floorf(s);
        if (d < 0.09f) { lset(x, y, d < 0.05f ? HEX(0xE0E0E0) : HEX(0x303030)); return; }
        if (v == 3) { lsetfx(x, y, a, labL_rainbow(s * 1.f)); return; }
        u32 base = (k & 1) ? b : a; base = labL_shade(base, 0.6f + 0.4f * fr);
        lsetfx(x, y, base, labL_pulse(-s * 0.5f));
    });
}

// ------------------------------------------------------------ 2. Hypno Spiral ------------------------------------------------------------
static void labL_spiralStep(LabCtx& c) {
    float R = tmax(4.f, c.r); int v = c.variant; float lam = 6.f + 22.f * (1.f - c.str);
    u32 a = withA(c.c1, 255), b = withA(c.c2, 255);
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, th = labL_ang(dx, dy), rp = d * R;
        if (v == 3) {   // tunnel: rings that rush towards the middle, faster and closer near it
            float ph = 3.f * R / lam / (rp / R * 3.f + 0.6f);
            lsetfx(x, y, labL_shade(a, 0.25f + 0.75f * lclampf(d * 1.3f, 0, 1)), labL_pulse(-ph));
            return;
        }
        int arms = v == 1 ? 2 : 1;
        float ph = arms * th + rp / lam;
        if (v == 2) { lsetfx(x, y, a, labL_rainbow(ph)); return; }
        u32 base = v == 1 ? lmix(a, b, d) : a;
        lsetfx(x, y, base, labL_pulse(ph));   // crests move to lower ph: the spiral winds inwards
    });
}

// ------------------------------------------------------------ 3. Radar Ping ------------------------------------------------------------
static void labL_radarStep(LabCtx& c) {
    float R = tmax(6.f, c.r); int v = c.variant; float lam = 10.f + 30.f * c.str;
    u32 a = withA(c.c1, 255), grid = labL_lift(a, 0.55f);
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, th = labL_ang(dx, dy), rp = d * R;
        bool line = fabsf(dx) <= 0.6f || fabsf(dy) <= 0.6f || d > 0.97f;
        for (int k = 1; k <= 2; k++) if (fabsf(rp - R * k / 3.f) < 0.5f) line = true;
        if (line) { lset(x, y, grid); return; }
        if (v == 1) lsetfx(x, y, labL_shade(a, 0.9f - 0.3f * d), labL_pulse(-th));        // a beam going round clockwise
        else lsetfx(x, y, labL_shade(a, 1.f - 0.75f * d), labL_pulse(-rp / lam));          // rings pouring outwards, fading
    });
    if (v == 1) {   // a few blips that light up as the beam passes
        for (int i = 0; i < 4; i++) {
            float ang = lrand() * labL_TAU, dd = (0.25f + lrand() * 0.6f) * R, bx = c.x + cosf(ang) * dd, by = c.y + sinf(ang) * dd;
            ldisc(bx, by, tmax(1.2f, R * 0.035f), [&](int x, int y, float) { lsetfx(x, y, labL_lift(a, 0.5f), labL_pulse(-ang / labL_TAU)); });
        }
    }
    ldisc(c.x, c.y, tmax(1.2f, R * 0.03f), [&](int x, int y, float) { lset(x, y, HEX(0xFFFFFF)); });
}

// ------------------------------------------------------------ 4. Loading Spinner ------------------------------------------------------------
static void labL_spinStep(LabCtx& c) {
    float R = tmax(4.f, c.r); int v = c.variant; u32 a = withA(c.c1, 255);
    if (v == 0) {          // ring of dots lighting up in turn
        int n = 8;
        for (int i = 0; i < n; i++) {
            float ang = i * labL_TAU / n, px = c.x + cosf(ang) * R * 0.74f, py = c.y + sinf(ang) * R * 0.74f;
            ldisc(px, py, tmax(1.f, R * 0.2f), [&](int x, int y, float) { lsetfx(x, y, a, labL_pulse(-(float)i / n)); });
        }
    } else if (v == 1) {   // a ring with a bright arc chasing round
        ldisc(c.x, c.y, R, [&](int x, int y, float d) {
            if (d < 0.68f) return; float th = labL_ang(x + .5f - c.x, y + .5f - c.y);
            lsetfx(x, y, a, labL_pulse(-th));
        });
    } else if (v == 2) {   // twelve bars, like a phone's spinner
        int n = 12;
        for (int i = 0; i < n; i++) {
            float ang = i * labL_TAU / n, ca = cosf(ang), sa = sinf(ang);
            lline(c.x + ca * R * 0.45f, c.y + sa * R * 0.45f, c.x + ca * R * 0.92f, c.y + sa * R * 0.92f, [&](float px, float py, float) {
                ldisc(px, py, tmax(0.8f, R * 0.08f), [&](int x, int y, float) { lsetfx(x, y, a, labL_pulse(-(float)i / n)); });
            });
        }
    } else {               // three typing dots, a wave of light going left to right
        for (int i = 0; i < 3; i++) {
            float px = c.x + (i - 1) * R * 0.66f;
            ldisc(px, c.y, tmax(1.f, R * 0.24f), [&](int x, int y, float) { lsetfx(x, y, a, labL_pulse(-i * 0.18f)); });
        }
    }
}

// ------------------------------------------------------------ 5. Sunburst ------------------------------------------------------------
static void labL_sunStep(LabCtx& c) {
    int x0 = (int)floorf(tmin(c.sx, c.x)), x1 = (int)floorf(tmax(c.sx, c.x)), y0 = (int)floorf(tmin(c.sy, c.y)), y1 = (int)floorf(tmax(c.sy, c.y));
    float cx = (x0 + x1 + 1) * .5f, cy = (y0 + y1 + 1) * .5f, hd = tmax(1.f, sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0) * 1.f) * .5f);
    int pairs = 4 + (int)lroundf(c.str * 8.f), v = c.variant; u32 a = withA(c.c1, 255), b = withA(c.c2, 255);
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        float dx = x + .5f - cx, dy = y + .5f - cy, d = sqrtf(dx * dx + dy * dy) / hd, th = labL_ang(dx, dy), s = th * pairs;
        float glow = (1.f - lclampf(d, 0, 1)); glow *= glow;
        if (v == 1) { lsetfx(x, y, a, labL_rainbow(-s)); return; }
        u32 base;
        if (v == 0) base = ((int)floorf(s * 2.f) & 1) ? b : a;
        else base = labL_shade(a, 0.45f + 0.55f * glow);
        lsetfx(x, y, labL_lift(base, glow * 0.45f), labL_pulse(-s));
    });
}

static const LabTool LAB_TOOLS_L[] = {
    { "Pinwheel", "Click: a pinwheel (or a record) in your two colours whose light spins round. It animates, and loops in GIFs. Size = how big, strength = how much the blades curl.",
      "O8,8,7,b P8,8,8,1,15,1,b F11,3,R F13,8,w F5,13,R F3,6,w l8,8,8,1,k l8,8,15,8,k l8,8,8,15,k l8,8,1,8,k o8,8,7,k O8,8,1,k", LK_CLICK, 0.f, nullptr, labL_pinStep, nullptr, "4 blades|8 blades|Record|Rainbow", 120 },
    { "Hypno Spiral", "Click: a spiral whose bands wind endlessly inwards (or a tunnel rushing at you). It animates, and loops in GIFs. Strength = how tightly it winds.",
      "O8,8,7,w Q8,8,9,8,9,6,7,5,5,7,5,10,8,12,11,11,13,8,12,4,9,2,5,2,2,5,m o8,8,7,k", LK_CLICK, 0.f, nullptr, labL_spiralStep, nullptr, "One arm|Two arms (both colours)|Rainbow|Tunnel", 160 },
    { "Radar Ping", "Click: a radar screen in your colour with rings pinging outwards, or a beam sweeping round past blips. It animates, and loops in GIFs. Strength = ring spacing.",
      "O8,8,7,G o8,8,4,E o8,8,7,E l8,1,8,15,E l1,8,15,8,E l8,8,13,4,w O12,11,1,w", LK_CLICK, 0.f, nullptr, labL_radarStep, nullptr, "Ping|Sweep", 140 },
    { "Loading Spinner", "Click: a busy spinner in your colour: dots, a ring, phone-style bars or typing dots. It animates, and loops in GIFs. Size = how big.",
      "O8,2,2,b O12,4,2,b O14,8,1,n O12,12,1,n O8,14,1,n O4,12,1,n O2,8,1,n O4,4,2,c", LK_CLICK, 0.f, nullptr, labL_spinStep, nullptr, "Dots|Ring|Bars|Typing dots", 48 },
    { "Sunburst", "Drag a box: rays fan out from its middle and the light wheels round them. It animates, and loops in GIFs. Strength = how many rays.",
      "f1,1,14,14,y t8,8,1,1,6,1,o t8,8,10,1,15,1,o t8,8,15,6,15,11,o t8,8,15,15,10,15,o t8,8,6,15,1,15,o t8,8,1,11,1,6,o O8,8,2,w r1,1,14,14,k", LK_BOX, 0.f, nullptr, labL_sunStep, nullptr, "Two colours|Rainbow|Glow", 0 },
};

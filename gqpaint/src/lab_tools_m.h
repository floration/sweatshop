#pragma once
// Lab tools, set M: SIGNAGE. Animated signs that live in the picture: marquee chaser bulbs, an LED message board,
// neon tubes, an LED dot-matrix billboard and a flashing arrow. Everything moves through the existing shader paints
// (no shader changes): each pixel gets a shader id plus a designed phase/seed field, so the motion loops every
// FX_LOOP (4 s) and GIF exports are seamless.
//   Pulse (7):     brightness = 0.5 + 0.5 sin(3 turns per loop + seed * 0.1): seed is a per-pixel phase (63 seeds ~ one turn)
//   Hue Spin (10): hue = base hue + t / 4 s + s / 128: s (byte 1) is a per-pixel hue offset
//   Heartbeat (28): a double thump once a second, the same everywhere
// See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static const int labM_PULSE = 7, labM_HUESPIN = 10, labM_HEART = 28;
static inline u32 labM_pulseFx(float phase) {   // phase in turns (any real number): later phase = lights up later
    float f = phase - floorf(phase); int sd = (int)lroundf((1.f - f) * 62.83f) % 63;
    return (u32)labM_PULSE | (u32)sd << 16;
}
static inline u32 labM_hueFx(float turns) { int s = (int)lroundf(turns * 128.f) & 127; return (u32)labM_HUESPIN | (u32)s << 8; }
static inline u32 labM_bright(u32 c, float lift) { float h, s, v; lhsv(c, h, s, v); if (v < .2f) { v = .2f; } return lfromhsv(h, s, v + (1 - v) * lift); }
static inline u32 labM_vivid(u32 c) {   // the user's colour, made sign-bright (greys become warm bulb yellow)
    float h, s, v; lhsv(c, h, s, v); if (s < .12f) { h = 45; s = .7f; }
    return lfromhsv(h, tmax(s, .6f), tmax(v, .9f));
}
// a round lamp: lit centre, darker rim, a dark socket ring; antialiased against the snapshot
static void labM_bulb(float cx, float cy, float r, u32 col, u32 fx) {
    ldisc(cx, cy, r + 1.5f, [&](int x, int y, float d) {
        float dd = d * (r + 1.5f);   // px from centre
        u32 under = lsrc(x, y);
        if (dd <= r + .5f) {
            float e = dd / tmax(r, .5f);
            u32 c = lmix(lmix(col, HEX(0xFFFFFF), .55f * (1 - e) * (1 - e)), lmix(col, HEX(0x000000), .35f), lclampf((e - .7f) / .3f, 0, 1));
            float a = lclampf(r + .5f - dd + .5f, 0, 1);
            lsetfx(x, y, withA(lmix(withA(under, 255), c, a), 255), fx);
        } else {
            float a = lclampf(r + 1.5f - dd, 0, 1) * .8f;
            lset(x, y, lmix(under, HEX(0x101010), a));
        }
    });
}

// ------------------------------------------------------------ 1. Marquee Lights ------------------------------------------------------------
// drag a box: a ring of bulbs goes round it and the light chases clockwise, theatre-style. Size = bulb spacing,
// strength = bulb size. Variants: Chase (every third bulb), Alternate (two sets blink in turn), Wave, Rainbow
static void labM_marqueeStep(LabCtx& c) {
    float x0 = fminf(c.sx, c.x), x1 = fmaxf(c.sx, c.x), y0 = fminf(c.sy, c.y), y1 = fmaxf(c.sy, c.y);
    float sp = tmax(4.f, c.size), w = x1 - x0, h = y1 - y0, P = 2 * (w + h);
    if (P < sp * 3) { x1 = x0 + sp * 1.5f; y1 = y0 + sp * 1.5f; w = h = sp * 1.5f; P = 6 * sp; }
    int n = tmax(6, (int)lroundf(P / sp)); n = (n + 5) / 6 * 6;   // a multiple of 6 so every pattern closes the ring cleanly
    float rb = sp * (.2f + .3f * c.str);
    u32 col = labM_vivid(c.c1);
    for (int i = 0; i < n; i++) {
        float d = P * i / n, px, py;
        if (d < w) { px = x0 + d; py = y0; } else if (d < w + h) { px = x1; py = y0 + d - w; }
        else if (d < 2 * w + h) { px = x1 - (d - w - h); py = y1; } else { px = x0; py = y1 - (d - 2 * w - h); }
        u32 fx;
        switch (c.variant) {
        default: fx = labM_pulseFx((i % 3) / 3.f); break;   // light steps from bulb to bulb clockwise
        case 1: fx = labM_pulseFx((i & 1) * .5f); break;
        case 2: fx = labM_pulseFx((float)i * 2.f / n); break;   // two soft waves round the ring
        case 3: fx = labM_hueFx((float)i / n); break;
        }
        labM_bulb(px + .5f, py + .5f, rb, col, fx);
    }
}

// ------------------------------------------------------------ 2. Message Board ------------------------------------------------------------
// drag a box: an LED board with a word in lit dots; a bright band sweeps through the letters right to left like a ticker
// (3 sweeps per loop). Variants pick the word.
static const char* labM_words[] = { "OPEN", "SALE", "HOTEL", "NEWS" };
static void labM_boardStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    const char* word = labM_words[lclampi(c.variant, 0, 3)];
    int len = (int)strlen(word), tc = len * 4 - 1, cols = tc + 4, rows = 9;
    int pitch = tmax(2, tmin((x1 - x0 + 1) / cols, (y1 - y0 + 1) / rows));
    if (x1 - x0 + 1 < cols * 2 || y1 - y0 + 1 < rows * 2) { x1 = x0 + cols * pitch - 1; y1 = y0 + rows * pitch - 1; }
    // whole board: dark frame + panel
    int bw = x1 - x0 + 1, bh = y1 - y0 + 1; cols = bw / pitch; rows = bh / pitch;
    int ox = x0 + (bw - cols * pitch) / 2, oy = y0 + (bh - rows * pitch) / 2;
    lbox(x0, y0, x1, y1, [&](int x, int y) { bool edge = x == x0 || y == y0 || x == x1 || y == y1; lset(x, y, edge ? HEX(0x3A3A3A) : HEX(0x0C0C0C)); });
    std::vector<u8> lit((size_t)cols * rows, 0);
    int tx = (cols - tc) / 2, ty = (rows - 5) / 2;
    ltext((float)tx, (float)ty, 1.f, word, [&](int x, int y) { if (x >= 0 && y >= 0 && x < cols && y < rows) lit[(size_t)y * cols + x] = 1; });
    u32 on = labM_vivid(c.c1), off = lmix(on, HEX(0x0C0C0C), .82f);
    float rr = pitch * .42f;
    for (int gy = 0; gy < rows; gy++) for (int gx = 0; gx < cols; gx++) {
        float cx = ox + gx * pitch + pitch * .5f, cy = oy + gy * pitch + pitch * .5f; bool L = lit[(size_t)gy * cols + gx];
        ldisc(cx, cy, tmax(rr, .7f), [&](int x, int y, float d) {
            if (x < x0 + 1 || y < y0 + 1 || x > x1 - 1 || y > y1 - 1) return;
            if (L) lsetfx(x, y, lmix(on, HEX(0xFFFFFF), .3f * (1 - d)), labM_pulseFx(-gx / 10.f));   // right columns light later: the band runs left
            else lset(x, y, off);
        });
    }
}

// ------------------------------------------------------------ 3. Neon Tube ------------------------------------------------------------
// paint a glowing neon tube: a white-hot core in a halo of your colour. Variants: Breathe (the sign fades up and down),
// Buzz (a double flicker every second), Colour Flow (the hue runs along the tube). Size = glow width, strength = core.
static std::vector<u8> labM_cov;
static void labM_neonBegin(LabCtx& c) { labM_cov.assign((size_t)c.W * c.H, 0); }
static void labM_neonEnd(LabCtx&) { labM_cov.clear(); labM_cov.shrink_to_fit(); }
static void labM_neonStep(LabCtx& c) {
    if (labM_cov.size() != (size_t)c.W * c.H) labM_cov.assign((size_t)c.W * c.H, 0);
    float R = tmax(2.f, c.r), core = tmax(.8f, R * (.15f + .25f * c.str));
    u32 col = labM_vivid(c.c1), hot = lmix(col, HEX(0xFFFFFF), .7f);
    u32 seed = (c.seed * 7) & 255;
    float x0 = c.px, y0 = c.py, x1 = c.x, y1 = c.y, dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    lbox((int)floorf(fminf(x0, x1) - R - 1), (int)floorf(fminf(y0, y1) - R - 1), (int)ceilf(fmaxf(x0, x1) + R + 1), (int)ceilf(fmaxf(y0, y1) + R + 1), [&](int x, int y) {
        float qx = x + .5f - x0, qy = y + .5f - y0, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
        float d = sqrtf(ex * ex + ey * ey); if (d > R + .5f) return;
        float a = d <= core ? 1.f : powf(lclampf(1 - (d - core) / (R + .5f - core), 0, 1), 1.6f) * .9f;
        u8 cv = (u8)lclampi((int)lroundf(a * 255), 0, 255); size_t i = (size_t)y * c.W + x;
        if (cv <= labM_cov[i]) return; labM_cov[i] = cv;
        u32 tint = d <= core ? lmix(hot, col, lclampf(d / core, 0, 1) * .5f) : col;
        u32 base = lmix(withA(lsrc(x, y), 255), tint, a);
        u32 fx;
        if (c.variant == 1) fx = labM_HEART;
        else if (c.variant == 2) fx = labM_hueFx((c.dist - (1 - t) * sqrtf(L2)) / 256.f);
        else fx = (u32)labM_PULSE | seed << 16;
        lsetfx(x, y, base, fx);
    });
}

// ------------------------------------------------------------ 4. LED Billboard ------------------------------------------------------------
// drag a box: the picture there becomes a billboard of round LEDs (size = LED pitch) that animates. Variants: Scan (bright
// rows roll down), Twinkle (every LED on its own beat), Sweep (bands run across), Rainbow (the colours cycle across it)
static void labM_billStep(LabCtx& c) {
    int x0 = (int)fminf(c.sx, c.x), x1 = (int)fmaxf(c.sx, c.x), y0 = (int)fminf(c.sy, c.y), y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
    int p = tmax(3, (int)c.size); int cols = (x1 - x0 + 1) / p, rows = (y1 - y0 + 1) / p;
    if (cols < 1 || rows < 1) { cols = tmax(cols, 1); rows = tmax(rows, 1); x1 = x0 + cols * p - 1; y1 = y0 + rows * p - 1; }
    lbox(x0, y0, x1, y1, [&](int x, int y) { lset(x, y, HEX(0x080808)); });
    int ox = x0 + ((x1 - x0 + 1) - cols * p) / 2, oy = y0 + ((y1 - y0 + 1) - rows * p) / 2;
    float rr = tmax(.8f, p * (.3f + .18f * c.str));
    for (int gy = 0; gy < rows; gy++) for (int gx = 0; gx < cols; gx++) {
        int r = 0, g = 0, b = 0, n = 0;
        for (int j = 0; j < p; j++) for (int i = 0; i < p; i++) { u32 s = lsrc(ox + gx * p + i, oy + gy * p + j); r += CR(s); g += CG(s); b += CB(s); n++; }
        u32 avg = lrgb(r / n, g / n, b / n);
        float h, s, v; lhsv(avg, h, s, v); u32 led = lfromhsv(h, lclampf(s * 1.25f, 0, 1), .45f + .55f * v);   // LEDs glow: never fully dark
        u32 fx;
        switch (c.variant) {
        default: fx = labM_pulseFx(gy / 8.f); break;
        case 1: fx = labM_pulseFx(lhash(gx, gy, c.seed)); break;
        case 2: fx = labM_pulseFx((gx + gy * .5f) / 12.f); break;
        case 3: fx = labM_hueFx(gx / (float)tmax(cols, 1)); break;
        }
        float cx = ox + gx * p + p * .5f, cy = oy + gy * p + p * .5f;
        ldisc(cx, cy, rr, [&](int x, int y, float d) { lsetfx(x, y, lmix(led, HEX(0xFFFFFF), .35f * (1 - d) * (1 - d)), fx); });
    }
}

// ------------------------------------------------------------ 5. Flashing Arrow ------------------------------------------------------------
// drag from tail to tip: a sign arrow whose lights run towards the tip. Size = arrow width. Variants: Chevrons (>>> light
// up in turn), Bulbs (a bulb arrow with chasing lights), Blink (the whole arrow flashes)
static void labM_arrowStep(LabCtx& c) {
    float ax = c.sx, ay = c.sy, bx = c.x, by = c.y, dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy);
    if (L < 4) { bx = ax + 40; by = ay; dx = 40; dy = 0; L = 40; }
    float ux = dx / L, uy = dy / L, vx = -uy, vy = ux, W = tmax(8.f, c.size), hw = W * .5f;
    u32 col = labM_vivid(c.c1), panel = HEX(0x141414);
    if (c.variant == 1) {   // bulbs along the shaft and the two barbs
        float sp = tmax(4.f, W * .35f), rb = sp * (.25f + .2f * c.str);
        auto bulbAt = [&](float px, float py) {
            float along = (px - ax) * ux + (py - ay) * uy;
            labM_bulb(px, py, rb, col, labM_pulseFx(along / (sp * 3.f)));
        };
        int n = tmax(2, (int)lroundf(L / sp));
        for (int i = 0; i <= n; i++) bulbAt(ax + dx * i / n, ay + dy * i / n);
        float bl = tmin(L * .45f, W * 1.2f); int m = tmax(1, (int)lroundf(bl / sp));
        for (int s = -1; s <= 1; s += 2) {
            float ex = -ux * .7071f + s * vx * .7071f, ey = -uy * .7071f + s * vy * .7071f;
            for (int k = 1; k <= m; k++) bulbAt(bx + ex * bl * k / m, by + ey * bl * k / m);
        }
        return;
    }
    // chevron sign: a dark rounded panel with bright V shapes pointing to the tip
    float pad = W * .25f, pitch = W * .7f, th = pitch * .45f;
    int n = tmax(1, (int)floorf((L - pad) / pitch));
    float x0 = fminf(ax, bx) - hw - pad - 2, x1 = fmaxf(ax, bx) + hw + pad + 2, y0 = fminf(ay, by) - hw - pad - 2, y1 = fmaxf(ay, by) + hw + pad + 2;
    lbox((int)floorf(x0), (int)floorf(y0), (int)ceilf(x1), (int)ceilf(y1), [&](int x, int y) {
        float qx = x + .5f - ax, qy = y + .5f - ay, a = qx * ux + qy * uy, b = qx * vx + qy * vy, ab = fabsf(b);
        // the panel: a capsule round the shaft
        float ca = lclampf(a, 0, L), pd = sqrtf((a - ca) * (a - ca) + b * b), R = hw + pad;
        if (pd > R + .5f) return;
        float edge = lclampf(R + .5f - pd, 0, 1);
        u32 under = withA(lsrc(x, y), 255);
        if (ab > hw) { lset(x, y, lmix(under, pd > R - 1.5f ? HEX(0x505050) : panel, edge)); return; }
        // which chevron: the V centred at along position c_k has its tip at c_k + hw*.6, arms going back
        float sa = a - (hw - ab) * .8f;   // straighten the V
        float kf = (L - pad * .5f - sa) / pitch; int k = (int)floorf(kf); float fr = kf - k;
        bool on = k >= 0 && k < n && fr < th / pitch;
        if (!on) { lset(x, y, lmix(under, pd > R - 1.5f ? HEX(0x505050) : panel, edge)); return; }
        u32 fx = c.variant == 2 ? (u32)labM_HEART : labM_pulseFx(-(float)k / tmax(n, 3));   // k = 0 is at the tip, so it lights last
        float lift = .4f * (1 - fabsf(fr * pitch / th - .5f) * 2);
        lsetfx(x, y, lmix(under, lmix(col, HEX(0xFFFFFF), lift), edge), fx);
    });
}

static const LabTool LAB_TOOLS_M[] = {
    { "Marquee Lights", "Drag a box: a ring of theatre bulbs in your colour goes round it and the light chases round, animated (loops in GIFs). Size = bulb spacing, strength = bulb size.",
      "f3,4,10,8,k r1,2,14,12,x O2,3,1,y O6,3,1,Y O10,3,1,y O14,3,1,Y O14,7,1,y O14,12,1,Y O10,12,1,y O6,12,1,Y O2,12,1,y O2,7,1,Y", LK_BOX, 0, nullptr, labM_marqueeStep, nullptr, "Chase|Alternate|Wave|Rainbow", 12 },
    { "Message Board", "Drag a box: an LED sign spells a word in dots of your colour and a bright band sweeps through it like a ticker, animated (loops in GIFs). Variants pick the word.",
      "f0,3,16,10,k r0,3,16,10,g l2,5,2,10,r l2,5,4,5,r l4,5,4,10,r l2,10,4,10,r l6,5,6,10,o l6,5,8,5,o l8,5,8,7,o l6,7,8,7,o l10,5,10,10,y l10,5,12,5,y l10,7,11,7,y l10,10,12,10,y l14,5,14,10,z", LK_BOX, 0, nullptr, labM_boardStep, nullptr, "OPEN|SALE|HOTEL|NEWS", 0 },
    { "Neon Sign", "Paint a glowing neon tube: a white-hot core in a halo of your colour that buzzes and breathes, animated (loops in GIFs). Size = glow width, strength = core thickness.",
      "f0,0,16,16,k Q2,12,2,4,5,4,5,8,2,8,m Q8,12,8,4,13,4,13,12,8,12,m Q3,13,3,5,6,5,6,9,3,9,h Q9,13,9,5,14,5,14,13,9,13,h", LK_BRUSH, 0, labM_neonBegin, labM_neonStep, labM_neonEnd, "Breathe|Buzz|Colour Flow", 14 },
    { "LED Billboard", "Drag a box: the picture there turns into a billboard of glowing round LEDs that scan, twinkle, sweep or cycle colour, animated (loops in GIFs). Size = LED pitch, strength = LED size.",
      "f1,1,14,14,k p3,3,r p5,3,r p7,3,o p9,3,y p11,3,y p3,5,r p5,5,o p7,5,o p9,5,y p11,5,e p3,7,o p5,7,o p7,7,y p9,7,e p11,7,e p3,9,y p5,9,y p7,9,e p9,9,c p11,9,b p3,11,e p5,11,e p7,11,c p9,11,b p11,11,b p13,3,y p13,5,e p13,7,c p13,9,b p13,11,m", LK_BOX, 0, nullptr, labM_billStep, nullptr, "Scan|Twinkle|Sweep|Rainbow", 6 },
    { "Flashing Arrow", "Drag from tail to tip: an arrow sign whose chevrons or bulbs light up in turn running towards the tip, or flash together, animated (loops in GIFs). Size = arrow width.",
      "f0,4,16,8,x Q2,5,5,8,2,11,Y Q6,5,9,8,6,11,y Q10,5,13,8,10,11,z Q3,5,6,8,3,11,Y Q7,5,10,8,7,11,y Q11,5,14,8,11,11,z", LK_LINE, 0, nullptr, labM_arrowStep, nullptr, "Chevrons|Bulbs|Blink", 24 },
};

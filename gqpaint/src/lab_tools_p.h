#pragma once
// Lab tools, set P: GLITCH & RETRO LOOPS. Animated tools whose motion lives in the picture's shader words, so it
// keeps moving on screen and loops seamlessly in "Save GIF". No new shaders: each tool picks an existing paint and
// writes a designed field into its phase / seed bytes (see shaders/fx.glsl):
//   Pulse (7):    k = sin(3 turns per loop + seed * 0.1): seed is a time offset, 62.83 seed units = one breath
//   Hue Spin (10): hue = own hue + t / loop + s / 128: s is a hue (and so time) offset, 128 units = one turn
//   Static (8), Glitch (17): flicker by themselves; we only choose where they go and what colour they start from
// See lab.h for the LabTool / LabCtx API and the helpers.

static const int labP_PULSE = 7, labP_STATIC = 8, labP_HUESPIN = 10, labP_GLITCH = 17;
// a Pulse word whose breath is 'turns' of a cycle ahead (only the fraction counts)
static inline u32 labP_pulseFx(float turns) {
    float f = turns - floorf(turns); int sd = (int)lroundf(f * 62.83f); if (sd >= 63) sd = 0;
    return (u32)labP_PULSE | (u32)sd << 16;
}
static inline u32 labP_hueFx(int s) { return (u32)labP_HUESPIN | (u32)(s & 255) << 8; }
static inline u32 labP_opaque(u32 c) { return CA(c) >= 255 ? c : lmix(HEX(0x000000), withA(c, 255), CA(c) / 255.f); }   // over black
static void labP_boxOf(const LabCtx& c, int& x0, int& y0, int& x1, int& y1) {
    x0 = (int)floorf(tmin(c.sx, c.x)); x1 = (int)floorf(tmax(c.sx, c.x)); y0 = (int)floorf(tmin(c.sy, c.y)); y1 = (int)floorf(tmax(c.sy, c.y));
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
}

// ------------------------------------------------------------ 1. CRT Roll ------------------------------------------------------------
// The box becomes an old TV: scanlines baked in, and a bright roll bar sweeps down through it (3 times per loop).
// Phase = -row / box height, so the Pulse peak travels downwards.
static void labP_crtStep(LabCtx& c) {
    int x0, y0, x1, y1; labP_boxOf(c, x0, y0, x1, y1); if (x1 < x0 || y1 < y0) return;
    float H = (float)tmax(4, y1 - y0 + 1), dark = 0.15f + 0.6f * c.str;
    for (int y = y0; y <= y1; y++) {
        u32 fx = labP_pulseFx(-(y - y0) / H);
        for (int x = x0; x <= x1; x++) {
            u32 s = labP_opaque(lsrc(x, y)); int l = lluma(s);
            if (c.variant == 1) s = lrgb(l / 5, l, l / 4);              // green phosphor
            else if (c.variant == 2) s = lrgb(l, l * 7 / 10, l / 6);    // amber
            if ((y - y0) & 1) s = lmix(s, HEX(0x000000), dark);         // scanline
            lsetfx(x, y, s, fx);
        }
    }
}

// ------------------------------------------------------------ 2. VHS Tracking ------------------------------------------------------------
// The box is chopped into horizontal bands, each knocked sideways with the colour channels split apart; the bands get
// the Glitch paint (channel jumps and flicker) and thin lines of Static tracking noise crawl through.
static void labP_vhsStep(LabCtx& c) {
    int x0, y0, x1, y1; labP_boxOf(c, x0, y0, x1, y1); if (x1 < x0 || y1 < y0) return;
    bool heavy = c.variant == 2, mono = c.variant == 1;
    float jit = (2.f + c.size * 0.6f) * (0.3f + c.str) * (heavy ? 2.f : 1.f); int cs = 1 + (int)(c.size / 8);
    float noiseP = heavy ? 0.3f : 0.14f;
    for (int y = y0; y <= y1; ) {
        int bh = 2 + lrandi(heavy ? 5 : 9); int dx = (int)lroundf(lrands() * jit * (lrand() < 0.35f ? 1.f : 0.25f));
        bool noise = lrand() < noiseP;
        for (int yy = y; yy < y + bh && yy <= y1; yy++) {
            bool nrow = noise && (yy - y) < 1 + (heavy ? 1 : 0);
            for (int x = x0; x <= x1; x++) {
                int sx = x - dx;
                u32 a = labP_opaque(lsrc(sx - cs, yy)), g = labP_opaque(lsrc(sx, yy)), b = labP_opaque(lsrc(sx + cs, yy));
                u32 col = lrgb(CR(a), CG(g), CB(b));
                if (mono) { int l = lluma(col); col = lrgb(l * 9 / 10 + 20, l * 9 / 10 + 14, l * 9 / 10 + 26); }
                if (nrow) lsetfx(x, yy, lmix(col, HEX(0xFFFFFF), 0.55f), labP_STATIC);
                else lsetfx(x, yy, col, labP_GLITCH);
            }
        }
        y += bh;
    }
}

// ------------------------------------------------------------ 3. Pixel Shimmer ------------------------------------------------------------
// The box turns into a mosaic of blocks in the picture's own colours, and the blocks breathe in a designed order:
// random (shimmer), a 4x4 Bayer matrix (the ordered-dither dissolve of old games), a diagonal wipe, or a strobing checker.
static void labP_shimmerStep(LabCtx& c) {
    int x0, y0, x1, y1; labP_boxOf(c, x0, y0, x1, y1); if (x1 < x0 || y1 < y0) return;
    static const int BAYER[4][4] = { { 0, 8, 2, 10 }, { 12, 4, 14, 6 }, { 3, 11, 1, 9 }, { 15, 7, 13, 5 } };
    int B = lclampi((int)lroundf(c.size / 3.f), 1, 40); float cover = 0.4f + 0.6f * c.str;
    for (int by = y0; by <= y1; by += B) for (int bx = x0; bx <= x1; bx += B) {
        int ex = tmin(x1, bx + B - 1), ey = tmin(y1, by + B - 1), n = 0; float r = 0, g = 0, b = 0, a = 0;
        for (int y = by; y <= ey; y++) for (int x = bx; x <= ex; x++) { u32 s = lsrc(x, y); r += CR(s); g += CG(s); b += CB(s); a += CA(s); n++; }
        u32 avg = a / n < 128 ? withA(c.c1, 255) : lrgb((int)(r / n), (int)(g / n), (int)(b / n));
        int cx = (bx - x0) / B, cy = (by - y0) / B; float ph;
        switch (c.variant) {
        case 1: ph = BAYER[cy & 3][cx & 3] / 16.f; break;
        case 2: ph = -(cx + cy) / 12.f; break;
        case 3: ph = ((cx + cy) & 1) * 0.5f; break;
        default: ph = lhash(cx, cy, c.seed); break;
        }
        bool on = c.variant == 3 || lhash(cx, cy, c.seed + 7) < cover;
        u32 fx = on ? labP_pulseFx(ph) : 0;
        for (int y = by; y <= ey; y++) for (int x = bx; x <= ex; x++) lsetfx(x, y, avg, fx);
    }
}

// ------------------------------------------------------------ 4. Palette Cycle ------------------------------------------------------------
// Colour cycling in the Mark Ferrari spirit: the box's own colours are cut down to a small palette and that palette
// rotates (Hue Spin, one turn per loop), offset by a field so the colours flow: through the brightness bands, down
// like a waterfall, out from the middle, or all together. Very dark pixels stay put as outlines.
static void labP_cycleStep(LabCtx& c) {
    int x0, y0, x1, y1; labP_boxOf(c, x0, y0, x1, y1); if (x1 < x0 || y1 < y0) return;
    int lv = 2 + (int)lroundf((1 - c.str) * 4);   // levels per channel: strength = fewer, chunkier colours
    float H = (float)tmax(4, y1 - y0 + 1), cx = (x0 + x1) / 2.f, cy = (y0 + y1) / 2.f, R = tmax(4.f, sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0) * 1.f) / 2);
    auto q = [&](int v) { return (int)lroundf(lroundf(v / 255.f * (lv - 1)) * 255.f / (lv - 1)); };
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        u32 s = lsrc(x, y); if (CA(s) < 128) return;
        u32 p = lrgb(q(CR(s)), q(CG(s)), q(CB(s)));
        if (lluma(s) < 28) { lsetfx(x, y, p, 0); return; }
        int sv = 0;
        switch (c.variant) {
        case 0: sv = (int)lroundf(lroundf(lluma(s) / 255.f * 7) * 32.f); break;   // 8 brightness bands, a quarter turn apart
        case 1: sv = (int)lroundf(-(y - y0) / H * 256.f); break;                    // two hue turns down the box, flowing down
        case 2: { float dx = x + .5f - cx, dy = y + .5f - cy; sv = (int)lroundf(-sqrtf(dx * dx + dy * dy) / R * 256.f); break; }
        default: sv = 0; break;
        }
        lsetfx(x, y, p, labP_hueFx(sv));
    });
}

// ------------------------------------------------------------ 5. Hazard Tape ------------------------------------------------------------
// A strip of striped warning tape along the line, with a glint that marches along it from start to end
// (Pulse with phase = -distance along the tape / stripe period).
static void labP_tapeStep(LabCtx& c) {
    float ax = c.sx, ay = c.sy, bx = c.x, by = c.y, dx = bx - ax, dy = by - ay, L = sqrtf(dx * dx + dy * dy);
    if (L < 1) return; float ux = dx / L, uy = dy / L, w = tmax(4.f, c.size), hw = w / 2, P = w * (0.6f + 0.9f * c.str);
    u32 A = c.c1, Bc = c.c2;
    if (c.variant == 1) { A = HEX(0xFFC800); Bc = HEX(0x181818); }
    else if (c.variant == 2) { A = HEX(0xE01818); Bc = HEX(0xFFFFFF); }
    else if (c.variant == 3) { A = HEX(0x1050FF); Bc = HEX(0xFFFFFF); }
    A = withA(A, 255); Bc = withA(Bc, 255); u32 edge = lmix(lluma(A) < lluma(Bc) ? A : Bc, HEX(0x000000), 0.5f);
    int X0 = (int)floorf(tmin(ax, bx) - hw - 1), X1 = (int)ceilf(tmax(ax, bx) + hw + 1), Y0 = (int)floorf(tmin(ay, by) - hw - 1), Y1 = (int)ceilf(tmax(ay, by) + hw + 1);
    lbox(X0, Y0, X1, Y1, [&](int x, int y) {
        float qx = x + .5f - ax, qy = y + .5f - ay, u = qx * ux + qy * uy, v = -qx * uy + qy * ux;
        if (u < 0 || u > L || fabsf(v) > hw) return;
        bool stripe = ((int)floorf((u + v) / (P / 2)) & 1) != 0;
        u32 col = fabsf(v) > hw - 1.2f ? edge : stripe ? Bc : A;
        lsetfx(x, y, col, labP_pulseFx(-u / P));
    });
}

static const LabTool LAB_TOOLS_P[] = {
    { "CRT Roll", "Drag a box: it turns into an old TV screen with scanlines and a bright roll bar sweeping down it. It animates and loops seamlessly in Save GIF. Strength = scanline darkness.",
      "f1,1,14,11,x r1,1,14,11,k f2,2,12,9,C f2,5,12,2,a l2,3,13,3,n l2,7,13,7,n l2,9,13,9,n f5,12,6,1,g f3,13,10,2,G", LK_BOX, 0.f, nullptr, labP_crtStep, nullptr, "Colour|Green Phosphor|Amber", 0 },
    { "VHS Tracking", "Drag a box: the picture is chopped into jittering bands with split colour channels, glitch flicker and crawling tape noise. Animates and loops in Save GIF. Size and strength = how far bands jump.",
      "f0,1,16,14,x f1,2,9,3,r f4,2,10,3,c f1,6,14,1,w d0,7,15,7 f3,8,11,3,b f6,8,9,3,y f0,12,16,1,G d1,13,15,13", LK_BOX, 0.f, nullptr, labP_vhsStep, nullptr, "Colour Bleed|Mono Tape|Heavy", 12 },
    { "Pixel Shimmer", "Drag a box: the picture becomes a mosaic of blocks that breathe in turn: random shimmer, ordered (Bayer) dissolve, diagonal wipe or strobing checker. Animates and loops in Save GIF. Size = block size, strength = how many blocks move.",
      "f1,1,4,4,b f5,1,4,4,u f9,1,4,4,n f13,1,2,4,u f1,5,4,4,u f5,5,4,4,w f9,5,4,4,u f13,5,2,4,b f1,9,4,4,n f5,9,4,4,u f9,9,4,4,b f13,9,2,4,w f1,13,4,2,u f5,13,4,2,b f9,13,4,2,w r0,0,16,16,k", LK_BOX, 0.f, nullptr, labP_shimmerStep, nullptr, "Random|Bayer Dissolve|Diagonal Wipe|Strobe Checker", 6 },
    { "Palette Cycle", "Drag a box: its colours are cut down to a small palette that cycles round the colour wheel, flowing through the brightness bands, down like a waterfall, out from the middle or in place. Loops in Save GIF. Strength = fewer colours.",
      "f1,1,14,3,r f1,4,14,3,o f1,7,14,3,y f1,10,14,3,e f1,13,14,2,b l12,3,14,5,k l14,5,12,7,k l12,7,14,9,k", LK_BOX, 0.f, nullptr, labP_cycleStep, nullptr, "Brightness Bands|Waterfall|Radial|In Place", 0 },
    { "Hazard Tape", "Drag a line: a strip of striped warning tape with a glint marching along it from start to end. Animates and loops in Save GIF. Size = tape width, strength = stripe width; variants pick the colours.",
      "t0,10,6,4,10,4,y t4,13,10,7,14,7,y l0,4,15,4,k l0,13,15,13,k t6,4,10,4,4,13,k t12,4,15,4,10,13,k f0,5,16,1,z", LK_LINE, 0.f, nullptr, labP_tapeStep, nullptr, "Your Colours|Yellow & Black|Red & White|Blue & White", 16 },
};

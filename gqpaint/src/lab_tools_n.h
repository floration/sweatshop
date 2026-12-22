#pragma once
// Lab tools, set N: NATURE LOOPS. Candle flames, twinkling stars, a flag rippling in the wind, rippling water and
// falling snow or rain. They are GIF tools: what they paint keeps moving and loops seamlessly in "Save GIF" exports.
// None of them needs a new shader: they paint with the Pulse shader (id 7), whose brightness breathes three times per
// loop as sin(3 * tw + seed * 0.1), and design the seed byte per pixel as a phase field. A phase that falls along a
// direction makes the brightness crest travel that way (up a flame, along a flag, down a snow track).
// See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static const u32 LABN_PULSE = 7, LABN_SHIMMER = 24;
// the Pulse fx word for phase ph (in cycles): seed * 0.1 rad, one cycle = 62.83 seed steps
static inline u32 labN_pfx(float ph) {
    ph -= floorf(ph); int s = (int)lroundf(ph * 62.83f); if (s >= 63) s = 0;
    return LABN_PULSE | (u32)s << 16;
}
// Pulse shows mix(base * 0.35, base * 0.5 + 0.5, k): the base whose average over a breath is colour o
static u32 labN_midBase(u32 o) {
    auto f = [](int v) { return lclampi((int)lroundf((v / 255.f - .25f) / .425f * 255.f), 0, 255); };
    return RGBA(f(CR(o)), f(CG(o)), f(CB(o)), CA(o));
}
// ... and the base whose darkest moment is colour o (so a track is invisible between crests on a dark ground)
static u32 labN_lowBase(u32 o) {
    auto f = [](int v) { return lclampi((int)lroundf(v / .35f), 0, 255); };
    return RGBA(f(CR(o)), f(CG(o)), f(CB(o)), CA(o));
}
static inline float labN_bayer(int x, int y) {   // 4x4 ordered dither threshold 0..1
    static const u8 B[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
    return (B[(y & 3) * 4 + (x & 3)] + .5f) / 16.f;
}
static inline void labN_boxOf(const LabCtx& c, int& x0, int& y0, int& x1, int& y1) {
    x0 = (int)fminf(c.sx, c.x); x1 = (int)fmaxf(c.sx, c.x); y0 = (int)fminf(c.sy, c.y); y1 = (int)fmaxf(c.sy, c.y);
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(c.W - 1, x1); y1 = tmin(c.H - 1, y1);
}
static u32 labN_opaque(u32 c) { return CA(c) ? withA(c, 255) : HEX(0x000000); }

// ------------------------------------------------------------ 1. Candle Flame ------------------------------------------------------------
// click where the wick meets the flame. A teardrop flame whose light runs up to the tip and sways side to side
// (left and right halves breathe out of step), a soft glow and heat haze above it. Size = flame height.
static void labN_candleStep(LabCtx& c) {
    float H = tmax(8.f, c.size), w = H * .36f, cx = c.x, by = c.y;   // by = flame base
    int v = c.variant;
    u32 outer = HEX(0xFF6A10), mid = HEX(0xFFB030), core = HEX(0xFFF6C8);
    if (v == 2) {   // a flame in the user's colour
        float h, s, vv; lhsv(c.c1, h, s, vv); if (s < .2f) h = 200;
        outer = lfromhsv(h, .95f, .9f); mid = lfromhsv(h + 15, .6f, 1.f); core = lfromhsv(h + 30, .12f, 1.f);
    }
    // the candle (variant 0): wax in the second colour, lit on the side by the flame
    if (v == 0) {
        float cw = w * .75f, top = by + H * .14f, bot = tmin((float)c.H - 1, by + H * 1.9f);
        u32 wax = labN_opaque(c.c2);
        lbox((int)floorf(cx - cw), (int)top, (int)ceilf(cx + cw), (int)bot, [&](int x, int y) {
            float u = (x + .5f - cx) / cw; if (fabsf(u) > 1.f) return;
            float sh = .62f + .38f * (1 - u * u) - .18f * lclampf(u, 0, 1);
            float lit = lclampf(1 - (y - top) / (H * .9f), 0, 1) * .35f;
            u32 col = lmix(lmix(HEX(0x000000), wax, sh), HEX(0xFFC060), lit);
            if (y < top + 2) col = lmix(col, HEX(0xFFFFFF), .3f);   // the rim
            lset(x, y, col);
        });
        // a drip
        float dx0 = cx + cw * .55f; lblendLine(dx0, top, dx0, top + H * .35f, tmax(1.f, cw * .14f), lmix(wax, HEX(0xFFFFFF), .25f), .9f);
        lblendDot(dx0, top + H * .35f, tmax(1.2f, cw * .18f), lmix(wax, HEX(0xFFFFFF), .25f), .9f);
    }
    // soft warm glow around the flame (plain, it frames the moving light)
    float gy = by - H * .4f, gr = H * 1.05f;
    ldisc(cx, gy, gr, [&](int x, int y, float d) { lblend(x, y, lmix(mid, outer, .5f), (1 - d) * (1 - d) * .32f); });
    // heat haze above the tip: the picture there wobbles (the Shimmer shader over what's already painted)
    lbox((int)(cx - w * .8f), (int)(by - H * 1.75f), (int)(cx + w * .8f), (int)(by - H * 1.0f), [&](int x, int y) {
        float u = (x + .5f - cx) / (w * .8f), q = (by - H * 1.0f - y) / (H * .75f), e = u * u + (q - .5f) * (q - .5f) * 4.f;
        if (e > 1.f || labN_bayer(x, y) > (1 - e) * 1.6f) return;
        u32 o = lget(x, y); if (!CA(o)) return;
        auto f = [](int v) { return lclampi((int)lroundf(v / .82f), 0, 255); };   // Shimmer averages 0.8 of the value: lift it back
        lsetfx(x, y, RGBA(f(CR(o)), f(CG(o)), f(CB(o)), CA(o)), LABN_SHIMMER);
    });
    // the wick
    lblendLine(cx, by + H * .14f, cx + H * .02f, by - H * .12f, tmax(.6f, H * .025f), HEX(0x2A2018), 1.f);
    // the flame: half width along its height u (0 base .. 1 tip), a little lean to the right at the tip
    lbox((int)floorf(cx - w), (int)floorf(by - H), (int)ceilf(cx + w), (int)ceilf(by + H * .08f), [&](int x, int y) {
        float u = (by + H * .06f - (y + .5f)) / (H * 1.06f); if (u < 0 || u > 1) return;
        float hw = w * .5f * (u < .32f ? sqrtf(u / .32f) : powf((1 - u) / .68f, 1.1f));
        float lean = H * .05f * u * u, dx = x + .5f - cx - lean, d = fabsf(dx) / tmax(.5f, hw);
        if (d > 1.f) return;
        float n = lfbm(x * .25f, y * .25f, c.seed);
        if (d < .42f && u < .62f && u > .1f) { lset(x, y, core); return; }               // a steady bright core
        u32 col = lmix(mid, outer, lclampf(d * 1.1f + u * .5f - .35f, 0, 1));
        if (u < .1f) col = lmix(HEX(0x3050FF), col, u / .1f);                             // blue at the root
        float ph = -u * 1.15f + (dx < 0 ? 0.f : .42f) + n * .35f;                         // runs up, sways sideways
        lsetfx(x, y, labN_midBase(col), labN_pfx(ph));
    });
}

// ------------------------------------------------------------ 2. Star Field ------------------------------------------------------------
// drag a box: a night sky (from your colour) full of stars that twinkle, each on its own beat; the big ones flare
// out along their rays. Strength = how many stars.
static void labN_starPix(int x, int y, u32 col, float ph, float a) {
    if (!lin(x, y)) return;
    u32 o = labN_opaque(lget(x, y)), c = lmix(o, col, a);
    lsetfx(x, y, c, labN_pfx(ph));
}
static void labN_starsStep(LabCtx& c) {
    int x0, y0, x1, y1; labN_boxOf(c, x0, y0, x1, y1); if (x1 <= x0 || y1 <= y0) return;
    int W = x1 - x0 + 1, H = y1 - y0 + 1;
    g_labRng = c.seed * 2654435761u + 7;
    if (c.variant != 1) {   // the sky: deep at the top, a little of your colour near the horizon
        u32 top = lmix(HEX(0x02030A), c.c1, .12f), bot = lmix(HEX(0x0A0C22), c.c1, .45f);
        lbox(x0, y0, x1, y1, [&](int x, int y) {
            float v = (float)(y - y0) / H, n = lfbm(x * .03f, y * .03f, c.seed + 9);
            u32 col = lmix(top, bot, v * v); col = lmix(col, lmix(c.c1, HEX(0xFFFFFF), .3f), tmax(0.f, n - .55f) * .35f);   // faint haze
            lset(x, y, col);
        });
    }
    int n = (int)(W * H * (.0015f + .009f * c.str)) + 3;
    for (int i = 0; i < n; i++) {
        float sx = x0 + lrand() * W, sy = y0 + lrand() * H, ph = lrand(), kind = lrand();
        u32 col = c.variant == 2 ? lmix(lrand() < .5f ? c.c1 : c.c2, HEX(0xFFFFFF), .35f + .3f * lrand())
                                 : lmix(HEX(0xFFFFFF), lrand() < .5f ? HEX(0xA8C8FF) : HEX(0xFFE6A0), lrand() * .6f);
        int ix = (int)sx, iy = (int)sy;
        if (kind < .7f) labN_starPix(ix, iy, col, ph, .55f + .45f * lrand());
        else if (kind < .94f) {   // a small cross
            labN_starPix(ix, iy, col, ph, 1.f);
            const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
            for (auto& d : D) labN_starPix(ix + d[0], iy + d[1], col, ph - .1f, .45f);
        } else {                  // a big star: rays flare outwards, a glow under it
            int R = 3 + lrandi(4);
            for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) { float r = sqrtf((float)(dx * dx + dy * dy)); if (r > 0 && r <= 2.2f) labN_starPix(ix + dx, iy + dy, col, ph - .08f * r, .3f * (1 - r / 2.6f)); }
            labN_starPix(ix, iy, col, ph, 1.f);
            for (int k = 1; k <= R; k++) {
                float a = .9f * (1 - (float)k / (R + 1)), p = ph - .09f * k;
                labN_starPix(ix + k, iy, col, p, a); labN_starPix(ix - k, iy, col, p, a);
                labN_starPix(ix, iy + k, col, p, a); labN_starPix(ix, iy - k, col, p, a);
            }
        }
    }
}

// ------------------------------------------------------------ 3. Waving Flag ------------------------------------------------------------
// drag a box: it becomes a flag on a pole, and folds of light run along it from the pole to the free end, more
// and more the further from the pole, like cloth in the wind. The picture in the box can be the flag.
static void labN_flagStep(LabCtx& c) {
    int x0, y0, x1, y1; labN_boxOf(c, x0, y0, x1, y1); if (x1 - x0 < 6 || y1 - y0 < 4) return;
    int v = c.variant; bool pole = v != 2;
    if (pole) x0 = tmin(x1 - 4, x0 + 4);
    int W = x1 - x0 + 1, H = y1 - y0 + 1;
    float lam = tmax(12.f, W * .42f), amp = H * .06f;
    std::vector<u32> pic((size_t)W * H);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        u32 col;
        if (v == 1) {   // a painted flag: three bands of your colours with a white stripe
            float q = (float)y / H; col = q < .36f ? labN_opaque(c.c1) : q < .44f || q > .56f && q < .64f ? HEX(0xFFFFFF) : q < .56f ? lmix(c.c1, c.c2, .5f) : labN_opaque(c.c2);
            if (q >= .44f && q <= .56f) col = HEX(0xD02030);
        } else col = labN_opaque(lsrc(x0 + x, y0 + y));
        pic[(size_t)y * W + x] = col;
    }
    // the flag's static shape: the far end droops and the rows bow with the folds (pole end stays straight)
    lbox(x0, y0 - (int)amp - 1, x1, y1 + (int)(amp * 2) + 2, [&](int x, int y) {
        float u = (float)(x - x0) / W, off = amp * u * (sinf((x - x0) / lam * 6.2832f) + u * 1.2f);
        float fy = y - y0 - off; if (fy < 0 || fy >= H) return;
        u32 col = pic[(size_t)lclampi((int)fy, 0, H - 1) * W + (x - x0)];
        // depth: fixed shading of the folds plus moving light that grows towards the free end
        float fold = cosf((x - x0) / lam * 6.2832f) * .12f * u;
        col = fold > 0 ? lmix(col, HEX(0xFFFFFF), fold) : lmix(col, HEX(0x000000), -fold);
        float ph = -(x - x0) / lam + (y - y0) * .12f / lam;   // folds travel from the pole outwards, a bit slanted
        if (labN_bayer(x, y) < (.25f + .75f * c.str) * (.2f + .8f * u)) lsetfx(x, y, labN_midBase(col), labN_pfx(ph));
        else lset(x, y, col);
    });
    if (pole) {   // the pole and its gold knob
        int px = x0 - 3, ptop = y0 - 4, pbot = tmin(c.H - 1, y1 + H + 4);
        lbox(px, ptop, px + 2, pbot, [&](int x, int y) { lset(x, y, x == px ? HEX(0xB0B0B8) : x == px + 1 ? HEX(0x707078) : HEX(0x404048)); });
        lblendDot(px + 1.5f, (float)ptop - 1, 2.4f, HEX(0xE8C040), 1.f); lblend(px + 1, ptop - 2, HEX(0xFFF0A0), 1.f);
    }
}

// ------------------------------------------------------------ 4. Rippling Water ------------------------------------------------------------
// drag a box: water whose wavelets roll towards you, small and tight in the distance, wide up close, with glints.
// Pond: water in your colour. Reflection: the picture above the box mirrors into it. Over picture: the box itself ripples.
static void labN_waterStep(LabCtx& c) {
    int x0, y0, x1, y1; labN_boxOf(c, x0, y0, x1, y1); if (x1 <= x0 || y1 <= y0) return;
    int W = x1 - x0 + 1, H = y1 - y0 + 1, v = c.variant;
    u32 deep = lmix(HEX(0x041828), c.c1, .45f), farC = lmix(HEX(0x7AB0D0), c.c1, .25f);
    std::vector<u32> out((size_t)W * H); std::vector<u32> fxw(out.size());
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float q = (float)y / H;                                  // 0 far .. 1 near
        float wob = sinf(y * (1.4f - q) + lnoise(x * .05f, y * .3f, c.seed) * 6.f) * (1 + q * 3.f) * (.3f + c.str);
        u32 col;
        if (v == 0) col = lmix(farC, deep, powf(q, .7f));
        else if (v == 1) { int my = y0 - 1 - y; col = labN_opaque(lsrc(x0 + x + (int)lroundf(wob), my)); col = lmix(col, deep, .3f + .25f * q); }
        else col = lmix(labN_opaque(lsrc(x0 + x + (int)lroundf(wob * .5f), y0 + y)), deep, .18f);
        // the wavelets: perspective row coordinate, bent by noise across
        float z = q * q * 1.6f + q * 1.4f;                       // grows faster near the viewer
        float n = lfbm(x / (14.f + 40.f * q), y * .08f, c.seed + 3);
        float ph = -(z * (2.5f + 2.5f * c.str) + n * 1.3f);
        float glint = lfbm(x * .2f, y * .5f, c.seed + 7);
        if (glint > .62f) col = lmix(col, HEX(0xFFFFFF), (glint - .62f) * 2.f);
        out[(size_t)y * W + x] = col; fxw[(size_t)y * W + x] = labN_pfx(ph);
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        size_t k = (size_t)y * W + x; float q = (float)y / H;
        if (labN_bayer(x0 + x, y0 + y) < .45f + .4f * c.str + .15f * q) lsetfx(x0 + x, y0 + y, labN_midBase(out[k]), fxw[k]);
        else lset(x0 + x, y0 + y, out[k]);
    }
    // a bright shoreline at the far edge
    for (int x = x0; x <= x1; x++) lblend(x, y0, HEX(0xFFFFFF), .35f);
}

// ------------------------------------------------------------ 5. Snowfall ------------------------------------------------------------
// drag a box: the scene goes dusky and snowflakes drift down through it (or rain streaks slant down), each falling
// along its own track. Strength = how many. Night sky paints a sky in your colour first.
static void labN_snowStep(LabCtx& c) {
    int x0, y0, x1, y1; labN_boxOf(c, x0, y0, x1, y1); if (x1 <= x0 || y1 <= y0) return;
    int W = x1 - x0 + 1, H = y1 - y0 + 1, v = c.variant; bool rain = v == 1;
    g_labRng = c.seed * 2246822519u + 3;
    // the ground for the flakes: dark enough that Pulse's darkest moment matches it (so tracks vanish between flakes)
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        u32 o = labN_opaque(lsrc(x, y)), col;
        if (v == 3) col = lmix(lmix(HEX(0x05070F), c.c1, .2f), lmix(HEX(0x283048), c.c1, .3f), (float)(y - y0) / H);
        else col = rain ? lmix(lmix(o, HEX(0x506070), .45f), HEX(0x000000), .5f) : lmix(lmix(o, HEX(0x203060), .3f), HEX(0x000000), .45f);
        int m = tmax(CR(col), tmax(CG(col), CB(col)));
        if (m > 86) col = lmix(HEX(0x000000), col, 86.f / m);   // at most 0.34: Pulse's darkest moment can match it exactly
        lset(x, y, col);
    });
    int n = (int)(W * H * (rain ? .0012f : .002f) * (.3f + 1.7f * c.str)) + 4;
    for (int i = 0; i < n; i++) {
        float fx0 = x0 + lrand() * W, fy0 = y0 - 10 + lrand() * (H + 10), big = lrand();
        float L = rain ? 34 + 30 * lrand() : 12 + 16 * lrand(), ph0 = lrand(), sw = lrand() * 6.28f;
        float slant = rain ? .28f : (v == 2 ? .55f : 0.f);
        float r = rain ? 0 : (v == 2 ? .5f : big > .85f ? 1.1f : .5f);
        for (float t = 0; t <= L; t += 1.f) {
            float y = fy0 + t, x = fx0 + t * slant + (rain ? 0 : 1.6f * sinf(t * .35f + sw));
            float ph = ph0 - t / L;                 // the crest runs down the track once per breath
            auto put = [&](int px, int py, float a) {
                if (px < x0 || px > x1 || py < y0 || py > y1) return;
                u32 o = labN_opaque(lget(px, py)); if ((lgetfx(px, py) & 255) == LABN_PULSE) return;   // tracks don't overwrite each other
                u32 flake = rain ? HEX(0xB8D0F0) : HEX(0xFFFFFF);
                lsetfx(px, py, lmix(labN_lowBase(o), flake, a * .04f), labN_pfx(ph));
            };
            put((int)x, (int)y, 1.f);
            if (r > 1.f) { put((int)x + 1, (int)y, .6f); put((int)x - 1, (int)y, .6f); }
        }
    }
}

static const LabTool LAB_TOOLS_N[] = {
    { "Candle Flame", "Click to light a candle: the flame flickers, sways and glows, with heat haze above it. It animates and loops seamlessly in Save GIF. Size = flame height.",
      "f6,9,4,7,w r6,9,4,7,k l8,7,8,9,k O8,5,2,o t8,0,6,5,10,5,o O8,6,1,y p8,4,z p12,2,s p4,3,s", LK_CLICK, 0.f, nullptr, labN_candleStep, nullptr, "Candle|Flame only|Colour flame", 40 },
    { "Star Field", "Drag a box: a night sky full of stars that twinkle, each on its own beat, the big ones flaring along their rays. It animates and loops seamlessly in Save GIF. Strength = how many stars.",
      "f0,0,16,16,n f0,10,16,6,b p3,3,w p12,2,w p6,12,z p14,9,w p1,8,u l9,5,13,5,z l11,3,11,7,z p11,5,w p4,6,a", LK_BOX, 0.f, nullptr, labN_starsStep, nullptr, "Night sky|Stars only|Coloured", 0 },
    { "Waving Flag", "Drag a box: it becomes a flag on a pole with folds of light rippling along it like cloth in the wind. It animates and loops seamlessly in Save GIF. Picture uses what's in the box; strength = how deep the ripple.",
      "f1,1,2,15,G l1,1,1,15,k f3,2,11,8,r f3,5,11,2,w Q3,2,6,3,9,2,13,3,k Q3,9,6,10,9,9,13,10,k l8,3,8,9,R", LK_BOX, 0.f, nullptr, labN_flagStep, nullptr, "Picture|Painted flag|No pole", 0 },
    { "Rippling Water", "Drag a box: water whose wavelets roll towards you, tight in the distance and wide up close, with glints. It animates and loops seamlessly in Save GIF. Reflection mirrors the picture above the box.",
      "f0,0,16,6,u f0,6,16,10,b l1,8,5,8,a l8,9,13,9,a l2,11,8,11,a l10,13,15,13,a l0,14,4,14,u p11,7,w", LK_BOX, 0.f, nullptr, labN_waterStep, nullptr, "Pond|Reflection|Over picture", 0 },
    { "Snowfall", "Drag a box: it turns dusky and snowflakes drift down through it, each along its own track (or rain slants down). It animates and loops seamlessly in Save GIF. Strength = how many.",
      "f0,0,16,16,n f0,13,16,3,w p3,2,w p9,1,w p13,4,w p6,6,w p11,8,w p2,9,w p8,11,w p14,11,w p5,12,a p12,1,a", LK_BOX, 0.f, nullptr, labN_snowStep, nullptr, "Snow|Rain|Blizzard|Night sky", 0 },
};

#pragma once
// Lab tools, set O: GIF CHARACTERS & OBJECTS. Little things that keep moving in the picture and loop seamlessly in
// "Save GIF": blinking eyes, a beating heart, a walking critter, a bubbling brew and a clock with a sweeping hand.
// None of them touch the shaders: each pixel gets a stock shader paint with a designed phase. Mostly Pulse (id 7),
// whose seed byte shifts when the pixel brightens (seed * 0.1 rad of a cycle that runs 3 times per loop), so a
// field of seeds makes the light travel: along a hand's angle, up a column of bubbles, between two leg poses...
// See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
#define LABO_PULSE 7u
#define LABO_HEARTBEAT 28u
#define LABO_FIRE 6u
// a Pulse pixel that lights up `lag` cycles later than lag 0 (one cycle = a third of the 4 s loop; seeds 0..62 = 2 pi)
static inline u32 labO_pulse(float lag) {
    float f = -lag; f -= floorf(f);
    u32 sd = (u32)lroundf(f * 62.83f); if (sd >= 63) sd = 0;
    return LABO_PULSE | sd << 16;
}
// a Pulse pixel's base colour so that its dim phase (base * 0.35) is `under` (as near as the channels allow): then the
// pixel vanishes into `under` when off and glows when on
static inline u32 labO_ghost(u32 under, u32 tint, float tintAmt) {
    auto ch = [](int v) { return lclampi((int)lroundf(v / 0.35f), 0, 255); };
    u32 b = lrgb(ch(CR(under)), ch(CG(under)), ch(CB(under)));
    return lmix(b, tint, tintAmt);
}
static inline u32 labO_darkTo(u32 c, int maxCh) {   // the colour scaled down so no channel is above maxCh
    int m = tmax(1, tmax((int)CR(c), tmax((int)CG(c), (int)CB(c))));
    if (m <= maxCh) return withA(c, 255);
    float k = (float)maxCh / m; return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k));
}
static inline bool labO_grey(u32 c) { float h, s, v; lhsv(c, h, s, v); return s < .18f || v < .12f; }
static inline u32 labO_or(u32 c, u32 fallback) { return labO_grey(c) ? fallback : withA(c, 255); }
static inline float labO_segDist(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax, dy = by - ay, L2 = dx * dx + dy * dy, t = L2 > 0 ? lclampf(((px - ax) * dx + (py - ay) * dy) / L2, 0, 1) : 0;
    float ex = px - ax - dx * t, ey = py - ay - dy * t; return sqrtf(ex * ex + ey * ey);
}
// a thick segment, pixel by pixel
template<class F> static void labO_seg(float ax, float ay, float bx, float by, float w, F f) {
    int x0 = (int)floorf(fminf(ax, bx) - w - 1), x1 = (int)ceilf(fmaxf(ax, bx) + w + 1), y0 = (int)floorf(fminf(ay, by) - w - 1), y1 = (int)ceilf(fmaxf(ay, by) + w + 1);
    lbox(x0, y0, x1, y1, [&](int x, int y) { if (labO_segDist(x + .5f, y + .5f, ax, ay, bx, by) <= w) f(x, y); });
}

// ------------------------------------------------------------ 1. Blinking Eyes ------------------------------------------------------------
// almond eyes whose lids sweep shut from top and bottom and open again, three blinks per loop. "Crowd" scatters many
// eyes that each blink at their own moment. Strength sets how far the lid travels (a lazy squint .. a full blink)
static void labO_eye(float cx, float cy, float a, u32 iris, float lagOff, float str, float look) {
    float b = a * .62f, th = tmax(1.f, a * .09f);
    float ir = b * .86f, pr = ir * .45f, ix = cx + look * a * .25f;
    float reach = .15f + .4f * str;   // the spread of lid timing from the edge to the middle line
    lbox((int)floorf(cx - a - th - 1), (int)floorf(cy - b - th - 1), (int)ceilf(cx + a + th + 1), (int)ceilf(cy + b + th + 1), [&](int x, int y) {
        float dx = x + .5f - cx, dy = y + .5f - cy, u = dx / a; if (fabsf(u) > 1.08f) return;
        float half = b * (1 - u * u);             // the lens: |dy| <= half
        float ad = fabsf(dy);
        if (ad > half + th || fabsf(u) > 1.f + th / a) return;
        if (ad > half - .01f || fabsf(u) >= 1.f) { lset(x, y, HEX(0x201410)); return; }   // the lid line
        float v = ad / tmax(half, .5f);           // 0 on the middle line .. 1 at the lid
        float lag = lagOff + reach * (1 - v);
        float ex = x + .5f - ix, ey = dy, er = sqrtf(ex * ex + ey * ey);
        if (er <= pr) { lset(x, y, HEX(0x080808)); return; }
        float gx = ex + ir * .32f, gy = ey + ir * .32f; if (gx * gx + gy * gy <= tmax(1.2f, ir * .18f) * tmax(1.2f, ir * .18f)) { lset(x, y, HEX(0xFFFFFF)); return; }
        if (er <= ir) { float rim = er / ir; lsetfx(x, y, lmix(iris, HEX(0x000000), rim > .82f ? .45f : 0.f), labO_pulse(lag)); return; }
        lsetfx(x, y, HEX(0xFFFFFF), labO_pulse(lag));
    });
    // a few lashes over the upper lid
    for (int k = -2; k <= 2; k++) {
        float u = k * .32f, lx = cx + u * a, ly = cy - b * (1 - u * u);
        float ang = -1.5708f + u * .9f, L = tmax(2.f, a * .22f);
        labO_seg(lx, ly, lx + cosf(ang) * L, ly + sinf(ang) * L, tmax(.5f, th * .5f), [&](int x, int y) { lset(x, y, HEX(0x201410)); });
    }
}
static void labO_eyesStep(LabCtx& c) {
    u32 iris = labO_or(c.c1, HEX(0x3A7BD5));
    float R = tmax(8.f, c.r);
    if (c.variant == 0) {   // a pair
        float a = R * .42f;
        labO_eye(c.x - R * .5f, c.y, a, iris, 0, c.str, .3f); labO_eye(c.x + R * .5f, c.y, a, iris, 0, c.str, .3f);
    } else if (c.variant == 1) {   // one big eye
        labO_eye(c.x, c.y, R * .9f, iris, 0, c.str, 0);
    } else {   // a crowd peering out, each blinking at its own time
        int n = 5 + (int)(R / 10); std::vector<float> px, py, pa;
        for (int i = 0; i < n * 8 && (int)px.size() < n; i++) {
            float ang = lrand() * 6.2832f, d = sqrtf(lrand()) * R * 1.3f, a = R * (.14f + lrand() * .12f);
            float x = c.x + cosf(ang) * d * 1.3f, y = c.y + sinf(ang) * d * .8f; bool ok = true;
            for (size_t j = 0; j < px.size(); j++) { float dx = x - px[j], dy = y - py[j]; if (fabsf(dx) < (a + pa[j]) * 1.15f && fabsf(dy) < (a + pa[j]) * .75f) { ok = false; break; } }
            if (!ok) continue; px.push_back(x); py.push_back(y); pa.push_back(a);
            float lag = lrand(), look = lrands() * .8f;
            labO_eye(x - a * 1.05f, y, a, iris, lag, c.str, look); labO_eye(x + a * 1.05f, y, a, iris, lag, c.str, look);
        }
    }
}

// ------------------------------------------------------------ 2. Beating Heart ------------------------------------------------------------
// a plump heart that thumps (lub-dub, once a second) with a glossy highlight. "Love waves" adds heart-shaped
// outlines around it that light up one after another, rippling outward with each beat
static inline float labO_heartF(float x, float y) {   // < 0 inside; x, y with the heart about 2.4 wide, y up
    float a = x * x + y * y - 1; return a * a * a - x * x * y * y * y;
}
static void labO_heartStep(LabCtx& c) {
    u32 base = c.variant == 2 ? withA(c.c1, 255) : HEX(0xE0203C);
    if (c.variant == 2 && labO_grey(c.c1)) base = HEX(0xE0203C);
    float R = tmax(6.f, c.r), sc = R / 1.25f;   // canvas px per heart unit
    bool waves = c.variant == 1;
    float ext = waves ? 1.9f : 1.08f;
    u32 rim = lmix(base, HEX(0x000000), .55f), glow = lmix(base, HEX(0xFFFFFF), .35f);
    float th = tmax(1.f, R * .06f) / sc;
    lbox((int)floorf(c.x - R * ext * 1.25f), (int)floorf(c.y - R * ext * 1.25f), (int)ceilf(c.x + R * ext * 1.25f), (int)ceilf(c.y + R * ext * 1.25f), [&](int x, int y) {
        float hx = (x + .5f - c.x) / sc, hy = -(y + .5f - c.y) / sc + .15f;
        float f = labO_heartF(hx, hy);
        if (f <= 0) {
            // inside: shaded body, highlight, rim
            float in = labO_heartF(hx * (1 + th * 1.4f), (hy - .1f) * (1 + th * 1.4f) + .1f);
            if (in > 0) { lset(x, y, rim); return; }
            float gx = hx + .55f, gy = hy - .55f; float g2 = gx * gx / .06f + gy * gy / .03f;
            if (g2 < 1) { lset(x, y, HEX(0xFFF4F4)); return; }
            float shade = lclampf(.5f - hx * .25f + hy * .3f, 0, 1);
            lsetfx(x, y, lmix(lmix(base, HEX(0x000000), .25f), lmix(base, HEX(0xFFFFFF), .15f), shade), LABO_HEARTBEAT);
            return;
        }
        if (!waves) return;
        // outlines at growing scales: find which ring this pixel is on
        for (int k = 1; k <= 4; k++) {
            float s = 1 + k * .2f, fk = labO_heartF(hx / s, (hy - .1f) / s + .1f);
            float s2 = s + .045f + th, fk2 = labO_heartF(hx / s2, (hy - .1f) / s2 + .1f);
            if (fk > 0 && fk2 <= 0) {
                u32 u = lsrc(x, y);
                u32 col = lmix(labO_ghost(u, glow, .0f), glow, .55f);
                lsetfx(x, y, col, labO_pulse(k * .16f)); return;
            }
        }
    });
}

// ------------------------------------------------------------ 3. Walker ------------------------------------------------------------
// a little side-on creature walking on the spot: its legs flick between two strides, so in the loop it trots
// endlessly. Variants: Beetle (six legs), Dog (four), Person (legs and swinging arms). Faces right with the left
// button, left with the right button
static void labO_walkerStep(LabCtx& c) {
    float R = tmax(10.f, c.r), dir = c.btn == 1 ? -1.f : 1.f;
    u32 body = labO_or(c.c1, c.variant == 0 ? HEX(0x2E8B3A) : c.variant == 1 ? HEX(0xB07030) : HEX(0x3060C0));
    u32 legC = lmix(body, HEX(0x000000), .7f);
    float lw = tmax(.8f, R * .06f);
    // two masks of leg pixels: stride A and stride B
    int bx0 = (int)floorf(c.x - R * 1.6f), by0 = (int)floorf(c.y - R * 1.6f), bw = (int)ceilf(R * 3.2f) + 2, bh = bw;
    std::vector<u8> m((size_t)bw * bh, 0);
    auto stroke = [&](float ax, float ay, float bx, float by, float w, u8 bit) {
        labO_seg(ax, ay, bx, by, w, [&](int x, int y) { int i = x - bx0, j = y - by0; if (i >= 0 && j >= 0 && i < bw && j < bh) m[(size_t)j * bw + i] |= bit; });
    };
    auto leg = [&](float hx, float hy, float len, float swing, bool knee, u8 bitA, u8 bitB) {   // hip at (hx, hy)
        for (int p = 0; p < 2; p++) {
            float s = p ? -swing : swing; u8 bit = p ? bitB : bitA;
            float fx = hx + dir * s * len, fy = hy + len * sqrtf(tmax(.2f, 1 - s * s));
            if (knee) { float kx = (hx + fx) / 2 + dir * len * .18f, ky = (hy + fy) / 2; stroke(hx, hy, kx, ky, lw, bit); stroke(kx, ky, fx, fy, lw, bit); }
            else stroke(hx, hy, fx, fy, lw, bit);
            stroke(fx, fy, fx + dir * len * .15f, fy, lw * .9f, bit);   // a foot
        }
    };
    float gy = c.y + R * .9f;   // the ground line the feet reach
    if (c.variant == 0) {   // beetle: domed shell, head, six legs in alternating tripods
        for (int k = 0; k < 3; k++) {
            float hx = c.x + dir * (k - 1) * R * .45f, hy = c.y + R * .15f;
            bool a = (k & 1) == 0;
            leg(hx, hy, gy - hy, .45f, true, a ? 1 : 2, a ? 2 : 1);
        }
    } else if (c.variant == 1) {   // dog: front and back pairs move opposite
        float hy = c.y + R * .1f;
        leg(c.x + dir * R * .55f, hy, gy - hy, .35f, false, 1, 2);
        leg(c.x - dir * R * .55f, hy, gy - hy, .35f, true, 2, 1);
        leg(c.x + dir * R * .4f, hy, gy - hy, .3f, false, 2, 1);
        leg(c.x - dir * R * .7f, hy, gy - hy, .3f, true, 1, 2);
    } else {   // person: legs from the hip, arms from the shoulder, swinging opposite
        float hipY = c.y + R * .05f;
        leg(c.x, hipY, gy - hipY, .42f, true, 1, 2);
        float sy = c.y - R * .6f, al = R * .62f;
        for (int p = 0; p < 2; p++) {
            float s = p ? .5f : -.5f; u8 bit = p ? 2 : 1;
            stroke(c.x, sy, c.x + dir * s * al, sy + al * .86f, lw * 1.1f, bit);
        }
    }
    // the legs: where both strides share a pixel it stays put; otherwise each stride lights in turn
    float lagA = 0, lagB = .5f;
    for (int j = 0; j < bh; j++) for (int i = 0; i < bw; i++) {
        u8 v = m[(size_t)j * bw + i]; if (!v) continue; int x = bx0 + i, y = by0 + j;
        if (v == 3) { lset(x, y, legC); continue; }
        u32 under = lsrc(x, y);
        // the off phase sinks towards what's underneath; the on phase is the dark leg colour pulled up
        u32 col = lmix(labO_ghost(under, legC, 0), legC, .35f);
        if (lluma(under) > 140) col = HEX(0x000000);   // on light ground: black legs that flick between grey and black
        lsetfx(x, y, col, labO_pulse(v == 1 ? lagA : lagB));
    }
    // the body over the legs' tops
    u32 hi = lmix(body, HEX(0xFFFFFF), .35f), lo = lmix(body, HEX(0x000000), .35f);
    auto blob = [&](float cx, float cy, float rx, float ry) {
        lbox((int)floorf(cx - rx - 1), (int)floorf(cy - ry - 1), (int)ceilf(cx + rx + 1), (int)ceilf(cy + ry + 1), [&](int x, int y) {
            float u = (x + .5f - cx) / rx, v = (y + .5f - cy) / ry, d = u * u + v * v; if (d > 1) return;
            lset(x, y, d > .8f ? lo : lmix(body, hi, lclampf(-(u * dir * .2f + v) * .8f, 0, 1)));
        });
    };
    float eyeX, eyeY, er = tmax(1.f, R * .07f);
    if (c.variant == 0) {
        blob(c.x, c.y, R * .85f, R * .55f); blob(c.x + dir * R * .95f, c.y + R * .05f, R * .3f, R * .28f);
        labO_seg(c.x, c.y - R * .5f, c.x, c.y + R * .1f, tmax(.5f, lw * .6f), [&](int x, int y) { lset(x, y, lo); });   // wing seam
        for (int s = -1; s <= 1; s += 2) labO_seg(c.x + dir * R * 1.1f, c.y - R * .15f, c.x + dir * R * 1.45f, c.y - R * (.5f + .12f * s), tmax(.5f, lw * .5f), [&](int x, int y) { lset(x, y, legC); });
        eyeX = c.x + dir * R * 1.05f; eyeY = c.y - R * .02f;
    } else if (c.variant == 1) {
        blob(c.x, c.y, R * .85f, R * .35f); blob(c.x + dir * R * .95f, c.y - R * .35f, R * .32f, R * .28f);
        blob(c.x + dir * R * 1.25f, c.y - R * .27f, R * .17f, R * .12f);   // snout
        blob(c.x + dir * R * .82f, c.y - R * .5f, R * .12f, R * .22f);    // ear
        labO_seg(c.x - dir * R * .8f, c.y - R * .1f, c.x - dir * R * 1.2f, c.y - R * .55f, lw * 1.2f, [&](int x, int y) { lset(x, y, body); });   // tail
        eyeX = c.x + dir * R * 1.05f; eyeY = c.y - R * .42f;
        ldisc(c.x + dir * R * 1.4f, c.y - R * .3f, tmax(1.f, R * .06f), [&](int x, int y, float) { lset(x, y, HEX(0x101010)); });   // nose
    } else {
        labO_seg(c.x, c.y - R * .65f, c.x, c.y + R * .1f, R * .2f, [&](int x, int y) { lset(x, y, body); });   // torso
        blob(c.x, c.y - R * 1.0f, R * .3f, R * .3f);
        eyeX = c.x + dir * R * .14f; eyeY = c.y - R * 1.04f;
    }
    ldisc(eyeX, eyeY, er + .5f, [&](int x, int y, float) { lset(x, y, HEX(0xFFFFFF)); });
    ldisc(eyeX + dir * er * .4f, eyeY, tmax(.6f, er * .6f), [&](int x, int y, float) { lset(x, y, HEX(0x000000)); });
}

// ------------------------------------------------------------ 4. Bubbling Brew ------------------------------------------------------------
// a cauldron of glowing brew over a crackling fire, bubbles rising from it and popping (or a glass of fizzy soda with
// streams of bubbles climbing). The bubbles rise by lighting up one after another; strength sets how many
// columns of them there are
static void labO_bubbleCol(float x0, float yBot, float yTop, float r0, float r1, float lag0, float wob, u32 liquidUnder, bool overLiquid, float gap = 2.6f) {
    float len = yBot - yTop; if (len < 2) return;
    int n = tmax(2, (int)(len / (r1 * gap + 1)));
    for (int k = 0; k < n; k++) {
        float f = (k + .5f) / n, cy = yBot - f * len, r = r0 + (r1 - r0) * f, cx = x0 + sinf(f * 7.f + lag0 * 6.28f) * wob;
        float lag = lag0 + f * .85f;   // higher bubbles light later: they rise
        ldisc(cx, cy, r + .5f, [&](int x, int y, float d) {
            u32 under = overLiquid ? liquidUnder : lsrc(x, y);
            u32 g = labO_ghost(under, HEX(0xFFFFFF), d > .7f ? .35f : .1f);
            if (d < .35f && x + .5f < cx && y + .5f < cy && r >= 2) g = lmix(g, HEX(0xFFFFFF), .6f);
            lsetfx(x, y, g, labO_pulse(lag));
        });
    }
}
static void labO_brewStep(LabCtx& c) {
    float R = tmax(12.f, c.r);
    int cols = 2 + (int)lroundf(c.str * 6);
    if (c.variant == 0) {   // cauldron
        u32 brew = labO_darkTo(labO_or(c.c1, HEX(0x40E050)), 85), pot = HEX(0x2A2A30), potHi = HEX(0x5A5A66);
        float cx = c.x, cy = c.y + R * .2f, rx = R * .8f, ry = R * .62f, rimY = cy - ry * .45f;
        // fire and logs under it
        lbox((int)(cx - rx * .7f), (int)(cy + ry * .55f), (int)(cx + rx * .7f), (int)(cy + ry + R * .35f), [&](int x, int y) {
            float u = (x + .5f - cx) / (rx * .7f), v = (y + .5f - (cy + ry * .55f)) / (ry * .45f + R * .35f);
            if (u * u * 1.2f + (1 - v) * (1 - v) * .6f < 1.f - v * .3f) lsetfx(x, y, HEX(0xFF9020), LABO_FIRE);
        });
        for (int s = -1; s <= 1; s += 2) labO_seg(cx - rx * .7f, cy + ry + R * .3f + s, cx + rx * .7f, cy + ry + R * .3f - s * R * .12f, tmax(1.f, R * .07f), [&](int x, int y) { lset(x, y, HEX(0x5A3418)); });
        // the pot: the bottom of an ellipse, a rim, two stubby legs
        lbox((int)(cx - rx - 2), (int)(rimY - 2), (int)(cx + rx + 2), (int)(cy + ry + 1), [&](int x, int y) {
            float u = (x + .5f - cx) / rx, v = (y + .5f - cy) / ry; if (u * u + v * v > 1 || y + .5f < rimY) return;
            lset(x, y, lmix(pot, potHi, lclampf(.6f - u * .9f - v * .3f, 0, 1) * .8f));
        });
        for (int s = -1; s <= 1; s += 2) labO_seg(cx + s * rx * .55f, cy + ry * .7f, cx + s * rx * .7f, cy + ry + R * .12f, tmax(1.f, R * .07f), [&](int x, int y) { lset(x, y, pot); });
        float lipRx = rx * .95f, lipRy = tmax(2.f, R * .14f);
        lbox((int)(cx - lipRx - 2), (int)(rimY - lipRy - 2), (int)(cx + lipRx + 2), (int)(rimY + lipRy + 2), [&](int x, int y) {
            float u = (x + .5f - cx) / lipRx, v = (y + .5f - rimY) / lipRy, d = u * u + v * v; if (d > 1.f) return;
            if (d > .62f) { lset(x, y, v < 0 ? potHi : pot); return; }
            // the brew's surface: churning glow
            float lag = lfbm(x * .15f, y * .3f, c.seed) * 2.f;
            lsetfx(x, y, labO_ghost(brew, HEX(0xFFFFFF), .15f), labO_pulse(lag));
        });
        // bubbles climbing out of it, fading as they go
        for (int k = 0; k < cols; k++) {
            float f = cols == 1 ? .5f : (float)k / (cols - 1), bx = cx + (f - .5f) * lipRx * 1.3f + lrands() * R * .05f;
            float top = rimY - R * (.6f + lrand() * .5f);
            labO_bubbleCol(bx, rimY - lipRy * .3f, top, tmax(1.f, R * .07f), tmax(1.5f, R * .11f), lrand(), R * .06f, 0, false);
        }
    } else {   // soda glass: a tall tumbler of fizzy drink with streams of bubbles from the bottom
        u32 drink = labO_darkTo(labO_or(c.c1, HEX(0x5A2A12)), 80), glass = HEX(0xBFD8E8);
        float w = R * .62f, top = c.y - R * 1.0f, bot = c.y + R * 1.0f, surf = top + R * .3f;
        auto halfW = [&](float y) { return w * (.85f + .15f * (y - top) / (bot - top)) ; };
        lbox((int)(c.x - w - 3), (int)top, (int)(c.x + w + 3), (int)(bot + 2), [&](int x, int y) {
            float hw = halfW(y + .5f), dx = x + .5f - c.x, ad = fabsf(dx);
            if (ad > hw + 1.2f) return;
            if (ad > hw - .5f || y + .5f > bot - tmax(1.5f, R * .08f)) { lset(x, y, glass); return; }   // walls and base
            if (y + .5f < surf) { if (dx < -hw * .55f && dx > -hw * .75f) lset(x, y, lmix(lsrc(x, y), HEX(0xFFFFFF), .5f)); return; }   // the empty part: a glint
            float g = lclampf(.75f + .25f * dx / hw, 0, 1);
            u32 col = lmix(drink, HEX(0x000000), (1 - g) * .4f);
            if (y + .5f < surf + tmax(1.5f, R * .07f)) { lsetfx(x, y, labO_ghost(col, HEX(0xF0E0C0), .4f), labO_pulse(lhash(x / 2, 0, c.seed))); return; }   // foam
            lset(x, y, col);
        });
        cols = 1 + (int)lroundf(c.str * 4);
        for (int k = 0; k < cols; k++) {
            float f = (k + .5f) / cols, bx = c.x + (f - .5f) * w * 1.4f + lrands() * w * .1f;
            labO_bubbleCol(bx, bot - R * .15f, surf + R * .06f, tmax(.6f, R * .03f), tmax(1.f, R * .06f), lrand(), R * .03f, drink, true, 6.f);
        }
        labO_seg(c.x + w * .3f, top - R * .35f, c.x + w * .05f, bot - R * .3f, tmax(1.f, R * .06f), [&](int x, int y) {   // a straw
            if (y + .5f < surf) lset(x, y, ((int)((x + y) / tmax(2.f, R * .12f)) & 1) ? HEX(0xF04050) : HEX(0xFFFFFF));
        });
    }
}

// ------------------------------------------------------------ 5. Ticking Clock ------------------------------------------------------------
// a clock whose minute hand sweeps round the dial as a glowing beam (three turns per loop) while a ring of
// second dots chases after it. Variants: Wall clock, Alarm clock (bells and legs), Pocket watch (a crown and chain)
static void labO_clockStep(LabCtx& c) {
    float R = tmax(10.f, c.r);
    u32 face = labO_darkTo(labO_or(c.c2, HEX(0x1A2240)), 60), rimC = labO_or(c.c1, c.variant == 2 ? HEX(0xD8B040) : HEX(0xC03030));
    if (lluma(face) < 6) face = HEX(0x141826);
    u32 rimHi = lmix(rimC, HEX(0xFFFFFF), .35f), rimLo = lmix(rimC, HEX(0x000000), .4f), tick = HEX(0xE8E8F0);
    float th = tmax(2.f, R * .12f), fr = R - th;
    // extras behind the dial
    if (c.variant == 1) {
        for (int s = -1; s <= 1; s += 2) {
            float bx = c.x + s * R * .72f, by = c.y - R * .78f;
            ldisc(bx, by, R * .32f, [&](int x, int y, float d) { if ((y + .5f) < by + R * .1f) lset(x, y, lmix(rimHi, rimLo, d)); });
            labO_seg(c.x + s * R * .5f, c.y + R * .75f, c.x + s * R * .78f, c.y + R * 1.1f, tmax(1.f, R * .07f), [&](int x, int y) { lset(x, y, rimLo); });
            // ring lines by the bells that flash in turn
            for (int k = 0; k < 2; k++) {
                float a0 = -1.5708f + s * (.9f + k * .35f), rr = R * (1.25f + k * .12f);
                labO_seg(c.x + cosf(a0) * rr, c.y + sinf(a0) * rr, c.x + cosf(a0) * (rr + R * .18f), c.y + sinf(a0) * (rr + R * .18f), tmax(.6f, R * .03f), [&](int x, int y) {
                    lsetfx(x, y, labO_ghost(lsrc(x, y), HEX(0xFFE040), .5f), labO_pulse(s > 0 ? 0.f : .5f)); });
            }
        }
        labO_seg(c.x - R * .2f, c.y - R * 1.08f, c.x + R * .2f, c.y - R * 1.08f, tmax(1.f, R * .06f), [&](int x, int y) { lset(x, y, rimLo); });
    } else if (c.variant == 2) {
        ldisc(c.x, c.y - R - R * .12f, R * .16f, [&](int x, int y, float) { lset(x, y, rimHi); });
        ldisc(c.x, c.y - R - R * .32f, R * .17f + .5f, [&](int x, int y, float d) { if (d > .6f) lset(x, y, rimLo); });
        for (int k = 0; k < 8; k++) {   // a chain trailing off
            float px = c.x + R * .2f + k * R * .13f, py = c.y - R * 1.45f - sinf(k * .5f) * R * .15f;
            ldisc(px, py, R * .06f + .5f, [&](int x, int y, float d) { if (d > .45f) lset(x, y, rimC); });
        }
    }
    // the dial
    lbox((int)floorf(c.x - R - 1), (int)floorf(c.y - R - 1), (int)ceilf(c.x + R + 1), (int)ceilf(c.y + R + 1), [&](int x, int y) {
        float dx = x + .5f - c.x, dy = y + .5f - c.y, d = sqrtf(dx * dx + dy * dy); if (d > R) return;
        if (d > fr) { lset(x, y, lmix(rimLo, rimHi, lclampf(.5f - (dx + dy) / (2.8f * R), 0, 1))); return; }
        float ang = atan2f(dx, -dy); if (ang < 0) ang += 6.2831853f; float af = ang / 6.2831853f;   // 0 at twelve, clockwise
        // hour ticks
        float hk = af * 12.f, hd = fabsf(hk - lroundf(hk)) * 6.2831853f / 12.f * d;
        if (d > fr * .78f && hd < tmax(.7f, R * .035f) * (((int)lroundf(hk) % 3) == 0 ? 1.6f : 1.f)) { lset(x, y, tick); return; }
        // the ring of second dots, chasing
        if (d > fr * .86f && d < fr * .97f) {
            float sk = af * 60.f, sd = fabsf(sk - lroundf(sk)) * 6.2831853f / 60.f * d;
            if (sd < tmax(.6f, R * .025f)) { lsetfx(x, y, labO_ghost(face, HEX(0x80FFD0), .3f), labO_pulse(lroundf(sk) / 60.f)); return; }
            lset(x, y, face); return;
        }
        // the sweeping beam: the light lingers behind the hand, so the lag runs round with the angle
        if (d < fr * .74f && d > tmax(1.5f, R * .08f)) {
            float spoke = af * 48.f, sd = fabsf(spoke - lroundf(spoke)) * 6.2831853f / 48.f * d;
            if (sd < .9f + d * .02f) { lsetfx(x, y, labO_ghost(face, HEX(0xFFF0A0), .25f), labO_pulse(lroundf(spoke) / 48.f)); return; }
        }
        lset(x, y, lmix(face, HEX(0x000000), d / fr * .35f));
    });
    // a fixed hour hand and the hub
    labO_seg(c.x, c.y, c.x + R * .38f * .8f, c.y - R * .38f * .6f, tmax(1.f, R * .05f), [&](int x, int y) { lset(x, y, tick); });
    ldisc(c.x, c.y, tmax(1.5f, R * .08f), [&](int x, int y, float) { lset(x, y, rimHi); });
}

static const LabTool LAB_TOOLS_O[] = {
    { "Blinking Eyes", "Click to place eyes that blink: the lids sweep shut and open three times per loop, so they keep blinking on screen and loop seamlessly in Save GIF. The iris is your colour; strength sets how far the lids close. Crowd: lots of eyes blinking out of step.",
      "E1,4,8,11,w e1,4,8,11,k O4,7,1,b p4,7,k E8,4,15,11,w e8,4,15,11,k O11,7,1,b p11,7,k l1,3,3,2,k l13,2,15,3,k l9,7,14,7,x",
      LK_CLICK, 0, nullptr, labO_eyesStep, nullptr, "Pair|One big eye|Crowd", 50 },
    { "Beating Heart", "Click to place a heart that beats (lub-dub, once a second): it keeps pulsing on screen and loops seamlessly in Save GIF. Love Waves adds heart outlines that ripple outward with each beat.",
      "O5,6,4,R O10,6,4,R t1,7,14,7,8,15,R p4,4,w p5,4,w p4,5,w l0,2,1,1,h l14,1,15,2,h",
      LK_CLICK, 0, nullptr, labO_heartStep, nullptr, "Red|Love waves|Your colour", 40 },
    { "Walker", "Click to place a little creature walking on the spot: its legs flick between two strides, so it trots forever on screen and in the loop of Save GIF. Left button faces right, right button faces left. Body in your colour.",
      "E3,3,12,10,e e3,3,12,10,E O13,7,2,e p13,6,k l5,10,3,14,k l8,10,8,14,g l10,10,12,14,k l12,4,15,1,k",
      LK_CLICK, 0, nullptr, labO_walkerStep, nullptr, "Beetle|Dog|Person", 40 },
    { "Bubbling Brew", "Click to place a cauldron of glowing brew over a fire, bubbles rising out of it (or a glass of fizzy soda): it keeps bubbling on screen and loops seamlessly in Save GIF. Your colour is the brew; strength sets how many bubble streams.",
      "o5,3,1,E o9,1,1,E o11,4,1,E f2,6,12,2,x E2,6,13,14,x f3,6,10,2,E t5,14,8,11,11,14,o",
      LK_CLICK, 0, nullptr, labO_brewStep, nullptr, "Cauldron|Soda glass", 60 },
    { "Ticking Clock", "Click to place a clock whose minute hand sweeps round as a glowing beam while a ring of second dots chases it: it keeps ticking on screen and loops seamlessly in Save GIF. Rim in your colour, face from your second colour.",
      "O8,8,7,R O8,8,5,n p8,4,w p12,8,w p8,12,w p4,8,w l8,8,8,5,z l8,8,11,10,z l8,8,10,6,y p8,8,w",
      LK_CLICK, 0, nullptr, labO_clockStep, nullptr, "Wall clock|Alarm clock|Pocket watch", 60 },
};

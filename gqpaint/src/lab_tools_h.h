#pragma once
// Lab tools, set H: art styles 21-30 from "Fifty unconventional art styles" (built from objects and displays: nails and
// thread, folded paper, seven-segment digits, steel pins...). See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static int labH_X0, labH_Y0, labH_X1, labH_Y1, labH_W, labH_H;   // the current box (inclusive, clipped to the canvas)
static bool labH_setBox(const LabCtx& c, int minSize = 4) {
    int x0 = (int)floorf(tmin(c.sx, c.x)), x1 = (int)floorf(tmax(c.sx, c.x)), y0 = (int)floorf(tmin(c.sy, c.y)), y1 = (int)floorf(tmax(c.sy, c.y));
    labH_X0 = tmax(0, x0); labH_Y0 = tmax(0, y0); labH_X1 = tmin(c.W - 1, x1); labH_Y1 = tmin(c.H - 1, y1);
    labH_W = labH_X1 - labH_X0 + 1; labH_H = labH_Y1 - labH_Y0 + 1;
    return labH_W >= minSize && labH_H >= minSize;
}
static inline bool labH_inB(int x, int y) { return x >= labH_X0 && y >= labH_Y0 && x <= labH_X1 && y <= labH_Y1; }
static inline float labH_lum(u32 c) { float a = CA(c) / 255.f; return (lluma(c) * a + 255.f * (1 - a)) / 255.f; }   // 0..1, over white
static inline float labH_smooth(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }

// the box's brightness as a float grid (box-local), optionally blurred
static std::vector<float> labH_g, labH_tmp;
static void labH_blur(std::vector<float>& g, int W, int H, int r) {
    if (r <= 0) return;
    labH_tmp.resize(g.size());
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < H; y++) {   // horizontal into tmp
            float s = 0; int n = 0; const float* row = &g[(size_t)y * W];
            for (int x = -r; x <= r; x++) { int xx = lclampi(x, 0, W - 1); s += row[xx]; n++; }
            for (int x = 0; x < W; x++) {
                labH_tmp[(size_t)y * W + x] = s / n;
                s += row[lclampi(x + r + 1, 0, W - 1)] - row[lclampi(x - r, 0, W - 1)];
            }
        }
        for (int x = 0; x < W; x++) {   // vertical back
            float s = 0; int n = 0;
            for (int y = -r; y <= r; y++) { s += labH_tmp[(size_t)lclampi(y, 0, H - 1) * W + x]; n++; }
            for (int y = 0; y < H; y++) {
                g[(size_t)y * W + x] = s / n;
                s += labH_tmp[(size_t)lclampi(y + r + 1, 0, H - 1) * W + x] - labH_tmp[(size_t)lclampi(y - r, 0, H - 1) * W + x];
            }
        }
    }
}
static void labH_lumGrid(int blur) {
    labH_g.resize((size_t)labH_W * labH_H);
    for (int y = 0; y < labH_H; y++) for (int x = 0; x < labH_W; x++) labH_g[(size_t)y * labH_W + x] = labH_lum(lsrc(labH_X0 + x, labH_Y0 + y));
    labH_blur(labH_g, labH_W, labH_H, blur);
}
static inline float labH_gAt(int x, int y) { return labH_g[(size_t)lclampi(y, 0, labH_H - 1) * labH_W + lclampi(x, 0, labH_W - 1)]; }
static float labH_gSample(float fx, float fy) {   // bilinear, box-local pixel coords (pixel centres at +0.5)
    fx -= .5f; fy -= .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float u = fx - x0, v = fy - y0;
    float a = labH_gAt(x0, y0), b = labH_gAt(x0 + 1, y0), c = labH_gAt(x0, y0 + 1), d = labH_gAt(x0 + 1, y0 + 1);
    return (a * (1 - u) + b * u) * (1 - v) + (c * (1 - u) + d * u) * v;
}
static float labH_gMean(float x0, float y0, float x1, float y1) {   // mean over a box-local rect (clamped)
    int a = lclampi((int)floorf(x0), 0, labH_W - 1), b = lclampi((int)ceilf(x1) - 1, a, labH_W - 1);
    int c = lclampi((int)floorf(y0), 0, labH_H - 1), d = lclampi((int)ceilf(y1) - 1, c, labH_H - 1);
    float s = 0; for (int y = c; y <= d; y++) for (int x = a; x <= b; x++) s += labH_g[(size_t)y * labH_W + x];
    return s / ((b - a + 1) * (d - c + 1));
}
// the 1st and 99th percentile-ish range of the grid, to stretch tone so every picture uses the whole scale
static void labH_gRange(float& lo, float& hi) {
    int hist[64] = { 0 }; size_t n = labH_g.size();
    for (size_t i = 0; i < n; i++) hist[lclampi((int)(labH_g[i] * 63.99f), 0, 63)]++;
    size_t cut = n / 100, acc = 0; int a = 0, b = 63;
    for (a = 0; a < 63; a++) { acc += hist[a]; if (acc > cut) break; }
    acc = 0; for (b = 63; b > 0; b--) { acc += hist[b]; if (acc > cut) break; }
    lo = a / 64.f; hi = (b + 1) / 64.f; if (hi - lo < 0.15f) { float m = (lo + hi) / 2; lo = m - .075f; hi = m + .075f; }
}
// a round-capped line clipped to the box: f(x, y, coverage, distance along the line)
template<class F> static void labH_capsule(float x0, float y0, float x1, float y1, float r, F f) {
    int bx0 = tmax(labH_X0, (int)floorf(tmin(x0, x1) - r - 1)), bx1 = tmin(labH_X1, (int)ceilf(tmax(x0, x1) + r + 1));
    int by0 = tmax(labH_Y0, (int)floorf(tmin(y0, y1) - r - 1)), by1 = tmin(labH_Y1, (int)ceilf(tmax(y0, y1) + r + 1));
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy, L = sqrtf(L2);
    for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
        float qx = x + .5f - x0, qy = y + .5f - y0, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
        float d = sqrtf(ex * ex + ey * ey); if (d > r + .5f) continue;
        f(x, y, tmin(1.f, r + .5f - d), t * L);
    }
}
// a filled disc clipped to the box: f(x, y, coverage, d / r)
template<class F> static void labH_dot(float cx, float cy, float r, F f) {
    ldisc(cx, cy, r + .5f, [&](int x, int y, float d) { if (!labH_inB(x, y)) return; f(x, y, tmin(1.f, (1.f - d) * (r + .5f)), d * (r + .5f) / tmax(r, .01f)); });
}
static inline float labH_boxScale() { return tmax(1.f, sqrtf(tmin(labH_W, labH_H) / 300.f)); }   // grow cells a little in big boxes
static inline u32 labH_shade(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }

// ================================================================ 21. Stereopsis ================================================================
// A random-dot autostereogram: each row repeats a strip of noise, and the repeat distance shortens where the picture
// is bright, so the subject floats up out of the dots when you cross / relax your eyes. Nothing else of it is drawn.
static u32 labH_stereoDot(int x, int y, int variant, const LabCtx& c) {
    float a = lhash(x, y, c.seed), b = lhash(x, y, c.seed + 7), d = lhash(x, y, c.seed + 13);
    if (variant == 1) return a < .5f ? c.c1 : c.c2;
    if (variant == 2) { int l = (int)(d * 255); return lrgb(l, l, l); }
    return lfromhsv(a * 360.f, .55f + .45f * b, .3f + .7f * d);
}
static void labH_stereoStep(LabCtx& c) {
    if (!labH_setBox(c, 24)) return;
    int W = labH_W, H = labH_H;
    labH_lumGrid(1);
    float lo, hi; labH_gRange(lo, hi);
    int P = lclampi((int)(W / 7.5f), 16, 130);                     // the strip width (eye separation on screen)
    float maxS = P * (.10f + .22f * c.str);                         // how far the nearest things pop out
    std::vector<u32> row(W);
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            float d = lclampf((labH_gAt(x, y) - lo) / (hi - lo), 0, 1);   // bright = near
            int sep = (int)lroundf(P - d * maxS);
            row[x] = x - sep < 0 ? labH_stereoDot(labH_X0 + x, labH_Y0 + y, c.variant, c) : row[x - sep];
        }
        for (int x = 0; x < W; x++) lset(labH_X0 + x, labH_Y0 + y, row[x]);
    }
    // the two fusion dots: cross your eyes until they become three
    float gy = labH_Y0 + tmin(8.f, H * .08f), gx = labH_X0 + W * .5f;
    for (int s = -1; s <= 1; s += 2) {
        labH_dot(gx + s * P * .5f, gy, 3.2f, [&](int x, int y, float a, float) { lblend(x, y, HEX(0xFFFFFF), a); });
        labH_dot(gx + s * P * .5f, gy, 2.f, [&](int x, int y, float a, float) { lblend(x, y, HEX(0x000000), a); });
    }
}

// ================================================================ 22. Chordwork ================================================================
// One unbroken thread wound round 180 nails: from the nail it's on, it always goes to the nail whose straight chord
// covers the most darkness still owed, then that darkness is paid off. It winds itself after you let go.
static const int labH_NAILS = 180;
static float labH_nx[labH_NAILS], labH_ny[labH_NAILS];
static std::vector<float> labH_res;                        // the darkness still owed, on a grid of at most 200 px
static int labH_rw, labH_rh, labH_cur, labH_done, labH_total, labH_prev1, labH_prev2;
static float labH_gs, labH_sub, labH_alpha, labH_gox, labH_goy;
static bool labH_chordOn = false;
static void labH_chordBegin(LabCtx&) { labH_chordOn = false; }
static void labH_chordSetup(LabCtx& c) {
    if (!labH_setBox(c, 20)) return;
    int W = labH_W, H = labH_H; bool circle = c.variant == 0;
    float cx = labH_X0 + W * .5f, cy = labH_Y0 + H * .5f, R = tmin(W, H) * .5f - 2.f;
    // paper
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) {
        if (circle) { float dx = x + .5f - cx, dy = y + .5f - cy; float d = sqrtf(dx * dx + dy * dy); if (d > R + 1.5f) return; lblend(x, y, c.c2, lclampf(R + 1.5f - d, 0, 1)); }
        else lset(x, y, c.c2);
    });
    // nails
    for (int i = 0; i < labH_NAILS; i++) {
        if (circle) { float a = i * 6.2831853f / labH_NAILS - 1.5707963f; labH_nx[i] = cx + cosf(a) * R; labH_ny[i] = cy + sinf(a) * R; }
        else {
            float per = 2.f * (W - 5 + H - 5), s = i * per / labH_NAILS, ax = labH_X0 + 2.5f, ay = labH_Y0 + 2.5f, bw = W - 5.f, bh = H - 5.f;
            if (s < bw) { labH_nx[i] = ax + s; labH_ny[i] = ay; }
            else if ((s -= bw) < bh) { labH_nx[i] = ax + bw; labH_ny[i] = ay + s; }
            else if ((s -= bh) < bw) { labH_nx[i] = ax + bw - s; labH_ny[i] = ay + bh; }
            else { s -= bw; labH_nx[i] = ax; labH_ny[i] = ay + bh - s; }
        }
    }
    // the darkness to cover, on a coarse grid
    labH_gs = tmax(1.f, tmax(W, H) / 200.f); labH_rw = (int)ceilf(W / labH_gs); labH_rh = (int)ceilf(H / labH_gs);
    labH_gox = (float)labH_X0; labH_goy = (float)labH_Y0;
    labH_lumGrid(0); float lo, hi; labH_gRange(lo, hi);
    labH_res.assign((size_t)labH_rw * labH_rh, 0.f); double sum = 0;
    for (int y = 0; y < labH_rh; y++) for (int x = 0; x < labH_rw; x++) {
        float px = (x + .5f) * labH_gs, py = (y + .5f) * labH_gs;
        if (circle) { float dx = labH_X0 + px - cx, dy = labH_Y0 + py - cy; if (dx * dx + dy * dy > R * R) continue; }
        float l = lclampf((labH_gMean(px - labH_gs * .5f, py - labH_gs * .5f, px + labH_gs * .5f, py + labH_gs * .5f) - lo) / (hi - lo), 0, 1);
        float dk = powf(1.f - l, 1.3f); labH_res[(size_t)y * labH_rw + x] = dk; sum += dk;
    }
    labH_total = (int)(300 + c.str * c.str * 4000 + c.str * 1700);   // 2000 at the middle, as the document says
    float avgLen = (circle ? R * 1.25f : (W + H) * .45f) / labH_gs;
    labH_sub = lclampf((float)(sum / (labH_total * tmax(1.f, avgLen))) * 1.6f, .03f, .6f);   // darkness one pass pays off, in grid units
    labH_alpha = lclampf(labH_sub * labH_gs * 1.15f, .04f, 1.f);                            // and the paint coverage of one thread
    labH_cur = 0; labH_done = 0; labH_prev1 = labH_prev2 = -1; labH_chordOn = true;
}
static float labH_chordScore(int a, int b) {
    float x0 = (labH_nx[a] - labH_gox) / labH_gs, y0 = (labH_ny[a] - labH_goy) / labH_gs, x1 = (labH_nx[b] - labH_gox) / labH_gs, y1 = (labH_ny[b] - labH_goy) / labH_gs;
    float dx = x1 - x0, dy = y1 - y0; int n = tmax(2, (int)(sqrtf(dx * dx + dy * dy))); float s = 0;
    for (int i = 0; i <= n; i++) {
        int x = (int)(x0 + dx * i / n), y = (int)(y0 + dy * i / n);
        if (x >= 0 && y >= 0 && x < labH_rw && y < labH_rh) s += labH_res[(size_t)y * labH_rw + x];
    }
    return s / (n + 1);
}
static void labH_chordPay(int a, int b) {
    float x0 = (labH_nx[a] - labH_gox) / labH_gs, y0 = (labH_ny[a] - labH_goy) / labH_gs, x1 = (labH_nx[b] - labH_gox) / labH_gs, y1 = (labH_ny[b] - labH_goy) / labH_gs;
    float dx = x1 - x0, dy = y1 - y0; int n = tmax(2, (int)(sqrtf(dx * dx + dy * dy))); int lx = -1, ly = -1;
    for (int i = 0; i <= n; i++) {
        int x = (int)(x0 + dx * i / n), y = (int)(y0 + dy * i / n); if (x == lx && y == ly) continue; lx = x; ly = y;
        if (x >= 0 && y >= 0 && x < labH_rw && y < labH_rh) { float& r = labH_res[(size_t)y * labH_rw + x]; r = tmax(0.f, r - labH_sub); }
    }
}
static void labH_thread(float x0, float y0, float x1, float y1, float a) {   // a hairline (Wu-style) of the user's paint
    float dx = x1 - x0, dy = y1 - y0; bool steep = fabsf(dy) > fabsf(dx);
    if (steep) { std::swap(x0, y0); std::swap(x1, y1); std::swap(dx, dy); }
    if (x0 > x1) { std::swap(x0, x1); std::swap(y0, y1); dx = -dx; dy = -dy; }
    float g = dx != 0 ? dy / dx : 0;
    for (int x = (int)lroundf(x0); x <= (int)lroundf(x1); x++) {
        float y = y0 + g * (x - x0) - .5f; int iy = (int)floorf(y); float f = y - iy;
        int ax = steep ? iy : x, ay = steep ? x : iy, bx = steep ? iy + 1 : x, by = steep ? x : iy + 1;
        if (labH_inB(ax, ay)) lpaint(ax, ay, a * (1 - f));
        if (labH_inB(bx, by)) lpaint(bx, by, a * f);
    }
}
static void labH_chordStep(LabCtx& c) {
    if (c.step == 0) { labH_chordSetup(c); return; }
    if (!labH_chordOn) { c.done = true; return; }
    int n = tmax(1, (int)ceilf(labH_total * tmax(c.dt, 1.f / 120) / 2.6f));
    for (int k = 0; k < n && labH_done < labH_total; k++, labH_done++) {
        int best = -1; float bs = -1;
        for (int j = 0; j < labH_NAILS; j++) {
            int gap = abs(j - labH_cur); gap = tmin(gap, labH_NAILS - gap);
            if (gap < 10 || j == labH_prev1 || j == labH_prev2) continue;
            float s = labH_chordScore(labH_cur, j) + lhash(j, labH_done, c.seed) * .002f; if (s > bs) { bs = s; best = j; }
        }
        if (best < 0) break;
        labH_chordPay(labH_cur, best);
        labH_thread(labH_nx[labH_cur], labH_ny[labH_cur], labH_nx[best], labH_ny[best], labH_alpha);
        labH_prev2 = labH_prev1; labH_prev1 = labH_cur; labH_cur = best;
    }
    if (labH_done >= labH_total) c.done = true;
}
static void labH_chordEnd(LabCtx&) {
    if (!labH_chordOn) return;
    labH_chordOn = false;
    for (int i = 0; i < labH_NAILS; i++) {   // the nails go on top of the thread
        labH_dot(labH_nx[i], labH_ny[i], 1.1f, [&](int x, int y, float a, float) { lblend(x, y, HEX(0x3A3A40), a); });
        if (labH_inB((int)labH_nx[i], (int)labH_ny[i] - 1)) lblend((int)labH_nx[i], (int)labH_ny[i] - 1, HEX(0xD8D8E0), .6f);
    }
    labH_res.clear(); labH_res.shrink_to_fit();
}

// ================================================================ 23. Barrier ================================================================
// A barrier-grid animation: five frames of the picture moving are cut into thin columns and interleaved; a grille of
// black bars with one gap in five slides across, and whichever frame lines up with the gaps is the one you see.
static std::vector<int> labH_barSrc;   // per box pixel: which snapshot pixel its column shows (-1 = paper)
static int labH_barCw, labH_barPhase; static float labH_barT; static bool labH_barOn = false;
static inline int labH_barFrame(int x) { return ((x - labH_X0) / labH_barCw) % 5; }
static void labH_barBegin(LabCtx&) { labH_barOn = false; }
static void labH_barShow(int x, int y, bool open, const LabCtx& c) {
    if (!open) { lset(x, y, HEX(0x000000)); return; }
    int s = labH_barSrc[(size_t)(y - labH_Y0) * labH_W + (x - labH_X0)];
    if (s < 0) lset(x, y, c.c2); else lcopy(x, y, s % g_doc.w, s / g_doc.w);
}
static void labH_barStep(LabCtx& c) {
    if (c.step == 0) {
        if (!labH_setBox(c, 12)) return;
        int W = labH_W, H = labH_H; float cx = labH_X0 + W * .5f, cy = labH_Y0 + H * .5f;
        labH_barCw = 1 + (int)lroundf(c.str * 4.f);
        labH_barSrc.assign((size_t)W * H, -1);
        for (int y = labH_Y0; y <= labH_Y1; y++) for (int x = labH_X0; x <= labH_X1; x++) {
            int k = labH_barFrame(x); float u = x + .5f, v = y + .5f, ph = k * 6.2831853f / 5.f;
            switch (c.variant) {
            case 0: u = labH_X0 + fmodf(u - labH_X0 - k * W / 5.f + W * 5, (float)W); break;                       // walk (loops)
            case 1: { float a = -k * 6.2831853f / 5.f, dx = u - cx, dy = v - cy; u = cx + dx * cosf(a) - dy * sinf(a); v = cy + dx * sinf(a) + dy * cosf(a); } break;   // spin
            case 2: u += sinf((v - labH_Y0) * 6.2831853f / tmax(16.f, H * .45f) + ph) * tmax(3.f, W * .05f); break;   // wave
            default: { float s = 1.f / (1.f + .16f * (.5f - .5f * cosf(ph))); u = cx + (u - cx) * s; v = cy + (v - cy) * s; } break;   // pulse
            }
            int sx = (int)floorf(u), sy = (int)floorf(v);
            if (labH_inB(sx, sy)) labH_barSrc[(size_t)(y - labH_Y0) * W + (x - labH_X0)] = sy * g_doc.w + sx;
        }
        labH_barPhase = 0; labH_barT = 0; labH_barOn = true;
        lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { labH_barShow(x, y, labH_barFrame(x) == 0, c); });
        return;
    }
    if (!labH_barOn) { c.done = true; return; }
    labH_barT += c.dt;
    int ph = (int)(labH_barT * 7.f) % 5;
    if (labH_barT > 3.95f) { ph = 0; c.done = true; }   // the grille comes to rest on the first frame
    if (ph == labH_barPhase) return;
    for (int x = labH_X0; x <= labH_X1; x++) {
        int k = labH_barFrame(x); if (k != ph && k != labH_barPhase) continue;
        for (int y = labH_Y0; y <= labH_Y1; y++) labH_barShow(x, y, k == ph, c);
    }
    labH_barPhase = ph;
}
static void labH_barEnd(LabCtx&) { labH_barOn = false; labH_barSrc.clear(); labH_barSrc.shrink_to_fit(); }

// ================================================================ 24. Chromatogram ================================================================
// Paper chromatography: the dark features are inked, then solvent soaks through and pulls the ink apart; yellow runs
// furthest, magenta less, cyan hardly moves, and a grey ghost stays on the spot.
static void labH_chromaStep(LabCtx& c) {
    if (!labH_setBox(c, 8)) return;
    int W = labH_W, H = labH_H; bool radial = c.variant == 1;
    labH_lumGrid(tmax(1, tmin(labH_W, labH_H) / 90)); float lo, hi; labH_gRange(lo, hi);
    for (auto& v : labH_g) v = labH_smooth(.42f, .82f, 1.f - lclampf((v - lo) / (hi - lo), 0, 1));   // the ink: dark features only
    float cx = W * .5f, cy = H * .5f;
    float run = (radial ? .55f : tmin(W, H) * .5f) * (.25f + 1.1f * c.str);
    const float reach[3] = { .30f, .62f, 1.f };   // cyan, magenta, yellow: how far each dye travels
    u32 paper = c.c2; if (labH_lum(paper) < .5f) paper = HEX(0xF4F1EA);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float px = x + .5f, py = y + .5f, dye[3];
        float wob = (lnoise(px * .07f, py * .03f, c.seed) - .5f);
        for (int d = 0; d < 3; d++) {
            float acc = 0, wsum = 0; const int N = 7;
            for (int i = 0; i < N; i++) {
                float u = (i + .5f) / N, w = .3f + u * u;                // a band that is strongest at its front
                float t = reach[d] * (.3f + .7f * u);                       // and the dye has left the spot behind
                float sx, sy;
                if (radial) { float k = 1.f / (1.f + run * t * 1.6f); sx = cx + (px - cx) * k + wob * 4.f * t; sy = cy + (py - cy) * k; }
                else { sx = px + wob * run * .35f * t; sy = py + run * t; }   // ink below has risen up to here
                acc += labH_gSample(sx, sy) * w; wsum += w;
            }
            dye[d] = lclampf(acc / wsum * (1.05f + .25f * d), 0, 1);
        }
        float spot = labH_gAt(x, y) * .22f;
        float fib = .96f + .04f * lnoise(px * .6f, py * .15f, c.seed + 3);
        int r = (int)(CR(paper) * (1 - .88f * dye[0]) * (1 - .12f * dye[1]) * (1 - spot) * fib);
        int g = (int)(CG(paper) * (1 - .15f * dye[0]) * (1 - .85f * dye[1]) * (1 - .1f * dye[2]) * (1 - spot) * fib);
        int b = (int)(CB(paper) * (1 - .05f * dye[0]) * (1 - .15f * dye[1]) * (1 - .9f * dye[2]) * (1 - spot) * fib);
        lset(labH_X0 + x, labH_Y0 + y, lrgb(r, g, b));
    }
    // the pencil start line (or centre ring) and the solvent front
    u32 pencil = HEX(0x707070);
    if (!radial) {
        float by = labH_Y1 - tmax(3.f, H * .06f);
        labH_capsule((float)labH_X0, by, (float)labH_X1 + 1, by, .2f, [&](int x, int y, float a, float) { lblend(x, y, pencil, a * .6f); });
        float fy = labH_Y0 + tmax(3.f, H * .05f);
        for (int x = labH_X0; x <= labH_X1; x++) {
            float yy = fy + lnoise(x * .05f, 0, c.seed + 9) * 3.f; int iy = (int)yy; float f = yy - iy;
            if (labH_inB(x, iy)) lblend(x, iy, HEX(0xA8B4C0), .45f * (1 - f));
            if (labH_inB(x, iy + 1)) lblend(x, iy + 1, HEX(0xA8B4C0), .45f * f);
        }
    } else {
        float R = tmin(W, H) * .48f;
        for (int i = 0; i < 720; i++) {
            float a = i * 6.2831853f / 720, rr = R + (lnoise(cosf(a) * 3 + 5, sinf(a) * 3 + 5, c.seed + 9) - .5f) * 6.f;
            int x = (int)(labH_X0 + cx + cosf(a) * rr), y = (int)(labH_Y0 + cy + sinf(a) * rr); if (labH_inB(x, y)) lblend(x, y, HEX(0xA8B4C0), .4f);
        }
        labH_dot(labH_X0 + cx, labH_Y0 + cy, 1.5f, [&](int x, int y, float a, float) { lblend(x, y, pencil, a * .7f); });
    }
}

// ================================================================ 25. Explodism ================================================================
// The subject is cut into regions of even tone, and each region is pulled away from the centre like the parts of an
// exploded assembly drawing, outlined, hatched by tone and numbered with callouts.
static std::vector<int> labH_lab;
static void labH_explodeStep(LabCtx& c) {
    if (!labH_setBox(c, 24)) return;
    int W = labH_W, H = labH_H; size_t N = (size_t)W * H; bool blue = c.variant == 0;
    labH_lumGrid(2); float lo, hi; labH_gRange(lo, hi);
    int levels = 3 + (int)lroundf(c.str * 4.f);
    std::vector<u8> q(N);
    for (size_t i = 0; i < N; i++) q[i] = (u8)lclampi((int)(lclampf((labH_g[i] - lo) / (hi - lo), 0, .999f) * levels), 0, levels - 1);
    // connected regions of equal tone
    labH_lab.assign(N, -1); std::vector<int> area, stack; int nreg = 0;
    for (size_t s = 0; s < N; s++) {
        if (labH_lab[s] >= 0) continue;
        int id = nreg++; area.push_back(0); stack.clear(); stack.push_back((int)s); labH_lab[s] = id;
        while (!stack.empty()) {
            int p = stack.back(); stack.pop_back(); area[id]++; int x = p % W, y = p / W;
            const int nb[4] = { x > 0 ? p - 1 : -1, x < W - 1 ? p + 1 : -1, y > 0 ? p - W : -1, y < H - 1 ? p + W : -1 };
            for (int k = 0; k < 4; k++) if (nb[k] >= 0 && labH_lab[nb[k]] < 0 && q[nb[k]] == q[s]) { labH_lab[nb[k]] = id; stack.push_back(nb[k]); }
        }
    }
    // keep the big parts (ranked by size); the crumbs join a neighbour
    std::vector<int> order(nreg); for (int i = 0; i < nreg; i++) order[i] = i;
    std::sort(order.begin(), order.end(), [&](int a, int b) { return area[a] > area[b]; });
    int minA = tmax(16, (int)(N / 500)), keep = 0; std::vector<int> rank(nreg, -1);
    for (int i = 0; i < nreg && keep < 36; i++) if (area[order[i]] >= minA || i == 0) rank[order[i]] = keep++;
    for (size_t i = 0; i < N; i++) labH_lab[i] = rank[labH_lab[i]];
    std::vector<int> nxt;
    for (int pass = 0; pass < 200; pass++) {
        bool any = false; nxt = labH_lab;
        for (size_t p = 0; p < N; p++) {
            if (labH_lab[p] >= 0) continue;
            any = true; int x = (int)(p % W), y = (int)(p / W);
            if (x > 0 && labH_lab[p - 1] >= 0) nxt[p] = labH_lab[p - 1]; else if (x < W - 1 && labH_lab[p + 1] >= 0) nxt[p] = labH_lab[p + 1];
            else if (y > 0 && labH_lab[p - W] >= 0) nxt[p] = labH_lab[p - W]; else if (y < H - 1 && labH_lab[p + W] >= 0) nxt[p] = labH_lab[p + W];
        }
        labH_lab.swap(nxt); if (!any) break;
    }
    for (auto& v : labH_lab) if (v < 0) v = 0;
    // centroids, tones and the explosion (label = rank, 0 is the biggest)
    std::vector<double> sx(keep, 0), sy(keep, 0), sl(keep, 0); std::vector<int> cnt(keep, 0), bx0(keep, W), by0(keep, H), bx1(keep, -1), by1(keep, -1);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        int l = labH_lab[(size_t)y * W + x]; sx[l] += x; sy[l] += y; sl[l] += q[(size_t)y * W + x]; cnt[l]++;
        bx0[l] = tmin(bx0[l], x); by0[l] = tmin(by0[l], y); bx1[l] = tmax(bx1[l], x); by1[l] = tmax(by1[l], y);
    }
    float cx = W * .5f, cy = H * .5f, sc = .56f, ex = .42f;
    std::vector<float> ox(keep), oy(keep), tone(keep);
    for (int l = 0; l < keep; l++) {
        float mx = cnt[l] ? (float)(sx[l] / cnt[l]) : cx, my = cnt[l] ? (float)(sy[l] / cnt[l]) : cy;
        ox[l] = (mx - cx) * ex; oy[l] = (my - cy) * ex; tone[l] = cnt[l] ? (float)(sl[l] / cnt[l]) / tmax(1, levels - 1) : .5f;
    }
    // the biggest part, if it touches three sides of the box, is the background: it isn't a part at all
    bool bgSkip = keep > 1 && cnt[0] > (int)(N / 5) && (bx0[0] == 0) + (by0[0] == 0) + (bx1[0] == W - 1) + (by1[0] == H - 1) >= 3;
    int U = tmax(1, (int)lroundf(tmin(W, H) / 260.f));   // line / label scale for big boxes
    u32 bg = blue ? HEX(0x163C8C) : c.c2, grid = blue ? HEX(0x2A55AA) : lmix(c.c2, c.c1, .1f);
    u32 line = blue ? HEX(0xF4F8FF) : c.c1, callout = blue ? HEX(0xFFD84A) : c.c1;
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { int gx = x - labH_X0, gy = y - labH_Y0; lset(x, y, (gx % (12 * U) < U || gy % (12 * U) < U) ? grid : bg); });
    auto ink = [&](int x, int y, float a, u32 col) { if (!labH_inB(x, y)) return; if (blue) lblend(x, y, col, a); else lpaint(x, y, a); };
    // dashed assembly lines from where each part sat to where it flew
    for (int l = bgSkip ? 1 : 0; l < keep; l++) {
        if (!cnt[l] || cnt[l] < (int)(N / 60) || (fabsf(ox[l]) + fabsf(oy[l])) < 4) continue;
        float mx = (float)(sx[l] / cnt[l]), my = (float)(sy[l] / cnt[l]);
        float ax = labH_X0 + cx + (mx - cx) * sc, ay = labH_Y0 + cy + (my - cy) * sc;
        labH_capsule(ax, ay, ax + ox[l], ay + oy[l], .1f + (U - 1) * .5f, [&](int x, int y, float a, float d) { if (fmodf(d, 6.f * U) < 3.f * U) ink(x, y, a * .7f, line); });
    }
    // the parts, biggest first
    for (int l = bgSkip ? 1 : 0; l < keep; l++) {
        if (!cnt[l]) continue;
        int dx0 = (int)floorf(labH_X0 + cx + (bx0[l] - cx) * sc + ox[l]) - 1, dx1 = (int)ceilf(labH_X0 + cx + (bx1[l] + 1 - cx) * sc + ox[l]) + 1;
        int dy0 = (int)floorf(labH_Y0 + cy + (by0[l] - cy) * sc + oy[l]) - 1, dy1 = (int)ceilf(labH_Y0 + cy + (by1[l] + 1 - cy) * sc + oy[l]) + 1;
        int period = (2 + (int)(tone[l] * 6.f)) * U;   // darker parts get denser hatching
        float step = U / sc;
        for (int y = tmax(labH_Y0, dy0); y <= tmin(labH_Y1, dy1); y++) for (int x = tmax(labH_X0, dx0); x <= tmin(labH_X1, dx1); x++) {
            float u = cx + (x + .5f - labH_X0 - ox[l] - cx) / sc, v = cy + (y + .5f - labH_Y0 - oy[l] - cy) / sc;
            int iu = (int)floorf(u), iv = (int)floorf(v); if (iu < 0 || iv < 0 || iu >= W || iv >= H || labH_lab[(size_t)iv * W + iu] != l) continue;
            bool edge = false;
            for (int k = 0; k < 4 && !edge; k++) {
                int nu = (int)floorf(u + (k == 0 ? step : k == 1 ? -step : 0)), nv = (int)floorf(v + (k == 2 ? step : k == 3 ? -step : 0));
                edge = nu < 0 || nv < 0 || nu >= W || nv >= H || labH_lab[(size_t)nv * W + nu] != l;
            }
            if (blue) lset(x, y, lmix(HEX(0x1E4CA8), HEX(0x3274D8), tone[l]));
            else lset(x, y, c.c2);
            if (edge) ink(x, y, 1.f, line);
            else if (tone[l] < .93f && (x + y) % period < U) ink(x, y, blue ? .55f : .6f, line);
        }
    }
    // numbered callouts for the bigger parts
    int num = 0; std::vector<float> placed;
    for (int l = bgSkip ? 1 : 0; l < keep && num < 20; l++) {
        if (cnt[l] < (int)(N / 400) + 10) continue;
        float mx = (float)(sx[l] / cnt[l]), my = (float)(sy[l] / cnt[l]);
        float bd = 1e9f, px = mx, py = my;   // the part's own pixel nearest its centroid
        for (int y = by0[l]; y <= by1[l]; y += 2) for (int x = bx0[l]; x <= bx1[l]; x += 2) if (labH_lab[(size_t)y * W + x] == l) {
            float d = (x - mx) * (x - mx) + (y - my) * (y - my); if (d < bd) { bd = d; px = (float)x; py = (float)y; }
        }
        float ax = labH_X0 + cx + (px + .5f - cx) * sc + ox[l], ay = labH_Y0 + cy + (py + .5f - cy) * sc + oy[l];
        float dx = ax - (labH_X0 + cx), dy = ay - (labH_Y0 + cy), dl = sqrtf(dx * dx + dy * dy);
        if (dl < 1) { dx = 1; dy = -1; dl = 1.414f; }
        float L = (12.f + (num % 3) * 5.f) * U, tx = lclampf(ax + dx / dl * L, labH_X0 + 7.f * U, labH_X1 - 7.f * U), ty = lclampf(ay + dy / dl * L, labH_Y0 + 7.f * U, labH_Y1 - 7.f * U);
        bool clash = false;   // one callout per spot: skip it rather than pile numbers on top of each other
        for (size_t k = 0; k + 1 < placed.size(); k += 2) if (fabsf(placed[k] - tx) < 13 * U && fabsf(placed[k + 1] - ty) < 13 * U) clash = true;
        if (clash) continue;
        placed.push_back(tx); placed.push_back(ty);
        num++; char buf[16]; snprintf(buf, sizeof buf, "%d", num); float tw = (num >= 10 ? 7.f : 3.f) * U, R = (num >= 10 ? 6.f : 5.f) * U;
        float lx = tx - ax, ly = ty - ay, ll = sqrtf(lx * lx + ly * ly);
        if (ll > R) labH_capsule(ax, ay, tx - lx / ll * R, ty - ly / ll * R, .15f + (U - 1) * .5f, [&](int x, int y, float a, float) { ink(x, y, a, callout); });
        labH_dot(ax, ay, .9f * U, [&](int x, int y, float a, float) { ink(x, y, a, callout); });
        labH_dot(tx, ty, R, [&](int x, int y, float a, float) { lblend(x, y, bg, a); });
        labH_dot(tx, ty, R, [&](int x, int y, float a, float d) { float e = (1.f - d) * R; if (e < U) ink(x, y, a * tmin(1.f, U - e + .3f), callout); });
        ltext(floorf(tx - tw / 2 + .5f), floorf(ty - 2.5f * U), (float)U, buf, [&](int x, int y) { ink(x, y, 1.f, callout); });
    }
    labH_lab.clear(); labH_lab.shrink_to_fit();
}

// ================================================================ 26. Crease Pattern ================================================================
// Only the fold lines of an origami crease pattern on a lattice: where the picture has an edge the fold follows it
// (mountain if the bright side is on the left, valley if not), dark areas collapse into pleats, the rest is precrease.
static void labH_creaseStep(LabCtx& c) {
    if (!labH_setBox(c, 16)) return;
    float s = (6.f + c.str * 22.f) * labH_boxScale();
    labH_lumGrid(tmax(1, (int)(s * .2f))); float lo, hi; labH_gRange(lo, hi);
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { lset(x, y, c.c2); });
    u32 red = HEX(0xD8261E), blu = HEX(0x1F55D6), pre = lmix(c.c2, HEX(0x808080), .55f);
    auto tone = [&](float x, float y) { return lclampf((labH_gSample(x - labH_X0, y - labH_Y0) - lo) / (hi - lo), 0, 1); };
    auto edgeLine = [&](float x0, float y0, float x1, float y1, int dir) {
        float mx = (x0 + x1) * .5f, my = (y0 + y1) * .5f, dx = x1 - x0, dy = y1 - y0, l = sqrtf(dx * dx + dy * dy), nx = -dy / l, ny = dx / l, o = s * .32f;
        float a = tone(mx + nx * o, my + ny * o), b = tone(mx - nx * o, my - ny * o), dk = 1.f - tone(mx, my);
        float h = lhash((int)(mx * 7), (int)(my * 7), c.seed + dir);
        int kind = 0;                                                          // 0 precrease, 1 mountain, 2 valley
        if (fabsf(a - b) > .16f) kind = a > b ? 1 : 2;
        else if (h < (dk - .45f) * 2.2f) kind = ((dir + (int)(h * 97)) & 1) ? 1 : 2;
        if (kind == 0) { labH_capsule(x0, y0, x1, y1, 0.f, [&](int x, int y, float cv, float) { lblend(x, y, pre, cv * .55f); }); return; }
        float sh = .08f * l;   // creases stop just short of the vertex, like a drawn diagram
        float ax = x0 + dx / l * sh, ay = y0 + dy / l * sh, bx = x1 - dx / l * sh, by = y1 - dy / l * sh;
        if (kind == 1) labH_capsule(ax, ay, bx, by, .55f, [&](int x, int y, float cv, float) { lblend(x, y, red, cv); });
        else labH_capsule(ax, ay, bx, by, .5f, [&](int x, int y, float cv, float d) { if (fmodf(d, 4.5f) < 2.6f) lblend(x, y, blu, cv); });
    };
    if (c.variant == 0) {   // triangle lattice
        float h = s * .8660254f; int rows = (int)(labH_H / h) + 2, cols = (int)(labH_W / s) + 3;
        for (int j = -1; j <= rows; j++) for (int i = -2; i <= cols; i++) {
            float x = labH_X0 + (i + ((j & 1) ? .5f : 0.f)) * s, y = labH_Y0 + j * h;
            edgeLine(x, y, x + s, y, 0); edgeLine(x, y, x + s * .5f, y + h, 1); edgeLine(x, y, x - s * .5f, y + h, 2);
        }
    } else {                // square lattice, diagonals alternating (a box-pleat grid)
        int rows = (int)(labH_H / s) + 2, cols = (int)(labH_W / s) + 2;
        for (int j = -1; j <= rows; j++) for (int i = -1; i <= cols; i++) {
            float x = labH_X0 + i * s, y = labH_Y0 + j * s;
            edgeLine(x, y, x + s, y, 0); edgeLine(x, y, x, y + s, 1);
            if ((i + j) & 1) edgeLine(x, y, x + s, y + s, 2); else edgeLine(x + s, y, x, y + s, 3);
        }
    }
    // the edge of the sheet
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { if (x == labH_X0 || y == labH_Y0 || x == labH_X1 || y == labH_Y1) lset(x, y, HEX(0x000000)); });
}

// ================================================================ 27. Kinesis ================================================================
// Motion-only vision: under the brush you see only what changed between "the last frame" and now, where the last
// frame is the picture shifted back along your stroke. Edges across your path light up; still, flat things go black.
static float labH_kvx, labH_kvy;
static void labH_kinBegin(LabCtx&) { labH_kvx = 0; labH_kvy = 0; }
static void labH_kinStep(LabCtx& c) {
    float mx = c.x - c.px, my = c.y - c.py, ml = sqrtf(mx * mx + my * my);
    if (ml > .01f) { labH_kvx = labH_kvx * .7f + mx / ml * .3f; labH_kvy = labH_kvy * .7f + my / ml * .3f; }
    float vl = sqrtf(labH_kvx * labH_kvx + labH_kvy * labH_kvy), vx = vl > .01f ? labH_kvx / vl : 1.f, vy = vl > .01f ? labH_kvy / vl : 0.f;
    float off = 2.f + c.str * 14.f, ox = vx * off, oy = vy * off, gain = 4.5f;
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        float edge = lclampf((1.f - d) * 5.f, 0, 1);
        u32 a = lsrc(x, y), b = lsample(x + .5f - ox, y + .5f - oy);
        float dr = ((int)CR(a) - (int)CR(b)) / 255.f, dg = ((int)CG(a) - (int)CG(b)) / 255.f, db = ((int)CB(a) - (int)CB(b)) / 255.f;
        float dl = (dr * .3f + dg * .59f + db * .11f);
        u32 out;
        if (c.variant == 0) {          // glow: the changed colour itself, bright on black
            out = lrgb((int)(fabsf(dr) * gain * 255), (int)(fabsf(dg) * gain * 255), (int)(fabsf(db) * gain * 255));
        } else if (c.variant == 1) {   // two-tone: got brighter = amber, got darker = cyan
            float m = lclampf(fabsf(dl) * gain + sqrtf(dr * dr + dg * dg + db * db) * .8f, 0, 1.4f);
            out = dl >= 0 ? lrgb((int)(255 * m), (int)(170 * m), (int)(40 * m)) : lrgb((int)(40 * m), (int)(190 * m), (int)(255 * m));
        } else {                       // ink: your paint where it moved
            lblend(x, y, HEX(0x000000), edge);
            float m = lclampf((fabsf(dr) + fabsf(dg) + fabsf(db)) * gain * .5f, 0, 1);
            lpaint(x, y, m * edge); return;
        }
        lblend(x, y, out, edge);
    });
}

// ================================================================ 28. Wordweight Type ================================================================
// A sentence repeated row after row fills the box; nothing changes but how heavy each letter's strokes are, hairline
// where the picture is light and swollen black where it's dark.
static const char* labH_SENTENCES[4] = {
    "THIS PICTURE IS MADE OF THE WORDS THIS PICTURE IS MADE OF. ",
    "HEAVY WORDS FOR DARK THINGS. LIGHT WORDS FOR LIGHT ONES. ",
    "A MOUNTAIN BUILT FROM THE WORD MOUNTAIN. ",
    "LOREM IPSUM DOLOR SIT AMET CONSECTETUR ADIPISCING ELIT. " };
static std::vector<float> labH_cov;
static void labH_covRect(float x0, float y0, float x1, float y1) {   // max-accumulate the exact pixel coverage of a rect (box-local)
    int ix0 = tmax(0, (int)floorf(x0)), ix1 = tmin(labH_W - 1, (int)ceilf(x1) - 1), iy0 = tmax(0, (int)floorf(y0)), iy1 = tmin(labH_H - 1, (int)ceilf(y1) - 1);
    for (int y = iy0; y <= iy1; y++) {
        float cy = tmin(y + 1.f, y1) - tmax((float)y, y0); if (cy <= 0) continue;
        for (int x = ix0; x <= ix1; x++) {
            float cx = tmin(x + 1.f, x1) - tmax((float)x, x0); if (cx <= 0) continue;
            float& v = labH_cov[(size_t)y * labH_W + x]; v = tmax(v, cx * cy);
        }
    }
}
static void labH_wordStep(LabCtx& c) {
    if (!labH_setBox(c, 8)) return;
    int W = labH_W, H = labH_H; float p = (1.2f + 3.6f * c.str) * labH_boxScale();   // one font cell, px
    labH_lumGrid(0); float lo, hi; labH_gRange(lo, hi);
    labH_cov.assign((size_t)W * H, 0.f);
    const char* S = labH_SENTENCES[c.variant & 3]; int SL = (int)strlen(S), si = 0;
    float rowH = 6.f * p, adv = 4.f * p;
    for (float ty = p * .5f; ty + 4 * p <= H; ty += rowH) {
        for (float tx = p * .5f - (int)(ty / rowH) % 3 * p; tx < W; tx += adv) {
            char ch = S[si % SL]; si++;
            int rows[5]; if (ch == ' ' || !lglyph(ch, rows)) continue;
            for (int r = 0; r < 5; r++) for (int k = 0; k < 3; k++) {
                if (!(rows[r] >> (2 - k) & 1)) continue;
                float cx = tx + (k + .5f) * p, cy = ty + (r + .5f) * p;
                float l = lclampf((labH_gMean(cx - p * .7f, cy - p * .7f, cx + p * .7f, cy + p * .7f) - lo) / (hi - lo), 0, 1);
                float t = p * (.16f + 1.12f * powf(1.f - l, 1.1f)), h = t * .5f;   // the stroke weight is the tone
                labH_covRect(cx - h, cy - h, cx + h, cy + h);
                if (k < 2 && (rows[r] >> (1 - k) & 1)) labH_covRect(cx, cy - h, cx + p, cy + h);       // join to the right
                if (r < 4 && (rows[r + 1] >> (2 - k) & 1)) labH_covRect(cx - h, cy, cx + h, cy + p);   // and down
            }
        }
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        lset(labH_X0 + x, labH_Y0 + y, c.c2);
        float v = labH_cov[(size_t)y * W + x]; if (v > 0) lpaint(labH_X0 + x, labH_Y0 + y, lclampf(v, 0, 1));
    }
    labH_cov.clear(); labH_cov.shrink_to_fit();
}

// ================================================================ 29. Segmentism ================================================================
// A wall of seven-segment digits; each digit is picked by how many segments it lights (1 lights two, 7 three, 4 four,
// 2 3 5 five, 0 6 9 six, 8 all seven), so tone becomes numbers. Unlit segments ghost faintly like a real display.
static const u8 labH_SEG[10] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F };
static const char* labH_BYCOUNT[8] = { "", "", "1", "7", "4", "235", "069", "8" };
static void labH_segStep(LabCtx& c) {
    if (!labH_setBox(c, 8)) return;
    int W = labH_W, H = labH_H; int v = c.variant;
    float cw = (5.f + c.str * 16.f) * labH_boxScale(), ch = cw * 1.65f;
    labH_lumGrid(0); float lo, hi; labH_gRange(lo, hi);
    u32 bg, on, ghost;
    switch (v) {
    case 0: bg = HEX(0x120404); on = HEX(0xFF2A1A); ghost = HEX(0x2E0B08); break;       // LED
    case 1: bg = HEX(0x9AA88C); on = HEX(0x1C2218); ghost = HEX(0x8E9C81); break;       // LCD
    case 2: bg = HEX(0x050A0A); on = HEX(0x5CFFD8); ghost = HEX(0x0E2622); break;       // VFD
    default: bg = c.c2; on = c.c1; ghost = lmix(c.c2, c.c1, .07f); break;               // your paint
    }
    bool litIsDark = v == 1 || v == 3;
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { lset(x, y, bg); });
    int cols = tmax(1, (int)(W / cw)), rows = tmax(1, (int)(H / ch));
    float mx = (W - cols * cw) * .5f, my = (H - rows * ch) * .5f;
    float th = tmax(.35f, cw * .075f);
    const float SX[7][4] = { { 0, 0, 1, 0 }, { 1, 0, 1, .5f }, { 1, .5f, 1, 1 }, { 0, 1, 1, 1 }, { 0, .5f, 0, 1 }, { 0, 0, 0, .5f }, { 0, .5f, 1, .5f } };
    for (int j = 0; j < rows; j++) for (int i = 0; i < cols; i++) {
        float x0 = mx + i * cw, y0 = my + j * ch;
        float t = lclampf((labH_gMean(x0, y0, x0 + cw, y0 + ch) - lo) / (hi - lo), 0, 1); if (litIsDark) t = 1 - t;
        int n = lclampi((int)(t * 7.f), 0, 6), count = n == 0 ? 0 : n + 1;   // 0, or 2..7 segments
        u8 mask = 0;
        if (count) { const char* d = labH_BYCOUNT[count]; int k = (int)strlen(d); mask = labH_SEG[d[(int)(lhash(i, j, c.seed) * k) % k] - '0']; }
        float px = labH_X0 + x0 + cw * .2f, py = labH_Y0 + y0 + ch * .12f, dw = cw * .58f, dh = ch * .74f, sl = .14f;
        for (int s = 0; s < 7; s++) {
            float u0 = SX[s][0], v0 = SX[s][1], u1 = SX[s][2], v1 = SX[s][3], gu = (u1 - u0) * .16f, gv = (v1 - v0) * .16f;
            u0 += gu; u1 -= gu; v0 += gv; v1 -= gv;
            float ax = px + u0 * dw + (1 - v0) * dh * sl, ay = py + v0 * dh, bx = px + u1 * dw + (1 - v1) * dh * sl, by = py + v1 * dh;
            bool lit = mask >> s & 1;
            if (!lit) { labH_capsule(ax, ay, bx, by, th, [&](int x, int y, float a, float) { lblend(x, y, ghost, a); }); continue; }
            if (v == 3) labH_capsule(ax, ay, bx, by, th, [&](int x, int y, float a, float) { lpaint(x, y, a); });
            else {
                if (v != 1) labH_capsule(ax, ay, bx, by, th * 2.4f + .8f, [&](int x, int y, float a, float) { lblend(x, y, on, a * .16f); });   // glow
                labH_capsule(ax, ay, bx, by, th, [&](int x, int y, float a, float) { lblend(x, y, on, a); });
            }
        }
    }
}

// ================================================================ 30. Pinscreen ================================================================
// A pinscreen: a honeycomb of steel pins, each pushed out of the board as far as the picture is bright. Nothing is
// drawn but the pins: their round heads catch the light and each casts a shadow as long as it sticks out.
static void labH_pinStep(LabCtx& c) {
    if (!labH_setBox(c, 8)) return;
    int W = labH_W, H = labH_H; float s = (4.f + c.str * 12.f) * labH_boxScale(), rowH = s * .8660254f;
    labH_lumGrid(0); float lo, hi; labH_gRange(lo, hi);
    u32 base = c.variant == 1 ? HEX(0xC89A46) : HEX(0xB4BAC6), board = c.variant == 1 ? HEX(0x2A2014) : HEX(0x26282E);
    bool inv = c.variant == 2;
    lbox(labH_X0, labH_Y0, labH_X1, labH_Y1, [&](int x, int y) { lset(x, y, labH_shade(board, .85f + .3f * lhash(x, y, c.seed))); });
    int rows = (int)(H / rowH) + 2, cols = (int)(W / s) + 2;
    std::vector<float> hgt((size_t)(rows + 1) * (cols + 1));
    auto pinXY = [&](int i, int j, float& x, float& y) { x = labH_X0 + (i + ((j & 1) ? .5f : 0.f)) * s; y = labH_Y0 + j * rowH; };
    for (int j = 0; j <= rows; j++) for (int i = 0; i <= cols; i++) {
        float x, y; pinXY(i, j, x, y);
        float t = lclampf((labH_gMean(x - labH_X0 - s * .5f, y - labH_Y0 - s * .5f, x - labH_X0 + s * .5f, y - labH_Y0 + s * .5f) - lo) / (hi - lo), 0, 1);
        hgt[(size_t)j * (cols + 1) + i] = inv ? 1 - t : t;
    }
    float R = s * .36f, lx = -.48f, ly = -.62f, lz = .62f;
    // shadows first: the further out a pin, the longer its shadow down and to the right
    for (int j = 0; j <= rows; j++) for (int i = 0; i <= cols; i++) {
        float x, y; pinXY(i, j, x, y); float h = hgt[(size_t)j * (cols + 1) + i], L = h * s * 1.25f;
        if (L < .3f) continue;
        labH_capsule(x, y, x + L * .78f, y + L * .9f, R * .82f, [&](int px, int py, float a, float) { lblend(px, py, HEX(0x000000), a * .65f); });
    }
    for (int j = 0; j <= rows; j++) for (int i = 0; i <= cols; i++) {
        float x, y; pinXY(i, j, x, y); float h = hgt[(size_t)j * (cols + 1) + i], r = R * (.82f + .3f * h);
        float lit = .22f + .85f * h;   // pins pushed out catch more of the light
        labH_dot(x, y, r, [&](int px, int py, float a, float) {
            float nx = (px + .5f - x) / r, ny = (py + .5f - y) / r, q = nx * nx + ny * ny; if (q > 1) q = 1;
            float nz = sqrtf(1 - q), dif = lclampf(nx * lx + ny * ly + nz * lz, 0, 1), rz = 2 * dif * nz - lz, spec = powf(lclampf(rz, 0, 1), 14.f);
            float k = lit * (.25f + .85f * dif);
            u32 col = labH_shade(base, k); col = lmix(col, HEX(0xFFFFFF), spec * (.35f + .65f * h));
            lblend(px, py, col, a);
        });
    }
}

// ------------------------------------------------------------ the table ------------------------------------------------------------
static const LabTool LAB_TOOLS_H[] = {
    { "Stereopsis", "Drag a box to turn it into a random-dot stereogram: the picture survives only as depth (bright = near). Cross or relax your eyes on the two dots until they make three. Strength sets the depth.",
      "f1,1,14,14,w p2,2,R p3,2,n p10,2,g p13,2,e p2,3,e p7,3,n p8,3,r p10,3,n p3,4,n p4,4,e p6,4,e p8,4,E p9,4,E p11,4,o p2,5,m p9,5,c p2,6,n p3,6,b p4,6,E p6,6,b p7,6,e p8,6,o p11,6,n p13,6,n p2,7,y p5,7,b p6,7,R p7,7,m p9,7,y p10,7,r p12,7,c p3,8,g p5,8,n p7,8,R p8,8,E p10,8,y p11,8,y p2,9,o p4,9,o p7,9,E p8,9,c p10,9,y p12,9,r p2,10,c p3,10,g p4,10,n p5,10,c p6,10,c p8,10,o p9,10,r p12,10,R p13,10,y p2,11,e p5,11,n p6,11,c p8,11,e p9,11,E p10,11,n p12,11,b p13,11,m p2,12,n p3,12,y p4,12,E p5,12,n p6,12,e p7,12,R p9,12,c p11,12,n p12,12,o p13,12,r p9,13,g p13,13,c r1,1,14,14,k O5,0,1,k O11,0,1,k",
      LK_BOX, 0, nullptr, labH_stereoStep, nullptr, "Rainbow Dots|Ink and Paper|Grey Dots", 0 },
    { "Chordwork", "Drag a box: one unbroken thread in your paint winds 2,000 straight chords between 180 nails, always to the nail whose chord covers the most darkness. Strength sets how many chords.",
      "O8,8,7,s o8,8,7,B l2,5,14,10,k l1,9,12,2,k l4,14,13,4,k l3,3,9,15,g l6,1,15,8,g l2,12,13,12,g p8,1,k p15,8,k p8,15,k p1,8,k p3,3,k p13,3,k p3,13,k p13,13,k",
      LK_BOX, 6, labH_chordBegin, labH_chordStep, labH_chordEnd, "Circle|Frame", 0 },
    { "Barrier", "Drag a box: five frames of it moving are cut into columns and interleaved, and a grille of black bars slides over them so it animates, then stops. Strength sets the column width.",
      "f1,1,14,14,y t3,12,7,5,11,12,B f1,1,1,14,k f4,1,2,14,k f8,1,2,14,k f12,1,2,14,k r1,1,14,14,k",
      LK_BOX, 4.5f, labH_barBegin, labH_barStep, labH_barEnd, "Walk|Spin|Wave|Pulse", 0 },
    { "Chromatogram", "Drag a box: its dark features become ink spots on wet paper, and the solvent pulls the ink apart into cyan, magenta and yellow bands. Strength sets how far the solvent runs.",
      "f3,0,10,16,w r3,0,10,16,g E5,2,10,6,y E5,5,10,9,m E6,8,9,11,c O8,12,1,k l4,13,11,13,g",
      LK_BOX, 0, nullptr, labH_chromaStep, nullptr, "Rising|Radial", 0 },
    { "Explodism", "Drag a box: it's cut into parts of even tone, pulled apart like an exploded assembly drawing, hatched by tone and numbered. Strength sets how many tones.",
      "f0,0,16,16,n l0,5,16,5,b l0,11,16,11,b l5,0,5,16,b l11,0,11,16,b P2,9,6,7,7,11,3,13,w P8,3,12,2,13,6,9,7,w d7,8,9,6 o13,12,2,y l11,10,10,9,y",
      LK_BOX, 0, nullptr, labH_explodeStep, nullptr, "Blueprint|Paper", 0 },
    { "Crease Pattern", "Drag a box to redraw it as an origami crease pattern: only fold lines, red mountain folds and dashed blue valley folds following the picture. Strength sets the grid size.",
      "f1,1,14,14,w r1,1,14,14,k l1,8,8,1,r l8,1,15,8,r l1,8,8,15,b l8,15,15,8,b l8,1,8,15,G l1,8,15,8,G p3,10,w p5,12,w p12,12,w p10,14,w",
      LK_BOX, 0, nullptr, labH_creaseStep, nullptr, "Triangles|Squares", 0 },
    { "Kinesis", "Brush to see only what moved: the last frame is the picture shifted back along your stroke, so edges across your path glow and still, flat things go black. Strength sets how far it moved.",
      "f0,0,16,16,k E1,4,14,12,k e1,4,14,12,y O8,8,3,c o8,8,3,y O8,8,1,k l0,8,1,8,c",
      LK_BRUSH, 0, labH_kinBegin, labH_kinStep, nullptr, "Glow|Two-Tone|Ink", 40 },
    { "Wordweight Type", "Drag a box to fill it with one sentence, repeated; the tone is only how heavy the letters are, hairline to bold, in your paint. Strength sets the letter size, the variant the sentence.",
      "f0,1,16,14,w r0,1,16,14,g l1,3,3,3,k l2,3,2,7,k l5,3,5,7,k l7,3,7,7,k l5,5,7,5,k l9,3,9,7,k l9,3,11,3,k l9,5,10,5,k l9,7,11,7,k p13,7,k f1,9,6,2,k f3,9,2,5,k f8,9,2,5,k f12,9,2,5,k f8,11,6,2,k",
      LK_BOX, 0, nullptr, labH_wordStep, nullptr, "This Picture|Heavy Words|Mountain|Lorem Ipsum", 0 },
    { "Segmentism", "Drag a box to make it a wall of seven-segment digits, each chosen by how many segments it lights, so bright areas read 8 and dark ones 1. Strength sets the digit size.",
      "f0,1,16,14,k l2,3,6,3,r l7,4,7,7,r l7,9,7,12,r l2,13,6,13,r l1,9,1,12,r l1,4,1,7,r l2,8,6,8,r l10,3,14,3,r l15,4,15,7,r l15,9,15,12,r",
      LK_BOX, 0, nullptr, labH_segStep, nullptr, "LED|LCD|VFD|Your Paint", 0 },
    { "Pinscreen", "Drag a box to press it into a pinscreen: a honeycomb of steel pins pushed out by brightness, each casting a shadow as long as it sticks out. Strength sets the pin size.",
      "f0,0,16,16,k O3,3,1,G O8,3,1,G O13,3,2,w O5,8,1,g O10,8,2,w O15,8,1,G O3,13,1,g O8,13,1,G O13,13,2,G l14,5,15,6,g l11,10,12,11,g",
      LK_BOX, 0, nullptr, labH_pinStep, nullptr, "Steel|Brass|Pushed by Dark", 0 },
};

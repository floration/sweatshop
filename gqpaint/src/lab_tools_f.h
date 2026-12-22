#pragma once
// Lab tools, set F: ART STYLES 01-10 from q's "Fifty unconventional art styles". Each style is one rule for making a
// picture; each tool re-renders the picture under it by that rule (contour lines, rock strata, coloured shadows, moire,
// reaction-diffusion, tally marks, slit-scan, a Hilbert line, redacted typing, cellular-automaton cloth).
// See lab.h for the LabTool / LabCtx API and the helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
struct labF_Box { int x0 = 0, y0 = 0, x1 = -1, y1 = -1, w = 0, h = 0; };
static bool labF_getBox(const LabCtx& c, labF_Box& b) {
    b.x0 = lclampi((int)floorf(tmin(c.sx, c.x)), 0, c.W - 1); b.x1 = lclampi((int)floorf(tmax(c.sx, c.x)), 0, c.W - 1);
    b.y0 = lclampi((int)floorf(tmin(c.sy, c.y)), 0, c.H - 1); b.y1 = lclampi((int)floorf(tmax(c.sy, c.y)), 0, c.H - 1);
    b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; return b.w >= 3 && b.h >= 3;
}
static inline float labF_lum(u32 c) { float a = CA(c) / 255.f; return (lluma(c) * a + 255.f * (1 - a)) / 255.f; }   // clear counts as white paper
static inline float labF_lumAt(int x, int y) { return labF_lum(lsrc(x, y)); }
static inline float labF_sstep(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static std::vector<float> labF_A, labF_B, labF_C, labF_tmp;
static void labF_lumBuf(const labF_Box& b, std::vector<float>& L) {
    L.resize((size_t)b.w * b.h);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) L[(size_t)y * b.w + x] = labF_lumAt(b.x0 + x, b.y0 + y);
}
static void labF_blur(std::vector<float>& v, int w, int h, int r) {   // separable box blur, edges clamped
    if (r <= 0 || w <= 0 || h <= 0) return;
    labF_tmp.resize((size_t)w * h); float inv = 1.f / (2 * r + 1);
    for (int y = 0; y < h; y++) {
        const float* s = &v[(size_t)y * w]; float* d = &labF_tmp[(size_t)y * w]; float acc = 0;
        for (int k = -r; k <= r; k++) acc += s[lclampi(k, 0, w - 1)];
        for (int x = 0; x < w; x++) { d[x] = acc * inv; acc += s[lclampi(x + r + 1, 0, w - 1)] - s[lclampi(x - r, 0, w - 1)]; }
    }
    for (int x = 0; x < w; x++) {
        float acc = 0;
        for (int k = -r; k <= r; k++) acc += labF_tmp[(size_t)lclampi(k, 0, h - 1) * w + x];
        for (int y = 0; y < h; y++) { v[(size_t)y * w + x] = acc * inv; acc += labF_tmp[(size_t)lclampi(y + r + 1, 0, h - 1) * w + x] - labF_tmp[(size_t)lclampi(y - r, 0, h - 1) * w + x]; }
    }
}
static inline float labF_bil(const std::vector<float>& v, int w, int h, float fx, float fy) {   // bilinear, clamped; texel centres at +.5
    fx -= .5f; fy -= .5f; int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float u = fx - x0, t = fy - y0;
    int xa = lclampi(x0, 0, w - 1), xb = lclampi(x0 + 1, 0, w - 1), ya = lclampi(y0, 0, h - 1), yb = lclampi(y0 + 1, 0, h - 1);
    float a = v[(size_t)ya * w + xa], b = v[(size_t)ya * w + xb], c = v[(size_t)yb * w + xa], d = v[(size_t)yb * w + xb];
    return (a + (b - a) * u) * (1 - t) + (c + (d - c) * u) * t;
}
static void labF_minmax(const std::vector<float>& v, float& lo, float& hi) {
    lo = 1e9f; hi = -1e9f; for (float f : v) { lo = tmin(lo, f); hi = tmax(hi, f); }
    if (hi - lo < 0.08f) { float m = (hi + lo) * .5f; lo = m - .04f; hi = m + .04f; }
}
static u32 labF_ramp(const float* st, const u32* cs, int n, float t) {   // colour ramp through n stops
    t = lclampf(t, st[0], st[n - 1]);
    for (int i = 0; i + 1 < n; i++) if (t <= st[i + 1]) return lmix(cs[i], cs[i + 1], (t - st[i]) / tmax(1e-5f, st[i + 1] - st[i]));
    return cs[n - 1];
}
static inline u32 labF_scale(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }
static inline u32 labF_mul(u32 a, u32 b) { return RGBA(CR(a) * CR(b) / 255, CG(a) * CG(b) / 255, CB(a) * CB(b) / 255, CA(a)); }
static inline u32 labF_opaque(u32 c) { return CA(c) >= 255 ? c : lmix(HEX(0xFFFFFF), withA(c, 255), CA(c) / 255.f); }
static void labF_paper(const labF_Box& b) { lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lpaint(x, y, 1.f, true); }); }

// ------------------------------------------------------------ 01 Isobarism ------------------------------------------------------------
// Brightness is altitude; only contour lines are drawn. Flat ground gets a gentle noise relief so it still has a few
// meandering lines, like real paper maps.
static void labF_isoStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    int w = b.w, h = b.h; std::vector<float>& L = labF_A; std::vector<float>& V = labF_B;
    labF_lumBuf(b, L); int br = tmax(2, (int)(tmin(w, h) / 90)); labF_blur(L, w, h, br + 1); labF_blur(L, w, h, br);
    float N = 4.f + c.str * 26.f, ns = 1.f / tmax(24.f, tmin(w, h) * .3f);
    V.resize(L.size());
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) V[(size_t)y * w + x] = L[(size_t)y * w + x] * N + (lfbm((b.x0 + x) * ns, (b.y0 + y) * ns, c.seed) - .5f) * 1.6f;
    static const float st[] = { 0.f, .18f, .38f, .55f, .7f, .86f, 1.f };
    static const u32 tint[] = { HEX(0x1F5560), HEX(0x2F8A7A), HEX(0x8DC39A), HEX(0xE6E2B4), HEX(0xF6E8C8), HEX(0xEBAE78), HEX(0xC8583F) };
    float lw = tmax(1.f, c.size) * .25f;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        size_t i = (size_t)y * w + x; float v = V[i];
        float gx = (V[(size_t)y * w + tmin(x + 1, w - 1)] - V[(size_t)y * w + tmax(x - 1, 0)]) * .5f, gy = (V[(size_t)tmin(y + 1, h - 1) * w + x] - V[(size_t)tmax(y - 1, 0) * w + x]) * .5f;
        float g = sqrtf(gx * gx + gy * gy), nr = floorf(v + .5f), f = fabsf(v - nr); int k = (int)nr;
        bool index = ((k % 5) + 5) % 5 == 0; float hw = index ? lw * 2.f : lw;
        float cov = g > 1e-4f ? lclampf(hw + .5f - f / g, 0, 1) : 0;
        int px = b.x0 + x, py = b.y0 + y;
        if (c.variant == 1) {   // survey map: stepped tints, lines a darker shade of the tint
            u32 t = labF_ramp(st, tint, 7, floorf(v) / N), ln = labF_scale(lmix(t, HEX(0x3A2010), .35f), index ? .38f : .55f);
            lset(px, py, lmix(t, ln, cov));
        } else if (c.variant == 2) { lpaint(px, py, cov); }
        else { lpaint(px, py, 1.f, true); lpaint(px, py, cov); }
    }
    if (c.variant != 1) return;
    // altitude labels on index lines, every so often
    int sx = 64, sy = 44;
    for (int gy0 = sy / 2, row = 0; gy0 < h - 6; gy0 += sy, row++) for (int gx0 = 10 + (row & 1) * sx / 2; gx0 < w - 16; gx0 += sx) {
        int bx = -1, by = -1, bk = 0; float best = 1e9f;
        for (int yy = tmax(1, gy0 - 10); yy < tmin(h - 1, gy0 + 10); yy++) for (int xx = tmax(1, gx0 - 12); xx < tmin(w - 1, gx0 + 12); xx++) {
            size_t i = (size_t)yy * w + xx; float v = V[i], nr = floorf(v + .5f); int k = (int)nr; if (k <= 0 || k % 5) continue;
            float gx = (V[i + 1] - V[i - 1]) * .5f, gy = (V[i + w] - V[i - w]) * .5f, g = sqrtf(gx * gx + gy * gy); if (g < .03f) continue;
            float d = fabsf(v - nr) / g + fabsf((float)(xx - gx0)) * .05f; if (d < best) { best = d; bx = xx; by = yy; bk = k; }
        }
        if (bx < 0 || best > 1.f) continue;
        char s[16]; snprintf(s, sizeof s, "%d", bk * 20); int n = (int)strlen(s), tw = n * 4 - 1;
        int tx = b.x0 + bx - tw / 2, ty = b.y0 + by - 2;
        u32 t = labF_ramp(st, tint, 7, (bk - .5f) / N), ln = labF_scale(lmix(t, HEX(0x3A2010), .35f), .38f);
        lbox(tx - 1, ty - 1, tx + tw, ty + 5, [&](int x, int y) { if (x >= b.x0 && x <= b.x1 && y >= b.y0 && y <= b.y1) lset(x, y, t); });
        ltext((float)tx, (float)ty, 1.f, s, [&](int x, int y) { if (x >= b.x0 && x <= b.x1 && y >= b.y0 && y <= b.y1) lset(x, y, ln); });
    }
}

// ------------------------------------------------------------ 02 Faultline ------------------------------------------------------------
// The picture is laid down as rock strata (each layer takes the tone along its middle), then cut by faults and slipped.
struct labF_Fault { float ax, ay, nx, ny, dx, dy; };
static void labF_faultStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    float T = tmax(3.f, c.size), cx = b.x0 + b.w * .5f;
    labF_Fault F[8]; int nf = 1 + (int)lroundf(c.str * 7);
    for (int i = 0; i < nf; i++) {
        float ang = (lrand() < .5f ? 1.f : -1.f) * (.25f + lrand() * .55f) + 1.5707963f;   // steep, leaning either way
        F[i].ax = b.x0 + b.w * (.1f + .8f * lrand()); F[i].ay = b.y0 + b.h * (.2f + .6f * lrand());
        float ux = cosf(ang), uy = sinf(ang); F[i].nx = uy; F[i].ny = -ux;
        float s = (lrand() < .5f ? -1.f : 1.f) * T * (.7f + lrand() * 2.6f); F[i].dx = ux * s; F[i].dy = uy * s;
    }
    float dip = lrands() * .12f, wav = T * 1.3f;
    static const float st[] = { 0.f, .2f, .45f, .7f, .88f, 1.f };
    static const u32 rock[] = { HEX(0x2E1610), HEX(0x7A3A1C), HEX(0xB8682E), HEX(0xDDA066), HEX(0xF0D2A2), HEX(0xFAEEDC) };
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f, fl = 0;
        for (int i = nf - 1; i >= 0; i--) {
            float d = (px - F[i].ax) * F[i].nx + (py - F[i].ay) * F[i].ny;
            fl = tmax(fl, lclampf(1.4f - fabsf(d), 0, 1));
            if (d > 0) { px -= F[i].dx; py -= F[i].dy; }
        }
        float s = py + (px - cx) * dip + (lfbm(px / 90.f, py / 260.f, c.seed) - .5f) * wav * 2.f;
        float lay = floorf(s / T), fr = s / T - lay, yc = py + (.5f - fr) * T;
        u32 src = lsample(px, yc); float tone = labF_lum(src);
        float tq = lroundf(tone * 6.f) / 6.f; tone = tq * .65f + tone * .35f;
        float sh = (lhash((int)lay, 7, c.seed) - .5f) * .22f + .05f * sinf(s * 2.4f + 4.f * lnoise(px / 23.f, lay, c.seed + 3))
                 - .18f * tmax(0.f, 1.f - fr / .14f) + (lhash(x, y, c.seed) - .5f) * .05f;
        u32 col;
        if (c.variant == 1) col = labF_scale(labF_opaque(src), 1.f + sh * 1.6f);
        else if (c.variant == 2) col = labF_scale(lmix(c.c1, c.c2, tone), 1.f + sh * 1.4f);
        else col = labF_ramp(st, rock, 6, tone + sh * .5f);
        col = lmix(col, HEX(0x1C0E08), fl * .9f);
        lset(x, y, withA(col, 255));
    });
}

// ------------------------------------------------------------ 03 Umbralism ------------------------------------------------------------
// Only the coloured shadows thrown by three suns are drawn; the object itself stays bare paper.
static void labF_umbraStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    int w = b.w, h = b.h; std::vector<float>& L = labF_A; std::vector<float>& S = labF_B;
    labF_lumBuf(b, L); labF_blur(L, w, h, 1);
    // what's solid: the darker class (Otsu threshold), strength shifts the threshold
    int hist[64] = {}; for (float v : L) hist[lclampi((int)(v * 63.99f), 0, 63)]++;
    double tot = (double)L.size(), sumAll = 0; for (int i = 0; i < 64; i++) sumAll += i * (double)hist[i];
    double wB = 0, sB = 0, bestVar = -1; int thr = 32;
    for (int i = 0; i < 64; i++) {
        wB += hist[i]; if (wB <= 0) continue; double wF = tot - wB; if (wF <= 0) break; sB += i * (double)hist[i];
        double mB = sB / wB, mF = (sumAll - sB) / wF, bv = wB * wF * (mB - mF) * (mB - mF); if (bv > bestVar) { bestVar = bv; thr = i; }
    }
    float th = lclampf((thr + .5f) / 64.f + (c.str - .5f) * .5f, .03f, .97f);
    S.resize(L.size());
    for (size_t i = 0; i < L.size(); i++) S[i] = labF_sstep(th + .03f, th - .03f, L[i]);
    float len = tmax(2.f, c.size) * (c.variant == 2 ? 2.6f : 1.f);
    float ang[3] = { 1.5707963f + .35f, 3.6651914f, 5.7595865f };   // shadows fall down, up-left, up-right
    if (c.variant == 2) { ang[0] = 0.25f; ang[1] = 2.9f; ang[2] = 1.75f; }   // low evening suns: long shadows sideways
    u32 filt[3] = { HEX(0x00AAE6), HEX(0xE6288C), HEX(0xFFD700) };
    if (c.variant == 1) { float hh, ss, vv; lhsv(c.c1, hh, ss, vv); for (int k = 0; k < 3; k++) filt[k] = lfromhsv(hh + k * 120.f, tmax(.6f, ss), tmax(.75f, vv)); }
    u32 paper = labF_opaque(c.c2);
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        int lx = x - b.x0, ly = y - b.y0; float solid = S[(size_t)ly * w + lx];
        u32 col = paper; float any = 0;
        for (int k = 0; k < 3; k++) {
            float dx = cosf(ang[k]), dy = sinf(ang[k]), a = 0;
            for (int j = -2; j <= 2; j++) {
                float t = len + j * tmax(.6f, len * .06f), qx = lx + .5f - dx * t, qy = ly + .5f - dy * t;
                if (qx < 0 || qy < 0 || qx >= w || qy >= h) continue;
                a += labF_bil(S, w, h, qx, qy);
            }
            a = lclampf(a / 5.f, 0, 1) * (1 - solid); any = tmax(any, a);
            if (a > 0) col = labF_mul(col, lmix(HEX(0xFFFFFF), filt[k], a * .97f));
        }
        if (any <= 0.002f) lpaint(x, y, 1.f, true); else lset(x, y, withA(col, 255));
    });
}

// ------------------------------------------------------------ 04 Interferism ------------------------------------------------------------
// Two identical line gratings, one laid over the other; tone is how far out of step they are (in step = light, half a
// period out = solid).
static void labF_interStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    int w = b.w, h = b.h; std::vector<float>& L = labF_A;
    labF_lumBuf(b, L); labF_blur(L, w, h, 2); labF_blur(L, w, h, 1);
    float lo, hi; labF_minmax(L, lo, hi);
    float P = 3.f + c.str * 11.f, hw = P * .25f, cxm = b.x0 + b.w * .5f, cym = b.y0 + b.h * .5f;
    u32 inkB = c.c1;
    if (c.variant == 3) { float hh, ss, vv; lhsv(c.c1, hh, ss, vv); inkB = lfromhsv(hh + 150.f, tmax(.55f, ss), tmax(.6f, vv)); }
    auto cov = [&](float u) { float f = u / P; f = (f - floorf(f + .5f)) * P; return lclampf(hw + .5f - fabsf(f), 0, 1); };
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        float dark = 1.f - (L[(size_t)(y - b.y0) * w + (x - b.x0)] - lo) / (hi - lo);
        float px = x + .5f, py = y + .5f, u;
        if (c.variant == 1) u = px;
        else if (c.variant == 2) u = sqrtf((px - cxm) * (px - cxm) + (py - cym) * (py - cym));
        else u = (px + py) * .70710678f;
        float a = cov(u), bb = cov(u + lclampf(dark, 0, 1) * P * .5f);
        lpaint(x, y, 1.f, true);
        if (c.variant == 3) { if (a > 0) lpaint(x, y, a); if (bb > 0) lblend(x, y, inkB, bb * .85f); }
        else { float t = 1.f - (1.f - a) * (1.f - bb); if (t > 0) lpaint(x, y, t); }
    });
}

// ------------------------------------------------------------ 05 Morphogen ------------------------------------------------------------
// Activator-inhibitor chemistry (a Young-style Turing model: short-range push, long-range pull) grows a labyrinth over
// the box from noise; the picture's darkness only biases it, so dark parts close up and light parts open into spots.
static std::vector<float> labF_mU, labF_mA, labF_mI, labF_mBias, labF_mRgb; static std::vector<u32> labF_mPal;
static labF_Box labF_mBox; static int labF_mW, labF_mH, labF_mIter, labF_mDone, labF_mRow; static float labF_mCell, labF_mR1, labF_mT;
static void labF_morphIter() {
    int W = labF_mW, H = labF_mH; int r1 = tmax(1, (int)lroundf(labF_mR1)), r2 = tmax(r1 + 1, (int)lroundf(labF_mR1 * 2.1f));
    labF_mA = labF_mU; labF_blur(labF_mA, W, H, r1); labF_blur(labF_mA, W, H, r1);
    labF_mI = labF_mU; labF_blur(labF_mI, W, H, r2); labF_blur(labF_mI, W, H, r2);
    for (size_t i = 0; i < labF_mU.size(); i++) {
        float a = (labF_mA[i] - labF_mI[i]) * 14.f + labF_mBias[i], n = 1.f / (1.f + expf(-a * 6.f));
        labF_mU[i] = labF_mU[i] * .35f + n * .65f;
    }
    labF_mIter++;
}
static void labF_morphRows(LabCtx& c, int ya, int yb) {   // box-relative rows [ya, yb)
    const labF_Box& b = labF_mBox; float cs = labF_mCell, aa = lclampf(.6f / cs, .04f, .2f);
    for (int ly = tmax(0, ya); ly < tmin(yb, b.h); ly++) {
        int y = b.y0 + ly;
        for (int x = b.x0; x <= b.x1; x++) {
            float u = labF_bil(labF_mU, labF_mW, labF_mH, (x - b.x0 + .5f) / cs, (ly + .5f) / cs);
            float ink = labF_sstep(.5f - aa, .5f + aa, u);
            if (c.variant == 1) { size_t i = ((size_t)ly * b.w + (x - b.x0)) * 2; lset(x, y, lmix(labF_mPal[i], labF_mPal[i + 1], ink)); }
            else { lpaint(x, y, 1.f, true); if (ink > 0) lpaint(x, y, ink); }
        }
    }
}
static void labF_morphRender(LabCtx& c) { labF_morphRows(c, 0, labF_mBox.h); }
static void labF_morphBegin(LabCtx&) { labF_mIter = 0; labF_mDone = 0; labF_mW = labF_mH = 0; labF_mRow = 0; labF_mT = 0; }
static const int labF_mTotal = 26;
static void labF_morphStep(LabCtx& c) {
    if (c.step == 0) {
        labF_Box b; if (!labF_getBox(c, b)) { c.done = true; return; }
        labF_mBox = b;
        float wave = tmax(4.f, c.size);                         // pattern wavelength in px
        float cell = tmax(1.f, wave / 7.f); cell = tmax(cell, sqrtf((float)b.w * b.h / 45000.f));
        labF_mCell = cell; labF_mR1 = wave / cell * .28f;
        labF_mW = tmax(2, (int)ceilf(b.w / cell)); labF_mH = tmax(2, (int)ceilf(b.h / cell));
        std::vector<float>& L = labF_A; labF_lumBuf(b, L); labF_blur(L, b.w, b.h, (int)(cell + wave * .3f));
        float lo, hi; labF_minmax(L, lo, hi);
        labF_mBias.assign((size_t)labF_mW * labF_mH, 0); labF_mU.resize(labF_mBias.size());
        for (int y = 0; y < labF_mH; y++) for (int x = 0; x < labF_mW; x++) {
            float dark = 1.f - (labF_bil(L, b.w, b.h, (x + .5f) * cell, (y + .5f) * cell) - lo) / (hi - lo);
            size_t i = (size_t)y * labF_mW + x; labF_mBias[i] = (dark - .5f) * (.4f + c.str * 2.6f);
            labF_mU[i] = lhash(x, y, c.seed) < .5f + (dark - .5f) * .4f ? .8f : .2f;
        }
        if (c.variant == 1) {
            labF_mRgb.resize((size_t)b.w * b.h * 3);
            for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) { u32 s = labF_opaque(lsrc(b.x0 + x, b.y0 + y)); size_t i = ((size_t)y * b.w + x) * 3; labF_mRgb[i] = CR(s); labF_mRgb[i + 1] = CG(s); labF_mRgb[i + 2] = CB(s); }
            // smooth the colours a little so the pattern isn't chopped by fine detail
            for (int ch = 0; ch < 3; ch++) { labF_C.resize((size_t)b.w * b.h); for (size_t i = 0; i < labF_C.size(); i++) labF_C[i] = labF_mRgb[i * 3 + ch]; labF_blur(labF_C, b.w, b.h, 2); for (size_t i = 0; i < labF_C.size(); i++) labF_mRgb[i * 3 + ch] = labF_C[i]; }
            labF_mPal.resize((size_t)b.w * b.h * 2);   // per pixel: the light and the dark of its own colour
            for (size_t i = 0; i < (size_t)b.w * b.h; i++) {
                float hh, ss, vv; lhsv(RGBA((int)labF_mRgb[i * 3], (int)labF_mRgb[i * 3 + 1], (int)labF_mRgb[i * 3 + 2]), hh, ss, vv);
                labF_mPal[i * 2] = lfromhsv(hh, ss * .75f, .55f + vv * .45f); labF_mPal[i * 2 + 1] = lfromhsv(hh, tmin(1.f, ss * 1.15f + .1f), vv * .3f);
            }
        }
        labF_morphIter(); labF_morphRender(c); return;
    }
    if (labF_mW == 0 || labF_mDone) { c.done = true; return; }
    labF_mT += c.dt; int want = lclampi((int)(labF_mT * 10.f), labF_mIter, labF_mTotal);   // about 10 rounds a second
    while (labF_mIter < want) labF_morphIter();
    if (labF_mIter >= labF_mTotal) { labF_morphRender(c); labF_mDone = 1; c.done = true; return; }
    int rows = tmax(4, 90000 / tmax(1, labF_mBox.w));   // while it grows, a band of rows is redrawn each frame, rolling down
    if (labF_mRow >= labF_mBox.h) labF_mRow = 0;
    labF_morphRows(c, labF_mRow, labF_mRow + rows); labF_mRow += rows;
}
static void labF_morphEnd(LabCtx& c) {
    if (labF_mW == 0 || labF_mDone) return;
    while (labF_mIter < labF_mTotal) labF_morphIter();
    labF_morphRender(c); labF_mDone = 1;
}

// ------------------------------------------------------------ 06 Tallyism ------------------------------------------------------------
// Each cell's darkness is a count from 0 to 10, written in tally marks: five-bar gates, the Chinese 正, or the
// forester's dot-and-line square (four dots, four sides, two diagonals = 10).
static void labF_tallyStroke(float x0, float y0, float x1, float y1, float rad, float slop, u32 seed, int k) {
    float j = slop;
    x0 += (lhash(k, 1, seed) - .5f) * j; y0 += (lhash(k, 2, seed) - .5f) * j; x1 += (lhash(k, 3, seed) - .5f) * j; y1 += (lhash(k, 4, seed) - .5f) * j;
    float mx = (x0 + x1) * .5f + (lhash(k, 5, seed) - .5f) * j * .4f, my = (y0 + y1) * .5f + (lhash(k, 6, seed) - .5f) * j * .4f;
    lpaintLine(x0, y0, mx, my, rad, 1.f); lpaintLine(mx, my, x1, y1, rad, 1.f);
}
static void labF_tallyStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    float ch = tmax(6.f, c.size), cw = c.variant == 2 ? ch : c.variant == 1 ? ch * 1.8f : ch * 1.9f;
    int nx = tmax(1, (int)(b.w / cw)), ny = tmax(1, (int)(b.h / ch));
    float ox = b.x0 + (b.w - nx * cw) * .5f, oy = b.y0 + (b.h - ny * ch) * .5f;
    std::vector<float>& D = labF_A; D.assign((size_t)nx * ny, 0);
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
        float acc = 0; int n = 0;
        for (int y = (int)(oy + j * ch); y < (int)(oy + (j + 1) * ch); y++) for (int x = (int)(ox + i * cw); x < (int)(ox + (i + 1) * cw); x++) { acc += labF_lumAt(x, y); n++; }
        D[(size_t)j * nx + i] = n ? acc / n : 1.f;
    }
    float lo, hi; labF_minmax(D, lo, hi);
    labF_paper(b);
    float rad = tmax(.45f, ch * .055f), slop = ch * (.02f + c.str * .16f);
    for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
        int n = lclampi((int)lroundf((1.f - (D[(size_t)j * nx + i] - lo) / (hi - lo)) * 10.f), 0, 10);
        float x0 = ox + i * cw, y0 = oy + j * ch, pad = ch * .16f; u32 sd = c.seed + (u32)(j * 977 + i * 31);
        if (c.variant == 0) {   // five-bar gates
            float sp = (cw - 2 * pad) / 9.5f, top = y0 + pad, bot = y0 + ch - pad;
            for (int k = 0; k < n; k++) {
                int g = k / 5, m = k % 5; float gx = x0 + pad + g * sp * 5.5f + sp * .5f;
                if (m < 4) labF_tallyStroke(gx + m * sp, top, gx + m * sp + sp * .15f, bot, rad, slop, sd, k);
                else labF_tallyStroke(gx - sp * .6f, bot - ch * .12f, gx + 3 * sp + sp * .6f, top + ch * .12f, rad, slop, sd, k);
            }
        } else if (c.variant == 1) {   // 正, five strokes each
            float s = ch - 2 * pad, gap = (cw - 2 * s) / 3.f;
            static const float S[5][4] = { { .08f, .06f, .92f, .06f }, { .5f, .06f, .5f, .94f }, { .5f, .48f, .86f, .48f }, { .18f, .42f, .18f, .94f }, { 0.f, .94f, 1.f, .94f } };
            for (int k = 0; k < n; k++) {
                int g = k / 5, m = k % 5; float bx = x0 + gap + g * (s + gap), by = y0 + pad;
                labF_tallyStroke(bx + S[m][0] * s, by + S[m][1] * s, bx + S[m][2] * s, by + S[m][3] * s, rad, slop * .6f, sd, k);
            }
        } else {   // forester's square
            float s = ch - 2 * pad, bx = x0 + (cw - s) * .5f, by = y0 + pad;
            float P[4][2] = { { bx, by }, { bx + s, by }, { bx + s, by + s }, { bx, by + s } };
            for (int k = 0; k < n; k++) {
                if (k < 4) lpaintDot(P[k][0] + (lhash(k, 9, sd) - .5f) * slop * .5f, P[k][1] + (lhash(k, 8, sd) - .5f) * slop * .5f, rad * 1.9f, 1.f);
                else if (k < 8) { int a = k - 4, e = (a + 1) & 3; float ins = s * .14f, dx = (P[e][0] - P[a][0]) / s, dy = (P[e][1] - P[a][1]) / s;
                    labF_tallyStroke(P[a][0] + dx * ins, P[a][1] + dy * ins, P[e][0] - dx * ins, P[e][1] - dy * ins, rad, slop * .5f, sd, k); }
                else if (k == 8) labF_tallyStroke(P[0][0] + s * .12f, P[0][1] + s * .12f, P[2][0] - s * .12f, P[2][1] - s * .12f, rad, slop * .5f, sd, k);
                else labF_tallyStroke(P[1][0] - s * .12f, P[1][1] + s * .12f, P[3][0] + s * .12f, P[3][1] - s * .12f, rad, slop * .5f, sd, k);
            }
        }
    }
}

// ------------------------------------------------------------ 07 Chronoslit ------------------------------------------------------------
// Slit-scan: each column is a different moment of a subject that moves while the slit sweeps across, and red, green and
// blue are each exposed a moment apart, so edges fringe in colour.
static void labF_chronoPos(int var, float tau, float str, const labF_Box& b, float px, float py, float& sx, float& sy) {
    float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f, R = (float)tmin(b.w, b.h);
    if (var == 1) {   // spin
        float a = (tau - .5f) * str * 3.2f, ca = cosf(a), sa = sinf(a), dx = px - cx, dy = py - cy;
        sx = cx + dx * ca - dy * sa; sy = cy + dx * sa + dy * ca;
    } else if (var == 2) {   // breathe (zoom in and out)
        float s = 1.f + str * .55f * sinf(tau * 6.2831853f * 1.25f); sx = cx + (px - cx) / s; sy = cy + (py - cy) / s;
    } else if (var == 3) {   // blink: squashed shut halfway through
        float d = (tau - .5f) / .16f, s = 1.f - str * .95f * expf(-d * d); s = tmax(.04f, s); sx = px; sy = cy + (py - cy) / s;
    } else {   // sway
        float A = str * R * .28f;
        sy = py + A * sinf(tau * 6.2831853f * 1.4f + .7f) + A * .25f * sinf(tau * 6.2831853f * 4.1f);
        sx = px + A * .45f * sinf(tau * 6.2831853f * .8f + 2.f);
    }
}
static void labF_chronoStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    float str = .15f + c.str * 1.1f, del = .012f + .03f * c.str;
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        float tau = (x - b.x0 + .5f) / b.w, px = x + .5f, py = y + .5f, sx, sy; int ch[3];
        for (int k = 0; k < 3; k++) {
            labF_chronoPos(c.variant, tau + (k - 1) * del, str, b, px, py, sx, sy);
            u32 s = labF_opaque(lsample(sx, sy)); ch[k] = k == 0 ? CR(s) : k == 1 ? CG(s) : CB(s);
        }
        float band = 1.f + (lhash(x, 0, c.seed) - .5f) * .05f;   // faint banding: every column its own exposure
        lset(x, y, lrgb((int)(ch[0] * band), (int)(ch[1] * band), (int)(ch[2] * band)));
    });
}

// ------------------------------------------------------------ 08 Unicursal ------------------------------------------------------------
// One generalised Hilbert curve fills the box with a single line that never lifts or crosses. It trembles (and thins)
// where the subject is bright, and stays calm and heavy where it's dark. It draws itself after you let go.
struct labF_Pt { float x, y, r; };
static std::vector<labF_Pt> labF_uPts; static size_t labF_uDone; static float labF_uT; static int labF_uVar; static labF_Box labF_uBox;
static std::vector<float> labF_uCov; static std::vector<u32> labF_uMark, labF_uList; static u32 labF_uStamp;
static inline int labF_sgn(int v) { return (v > 0) - (v < 0); }
static inline int labF_fdiv2(int v) { return v >= 0 ? v / 2 : -((-v + 1) / 2); }   // floor(v / 2)
static void labF_gilbert(std::vector<int>& out, int x, int y, int ax, int ay, int bx, int by, int depth) {
    int w = abs(ax + ay), h = abs(bx + by), dax = labF_sgn(ax), day = labF_sgn(ay), dbx = labF_sgn(bx), dby = labF_sgn(by);
    if (h == 1 || depth > 60) { for (int i = 0; i < w; i++) { out.push_back(x); out.push_back(y); x += dax; y += day; } return; }
    if (w == 1) { for (int i = 0; i < h; i++) { out.push_back(x); out.push_back(y); x += dbx; y += dby; } return; }
    int ax2 = labF_fdiv2(ax), ay2 = labF_fdiv2(ay), bx2 = labF_fdiv2(bx), by2 = labF_fdiv2(by), w2 = abs(ax2 + ay2), h2 = abs(bx2 + by2);
    if (2 * w > 3 * h) {
        if ((w2 & 1) && w > 2) { ax2 += dax; ay2 += day; }
        labF_gilbert(out, x, y, ax2, ay2, bx, by, depth + 1);
        labF_gilbert(out, x + ax2, y + ay2, ax - ax2, ay - ay2, bx, by, depth + 1);
    } else {
        if ((h2 & 1) && h > 2) { bx2 += dbx; by2 += dby; }
        labF_gilbert(out, x, y, bx2, by2, ax2, ay2, depth + 1);
        labF_gilbert(out, x + bx2, y + by2, ax, ay, bx - bx2, by - by2, depth + 1);
        labF_gilbert(out, x + (ax - dax) + (bx2 - dbx), y + (ay - day) + (by2 - dby), -bx2, -by2, -(ax - ax2), -(ay - ay2), depth + 1);
    }
}
// segments go into a coverage buffer (max, so joints don't double up); each touched pixel is then repainted once
static void labF_uDraw(size_t upto) {
    upto = tmin(upto, labF_uPts.size()); if (upto <= labF_uDone) return;
    const labF_Box& B = labF_uBox; labF_uStamp++; labF_uList.clear();
    for (size_t i = labF_uDone ? labF_uDone : 1; i < upto; i++) {
        const labF_Pt& a = labF_uPts[i - 1]; const labF_Pt& p = labF_uPts[i]; float r = (a.r + p.r) * .5f;
        float dx = p.x - a.x, dy = p.y - a.y, L2 = dx * dx + dy * dy;
        int x0 = tmax(B.x0, (int)floorf(tmin(a.x, p.x) - r - 1)), x1 = tmin(B.x1, (int)ceilf(tmax(a.x, p.x) + r + 1));
        int y0 = tmax(B.y0, (int)floorf(tmin(a.y, p.y) - r - 1)), y1 = tmin(B.y1, (int)ceilf(tmax(a.y, p.y) + r + 1));
        for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
            float qx = x + .5f - a.x, qy = y + .5f - a.y, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
            float cv = lclampf(r + .5f - sqrtf(ex * ex + ey * ey), 0, 1); if (cv <= 0) continue;
            size_t k = (size_t)(y - B.y0) * B.w + (x - B.x0);
            if (cv > labF_uCov[k]) { labF_uCov[k] = cv; if (labF_uMark[k] != labF_uStamp) { labF_uMark[k] = labF_uStamp; labF_uList.push_back((u32)k); } }
        }
    }
    u32 ink = labF_uVar == 1 ? HEX(0xF4F8FF) : HEX(0xE0B040), paper = labF_uVar == 1 ? HEX(0x1E4FB4) : HEX(0x1A1420);
    for (u32 k : labF_uList) {
        int x = B.x0 + (int)(k % B.w), y = B.y0 + (int)(k / B.w); float cv = labF_uCov[k];
        if (labF_uVar == 0) { lpaint(x, y, 1.f, true); lpaint(x, y, cv); } else lset(x, y, lmix(paper, ink, cv));
    }
    labF_uDone = upto;
}
static void labF_uBegin(LabCtx&) { labF_uPts.clear(); labF_uDone = 0; labF_uT = 0; }
static void labF_uStep(LabCtx& c) {
    if (c.step == 0) {
        labF_Box b; if (!labF_getBox(c, b)) { c.done = true; return; }
        labF_uVar = c.variant; labF_uBox = b;
        labF_uCov.assign((size_t)b.w * b.h, 0.f); labF_uMark.assign((size_t)b.w * b.h, 0); labF_uStamp = 0;
        float st = tmax(2.f, c.size * .5f); int gw = tmax(1, (int)(b.w / st)), gh = tmax(1, (int)(b.h / st));
        float ox = b.x0 + (b.w - gw * st) * .5f + st * .5f, oy = b.y0 + (b.h - gh * st) * .5f + st * .5f;
        std::vector<int> g; g.reserve((size_t)gw * gh * 2);
        if (gw >= gh) labF_gilbert(g, 0, 0, gw, 0, 0, gh, 0); else labF_gilbert(g, 0, 0, 0, gh, gw, 0, 0);
        std::vector<float>& L = labF_A; labF_lumBuf(b, L); labF_blur(L, b.w, b.h, (int)(st * .5f) + 1);
        float lo, hi; labF_minmax(L, lo, hi);
        size_t n = g.size() / 2; labF_uPts.clear(); labF_uPts.reserve(n * 3);
        float amp = st * (.15f + c.str * .5f);
        auto at = [&](float fx, float fy, int k) {
            float br = (labF_bil(L, b.w, b.h, fx - b.x0, fy - b.y0) - lo) / (hi - lo); br = lclampf(br, 0, 1); float br2 = br * br;
            float jx = (lhash(k, 1, c.seed) - .5f) * 2.f, jy = (lhash(k, 2, c.seed) - .5f) * 2.f;
            labF_Pt p; p.x = fx + jx * amp * br2; p.y = fy + jy * amp * br2; p.r = tmax(.42f, st * (.3f - .22f * br)); return p;
        };
        int k = 0;
        for (size_t i = 0; i < n; i++) {
            float x = ox + g[i * 2] * st, y = oy + g[i * 2 + 1] * st;
            labF_uPts.push_back(at(x, y, k++));
            if (i + 1 < n) {   // two in-between points so the tremble is finer than the grid
                float x2 = ox + g[i * 2 + 2] * st, y2 = oy + g[i * 2 + 3] * st;
                labF_uPts.push_back(at(x + (x2 - x) / 3.f, y + (y2 - y) / 3.f, k++));
                labF_uPts.push_back(at(x + (x2 - x) * 2.f / 3.f, y + (y2 - y) * 2.f / 3.f, k++));
            }
        }
        if (c.variant == 0) labF_paper(b);
        else { u32 pp = c.variant == 1 ? HEX(0x1E4FB4) : HEX(0x1A1420); lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, pp); }); }
        labF_uDraw(2); return;
    }
    if (labF_uPts.empty()) { c.done = true; return; }
    labF_uT += c.dt;
    labF_uDraw((size_t)(labF_uPts.size() * lclampf(labF_uT / 2.2f, 0, 1)) + 2);
    if (labF_uDone >= labF_uPts.size()) c.done = true;
}
static void labF_uEnd(LabCtx&) { if (!labF_uPts.empty()) labF_uDraw(labF_uPts.size()); labF_uPts.clear(); }

// ------------------------------------------------------------ 09 Redact Baroque ------------------------------------------------------------
// A typed page whose words are blacked out wherever the picture is dark: the image is the pattern of bars. A rubber
// stamp goes on top.
static const char* labF_words[] = { "THE", "SUBJECT", "WAS", "SEEN", "AT", "OF", "AND", "TO", "AGENT", "REPORT", "ON", "IN", "BY", "FILE",
    "NOTES", "MEETING", "WITH", "SOURCE", "STATES", "THAT", "NO", "FURTHER", "ACTION", "IS", "TAKEN", "WHERE", "DATE", "UNKNOWN", "PER",
    "THE", "OPERATION", "A", "TOTAL", "OF", "UNITS", "WERE", "MOVED", "NIGHT", "LOCATION", "WITHHELD", "PAGE", "SEE", "ANNEX", "DO", "NOT",
    "COPY", "EYES", "ONLY", "OFFICER", "CONFIRMS", "BRIEFED", "ITEM", "LIST", "THE", "ASSET", "VISITED", "HOTEL", "LUNCH", "CAKE", "DUCK",
    "PIGEON", "BRIEFCASE", "UMBRELLA", "AT", "NOON", "MR", "MRS", "COLONEL", "BAKERY", "ALLEGEDLY", "SPOON", "ON", "FOOT", "THEN" };
static void labF_redactStep(LabCtx& c) {
    labF_Box b; if (!labF_getBox(c, b)) return;
    int sc = tmax(1, (int)lroundf(c.size / 8.f)), adv = 4 * sc, lh = 7 * sc + 1, mar = 3 * sc;
    std::vector<float>& L = labF_A; labF_lumBuf(b, L); labF_blur(L, b.w, b.h, sc);
    float lo, hi; labF_minmax(L, lo, hi);
    labF_paper(b);
    u32 type = HEX(0x2A2626);
    int nwords = (int)(sizeof labF_words / sizeof labF_words[0]); u32 wk = c.seed;
    for (int ty = b.y0 + mar; ty + 5 * sc <= b.y1 - mar + 1; ty += lh) {
        int tx = b.x0 + mar + ((ty - b.y0) / lh % 9 == 0 ? adv * 3 : 0);   // a paragraph indent now and then
        while (true) {
            wk = wk * 1664525u + 1013904223u; const char* wd = labF_words[(wk >> 9) % nwords];
            int n = (int)strlen(wd), ww = n * adv - sc; if (tx + ww > b.x1 - mar + 1) break;
            float acc = 0; int cnt = 0;
            for (int y = ty - sc; y < ty + 6 * sc; y++) for (int x = tx; x < tx + ww; x++) { if (x < b.x0 || x > b.x1 || y < b.y0 || y > b.y1) continue; acc += L[(size_t)(y - b.y0) * b.w + (x - b.x0)]; cnt++; }
            float dark = cnt ? 1.f - (acc / cnt - lo) / (hi - lo) : 0;
            float thr = 1.f - c.str + (lhash(tx, ty, c.seed) - .5f) * .16f;
            if (dark > thr) {   // marker bar in your paint, a little ragged at the ends
                int bx0 = tx - sc - (int)(lhash(tx, ty, c.seed + 1) * 2 * sc), bx1 = tx + ww + sc + (int)(lhash(tx, ty, c.seed + 2) * 2 * sc);
                for (int y = ty - sc; y <= ty + 5 * sc + sc - 1; y++) {
                    int jx0 = bx0 + (int)(lhash(bx0, y, c.seed) * 1.6f), jx1 = bx1 - (int)(lhash(bx1, y, c.seed) * 1.6f);
                    for (int x = jx0; x <= jx1; x++) if (x >= b.x0 && x <= b.x1 && y >= b.y0 && y <= b.y1) lpaint(x, y, 1.f);
                }
            } else {   // typed, with uneven ink
                float cx = (float)tx;
                for (int k = 0; k < n; k++) {
                    char s2[2] = { wd[k], 0 }; float ink = .7f + .3f * lhash(tx + k, ty, c.seed + 5); int dy = lhash(tx + k, ty, c.seed + 6) < .08f ? (sc > 1 ? 1 : 0) : 0;
                    ltext(cx, (float)ty + dy, (float)sc, s2, [&](int x, int y) { if (x >= b.x0 && x <= b.x1 && y >= b.y0 && y <= b.y1) lblend(x, y, type, ink * (.8f + .2f * lhash(x, y, c.seed))); });
                    cx += adv;
                }
            }
            tx += ww + adv + sc;
        }
    }
    // the rubber stamp
    static const char* stamps[] = { "REDACTED", "TOP SECRET", "CLASSIFIED" };
    if (c.variant >= 3) return;
    const char* s = stamps[c.variant]; int n = (int)strlen(s);
    float ssc = tmax(1.f, floorf(b.w * .5f / (n * 4.f))); int tw = (int)(n * 4 * ssc - ssc), th = (int)(5 * ssc);
    if (tw > b.w - 4 || th > b.h - 4) return;
    std::vector<u8> bm((size_t)(tw + 1) * (th + 1), 0);
    ltext(0, 0, ssc, s, [&](int x, int y) { if (x >= 0 && y >= 0 && x <= tw && y <= th) bm[(size_t)y * (tw + 1) + x] = 1; });
    float pad = ssc * 1.6f, bw = tw + 2 * pad, bh = th + 2 * pad, ang = -.2f, ca = cosf(ang), sa = sinf(ang);
    float cx = b.x1 - bw * .5f - b.w * .06f, cy = b.y0 + bh * .5f + b.h * .07f; float rr = sqrtf(bw * bw + bh * bh) * .5f + 2;
    u32 red = HEX(0xC8202A); float line = tmax(1.f, ssc * .7f);
    lbox((int)(cx - rr), (int)(cy - rr), (int)(cx + rr), (int)(cy + rr), [&](int x, int y) {
        if (x < b.x0 || x > b.x1 || y < b.y0 || y > b.y1) return;
        float dx = x + .5f - cx, dy = y + .5f - cy, u = dx * ca + dy * sa + bw * .5f, v = -dx * sa + dy * ca + bh * .5f;
        if (u < 0 || v < 0 || u > bw || v > bh) return;
        bool on = u < line || v < line || u > bw - line || v > bh - line;
        int gx = (int)(u - pad), gy = (int)(v - pad);
        if (u >= pad && v >= pad && gx <= tw && gy <= th && bm[(size_t)gy * (tw + 1) + gx]) on = true;
        if (!on) return;
        float grain = lnoise(x * .5f, y * .5f, c.seed + 9) * .7f + lhash(x, y, c.seed + 4) * .3f; if (grain < .2f) return;
        lblend(x, y, red, .7f + .3f * grain);
    });
}

// ------------------------------------------------------------ 10 Rule Loom ------------------------------------------------------------
// Cloth woven row by row by a one-dimensional cellular automaton: every cell of a new row follows from the three cells
// above it, and the picture's tone picks which rule (sparse Sierpinski lace for light, dense rules for dark). Each
// cell is a thread crossing: warp on top for 1, weft on top for 0.
static std::vector<u8> labF_lRow, labF_lNext, labF_lLev; static labF_Box labF_lBox; static int labF_lGw, labF_lGh, labF_lDone, labF_lVar, labF_lBook; static float labF_lCs, labF_lT;
static std::vector<u32> labF_lCol;
static const u8 labF_lBooks[3][5] = { { 18, 22, 90, 151, 183 }, { 146, 26, 30, 110, 189 }, { 24, 74, 105, 209, 247 } };
static void labF_loomWeave(LabCtx& c, int upto) {
    const labF_Box& b = labF_lBox; float cs = labF_lCs; int W = labF_lGw;
    static const u32 offC[5] = { HEX(0xF4EAD2), HEX(0xF0B49A), HEX(0x4E9E98), HEX(0xC24A3A), HEX(0x2A4A5E) };
    static const u32 onC[5] = { HEX(0x3E9C92), HEX(0xD25840), HEX(0x1E4452), HEX(0x1C2A44), HEX(0x0E141E) };
    for (; labF_lDone < tmin(upto, labF_lGh); labF_lDone++) {
        int j = labF_lDone;
        if (j > 0) {
            for (int i = 0; i < W; i++) {
                int l = labF_lRow[(i + W - 1) % W], m = labF_lRow[i], r = labF_lRow[(i + 1) % W];
                int rule = labF_lBooks[labF_lBook][labF_lLev[(size_t)j * W + i]];
                labF_lNext[i] = (u8)((rule >> (l << 2 | m << 1 | r)) & 1);
            }
            labF_lRow.swap(labF_lNext);
        }
        for (int i = 0; i < W; i++) {
            int lev = labF_lLev[(size_t)j * W + i]; bool on = labF_lRow[i] != 0;
            u32 col;
            if (labF_lVar == 1) col = on ? labF_opaque(c.c1) : lmix(labF_opaque(c.c2), labF_opaque(c.c1), lev * .07f);
            else if (labF_lVar == 2) { u32 s = labF_lCol[(size_t)j * W + i]; float hh, ss, vv; lhsv(s, hh, ss, vv); col = on ? lfromhsv(hh, tmin(1.f, ss * 1.2f), vv * .45f) : lfromhsv(hh, ss * .8f, .55f + vv * .45f); }
            else col = on ? onC[lev] : offC[lev];
            int px0 = (int)floorf(b.x0 + i * cs), px1 = tmin((int)floorf(b.x0 + (i + 1) * cs) - 1, b.x1), py0 = (int)floorf(b.y0 + j * cs), py1 = tmin((int)floorf(b.y0 + (j + 1) * cs) - 1, b.y1);
            int cw = tmax(1, (int)floorf(cs)), chh = cw;
            for (int y = py0; y <= py1; y++) for (int x = px0; x <= px1; x++) {
                float u = (x - px0 + .5f) / cw, v = (y - py0 + .5f) / chh;
                float across = on ? u : v, along = on ? v : u;   // the thread runs down (warp) or across (weft)
                float k = .7f + .4f * sinf(across * 3.14159f) - (cw >= 4 && (along < .5f / cw || along > 1.f - .5f / cw) ? .12f : 0.f);
                k += (lhash(x, y, c.seed) - .5f) * .06f;
                lset(x, y, withA(labF_scale(col, k), 255));
            }
        }
    }
}
static void labF_loomBegin(LabCtx&) { labF_lGw = labF_lGh = 0; labF_lDone = 0; labF_lT = 0; }
static void labF_loomStep(LabCtx& c) {
    if (c.step == 0) {
        labF_Box b; if (!labF_getBox(c, b)) { c.done = true; return; }
        labF_lBox = b; labF_lVar = c.variant; labF_lBook = lclampi((int)(c.str * 2.999f), 0, 2);
        float cs = tmax(2.f, c.size); labF_lCs = cs;
        int W = tmax(1, (int)ceilf(b.w / cs)), H = tmax(1, (int)ceilf(b.h / cs)); labF_lGw = W; labF_lGh = H;
        std::vector<float>& L = labF_A; L.assign((size_t)W * H, 0); labF_lCol.assign((size_t)W * H, 0);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            float acc = 0, r = 0, g = 0, bl = 0; int n = 0;
            for (int y = (int)(b.y0 + j * cs); y < (int)(b.y0 + (j + 1) * cs) && y <= b.y1; y++) for (int x = (int)(b.x0 + i * cs); x < (int)(b.x0 + (i + 1) * cs) && x <= b.x1; x++) {
                u32 s = labF_opaque(lsrc(x, y)); acc += labF_lum(s); r += CR(s); g += CG(s); bl += CB(s); n++;
            }
            n = tmax(n, 1); L[(size_t)j * W + i] = acc / n; labF_lCol[(size_t)j * W + i] = lrgb((int)(r / n), (int)(g / n), (int)(bl / n));
        }
        float lo, hi; labF_minmax(L, lo, hi);
        labF_lLev.resize((size_t)W * H);
        for (size_t i = 0; i < L.size(); i++) {
            float d = 1.f - (L[i] - lo) / (hi - lo); d += (lhash((int)i, 3, c.seed) - .5f) * .06f;
            labF_lLev[i] = (u8)lclampi((int)(d * 5.f), 0, 4);
        }
        labF_lRow.resize(W); labF_lNext.resize(W);
        for (int i = 0; i < W; i++) labF_lRow[i] = lhash(i, 0, c.seed + 11) < .5f ? 1 : 0;
        labF_loomWeave(c, 1); return;
    }
    if (labF_lGh == 0) { c.done = true; return; }
    labF_lT += c.dt;
    labF_loomWeave(c, 1 + (int)(labF_lGh * lclampf(labF_lT / 1.6f, 0, 1)));
    if (labF_lDone >= labF_lGh) c.done = true;
}
static void labF_loomEnd(LabCtx& c) { if (labF_lGh > 0) labF_loomWeave(c, labF_lGh); labF_lGh = 0; }

// ------------------------------------------------------------ the table ------------------------------------------------------------
static const LabTool LAB_TOOLS_F[] = {
    { "Isobarism", "Drag a box: brightness becomes altitude and only the contour lines are drawn, every fifth one heavier. Strength sets how many levels, size the line weight; Survey Map adds tints and heights.",
      "f1,1,14,14,s r1,1,14,14,k e3,3,13,13,E e5,5,11,11,E e7,7,10,10,E Q1,11,4,12,7,14,E Q10,1,12,4,14,5,E",
      LK_BOX, 0, nullptr, labF_isoStep, nullptr, "Ink|Survey Map|Over Picture", 2 },
    { "Faultline", "Drag a box: the picture is laid down as rock strata, each layer taking the tone along it, then cut by faults that slip. Strength sets how many faults, size the layer thickness.",
      "f1,1,14,14,s f1,3,14,2,B f1,7,14,2,o f1,11,14,2,R f9,1,6,2,o f9,5,6,2,B f9,9,6,2,o f9,13,2,1,R l8,1,6,14,k l9,1,7,14,k r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_faultStep, nullptr, "Sandstone|Picture Colours|Your Colours", 7 },
    { "Umbralism", "Drag a box over something dark on a light ground: three suns throw cyan, magenta and yellow shadows and only those are drawn; the thing itself stays bare paper. Size sets shadow length, strength what counts as solid.",
      "f1,1,14,14,w O11,11,3,c O5,11,3,m O8,4,3,y O8,8,3,w o8,8,3,G r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_umbraStep, nullptr, "Three Suns|Your Colours|Long Evening", 14 },
    { "Interferism", "Drag a box: two identical line gratings are laid on top of each other, slipped out of step wherever the picture is dark, so moire carries the tone. Strength sets the line spacing.",
      "f1,1,14,14,w l1,4,4,1,m l1,8,8,1,m l1,12,12,1,m l3,14,14,3,m l7,14,14,7,m l11,14,14,11,m l1,6,6,1,m l1,10,10,1,m l5,14,14,5,m l9,14,14,9,m r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_interStep, nullptr, "Diagonal|Vertical|Rings|Two Inks", 24 },
    { "Morphogen", "Drag a box: an activator-inhibitor brew grows a living maze over it, and the picture only nudges it: dark parts close up, light ones break into spots. Size sets the pattern scale, strength how much the picture counts.",
      "f1,1,14,14,p Q2,3,5,3,5,6,3,8,k Q8,2,8,5,11,5,12,2,k Q14,7,11,8,11,11,k Q2,11,5,11,7,13,7,15,k Q9,9,9,13,13,14,k p4,13,k p13,4,k r1,1,14,14,k",
      LK_BOX, 3.0f, labF_morphBegin, labF_morphStep, labF_morphEnd, "Your Colours|Picture Colours", 11 },
    { "Tallyism", "Drag a box: it's cut into cells and each cell's darkness is counted from 0 to 10 in tally marks. Size sets the cell height, strength how shaky the hand; try the Chinese and forester's tallies.",
      "f1,1,14,14,s l3,3,3,8,k l5,3,5,8,k l7,3,7,8,k l9,3,9,8,k l2,7,10,4,k l3,10,3,14,k l5,10,5,14,k p12,5,k r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_tallyStep, nullptr, "Five-Bar Gate|Chinese|Forester", 20 },
    { "Chronoslit", "Drag a box: every column is a different moment of the picture moving (swaying, spinning, breathing or blinking), with red, green and blue exposed a moment apart. Strength sets how much it moves.",
      "f1,1,14,14,x Q2,9,4,6,6,5,8,6,10,9,12,10,14,9,r Q2,10,4,7,6,6,8,7,10,10,12,11,14,10,e Q2,11,4,8,6,7,8,8,10,11,12,12,14,11,b r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_chronoStep, nullptr, "Sway|Spin|Breathe|Blink", 24 },
    { "Unicursal", "Drag a box: one Hilbert-curve line fills it without ever lifting or crossing, drawing itself; it trembles and thins where the picture is bright. Size sets the path spacing, strength the tremble.",
      "f1,1,14,14,w Q3,13,3,10,6,10,6,13,9,13,9,10,12,10,12,13,b Q3,7,3,3,6,3,6,6,9,6,9,3,12,3,12,7,b l3,8,3,9,b l12,8,12,9,b r1,1,14,14,k",
      LK_BOX, 3.0f, labF_uBegin, labF_uStep, labF_uEnd, "Your Colours|Blueprint|Gold Wire", 8 },
    { "Redact Baroque", "Drag a box: it becomes a typed page with words blacked out wherever the picture is dark, so the image is the pattern of bars. Strength sets how much gets redacted, size the type size.",
      "f1,1,14,14,w f3,3,9,2,k f3,6,4,1,g f8,6,6,2,k f3,9,7,2,k f11,9,2,1,g f3,12,3,1,g f7,12,7,2,k P8,1,15,4,14,6,7,3,r r1,1,14,14,k",
      LK_BOX, 0, nullptr, labF_redactStep, nullptr, "Redacted|Top Secret|Classified|No Stamp", 8 },
    { "Rule Loom", "Drag a box: cloth is woven row by row by a cellular automaton, and the picture's tone picks the rule for each thread. Size sets the thread size, strength the rule book.",
      "f1,1,14,14,s f2,2,2,2,C f6,2,2,2,C f10,2,2,2,C f4,4,2,2,C f8,4,2,2,C f6,6,2,2,C f2,8,12,2,r f2,11,2,2,n f6,11,2,2,n f10,11,2,2,n f4,13,2,1,n f8,13,2,1,n r1,1,14,14,k",
      LK_BOX, 2.5f, labF_loomBegin, labF_loomStep, labF_loomEnd, "Folk Cloth|Your Colours|Picture Colours", 5 },
};

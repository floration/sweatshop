#pragma once
// Lab tools, set J: art styles 41-50 of "Fifty unconventional art styles" (crafts and lab instruments: weaving,
// marbling, string art, soap film, embossing, epicycles, slit-scan, typewriters, Turing patterns, a bubble chamber).
// See lab.h for the LabTool / LabCtx API and the pixel helpers.

// ------------------------------------------------------------ shared helpers ------------------------------------------------------------
static inline float labJ_lum(int x, int y) { u32 c = lsrc(x, y); float a = CA(c) / 255.f; return 1.f - a + a * lluma(c) / 255.f; }   // clear = paper white
static inline float labJ_lumf(float x, float y) { return labJ_lum((int)floorf(x), (int)floorf(y)); }
static inline float labJ_sstep(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
static inline u32 labJ_scale(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }
struct labJ_Box { int x0, y0, x1, y1, w, h; };
// auto levels: the box's own darkest and brightest (2% and 98%) tones, so a dull picture still uses the whole range
static float labJ_lo = 0, labJ_hi = 1;
static void labJ_levels(int x0, int y0, int x1, int y1) {
    int hist[64] = { 0 }, n = 0, st = tmax(1, (int)sqrtf((float)(x1 - x0 + 1) * (y1 - y0 + 1) / 4000.f));
    for (int y = y0; y <= y1; y += st) for (int x = x0; x <= x1; x += st) { hist[lclampi((int)(labJ_lum(x, y) * 63.99f), 0, 63)]++; n++; }
    int a = 0, lo = 0, hi = 63; for (; lo < 63; lo++) { a += hist[lo]; if (a > n / 50) break; }
    a = 0; for (; hi > 0; hi--) { a += hist[hi]; if (a > n / 50) break; }
    labJ_lo = lo / 64.f; labJ_hi = tmax(labJ_lo + 0.15f, (hi + 1) / 64.f);
}
static inline float labJ_tone(int x, int y) { return lclampf((labJ_lum(x, y) - labJ_lo) / (labJ_hi - labJ_lo), 0, 1); }
static labJ_Box labJ_box(const LabCtx& c) {   // the dragged box, clipped to the canvas
    labJ_Box b; b.x0 = lclampi((int)floorf(tmin(c.sx, c.x)), 0, c.W - 1); b.x1 = lclampi((int)floorf(tmax(c.sx, c.x)), 0, c.W - 1);
    b.y0 = lclampi((int)floorf(tmin(c.sy, c.y)), 0, c.H - 1); b.y1 = lclampi((int)floorf(tmax(c.sy, c.y)), 0, c.H - 1);
    b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; return b;
}
// separable box blur of a float field (edges clamp); two passes give a soft bell
static std::vector<float> labJ_btmp;
static void labJ_blur(const float* src, float* dst, int w, int h, int r) {
    if (r < 1) { if (src != dst) memcpy(dst, src, sizeof(float) * (size_t)w * h); return; }
    labJ_btmp.resize((size_t)w * h); float* t = labJ_btmp.data(); float inv = 1.f / (2 * r + 1);
    for (int y = 0; y < h; y++) {
        const float* s = src + (size_t)y * w; float* o = t + (size_t)y * w; float acc = 0;
        for (int k = -r; k <= r; k++) acc += s[lclampi(k, 0, w - 1)];
        for (int x = 0; x < w; x++) { o[x] = acc * inv; acc += s[tmin(w - 1, x + r + 1)] - s[tmax(0, x - r)]; }
    }
    for (int x = 0; x < w; x++) {
        float acc = 0;
        for (int k = -r; k <= r; k++) acc += t[(size_t)lclampi(k, 0, h - 1) * w + x];
        for (int y = 0; y < h; y++) { dst[(size_t)y * w + x] = acc * inv; acc += t[(size_t)tmin(h - 1, y + r + 1) * w + x] - t[(size_t)tmax(0, y - r) * w + x]; }
    }
}
// pixels drawn for one frame only (a moving machine) are remembered and put back next frame
struct labJ_Px { size_t i; u32 c, f; };
static std::vector<labJ_Px> labJ_ov;
static void labJ_ovBlend(int x, int y, u32 c, float a) {
    if (!lin(x, y) || a <= 0 || selAt(x, y) <= 0) return;
    size_t i = (size_t)y * g_doc.w + x; Layer& L = *g_act.L; labJ_ov.push_back({ i, L.col[i], L.fx[i] }); lblend(x, y, c, a);
}
static void labJ_ovClear() {
    if (labJ_ov.empty() || !g_act.L) { labJ_ov.clear(); return; }
    Layer& L = *g_act.L; int W = g_doc.w;
    for (size_t k = labJ_ov.size(); k-- > 0;) { const labJ_Px& p = labJ_ov[k]; L.col[p.i] = p.c; L.fx[p.i] = p.f; ltouch((int)(p.i % W), (int)(p.i / W)); }
    labJ_ov.clear();
}
static void labJ_ovLine(float x0, float y0, float x1, float y1, u32 c, float a) {   // thin antialiased line into the one-frame overlay
    float dx = x1 - x0, dy = y1 - y0; int n = tmax(1, (int)ceilf(tmax(fabsf(dx), fabsf(dy))));
    for (int i = 0; i <= n; i++) {
        float t = (float)i / n, x = x0 + dx * t - .5f, y = y0 + dy * t - .5f; int ix = (int)floorf(x), iy = (int)floorf(y); float u = x - ix, v = y - iy;
        labJ_ovBlend(ix, iy, c, a * (1 - u) * (1 - v)); labJ_ovBlend(ix + 1, iy, c, a * u * (1 - v)); labJ_ovBlend(ix, iy + 1, c, a * (1 - u) * v); labJ_ovBlend(ix + 1, iy + 1, c, a * u * v);
    }
}

// ================================================================ 41 Overunder ================================================================
// Woven cloth: the warp (ink) runs down, the weft (paper) runs across; at each crossing the dark thread goes over the light one as often as
// the picture is dark there. The weave structure decides HOW the floats line up: plain checker, twill diagonals (denim), or scattered satin.
static const int labJ_bayer4[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };
static float labJ_weaveT(int v, int i, int j) {
    if (v == 1) return (labJ_bayer4[(j & 3) * 4 + (i & 3)] + .5f) / 16.f;
    if (v == 0) return ((((i - j) % 4) + 4) % 4 + (labJ_bayer4[((j >> 2) & 3) * 4 + ((i >> 2) & 3)] + .5f) / 16.f) / 4.f;   // 2/2 twill, finer tones by blocks
    return ((((i * 3 + j) % 8) + 8) % 8 + .5f) / 8.f;
}
static std::vector<u8> labJ_wv; static int labJ_wvN, labJ_wvM;
static inline bool labJ_warpUp(int i, int j) { i = lclampi(i, -1, labJ_wvN) + 1; j = lclampi(j, -1, labJ_wvM) + 1; return labJ_wv[(size_t)j * (labJ_wvN + 2) + i] != 0; }
static void labJ_weaveStep(LabCtx& c) {
    labJ_Box b = labJ_box(c); if (b.w < 3 || b.h < 3) return;
    int p = tmax(3, (int)lroundf(c.size)); labJ_wvN = (b.w + p - 1) / p; labJ_wvM = (b.h + p - 1) / p;
    labJ_wv.assign((size_t)(labJ_wvN + 2) * (labJ_wvM + 2), 0);
    float k = 0.6f + 1.8f * c.str; labJ_levels(b.x0, b.y0, b.x1, b.y1);
    for (int j = -1; j <= labJ_wvM; j++) for (int i = -1; i <= labJ_wvN; i++) {
        float s = 0; int n = 0;
        for (int sy = 0; sy < 3; sy++) for (int sx = 0; sx < 3; sx++) { s += labJ_tone(b.x0 + i * p + (sx * 2 + 1) * p / 6, b.y0 + j * p + (sy * 2 + 1) * p / 6); n++; }
        float D = 0.1f + 0.8f * lclampf((1.f - s / n - .5f) * k + .5f, 0, 1);   // never quite all one thread: it stays cloth
        labJ_wv[(size_t)(j + 1) * (labJ_wvN + 2) + i + 1] = D > labJ_weaveT(c.variant, i, j) ? 1 : 0;
    }
    u32 seed = c.seed;
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        int i = (x - b.x0) / p, j = (y - b.y0) / p, u = (x - b.x0) - i * p, v = (y - b.y0) - j * p;
        bool warp = labJ_warpUp(i, j);
        int across = warp ? u : v, along = warp ? v : u;
        bool prevUnder = warp ? !labJ_warpUp(i, j - 1) : labJ_warpUp(i - 1, j), nextUnder = warp ? !labJ_warpUp(i, j + 1) : labJ_warpUp(i + 1, j);
        float s = 0.5f + 0.5f * sinf(3.14159f * (across + .5f) / p);                       // round thread
        float dive = p * 0.4f;
        if (prevUnder) s *= 0.55f + 0.45f * labJ_sstep(0, dive, along + .5f);               // dips under its neighbour
        if (nextUnder) s *= 0.55f + 0.45f * labJ_sstep(0, dive, p - along - .5f);
        s *= 0.9f + 0.1f * sinf((across + along * (warp ? 1.f : -1.f)) * 6.2832f / tmax(2.f, p * 0.75f));   // twisted yarn
        int thread = warp ? i : j;
        s *= 1.f - 0.16f * lhash(thread, warp ? 7 : 13, seed) - 0.06f * lnoise(thread * 3.1f, (warp ? y : x) * 0.05f, seed + 5);   // slubs
        lpaint(x, y, 1.f, !warp);
        if (s < 1) lblend(x, y, HEX(0x000000), (1 - s) * (warp ? 0.85f : 0.6f)); else lblend(x, y, HEX(0xFFFFFF), (s - 1) * 2);
    });
}

// ================================================================ 42 Stillwater ================================================================
// Paper marbling. The picture is paint floating on water: drag a comb or stylus through it (the fluid follows the tines) or drop paint
// in (each drop pushes everything outward into rings). The whole stroke is one smooth warp of the picture, so lines stay crisp.
static std::vector<float> labJ_mx, labJ_my, labJ_mtx, labJ_mty;
static float labJ_mLastX, labJ_mLastY; static int labJ_mDrops;
static const float labJ_PAINT = -1e6f;
static void labJ_marbleBegin(LabCtx& c) {
    size_t n = (size_t)c.W * c.H; labJ_mx.resize(n); labJ_my.resize(n);
    for (int y = 0; y < c.H; y++) for (int x = 0; x < c.W; x++) { size_t i = (size_t)y * c.W + x; labJ_mx[i] = (float)x; labJ_my[i] = (float)y; }
    labJ_mLastX = -1e9f; labJ_mLastY = -1e9f; labJ_mDrops = 0;
}
static void labJ_mapAt(float qx, float qy, float& ox, float& oy) {   // the stroke's map at a fractional pixel position
    int W = g_doc.w, H = g_doc.h; qx = lclampf(qx, 0, W - 1.001f); qy = lclampf(qy, 0, H - 1.001f);
    int ix = (int)qx, iy = (int)qy; float u = qx - ix, v = qy - iy; int ix1 = tmin(W - 1, ix + 1), iy1 = tmin(H - 1, iy + 1);
    size_t a = (size_t)iy * W + ix, bb = (size_t)iy * W + ix1, cc = (size_t)iy1 * W + ix, d = (size_t)iy1 * W + ix1;
    if (labJ_mx[a] < -1e5f || labJ_mx[bb] < -1e5f || labJ_mx[cc] < -1e5f || labJ_mx[d] < -1e5f) {   // paint nearby: nearest
        size_t k = u < .5f ? (v < .5f ? a : cc) : (v < .5f ? bb : d); ox = labJ_mx[k]; oy = labJ_my[k]; return;
    }
    ox = (labJ_mx[a] * (1 - u) + labJ_mx[bb] * u) * (1 - v) + (labJ_mx[cc] * (1 - u) + labJ_mx[d] * u) * v;
    oy = (labJ_my[a] * (1 - u) + labJ_my[bb] * u) * (1 - v) + (labJ_my[cc] * (1 - u) + labJ_my[d] * u) * v;
}
// apply one small deformation to a region: inv(x, y, qx, qy) gives where the fluid at (x, y) came from, or returns an id >= 0 for new paint
template<class F> static void labJ_marbleWarp(int x0, int y0, int x1, int y1, F inv) {
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(g_doc.w - 1, x1); y1 = tmin(g_doc.h - 1, y1); if (x0 > x1 || y0 > y1) return;
    int w = x1 - x0 + 1, h = y1 - y0 + 1; labJ_mtx.resize((size_t)w * h); labJ_mty.resize((size_t)w * h);
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float qx, qy; int id = inv(x, y, qx, qy); size_t k = (size_t)(y - y0) * w + (x - x0);
        if (id >= 0) { labJ_mtx[k] = labJ_PAINT - id; labJ_mty[k] = 0; } else labJ_mapAt(qx, qy, labJ_mtx[k], labJ_mty[k]);
    }
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        size_t k = (size_t)(y - y0) * w + (x - x0), i = (size_t)y * g_doc.w + x; float mx = labJ_mtx[k], my = labJ_mty[k];
        if (mx == labJ_mx[i] && my == labJ_my[i]) continue;
        labJ_mx[i] = mx; labJ_my[i] = my;
        if (mx < -1e5f) { int id = (int)lroundf(labJ_PAINT - mx); lpaint(x, y, 1.f, (id & 1) != 0); }
        else lsetfx(x, y, lsample(mx + .5f, my + .5f), lsrcfx((int)lroundf(mx), (int)lroundf(my)));
    }
}
static void labJ_marbleDrop(float cx, float cy, float a, int id) {
    float Ro = a * 7.f;
    labJ_marbleWarp((int)floorf(cx - Ro), (int)floorf(cy - Ro), (int)ceilf(cx + Ro), (int)ceilf(cy + Ro), [&](int x, int y, float& qx, float& qy) -> int {
        float dx = x - cx, dy = y - cy, R = sqrtf(dx * dx + dy * dy);
        if (R < a) return id;
        float k = sqrtf(1.f - a * a / (R * R)), w = 1.f - labJ_sstep(Ro * 0.75f, Ro, R); k = 1.f - (1.f - k) * w;
        qx = cx + dx * k; qy = cy + dy * k; return -1;
    });
}
static void labJ_marbleStep(LabCtx& c) {
    if (c.variant == 2) {   // Drops: rings of the two colours, each new drop pushing the old ones out
        float dx = c.x - labJ_mLastX, dy = c.y - labJ_mLastY, a = c.r * (0.35f + 0.5f * c.str) * (0.7f + 0.5f * lrand());
        if (dx * dx + dy * dy < (c.r * 0.7f) * (c.r * 0.7f)) return;
        labJ_mLastX = c.x; labJ_mLastY = c.y; labJ_marbleDrop(c.x, c.y, a, labJ_mDrops++ & 1); return;
    }
    if (c.step == 0) {   // the press drops a stone of paint first: rings of your two colours, ready to be combed
        float a = c.r * (0.3f + 0.4f * c.str);
        labJ_marbleDrop(c.x, c.y, a, 0); labJ_marbleDrop(c.x, c.y, a * 0.72f, 1); labJ_marbleDrop(c.x, c.y, a * 0.45f, 0); return;
    }
    float mx = c.x - c.px, my = c.y - c.py, L = sqrtf(mx * mx + my * my); if (L < 0.01f) return;
    mx /= L; my /= L; float nx = -my, ny = mx;
    int tines = c.variant == 0 ? 3 + (int)lroundf(c.str * 9) : 1;
    float spacing = c.size / tines, s = c.variant == 0 ? tmax(1.2f, spacing * 0.28f) : tmax(2.f, c.r * (0.2f + 0.3f * c.str));
    int n = tmax(1, (int)ceilf(L / (s * 0.5f))); float Ls = L / n;
    float ext = s * 3.2f, half = (tines - 1) * spacing * 0.5f;
    for (int k = 0; k < n; k++) {
        float bx = c.px + mx * Ls * (k + 1), by = c.py + my * Ls * (k + 1);
        float ex = fabsf(nx) * half + ext, ey = fabsf(ny) * half + ext;
        labJ_marbleWarp((int)floorf(bx - ex), (int)floorf(by - ey), (int)ceilf(bx + ex), (int)ceilf(by + ey), [&](int x, int y, float& qx, float& qy) -> int {
            float px = x - bx, py = y - by, along = px * mx + py * my, acr = px * nx + py * ny, d = 0;
            if (fabsf(along) > ext || fabsf(acr) > half + ext) { qx = (float)x; qy = (float)y; return -1; }
            for (int t = 0; t < tines; t++) { float o = acr - (t * spacing - half); d += expf(-(o * o + along * along) / (2 * s * s)); }
            d = tmin(d, 1.f) * Ls * 0.65f; qx = x - mx * d; qy = y - my * d; return -1;   // (the fluid lags behind the tine)
        });
    }
}

// ================================================================ 43 Taut ================================================================
// Pins across a black board and ONE thread: it hops from pin to nearby pin wherever the picture is bright, piling up there; where the
// picture is dark the board stays bare (the thread runs behind the board to the next bright spot).
static std::vector<float> labJ_tpx, labJ_tpy, labJ_tres;
static int labJ_tnx, labJ_tny, labJ_tcur, labJ_tsegs, labJ_tdone, labJ_trw, labJ_trh, labJ_tq; static float labJ_tsp; static labJ_Box labJ_tb; static bool labJ_tfin;
static inline float& labJ_tR(float x, float y) {
    int gx = lclampi((int)((x - labJ_tb.x0) / labJ_tq), 0, labJ_trw - 1), gy = lclampi((int)((y - labJ_tb.y0) / labJ_tq), 0, labJ_trh - 1);
    return labJ_tres[(size_t)gy * labJ_trw + gx];
}
static float labJ_tScore(int a, int b) {
    float x0 = labJ_tpx[a], y0 = labJ_tpy[a], x1 = labJ_tpx[b], y1 = labJ_tpy[b], dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy);
    int n = tmax(2, (int)(len / labJ_tq * 1.5f)); float s = 0, mn = 1e9f;
    for (int i = 1; i < n; i++) { float t = (float)i / n, r = labJ_tR(x0 + dx * t, y0 + dy * t); s += r; mn = tmin(mn, r); }
    return 0.4f * s / (n - 1) + 0.6f * mn;   // one dark patch on the way is enough to refuse the chord
}
static void labJ_tautPins(bool final) {
    for (size_t i = 0; i < labJ_tpx.size(); i++) {
        int x = (int)labJ_tpx[i], y = (int)labJ_tpy[i];
        if (labJ_tsp >= 7) { lset(x, y, HEX(0x9A9A9A)); lset(x + 1, y, HEX(0x5A5A5A)); lset(x, y + 1, HEX(0x5A5A5A)); lset(x + 1, y + 1, HEX(0x303030)); if (final) lset(x, y, HEX(0xF0F0F0)); }
        else lset(x, y, final ? HEX(0xB8B8B8) : HEX(0x707070));
    }
}
static u32 labJ_tColor(LabCtx& c, float x, float y) {
    if (c.variant == 0) return HEX(0xF2EEE4);
    u32 s = lsrc((int)x, (int)y); return lmix(s, HEX(0xFFFFFF), 0.25f);
}
static void labJ_tautStep(LabCtx& c) {
    if (c.step == 0) {
        labJ_tb = labJ_box(c); labJ_tfin = true; if (labJ_tb.w < 6 || labJ_tb.h < 6) { c.done = true; return; }
        labJ_Box b = labJ_tb; labJ_tsp = tmax(3.f, c.size); labJ_tq = tmax(2, (int)lroundf(labJ_tsp / 3.f));
        labJ_tnx = tmax(2, (int)(b.w / labJ_tsp) + 1); labJ_tny = tmax(2, (int)(b.h / (labJ_tsp * 0.866f)) + 1);
        labJ_tpx.clear(); labJ_tpy.clear();
        for (int j = 0; j < labJ_tny; j++) for (int i = 0; i < labJ_tnx; i++) {
            float x = b.x0 + 1 + (i + (j & 1) * 0.5f) * labJ_tsp + lrands() * labJ_tsp * 0.18f, y = b.y0 + 1 + j * labJ_tsp * 0.866f + lrands() * labJ_tsp * 0.18f;
            labJ_tpx.push_back(lclampf(x, (float)b.x0, (float)b.x1 - 1)); labJ_tpy.push_back(lclampf(y, (float)b.y0, (float)b.y1 - 1));
        }
        labJ_trw = (b.w + labJ_tq - 1) / labJ_tq; labJ_trh = (b.h + labJ_tq - 1) / labJ_tq; labJ_tres.assign((size_t)labJ_trw * labJ_trh, 0);
        float gam = 0.6f - 0.45f * c.str; labJ_levels(b.x0, b.y0, b.x1, b.y1);
        for (int gy = 0; gy < labJ_trh; gy++) for (int gx = 0; gx < labJ_trw; gx++) {
            float s = 0; int n = 0;
            for (int yy = 0; yy < labJ_tq; yy++) for (int xx = 0; xx < labJ_tq; xx++) { s += labJ_tone(b.x0 + gx * labJ_tq + xx, b.y0 + gy * labJ_tq + yy); n++; }
            labJ_tres[(size_t)gy * labJ_trw + gx] = powf(labJ_sstep(gam, 1.f, s / n), 1.3f) * 3.2f;
        }
#ifdef LABJ_DBG
        for (int gy = 0; gy < labJ_trh; gy += 2) { for (int gx = 0; gx < labJ_trw; gx++) fputc(" .:-=+*#%@"[lclampi((int)(labJ_tres[(size_t)gy * labJ_trw + gx] * 3.5f), 0, 9)], stderr); fputc('\n', stderr); }
        fprintf(stderr, "lo %f hi %f str %f\n", labJ_lo, labJ_hi, c.str);
#endif
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { int n = (int)(lhash(x, y, c.seed) * 7); lset(x, y, lrgb(8 + n, 8 + n, 10 + n)); });
        labJ_tautPins(false);
        labJ_tcur = 0; float best = -1; for (int k = 0; k < 60; k++) { int p = lrandi((int)labJ_tpx.size()); float r = labJ_tR(labJ_tpx[p], labJ_tpy[p]); if (r > best) { best = r; labJ_tcur = p; } }
        labJ_tsegs = tmin(12000, (int)labJ_tpx.size() * 7); labJ_tdone = 0; labJ_tfin = false;
        return;
    }
    if (labJ_tfin) { c.done = true; return; }
    int target = c.held ? 0 : (int)(labJ_tsegs * tmin(1.f, c.t / 2.6f)); if (c.t >= 2.6f) target = labJ_tsegs;
    int R = 3; float thresh = 0.25f;
    while (labJ_tdone < target) {
        int ci = labJ_tcur % labJ_tnx, cj = labJ_tcur / labJ_tnx, best = -1; float bs = thresh;
        for (int dj = -R; dj <= R; dj++) for (int di = -R; di <= R; di++) {
            int i = ci + di, j = cj + dj; if ((di | dj) == 0 || i < 0 || j < 0 || i >= labJ_tnx || j >= labJ_tny || di * di + dj * dj > R * R + 1) continue;
            int p = j * labJ_tnx + i; float s = labJ_tScore(labJ_tcur, p) * (1.f + 0.05f * lrand()); if (s > bs) { bs = s; best = p; }
        }
        if (best < 0) {   // nothing bright left near this pin: the thread goes round the back to the brightest pin we can find
            float bv = thresh * 1.5f; int bp = -1;
            for (int k = 0; k < 80; k++) { int p = lrandi((int)labJ_tpx.size()); float r = labJ_tR(labJ_tpx[p], labJ_tpy[p]); if (r > bv) { bv = r; bp = p; } }
            labJ_tdone++;
            if (bp < 0) { labJ_tdone += 8; if (labJ_tdone >= labJ_tsegs) break; continue; }
            labJ_tcur = bp; continue;
        }
        float x0 = labJ_tpx[labJ_tcur], y0 = labJ_tpy[labJ_tcur], x1 = labJ_tpx[best], y1 = labJ_tpy[best];
        float dx = x1 - x0, dy = y1 - y0, len = sqrtf(dx * dx + dy * dy); int n = tmax(2, (int)(len / labJ_tq * 1.5f));
        int lgx = -1, lgy = -1;
        for (int i = 0; i <= n; i++) {
            float t = (float)i / n, x = x0 + dx * t, y = y0 + dy * t; int gx = (int)((x - labJ_tb.x0) / labJ_tq), gy = (int)((y - labJ_tb.y0) / labJ_tq);
            if (gx == lgx && gy == lgy) continue;
            lgx = gx; lgy = gy; float& r = labJ_tR(x, y); r = tmax(r - 0.7f, -0.5f);
        }
        if (c.variant == 2) lpaintLine(x0 + .5f, y0 + .5f, x1 + .5f, y1 + .5f, 0.35f, 0.6f);
        else lblendLine(x0 + .5f, y0 + .5f, x1 + .5f, y1 + .5f, 0.35f, labJ_tColor(c, (x0 + x1) / 2, (y0 + y1) / 2), 0.55f);
        labJ_tcur = best; labJ_tdone++;
    }
    if (labJ_tdone >= labJ_tsegs) { labJ_tautPins(true); labJ_tfin = true; c.done = true; }
}
static void labJ_tautEnd(LabCtx&) { if (!labJ_tfin && !labJ_tpx.empty()) labJ_tautPins(true); labJ_tfin = true; }

// ================================================================ 44 Lather ================================================================
// Soap foam. Rub it on: bubbles froth up along the stroke, and each bubble's skin is as thick as the picture under it is bright,
// so the picture comes back as thin-film interference colours (black film where it's dark, then silver, gold, magenta, blue, green...).
static u32 labJ_film[512]; static bool labJ_filmOk = false;
static void labJ_filmInit() {   // thickness 0..1200 nm -> reflected colour of a soap film (a few wavelengths against rough eye curves)
    if (labJ_filmOk) return;
    labJ_filmOk = true;
    float wr = 0, wg = 0, wb = 0;
    auto cmf = [](float l, float& r, float& g, float& b) {
        r = expf(-powf((l - 605) / 42, 2)) + 0.25f * expf(-powf((l - 445) / 22, 2)); g = expf(-powf((l - 548) / 45, 2)); b = expf(-powf((l - 452) / 30, 2));
    };
    for (int l = 390; l <= 710; l += 8) { float r, g, b; cmf((float)l, r, g, b); wr += r; wg += g; wb += b; }
    for (int i = 0; i < 512; i++) {
        float d = i * 1200.f / 511, R = 0, G = 0, B = 0;
        for (int l = 390; l <= 710; l += 8) { float r, g, b; cmf((float)l, r, g, b); float s = sinf(2 * 3.14159f * 1.33f * d / l); float I = s * s; R += I * r; G += I * g; B += I * b; }
        R = R / wr * 1.7f; G = G / wg * 1.7f; B = B / wb * 1.7f;
        float m = (R + G + B) / 3; R = m + (R - m) * 1.6f; G = m + (G - m) * 1.6f; B = m + (B - m) * 1.6f;   // a little more vivid
        labJ_film[i] = lrgb((int)(powf(lclampf(R, 0, 1), 0.8f) * 255), (int)(powf(lclampf(G, 0, 1), 0.8f) * 255), (int)(powf(lclampf(B, 0, 1), 0.8f) * 255));
    }
}
struct labJ_Bub { float x, y, r; };
static std::vector<labJ_Bub> labJ_bubs;
static void labJ_latherBegin(LabCtx&) { labJ_filmInit(); labJ_bubs.clear(); }
static void labJ_bubble(LabCtx& c, float cx, float cy, float rb) {
    float op = 0.45f + 0.5f * c.str; u32 sd = c.seed + (u32)labJ_bubs.size() * 7; float lc = labJ_lumf(cx, cy);
    ldisc(cx, cy, rb + 1, [&](int x, int y, float) {
        float dx = (x + .5f - cx) / rb, dy = (y + .5f - cy) / rb, d = sqrtf(dx * dx + dy * dy); if (d > 1.f + 1.f / rb) return;
        float edge = lclampf((1.f - d) * rb + .5f, 0, 1), nz = sqrtf(tmax(0.f, 1 - d * d));
        float th = 40 + (labJ_lum(x, y) * 0.35f + lc * 0.65f) * 520.f;
        th += 90.f * (lfbm(x * 0.07f + dx * 1.5f, y * 0.07f + dy * 0.8f, sd) - .5f);           // swirls in the skin
        th *= 0.72f + 0.28f * (dy + 1);                                                         // drains downward: thinner on top
        u32 f = labJ_film[lclampi((int)(th / 1200.f * 511), 0, 511)];
        float a = op * (0.55f + 0.45f * (1 - nz)) * edge;
        lblend(x, y, f, a);
        if (d > 0.86f) lblend(x, y, labJ_scale(f, 0.45f), 0.55f * labJ_sstep(0.86f, 0.97f, d) * edge);   // the rim
        float hx = dx + 0.38f, hy = dy + 0.42f, h = 1.f - sqrtf(hx * hx * 1.6f + hy * hy) / 0.24f;     // window highlight
        if (h > 0) lblend(x, y, HEX(0xFFFFFF), tmin(1.f, h * 2.5f) * 0.9f);
        float gx = dx - 0.42f, gy = dy - 0.45f, g2 = 1.f - sqrtf(gx * gx + gy * gy) / 0.14f;
        if (g2 > 0) lblend(x, y, HEX(0xFFFFFF), g2 * 0.35f);
    });
}
static void labJ_latherStep(LabCtx& c) {
    int tries = c.step == 0 ? 60 : 30;
    for (int k = 0; k < tries; k++) {
        float ang = lrand() * 6.2832f, dist = sqrtf(lrand()) * c.r, rb = tmax(1.5f, c.r * (0.06f + 0.55f * powf(lrand(), 1.6f)));
        float x = c.x + cosf(ang) * dist, y = c.y + sinf(ang) * dist; bool ok = true;
        for (const labJ_Bub& o : labJ_bubs) { float dx = o.x - x, dy = o.y - y, m = (o.r + rb) * 0.8f; if (dx * dx + dy * dy < m * m) { ok = false; break; } }
        if (!ok) continue;
        labJ_bubs.push_back({ x, y, rb }); labJ_bubble(c, x, y, rb);
        if (labJ_bubs.size() > 6000) labJ_bubs.erase(labJ_bubs.begin(), labJ_bubs.begin() + 1000);
    }
}

// ================================================================ 45 Blind ================================================================
// Blind embossing: no ink at all. The picture's darkness becomes how far the paper is pressed up, and one lamp from the top left lights
// the relief. A plate mark is pressed around the edge, like a real intaglio sheet.
static std::vector<float> labJ_h, labJ_h2;
static void labJ_blindStep(LabCtx& c) {
    labJ_Box b = labJ_box(c); if (b.w < 6 || b.h < 6) return;
    int w = b.w, h = b.h; labJ_h.resize((size_t)w * h); labJ_h2.resize(labJ_h.size());
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float d = 1.f - labJ_lum(b.x0 + x, b.y0 + y);
        if (c.variant == 2) d = floorf(d * 3.99f) / 3.f;   // Die: flat terraces
        labJ_h[(size_t)y * w + x] = c.variant == 1 ? -d : d;
    }
    int br = tmax(1, (int)lroundf(c.size / 14.f)); labJ_blur(labJ_h.data(), labJ_h2.data(), w, h, br); labJ_blur(labJ_h2.data(), labJ_h.data(), w, h, br);
    int pm = tmin(tmin(w, h) / 10, 6);   // plate mark: the plate presses the paper down inside a rectangle
    if (pm >= 2) for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float e = (float)tmin(tmin(x, w - 1 - x), tmin(y, h - 1 - y));
        labJ_h[(size_t)y * w + x] -= 0.12f * labJ_sstep(pm * 0.2f, pm * 1.0f, e);
    }
    float depth = 3.f + 16.f * c.str, lx = -0.55f, ly = -0.65f, lz = 0.52f;
    float ll = sqrtf(lx * lx + ly * ly + lz * lz); lx /= ll; ly /= ll; lz /= ll;
    u32 paper = c.c2; if (lluma(paper) < 160) paper = HEX(0xF4F1EA);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        auto H_ = [&](int xx, int yy) { return labJ_h[(size_t)lclampi(yy, 0, h - 1) * w + lclampi(xx, 0, w - 1)]; };
        float gx = (H_(x + 1, y) - H_(x - 1, y)) * 0.5f * depth, gy = (H_(x, y + 1) - H_(x, y - 1)) * 0.5f * depth;
        float nx = -gx, ny = -gy, nz = 1.f, nl = sqrtf(nx * nx + ny * ny + nz * nz);
        float sh = (nx * lx + ny * ly + nz * lz) / nl / lz;   // 1 on flat paper
        float fib = 0.97f + 0.03f * lfbm(x * 0.9f, y * 0.25f, c.seed) + 0.02f * (lhash(b.x0 + x, b.y0 + y, c.seed) - .5f);
        float v = sh * fib;
        u32 flat = labJ_scale(paper, 0.9f), col = v <= 1 ? labJ_scale(flat, 0.5f + 0.5f * tmax(0.f, v)) : lmix(flat, HEX(0xFFFFFF), lclampf((v - 1) * 4, 0, 1));   // flat paper a touch grey so the lit slopes can shine
        if (v < 1) col = lmix(col, lmix(col, HEX(0x6070A0), 0.35f), (1 - v) * 0.6f);   // cool shadows
        lset(b.x0 + x, b.y0 + y, col);
    }
}

// ================================================================ 46 Epicycle ================================================================
// Every outline in the box becomes ONE closed loop drawn by a chain of turning circles (a Fourier series). After you let go the
// machines turn and draw; the chain of circles is left behind, faint, where it stopped. Strength: how many circles per chain.
struct labJ_Term { int k; float re, im, amp; };
struct labJ_Loop { float c0x, c0y; std::vector<labJ_Term> t; float done; float lx, ly; int steps; std::vector<u8> rim; };   // rim: parts that only run along the box edge (not drawn)
static std::vector<labJ_Loop> labJ_loops; static labJ_Box labJ_eb;
static std::vector<int> labJ_lab, labJ_q;
static void labJ_loopAt(const labJ_Loop& L, float tau, float& x, float& y) {
    x = L.c0x; y = L.c0y;
    for (const labJ_Term& t : L.t) { float a = 6.2831853f * t.k * tau, cs = cosf(a), sn = sinf(a); x += t.re * cs - t.im * sn; y += t.re * sn + t.im * cs; }
}
static void labJ_epiFind(LabCtx& c) {
    labJ_Box b = labJ_eb; int w = b.w, h = b.h; size_t N = (size_t)w * h;
    labJ_lab.assign(N, -1); labJ_loops.clear();
    struct Reg { int area, start; bool edge; }; std::vector<Reg> regs;
    // shapes = areas the flood can cross without meeting a sharp colour step (smooth gradients stay one shape, edges split them)
    std::vector<float> C[3], T2(N); int br = tmax(1, (int)(sqrtf((float)N) / 160));
    for (int ch = 0; ch < 3; ch++) {
        C[ch].resize(N);
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            u32 col = lsrc(b.x0 + x, b.y0 + y); float a = CA(col) / 255.f, v = (ch == 0 ? CR(col) : ch == 1 ? CG(col) : CB(col)) / 255.f;
            C[ch][(size_t)y * w + x] = 1.f - a + a * v;   // clear = white paper
        }
        labJ_blur(C[ch].data(), T2.data(), w, h, br); labJ_blur(T2.data(), C[ch].data(), w, h, br);
    }
    auto near_ = [&](size_t p, size_t q) { return fabsf(C[0][p] - C[0][q]) + fabsf(C[1][p] - C[1][q]) + fabsf(C[2][p] - C[2][q]) < 0.11f; };
    for (size_t s = 0; s < N; s++) {
        if (labJ_lab[s] >= 0) continue;
        int id = (int)regs.size(); labJ_q.clear(); labJ_q.push_back((int)s); labJ_lab[s] = id;
        int area = 0; bool edge = false;
        for (size_t qi = 0; qi < labJ_q.size(); qi++) {
            int p = labJ_q[qi], x = p % w, y = p / w; area++; if (x == 0 || y == 0 || x == w - 1 || y == h - 1) edge = true;
            const int ox[4] = { 1, -1, 0, 0 }, oy[4] = { 0, 0, 1, -1 };
            for (int k = 0; k < 4; k++) {
                int nx = x + ox[k], ny = y + oy[k]; if (nx < 0 || ny < 0 || nx >= w || ny >= h) continue; int np = ny * w + nx; if (labJ_lab[np] >= 0) continue;
                if (!near_((size_t)np, (size_t)p)) continue;
                labJ_lab[np] = id; labJ_q.push_back(np);
            }
        }
        regs.push_back({ area, (int)s, edge });
    }
#ifdef LABJ_DBG
    for (auto& r : regs) if (r.area > 20) fprintf(stderr, "reg area %d start %d edge %d\n", r.area, r.start, (int)r.edge);
#endif
    std::vector<int> order(regs.size()); for (size_t i = 0; i < order.size(); i++) order[i] = (int)i;
    std::sort(order.begin(), order.end(), [&](int a, int b2) { return regs[a].area > regs[b2].area; });
    int K = 2 + (int)lroundf(c.str * 24), minA = tmax(24, (int)(N / 600));
    const int dxs[8] = { 1, 1, 0, -1, -1, -1, 0, 1 }, dys[8] = { 0, 1, 1, 1, 0, -1, -1, -1 };
    std::vector<float> px, py; bool bgSkipped = false;
    for (int oi = 0; oi < (int)order.size() && (int)labJ_loops.size() < 32; oi++) {
        const Reg& R = regs[order[oi]]; if (R.area < minA) break;
        if (R.edge && (!bgSkipped || R.area > (int)(N * 0.5f))) { bgSkipped = true; continue; }   // the biggest region on the edge is the background
        int id = order[oi]; auto in = [&](int x, int y) { return x >= 0 && y >= 0 && x < w && y < h && labJ_lab[(size_t)y * w + x] == id; };
        int sx = R.start % w, sy = R.start / w, cx = sx, cy = sy, bd = 4; px.clear(); py.clear();
        for (int guard = 0; guard < 40000; guard++) {
            px.push_back(cx + .5f); py.push_back(cy + .5f); int nd = -1;
            for (int k = 1; k <= 8; k++) { int d = (bd + k) & 7; if (in(cx + dxs[d], cy + dys[d])) { nd = d; break; } }
            if (nd < 0) break;
            int bx = cx + dxs[(nd + 7) & 7], by = cy + dys[(nd + 7) & 7]; cx += dxs[nd]; cy += dys[nd];
            for (int d = 0; d < 8; d++) if (cx + dxs[d] == bx && cy + dys[d] == by) { bd = d; break; }
            if (cx == sx && cy == sy && px.size() > 2) break;
        }
#ifdef LABJ_DBG
        fprintf(stderr, "loop id %d len %d\n", id, (int)px.size());
#endif
        if (px.size() < 8) continue;
        // resample by arc length
        int n = (int)px.size(); std::vector<float> acc(n + 1, 0);
        for (int i = 0; i < n; i++) { int j = (i + 1) % n; acc[i + 1] = acc[i] + sqrtf((px[j] - px[i]) * (px[j] - px[i]) + (py[j] - py[i]) * (py[j] - py[i])); }
        const int M = 256; float per = acc[n]; std::vector<float> zx(M), zy(M); int seg = 0;
        for (int m = 0; m < M; m++) {
            float s = per * m / M; while (seg < n - 1 && acc[seg + 1] < s) seg++;
            float f = acc[seg + 1] > acc[seg] ? (s - acc[seg]) / (acc[seg + 1] - acc[seg]) : 0; int j = (seg + 1) % n;
            zx[m] = px[seg] + (px[j] - px[seg]) * f; zy[m] = py[seg] + (py[j] - py[seg]) * f;
        }
        labJ_Loop L; L.c0x = 0; L.c0y = 0; L.rim.assign(M, 0);
        for (int m = 0; m < M; m++) L.rim[m] = (zx[m] < 1.6f || zy[m] < 1.6f || zx[m] > w - 1.6f || zy[m] > h - 1.6f) ? 1 : 0;
        for (int k = -K; k <= K; k++) {
            float re = 0, im = 0;
            for (int m = 0; m < M; m++) { float a = -6.2831853f * k * m / M, cs = cosf(a), sn = sinf(a); re += zx[m] * cs - zy[m] * sn; im += zx[m] * sn + zy[m] * cs; }
            re /= M; im /= M;
            if (k == 0) { L.c0x = re + b.x0; L.c0y = im + b.y0; continue; }
            L.t.push_back({ k, re, im, sqrtf(re * re + im * im) });
        }
        std::sort(L.t.begin(), L.t.end(), [](const labJ_Term& a, const labJ_Term& b2) { return a.amp > b2.amp; });
        L.done = 0; labJ_loopAt(L, 0, L.lx, L.ly); L.steps = tmax(120, (int)(per * 2)); labJ_loops.push_back(L);
    }
}
static void labJ_epiStep(LabCtx& c) {
    int v = c.variant; float lw = tmax(0.45f, c.size / 20.f);
    u32 ink = v == 0 ? HEX(0xF4F7FF) : HEX(0xEDEDE4), ghost = v == 0 ? HEX(0x9DB8F0) : v == 1 ? HEX(0xB0B8B0) : c.c1;
    if (c.step == 0) {
        labJ_eb = labJ_box(c); labJ_ov.clear(); if (labJ_eb.w < 8 || labJ_eb.h < 8) { labJ_loops.clear(); c.done = true; return; }
        labJ_epiFind(c); labJ_Box b = labJ_eb;
        if (v == 0) lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {   // blueprint paper with its faint grid
            float n = lfbm(x * 0.05f, y * 0.05f, c.seed) * 14; u32 col = lrgb(22 + (int)n, 58 + (int)n, 140 + (int)n);
            if ((x - b.x0) % 12 == 0 || (y - b.y0) % 12 == 0) col = lmix(col, HEX(0x6F8FD0), 0.22f);
            lset(x, y, col);
        });
        if (v == 1) lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { float n = lfbm(x * 0.08f, y * 0.08f, c.seed) * 16 + lhash(x, y, c.seed) * 6; lset(x, y, lrgb(28 + (int)n, 40 + (int)n, 34 + (int)n)); });
        return;
    }
    labJ_ovClear();
    float tau = c.held ? 0 : tmin(1.f, c.t / 2.8f);
    for (labJ_Loop& L : labJ_loops) {
        int s0 = (int)(L.done * L.steps), s1 = (int)(tau * L.steps);
        for (int s = s0 + 1; s <= s1; s++) {
            float x, y; labJ_loopAt(L, (float)s / L.steps, x, y);
            int m = (int)((float)s / L.steps * L.rim.size()) % (int)L.rim.size();
            if (L.rim[m]) { L.lx = x; L.ly = y; continue; }   // where a shape is cut by the box edge, the pen lifts
            if (v == 2) lpaintLine(L.lx, L.ly, x, y, lw, 1.f); else lblendLine(L.lx, L.ly, x, y, lw, ink, v == 1 ? 0.7f + 0.3f * lhash(s, 3, c.seed) : 0.95f);
            L.lx = x; L.ly = y;
        }
        L.done = tau;
        // the machine: circles riding on circles
        float x = L.c0x, y = L.c0y; int shown = 0;
        for (const labJ_Term& t : L.t) {
            float a = 6.2831853f * t.k * tau, nx = x + t.re * cosf(a) - t.im * sinf(a), ny = y + t.re * sinf(a) + t.im * cosf(a);
            if (t.amp >= 1.2f && shown < 24) {
                int segs = tmax(12, (int)(t.amp * 1.2f));
                for (int k = 0; k < segs; k++) { float a0 = 6.2832f * k / segs, a1 = 6.2832f * (k + 1) / segs; labJ_ovLine(x + cosf(a0) * t.amp, y + sinf(a0) * t.amp, x + cosf(a1) * t.amp, y + sinf(a1) * t.amp, ghost, 0.3f); }
                labJ_ovLine(x, y, nx, ny, ghost, 0.6f); shown++;
            }
            x = nx; y = ny;
        }
        labJ_ovBlend((int)x, (int)y, HEX(0xFFFFFF), 1.f);
    }
    if (tau >= 1.f) { labJ_ov.clear(); c.done = true; }   // keep the last frame's circles as a faint ghost
}
static void labJ_epiEnd(LabCtx&) { labJ_ov.clear(); labJ_loops.clear(); }

// ================================================================ 47 Photofinish ================================================================
// A finish-line camera: the slit is under the cursor, and the film rolls out from where you pressed at a steady speed. Hold still and
// everything smears into streaks; move with the film and you copy; faster squashes, slower stretches, backwards mirrors.
static float labJ_pfF, labJ_pfX, labJ_pfY;
static void labJ_pfStep(LabCtx& c) {
    if (c.step == 0) { labJ_pfF = 0; labJ_pfX = c.x; labJ_pfY = c.y; }
    float speed = 40.f + c.str * 260.f, nf = labJ_pfF + speed * tmax(c.dt, 1.f / 120);
    int R = tmax(2, (int)c.r), dir = c.variant;
    float maxLen = dir == 0 ? c.W - c.sx : dir == 1 ? c.sx + 1 : dir == 2 ? c.H - c.sy : c.sy + 1;
    if (labJ_pfF >= maxLen) return;
    for (int k = (int)ceilf(labJ_pfF); k < nf && k < maxLen; k++) {
        float f = (k - labJ_pfF) / tmax(0.001f, nf - labJ_pfF), slx = labJ_pfX + (c.x - labJ_pfX) * f, sly = labJ_pfY + (c.y - labJ_pfY) * f;
        int ix = (int)floorf(slx), iy = (int)floorf(sly), ox = (int)floorf(c.sx), oy = (int)floorf(c.sy);
        float tsec = k / speed, tprev = (k - 1) / speed; bool tick = k > 0 && floorf(tsec * 10) != floorf(tprev * 10), big = k > 0 && floorf(tsec) != floorf(tprev);
        for (int j = -R; j <= R; j++) {
            int fx, fy, sx, sy;
            if (dir < 2) { fx = dir == 0 ? ox + k : ox - k; fy = oy + j; sx = ix; sy = iy + j; }
            else { fy = dir == 2 ? oy + k : oy - k; fx = ox + j; sx = ix + j; sy = iy; }
            lcopy(fx, fy, sx, sy);
            int fromEdge = R - j;   // the time scale runs along one edge of the strip
            if (tick && fromEdge < (big ? 7 : 3)) lset(fx, fy, HEX(0xFFFFFF));
            else if (fromEdge < 1) lset(fx, fy, HEX(0x101010));
        }
        if (big && R >= 8) {
            char lab[8]; snprintf(lab, sizeof lab, "%d", (int)floorf(tsec + 0.001f));
            float tx = dir < 2 ? (float)(dir == 0 ? ox + k + 2 : ox - k - 5) : (float)(ox + R - 12), ty = dir < 2 ? (float)(oy + R - 12) : (float)(dir == 2 ? oy + k + 2 : oy - k - 7);
            ltext(tx + 1, ty + 1, 1, lab, [&](int x, int y) { lset(x, y, HEX(0x000000)); });
            ltext(tx, ty, 1, lab, [&](int x, int y) { lset(x, y, HEX(0xFFFFFF)); });
        }
    }
    labJ_pfF = nf; labJ_pfX = c.x; labJ_pfY = c.y;
}

// ================================================================ 48 Overstrike ================================================================
// Typed, not drawn. The box becomes a typed page: light places get a dot or a letter of the classic typing-test sentence, darker places
// are struck again and again on top (o, X, M, W, #, @), in the black half of the ribbon or the red half where the picture is red.
static float labJ_glyph(char ch, float gx, float gy) {   // coverage of a UI-font glyph at a fractional glyph-pixel position
    const Glyph& g = glyphOf((u8)ch); if (g.w <= 0 || g.px.empty()) return 0;
    gx -= .5f; gy -= .5f; int x0 = (int)floorf(gx), y0 = (int)floorf(gy); float u = gx - x0, v = gy - y0, s = 0;
    for (int k = 0; k < 4; k++) {
        int x = x0 + (k & 1), y = y0 + (k >> 1); if (x < 0 || y < 0 || x >= g.w || y >= FONT_H) continue;
        if (g.px[(size_t)y * g.w + x]) s += ((k & 1) ? u : 1 - u) * ((k >> 1) ? v : 1 - v);
    }
    return s;
}
static void labJ_typeStep(LabCtx& c) {
    labJ_Box b = labJ_box(c); if (b.w < 6 || b.h < 6) return;
    static const char* text = "now is the time for all good men to come to the aid of the party. ";
    static const char* stacks[8] = { "", ".", ":", "*", "*o", "*X", "MWX", "MW#@" };   // '*' = the next letter of the sentence
    float ch = tmax(6.f, c.size), sc = ch / 13.f, cw = tmax(4.f, roundf(6.5f * sc));
    int cols = tmax(1, (int)(b.w / cw)), rows = tmax(1, (int)(b.h / ch)); float mx = (b.w - cols * cw) / 2, my = (b.h - rows * ch) / 2;
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lpaint(x, y, 1.f, true); float n = lfbm(x * 0.3f, y * 0.3f, c.seed); lblend(x, y, HEX(0x806040), 0.05f * n); });
    float k = 0.6f + 1.6f * c.str; int ti = 0, tl = (int)strlen(text); labJ_levels(b.x0, b.y0, b.x1, b.y1);
    for (int r = 0; r < rows; r++) {
        float rowInk = 0.85f + 0.15f * lnoise(r * 0.7f, 0.5f, c.seed + 9), base = sinf(r * 1.7f) * 0.3f * sc;
        for (int q = 0; q < cols; q++) {
            float x0 = b.x0 + mx + q * cw, y0 = b.y0 + my + r * ch; float s = 0, R = 0, G = 0, B = 0; int n = 0;
            for (int sy = 0; sy < 3; sy++) for (int sx = 0; sx < 3; sx++) {
                int px = (int)(x0 + (sx + .5f) * cw / 3), py = (int)(y0 + (sy + .5f) * ch / 3); s += labJ_tone(px, py); u32 cc = lsrc(px, py); R += CR(cc); G += CG(cc); B += CB(cc); n++;
            }
            float D = lclampf((1 - s / n - .5f) * k + .5f, 0, 1); int lvl = lclampi((int)(D * 7.99f), 0, 7);
            char letter = text[ti % tl]; ti++;
            float hh, ss, vv; rgb2hsv((int)(R / n), (int)(G / n), (int)(B / n), hh, ss, vv); hh *= 360;
            bool red = c.variant == 0 && ss > 0.4f && vv > 0.3f && (hh < 25 || hh > 330);
            u32 inkc = red ? HEX(0xC8221C) : HEX(0x18161A);
            for (const char* p = stacks[lvl]; *p; p++) {
                char g = *p == '*' ? (letter == ' ' || letter == '.' ? 'o' : letter) : *p; const Glyph& gl = glyphOf((u8)g);
                float ox = x0 + (cw - gl.adv * sc) / 2 + lrands() * 0.35f * sc, oy = y0 + base + lrands() * 0.3f * sc - 1.5f * sc;
                if (g == 'e') oy -= sc;                                  // this machine's 'e' always jumps
                float strike = (0.7f + 0.3f * lrand()) * rowInk;
                lbox((int)floorf(ox) - 1, (int)floorf(oy) - 1, (int)ceilf(ox + gl.w * sc) + 1, (int)ceilf(oy + FONT_H * sc) + 1, [&](int x, int y) {
                    float cov = labJ_glyph(g, (x + .5f - ox) / sc, (y + .5f - oy) / sc); if (cov <= 0.02f) return;
                    float a = lclampf(cov * 1.4f, 0, 1) * strike * (0.62f + 0.38f * lnoise(x * 0.8f, y * 0.8f, c.seed + 3));
                    if (c.variant == 2) lpaint(x, y, a * 0.85f); else lblend(x, y, inkc, a * 0.82f);
                });
            }
        }
    }
}

// ================================================================ 49 Morphogen II ================================================================
// Nothing is drawn. An activator-inhibitor pattern grows over the box after you let go, and the picture's tone only picks what KIND of
// pattern grows there: bright = bare paper, then spots, worms, a maze, and holes in solid ink where it is darkest.
static std::vector<float> labJ_mu, labJ_ma, labJ_mb, labJ_ms, labJ_mm; static std::vector<u8> labJ_mcov;
static int labJ_mgw, labJ_mgh, labJ_mit, labJ_mtot; static float labJ_mg; static labJ_Box labJ_mbx;
static void labJ_morphRender(bool all = false) {
    labJ_Box b = labJ_mbx; int gw = labJ_mgw, gh = labJ_mgh; float g = labJ_mg;
    for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
        float gx = (x - b.x0 + .5f) / g - .5f, gy = (y - b.y0 + .5f) / g - .5f; gx = lclampf(gx, 0, gw - 1.001f); gy = lclampf(gy, 0, gh - 1.001f);
        int ix = (int)gx, iy = (int)gy; float u = gx - ix, v = gy - iy; const float* U = labJ_mu.data();
        int ix1 = tmin(gw - 1, ix + 1), iy1 = tmin(gh - 1, iy + 1);
        float val = (U[iy * gw + ix] * (1 - u) + U[iy * gw + ix1] * u) * (1 - v) + (U[iy1 * gw + ix] * (1 - u) + U[iy1 * gw + ix1] * u) * v;
        float cov = labJ_sstep(0.42f, 0.58f, val); u8 cb = (u8)lroundf(cov * 255); size_t i = (size_t)(y - b.y0) * b.w + (x - b.x0);
        if (!all && abs((int)cb - (int)labJ_mcov[i]) < 6) continue;
        labJ_mcov[i] = cb; lpaint(x, y, 1.f, true); if (cov > 0) lpaint(x, y, cov);
    }
}
static void labJ_morphIter() {
    int gw = labJ_mgw, gh = labJ_mgh; size_t N = (size_t)gw * gh;
    labJ_blur(labJ_mu.data(), labJ_ms.data(), gw, gh, 1);
    labJ_blur(labJ_mu.data(), labJ_ma.data(), gw, gh, 2); labJ_blur(labJ_ma.data(), labJ_ma.data(), gw, gh, 2);
    labJ_blur(labJ_mu.data(), labJ_mb.data(), gw, gh, 5); labJ_blur(labJ_mb.data(), labJ_mb.data(), gw, gh, 5);
    for (size_t i = 0; i < N; i++) labJ_mu[i] = lclampf(labJ_ms[i] + 1.6f * (labJ_ma[i] - labJ_mb[i]) + 0.35f * (labJ_mm[i] - labJ_mb[i]), 0, 1);
}
static void labJ_morphStep(LabCtx& c) {
    if (c.step == 0) {
        labJ_mbx = labJ_box(c); labJ_Box b = labJ_mbx; if (b.w < 8 || b.h < 8) { labJ_mu.clear(); c.done = true; return; }
        // big boxes grow on a coarser grid, so it stays quick
        labJ_mg = tmax(tmax(1.f, c.size / 12.f), sqrtf((float)b.w * b.h / 160000.f));   labJ_mgw = tmax(2, (int)ceilf(b.w / labJ_mg)); labJ_mgh = tmax(2, (int)ceilf(b.h / labJ_mg));
        size_t N = (size_t)labJ_mgw * labJ_mgh; labJ_mu.resize(N); labJ_ma.resize(N); labJ_mb.resize(N); labJ_ms.resize(N); labJ_mm.resize(N);
        float k = 0.6f + 0.9f * c.str; labJ_levels(b.x0, b.y0, b.x1, b.y1);
        for (int gy = 0; gy < labJ_mgh; gy++) for (int gx = 0; gx < labJ_mgw; gx++) {
            float s = 0; int n = 0; int px0 = b.x0 + (int)(gx * labJ_mg), py0 = b.y0 + (int)(gy * labJ_mg), st = tmax(1, (int)labJ_mg);
            for (int yy = 0; yy < st; yy++) for (int xx = 0; xx < st; xx++) { s += labJ_tone(px0 + xx, py0 + yy); n++; }
            float d = lclampf((1.f - s / n - .5f) * k + .5f, 0, 1);
            size_t i = (size_t)gy * labJ_mgw + gx; labJ_mm[i] = 0.02f + d * 0.86f; labJ_mu[i] = lclampf(labJ_mm[i] + 0.5f * (lhash(gx, gy, c.seed) - .5f), 0, 1);
        }
        labJ_blur(labJ_mm.data(), labJ_mm.data(), labJ_mgw, labJ_mgh, 1);
        labJ_mcov.assign((size_t)b.w * b.h, 255); labJ_mit = 0; labJ_mtot = 46;
        for (int i = 0; i < 2; i++) labJ_morphIter();
        labJ_morphRender(true); return;
    }
    if (labJ_mu.empty()) { c.done = true; return; }
    int target = c.held ? 0 : (int)(labJ_mtot * tmin(1.f, c.t / 2.6f)); if (target <= labJ_mit) target = labJ_mit + 1;
    while (labJ_mit < target && labJ_mit < labJ_mtot) { labJ_morphIter(); labJ_mit++; }
    labJ_morphRender();
    if (labJ_mit >= labJ_mtot) c.done = true;
}
static void labJ_morphEnd(LabCtx&) { if (!labJ_mu.empty() && labJ_mit < labJ_mtot) { while (labJ_mit < labJ_mtot) { labJ_morphIter(); labJ_mit++; } labJ_morphRender(); } labJ_mu.clear(); }

// ================================================================ 50 Chamber ================================================================
// A bubble chamber photograph: the box goes dark, then charged particles fly through it. Each line is one particle, curling into a
// spiral as it slows, and the bubbles only boil where the picture is bright. Beam tracks cross the chamber, kicking out little curls.
static labJ_Box labJ_cb; static int labJ_cTot, labJ_cDone;
static void labJ_cBubble(LabCtx& c, float x, float y, float a, float r) {
    if (x < labJ_cb.x0 || y < labJ_cb.y0 || x > labJ_cb.x1 + 1 || y > labJ_cb.y1 + 1) return;
    u32 col;
    if (c.variant == 2) { lpaintDot(x, y, r, a); return; }
    if (c.variant == 1) col = HEX(0xF4F2EC);
    else { u32 s = lsrc((int)x, (int)y); col = lmix(HEX(0xFFD98A), lmix(s, HEX(0xFFFFFF), 0.3f), 0.35f); }
    lblendDot(x, y, r, col, a);
}
static void labJ_cTrack(LabCtx& c, float x, float y, float ang, float p, float q, bool beam) {
    float dx = cosf(ang), dy = sinf(ang), p0 = p, nextB = 0, s = 0; int guard = 0;
    while (p > 1.6f && guard++ < 6000) {
        float ds = 0.6f, k = q * ds / p, cs = cosf(k), sn = sinf(k), ndx = dx * cs - dy * sn; dy = dx * sn + dy * cs; dx = ndx;
        x += dx * ds; y += dy * ds; s += ds;
        if (x < labJ_cb.x0 - 2 || y < labJ_cb.y0 - 2 || x > labJ_cb.x1 + 2 || y > labJ_cb.y1 + 2) break;
        p -= ds * (beam ? 0.0f : 0.01f * p + 0.01f);
        if (s >= nextB) {
            float slow = 1.f - p / p0, L = labJ_tone((int)x, (int)y), vis = beam ? 0.25f + 0.65f * L : 0.04f + 0.96f * labJ_sstep(0.25f, 0.85f, L);
            if (lrand() < vis) labJ_cBubble(c, x + lrands() * 0.3f, y + lrands() * 0.3f, 0.4f + 0.5f * L, 0.35f + 0.35f * lrand() + 0.25f * slow);
            nextB = s + (beam ? 1.1f : 1.6f - 0.8f * slow) * (0.6f + 0.8f * lrand());
        }
        if (beam && lrand() < 0.0035f) labJ_cTrack(c, x, y, ang + (lrand() < .5f ? 1.3f : -1.3f), 3 + lrand() * 9, lrand() < .5f ? 1.f : -1.f, false);   // a delta ray
    }
}
static void labJ_chamberStep(LabCtx& c) {
    if (c.step == 0) {
        labJ_cb = labJ_box(c); labJ_Box b = labJ_cb; if (b.w < 8 || b.h < 8) { c.done = true; return; }
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
            float n = lfbm(x * 0.02f, y * 0.02f, c.seed) * 10 + lhash(x, y, c.seed) * 5; int m = (int)n;
            u32 col = lrgb(4 + m, 7 + m, 8 + m);
            int fx = (x - b.x0) % 48 - 24, fy = (y - b.y0) % 48 - 24;   // fiducial crosses on the chamber window
            if ((fx == 0 && abs(fy) <= 3) || (fy == 0 && abs(fx) <= 3)) col = HEX(0x3A4442);
            lset(x, y, col);
        });
        labJ_cTot = tmax(12, (int)((float)b.w * b.h / (1400.f - 1000.f * c.str))); labJ_levels(b.x0, b.y0, b.x1, b.y1); labJ_cDone = 0;
        int beams = tmax(2, b.h / 40);
        for (int i = 0; i < beams; i++) labJ_cTrack(c, (float)b.x0 - 1, b.y0 + (i + .5f + lrands() * 0.3f) * b.h / beams, lrands() * 0.04f, 4000, 1.f, true);
        return;
    }
    labJ_Box b = labJ_cb;
    int target = c.held ? 0 : (int)(labJ_cTot * tmin(1.f, c.t / 2.4f));
    float B = 0.3f + c.size / 48.f;
    while (labJ_cDone < target) {
        float x = 0, y = 0;
        for (int k = 0; k < 10; k++) { x = b.x0 + lrand() * b.w; y = b.y0 + lrand() * b.h; float L = labJ_tone((int)x, (int)y); if (lrand() < L * L) break; }
        float ang = lrand() * 6.2832f, p = (6.f + 110.f * powf(lrand(), 2.5f)) / B;
        if (lrand() < 0.18f) { float e = p * 0.6f; labJ_cTrack(c, x, y, ang, e, 1.f, false); labJ_cTrack(c, x, y, ang + lrands() * 0.25f, e * (0.6f + 0.8f * lrand()), -1.f, false); }   // a pair: e+ e-
        else labJ_cTrack(c, x, y, ang, p, lrand() < .5f ? 1.f : -1.f, false);
        labJ_cDone++;
    }
    if (labJ_cDone >= labJ_cTot) c.done = true;
}

// ================================================================ the table ================================================================
static const LabTool LAB_TOOLS_J[] = {
    { "Overunder", "Drag a box: it is rewoven as cloth, ink threads down and paper threads across; the darker the picture, the more often the ink thread goes over. Size = thread width.",
      "f1,1,14,14,k f2,1,3,14,b f7,1,3,14,b f12,1,3,14,b f1,2,14,3,w f2,2,3,3,b f12,2,3,3,b f1,7,14,3,w f7,7,3,3,b f1,12,14,3,w f2,12,3,3,b f12,12,3,3,b r0,0,16,16,k",
      LK_BOX, 0, nullptr, labJ_weaveStep, nullptr, "Twill|Plain|Satin", 8 },
    { "Stillwater", "Paper marbling: drag a comb (or stylus) through the picture as if it floated on water, or drop rings of your two colours into it. Strength = tines / drop size.",
      "f1,1,14,14,w Q1,3,4,5,7,3,10,5,14,3,r Q1,7,4,9,7,7,10,9,14,7,b Q1,11,4,13,7,11,10,13,14,11,Y O11,12,2,b O11,12,1,y r0,0,16,16,k",
      LK_BRUSH, 0, labJ_marbleBegin, labJ_marbleStep, nullptr, "Comb|Stylus|Drops", 56 },
    { "Taut", "Drag a box: it becomes a black board of pins, and one thread is strung pin to pin only where the picture is bright. Size = pin spacing, strength = how much shows.",
      "f1,1,14,14,k l3,3,12,5,w l12,5,5,12,w l5,12,13,12,G l13,12,3,3,G l3,3,8,13,G p3,3,s p12,5,s p5,12,s p13,12,s p8,13,s r0,0,16,16,g",
      LK_BOX, 4.f, nullptr, labJ_tautStep, labJ_tautEnd, "White|Picture|Your Paint", 8 },
    { "Lather", "Rub it on to work up soap foam; each bubble's colour is how thick its skin is, and the skin is as thick as the picture under it is bright. Strength = how opaque.",
      "O6,10,4,c o6,10,4,k O11,5,3,p o11,5,3,k O12,12,2,y o12,12,2,k p4,8,w p5,8,w p10,4,w",
      LK_BRUSH, 0, labJ_latherBegin, labJ_latherStep, nullptr, nullptr, 44 },
    { "Blind", "Drag a box: it becomes blind embossing, white paper pressed into relief by the picture's dark parts and lit by one lamp. Strength = depth, size = softness.",
      "f1,1,14,14,G r1,1,14,14,g Q4,11,4,6,6,4,w Q6,4,9,4,11,6,w Q11,6,11,9,9,11,g Q9,11,6,11,4,11,g p7,7,g p8,8,w",
      LK_BOX, 0, nullptr, labJ_blindStep, nullptr, "Raised|Sunken|Die", 12 },
    { "Epicycle", "Drag a box: every outline in it becomes one loop drawn by a chain of turning circles, and you watch them draw. Strength = how many circles per chain.",
      "f0,0,16,16,n o5,9,4,c l5,9,9,7,c o9,7,2,c l9,7,11,5,w Q11,5,13,3,14,6,13,10,10,13,7,14,w",
      LK_BOX, 3.6f, nullptr, labJ_epiStep, labJ_epiEnd, "Blueprint|Chalk|Your Paint", 12 },
    { "Photofinish", "Hold and move: a finish-line camera films the slit under the cursor onto a strip rolling out from where you pressed. Hold still = streaks, move with it = copy. Strength = film speed.",
      "f1,1,14,14,s f1,2,14,1,R f1,5,14,1,b f1,8,14,2,g f1,12,14,1,R l9,1,9,14,r E5,4,7,11,k p12,13,w p13,13,w r0,0,16,16,k",
      LK_HOLD, 0, nullptr, labJ_pfStep, nullptr, "Rightward|Leftward|Downward|Upward", 80 },
    { "Overstrike", "Drag a box: it is typed out on a typewriter, darker places struck again on top, in the black or (where it's red) the red half of the ribbon. Size = letter size.",
      "f2,1,12,14,w r2,1,12,14,g l4,4,8,8,k l8,4,4,8,k l5,4,5,8,k l7,4,7,8,k l9,4,12,8,r l12,4,9,8,r l4,11,5,11,k l7,11,9,11,k l11,11,12,11,r",
      LK_BOX, 0, nullptr, labJ_typeStep, nullptr, "Black & Red|Black|Your Paint", 12 },
    { "Morphogen II", "Drag a box and let go: a pattern grows there by itself, and the picture's tone picks its kind: spots, worms, mazes, holes. Size = pattern scale.",
      "f1,1,14,14,y p3,3,k p6,3,k p4,6,k p2,6,k p7,6,k f8,8,7,7,k p10,10,y p13,9,y p11,13,y l9,2,13,2,k l10,4,14,4,k l2,9,5,12,k l2,12,4,14,k r0,0,16,16,k",
      LK_BOX, 3.5f, nullptr, labJ_morphStep, labJ_morphEnd, nullptr, 12 },
    { "Chamber", "Drag a box: it becomes a bubble-chamber photo where each line is one charged particle, curling into a spiral as it slows; bubbles only form where the picture is bright.",
      "f0,0,16,16,k Q1,2,6,4,10,7,12,10,11,13,8,13,7,11,9,10,10,11,y Q3,14,6,11,7,8,s l0,5,15,6,G",
      LK_BOX, 3.f, nullptr, labJ_chamberStep, nullptr, "Gold|Film|Your Paint", 24 },
};

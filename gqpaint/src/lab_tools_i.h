#pragma once
// Lab tools, set I: art styles 31-40 from "Fifty unconventional art styles" (forces and materials: gravity,
// magnetism, water, heat, sound). Each tool re-renders the picture by one style's rule.
// See lab.h for the LabTool / LabCtx API and the pixel helpers.

// ================================================================ shared helpers ================================================================
struct labI_Box { int x0, y0, x1, y1, w, h; };
static labI_Box labI_box(const LabCtx& c) {
    labI_Box b;
    b.x0 = lclampi((int)floorf(tmin(c.sx, c.x)), 0, c.W - 1); b.x1 = lclampi((int)floorf(tmax(c.sx, c.x)), 0, c.W - 1);
    b.y0 = lclampi((int)floorf(tmin(c.sy, c.y)), 0, c.H - 1); b.y1 = lclampi((int)floorf(tmax(c.sy, c.y)), 0, c.H - 1);
    b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; return b;
}
static inline float labI_sm(float a, float b, float v) { float t = lclampf((v - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline float labI_lumOf(u32 c) { float a = CA(c) / 255.f; return (lluma(c) * a + 255.f * (1 - a)) / 255.f; }   // over white, 0..1
static inline u32 labI_flat(u32 q) { float a = CA(q) / 255.f; return lrgb((int)(CR(q) * a + 255 * (1 - a)), (int)(CG(q) * a + 255 * (1 - a)), (int)(CB(q) * a + 255 * (1 - a))); }
static inline u32 labI_scale(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), 255); }
static inline u32 labI_add(u32 a, u32 b, float k) { return lrgb((int)(CR(a) + CR(b) * k), (int)(CG(a) + CG(b) * k), (int)(CB(a) + CB(b) * k), 255); }
// luminance (0..1) of the snapshot over a box, into a w*h buffer
static void labI_lum(const labI_Box& b, std::vector<float>& L) {
    L.resize((size_t)b.w * b.h);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) L[(size_t)y * b.w + x] = labI_lumOf(lsrc(b.x0 + x, b.y0 + y));
}
// box blur (two passes of a running-sum box, edges clamped)
static void labI_blur(std::vector<float>& a, int w, int h, int r) {
    if (r < 1 || w < 1 || h < 1) return;
    std::vector<float> t((size_t)tmax(w, h));
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < h; y++) {
            float* row = &a[(size_t)y * w]; float s = 0;
            for (int k = -r; k <= r; k++) s += row[lclampi(k, 0, w - 1)];
            for (int x = 0; x < w; x++) { t[x] = s / (2 * r + 1); s += row[lclampi(x + r + 1, 0, w - 1)] - row[lclampi(x - r, 0, w - 1)]; }
            for (int x = 0; x < w; x++) row[x] = t[x];
        }
        for (int x = 0; x < w; x++) {
            float s = 0;
            for (int k = -r; k <= r; k++) s += a[(size_t)lclampi(k, 0, h - 1) * w + x];
            for (int y = 0; y < h; y++) { t[y] = s / (2 * r + 1); s += a[(size_t)lclampi(y + r + 1, 0, h - 1) * w + x] - a[(size_t)lclampi(y - r, 0, h - 1) * w + x]; }
            for (int y = 0; y < h; y++) a[(size_t)y * w + x] = t[y];
        }
    }
}
static inline float labI_at(const std::vector<float>& a, int w, int h, int x, int y) { return a[(size_t)lclampi(y, 0, h - 1) * w + lclampi(x, 0, w - 1)]; }
static inline float labI_bil(const std::vector<float>& a, int w, int h, float fx, float fy) {
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy); float u = fx - x0, v = fy - y0;
    float p = labI_at(a, w, h, x0, y0), q = labI_at(a, w, h, x0 + 1, y0), r = labI_at(a, w, h, x0, y0 + 1), s = labI_at(a, w, h, x0 + 1, y0 + 1);
    return (p * (1 - u) + q * u) * (1 - v) + (r * (1 - u) + s * u) * v;
}
// a 1 px dot at a fractional position, split over the 4 pixels around it
static int labI_clx0 = 0, labI_cly0 = 0, labI_clx1 = 1 << 30, labI_cly1 = 1 << 30;   // marks outside this are dropped
static inline void labI_cblend(int x, int y, u32 c, float a) { if (x >= labI_clx0 && y >= labI_cly0 && x <= labI_clx1 && y <= labI_cly1) lblend(x, y, c, a); }
static inline void labI_splat(float x, float y, u32 c, float a) {
    x -= .5f; y -= .5f; int ix = (int)floorf(x), iy = (int)floorf(y); float u = x - ix, v = y - iy;
    labI_cblend(ix, iy, c, a * (1 - u) * (1 - v)); labI_cblend(ix + 1, iy, c, a * u * (1 - v)); labI_cblend(ix, iy + 1, c, a * (1 - u) * v); labI_cblend(ix + 1, iy + 1, c, a * u * v);
}
static void labI_clip(int x0, int y0, int x1, int y1) { labI_clx0 = x0; labI_cly0 = y0; labI_clx1 = x1; labI_cly1 = y1; }
static void labI_noclip() { labI_clip(0, 0, 1 << 30, 1 << 30); }
// a cheap thin anti-aliased segment (splats every half pixel): for drawing thousands of short marks per frame
static void labI_seg(float x0, float y0, float x1, float y1, u32 c, float a) {
    float dx = x1 - x0, dy = y1 - y0; int n = tmax(1, (int)ceilf(sqrtf(dx * dx + dy * dy) * 1.5f));
    for (int i = 0; i <= n; i++) { float t = (float)i / n; labI_splat(x0 + dx * t, y0 + dy * t, c, a); }
}
// a vertical run of a 1 px wide curve in column x covering ya..yb, ends anti-aliased
static void labI_vspan(int x, float ya, float yb, u32 c, float a) {
    if (ya > yb) std::swap(ya, yb);
    float top = ya - .5f, bot = yb + .5f; int i0 = (int)floorf(top), i1 = (int)floorf(bot - 1e-4f);
    for (int iy = i0; iy <= i1; iy++) { float cov = tmin(bot, (float)iy + 1) - tmax(top, (float)iy); if (cov > 0) lblend(x, iy, c, a * tmin(1.f, cov)); }
}
static void labI_fill(const labI_Box& b, u32 c) { lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, c); }); }
static void labI_restore(int x0, int y0, int x1, int y1) { lbox(x0, y0, x1, y1, [&](int x, int y) { lcopy(x, y, x, y); }); }
// darkness 0..1 stretched to the box's own range (so a mid-grey picture still has heavy and light parts)
static void labI_dark(std::vector<float>& L) {
    if (L.empty()) return;
    float lo = 1, hi = 0; for (float v : L) { lo = tmin(lo, v); hi = tmax(hi, v); }
    float span = tmax(0.08f, hi - lo); for (float& v : L) v = lclampf((hi - v) / span, 0, 1);
}
// darkness 0..1 by rank (histogram equalised), so every picture gets its full range of heavy and light
static void labI_equalize(std::vector<float>& L) {
    if (L.empty()) return;
    int hist[256] = { 0 }; for (float v : L) hist[lclampi((int)(v * 255.f), 0, 255)]++;
    float cum[256]; float run = 0, n = (float)L.size(); for (int i = 0; i < 256; i++) { run += hist[i]; cum[i] = (run - hist[i] * .5f) / n; }
    for (float& v : L) v = 1.f - cum[lclampi((int)(v * 255.f), 0, 255)];
}
static bool labI_ready = false; static float labI_t0 = 0; static labI_Box labI_B;
static void labI_begin(LabCtx&) { labI_ready = false; labI_t0 = 0; }
// a damped bounce 0 -> 1 (overshoots, settles)
static inline float labI_bounce(float t, float k, float w) { return 1.f - expf(-k * t) * cosf(w * t); }

// ================================================================ 31 Pendulism ================================================================
// Rows of the box become strings pinned to two posts. Each string sags under its own weight plus the weight of the
// picture on it (dark = heavy beads), so the picture turns into the shape the hanging strings take. Plumb: the
// columns hang from a bar and swing as a pendulum wave.
static std::vector<float> labI_pnProf; static std::vector<u32> labI_pnCol; static std::vector<int> labI_pnRowY, labI_pnPins;
static int labI_pnSp = 4, labI_pnYmax = 0, labI_pnXa = 0, labI_pnXb = 0; static float labI_pnAmp = 0;
static void labI_pnDraw(const LabCtx& c, float tau, bool final) {
    const labI_Box& b = labI_B; int V = c.variant;
    if (V == 2) {   // Plumb: pendulum wave
        labI_restore(labI_pnXa, b.y0, labI_pnXb, b.y1); labI_fill(b, c.c2);
        int n = (int)labI_pnRowY.size();
        for (int j = 0; j < n; j++) {
            float xj = labI_pnRowY[j] + .5f, w = 6.2831853f * (0.55f + 0.5f * j / tmax(1, n - 1));
            float th = labI_pnAmp * sinf(w * tau) * labI_sm(0, 0.4f, tau + (final ? 1 : 0)), sn = sinf(th), cs = cosf(th);
            for (int d = 0; d < b.h; d++) {
                u32 col = labI_pnCol[(size_t)j * b.h + d];
                labI_splat(xj + d * sn, b.y0 + 1.5f + d * cs, col, 1.f);
            }
            lblendDot(xj, b.y0 + 1.5f, 1.2f, c.c1, 1.f);
        }
        for (int j = 0; j < n; j += 2) {   // every other string ends in a bob, so the wave shows
            float xj = labI_pnRowY[j] + .5f, w = 6.2831853f * (0.55f + 0.5f * j / tmax(1, n - 1));
            float th = labI_pnAmp * sinf(w * tau) * labI_sm(0, 0.4f, tau + (final ? 1 : 0)), L = b.h - 2.f;
            lblendDot(xj + L * sinf(th), b.y0 + 1.5f + L * cosf(th), 1.4f, c.c1, 1.f);
        }
        lblendLine(b.x0, b.y0 + 1.f, b.x1 + 1.f, b.y0 + 1.f, 1.2f, c.c1, 1.f);
        return;
    }
    float a = final ? 1.f : labI_bounce(tau, 2.6f, 7.f);
    if (labI_pnYmax > b.y1) labI_restore(b.x0, b.y1 + 1, b.x1, labI_pnYmax);
    labI_fill(b, c.c2);
    int rows = (int)labI_pnRowY.size();
    for (int r = 0; r < rows; r++) {
        const float* p = &labI_pnProf[(size_t)r * b.w]; float y0 = labI_pnRowY[r] + .5f;
        for (int k = 0; k < b.w; k++) {
            float yk = y0 + a * p[k], ya = k > 0 ? (yk + y0 + a * p[k - 1]) * .5f : yk, yb = k + 1 < b.w ? (yk + y0 + a * p[k + 1]) * .5f : yk;
            u32 col = V == 1 ? c.c1 : labI_pnCol[(size_t)r * b.w + k];
            labI_vspan(b.x0 + k, tmin(yk, tmin(ya, yb)), tmax(yk, tmax(ya, yb)), col, 1.f);
        }
    }
    for (size_t i = 0; i + 1 < labI_pnPins.size(); i += 2) lblendDot(labI_pnPins[i] + .5f, labI_pnPins[i + 1] + .5f, 0.7f, c.c1, 0.9f);   // the nails
    // the two posts the strings are tied to
    lblendLine(b.x0 + .5f, b.y0 - 2.f, b.x0 + .5f, b.y1 + 1.f, 1.f, c.c1, 1.f);
    lblendLine(b.x1 + .5f, b.y0 - 2.f, b.x1 + .5f, b.y1 + 1.f, 1.f, c.c1, 1.f);
    lblendDot(b.x0 + .5f, b.y0 - 2.f, 2.f, c.c1, 1.f); lblendDot(b.x1 + .5f, b.y0 - 2.f, 2.f, c.c1, 1.f);
}
static void labI_pnStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 4 || b.h < 4) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t;
        labI_pnSp = tmax(2, (int)lroundf(c.size / 3.f)); labI_pnRowY.clear(); labI_pnCol.clear(); labI_pnProf.clear();
        if (c.variant == 2) {
            int sp = tmax(2, labI_pnSp / 2);
            for (int x = b.x0 + sp / 2; x <= b.x1; x += sp) labI_pnRowY.push_back(x);
            for (int x : labI_pnRowY) for (int d = 0; d < b.h; d++) labI_pnCol.push_back(labI_flat(lsrc(x, b.y0 + d)));
            labI_pnAmp = 0.03f + 0.2f * c.str; int ext = (int)ceilf(b.h * sinf(labI_pnAmp)) + 3;
            labI_pnXa = tmax(0, b.x0 - ext); labI_pnXb = tmin(c.W - 1, b.x1 + ext);
        } else {
            std::vector<float> L; labI_lum(b, L); labI_blur(L, b.w, b.h, 1); labI_equalize(L);
            for (int y = b.y0 + labI_pnSp / 2; y <= b.y1 - 1; y += labI_pnSp) labI_pnRowY.push_back(y);
            int rows = (int)labI_pnRowY.size(); labI_pnProf.assign((size_t)rows * b.w, 0.f); labI_pnPins.clear();
            std::vector<double> s2((size_t)b.w + 1); std::vector<int> pins; std::vector<float> df((size_t)b.w); float mx = 1e-6f;
            for (int r = 0; r < rows; r++) {
                int yy = labI_pnRowY[r] - b.y0; u32* rc = nullptr;
                size_t base = labI_pnCol.size();
                for (int k = 0; k < b.w; k++) labI_pnCol.push_back(labI_flat(lsrc(b.x0 + k, labI_pnRowY[r])));
                rc = &labI_pnCol[base];
                // the string is nailed down wherever it crosses an outline of the picture (a local peak of colour change)
                for (int k = 0; k < b.w; k++) { u32 p0 = rc[tmax(0, k - 1)], p1 = rc[tmin(b.w - 1, k + 1)]; int dr = CR(p0) - CR(p1), dg = CG(p0) - CG(p1), db = CB(p0) - CB(p1); df[k] = sqrtf((float)(dr * dr + dg * dg + db * db)); }
                pins.clear(); pins.push_back(0);
                for (int k = 2; k < b.w - 3; k++) if (df[k] > 70.f && df[k] >= df[k - 1] && df[k] > df[k + 1] && k - pins.back() >= 3) { pins.push_back(k); labI_pnPins.push_back(b.x0 + k); labI_pnPins.push_back(labI_pnRowY[r]); }
                pins.push_back(b.w - 1);
                // between nails it hangs under its own weight plus the picture's (dark = heavy): sag grows with the span squared
                for (size_t q = 0; q + 1 < pins.size(); q++) {
                    int k0 = pins[q], k1 = pins[q + 1], n = k1 - k0; if (n < 2) continue; double s1 = 0; s2[0] = 0;
                    for (int k = 0; k < n; k++) { float d = L[(size_t)yy * b.w + k0 + k], w = 0.25f + d * d * 1.5f; s1 += w; s2[k + 1] = s2[k] + s1; }
                    for (int k = 0; k <= n; k++) { float t = (float)k / n; float y = (float)(t * s2[n] - s2[k]); labI_pnProf[(size_t)r * b.w + k0 + k] = y; mx = tmax(mx, y); }
                }
            }
            float sag = b.h * (0.06f + 0.5f * c.str), S = sag / mx;
            for (float& v : labI_pnProf) v *= S;
            labI_pnYmax = tmin(c.H - 1, b.y1 + (int)ceilf(sag) + 3);
        }
    }
    if ((long)labI_pnCol.size() > 40000) { c.done = true; return; }   // too big to animate: end() draws it hanging still
    labI_pnDraw(c, c.t - labI_t0, false);
}
static void labI_pnEnd(LabCtx& c) { float tau = c.t - labI_t0; if (c.variant == 2 && tau < 1.f) tau = 2.4f; if (labI_ready) labI_pnDraw(c, tau, c.variant != 2); }

// ================================================================ 32 Remainder ================================================================
// The box becomes a solid block of ink; bites are taken out of it where the picture is light (bigger bites where
// lighter), one chomp at a time. Windows: each hole shows the picture's colour in a paper ring. Bites: tooth-edged
// bites straight through to the paper.
struct labI_Hole { float x, y, r; u32 col; float rot; };
static std::vector<labI_Hole> labI_holes; static size_t labI_holeN = 0;
static void labI_rmHole(const LabCtx& c, const labI_Hole& h) {
    float R = h.r + 2.f; bool bite = c.variant == 1;
    ldisc(h.x, h.y, R + 1.5f, [&](int x, int y, float) {
        if (x < labI_B.x0 || x > labI_B.x1 || y < labI_B.y0 || y > labI_B.y1) return;
        float dx = x + .5f - h.x, dy = y + .5f - h.y, d = sqrtf(dx * dx + dy * dy), rr = h.r;
        if (bite) { float th = atan2f(dy, dx); rr = h.r * (1.f + 0.09f * fabsf(sinf(th * 7.f + h.rot))); }   // bumpy tooth edge
        if (bite) { float cov = lclampf(rr + .5f - d, 0, 1); if (cov > 0) lblend(x, y, c.c2, cov); return; }
        float ring = lclampf(rr + 1.6f + .5f - d, 0, 1), in = lclampf(rr + .5f - d, 0, 1);
        if (ring > 0) lblend(x, y, c.c2, ring);
        if (in > 0) lblend(x, y, h.col, in);
    });
}
static void labI_rmStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 4 || b.h < 4) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t; labI_holes.clear(); labI_holeN = 0;
        std::vector<float> L; labI_lum(b, L); labI_blur(L, b.w, b.h, 2);
        float rmax = tmax(3.f, c.r), rmin = tmin(2.f, rmax * .5f), thr = 0.75f - 0.6f * c.str;
        struct Cand { float x, y, r; };
        std::vector<Cand> cands; int nc = tmax(50, b.w * b.h / 3);
        for (int i = 0; i < nc; i++) {
            float x = b.x0 + lrand() * b.w, y = b.y0 + lrand() * b.h, l = labI_bil(L, b.w, b.h, x - b.x0 - .5f, y - b.y0 - .5f);
            if (l < thr) continue;
            float k = (l - thr) / tmax(0.05f, 1 - thr); cands.push_back({ x, y, rmin + (rmax - rmin) * powf(k, 0.8f) * (0.75f + 0.25f * lrand()) });
        }
        std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.r > b.r; });
        // spatial grid for the overlap test
        float cs = rmax * 2 + 4; int gw = (int)(b.w / cs) + 2, gh = (int)(b.h / cs) + 2; std::vector<std::vector<int>> grid((size_t)gw * gh);
        float gap = c.variant == 1 ? -0.35f : 2.2f;   // bites may overlap a little, windows keep a rim of block
        for (auto& cd : cands) {
            int gx = (int)((cd.x - b.x0) / cs), gy = (int)((cd.y - b.y0) / cs); bool ok = true;
            for (int yy = gy - 1; yy <= gy + 1 && ok; yy++) for (int xx = gx - 1; xx <= gx + 1 && ok; xx++) {
                if (xx < 0 || yy < 0 || xx >= gw || yy >= gh) continue;
                for (int id : grid[(size_t)yy * gw + xx]) { const labI_Hole& h = labI_holes[id]; float dx = h.x - cd.x, dy = h.y - cd.y, m = h.r + cd.r + gap * (gap > 0 ? 1 : tmin(h.r, cd.r)); if (dx * dx + dy * dy < m * m) { ok = false; break; } }
            }
            if (!ok) continue;
            // the hole shows the mean picture colour under it
            int rr = 0, gg = 0, bb = 0, n = 0; float sr = cd.r * .6f;
            for (int k = 0; k < 9; k++) { u32 q = labI_flat(lsrc((int)(cd.x + sr * ((k % 3) - 1)), (int)(cd.y + sr * ((k / 3) - 1)))); rr += CR(q); gg += CG(q); bb += CB(q); n++; }
            grid[(size_t)lclampi(gy, 0, gh - 1) * gw + lclampi(gx, 0, gw - 1)].push_back((int)labI_holes.size());
            labI_holes.push_back({ cd.x, cd.y, cd.r, lrgb(rr / n, gg / n, bb / n), lrand() * 6.28f });
        }
        // chomp order: random
        for (size_t i = labI_holes.size(); i > 1; i--) std::swap(labI_holes[i - 1], labI_holes[(size_t)lrandi((int)i)]);
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lpaint(x, y, 1.f); });
    }
    float tau = c.t - labI_t0; size_t want = (size_t)(labI_holes.size() * lclampf(tau / 1.4f, 0, 1));
    while (labI_holeN < want) labI_rmHole(c, labI_holes[labI_holeN++]);
}
static void labI_rmEnd(LabCtx& c) { if (labI_ready) while (labI_holeN < labI_holes.size()) labI_rmHole(c, labI_holes[labI_holeN++]); }

// ================================================================ 33 Bearing ================================================================
// A field of iron filings on paper. Every filing stays where it lies and only turns: they start scattered, then
// swing into line with the picture's field (along its contours, or radiating from its edges like a magnet's).
struct labI_Filing { float x, y, a0, a1, len, del; u32 col; };
static std::vector<labI_Filing> labI_fil;
static void labI_brDraw(const LabCtx& c, float tau, bool final) {
    labI_fill(labI_B, c.c2); labI_clip(labI_B.x0, labI_B.y0, labI_B.x1, labI_B.y1);
    for (const labI_Filing& f : labI_fil) {
        float k = final ? 1.f : labI_bounce(tmax(0.f, tau - f.del), 3.2f, 9.f), a = f.a0 + (f.a1 - f.a0) * k;
        float hx = cosf(a) * f.len * .5f, hy = sinf(a) * f.len * .5f;
        labI_seg(f.x - hx, f.y - hy, f.x + hx, f.y + hy, f.col, 0.75f);
    }
    labI_noclip();
}
static void labI_brStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 4 || b.h < 4) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t; labI_fil.clear();
        float sp = tmax(2.5f, c.size / 2.f);
        std::vector<float> L; labI_lum(b, L); labI_dark(L); labI_blur(L, b.w, b.h, tmax(2, (int)(sp * 1.6f)));
        float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f, diag = sqrtf((float)b.w * b.w + (float)b.h * b.h) * .5f;
        for (float y = b.y0 + sp * .5f; y < b.y1; y += sp) for (float x = b.x0 + sp * .5f; x < b.x1; x += sp) {
            float jx = x + (lrand() - .5f) * sp * .6f, jy = y + (lrand() - .5f) * sp * .6f;
            float lx = jx - b.x0, ly = jy - b.y0;
            float gx = labI_bil(L, b.w, b.h, lx + 1.5f, ly) - labI_bil(L, b.w, b.h, lx - 1.5f, ly), gy = labI_bil(L, b.w, b.h, lx, ly + 1.5f) - labI_bil(L, b.w, b.h, lx, ly - 1.5f);
            // filings have no head or tail: average directions as doubled angles, with a gentle swirl where the picture is flat
            float ga = atan2f(gy, gx) + (c.variant == 0 ? 1.5707963f : 0.f), gm = sqrtf(gx * gx + gy * gy) * 30.f;
            float na = lnoise(jx / (sp * 9), jy / (sp * 9), c.seed) * 6.2831853f;
            float vx = cosf(2 * ga) * gm + cosf(2 * na) * 0.04f, vy = sinf(2 * ga) * gm + sinf(2 * na) * 0.04f, a1 = atan2f(vy, vx) * .5f;
            float a0 = lrand() * 3.14159f; float d = a1 - a0; while (d > 1.5707963f) d -= 3.14159265f; while (d < -1.5707963f) d += 3.14159265f;
            u32 pc = labI_flat(lsrc((int)jx, (int)jy)); float dk = 1.f - labI_lumOf(pc);
            u32 col = lmix(pc, lrgb(0, 0, 0), 0.25f + 0.35f * (1 - dk));
            float len = sp * (0.8f + 0.8f * c.str) * (0.8f + 0.4f * lrand());
            float del = 0.35f * sqrtf((jx - cx) * (jx - cx) + (jy - cy) * (jy - cy)) / diag;
            labI_fil.push_back({ jx, jy, a0, a0 + d, len, del, col });
        }
    }
    if (labI_fil.size() > 6000) { c.done = true; return; }   // too many to animate: end() draws them settled
    labI_brDraw(c, c.t - labI_t0, false);
}
static void labI_brEnd(LabCtx& c) { if (labI_ready) labI_brDraw(c, 0, true); }

// ================================================================ 34 Gnomon ================================================================
// A sundial brush: along the stroke it plants invisible sticks, one hour apart, and draws only their shadows. The
// first is cast at six in the morning (long, to the west), noon is short and points north, evening swings east.
static float labI_gnLast = 0; static int labI_gnCount = 0;
static void labI_gnBegin(LabCtx& c) { labI_gnLast = -1e9f; labI_gnCount = 0; (void)c; }
static void labI_gnStep(LabCtx& c) {
    float spacing = tmax(6.f, c.size * 0.9f);
    if (c.step > 0 && c.dist - labI_gnLast < spacing) return;
    labI_gnLast = c.dist;
    float hour = 6.f + (labI_gnCount % 13); labI_gnCount++;
    float phi = (hour - 12.f) / 12.f * 3.14159265f, dx = sinf(phi), dy = -cosf(phi);
    float elev = (7.f + 53.f * cosf(phi)) * 3.14159265f / 180.f, H = c.size * (0.5f + 1.5f * c.str);
    float len = tmin(H / tanf(elev), H * 9.f), wb = tmax(1.2f, c.size * 0.12f);
    float bx = c.x, by = c.y, tx = bx + dx * len, ty = by + dy * len, px = -dy, py = dx;
    bool lolly = c.variant != 1;
    float ballR = c.size * 0.22f, ballL = ballR / tmax(0.12f, sinf(elev));   // a ball's shadow stretches into an ellipse
    float reach = len + (lolly ? ballL + 2 : 2), soft = 0.5f + len * 0.035f;
    lbox((int)floorf(tmin(bx, bx + dx * reach) - ballR - wb - 4), (int)floorf(tmin(by, by + dy * reach) - ballR - wb - 4),
         (int)ceilf(tmax(bx, bx + dx * reach) + ballR + wb + 4), (int)ceilf(tmax(by, by + dy * reach) + ballR + wb + 4), [&](int x, int y) {
        float qx = x + .5f - bx, qy = y + .5f - by, along = qx * dx + qy * dy, across = fabsf(qx * px + qy * py), cov = 0;
        if (along > -wb && along < len) {
            float t = lclampf(along / len, 0, 1), hw = wb * (1.f - 0.45f * t), sf = 0.5f + soft * t;
            cov = lclampf((hw - across) / sf + .5f, 0, 1) * lclampf((len - along) / sf + .5f, 0, 1);
            if (along < 0) cov *= lclampf((wb + along) / 1.f, 0, 1);
            cov *= 1.f - 0.35f * t;   // fainter far from the foot (the penumbra eats it)
        }
        if (lolly) {
            float ex = (along - len - ballL * .8f) / ballL, ey = across / ballR, e = sqrtf(ex * ex + ey * ey);
            float sfb = (0.6f + soft * .6f) / ballR; cov = tmax(cov, lclampf((1.f - e) / sfb + .5f, 0, 1) * 0.65f);
        }
        if (cov > 0.003f) lpaint(x, y, cov * (0.55f + 0.4f * c.str));
    });
    if (c.variant == 2) {   // Sundial: the hour at the tip of each shadow
        char buf[4]; snprintf(buf, sizeof buf, "%d", (int)hour);
        float sc = c.size >= 30 ? 2.f : 1.f, tw = (strlen(buf) * 4 - 1) * sc, gap = (lolly ? ballL * 1.8f : 0) + 5 * sc;
        float nx = tx + dx * gap - tw * .5f, ny = ty + dy * gap - 2.5f * sc;
        ltext(nx, ny, sc, buf, [&](int x, int y) { lblend(x, y, c.c1, 1.f); });
        lblendDot(bx, by, 1.f, c.c1, 1.f);
    }
}

// ================================================================ 35 Tributary ================================================================
// Rain falls on the box, heaviest where the picture is dark; the water runs downhill over a noisy slope, gathers
// into streams and widens where streams join, so the dark parts become river basins. The rivers grow from the mouth
// upstream. South: everything drains out of the bottom edge. Coast: out of all edges. Plughole: into the middle.
struct labI_Seg { float x0, y0, x1, y1, r; };
static std::vector<labI_Seg> labI_riv; static size_t labI_rivN = 0;
static void labI_trStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 6 || b.h < 6) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t; labI_riv.clear(); labI_rivN = 0;
        int s = tmax(2, (int)lroundf(c.size / 6.f)), gw = tmax(2, b.w / s), gh = tmax(2, b.h / s), n = gw * gh;
        float sx = (float)b.w / gw, sy = (float)b.h / gh;
        std::vector<float> L; labI_lum(b, L); labI_blur(L, b.w, b.h, 1);
        std::vector<float> el(n), rain(n), acc(n); std::vector<int> dir(n, -1), order; order.reserve(n); std::vector<u8> seen(n, 0);
        float nsc = 1.f / tmax(6.f, 14.f / s);
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            float lum = labI_at(L, b.w, b.h, (int)((i + .5f) * sx), (int)((j + .5f) * sy)), u = (i + .5f) / gw, v = (j + .5f) / gh, tilt;
            if (c.variant == 0) tilt = 1.f - v; else if (c.variant == 1) tilt = tmin(tmin(u, 1 - u), tmin(v, 1 - v)) * 2.f;
            else tilt = sqrtf((u - .5f) * (u - .5f) + (v - .5f) * (v - .5f)) * 1.6f;
            el[j * gw + i] = tilt * 0.9f + lfbm(i * nsc, j * nsc, c.seed) * 0.55f + lhash(i, j, c.seed + 7) * 0.04f + lum * 0.25f;
            float d = 1.f - lum; rain[j * gw + i] = 0.02f + d * d * 1.2f;
        }
        // priority flood from the outlets: every cell gets a downstream neighbour, pits fill up
        typedef std::pair<float, int> PI; std::vector<PI> pq; pq.reserve(n); std::greater<PI> cmp;   // a min-heap
        auto push = [&](int k) { if (!seen[k]) { seen[k] = 1; pq.push_back({ el[k], k }); std::push_heap(pq.begin(), pq.end(), cmp); } };
        if (c.variant == 0) for (int i = 0; i < gw; i++) push((gh - 1) * gw + i);
        else if (c.variant == 1) { for (int i = 0; i < gw; i++) { push(i); push((gh - 1) * gw + i); } for (int j = 0; j < gh; j++) { push(j * gw); push(j * gw + gw - 1); } }
        else push((gh / 2) * gw + gw / 2);
        while (!pq.empty()) {
            std::pop_heap(pq.begin(), pq.end(), cmp); PI p = pq.back(); pq.pop_back(); int k = p.second; order.push_back(k); int i = k % gw, j = k / gw;
            for (int dj = -1; dj <= 1; dj++) for (int di = -1; di <= 1; di++) {
                int ni = i + di, nj = j + dj; if ((!di && !dj) || ni < 0 || nj < 0 || ni >= gw || nj >= gh) continue;
                int q = nj * gw + ni; if (seen[q]) continue;
                dir[q] = k; el[q] = tmax(el[q], p.first + 1e-5f); push(q);
            }
        }
        for (int k = 0; k < n; k++) acc[k] = rain[k];
        for (int o = n - 1; o >= 0; o--) { int k = order[o]; if (dir[k] >= 0) acc[dir[k]] += acc[k]; }
        float thr = 0.9f * (4.f / (s * s)) + 0.25f, wk = (0.18f + 0.3f * c.str) * s;
        for (int o = 0; o < n; o++) {
            int k = order[o]; if (dir[k] < 0 || acc[k] < thr) continue; int d = dir[k];
            float r = tmin(0.35f + wk * sqrtf(acc[k] * s * s / 4.f) * 0.3f, s * 2.2f);
            labI_riv.push_back({ b.x0 + (k % gw + .5f) * sx, b.y0 + (k / gw + .5f) * sy, b.x0 + (d % gw + .5f) * sx, b.y0 + (d / gw + .5f) * sy, r });
        }
        // the ground: paper with a faint memory of the picture
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, lmix(labI_flat(lsrc(x, y)), c.c2, 0.86f)); });
        if (c.variant == 2) lblendDot(b.x0 + (gw / 2 + .5f) * sx, b.y0 + (gh / 2 + .5f) * sy, s * 2.f + 2, c.c1, 1.f);
    }
    float tau = c.t - labI_t0; size_t want = (size_t)(labI_riv.size() * lclampf(tau / 1.6f, 0, 1));
    while (labI_rivN < want) { const labI_Seg& g = labI_riv[labI_rivN++]; lpaintLine(g.x0, g.y0, g.x1, g.y1, g.r, 1.f); }
}
static void labI_trEnd(LabCtx& c) { (void)c; if (labI_ready) while (labI_rivN < labI_riv.size()) { const labI_Seg& g = labI_riv[labI_rivN++]; lpaintLine(g.x0, g.y0, g.x1, g.y1, g.r, 1.f); } }

// ================================================================ 36 Caustica ================================================================
// The box is seen through rippled glass: light is bent by the ripples and by the picture (its brightness is the
// glass's thickness), and only the bright lines where the light piles up are drawn, shimmering until they settle.
static std::vector<float> labI_caH, labI_caAcc, labI_caL;
static void labI_caRender(const LabCtx& c, float tau, int rays) {
    const labI_Box& b = labI_B; int w = b.w, h = b.h; float lam = tmax(6.f, c.size * 0.9f);
    labI_caH.resize((size_t)w * h); labI_caAcc.assign((size_t)w * h, 0.f);
    float ox1 = tau * 0.35f, oy1 = tau * 0.22f, ox2 = -tau * 0.28f, oy2 = tau * 0.4f;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float u = (b.x0 + x) / lam, v = (b.y0 + y) / lam;
        float Lb = labI_caL[(size_t)y * w + x];   // the picture is the glass: dark parts are thick, rough glass, light parts nearly flat
        labI_caH[(size_t)y * w + x] = (lnoise(u + ox1, v + oy1, c.seed) + 0.6f * lnoise(u * 1.7f + ox2, v * 1.7f + oy2, c.seed + 3)) * (0.1f + 1.4f * (1.f - Lb) * (1.f - Lb)) + 1.5f * Lb;
    }
    float K = (0.3f + 0.6f * c.str) * lam * lam * 0.5f;
    int n = rays; float st = 1.f / n, wgt = 1.f / (n * n);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float gx = labI_at(labI_caH, w, h, x + 1, y) - labI_at(labI_caH, w, h, x - 1, y), gy = labI_at(labI_caH, w, h, x, y + 1) - labI_at(labI_caH, w, h, x, y - 1);
        float absorb = 0.55f + 0.45f * labI_caL[(size_t)y * w + x];   // dark glass lets less light through
        for (int sj = 0; sj < n; sj++) for (int si = 0; si < n; si++) {
            float fx = x + (si + .5f) * st - .5f - K * gx * .5f, fy = y + (sj + .5f) * st - .5f - K * gy * .5f;
            int ix = (int)floorf(fx), iy = (int)floorf(fy); float a = fx - ix, bb = fy - iy, e = absorb * wgt;
            if (ix >= 0 && iy >= 0 && ix < w && iy < h) labI_caAcc[(size_t)iy * w + ix] += e * (1 - a) * (1 - bb);
            if (ix + 1 >= 0 && iy >= 0 && ix + 1 < w && iy < h) labI_caAcc[(size_t)iy * w + ix + 1] += e * a * (1 - bb);
            if (ix >= 0 && iy + 1 >= 0 && ix < w && iy + 1 < h) labI_caAcc[(size_t)(iy + 1) * w + ix] += e * (1 - a) * bb;
            if (ix + 1 >= 0 && iy + 1 >= 0 && ix + 1 < w && iy + 1 < h) labI_caAcc[(size_t)(iy + 1) * w + ix + 1] += e * a * bb;
        }
    }
    u32 deep = labI_scale(c.c1, 0.28f), light = c.c2;
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float I = labI_caAcc[(size_t)y * w + x], v = labI_sm(0.75f, 2.2f, I), glow = labI_sm(0.3f, 1.1f, I) * 0.3f;
        u32 col;
        if (c.variant == 0) col = lmix(lmix(deep, c.c1, glow * 2.f), light, v);
        else if (c.variant == 1) { u32 pc = labI_flat(lsrc(b.x0 + x, b.y0 + y)); col = labI_add(labI_scale(pc, 0.12f + glow), pc, v * 1.4f); col = lmix(col, HEX(0xFFFFFF), labI_sm(2.2f, 5.f, I) * .7f); }
        else { col = lmix(lrgb(14, 8, 4), lrgb(150, 70, 10), labI_sm(0.4f, 1.3f, I)); col = lmix(col, lrgb(255, 190, 60), v); col = lmix(col, lrgb(255, 250, 220), labI_sm(2.f, 4.5f, I)); }
        lset(b.x0 + x, b.y0 + y, col);
    }
}
static void labI_caStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 4 || b.h < 4) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t; labI_lum(b, labI_caL); labI_blur(labI_caL, b.w, b.h, 1); labI_equalize(labI_caL); for (float& v : labI_caL) v = 1.f - v; labI_blur(labI_caL, b.w, b.h, tmax(2, (int)(c.size / 3)));
        if ((long)b.w * b.h > 40000) { c.done = true; return; }   // too big to shimmer: end() draws it once
    }
    labI_caRender(c, c.t - labI_t0, 1);
}
static void labI_caEnd(LabCtx& c) { if (labI_ready) labI_caRender(c, c.t - labI_t0, 2); }

// ================================================================ 37 Nodal ================================================================
// A Chladni plate: the box rings in one mode (variant = plate shape, strength = how high the note) and sand is
// scattered over it. Where the plate shakes the sand is thrown about; it comes to rest on the still (nodal) lines.
// The sand takes the picture's colour, so the picture shows only where sand is.
static std::vector<float> labI_sand; static int labI_ndN = 0, labI_ndM = 0;
static inline float labI_ndF(int V, float u, float v, float& fu, float& fv) {   // the plate's vibration at (u, v) in 0..1, and its slope
    const float P = 3.14159265f; float n = (float)labI_ndN, m = (float)labI_ndM;
    switch (V) {
    case 0: case 1: {
        float cnu = cosf(n * P * u), snu = sinf(n * P * u), cmv = cosf(m * P * v), smv = sinf(m * P * v);
        float cmu = cosf(m * P * u), smu = sinf(m * P * u), cnv = cosf(n * P * v), snv = sinf(n * P * v), sg = V == 0 ? -1.f : 1.f;
        fu = -n * P * snu * cmv + sg * -m * P * smu * cnv; fv = -m * P * cnu * smv + sg * -n * P * cmu * snv;
        return cnu * cmv + sg * cmu * cnv;
    }
    case 2: {
        float x = u * 2 - 1, y = v * 2 - 1, r = sqrtf(x * x + y * y) + 1e-4f, th = atan2f(y, x), k = (m - 0.5f) * P;
        float cn = cosf(n * th), sn = sinf(n * th), ck = cosf(k * r), sk = sinf(k * r), fr = -k * cn * sk, ft = -n * sn * ck;
        fu = 2 * (fr * x / r - ft * y / (r * r)); fv = 2 * (fr * y / r + ft * x / (r * r)); return cn * ck;
    }
    default: {
        float k = (n + 2) * 3.5f, x = (u - .5f) * k, y = (v - .5f) * k, a = x * .5f + y * 0.8660254f, b = x * .5f - y * 0.8660254f;
        fu = k * (-sinf(x) - .5f * sinf(a) - .5f * sinf(b)); fv = k * 0.8660254f * (-sinf(a) + sinf(b));
        return cosf(x) + cosf(a) + cosf(b) - 0.3f;
    }
    }
}
static void labI_ndDraw(const LabCtx& c) {
    const labI_Box& b = labI_B; bool round = c.variant == 2; float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f, R = tmin(b.w, b.h) * .5f;
    if (round) { labI_restore(b.x0, b.y0, b.x1, b.y1); ldisc(cx, cy, R, [&](int x, int y, float d) { lblend(x, y, labI_scale(c.c1, 0.85f), lclampf((1 - d) * R + .5f, 0, 1)); }); }
    else labI_fill(b, labI_scale(c.c1, 0.85f));
    for (size_t i = 0; i + 1 < labI_sand.size(); i += 2) {
        float x = labI_sand[i], y = labI_sand[i + 1]; u32 pc = labI_flat(lsrc((int)x, (int)y));
        labI_splat(x, y, pc, 1.f);
    }
}
static void labI_ndStep(LabCtx& c) {
    const labI_Box& b = labI_B; bool round = c.variant == 2;
    if (!labI_ready) {
        labI_B = labI_box(c); if (labI_B.w < 6 || labI_B.h < 6) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t;
        labI_ndN = 1 + (int)(c.str * 5.99f); labI_ndM = labI_ndN + 2 + 2 * (int)(c.str * 1.99f);
        if (c.variant == 2) { labI_ndN = 1 + (int)(c.str * 6.99f); labI_ndM = 2 + (int)(c.str * 3.99f); }
        int count = tmin(70000, (int)(b.w * (float)b.h * lclampf(c.size / 16.f, 0.08f, 2.f))); labI_sand.resize((size_t)count * 2);
        float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f, R = tmin(b.w, b.h) * .5f;
        for (int i = 0; i < count; i++) {
            float x, y; int tries = 0;
            do { x = b.x0 + lrand() * b.w; y = b.y0 + lrand() * b.h; } while (round && (x - cx) * (x - cx) + (y - cy) * (y - cy) > R * R * 0.98f && ++tries < 20);
            labI_sand[(size_t)i * 2] = x; labI_sand[(size_t)i * 2 + 1] = y;
        }
    }
    const float T = 2.4f; bool big = labI_sand.size() / 2 > 26000;   // more grains than one frame can shake
    auto phys = [&](float tau) {
    float cool = lclampf(1.f - tau / T, 0.f, 1.f);
    float sx = 1.f / b.w, sy = 1.f / b.h, kick = tmax(b.w, b.h) * 0.045f * (0.15f + 0.85f * cool);
    float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f, R = tmin(b.w, b.h) * .5f;
    float uo = round ? cx - R : (float)b.x0, vo = round ? cy - R : (float)b.y0, us = round ? 1.f / (2 * R) : sx, vs = round ? 1.f / (2 * R) : sy;
    for (size_t i = 0; i + 1 < labI_sand.size(); i += 2) {
        float& x = labI_sand[i]; float& y = labI_sand[i + 1];
        float u = (x - uo) * us, v = (y - vo) * vs, fx, fy, f = labI_ndF(c.variant, u, v, fx, fy); fx *= us; fy *= vs;
        float g2 = fx * fx + fy * fy + 1e-6f, a = fabsf(f);
        // shaken in proportion to how hard the plate moves there, and slid towards the still line (a damped Newton step)
        float nx = -f * fx / g2 * 0.12f, ny = -f * fy / g2 * 0.12f, nl = sqrtf(nx * nx + ny * ny); if (nl > 1.5f) { nx *= 1.5f / nl; ny *= 1.5f / nl; }
        x += nx + lrands() * kick * tmin(1.f, a * 1.2f) + lrands() * (0.45f + 0.4f * cool);
        y += ny + lrands() * kick * tmin(1.f, a * 1.2f) + lrands() * (0.45f + 0.4f * cool);
        if (round) { float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy); if (d > R - 1) { x = cx + dx / d * (R - 1); y = cy + dy / d * (R - 1); } }
        else { x = lclampf(x, b.x0 + .5f, b.x1 + .5f); y = lclampf(y, b.y0 + .5f, b.y1 + .5f); }
    }
    };
    if (big) { for (float tau = 0; tau < T + 0.3f; tau += 1.f / 30) phys(tau); labI_ndDraw(c); c.done = true; return; }   // too big to watch: settle it at once
    float tau = c.t - labI_t0; phys(tau);
    labI_ndDraw(c);
    if (tau > T + 0.3f) c.done = true;
}

// ================================================================ 38 Afterheat ================================================================
// A thermal camera view of the sheet: hold the button and your warmth soaks in (the longer you hold, the hotter);
// let go and the marks glow, spread and cool down. Variants are what touched the sheet.
static std::vector<float> labI_heat; static int labI_hw = 0, labI_hh = 0, labI_hx0, labI_hy0, labI_hx1, labI_hy1;
static void labI_ahBegin(LabCtx& c) {
    labI_hw = (c.W + 1) / 2 + 2; labI_hh = (c.H + 1) / 2 + 2; labI_heat.assign((size_t)labI_hw * labI_hh, 0.f);
    labI_hx0 = labI_hy0 = 1 << 30; labI_hx1 = labI_hy1 = -1; labI_t0 = 0;
}
static float labI_ahShape(int V, float dx, float dy, float r) {   // 0..1 contact at offset (dx, dy) from the cursor
    auto blob = [](float x, float y, float rx, float ry) { float d = sqrtf(x * x / (rx * rx) + y * y / (ry * ry)); return lclampf(1.2f - d * 1.2f, 0, 1); };
    auto capsule = [&](float x, float y, float ax, float ay, float bx, float by, float w) {
        float vx = bx - ax, vy = by - ay, t = lclampf(((x - ax) * vx + (y - ay) * vy) / (vx * vx + vy * vy), 0, 1), ex = x - ax - vx * t, ey = y - ay - vy * t;
        return lclampf(1.2f - sqrtf(ex * ex + ey * ey) / w * 1.2f, 0, 1);
    };
    switch (V) {
    case 0: return blob(dx, dy, r, r);
    case 1: {   // a hand: palm and five fingers
        float x = dx / (r * 1.8f), y = dy / (r * 1.8f) + 0.2f, v = blob(x, y - 0.35f, 0.55f, 0.52f);
        const float F[5][4] = { { -0.45f, 0.4f, -0.98f, -0.12f }, { -0.3f, -0.05f, -0.47f, -1.02f }, { -0.07f, -0.12f, -0.09f, -1.18f }, { 0.16f, -0.1f, 0.28f, -1.08f }, { 0.36f, 0.0f, 0.6f, -0.78f } };
        for (int k = 0; k < 5; k++) v = tmax(v, capsule(x, y, F[k][0], F[k][1], F[k][2], F[k][3], 0.13f) * 0.9f);
        return v;
    }
    case 2: { float d = sqrtf(dx * dx + dy * dy) / r; return lclampf(1.f - fabsf(d - 0.82f) / 0.18f, 0, 1) * (0.75f + 0.25f * lnoise(dx * .3f, dy * .3f, 5)); }   // a hot mug's ring
    default: { float x = dx / (r * 1.35f), y = dy / (r * 1.35f); return tmax(blob(x + 0.52f, y, 0.55f, 0.72f), blob(x - 0.52f, y, 0.55f, 0.72f)) * (1.f - 0.6f * lclampf(1.f - fabsf(x) / 0.08f, 0, 1)); }   // somebody sat here
    }
}
static inline u32 labI_thermal(float t) {
    static const int P[7][3] = { { 10, 0, 30 }, { 60, 0, 110 }, { 150, 0, 140 }, { 230, 30, 60 }, { 255, 120, 0 }, { 255, 210, 30 }, { 255, 255, 230 } };
    t = lclampf(t, 0, 1) * 6.f; int i = tmin(5, (int)t); float f = t - i;
    return lrgb((int)(P[i][0] + (P[i + 1][0] - P[i][0]) * f), (int)(P[i][1] + (P[i + 1][1] - P[i][1]) * f), (int)(P[i][2] + (P[i + 1][2] - P[i][2]) * f));
}
static u32 labI_ahLut[257]; static u8 labI_ahA[257];
// redraws the warm area; a big one is refreshed in interlaced rows (row y when y % every == phase), like a camera scan
static void labI_ahShow(int every = 1, int phase = 0) {
    if (labI_hx1 < 0) return;
    if (!labI_ahA[256]) for (int i = 0; i <= 256; i++) {   // heat -> camera colour and how much it covers the sheet
        float hv = i / 256.f, t = sqrtf(hv);
        labI_ahLut[i] = lmix(lrgb(20, 0, 45), labI_thermal(t * 0.97f + 0.03f), labI_sm(0.0f, 0.12f, hv));
        labI_ahA[i] = (u8)lroundf(255 * labI_sm(0.0f, 0.05f, hv)); if (i == 256) labI_ahA[i] = 255;
    }
    int X0 = tmax(0, labI_hx0 * 2 - 2), Y0 = tmax(0, labI_hy0 * 2 - 2), X1 = tmin(g_doc.w - 1, labI_hx1 * 2 + 3), Y1 = tmin(g_doc.h - 1, labI_hy1 * 2 + 3);
    const int HW = labI_hw;
    for (int y = Y0; y <= Y1; y++) {
        if (every > 1 && y % every != phase) continue;
        float fy = y * .5f - .25f; int gy = lclampi((int)floorf(fy), 0, labI_hh - 2); float v = lclampf(fy - gy, 0, 1);
        const float* r0 = &labI_heat[(size_t)gy * HW]; const float* r1 = r0 + HW;
        for (int x = X0; x <= X1; x++) {
            float fx = x * .5f - .25f; int gx = lclampi((int)floorf(fx), 0, HW - 2); float u = lclampf(fx - gx, 0, 1);
            float hv = (r0[gx] * (1 - u) + r0[gx + 1] * u) * (1 - v) + (r1[gx] * (1 - u) + r1[gx + 1] * u) * v;
            int i = lclampi((int)(hv * 256.f), 0, 256);
            if (labI_ahA[i] <= 1) { size_t k = (size_t)y * g_doc.w + x; if (g_act.L->col[k] != g_act.sc[k]) lcopy(x, y, x, y); continue; }
            lset(x, y, lmix(labI_flat(lsrc(x, y)), labI_ahLut[i], labI_ahA[i] / 255.f));
        }
    }
}
static void labI_ahGrow(int x0, int y0, int x1, int y1) {
    labI_hx0 = tmax(1, tmin(labI_hx0, x0)); labI_hy0 = tmax(1, tmin(labI_hy0, y0)); labI_hx1 = tmin(labI_hw - 2, tmax(labI_hx1, x1)); labI_hy1 = tmin(labI_hh - 2, tmax(labI_hy1, y1));
}
static void labI_ahDiffuse(float keep, float spread) {   // spread a little (spread = each neighbour's share) and cool down
    if (labI_hx1 < 0) return;
    labI_ahGrow(labI_hx0 - 1, labI_hy0 - 1, labI_hx1 + 1, labI_hy1 + 1);
    static std::vector<float> t; int w = labI_hx1 - labI_hx0 + 1, h = labI_hy1 - labI_hy0 + 1; t.resize((size_t)w * h);
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        int gx = labI_hx0 + x, gy = labI_hy0 + y; const float* p = &labI_heat[(size_t)gy * labI_hw + gx];
        t[(size_t)y * w + x] = (p[0] * (1.f - 4 * spread) + (p[-1] + p[1] + p[-labI_hw] + p[labI_hw]) * spread) * keep;
    }
    for (int y = 0; y < h; y++) memcpy(&labI_heat[(size_t)(labI_hy0 + y) * labI_hw + labI_hx0], &t[(size_t)y * w], sizeof(float) * w);
}
static void labI_ahStep(LabCtx& c) {
    if (c.held) {
        float r = tmax(2.f, c.r), ext = c.variant == 1 ? r * 2.6f : c.variant == 3 ? r * 1.9f : r * 1.2f;
        // touch all along the way since the last frame so a fast drag still leaves a trail
        float mdx = c.x - c.px, mdy = c.y - c.py; int steps = tmax(1, tmin(16, (int)(sqrtf(mdx * mdx + mdy * mdy) / tmax(1.f, r * 0.4f))));
        float rate = (3.f + 9.f * c.str) * c.dt / steps;
        for (int s = 1; s <= steps; s++) {
            float cx = c.px + mdx * s / steps, cy = c.py + mdy * s / steps;
            int gx0 = (int)floorf((cx - ext) / 2), gy0 = (int)floorf((cy - ext) / 2), gx1 = (int)ceilf((cx + ext) / 2), gy1 = (int)ceilf((cy + ext) / 2);
            gx0 = tmax(1, gx0); gy0 = tmax(1, gy0); gx1 = tmin(labI_hw - 2, gx1); gy1 = tmin(labI_hh - 2, gy1);
            for (int gy = gy0; gy <= gy1; gy++) for (int gx = gx0; gx <= gx1; gx++) {
                float k = labI_ahShape(c.variant, gx * 2 + 1 - cx, gy * 2 + 1 - cy, r); if (k <= 0) continue;
                float& hv = labI_heat[(size_t)gy * labI_hw + gx]; float target = 0.25f + 0.85f * k; if (hv < target) hv = tmin(target, hv + rate * k * (target + 0.1f - hv));
            }
            labI_ahGrow(gx0, gy0, gx1, gy1);
        }
        labI_ahDiffuse(1.f, lclampf(0.006f * c.dt * 30.f, 0, 0.2f));
    } else {
        labI_ahDiffuse(powf(0.55f, c.dt / 3.f), lclampf(0.009f * c.dt * 30.f, 0, 0.2f));   // nearly half the heat is gone when the camera stops looking
    }
    // a big warm area is refreshed in interlaced rows so no frame redraws more than ~70000 pixels
    long area = (long)(labI_hx1 - labI_hx0 + 1) * (labI_hy1 - labI_hy0 + 1) * 4; int every = (int)tmin(8L, 1 + area / 70000);
    labI_ahShow(every, c.step % every);
}
static void labI_ahEnd(LabCtx& c) { (void)c; labI_ahShow(); labI_heat.clear(); labI_heat.shrink_to_fit(); }

// ================================================================ 39 Sonograph ================================================================
// Voiceprint: the box becomes a sonogram with time and frequency axes. The picture is the voice's fundamental in
// the low band, and every shape is repeated upward as its overtones (2x, 3x, 4x... the frequency, fainter), the way
// a real sound would show; a playhead runs across it. Ultrasound: a medical scan fan with echoes off the picture's
// edges, speckle, and acoustic shadows behind anything solid.
static std::vector<u32> labI_sgImg;
static inline u32 labI_magma(float t) {
    static const int P[6][3] = { { 4, 4, 14 }, { 40, 12, 90 }, { 130, 30, 120 }, { 225, 70, 80 }, { 253, 170, 90 }, { 252, 250, 190 } };
    t = lclampf(t, 0, 1) * 5.f; int i = tmin(4, (int)t); float f = t - i;
    return lrgb((int)(P[i][0] + (P[i + 1][0] - P[i][0]) * f), (int)(P[i][1] + (P[i + 1][1] - P[i][1]) * f), (int)(P[i][2] + (P[i + 1][2] - P[i][2]) * f));
}
static void labI_sgVoice(const LabCtx& c) {
    const labI_Box& b = labI_B; int w = b.w, h = b.h; labI_sgImg.assign((size_t)w * h, lrgb(4, 4, 14));
    int ml = tmin(16, w / 6), mb = tmin(10, h / 6), pw = w - ml - 1, ph = h - mb - 1; if (pw < 4 || ph < 4) return;
    std::vector<float> L; labI_lum(b, L);
    // darkness, with the plain background pushed down to silence (relative to the box's own average)
    double mean = 0; for (float v : L) mean += v; mean /= L.size();
    std::vector<float> D((size_t)w * h); for (size_t i = 0; i < D.size(); i++) D[i] = lclampf((float)((mean + 0.08 - L[i]) * 2.2), 0, 1);
    std::vector<float> E((size_t)w * h);   // edges add a click
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { float gx = labI_at(L, w, h, x + 1, y) - labI_at(L, w, h, x - 1, y), gy = labI_at(L, w, h, x, y + 1) - labI_at(L, w, h, x, y - 1); E[(size_t)y * w + x] = lclampf(sqrtf(gx * gx + gy * gy) * 2.5f, 0, 1); }
    float band = 0.34f, gain = 0.6f + 1.2f * c.str;
    for (int j = 0; j < ph; j++) for (int i = 0; i < pw; i++) {
        float f = (ph - 1 - j + .5f) / ph, t = (i + .5f) / pw, e = 0;
        float sx = t * (w - 1);
        for (int k = 1; k <= 6; k++) {
            float fb = f / k / band; if (fb > 1.f) continue; if (fb < 0.03f) break;
            float sy = (1.f - fb) * (h - 1); float tone = labI_bil(D, w, h, sx, sy) + 0.6f * labI_bil(E, w, h, sx, sy);
            e += tone / powf((float)k, 1.1f);
        }
        float noise = lhash(i, j, c.seed) * 0.08f + lnoise(i * 0.15f, j * 0.6f, c.seed) * 0.08f;
        labI_sgImg[(size_t)(j)*w + ml + 1 + i] = labI_magma(lclampf(e * gain * 0.8f + noise, 0, 1));
    }
    // axes, ticks and labels
    u32 ax = lrgb(170, 170, 185);
    auto put = [&](int x, int y, u32 col) { if (x >= 0 && y >= 0 && x < w && y < h) labI_sgImg[(size_t)y * w + x] = col; };
    for (int y = 0; y <= ph; y++) put(ml, y, ax);
    for (int x = ml; x < w; x++) put(x, ph, ax);
    const char* fl[3] = { "0", "4K", "8K" };
    for (int k = 0; k <= 2; k++) { int y = ph - k * (ph - 1) / 2; put(ml - 1, y, ax); put(ml - 2, y, ax);
        ltext((float)(ml - 3 - (k ? 7 : 3)), (float)tmin(ph - 5, tmax(0, y - 2)), 1.f, fl[k], [&](int x, int yy) { put(x, yy, ax); }); }
    int secs = tmax(1, pw / 40);
    for (int s = 0; s <= secs; s++) { int x = ml + 1 + s * (pw - 1) / secs; put(x, ph + 1, ax); put(x, ph + 2, ax);
        char buf[8]; snprintf(buf, sizeof buf, s == secs ? "%dS" : "%d", s); float tw = (float)strlen(buf) * 4 - 1;
        ltext(lclampf(x - tw * .5f, (float)ml, w - tw), (float)(ph + 4), 1.f, buf, [&](int xx, int yy) { put(xx, yy, ax); }); }
    // a play button: it is a sound after all
    for (int y = 0; y < 7; y++) for (int x = 0; x <= (y < 4 ? y : 6 - y); x++) put(ml + 3 + x, 2 + y, lrgb(255, 255, 255));
}
static void labI_sgSound(const LabCtx& c) {
    const labI_Box& b = labI_B; int w = b.w, h = b.h; labI_sgImg.assign((size_t)w * h, lrgb(0, 0, 0));
    std::vector<float> L; labI_lum(b, L); labI_blur(L, w, h, 1); labI_dark(L);
    float axp = w * .5f, ayp = 2.f, R = h - 4.f, r0 = R * 0.06f, span = tmin(0.8f, asinf(lclampf((w * .5f - 3) / R, 0.2f, 1.f)));
    int nb = tmax(8, (int)(2 * span * R)), nr = tmax(8, (int)(R - r0));
    std::vector<float> P((size_t)nb * nr);
    float gain = 0.8f + 1.4f * c.str;
    for (int bi = 0; bi < nb; bi++) {
        float th = -span + 2 * span * (bi + .5f) / nb, s = sinf(th), co = cosf(th), energy = 1.f, prev = -1;
        for (int ri = 0; ri < nr; ri++) {
            float r = r0 + ri, x = axp + s * r, y = ayp + co * r, l = labI_bil(L, w, h, x - .5f, y - .5f);
            if (prev < 0) prev = l;
            float echo = lclampf(fabsf(l - prev) * 4.f, 0, 1); prev = l;
            float tissue = 0.06f + 0.75f * l * l;   // dark = dense tissue, speckly; light = fluid, black
            float speck = lnoise(r * 0.55f, bi * 0.22f, c.seed); speck = speck * speck * 1.6f;
            float v = (tissue * speck + echo * 1.4f) * energy * (1.f - 0.35f * ri / nr) * gain;
            energy *= 1.f - echo * 0.45f; energy = tmax(energy, 0.12f);   // acoustic shadow behind strong echoes
            P[(size_t)bi * nr + ri] = v;
        }
    }
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
        float dx = x + .5f - axp, dy = y + .5f - ayp, r = sqrtf(dx * dx + dy * dy), th = atan2f(dx, dy);
        if (r < r0 || r > R || fabsf(th) > span) continue;
        float fb = (th + span) / (2 * span) * nb - .5f, fr = r - r0;
        float v = labI_bil(P, nr, nb, fr, fb);
        float edge = lclampf((R - r) * .5f, 0, 1) * lclampf((span - fabsf(th)) * R * .5f, 0, 1);
        int g = (int)(lclampf(v, 0, 1.1f) * 235 * edge);
        labI_sgImg[(size_t)y * w + x] = lrgb(g, g, (int)(g * 0.93f));
    }
    // depth marks down the right side of the fan and the probe's settings
    u32 ui = lrgb(200, 200, 200);
    auto put = [&](int x, int y, u32 col) { if (x >= 0 && y >= 0 && x < w && y < h) labI_sgImg[(size_t)y * w + x] = col; };
    for (int k = 1; k <= 5; k++) { float r = r0 + (R - r0) * k / 5.f; int x = (int)(axp + sinf(span) * r) + 3, y = (int)(ayp + cosf(span) * r);
        put(x, y, ui); put(x + 1, y, ui); if (k % 2 == 0 && w > 60) { char buf[4]; snprintf(buf, sizeof buf, "%d", k); ltext((float)x + 3, (float)y - 2, 1.f, buf, [&](int xx, int yy) { put(xx, yy, ui); }); } }
    if (w > 70) { ltext(2, 2, 1.f, "3.5MHZ", [&](int x, int y) { put(x, y, ui); }); ltext(w - 18.f, 2, 1.f, "GQ1", [&](int x, int y) { put(x, y, ui); }); }
}
static int labI_sgHead = -1;
static void labI_sgShow(int head) {
    const labI_Box& b = labI_B;
    auto col = [&](int x) { for (int y = 0; y < b.h; y++) lset(b.x0 + x, b.y0 + y, labI_sgImg[(size_t)y * b.w + x]); };
    if (labI_sgHead < 0) for (int x = 0; x < b.w; x++) col(x);
    else for (int dx = -1; dx <= 1; dx++) if (labI_sgHead + dx >= 0 && labI_sgHead + dx < b.w) col(labI_sgHead + dx);
    labI_sgHead = head;
    if (head >= 0) { int mb = tmin(10, b.h / 6); for (int y = 0; y < b.h - mb - 1; y++) { lset(b.x0 + head, b.y0 + y, lrgb(80, 255, 120)); lblend(b.x0 + head - 1, b.y0 + y, lrgb(80, 255, 120), .35f); lblend(b.x0 + head + 1, b.y0 + y, lrgb(80, 255, 120), .35f); } }
}
static void labI_sgStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); if (labI_B.w < 12 || labI_B.h < 12) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t; labI_sgHead = -1;
        if (c.variant == 1) labI_sgSound(c); else labI_sgVoice(c);
        labI_sgShow(-1);
        if (c.variant == 1) { c.done = true; return; }
    }
    const labI_Box& b = labI_B; int ml = tmin(16, b.w / 6);
    float tau = c.t - labI_t0; int head = ml + 1 + (int)((b.w - ml - 3) * lclampf(tau / 1.8f, 0, 1));
    labI_sgShow(head);
}
static void labI_sgEnd(LabCtx& c) { (void)c; if (labI_ready && labI_sgHead >= 0) labI_sgShow(-1); }

// ================================================================ 40 Twofold ================================================================
// Two sheets of ruled lines over the box. The second sheet's lines are nudged sideways by the picture's darkness,
// so where the two sheets fall in and out of step a moiré appears, and the moiré is the picture. Sheet two slides
// into place when you let go.
static std::vector<float> labI_tfD;
static void labI_tfDraw(const LabCtx& c, float slide, bool final) {
    const labI_Box& b = labI_B; float p = tmax(2.5f, c.size * 0.5f), hw = p * 0.24f, k = 0.5f + 2.5f * c.str;
    float tilt = c.variant == 1 ? 0.045f : 0.f, pB = c.variant == 0 ? p * 1.07f : p;
    if (c.variant == 2) k = 0.5f;   // Tone: exactly half a line apart at full darkness
    auto cov = [&](float u) { float d = fabsf(u - floorf(u) - .5f) * p; return lclampf(hw + .5f - (p * .5f - d), 0, 1); };
    float cx = b.x0 + b.w * .5f, cy = b.y0 + b.h * .5f;
    for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
        float D = labI_tfD[(size_t)(y - b.y0) * b.w + (x - b.x0)];
        float a = cov((x + .5f) / p);
        float xb = (c.variant == 2 ? x + .5f : x + .5f - cx) + (y + .5f - cy) * tilt;   // Tone: the sheets start exactly in step
        float bb = cov(xb / pB + k * D + slide);
        float t = 1.f - (1.f - a) * (1.f - bb);
        if (final) { lset(x, y, c.c2); lpaint(x, y, t); } else lset(x, y, lmix(c.c2, c.c1, t));
    }
}
static void labI_tfStep(LabCtx& c) {
    if (!labI_ready) {
        labI_B = labI_box(c); const labI_Box& b = labI_B; if (b.w < 4 || b.h < 4) { c.done = true; return; }
        labI_ready = true; labI_t0 = c.t;
        labI_lum(b, labI_tfD); labI_blur(labI_tfD, b.w, b.h, tmax(1, (int)(c.size * 0.4f))); labI_equalize(labI_tfD);
        if ((long)b.w * b.h > 110000) { c.done = true; return; }   // too big to slide: end() draws it once
    }
    float tau = c.t - labI_t0; float e = lclampf(tau / 1.2f, 0, 1); e = 1 - (1 - e) * (1 - e) * (1 - e);
    labI_tfDraw(c, (1.f - e) * 3.f, false);
}
static void labI_tfEnd(LabCtx& c) { if (labI_ready) labI_tfDraw(c, 0, true); }

// ================================================================ the table ================================================================
static const LabTool LAB_TOOLS_I[] = {
    { "Pendulism", "Drag a box: its rows become strings tied to two posts, sagging under the picture's weight (dark = heavy). Strength = how far they sag. Plumb: columns swing as a pendulum wave.",
      "f2,1,1,13,k f13,1,1,13,k Q3,3,6,5,10,5,13,3,r Q3,6,6,9,10,9,13,6,b Q3,9,5,13,8,14,11,13,13,9,E p2,0,k p13,0,k",
      LK_BOX, 2.4f, labI_begin, labI_pnStep, labI_pnEnd, "Beads|Ink|Plumb", 12 },
    { "Remainder", "Drag a box: it becomes a solid block of ink and bites are taken out where the picture is light. Windows show its colours; Bites go through. Size = biggest bite.",
      "f1,1,14,14,k O5,5,3,w O5,5,2,b O11,5,2,w O11,5,1,r O8,11,3,w O8,11,2,y O13,13,2,. O2,13,1,.",
      LK_BOX, 1.6f, labI_begin, labI_rmStep, labI_rmEnd, "Windows|Bites", 24 },
    { "Bearing", "Drag a box: it fills with iron filings that only turn, swinging into line with the picture's field. Size = spacing, strength = filing length.",
      "f0,0,16,16,w f3,6,5,4,r f8,6,5,4,b r3,6,10,4,k l1,4,2,3,k l4,2,5,1,k l7,1,8,1,k l10,1,11,2,k l13,3,14,4,k l1,11,2,12,k l4,13,5,14,k l7,14,8,14,k l10,13,11,14,k l13,12,14,11,k l0,8,1,8,k l14,8,15,8,k",
      LK_BOX, 1.8f, labI_begin, labI_brStep, labI_brEnd, "Contour|Radiate", 10 },
    { "Gnomon", "Drag: plants invisible sticks an hour apart and draws only their shadows, from long 6 am ones to short noon ones to evening. Strength = stick height. Sundial adds the hours.",
      "E0,6,15,15,s e0,6,15,15,k t8,11,1,8,2,11,g t8,11,4,7,5,9,g t8,11,12,7,11,9,g t8,11,8,2,9,11,k l8,2,8,11,k O12,2,2,y o12,2,2,Y",
      LK_BRUSH, 0, labI_gnBegin, labI_gnStep, nullptr, "Lollipops|Sticks|Sundial", 26 },
    { "Tributary", "Drag a box: rain falls hardest on the dark parts and runs downhill into rivers that widen where they join. Variant = where the water drains.",
      "f0,0,16,16,s l8,15,8,10,b l8,11,9,10,b l8,10,4,6,b l8,10,12,5,b l4,6,2,2,n l4,6,6,2,n l12,5,10,1,n l12,5,14,2,n l7,15,9,15,b l7,14,9,14,b",
      LK_BOX, 2.0f, labI_begin, labI_trStep, labI_trEnd, "South|Coast|Plughole", 12 },
    { "Caustica", "Drag a box: see it through rippled glass (the picture's dark parts are the roughest), only the bright lines where the light piles up are drawn. Strength = how strongly the glass bends light, size = ripple size.",
      "f0,0,16,16,n Q0,4,3,2,6,5,9,3,12,6,15,4,c Q2,0,3,2,2,6,4,9,3,13,2,15,c Q10,0,9,3,11,7,10,11,12,15,c Q0,11,4,10,7,12,11,10,15,12,w p3,2,w p11,6,w p4,10,w",
      LK_BOX, 1.6f, labI_begin, labI_caStep, labI_caEnd, "Water|Glass|Gold", 30 },
    { "Nodal", "Drag a box: sand on a ringing plate settles on the still lines, and the picture shows only where sand is. Variant = plate shape, strength = the note (pattern).",
      "f0,0,16,16,n l1,1,14,14,y l1,14,14,1,y o8,8,4,s p2,8,y p13,8,y p8,2,y p8,13,y p4,4,w p11,11,w",
      LK_BOX, 3.0f, labI_begin, labI_ndStep, nullptr, "Square|Diagonal|Round|Hex", 16 },
    { "Afterheat", "Hold the button on the picture: your warmth soaks in (longer = hotter). Let go and the thermal-camera marks spread and cool. Variant = what touched it.",
      "f0,0,16,16,n E3,6,12,15,m E4,7,11,14,r E5,8,10,13,o E6,9,9,12,y f3,2,2,6,m f6,1,2,7,m f9,1,2,7,m f12,3,2,6,m f4,3,1,4,r f7,2,1,5,o f10,2,1,5,o",
      LK_HOLD, 3.0f, labI_ahBegin, labI_ahStep, labI_ahEnd, "Fingertip|Hand|Mug|Sat Here", 40 },
    { "Sonograph", "Drag a box: Voiceprint turns it into a playable sonogram (dark = loud, every shape echoed upward as overtones). Ultrasound: a medical scan with echoes and shadows.",
      "f0,0,16,16,k l1,1,1,14,G l1,14,15,14,G f3,11,10,2,m f3,8,10,1,r f3,6,10,1,o f4,4,8,1,y p5,3,s p9,3,s l12,1,12,13,e",
      LK_BOX, 1.9f, labI_begin, labI_sgStep, labI_sgEnd, "Voiceprint|Ultrasound", 20 },
    { "Twofold", "Drag a box: two sheets of ruled lines cover it, the second nudged by the picture, and the picture appears as their moire. Size = line spacing, strength = nudge.",
      "f0,0,16,16,w l1,0,1,15,k l3,0,3,15,k l5,0,5,15,k l7,0,7,15,k l9,0,9,15,k l11,0,11,15,k l13,0,13,15,k l15,0,15,15,k l-6,0,-1,15,m l-4,0,1,15,m l-2,0,3,15,m l0,0,5,15,m l2,0,7,15,m l4,0,9,15,m l6,0,11,15,m l8,0,13,15,m l10,0,15,15,m l12,0,17,15,m l14,0,19,15,m",
      LK_BOX, 1.3f, labI_begin, labI_tfStep, labI_tfEnd, "Fringes|Tilted|Tone", 8 },
};

#pragma once
// Lab tools, set B: optics, lenses, glass and space-bending. See lab.h for the LabTool / LabCtx API and the pixel helpers.
// Everything that moves pixels reads the snapshot (lsrc / lsample) and writes with lsetfx / lcopy, so the picture never
// smears into mush however long you hold, and shader paint keeps animating wherever it ends up. Pixel centres are at
// (x + .5, y + .5): the "source" points handed to labB_put are in that space.

// ---------------------------------------------------------------- shared helpers ----------------------------------------------------------------
static inline float labB_ss(float a, float b, float x) { float t = lclampf((x - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline u32 labB_fxAt(float fx, float fy) { return lsrcfx((int)floorf(fx), (int)floorf(fy)); }
static inline void labB_put(int x, int y, float fx, float fy) { lsetfx(x, y, lsample(fx, fy), labB_fxAt(fx, fy)); }      // what the snapshot shows at (fx, fy)
static inline void labB_putc(int x, int y, u32 c, float fx, float fy) { lsetfx(x, y, c, labB_fxAt(fx, fy)); }
static inline void labB_rot(float& x, float& y, float a) { float c = cosf(a), s = sinf(a), nx = x * c - y * s; y = x * s + y * c; x = nx; }
static inline u32 labB_mul(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }
static inline u32 labB_satur(u32 c, float s) {   // saturation: 0 grey, 1 as is, > 1 more
    float l = (float)lluma(c); return lrgb((int)(l + (CR(c) - l) * s), (int)(l + (CG(c) - l) * s), (int)(l + (CB(c) - l) * s), CA(c));
}
static inline u32 labB_contrast(u32 c, float k) { return lrgb((int)(128 + (CR(c) - 128) * k), (int)(128 + (CG(c) - 128) * k), (int)(128 + (CB(c) - 128) * k), CA(c)); }

// a remembered box of canvas pixels (lenses put back what they covered last frame before drawing again)
struct labB_Rect { int x0 = 0, y0 = 0, x1 = -1, y1 = -1; };
static labB_Rect labB_prev;
static labB_Rect labB_rectAround(float cx, float cy, float rx, float ry) {
    labB_Rect b; b.x0 = tmax(0, (int)floorf(cx - rx)); b.y0 = tmax(0, (int)floorf(cy - ry)); b.x1 = tmin(g_doc.w - 1, (int)ceilf(cx + rx)); b.y1 = tmin(g_doc.h - 1, (int)ceilf(cy + ry)); return b;
}
static void labB_restore(const labB_Rect& b) { if (b.x1 < b.x0 || b.y1 < b.y0) return; lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lcopy(x, y, x, y); }); }

// summed-area table of the snapshot over a box (premultiplied), for O(1) box averages: blocks and blur of any size
static std::vector<u32> labB_S; static int labB_Sx = 0, labB_Sy = 0, labB_Sw = 0, labB_Sh = 0;
static void labB_satBuild(int x0, int y0, int x1, int y1) {
    x0 = tmax(0, x0); y0 = tmax(0, y0); x1 = tmin(g_doc.w - 1, x1); y1 = tmin(g_doc.h - 1, y1);
    labB_Sx = x0; labB_Sy = y0; labB_Sw = x1 - x0 + 1; labB_Sh = y1 - y0 + 1; if (labB_Sw <= 0 || labB_Sh <= 0) { labB_Sw = labB_Sh = 0; return; }
    size_t stride = (size_t)(labB_Sw + 1) * 4, n = stride * (labB_Sh + 1); if (labB_S.size() < n) labB_S.resize(n);
    u32* S = labB_S.data(); for (size_t i = 0; i < stride; i++) S[i] = 0;
    for (int y = 0; y < labB_Sh; y++) {
        u32* row = S + (size_t)(y + 1) * stride; const u32* up = row - stride; row[0] = row[1] = row[2] = row[3] = 0; u32 acc[4] = { 0, 0, 0, 0 };
        const u32* src = &g_act.sc[(size_t)(y0 + y) * g_doc.w + x0];
        for (int x = 0; x < labB_Sw; x++) {
            u32 c = src[x], a = CA(c); acc[0] += (CR(c) * a + 127) / 255; acc[1] += (CG(c) * a + 127) / 255; acc[2] += (CB(c) * a + 127) / 255; acc[3] += a;
            u32* o = row + (x + 1) * 4; const u32* u = up + (x + 1) * 4; o[0] = u[0] + acc[0]; o[1] = u[1] + acc[1]; o[2] = u[2] + acc[2]; o[3] = u[3] + acc[3];
        }
    }
}
static u32 labB_satAvg(int ax, int ay, int bx, int by) {   // inclusive canvas coordinates, clipped to the table
    if (!labB_Sw) return 0;
    ax = lclampi(ax - labB_Sx, 0, labB_Sw - 1); bx = lclampi(bx - labB_Sx, 0, labB_Sw - 1); ay = lclampi(ay - labB_Sy, 0, labB_Sh - 1); by = lclampi(by - labB_Sy, 0, labB_Sh - 1);
    size_t stride = (size_t)(labB_Sw + 1) * 4; const u32* S = labB_S.data();
    const u32 *p11 = S + (size_t)(by + 1) * stride + (bx + 1) * 4, *p01 = S + (size_t)(by + 1) * stride + ax * 4, *p10 = S + (size_t)ay * stride + (bx + 1) * 4, *p00 = S + (size_t)ay * stride + ax * 4;
    u32 s[4]; for (int k = 0; k < 4; k++) s[k] = p11[k] - p01[k] - p10[k] + p00[k];
    if (!s[3]) return 0;
    int n = (bx - ax + 1) * (by - ay + 1);
    return lrgb((int)((unsigned long long)s[0] * 255 / s[3]), (int)((unsigned long long)s[1] * 255 / s[3]), (int)((unsigned long long)s[2] * 255 / s[3]), (int)(s[3] / n));
}

// ---------------------------------------------------------------- 1. Foveated Lens ----------------------------------------------------------------
// The middle of the lens (the fovea) stays perfectly sharp; outwards the picture is rendered in rings of coarser and
// coarser detail, the way VR headsets only spend pixels where your eye is looking. It's a lens: drag it around and
// the picture behind it comes back; where you let go it stays.
static float labB_fovLX, labB_fovLY;
static void labB_fovBegin(LabCtx&) { labB_prev = labB_Rect(); labB_fovLX = labB_fovLY = -1e9f; }
static void labB_fovStep(LabCtx& c) {
    if (fabsf(c.x - labB_fovLX) + fabsf(c.y - labB_fovLY) < 0.5f) return;
    labB_fovLX = c.x; labB_fovLY = c.y;
    labB_restore(labB_prev);
    float R = tmax(6.f, c.r), f = 0.26f; int lv = 4 + (int)lroundf(c.str * 2.f), maxB = 1 << lv; float blurMax = 3.f + c.str * 16.f;
    labB_Rect b = labB_rectAround(c.x, c.y, R + 1, R + 1);
    labB_satBuild(b.x0 - maxB - 20, b.y0 - maxB - 20, b.x1 + maxB + 20, b.y1 + maxB + 20);
    int V = c.variant;
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        if (d < f) return;
        float t = (d - f) / (1 - f); u32 o;
        if (V == 0 || V == 3) {
            int k = tmin(lv, 1 + (int)(t * lv)), B = 1 << k, bx0 = x / B * B, by0 = y / B * B;
            o = labB_satAvg(bx0, by0, bx0 + B - 1, by0 + B - 1);
            if (V == 3) {   // tracker: also fewer colours and less colour the further out
                int m = tmax(2, (1 << (7 - k)) - 1);
                auto pz = [&](int v) { return (int)lroundf(lroundf(v / 255.f * m) * 255.f / m); };
                o = labB_satur(o, 1.f - t * 0.6f); o = lrgb(pz(CR(o)), pz(CG(o)), pz(CB(o)), CA(o));
            }
        } else {
            int br = (int)lroundf(powf(t, 1.15f) * blurMax);
            o = labB_satAvg(x - br, y - br, x + br, y + br);
            if (V == 2) { o = labB_satur(o, 1.f - t * 0.95f); o = labB_contrast(o, 1.f - t * 0.45f); o = labB_mul(o, 1.f - t * 0.25f); }
            float rim = labB_ss(0.86f, 1.f, d); if (rim > 0) o = lmix(o, lsrc(x, y), rim);   // a soft rim, so the lens melts into the picture
        }
        lsetfx(x, y, o, lsrcfx(x, y));
    });
    if (V == 3) {   // the eye-tracker reticle: a ring round the fovea and four ticks
        float rf = R * f;
        ldisc(c.x, c.y, rf + 2, [&](int x, int y, float d) { float e = fabsf(d * (rf + 2) - rf); if (e < 1.2f) lpaint(x, y, tmin(1.f, 1.2f - e)); });
        for (int k = 0; k < 4; k++) { float a = k * 1.5707963f + 0.785398f, ca = cosf(a), sa = sinf(a); lpaintLine(c.x + ca * (rf + 3), c.y + sa * (rf + 3), c.x + ca * (rf + 3 + R * 0.12f), c.y + sa * (rf + 3 + R * 0.12f), 0.7f, 1.f); }
        lpaintDot(c.x, c.y, 0.9f, 1.f);
    }
    labB_prev = b;
}

// ---------------------------------------------------------------- 2. Fisheye ----------------------------------------------------------------
// Hold to swell the picture up under the cursor like a drop of water (or suck it in). The bend is kept as a field of
// offsets and every frame renders from the original picture, so it can grow huge without going blurry-mushy.
static std::vector<float> labB_FX, labB_FY, labB_TX, labB_TY;
static void labB_fishBegin(LabCtx&) { labB_FX.assign((size_t)g_doc.w * g_doc.h, 0.f); labB_FY.assign((size_t)g_doc.w * g_doc.h, 0.f); }
static void labB_fishStep(LabCtx& c) {
    float R = tmax(3.f, c.r), amt = (0.008f + 0.04f * c.str) * lclampf(c.dt * 60.f, 0.2f, 3.f);
    float sgn = (c.variant == 1) != (c.btn == 1) ? -1.f : 1.f;   // pinch / right-click: the other way
    int W = g_doc.w, H = g_doc.h, m = 2;
    labB_Rect b = labB_rectAround(c.x, c.y, R + m, R + m); int bw = b.x1 - b.x0 + 1, bh = b.y1 - b.y0 + 1; if (bw <= 0 || bh <= 0) return;
    if ((int)labB_TX.size() < bw * bh) { labB_TX.resize(bw * bh); labB_TY.resize(bw * bh); }
    for (int y = 0; y < bh; y++) for (int x = 0; x < bw; x++) { size_t i = (size_t)(b.y0 + y) * W + b.x0 + x; labB_TX[y * bw + x] = labB_FX[i]; labB_TY[y * bw + x] = labB_FY[i]; }
    auto fld = [&](float qx, float qy, float& ox, float& oy) {   // bilinear in the copied field (centre coords)
        float fx = lclampf(qx - .5f - b.x0, 0, bw - 1.001f), fy = lclampf(qy - .5f - b.y0, 0, bh - 1.001f); int x0 = (int)fx, y0 = (int)fy; float u = fx - x0, v = fy - y0;
        int x1 = tmin(x0 + 1, bw - 1), y1 = tmin(y0 + 1, bh - 1);
        ox = (labB_TX[y0 * bw + x0] * (1 - u) + labB_TX[y0 * bw + x1] * u) * (1 - v) + (labB_TX[y1 * bw + x0] * (1 - u) + labB_TX[y1 * bw + x1] * u) * v;
        oy = (labB_TY[y0 * bw + x0] * (1 - u) + labB_TY[y0 * bw + x1] * u) * (1 - v) + (labB_TY[y1 * bw + x0] * (1 - u) + labB_TY[y1 * bw + x1] * u) * v;
    };
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        float w = (1 - d * d); w *= w; float s = 1.f - sgn * amt * w;
        float px = x + .5f, py = y + .5f, qx = c.x + (px - c.x) * s, qy = c.y + (py - c.y) * s, ox, oy; fld(qx, qy, ox, oy);
        float nx = qx + ox - px, ny = qy + oy - py; size_t i = (size_t)y * W + x; labB_FX[i] = nx; labB_FY[i] = ny;
        float sx = lclampf(px + nx, 0.5f, W - .5f), sy = lclampf(py + ny, 0.5f, H - .5f); labB_put(x, y, sx, sy);
    });
}

// ---------------------------------------------------------------- 3. Frosted Glass ----------------------------------------------------------------
// Paint a pane of textured glass over the picture. Each spot is worked out from the original, so going over it again
// changes nothing: it never builds up into mud.
static void labB_frostStep(LabCtx& c) {
    u32 s = c.seed; int V = c.variant; float R = tmax(2.f, c.r);
    float P = 5.f + c.str * 12.f;
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        if (d > 0.8f && lhash(x, y, s + 5) > (1 - d) / 0.2f) return;
        float px = x + .5f, py = y + .5f, sx = px, sy = py, white = 0, shade = 1;
        if (V == 0) {   // frosted: every pixel from somewhere nearby
            float a = 1.5f + c.str * 7.f; sx += (lhash(x, y, s) - .5f) * 2 * a; sy += (lhash(x, y, s + 1) - .5f) * 2 * a; white = 0.08f + 0.2f * c.str;
        } else if (V == 1) {   // reeded: vertical flutes, each one a little upside-down cylinder lens
            float fx = fmodf((float)x, P), u = (fx + .5f) / P - .5f, cx = x - fx + P * .5f;
            sx = cx - u * P * 1.8f; shade = 1.f + 0.12f * cosf(u * 6.2831853f) + 0.3f * expf(-(u + .22f) * (u + .22f) / 0.006f) - 0.25f * labB_ss(0.4f, 0.5f, fabsf(u));
            white = 0.04f;
        } else if (V == 2) {   // pebbled: smooth lumpy glass
            float a = 2.f + c.str * 10.f, k = 0.12f;
            sx += (lnoise(x * k, y * k, s) - .5f) * 2 * a; sy += (lnoise(x * k + 31.7f, y * k + 11.3f, s + 3) - .5f) * 2 * a;
            float g = lnoise(x * k + 1, y * k + 1, s) - lnoise(x * k - 1, y * k - 1, s); shade = 1.f + g * 0.6f; white = 0.05f;
        } else {   // ice: frost plus feathery white crystals
            float a = 3.f + c.str * 10.f; sx += (lhash(x, y, s) - .5f) * 2 * a; sy += (lhash(x, y, s + 1) - .5f) * 2 * a;
            float n = lfbm(x * 0.07f, y * 0.07f, s + 7), ridge = 1.f - fabsf(n * 2 - 1); ridge = powf(ridge, 6.f);
            float fern = lnoise(x * 0.5f + y * 0.25f, y * 0.5f - x * 0.25f, s + 9); white = 0.22f + 0.55f * ridge + 0.25f * labB_ss(0.6f, 0.9f, fern) * ridge;
        }
        sx = lclampf(sx, .5f, g_doc.w - .5f); sy = lclampf(sy, .5f, g_doc.h - .5f);
        u32 col = labB_mul(lsample(sx, sy), shade); col = lmix(col, lwitha(HEX(0xF4FAFF), CA(col)), white);
        labB_putc(x, y, col, sx, sy);
    });
}

// ---------------------------------------------------------------- 4. Chroma Fringe ----------------------------------------------------------------
// A cheap lens: red, green and blue don't focus in the same place, so edges get coloured fringes.
static void labB_chromaStep(LabCtx& c) {
    float x0 = tmin(c.sx, c.x), x1 = tmax(c.sx, c.x), y0 = tmin(c.sy, c.y), y1 = tmax(c.sy, c.y);
    float cx = (x0 + x1) * .5f + .5f, cy = (y0 + y1) * .5f + .5f, hw = tmax(1.f, (x1 - x0) * .5f), hh = tmax(1.f, (y1 - y0) * .5f);
    float amt = 3.f + c.str * 14.f; int V = c.variant;
    lbox((int)x0, (int)y0, (int)x1, (int)y1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f, vx = (px - cx) / hw, vy = (py - cy) / hh, rr = sqrtf(vx * vx + vy * vy);
        float rx, ry, bx, by, gx = px, gy = py, dim = 1;
        if (V == 0) {   // radial: worse towards the edge, plus a vignette
            float L = sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy)) + 1e-4f, ux = (px - cx) / L, uy = (py - cy) / L, k = amt * rr * rr;
            rx = px + ux * k; ry = py + uy * k; bx = px - ux * k; by = py - uy * k; gx = px + ux * k * 0.15f; gy = py + uy * k * 0.15f;
            dim = 1.f - 0.35f * labB_ss(0.5f, 1.45f, rr);
        } else if (V == 1) {   // sideways
            float k = amt * (0.45f + 0.55f * rr); rx = px + k; ry = py; bx = px - k; by = py;
        } else {   // anaglyph: red / cyan 3D glasses
            float k = amt * 0.6f; rx = px + k; ry = py; bx = px - k; by = py; gx = bx; gy = by;
        }
        u32 R = lsample(rx, ry), G = lsample(gx, gy), B = lsample(bx, by);
        u32 o;
        if (V == 2) { int l = lluma(R); o = lrgb((int)(l * 0.3f + CR(R) * 0.7f), CG(G), CB(B), CA(G)); }
        else o = lrgb(CR(R), CG(G), CB(B), CA(G));
        labB_putc(x, y, labB_mul(o, dim), gx, gy);
    });
}

// ---------------------------------------------------------------- 5. Prism Bar ----------------------------------------------------------------
// Lay a glass prism along a line: the picture under it is bent sideways and split into a rainbow.
static void labB_prismStep(LabCtx& c) {
    float ax = c.sx, ay = c.sy, dx = c.x - ax, dy = c.y - ay, L = sqrtf(dx * dx + dy * dy); if (L < 1) return;
    float ux = dx / L, uy = dy / L, nx = -uy, ny = ux, w = tmax(3.f, c.r), dev = w * (0.4f + 0.8f * c.str), disp = 2.5f + c.str * 6.f;
    if (c.btn == 1) { nx = -nx; ny = -ny; }
    const int NS = 7; float wr[NS], wg[NS], wb[NS], sr = 0, sg = 0, sb = 0;
    for (int k = 0; k < NS; k++) { u32 h = lfromhsv(k * 270.f / (NS - 1), 1, 1); wr[k] = CR(h); wg[k] = CG(h); wb[k] = CB(h); sr += wr[k]; sg += wg[k]; sb += wb[k]; }
    for (int k = 0; k < NS; k++) { wr[k] /= sr; wg[k] /= sg; wb[k] /= sb; }
    float minx = tmin(ax, c.x) - w - 2, maxx = tmax(ax, c.x) + w + 2, miny = tmin(ay, c.y) - w - 2, maxy = tmax(ay, c.y) + w + 2;
    lbox((int)floorf(minx), (int)floorf(miny), (int)ceilf(maxx), (int)ceilf(maxy), [&](int x, int y) {
        float px = x + .5f - ax, py = y + .5f - ay, t = px * ux + py * uy, e = px * nx + py * ny;
        if (t < 0 || t > L || fabsf(e) > w) return;
        float R = 0, G = 0, B = 0, A = 0;
        float bend = dev * (1.f + 0.35f * e / w);   // thicker side bends more
        for (int k = 0; k < NS; k++) {
            float o = bend + disp * (k - (NS - 1) * .5f); u32 s = lsample(x + .5f + nx * o, y + .5f + ny * o);
            R += CR(s) * wr[k]; G += CG(s) * wg[k]; B += CB(s) * wb[k]; A += CA(s) / (float)NS;
        }
        float shade = e < 0 ? 1.1f : 0.88f;   // two faces of the prism
        shade += 0.35f * expf(-e * e / 1.2f);    // the ridge
        u32 o = lrgb((int)(R * shade), (int)(G * shade), (int)(B * shade), (int)A);
        float edge = fabsf(e) - (w - 1.6f); if (edge > 0) o = lmix(o, HEX(0xFFFFFF), 0.5f * edge / 1.6f);
        float endd = tmin(t, L - t); if (endd < 1.5f) o = lmix(o, HEX(0xFFFFFF), 0.4f * (1.5f - endd) / 1.5f);
        labB_putc(x, y, o, x + .5f + nx * bend, y + .5f + ny * bend);
    });
    // the light coming out the far side: a rainbow fanning out across the picture
    float fan = w * 2.5f;
    lbox((int)floorf(minx - fan), (int)floorf(miny - fan), (int)ceilf(maxx + fan), (int)ceilf(maxy + fan), [&](int x, int y) {
        float px = x + .5f - ax, py = y + .5f - ay, t = px * ux + py * uy, e = -(px * nx + py * ny) - w;
        if (e <= 0 || e > fan || t < 0 || t > L) return;
        float k = e / fan, spread = 0.35f + 0.65f * k, q = ((t / L - .5f) / spread) + .5f;   // the band widens as it goes
        if (q < 0 || q > 1) return;
        float a = (0.55f + 0.3f * c.str) * (1 - k) * labB_ss(0.f, 0.12f, q) * labB_ss(1.f, 0.88f, q) * labB_ss(0.f, 2.f, e);
        lblend(x, y, lfromhsv(q * 280.f, 0.85f, 1.f), a);
    });
}

// ---------------------------------------------------------------- 6. Heat Haze ----------------------------------------------------------------
// Hold: hot air rises off the cursor and the picture above it shimmers (live while you hold, frozen when you let go).
// Mirage: the ground below turns into a shimmering upside-down reflection of the sky, like a hot road.
static void labB_hazeBegin(LabCtx&) { labB_prev = labB_Rect(); }
static void labB_hazeStep(LabCtx& c) {
    labB_restore(labB_prev);
    float R = tmax(4.f, c.r), amp = 2.f + c.str * 10.f, T = c.t; u32 s = c.seed; bool mir = c.variant == 1;
    float top = mir ? c.y - R * 1.2f : c.y - R * 3.f, bot = mir ? c.y + R * 1.1f : c.y + R * 0.4f, hx = mir ? R * 1.6f : R;
    labB_Rect b; b.x0 = tmax(0, (int)floorf(c.x - hx)); b.x1 = tmin(g_doc.w - 1, (int)ceilf(c.x + hx)); b.y0 = tmax(0, (int)floorf(top)); b.y1 = tmin(g_doc.h - 1, (int)ceilf(bot));
    if (b.x1 < b.x0 || b.y1 < b.y0) { labB_prev = labB_Rect(); return; }
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f, ex = (px - c.x) / hx, wx = 1 - ex * ex; if (wx <= 0) return; wx = wx * wx;
        float wy;
        if (mir) wy = labB_ss(top, c.y - R * 0.2f, py) * (1 - labB_ss(c.y + R * 0.5f, bot, py));
        else wy = py > c.y ? 1 - labB_ss(c.y, bot, py) : 1 - labB_ss(c.y, top, py) * 0.85f - labB_ss(c.y - R * 2.f, top, py) * 0.15f;
        float w = wx * wy; if (w <= 0.003f) return;
        float rise = (py + T * 70.f);
        float n1 = lnoise(px * 0.09f, rise * 0.07f, s), n2 = lnoise(px * 0.05f + 5, rise * 0.11f, s + 3);
        float ox = ((n1 - .5f) * 2 * amp + sinf(py * 0.45f + T * 14.f + n2 * 4) * amp * 0.35f) * w, oy = (n2 - .5f) * amp * w;
        float sx = px + ox, sy = py + oy; u32 col;
        if (mir && py > c.y) {   // the mirage: the sky, upside down, shimmering
            float k = 1 - labB_ss(c.y, c.y + R * 1.0f, py); float my = 2 * c.y - sy + 1.f;
            col = lmix(lsample(sx, sy), lmix(labB_mul(lsample(sx, my), 1.06f), HEX(0xE8F0FF), 0.12f), k * wx * 0.92f);
        } else col = lsample(sx, sy);
        col = lmix(col, lwitha(HEX(0xFFF4E0), CA(col)), 0.06f * w);
        labB_putc(x, y, col, sx, sy);
    });
    labB_prev = b;
}

// ---------------------------------------------------------------- 7. Kaleidoscope ----------------------------------------------------------------
static void labB_kaleiStep(LabCtx& c) {
    int x0 = (int)tmin(c.sx, c.x), x1 = (int)tmax(c.sx, c.x), y0 = (int)tmin(c.sy, c.y), y1 = (int)tmax(c.sy, c.y);
    if (x1 - x0 < 2 || y1 - y0 < 2) return;
    float cx = (x0 + x1 + 1) * .5f, cy = (y0 + y1 + 1) * .5f; int V = c.variant;
    if (V == 3) {   // mirrored tiles from the top-left corner
        int T = tmax(3, (int)(tmin(x1 - x0, y1 - y0) / (3.f + c.str * 5.f)));
        lbox(x0, y0, x1, y1, [&](int x, int y) {
            int i = (x - x0) / T, j = (y - y0) / T, fx = (x - x0) % T, fy = (y - y0) % T; if (i & 1) fx = T - 1 - fx; if (j & 1) fy = T - 1 - fy;
            lcopy(x, y, x0 + fx, y0 + fy);
        });
        return;
    }
    int N = V == 0 ? 6 : V == 1 ? 8 : 12; float wedge = 6.2831853f / N, rot0 = lhash(1, 2, c.seed) * 6.2831853f, zoom = 1.f - c.str * 0.6f;
    float ox = (lhash(3, 4, c.seed) - .5f) * (x1 - x0) * 0.3f, oy = (lhash(5, 6, c.seed) - .5f) * (y1 - y0) * 0.3f;
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        float px = x + .5f - cx, py = y + .5f - cy, rr = sqrtf(px * px + py * py), a = atan2f(py, px);
        a = fmodf(a, wedge); if (a < 0) a += wedge; if (a > wedge * .5f) a = wedge - a;
        float sa = a + rot0; labB_put(x, y, cx + ox + cosf(sa) * rr * zoom, cy + oy + sinf(sa) * rr * zoom);
    });
}

// ---------------------------------------------------------------- 8. Mirror Line ----------------------------------------------------------------
static void labB_mirrorStep(LabCtx& c) {
    float ax = c.sx, ay = c.sy, dx = c.x - ax, dy = c.y - ay, L = sqrtf(dx * dx + dy * dy); if (L < 1) return;
    float ux = dx / L, uy = dy / L, nx = -uy, ny = ux; bool lake = c.variant == 1; u32 s = c.seed;
    float side = lake ? (ny > 0.01f ? 1.f : ny < -0.01f ? -1.f : (nx > 0 ? 1.f : -1.f)) : -1.f;   // the lake goes below the shore
    if (c.btn == 1) side = -side;
    float diag = sqrtf((float)g_doc.w * g_doc.w + (float)g_doc.h * g_doc.h);
    lbox(0, 0, g_doc.w - 1, g_doc.h - 1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f, e = (px - ax) * nx + (py - ay) * ny;
        if (e * side <= 0) return;
        float dd = fabsf(e), qx = px - 2 * e * nx, qy = py - 2 * e * ny;
        if (!lake) { if (qx < 0 || qy < 0 || qx > g_doc.w || qy > g_doc.h) return; labB_put(x, y, qx, qy); return; }
        float t = (px - ax) * ux + (py - ay) * uy;
        float rip = sinf(dd * 0.9f - lnoise(t * 0.05f, dd * 0.08f, s) * 6.f) * (0.6f + dd * 0.06f) * (1.4f + 2.5f * c.str);
        qx += ux * rip; qy += uy * rip;
        qx = lclampf(qx, .5f, g_doc.w - .5f); qy = lclampf(qy, .5f, g_doc.h - .5f); bool off = false;
        u32 col = lsample(qx, qy);
        col = labB_mul(col, 0.82f); col = lmix(col, HEX(0x1C3A5C), 0.15f + 0.45f * lclampf(dd / (diag * 0.5f), 0, 1));
        float band = lnoise(t * 0.02f, dd * 0.35f, s + 4); if (band > 0.72f) col = lmix(col, HEX(0xE8F4FF), (band - 0.72f) * 1.6f);
        if (dd < 1.2f) col = lmix(col, HEX(0xFFFFFF), 0.35f);
        labB_putc(x, y, lwitha(col, 255), off ? px : qx, off ? py : qy);
    });
}

// ---------------------------------------------------------------- 9. Droste Window ----------------------------------------------------------------
// The box becomes a window showing the whole picture, which has the window in it, which shows the whole picture...
static void labB_drosteStep(LabCtx& c) {
    float x0 = floorf(tmin(c.sx, c.x)), x1 = floorf(tmax(c.sx, c.x)) + 1, y0 = floorf(tmin(c.sy, c.y)), y1 = floorf(tmax(c.sy, c.y)) + 1;
    float bw = x1 - x0, bh = y1 - y0; if (bw < 6 || bh < 6) return;
    float W = (float)g_doc.w, H = (float)g_doc.h, bcx = (x0 + x1) * .5f, bcy = (y0 + y1) * .5f;
    float fw = tmax(1.5f, tmin(bw, bh) * (0.015f + 0.04f * c.str)), fnx = fw / (bw * .5f), fny = fw / (bh * .5f);
    bool spiral = c.variant == 1; float th = spiral ? 0.35f : 0.f; bool frame = c.variant != 2;
    lbox((int)x0, (int)y0, (int)x1 - 1, (int)y1 - 1, [&](int x, int y) {
        float qx = x + .5f, qy = y + .5f;
        for (int it = 0; it < 24; it++) {
            if (qx < x0 || qx >= x1 || qy < y0 || qy >= y1) break;
            float vx = (qx - bcx) / (bw * .5f), vy = (qy - bcy) / (bh * .5f);
            if (frame && (fabsf(vx) > 1 - fnx || fabsf(vy) > 1 - fny)) { if (it == 0) lpaint(x, y, 1.f); else lsetfx(x, y, labB_mul(g_act.pa.color, 1.f - 0.06f * it), 0); return; }
            if (th != 0) labB_rot(vx, vy, th);
            qx = W * .5f + vx * W * .5f; qy = H * .5f + vy * H * .5f;
        }
        if (qx < 0 || qy < 0 || qx > W || qy > H) { lsetfx(x, y, HEX(0x101010), 0); return; }
        labB_put(x, y, qx, qy);
    });
}

// ---------------------------------------------------------------- 10. Wormhole ----------------------------------------------------------------
static void labB_wormPortal(LabCtx& c, float px0, float py0, float ox, float oy, float dir) {
    float R = tmax(4.f, c.r), sw = (1.5f + c.str * 3.f) * dir;
    ldisc(px0, py0, R, [&](int x, int y, float d) {
        float vx = x + .5f - px0, vy = y + .5f - py0;
        if (d < 0.78f) {
            float k = d / 0.78f, phi = sw * k * k, z = 0.55f + 0.45f * k; labB_rot(vx, vy, phi);
            u32 col = lsample(ox + vx * z, oy + vy * z); col = labB_mul(col, 1.f - 0.45f * k * k * k);
            labB_putc(x, y, col, ox + vx * z, oy + vy * z);
        } else {
            float phi = sw * (1 - d) / 0.22f * 0.8f; labB_rot(vx, vy, phi);
            u32 col = lsample(px0 + vx, py0 + vy); float dk = expf(-(d - 0.79f) * (d - 0.79f) / 0.0015f);
            labB_putc(x, y, labB_mul(col, 1.f - 0.75f * dk), px0 + vx, py0 + vy);
            lpaint(x, y, expf(-(d - 0.87f) * (d - 0.87f) / 0.0025f));
        }
    });
}
static void labB_wormStep(LabCtx& c) {
    if (fabsf(c.x - c.sx) + fabsf(c.y - c.sy) < 2) return;
    labB_wormPortal(c, c.sx, c.sy, c.x, c.y, 1.f);
    labB_wormPortal(c, c.x, c.y, c.sx, c.sy, -1.f);
}

// ---------------------------------------------------------------- 11. Black Hole ----------------------------------------------------------------
static float labB_bhX, labB_bhY;
static void labB_bhBegin(LabCtx& c) { labB_bhX = c.x; labB_bhY = c.y; }
static void labB_bhStep(LabCtx& c) {
    float g = labB_ss(0.f, 1.3f, c.t), R = tmax(8.f, c.r), thE = R * (0.25f + 0.2f * c.str) * g, rh = thE * 0.55f, cx = labB_bhX, cy = labB_bhY;
    if (c.t > 1.5f) c.done = true;
    ldisc(cx, cy, R, [&](int x, int y, float d) {
        float vx = x + .5f - cx, vy = y + .5f - cy, rho = sqrtf(vx * vx + vy * vy) + 1e-3f;
        if (rho < rh) { lsetfx(x, y, HEX(0x000000), 0); return; }
        float win = (1 - d * d); win *= win;
        float alpha = thE * thE / rho * win, beta = rho - alpha, ux = vx / rho, uy = vy / rho, om = 1.6f * g * (thE / rho) * (thE / rho);
        labB_rot(ux, uy, om); float sx = cx + ux * beta, sy = cy + uy * beta;
        u32 col = lsample(sx, sy);
        float rw = tmax(0.6f, rh * 0.05f), ring = expf(-(rho - rh * 1.08f) * (rho - rh * 1.08f) / (rw * rw * 2));
        float glow = expf(-(rho - rh * 1.3f) * (rho - rh * 1.3f) / (rh * rh * 0.06f + 0.5f)) * g;
        col = lmix(col, HEX(0xFF9A30), glow * 0.55f); col = lmix(col, HEX(0xFFF4D8), ring * 0.9f);
        col = labB_mul(col, 1.f - 0.6f * labB_ss(rh * 2.2f, rh, rho));
        labB_putc(x, y, lwitha(col, tmax((int)CA(col), (int)(255 * ring))), sx, sy);
    });
}

// ---------------------------------------------------------------- 12. Raindrops ----------------------------------------------------------------
struct labB_Drop { float x, y, r; };
static std::vector<labB_Drop> labB_drops;
static void labB_rainBegin(LabCtx&) { labB_drops.clear(); }
static void labB_dropDraw(const labB_Drop& D) {
    ldisc(D.x, D.y, D.r + .5f, [&](int x, int y, float) {
        float vx = (x + .5f - D.x) / D.r, vy = (y + .5f - D.y) / D.r, d = sqrtf(vx * vx + vy * vy); if (d > 1.05f) return;
        float k = 2.4f * (1 + 0.5f * d * d), sx = D.x - vx * D.r * k, sy = D.y - vy * D.r * k;   // upside-down little world
        u32 col = lsample(sx, sy);
        float dark = labB_ss(0.6f, 1.f, d) * lclampf(0.55f - 0.45f * vy, 0, 1); col = labB_mul(col, 1.f - 0.6f * dark);
        if (vy > 0.2f) col = lmix(col, HEX(0xFFFFFF), 0.4f * labB_ss(0.7f, 0.95f, d) * vy);
        float hx = vx + 0.35f, hy = vy + 0.4f, hl = expf(-(hx * hx + hy * hy) / 0.03f); col = lmix(col, HEX(0xFFFFFF), 0.9f * hl);
        float e = lclampf((1.f - d) * D.r + .5f, 0, 1);
        lsetfx(x, y, lmix(lget(x, y), lwitha(col, 255), e), e > .5f ? labB_fxAt(sx, sy) : lgetfx(x, y));
    });
}
static void labB_rainStep(LabCtx& c) {
    float R = tmax(2.f, c.r); bool fog = c.variant == 1;
    if (fog) {
        u32 s = c.seed;
        ldisc(c.x, c.y, R, [&](int x, int y, float d) {
            if (d > 0.75f && lhash(x, y, s + 5) > (1 - d) / 0.25f) return;
            float sx = x + .5f + (lhash(x, y, s) - .5f) * 6, sy = y + .5f + (lhash(x, y, s + 1) - .5f) * 6;
            u32 col = lmix(lsample(sx, sy), HEX(0xE6ECF2), 0.38f + 0.2f * c.str); labB_putc(x, y, lwitha(col, CA(lsrc(x, y))), sx, sy);
        });
        for (auto& D : labB_drops) if (fabsf(D.x - c.x) < R + D.r + 1 && fabsf(D.y - c.y) < R + D.r + 1) labB_dropDraw(D);
    }
    int n = 1 + (int)(lrand() * (1.f + c.str * 3.f)) + (fog ? 1 : 0);
    for (int i = 0; i < n; i++) {
        float a = lrand() * 6.2831853f, rr = sqrtf(lrand()) * R, u = lrand();
        labB_Drop D{ c.x + cosf(a) * rr, c.y + sinf(a) * rr, 1.5f + u * u * u * (2.f + R * 0.35f) };
        if (fog && lrand() < 0.5f) D.r *= 0.6f;
        labB_drops.push_back(D); labB_dropDraw(D);
    }
}

// ---------------------------------------------------------------- 13. Burning Glass ----------------------------------------------------------------
// Hold a magnifying glass over the picture in the sun: a white-hot dot, then it scorches brown, then black.
static std::vector<float> labB_heat;
static u32 labB_burnSeed;
static u32 labB_burnCol(int x, int y, float h) {
    u32 base = lsrc(x, y); if (h < 0.12f) return base;
    int l = lluma(base);
    u32 col = lmix(base, lrgb(110 + l / 4, 70 + l / 6, 30 + l / 10, CA(base)), labB_ss(0.12f, 1.f, h) * 0.95f);
    col = lmix(col, HEX(0x140C08), labB_ss(0.9f, 2.2f, h));
    float em = expf(-(h - 1.25f) * (h - 1.25f) / 0.06f) * (0.5f + 0.5f * lhash(x, y, labB_burnSeed)); col = lmix(col, HEX(0xFF7A18), em * 0.7f);
    if (h > 3.2f) col = lmix(col, HEX(0x6A6460), labB_ss(3.2f, 4.5f, h) * lhash(x / 2, y / 2, labB_burnSeed + 1));
    return col;
}
static void labB_burnPix(int x, int y) {   // the picture with the burns on it
    float h = labB_heat[(size_t)y * g_doc.w + x]; if (h < 0.12f) { lcopy(x, y, x, y); return; }
    lsetfx(x, y, labB_burnCol(x, y, h), h < 0.5f ? lsrcfx(x, y) : 0);
}
static void labB_burnBegin(LabCtx& c) { labB_heat.assign((size_t)g_doc.w * g_doc.h, 0.f); labB_prev = labB_Rect(); labB_burnSeed = c.seed; }
static void labB_burnRestore() { const labB_Rect& b = labB_prev; if (b.x1 < b.x0 || b.y1 < b.y0) return; lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { labB_burnPix(x, y); }); }
static void labB_burnStep(LabCtx& c) {
    labB_burnRestore();
    float R = tmax(6.f, c.r), sr = 2.f + R * 0.2f, rate = (1.5f + 5.f * c.str) * c.dt;
    ldisc(c.x, c.y, sr * 1.6f, [&](int x, int y, float d) { float k = d * 1.6f; labB_heat[(size_t)y * g_doc.w + x] += rate * expf(-3.f * k * k) * (0.65f + 0.7f * lhash(x, y, c.seed + 2)); });
    // the lens: a magnified view with the sun's white-hot point in the middle
    labB_Rect b = labB_rectAround(c.x, c.y, R + 1, R + 1); float m = 1.7f;
    ldisc(c.x, c.y, R, [&](int x, int y, float d) {
        float sx = c.x + (x + .5f - c.x) / m, sy = c.y + (y + .5f - c.y) / m; int ix = lclampi((int)sx, 0, g_doc.w - 1), iy = lclampi((int)sy, 0, g_doc.h - 1);
        u32 col = labB_burnCol(ix, iy, labB_heat[(size_t)iy * g_doc.w + ix]);
        float rho = d * R; col = lmix(col, HEX(0xFFF0B0), 0.25f * expf(-rho * rho / (R * R * 0.12f)));
        col = lmix(col, HEX(0xFFFFF0), 0.97f * expf(-rho * rho / (sr * sr * 0.8f)));
        col = labB_mul(col, 1.f - 0.55f * labB_ss(0.9f, 1.f, d)); if (d > 0.8f && d < 0.9f) col = lmix(col, HEX(0xFFFFFF), 0.2f * (1 - fabsf(d - 0.85f) / 0.05f));
        lsetfx(x, y, lwitha(col, 255), 0);
    });
    labB_prev = b;
}
static void labB_burnEnd(LabCtx&) { labB_burnRestore(); labB_prev = labB_Rect(); }

// ---------------------------------------------------------------- 14. Stained Glass ----------------------------------------------------------------
static void labB_stainStep(LabCtx& c) {
    int x0 = (int)tmin(c.sx, c.x), x1 = (int)tmax(c.sx, c.x), y0 = (int)tmin(c.sy, c.y), y1 = (int)tmax(c.sy, c.y);
    if (x1 - x0 < 3 || y1 - y0 < 3) return;
    float cs = tmax(5.f, c.size); float lw = 0.7f + c.str * 1.8f; u32 s = c.seed;
    auto site = [&](int i, int j, float& sx, float& sy) { sx = x0 + (i + 0.15f + 0.7f * lhash(i, j, s)) * cs; sy = y0 + (j + 0.15f + 0.7f * lhash(i, j, s + 1)) * cs; };
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        float px = x + .5f, py = y + .5f; int gi = (int)floorf((px - x0) / cs), gj = (int)floorf((py - y0) / cs);
        float d1 = 1e9f, d2 = 1e9f, ax = 0, ay = 0, bx = 0, by = 0; int ai = 0, aj = 0;
        for (int j = gj - 1; j <= gj + 1; j++) for (int i = gi - 1; i <= gi + 1; i++) {
            float sx, sy; site(i, j, sx, sy); float dd = (px - sx) * (px - sx) + (py - sy) * (py - sy);
            if (dd < d1) { d2 = d1; bx = ax; by = ay; d1 = dd; ax = sx; ay = sy; ai = i; aj = j; } else if (dd < d2) { d2 = dd; bx = sx; by = sy; }
        }
        float sep = sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)) + 1e-3f, e = (d2 - d1) / (2 * sep);
        float eb = tmin(tmin(px - x0, x1 + 1 - px), tmin(py - y0, y1 + 1 - py)); e = tmin(e, eb * 2.f);
        // the glass: the colour at the cell's middle, richer, glowing in the centre
        u32 base = lmix(lmix(lsample(ax, ay), lsample(ax + 2, ay + 1), .5f), lsample(ax - 1, ay - 2), .33f);
        float h, sa, v; lhsv(base, h, sa, v); sa = tmin(1.f, sa * 1.35f + 0.2f); v = tmin(1.f, v * 1.05f + 0.1f);
        float glow = 0.78f + 0.32f * (1 - lclampf(sqrtf(d1) / cs, 0, 1)) + (lnoise(px * 0.25f, py * 0.25f, s + (u32)(ai * 7 + aj * 13)) - .5f) * 0.18f;
        u32 col = lfromhsv(h + (lhash(ai, aj, s + 2) - .5f) * 16.f, sa, lclampf(v * glow, 0, 1), CA(base) ? 255 : 0);
        lset(x, y, col);
        float cov = lclampf(lw + .5f - e, 0, 1); if (cov > 0) lpaint(x, y, cov);
    });
}

// ---------------------------------------------------------------- 15. Peephole ----------------------------------------------------------------
static void labB_peepStep(LabCtx& c) {
    float R = tmax(6.f, c.r), K = 2.4f + c.str * 1.8f, th = 1.25f, tt = tanf(th), rw = R * 0.16f + 1.5f, sh = R * 0.6f;
    // the halo of shadow round it (the inside of the door)
    ldisc(c.x, c.y, R + rw + sh, [&](int x, int y, float d) {
        float rho = d * (R + rw + sh); if (rho < R + rw - 1) return; float t = (rho - (R + rw - 1)) / sh; lblend(x, y, HEX(0x000000), 0.75f * (1 - labB_ss(0.f, 1.f, t)));
    });
    ldisc(c.x, c.y, R + rw, [&](int x, int y, float) {
        float vx = x + .5f - c.x, vy = y + .5f - c.y, rho = sqrtf(vx * vx + vy * vy) + 1e-4f, ux = vx / rho, uy = vy / rho;
        if (rho < R) {
            float rn = rho / R, src = R * K * tanf(rn * th) / tt;   // wide angle: the edge sees far
            float sx = c.x + ux * src, sy = c.y + uy * src;
            u32 col = (sx < 0 || sy < 0 || sx > g_doc.w || sy > g_doc.h) ? HEX(0x080808) : lsample(sx, sy);
            col = labB_mul(col, 1.f - 0.6f * rn * rn * rn * rn); col = lmix(col, HEX(0xFFFFFF), 0.25f * expf(-((vx + R * .45f) * (vx + R * .45f) + (vy + R * .5f) * (vy + R * .5f)) / (R * R * 0.02f)));
            float e = lclampf(R - rho + .5f, 0, 1); col = lmix(HEX(0x2A2010), col, e);
            labB_putc(x, y, lwitha(col, 255), sx, sy);
        } else {   // the brass ring
            float t = (rho - R) / rw, prof = sinf(t * 3.14159f), lit = 0.5f + 0.5f * (-(ux + uy) * 0.7071f) * (t < 0.5f ? -1.f : 1.f);
            u32 col = lmix(HEX(0x5A3A10), HEX(0xF0D070), lclampf(prof * (0.35f + 0.75f * lit), 0, 1));
            if (prof > 0.9f && lit > 0.7f) col = lmix(col, HEX(0xFFFFE0), 0.6f);
            float e = lclampf(R + rw - rho + .5f, 0, 1); lblend(x, y, col, e);
        }
    });
}

// ---------------------------------------------------------------- 16. Crystal Ball ----------------------------------------------------------------
static void labB_ballStep(LabCtx& c) {
    float R = tmax(6.f, c.r), cx = c.x, cy = c.y - R * 0.2f;
    // the stand, in your paint, with a little shading, and a shadow
    float ty = cy + R * 0.78f, by = cy + R * 1.22f, tw = R * 0.62f, bw = R * 0.95f;
    ldisc(cx, by + R * 0.05f, R * 1.4f, [&](int x, int y, float) { float ex = (x + .5f - cx) / (R * 1.35f), ey = (y + .5f - by - R * 0.05f) / (R * 0.16f), q = ex * ex + ey * ey; if (q < 1) lblend(x, y, HEX(0x000000), 0.45f * (1 - q)); });
    lbox((int)(cx - bw - 1), (int)ty, (int)(cx + bw + 1), (int)by, [&](int x, int y) {
        float t = (y + .5f - ty) / (by - ty), hw = tw + (bw - tw) * t * t, ex = x + .5f - cx; float cov = lclampf(hw - fabsf(ex) + .5f, 0, 1);
        if (cov <= 0) return;
        lpaint(x, y, cov);
        float u = ex / hw; lblend(x, y, HEX(0x000000), cov * lclampf(0.45f * u + 0.1f, 0, 0.6f)); if (u < -0.4f && u > -0.75f) lblend(x, y, HEX(0xFFFFFF), cov * 0.35f);
        if (fabsf(y + .5f - (ty + (by - ty) * 0.45f)) < 0.8f) lblend(x, y, HEX(0x000000), cov * 0.35f);
    });
    ldisc(cx, cy, R + 1, [&](int x, int y, float) {
        float vx = (x + .5f - cx) / R, vy = (y + .5f - cy) / R, d = sqrtf(vx * vx + vy * vy); if (d > 1.02f) return;
        float m = 0.9f + c.str * 1.2f, k = m * (1 + 0.9f * d * d); float sx = cx - vx * R * k, sy = cy - vy * R * k;   // upside down
        u32 col = lsample(sx, sy);
        col = lmix(col, HEX(0xC8DCFF), 0.3f * powf(d, 4.f)); col = labB_mul(col, 1.f - 0.55f * labB_ss(0.82f, 1.f, d));
        float hx = vx + 0.36f, hy = vy + 0.42f; col = lmix(col, HEX(0xFFFFFF), 0.95f * labB_ss(0.06f, 0.025f, hx * hx * 0.8f + hy * hy * 1.4f));
        float gx = vx - 0.42f, gy = vy - 0.5f; col = lmix(col, HEX(0xFFFFFF), 0.3f * expf(-(gx * gx + gy * gy) / 0.02f));
        float e = lclampf((1.f - d) * R + .5f, 0, 1);
        lsetfx(x, y, lmix(lget(x, y), lwitha(col, 255), e), e > .5f ? labB_fxAt(sx, sy) : lgetfx(x, y));
    });
}

// ---------------------------------------------------------------- 17. Tilt-Shift ----------------------------------------------------------------
// Everything outside the box goes out of focus (more the further away) and the colours get toy-bright: the world
// turns into a miniature model.
static std::vector<u32> labB_TA, labB_TB, labB_Pre; static std::vector<u8> labB_Rad;
static void labB_tiltPass(const std::vector<u32>& in, std::vector<u32>& out, bool horiz) {
    int W = g_doc.w, H = g_doc.h, n = horiz ? W : H, lines = horiz ? H : W; if ((int)labB_Pre.size() < (n + 1) * 4) labB_Pre.resize((n + 1) * 4);
    for (int l = 0; l < lines; l++) {
        u32* P = labB_Pre.data(); P[0] = P[1] = P[2] = P[3] = 0;
        for (int i = 0; i < n; i++) { u32 c = horiz ? in[(size_t)l * W + i] : in[(size_t)i * W + l]; P[(i + 1) * 4] = P[i * 4] + CR(c); P[(i + 1) * 4 + 1] = P[i * 4 + 1] + CG(c); P[(i + 1) * 4 + 2] = P[i * 4 + 2] + CB(c); P[(i + 1) * 4 + 3] = P[i * 4 + 3] + CA(c); }
        for (int i = 0; i < n; i++) {
            size_t idx = horiz ? (size_t)l * W + i : (size_t)i * W + l; int r = labB_Rad[idx];
            if (!r) { out[idx] = in[idx]; continue; }
            int a = tmax(0, i - r), b = tmin(n - 1, i + r), k = b - a + 1;
            out[idx] = RGBA((P[(b + 1) * 4] - P[a * 4]) / k, (P[(b + 1) * 4 + 1] - P[a * 4 + 1]) / k, (P[(b + 1) * 4 + 2] - P[a * 4 + 2]) / k, (P[(b + 1) * 4 + 3] - P[a * 4 + 3]) / k);
        }
    }
}
static void labB_tiltStep(LabCtx& c) {
    int W = g_doc.w, H = g_doc.h; size_t N = (size_t)W * H;
    float x0 = tmin(c.sx, c.x), x1 = tmax(c.sx, c.x), y0 = tmin(c.sy, c.y), y1 = tmax(c.sy, c.y); bool band = c.variant == 0;
    float maxR = 4.f + c.str * 16.f, grad = maxR / tmax(10.f, H * 0.15f);
    labB_TA.resize(N); labB_TB.resize(N); labB_Rad.resize(N);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float dy = y < y0 ? y0 - y : y > y1 ? y - y1 : 0, dx = band ? 0 : (x < x0 ? x0 - x : x > x1 ? x - x1 : 0), dd = sqrtf(dx * dx + dy * dy);
        labB_Rad[(size_t)y * W + x] = (u8)lclampi((int)lroundf(tmin(maxR, dd * grad)), 0, 60);
        u32 s = g_act.sc[(size_t)y * W + x]; int a = CA(s); labB_TA[(size_t)y * W + x] = RGBA(CR(s) * a / 255, CG(s) * a / 255, CB(s) * a / 255, a);   // premultiplied
    }
    for (int round = 0; round < 2; round++) { labB_tiltPass(labB_TA, labB_TB, true); labB_tiltPass(labB_TB, labB_TA, false); }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        size_t i = (size_t)y * W + x; u32 p = labB_TA[i]; int a = CA(p); u32 col = a ? lrgb(CR(p) * 255 / a, CG(p) * 255 / a, CB(p) * 255 / a, a) : 0;
        col = labB_contrast(labB_satur(col, 1.25f + c.str * 0.4f), 1.08f);
        if (col != g_act.sc[i]) lsetfx(x, y, col, g_act.sf[i]);
    }
}

// ---------------------------------------------------------------- 18. Glass Bricks ----------------------------------------------------------------
static void labB_brickStep(LabCtx& c) {
    int x0 = (int)tmin(c.sx, c.x), x1 = (int)tmax(c.sx, c.x), y0 = (int)tmin(c.sy, c.y), y1 = (int)tmax(c.sy, c.y);
    if (x1 - x0 < 3 || y1 - y0 < 3) return;
    int T = tmax(6, (int)c.size), gw = T >= 16 ? 2 : 1; int V = c.variant; float amt = 0.4f + c.str * 1.2f;
    lbox(x0, y0, x1, y1, [&](int x, int y) {
        int i = (x - x0) / T, j = (y - y0) / T, fx = (x - x0) % T, fy = (y - y0) % T;
        if (fx < gw || fy < gw) { lpaint(x, y, 1.f, true); if (fx == 0 || fy == 0) lblend(x, y, HEX(0x000000), 0.25f); return; }
        float in = (float)(T - gw), u = (fx - gw + .5f) / in * 2 - 1, v = (fy - gw + .5f) / in * 2 - 1;
        float tcx = x0 + i * T + gw + in * .5f, tcy = y0 + j * T + gw + in * .5f, sx, sy;
        bool hz = (i + j) & 1; float rib = 0;
        if (V == 0) { float q = (u * u + v * v) * .5f, s = -(0.5f + amt * (0.3f + 0.7f * q)); sx = tcx + u * in * .5f * s; sy = tcy + v * in * .5f * s; }   // each brick a little upside-down lens
        else if (V == 1) { sx = x + .5f + sinf(v * 3.14159f * 2.5f + i) * in * 0.18f * amt; sy = y + .5f + sinf(u * 3.14159f * 2.5f + j) * in * 0.18f * amt; }
        else {   // ribbed, alternating direction like a checkerboard; each rib is a little upside-down cylinder lens
            float w = hz ? v : u; rib = fmodf(w + 1, 0.5f) / 0.5f - .5f; float mv = -rib * 0.5f * in * 0.5f * amt * 2.f;
            sx = x + .5f + (hz ? 0 : mv); sy = y + .5f + (hz ? mv : 0);
        }
        u32 col = lsample(sx, sy);
        float sh = 1.f, eu = fabsf(u), ev = fabsf(v);
        if (eu > 0.8f || ev > 0.8f) { float k = labB_ss(0.8f, 1.f, tmax(eu, ev)); bool lit = (eu >= ev) ? u < 0 : v < 0; sh += lit ? 0.35f * k : -0.35f * k; }
        if (V == 2) sh *= 0.85f + 0.3f * cosf(rib * 3.14159f);
        col = lmix(labB_mul(col, sh), lwitha(HEX(0xD8F0F0), CA(col)), 0.12f);
        labB_putc(x, y, col, sx, sy);
    });
}

// ---------------------------------------------------------------- 19. Ripple ----------------------------------------------------------------
// Click into the picture like into a pond: rings of ripples run out from the point and slowly calm down.
struct labB_Wave { float x, y, t0, R, A; };
static labB_Wave labB_waves[10]; static int labB_nWaves = 0; static float labB_rpX, labB_rpY, labB_rpR;
static void labB_rippleBegin(LabCtx& c) {
    float R = tmax(10.f, c.r), A = 2.f + c.str * 6.f; labB_nWaves = 0; labB_rpX = c.x; labB_rpY = c.y; labB_rpR = R;
    labB_waves[labB_nWaves++] = { c.x, c.y, 0.f, R, A };
    if (c.variant == 1) for (int i = 0; i < 7; i++) {
        float a = lrand() * 6.2831853f, rr = sqrtf(lrand()) * R * 0.7f;
        labB_waves[labB_nWaves++] = { c.x + cosf(a) * rr, c.y + sinf(a) * rr, 0.15f + lrand() * 1.1f, R * (0.3f + lrand() * 0.25f), A * 0.6f };
        labB_rpR = tmax(labB_rpR, rr + labB_waves[labB_nWaves - 1].R);
    }
}
static void labB_rippleStep(LabCtx& c) {
    float T = c.t; if (T > 2.1f) c.done = true;
    float lam = 7.f + (1 - c.str) * 5.f, kw = 6.2831853f / lam;
    ldisc(labB_rpX, labB_rpY, labB_rpR + 1, [&](int x, int y, float) {
        float px = x + .5f, py = y + .5f, ox = 0, oy = 0, sl = 0;
        for (int i = 0; i < labB_nWaves; i++) {
            const labB_Wave& w = labB_waves[i]; float t = T - w.t0; if (t <= 0) continue;
            float vx = px - w.x, vy = py - w.y, rho = sqrtf(vx * vx + vy * vy) + 1e-3f; if (rho > w.R) continue;
            float v = w.R / 1.9f, front = v * t; if (rho > front) continue;
            float behind = front - rho, env = labB_ss(0.f, lam, behind) * expf(-behind / (w.R * 0.6f)) * (1 - labB_ss(w.R * 0.8f, w.R, rho)) * (1.f / (1.f + rho / w.R));
            float ph = kw * behind, h = w.A * sinf(ph) * env; ox += vx / rho * h; oy += vy / rho * h; sl += cosf(ph) * env * w.A;
        }
        if (ox == 0 && oy == 0 && sl == 0) { lcopy(x, y, x, y); return; }
        float sx = px + ox, sy = py + oy; u32 col = lsample(sx, sy);
        float lit = sl * 0.1f; col = lit > 0 ? lmix(col, lwitha(HEX(0xFFFFFF), CA(col)), tmin(0.6f, lit)) : labB_mul(col, 1.f + tmax(-0.4f, lit));
        labB_putc(x, y, col, sx, sy);
    });
}

// ---------------------------------------------------------------- 20. Zoom Burst ----------------------------------------------------------------
static void labB_zoomStep(LabCtx& c) {
    int V = c.variant; float amt = 0.06f + 0.3f * c.str; const int N = 20; float cx = c.x, cy = c.y; int W = g_doc.w, H = g_doc.h;
    float cs[N], sn[N], kk[N];
    for (int i = 0; i < N; i++) { float t = (float)i / (N - 1), an = amt * 0.5f * (t - .5f); cs[i] = cosf(an); sn[i] = sinf(an); kk[i] = 1.f - amt * t * (V == 2 ? 1.6f : 1.f); }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        float vx = x + .5f - cx, vy = y + .5f - cy; int r = 0, g = 0, b = 0, a = 0, mr = 0, mg = 0, mb = 0;
        for (int i = 0; i < N; i++) {
            float sx, sy;
            if (V == 1) { sx = cx + vx * cs[i] - vy * sn[i]; sy = cy + vx * sn[i] + vy * cs[i]; }
            else { sx = cx + vx * kk[i]; sy = cy + vy * kk[i]; }
            u32 s = lsrc((int)sx, (int)sy); r += CR(s); g += CG(s); b += CB(s); a += CA(s);
            if (V == 2) { float f = 1.f - (float)i / N * 0.8f; mr = tmax(mr, (int)(CR(s) * f)); mg = tmax(mg, (int)(CG(s) * f)); mb = tmax(mb, (int)(CB(s) * f)); }
        }
        u32 o = lrgb(r / N, g / N, b / N, a / N);
        if (V == 2) { u32 org = lsrc(x, y); o = lrgb(tmax((int)CR(org) / 2 + mr / 2, (int)CR(o)), tmax((int)CG(org) / 2 + mg / 2, (int)CG(o)), tmax((int)CB(org) / 2 + mb / 2, (int)CB(o)), CA(o)); }
        if (o != lsrc(x, y)) lsetfx(x, y, o, lsrcfx(x, y));
    }
}

// ---------------------------------------------------------------- the table ----------------------------------------------------------------
static const LabTool LAB_TOOLS_B[] = {
    { "Foveated Lens", "Hold and drag: the middle stays sharp, the rest goes blockier ring by ring, like VR rendering where you look. Size = lens, strength = how coarse.",
      "f0,0,16,16,n f0,0,4,4,b f8,0,4,4,b f4,4,4,4,b f12,4,4,4,b f0,8,4,4,b f8,8,4,4,b f4,12,4,4,b f12,12,4,4,b O8,8,5,w O8,8,3,c O8,8,1,k p7,7,w o8,8,5,k",
      LK_HOLD, 0, labB_fovBegin, labB_fovStep, nullptr, "Blocks|Blur|Fade|Tracker", 200 },
    { "Fisheye", "Hold to swell the picture up under the cursor like a water drop; Pinch sucks it in (right-click does the other one). Strength = speed.",
      "O8,8,7,a e4,1,12,15,b e1,4,15,12,b l8,1,8,15,b l1,8,15,8,b o8,8,7,k p5,5,w p6,4,w",
      LK_HOLD, 0, labB_fishBegin, labB_fishStep, nullptr, "Bulge|Pinch", 90 },
    { "Frosted Glass", "Paint a pane of glass over the picture: frosted, reeded flutes, lumpy pebble glass or icy crystals. Going over it again doesn't smudge it.",
      "f2,1,12,14,a r2,1,12,14,k p4,3,w p7,4,w p10,3,w p5,6,w p9,7,w p12,6,w p4,9,w p7,10,w p11,10,w p5,12,w p9,13,w l3,13,13,3,w",
      LK_BRUSH, 0, nullptr, labB_frostStep, nullptr, "Frosted|Reeded|Pebbled|Ice", 40 },
    { "Chroma Fringe", "Drag a box: the colours inside come apart like a cheap lens, red one way and blue the other. Anaglyph makes red / cyan 3D. Strength = how far.",
      "O6,8,5,r O10,8,5,b O8,8,5,e o8,8,5,k",
      LK_BOX, 0, nullptr, labB_chromaStep, nullptr, "Radial|Sideways|Anaglyph", 24 },
    { "Prism Bar", "Drag a line to lay a glass prism on the picture: what's under it bends sideways and splits into a rainbow. Size = width; right-click bends the other way.",
      "t8,2,1,13,15,13,a P8,2,1,13,15,13,k l9,7,15,5,r l9,8,15,7,y l9,9,15,9,e l9,10,15,11,b l0,9,7,8,w",
      LK_LINE, 0, nullptr, labB_prismStep, nullptr, nullptr, 30 },
    { "Heat Haze", "Hold: hot air rises from the cursor and the picture above it shimmers (frozen where you let go). Mirage puts the sky upside down on the ground.",
      "f2,13,12,2,o r2,13,12,2,k Q5,12,4,10,6,8,5,6,6,4,5,2,R Q9,12,8,10,10,8,9,6,10,4,9,2,o Q13,12,12,10,13,8,12,6,R",
      LK_HOLD, 0, labB_hazeBegin, labB_hazeStep, nullptr, "Haze|Mirage", 70 },
    { "Kaleidoscope", "Drag a box: it turns into a kaleidoscope of what was in it, in 6, 8 or 12 mirrored slices, or mirrored tiles. Strength = zoom.",
      "O8,8,7,y t8,8,8,1,14,4,r t8,8,14,12,b t8,8,8,15,r t8,8,2,12,b t8,8,2,4,r C8,8,7 o8,8,7,k O8,8,1,w",
      LK_BOX, 0, nullptr, labB_kaleiStep, nullptr, "6|8|12|Tiles", 24 },
    { "Mirror Line", "Drag a line: the side on your left as you drag becomes a mirror image of the other side (right-click: the other way). Lake turns the lower side into a rippling reflection.",
      "t1,3,7,8,1,13,r P1,3,7,8,1,13,k t14,3,9,8,14,13,p P14,3,9,8,14,13,g d8,0,8,15",
      LK_LINE, 0, nullptr, labB_mirrorStep, nullptr, "Mirror|Lake", 24 },
    { "Droste Window", "Drag a box: it becomes a window showing the whole picture, with the window in it, with the picture in it... forever. Frame in your paint.",
      "f0,0,16,16,u r0,0,16,16,k f5,5,9,9,c r5,5,9,9,k f8,8,5,5,u r8,8,5,5,k f10,10,2,2,c r10,10,2,2,k O3,3,1,y",
      LK_BOX, 0, nullptr, labB_drosteStep, nullptr, "Frame|Spiral|No frame", 24 },
    { "Wormhole", "Drag from one spot to another: two swirling portals open and each shows what's at the other end. Rings in your paint; size = portal size.",
      "O4,11,3,n o4,11,3,m O12,4,3,n o12,4,3,m p4,11,c p12,4,c d6,9,10,6",
      LK_LINE, 0, nullptr, labB_wormStep, nullptr, nullptr, 70 },
    { "Black Hole", "Click: a black hole opens and bends the picture around it into an Einstein ring with a hot glowing rim. Size = reach, strength = mass.",
      "O8,8,7,n o8,8,7,o O8,8,5,o O8,8,4,y O8,8,3,k l1,8,3,8,y l13,8,15,8,y",
      LK_CLICK, 1.6f, labB_bhBegin, labB_bhStep, nullptr, nullptr, 120 },
    { "Raindrops", "Drag to splash raindrops on the window: each one shows the world behind it upside down. Fogged steams the glass up first.",
      "f1,1,14,14,G r1,1,14,14,k O5,5,3,a o5,5,3,k p4,4,w O11,9,2,a o11,9,2,k p10,8,w O5,12,1,a o5,12,1,k O12,3,1,a",
      LK_BRUSH, 0, labB_rainBegin, labB_rainStep, nullptr, "Rain|Fogged", 40 },
    { "Burning Glass", "Hold a magnifying glass in the sun over the picture: a white-hot dot, then it scorches brown, then black. Move slowly to burn lines.",
      "O6,6,5,a o6,6,5,k l10,10,14,14,B l11,10,15,14,B O6,6,1,w p6,6,y l2,14,7,13,x p8,13,o p3,15,o",
      LK_HOLD, 0, labB_burnBegin, labB_burnStep, labB_burnEnd, nullptr, 60 },
    { "Stained Glass", "Drag a box: the picture becomes a stained glass window, glowing cells held in leads of your paint. Size = cell size, strength = lead width.",
      "f1,1,14,14,k f2,2,5,6,r f8,2,6,4,b f2,9,4,5,y f7,7,3,7,e f11,7,3,7,m f8,7,2,1,c l7,2,7,7,k",
      LK_BOX, 0, nullptr, labB_stainStep, nullptr, nullptr, 20 },
    { "Peephole", "Click: look through a door viewer: a brass ring with a fish-eye view of a big area squeezed into it. Size = viewer, strength = how wide.",
      "f0,0,16,16,B O8,8,6,Y O8,8,5,a o8,8,5,k o8,8,6,k O8,10,2,e O6,6,1,w",
      LK_CLICK, 0, nullptr, labB_peepStep, nullptr, nullptr, 140 },
    { "Crystal Ball", "Click to set down a crystal ball on a stand (the stand is your paint): it shows the picture behind it upside down. Strength = how much it sees.",
      "O8,6,5,a o8,6,5,k O6,4,1,w t4,15,12,15,10,11,y P4,15,12,15,10,11,6,11,k",
      LK_CLICK, 0, nullptr, labB_ballStep, nullptr, nullptr, 90 },
    { "Tilt-Shift", "Drag a box: that part stays in focus, the rest blurs more the further away and the colours turn toy-bright, like a model village. Band ignores the box's width.",
      "f0,0,16,5,u f0,11,16,5,E f0,5,16,6,e f3,6,3,3,r f9,7,4,2,y r0,4,16,8,k",
      LK_BOX, 0, nullptr, labB_tiltStep, nullptr, "Band|Box", 24 },
    { "Glass Bricks", "Drag a box to build a wall of glass blocks: each brick bends what's behind it. Mortar is your second colour; size = brick size.",
      "f0,0,16,16,q f1,1,6,6,a f9,1,6,6,u f1,9,6,6,u f9,9,6,6,a p2,2,w p10,2,w p2,10,w p10,10,w l5,3,3,5,c l13,11,11,13,b",
      LK_BOX, 0, nullptr, labB_brickStep, nullptr, "Pillow|Wavy|Ribbed", 20 },
    { "Ripple", "Click into the picture like into a pond: rings of ripples run out and slowly calm down. Rain drops lots of little ones. Size = how far they go.",
      "O8,8,1,b o8,8,3,b o8,8,5,u o8,8,7,u",
      LK_CLICK, 2.6f, labB_rippleBegin, labB_rippleStep, nullptr, "Drop|Rain", 160 },
    { "Zoom Burst", "Click: the whole picture rushes towards (or spins round) that point, sharp in the middle. Warp turns bright bits into hyperspace streaks.",
      "f0,0,16,16,n l8,8,1,1,u l8,8,15,1,u l8,8,1,15,u l8,8,15,15,u l8,8,8,0,w l8,8,0,8,w l8,8,15,8,w l8,8,8,15,w O8,8,2,w",
      LK_CLICK, 0, nullptr, labB_zoomStep, nullptr, "Zoom|Spin|Warp", 24 },
};

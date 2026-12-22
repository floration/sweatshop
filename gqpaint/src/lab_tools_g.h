#pragma once
// Lab tools, set G: ART STYLES 11-20 from q's "Fifty unconventional art styles", the ones that borrow instruments and
// physics: photon counts, spectrograms, a cylinder mirror, a ringing plate, rain, XOR, compasses, gravity, fur, radar.
// Each tool re-renders the picture under it by its style's one rule. See lab.h for the LabTool / LabCtx API.

// ================================================================ shared helpers ================================================================
struct labG_Rect { int x0, y0, x1, y1, w, h; };
static labG_Rect labG_box(const LabCtx& c) {
    labG_Rect b;
    b.x0 = lclampi((int)floorf(tmin(c.sx, c.x)), 0, c.W - 1); b.x1 = lclampi((int)floorf(tmax(c.sx, c.x)), 0, c.W - 1);
    b.y0 = lclampi((int)floorf(tmin(c.sy, c.y)), 0, c.H - 1); b.y1 = lclampi((int)floorf(tmax(c.sy, c.y)), 0, c.H - 1);
    b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; return b;
}
static inline float labG_lum(u32 c) { float a = CA(c) / 255.f; return (lluma(c) / 255.f) * a + (1.f - a); }   // clear counts as white paper
static inline float labG_smooth(float a, float b, float v) { float t = lclampf((v - a) / (b - a), 0.f, 1.f); return t * t * (3 - 2 * t); }
static inline u32 labG_scale(u32 c, float k) { return lrgb((int)(CR(c) * k), (int)(CG(c) * k), (int)(CB(c) * k), CA(c)); }
static inline u32 labG_add(u32 c, float r, float g, float b) { return lrgb((int)(CR(c) + r), (int)(CG(c) + g), (int)(CB(c) + b), CA(c)); }
static inline u32 labG_opaque(u32 q) { float a = CA(q) / 255.f; return lrgb((int)(CR(q) * a + 255 * (1 - a)), (int)(CG(q) * a + 255 * (1 - a)), (int)(CB(q) * a + 255 * (1 - a))); }
// snapshot luma of a rectangle into a float buffer
static void labG_grabLum(const labG_Rect& b, std::vector<float>& L) {
    L.resize((size_t)b.w * b.h);
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) L[(size_t)y * b.w + x] = labG_lum(lsrc(b.x0 + x, b.y0 + y));
}
// separable box blur (edges renormalised), repeated passes approach a gaussian
static void labG_blur(std::vector<float>& a, int w, int h, int r, int passes) {
    if (r < 1 || w < 1 || h < 1) return;
    std::vector<float> P((size_t)tmax(w, h) + 1), t((size_t)tmax(w, h));
    for (int p = 0; p < passes; p++) {
        for (int y = 0; y < h; y++) {
            float* row = &a[(size_t)y * w]; P[0] = 0; for (int x = 0; x < w; x++) P[x + 1] = P[x] + row[x];
            for (int x = 0; x < w; x++) { int l = tmax(0, x - r), rr = tmin(w, x + r + 1); t[x] = (P[rr] - P[l]) / (rr - l); }
            for (int x = 0; x < w; x++) row[x] = t[x];
        }
        for (int x = 0; x < w; x++) {
            P[0] = 0; for (int y = 0; y < h; y++) P[y + 1] = P[y] + a[(size_t)y * w + x];
            for (int y = 0; y < h; y++) { int l = tmax(0, y - r), rr = tmin(h, y + r + 1); t[y] = (P[rr] - P[l]) / (rr - l); }
            for (int y = 0; y < h; y++) a[(size_t)y * w + x] = t[y];
        }
    }
}
static inline float labG_at(const std::vector<float>& a, int w, int h, float x, float y) {   // bilinear, clamped
    x = lclampf(x, 0, (float)(w - 1)); y = lclampf(y, 0, (float)(h - 1));
    int x0 = (int)x, y0 = (int)y, x1 = tmin(x0 + 1, w - 1), y1 = tmin(y0 + 1, h - 1); float u = x - x0, v = y - y0;
    float A = a[(size_t)y0 * w + x0], B = a[(size_t)y0 * w + x1], C = a[(size_t)y1 * w + x0], D = a[(size_t)y1 * w + x1];
    return A + (B - A) * u + (C - A) * v + (A - B - C + D) * u * v;
}
// a round-capped antialiased line, kept inside a rectangle: f(x, y, coverage)
template<class F> static void labG_line(float x0, float y0, float x1, float y1, float r, const labG_Rect& clip, F f) {
    float dx = x1 - x0, dy = y1 - y0, L2 = dx * dx + dy * dy;
    int bx0 = tmax(clip.x0, (int)floorf(tmin(x0, x1) - r - 1)), bx1 = tmin(clip.x1, (int)ceilf(tmax(x0, x1) + r + 1));
    int by0 = tmax(clip.y0, (int)floorf(tmin(y0, y1) - r - 1)), by1 = tmin(clip.y1, (int)ceilf(tmax(y0, y1) + r + 1));
    for (int y = by0; y <= by1; y++) for (int x = bx0; x <= bx1; x++) {
        float qx = x + .5f - x0, qy = y + .5f - y0, t = L2 > 0 ? lclampf((qx * dx + qy * dy) / L2, 0, 1) : 0, ex = qx - dx * t, ey = qy - dy * t;
        float d = sqrtf(ex * ex + ey * ey); if (d <= r + .5f) f(x, y, tmin(1.f, r + .5f - d));
    }
}
// a colour ramp through evenly spaced stops
static u32 labG_ramp(const u32* stops, int n, float t) {
    t = lclampf(t, 0, 1) * (n - 1); int i = tmin((int)t, n - 2); return lmix(stops[i], stops[i + 1], t - i);
}

// ================================================================ 11. Scintillism ================================================================
// hold over the picture: the patch goes dark like unexposed film and single photons land in it one by one, each at a
// random spot, kept only with a chance that follows the brightness underneath. Hold longer = longer exposure.
static std::vector<u8> labG_scDark;
static void labG_scBegin(LabCtx& c) { labG_scDark.assign((size_t)c.W * c.H, 0); }
static void labG_scStep(LabCtx& c) {
    float R = tmax(2.f, c.r); const u32 ground = lrgb(7, 7, 11);
    // the film: anything newly under the cursor goes dark (the whole path between frames too)
    float mx = c.x - c.px, my = c.y - c.py; int ns = tmax(1, (int)(sqrtf(mx * mx + my * my) / (R * 0.5f)) + 1);
    for (int s = 0; s < ns; s++) {
        float qx = c.px + mx * (s + 1) / ns, qy = c.py + my * (s + 1) / ns;
        ldisc(qx, qy, R, [&](int x, int y, float) { size_t i = (size_t)y * c.W + x; if (!labG_scDark[i] && selAt(x, y) > 0) { labG_scDark[i] = 1; lset(x, y, ground); } });
    }
    float area = 3.14159f * R * R; float dt = tmin(c.dt, 0.1f);
    int n = tmin(400000, (int)(area * dt * (3.f + 22.f * c.str)) + 1);
    for (int k = 0; k < n; k++) {
        float rr = R * sqrtf(lrand()), a = lrand() * 6.2831853f; int x = (int)floorf(c.x + cosf(a) * rr), y = (int)floorf(c.y + sinf(a) * rr);
        if (!lin(x, y) || !labG_scDark[(size_t)y * c.W + x]) continue;
        u32 s = lsrc(x, y); float L = labG_lum(s);
        if (lrand() > powf(L, 1.35f) * 0.97f + 0.004f) continue;   // the photon is kept with the brightness' chance (plus a little dark noise)
        if (c.variant == 0) lblend(x, y, lrgb(242, 238, 228), 0.4f);
        else if (c.variant == 1) { float h, sa, v; lhsv(labG_opaque(s), h, sa, v); lblend(x, y, lfromhsv(h, tmin(1.f, sa * 1.25f), 1.f), 0.4f); }
        else lpaint(x, y, 0.45f);
    }
}

// ================================================================ 12. Spectrography ================================================================
// drag a box: the picture becomes a spectrogram of itself (rows are frequency bands, low at the bottom, columns are
// time, brightness is loudness in decibels), with the harmonic overtones and leakage a real one has. A playhead
// records it left to right.
static std::vector<float> labG_spV; static labG_Rect labG_spB; static int labG_spCol = 0, labG_spVar = 0; static float labG_spT0 = 0; static bool labG_spOn = false;
static const u32 labG_MAGMA[] = { HEX(0x000004), HEX(0x1C1044), HEX(0x4F127B), HEX(0x812581), HEX(0xB5367A), HEX(0xE55064), HEX(0xFB8761), HEX(0xFEC287), HEX(0xFCFDBF) };
static const u32 labG_SPGREEN[] = { HEX(0x000000), HEX(0x002A0A), HEX(0x00702A), HEX(0x2FB040), HEX(0xB8F060), HEX(0xFFFFE0) };
static void labG_spColumn(int x, const LabCtx& c) {
    const labG_Rect& b = labG_spB;
    for (int y = 0; y < b.h; y++) {
        float v = labG_spV[(size_t)y * b.w + x]; int px = b.x0 + x, py = b.y0 + y;
        if (labG_spVar == 2) { lset(px, py, c.c2); lpaint(px, py, v > 1.5f ? 1.f : v); }
        else if (v > 1.5f) lset(px, py, HEX(0xFFFFFF));
        else lset(px, py, labG_spVar == 0 ? labG_ramp(labG_MAGMA, 9, v) : labG_ramp(labG_SPGREEN, 6, v));
    }
}
static void labG_spStep(LabCtx& c) {
    if (c.step == 0) {
        labG_spOn = false; labG_Rect b = labG_box(c); if (b.w < 8 || b.h < 8) return;
        labG_spB = b; labG_spVar = c.variant; labG_spCol = 0; labG_spT0 = c.t;
        int bh = tmax(2, (int)lroundf(c.size)), nb = tmax(1, b.h / bh);
        std::vector<float> L; labG_grabLum(b, L);
        // energy of each band at each moment (power = brightness squared)
        std::vector<float> M((size_t)nb * b.w, 0.f), E((size_t)nb * b.w, 0.f); std::vector<int> cnt(nb, 0);
        for (int y = 0; y < b.h; y++) { int k = tmin(nb - 1, (b.h - 1 - y) / bh); cnt[k]++; for (int x = 0; x < b.w; x++) { float l = L[(size_t)y * b.w + x]; M[(size_t)k * b.w + x] += l * l; } }
        for (int k = 0; k < nb; k++) for (int x = 0; x < b.w; x++) M[(size_t)k * b.w + x] /= tmax(1, cnt[k]);
        // overtones: whatever sounds in band j also rings, quieter, at 2j and 3j
        for (int k = 0; k < nb; k++) for (int x = 0; x < b.w; x++) {
            float e = M[(size_t)k * b.w + x];
            if (k % 2 == 0 && k > 0) e += 0.22f * M[(size_t)(k / 2) * b.w + x];
            if (k % 3 == 0 && k > 0) e += 0.09f * M[(size_t)(k / 3) * b.w + x];
            E[(size_t)k * b.w + x] = e;
        }
        // window leakage into the neighbouring bands, and a little time smear
        for (int k = 0; k < nb; k++) for (int x = 0; x < b.w; x++) {
            float e = E[(size_t)k * b.w + x], s = 0;
            if (k > 0) s += E[(size_t)(k - 1) * b.w + x];
            if (k + 1 < nb) s += E[(size_t)(k + 1) * b.w + x];
            if (x > 0) s += 0.5f * E[(size_t)k * b.w + x - 1];
            if (x + 1 < b.w) s += 0.5f * E[(size_t)k * b.w + x + 1];
            M[(size_t)k * b.w + x] = e * 0.78f + s * 0.07f;
        }
        for (size_t k = 0; k < M.size(); k++) M[k] = M[k] * M[k];   // amplitude -> power
        // a sudden change in time is a click: broadband, a thin vertical line through every band
        std::vector<float> Ons(b.w, 0.f);
        for (int x = 1; x < b.w; x++) { float d = 0; for (int y = 0; y < b.h; y++) d += fabsf(L[(size_t)y * b.w + x] - L[(size_t)y * b.w + x - 1]); d /= b.h; Ons[x] = d * d * 0.6f; }
        float D = 3.6f - 2.6f * c.str;   // decibel range shown (strength = contrast)
        labG_spV.assign((size_t)b.w * b.h, 0.f);
        for (int y = 0; y < b.h; y++) {
            int k = tmin(nb - 1, (b.h - 1 - y) / bh), inBand = (b.h - 1 - y) % bh;
            for (int x = 0; x < b.w; x++) {
                float e = M[(size_t)k * b.w + x] * (0.55f + 0.9f * lhash(x >> 1, k, c.seed + 9)) + Ons[x] + 0.003f * powf(lhash(x, k, c.seed), 6.f) + 1e-5f;   // speckle, clicks, noise floor
                float v = lclampf(1.f + log10f(e) / D, 0, 1);
                if (bh >= 3 && inBand == 0) v *= 0.72f;   // the seam between bands
                labG_spV[(size_t)y * b.w + x] = v;
            }
        }
        // axes: frequency ticks up the left side, time ticks along the bottom
        auto tick = [&](int x, int y) { if (x >= 0 && y >= 0 && x < b.w && y < b.h) labG_spV[(size_t)y * b.w + x] = 2.f; };
        int fstep = tmax(8, b.h / 8), tstep = tmax(10, b.w / 12);
        for (int y = b.h - 1, i = 0; y >= 0; y -= fstep, i++) for (int x = 0; x < (i % 2 ? 2 : 4); x++) tick(x, y);
        for (int x = 0, i = 0; x < b.w; x += tstep, i++) for (int y = 0; y < (i % 2 ? 2 : 4); y++) tick(x, b.h - 1 - y);
        if (b.w > 40 && b.h > 30) ltext(6.f, 3.f, 1.f, "KHZ", [&](int x, int y) { tick(x, y); });
        labG_spOn = true; return;
    }
    if (!labG_spOn) { c.done = true; return; }
    float dur = 1.2f + labG_spB.w / 900.f;
    int target = tmin(labG_spB.w, (int)(labG_spB.w * (c.t - labG_spT0) / dur));
    for (; labG_spCol < target; labG_spCol++) labG_spColumn(labG_spCol, c);
    if (labG_spCol >= labG_spB.w) { labG_spOn = false; c.done = true; return; }
    for (int y = 0; y < labG_spB.h; y++) lset(labG_spB.x0 + labG_spCol, labG_spB.y0 + y, y % 3 ? HEX(0xFFFFFF) : HEX(0x60FF60));   // the playhead
}
static void labG_spEnd(LabCtx& c) {
    if (!labG_spOn) return;
    for (; labG_spCol < labG_spB.w; labG_spCol++) labG_spColumn(labG_spCol, c);
    labG_spOn = false;
}

// ================================================================ 13. Anamorph ================================================================
// drag a box: its picture is stretched round a ring (mirrored, top at the outer edge) and a chrome cylinder stands in
// the middle, whose reflection un-bends it back into the picture.
static void labG_anStep(LabCtx& c) {
    labG_Rect b = labG_box(c); if (b.w < 12 || b.h < 12) return;
    float cx = b.x0 + b.w * 0.5f, cy = b.y0 + b.h * 0.5f, R1 = tmin(b.w, b.h) * 0.5f - 0.5f, R0 = R1 * (0.2f + 0.22f * c.str);
    float span = c.variant == 0 ? 6.2831853f : c.variant == 1 ? 4.712389f : 3.1415927f;
    const float PI = 3.1415927f; u32 paper = labG_opaque(c.c2);
    std::vector<u32> out((size_t)b.w * b.h);
    auto shade = [&](float px, float py) -> u32 {
        float dx = px - cx, dy = py - cy, rho = sqrtf(dx * dx + dy * dy);
        if (rho < R0) {   // the cylinder seen from above: the reflection reads the right way round, squeezed at the sides
            float nx = dx / R0, ny = dy / R0;
            if (rho > R0 - 1.4f) return lrgb(30, 30, 38);
            float u = 0.5f + asinf(lclampf(nx, -1, 1)) / PI, v = 0.5f + ny * 0.5f;
            u32 s = labG_opaque(lsample(b.x0 + u * b.w, b.y0 + v * b.h));
            float sh = 0.55f + 0.45f * sqrtf(tmax(0.f, 1 - nx * nx)), hi = expf(-((nx + 0.45f) / 0.13f) * ((nx + 0.45f) / 0.13f)) * 0.55f;
            u32 m = lrgb((int)(CR(s) * sh * 0.92f), (int)(CG(s) * sh * 0.96f), (int)(CB(s) * sh));
            return lmix(m, HEX(0xFFFFFF), hi + (rho > R0 - 3 ? 0.25f : 0.f));
        }
        u32 col = paper;
        if (rho <= R1) {
            float a = atan2f(dy, dx) + PI * 0.5f; while (a > PI) a -= 2 * PI; while (a <= -PI) a += 2 * PI;
            if (fabsf(a) <= span * 0.5f) {
                float u = 0.5f - a / span, t = (rho - R0) / (R1 - R0), v = 1.f - powf(lclampf(t, 0, 1), 0.8f);
                col = labG_opaque(lsample(b.x0 + u * b.w, b.y0 + v * b.h));
                if (t > 0.985f) col = lmix(col, HEX(0x000000), 0.35f);
            }
        }
        // the cylinder's shadow falls down and to the right
        float sx = dx - R0 * 0.18f, sy = dy - R0 * 0.24f, sr = sqrtf(sx * sx + sy * sy);
        if (sr < R0 * 1.06f) col = lmix(col, HEX(0x000000), 0.38f * labG_smooth(R0 * 1.06f, R0 * 0.85f, sr));
        return col;
    };
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
        int r = 0, g = 0, bl = 0;
        for (int s = 0; s < 4; s++) { u32 q = shade(b.x0 + x + 0.25f + 0.5f * (s & 1), b.y0 + y + 0.25f + 0.5f * (s >> 1)); r += CR(q); g += CG(q); bl += CB(q); }
        out[(size_t)y * b.w + x] = lrgb(r / 4, g / 4, bl / 4);
    }
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) lset(b.x0 + x, b.y0 + y, out[(size_t)y * b.w + x]);
}

// ================================================================ 14. Cymatism ================================================================
// drag a box: it becomes a vibrating plate strewn with sand. Each spot rings at a pitch set by its brightness (bright
// = a high mode, many close nodal lines; dark = a low hum, few wide ones), and the sand dances off the moving parts
// until it rests on the still lines.
static std::vector<float> labG_cyF; static labG_Rect labG_cyB; static bool labG_cyOn = false; static int labG_cyVar = 0; static float labG_cyT0 = 0;
static std::vector<float> labG_cyX, labG_cyY; static std::vector<int> labG_cyOld, labG_cyDirty; static std::vector<u16> labG_cyCnt; static std::vector<u8> labG_cyMark;
static inline u32 labG_cyBg(int x, int y, const LabCtx& c) {
    if (labG_cyVar == 1) return c.c2;
    float n = lhash(x >> 1, y >> 1, 77) * 6.f; return lrgb((int)(17 + n), (int)(19 + n), (int)(24 + n));
}
static void labG_cyStep(LabCtx& c) {
    if (c.step == 0) {
        labG_cyOn = false; labG_Rect b = labG_box(c); if (b.w < 12 || b.h < 12) return;
        labG_cyB = b; labG_cyVar = c.variant; labG_cyT0 = c.t;
        int w = b.w, h = b.h; float S = (float)tmax(w, h);
        std::vector<float> T; labG_grabLum(b, T); labG_blur(T, w, h, tmax(2, (int)(S / 45)), 3);
        // seven modes from a low hum to a high whine; tone picks (and blends) between neighbouring ones
        const int NL = 9; float nmin = 2.5f, nmax = tmax(5.f, S / (4.5f + 7.f * (1.f - c.str)));
        float nn[NL], mm[NL];
        for (int i = 0; i < NL; i++) { nn[i] = nmin + (nmax - nmin) * powf(i / (float)(NL - 1), 1.3f); mm[i] = nn[i] + 1.f + 0.35f * i; }
        labG_cyF.assign((size_t)w * h, 0.f);
        std::vector<float> CX((size_t)NL * w * 2), CY((size_t)NL * h * 2);
        const float PI = 3.1415927f;
        for (int i = 0; i < NL; i++) {
            for (int x = 0; x < w; x++) { float u = (x + 0.5f - w * 0.5f) / S + 0.5f; CX[((size_t)i * w + x) * 2] = cosf(nn[i] * PI * u); CX[((size_t)i * w + x) * 2 + 1] = cosf(mm[i] * PI * u); }
            for (int y = 0; y < h; y++) { float v = (y + 0.5f - h * 0.5f) / S + 0.5f; CY[((size_t)i * h + y) * 2] = cosf(nn[i] * PI * v); CY[((size_t)i * h + y) * 2 + 1] = cosf(mm[i] * PI * v); }
        }
        for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
            float q = lclampf(T[(size_t)y * w + x], 0, 1) * (NL - 1); int i = tmin((int)q, NL - 2); float f = q - i, F = 0;
            for (int j = 0; j < 2; j++) {
                int L = i + j; float wgt = j ? f : 1 - f; if (wgt <= 0) continue;
                float a, bb;
                if (labG_cyVar == 2) {   // round plate: rings and spokes
                    float dx = (x + 0.5f - w * 0.5f) / S, dy = (y + 0.5f - h * 0.5f) / S, r = sqrtf(dx * dx + dy * dy), th = atan2f(dy, dx);
                    a = cosf(nn[L] * PI * 1.4f * r) * cosf((2 + L) * th); bb = 0;
                } else {
                    float* cx = &CX[((size_t)L * w + x) * 2]; float* cy = &CY[((size_t)L * h + y) * 2];
                    a = cx[0] * cy[1]; bb = cx[1] * cy[0];
                }
                F += wgt * (a - 0.8f * bb);
            }
            labG_cyF[(size_t)y * w + x] = F;
        }
        // the plate, then sand everywhere
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, labG_cyBg(x, y, c)); });
        int N = lclampi(w * h * 2 / 5, 400, 60000);
        labG_cyX.resize(N); labG_cyY.resize(N); labG_cyOld.assign(N, -1);
        labG_cyCnt.assign((size_t)w * h, 0); labG_cyMark.assign((size_t)w * h, 0); labG_cyDirty.clear();
        for (int k = 0; k < N; k++) { labG_cyX[k] = lrand() * (w - 1); labG_cyY[k] = lrand() * (h - 1); }
        labG_cyOn = true;
    }
    if (!labG_cyOn) { c.done = true; return; }
    const labG_Rect& b = labG_cyB; int w = b.w, h = b.h; int N = (int)labG_cyX.size();
    float age = c.t - labG_cyT0, s = lclampf((c.step == 0 ? 1.f / 60 : c.dt) * 60.f, 0.2f, 3.f);
    float shake = 1.6f * (0.35f + 0.65f * labG_smooth(3.2f, 0.f, age));   // the bow eases off at the end
    // each pixel shows how many grains lie on it; only pixels whose count changed are redrawn
    auto mark = [&](int i) { if (!labG_cyMark[i]) { labG_cyMark[i] = 1; labG_cyDirty.push_back(i); } };
    for (int k = 0; k < N; k++) {
        float& x = labG_cyX[k]; float& y = labG_cyY[k];
        if (c.step > 0) {
            int ix = lclampi((int)x, 1, w - 2), iy = lclampi((int)y, 1, h - 2); const float* F = &labG_cyF[(size_t)iy * w + ix];
            float f = F[0];
            if (fabsf(f) < 0.004f && age > 1.5f) continue;   // resting on a still line
            float gx = (F[1] - F[-1]) * 0.5f, gy = (F[w] - F[-w]) * 0.5f, g2 = gx * gx + gy * gy + 1e-4f;
            float nx = -f * gx / g2 * 0.3f * s, ny = -f * gy / g2 * 0.3f * s, nl = sqrtf(nx * nx + ny * ny); if (nl > 1.5f) { nx *= 1.5f / nl; ny *= 1.5f / nl; }
            float j = fabsf(f) * shake * s; x += nx + lrands() * j; y += ny + lrands() * j;
            x = lclampf(x, 0, w - 1.001f); y = lclampf(y, 0, h - 1.001f);
        }
        int i = (int)y * w + (int)x, o = labG_cyOld[k]; if (i == o) continue;
        if (o >= 0) { labG_cyCnt[o]--; mark(o); }
        labG_cyCnt[i]++; mark(i); labG_cyOld[k] = i;
    }
    for (int i : labG_cyDirty) {
        labG_cyMark[i] = 0; int x = b.x0 + i % w, y = b.y0 + i / w, n = labG_cyCnt[i]; float cov = 1.f - powf(0.5f, (float)n);
        lset(x, y, labG_cyBg(x, y, c)); if (n) { if (labG_cyVar == 1) lpaint(x, y, cov); else lblend(x, y, lrgb(236, 200, 120), cov); }
    }
    labG_cyDirty.clear();
    if (age > 3.4f) { labG_cyOn = false; c.done = true; }
}
static void labG_cyEnd(LabCtx&) { labG_cyOn = false; labG_cyCnt.clear(); labG_cyCnt.shrink_to_fit(); labG_cyF.clear(); labG_cyF.shrink_to_fit(); }

// ================================================================ 15. Drainage ================================================================
// drag a box: brightness is height, rain falls on every spot and runs downhill (filling any hollows until they spill)
// off the edge of the box. Only the channels are inked, thicker where more water has gathered; the big rivers draw
// first, then their tributaries reach up into the hills.
struct labG_Seg { float x0, y0, x1, y1, r; int acc; };
static labG_Rect labG_drB; static std::vector<labG_Seg> labG_drS; static size_t labG_drN = 0; static bool labG_drOn = false; static float labG_drT0 = 0, labG_drAmax = 1, labG_drAmin = 1;
static void labG_drStep(LabCtx& c) {
    if (c.step == 0) {
        labG_drOn = false; labG_Rect b = labG_box(c); if (b.w < 10 || b.h < 10) return;
        labG_drB = b;
        int g = tmax(2, tmin(b.w, b.h) / 170); int gw = tmax(2, b.w / g), gh = tmax(2, b.h / g); size_t N = (size_t)gw * gh;
        float sx = (float)b.w / gw, sy = (float)b.h / gh;
        std::vector<float> Hh(N), Tone(N);
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
            u32 q = lsample(b.x0 + (i + 0.5f) * sx, b.y0 + (j + 0.5f) * sy); float l = labG_lum(q);
            Tone[(size_t)j * gw + i] = l; Hh[(size_t)j * gw + i] = c.variant == 1 ? 1 - l : l;
        }
        labG_blur(Hh, gw, gh, 1, 1); labG_blur(Tone, gw, gh, 2, 2);
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++)   // rough ground, so flat parts still branch
            Hh[(size_t)j * gw + i] = Hh[(size_t)j * gw + i] * 0.9f + (lfbm(i * 0.07f, j * 0.07f, c.seed) - 0.5f) * 0.16f + (lnoise(i * 0.35f, j * 0.35f, c.seed + 4) - 0.5f) * 0.05f + lhash(i, j, c.seed) * 0.002f;
        // priority flood from the rim: every cell learns where its water goes, hollows fill and spill over
        std::vector<int> to(N, -1), order; order.reserve(N); std::vector<u8> seen(N, 0); std::vector<float> Wl(Hh);
        std::vector<std::pair<float, int>> pq; pq.reserve(N); std::greater<std::pair<float, int>> cmp;   // a min-heap
        for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) if (i == 0 || j == 0 || i == gw - 1 || j == gh - 1) { size_t k = (size_t)j * gw + i; seen[k] = 1; pq.push_back({ Hh[k], (int)k }); std::push_heap(pq.begin(), pq.end(), cmp); }
        const int DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, DY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
        while (!pq.empty()) {
            std::pop_heap(pq.begin(), pq.end(), cmp); auto top = pq.back(); pq.pop_back(); int k = top.second; Wl[k] = top.first; order.push_back(k); int i = k % gw, j = k / gw;
            for (int d = 0; d < 8; d++) {
                int ni = i + DX[d], nj = j + DY[d]; if (ni < 0 || nj < 0 || ni >= gw || nj >= gh) continue;
                size_t q = (size_t)nj * gw + ni; if (seen[q]) continue; seen[q] = 1; to[q] = k;
                pq.push_back({ tmax(Hh[q], top.first + 1e-6f), (int)q }); std::push_heap(pq.begin(), pq.end(), cmp);
            }
        }
        std::vector<int> acc(N, 1);
        for (size_t o = order.size(); o-- > 0;) { int k = order[o]; if (to[k] >= 0) acc[to[k]] += acc[k]; }
        int T = tmax(2, (int)lroundf((28.f - 25.f * c.str) * (2.f / g) * (2.f / g) * 2.f));
        labG_drS.clear(); int amax = 1; float amin = 1e9f;
        float rmax = tmax(1.2f, 0.9f + tmin(b.w, b.h) / 110.f);
        for (size_t k = 0; k < N; k++) {
            // dark ground keeps even the smallest rills, bright ground only the rivers that cross it
            float Tl = T * (0.3f + 6.f * powf(Tone[k], 2.f)); if (acc[k] < Tl || Wl[k] - Hh[k] > 0.02f) continue; amin = tmin(amin, Tl);
            int i = (int)(k % gw), j = (int)(k / gw); float x0 = b.x0 + (i + 0.5f) * sx, y0 = b.y0 + (j + 0.5f) * sy, x1, y1;
            if (to[k] >= 0) { x1 = b.x0 + (to[k] % gw + 0.5f) * sx; y1 = b.y0 + (to[k] / gw + 0.5f) * sy; }
            else { x1 = i == 0 ? (float)b.x0 : i == gw - 1 ? b.x1 + 1.f : x0; y1 = j == 0 ? (float)b.y0 : j == gh - 1 ? b.y1 + 1.f : y0; }   // spills off the edge
            float r = tmin(rmax, 0.4f + 0.3f * log2f((float)acc[k] / T + 1.f));
            labG_drS.push_back({ x0, y0, x1, y1, r, acc[k] }); amax = tmax(amax, acc[k]);
        }
        std::sort(labG_drS.begin(), labG_drS.end(), [](const labG_Seg& a, const labG_Seg& b) { return a.acc > b.acc; });
        labG_drAmax = (float)amax; labG_drAmin = tmin((float)amax, amin); labG_drN = 0; labG_drT0 = c.t;
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, c.c2); });
        // hollows that filled up are lakes: inked solid
        for (size_t k = 0; k < N; k++) Wl[k] -= Hh[k];   // now the water depth
        for (int y = b.y0; y <= b.y1; y++) for (int x = b.x0; x <= b.x1; x++) {
            float dep = labG_at(Wl, gw, gh, (x - b.x0 + 0.5f) / sx - 0.5f, (y - b.y0 + 0.5f) / sy - 0.5f);
            if (dep > 0.02f) lpaint(x, y, labG_smooth(0.02f, 0.035f, dep));
        }
        labG_drOn = true; return;
    }
    if (!labG_drOn) { c.done = true; return; }
    float p = lclampf((c.t - labG_drT0) / 2.0f, 0, 1), thr = expf(logf(labG_drAmax) + (logf(labG_drAmin) - logf(labG_drAmax)) * p) - 0.5f;
    while (labG_drN < labG_drS.size() && (labG_drS[labG_drN].acc >= thr || p >= 1)) {
        const labG_Seg& s = labG_drS[labG_drN++]; labG_line(s.x0, s.y0, s.x1, s.y1, s.r, labG_drB, [](int x, int y, float a) { lpaint(x, y, a); });
    }
    if (labG_drN >= labG_drS.size()) { labG_drOn = false; c.done = true; }
}
static void labG_drEnd(LabCtx&) {
    if (!labG_drOn) return;
    while (labG_drN < labG_drS.size()) { const labG_Seg& s = labG_drS[labG_drN++]; labG_line(s.x0, s.y0, s.x1, s.y1, s.r, labG_drB, [](int x, int y, float a) { lpaint(x, y, a); }); }
    labG_drOn = false;
}

// ================================================================ 16. Xorism ================================================================
// brush: the canvas is a grid of cells numbered by column and row; a cell is lit only if its tone beats (column XOR
// row), so the picture comes through a Sierpinski lattice of thresholds.
static void labG_xoStep(LabCtx& c) {
    int s = 2 + (int)lroundf(c.str * 8.f); float R = c.r + s * 0.5f;
    int i0 = tmax(0, (int)floorf((c.x - R) / s)), i1 = tmin((c.W - 1) / s, (int)floorf((c.x + R) / s));
    int j0 = tmax(0, (int)floorf((c.y - R) / s)), j1 = tmin((c.H - 1) / s, (int)floorf((c.y + R) / s));
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
        float cx = (i + 0.5f) * s - c.x, cy = (j + 0.5f) * s - c.y; if (cx * cx + cy * cy > c.r * c.r) continue;
        int r = 0, g = 0, bl = 0, n = 0;
        for (int y = j * s; y < (j + 1) * s && y < c.H; y++) for (int x = i * s; x < (i + 1) * s && x < c.W; x++) { u32 q = labG_opaque(lsrc(x, y)); r += CR(q); g += CG(q); bl += CB(q); n++; }
        if (!n) continue;
        u32 mean = lrgb(r / n, g / n, bl / n); float tone = labG_lum(mean);
        float T = (((i ^ j) & 31) + 0.5f) / 32.f; bool lit = tone > T;
        auto fill = [&](auto f) { for (int y = j * s; y < (j + 1) * s && y < c.H; y++) for (int x = i * s; x < (i + 1) * s && x < c.W; x++) f(x, y); };
        if (c.variant == 0) {   // gold leaf on black, with a pale third tone where the tone beats it by far
            u32 col = !lit ? lrgb(14, 11, 8) : tone > 0.5f + T * 0.5f ? lrgb(205, 218, 228) : lrgb(232, 160, 24);
            fill([&](int x, int y) { lset(x, y, col); });
        } else if (c.variant == 1) {
            float h, sa, v; lhsv(mean, h, sa, v); u32 col = lit ? lfromhsv(h, tmin(1.f, sa * 1.3f + 0.1f), tmin(1.f, v * 1.15f + 0.1f)) : lrgb(10, 10, 12);
            fill([&](int x, int y) { lset(x, y, col); });
        } else fill([&](int x, int y) { lset(x, y, c.c2); if (!lit) lpaint(x, y, 1.f); });
    }
}

// ================================================================ 17. Needlefield ================================================================
// drag a box: it fills with identical compass needles, one per cell, and the only thing that varies is the angle,
// which is the cell's tone. They're magnetised as you let go: they swing, overshoot and settle.
struct labG_Needle { float cx, cy, th, om, target, k, drawn; };
static size_t labG_neRR = 0, labG_neRR2 = 0; static std::vector<labG_Needle> labG_neN; static bool labG_neOn = false; static float labG_neLen = 8, labG_neT0 = 0; static int labG_neVar = 0; static u32 labG_nePaper = 0;
static int labG_neDraw(labG_Needle& n, bool force) {   // returns the pixels looked at
    if (!force && fabsf(n.th - n.drawn) < 0.004f) return 0;
    float hl = labG_neLen * 0.5f, hw = tmax(1.1f, labG_neLen * 0.12f);
    float ox = sinf(n.drawn) * hl, oy = -cosf(n.drawn) * hl, nx = sinf(n.th) * hl, ny = -cosf(n.th) * hl;
    float ex = force ? fabsf(nx) : tmax(fabsf(ox), fabsf(nx)), ey = force ? fabsf(ny) : tmax(fabsf(oy), fabsf(ny));
    int x0 = (int)floorf(n.cx - ex - hw - 1), x1 = (int)ceilf(n.cx + ex + hw + 1), y0 = (int)floorf(n.cy - ey - hw - 1), y1 = (int)ceilf(n.cy + ey + hw + 1);
    auto cover = [&](float px, float py, float ux, float uy, float& t) {   // diamond needle from -u to +u; t > 0 is the north half
        float L2 = ux * ux + uy * uy; t = (px * ux + py * uy) / L2; if (t < -1 || t > 1) return 0.f;
        float d = fabsf(px * uy - py * ux) / sqrtf(L2), half = hw * (1 - fabsf(t)); return lclampf(half - d + 0.6f, 0, 1);
    };
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        if (!lin(x, y)) continue;
        float px = x + 0.5f - n.cx, py = y + 0.5f - n.cy, to = 0, tn = 0;
        float co = force ? 0.f : cover(px, py, ox, oy, to), cn = cover(px, py, nx, ny, tn); bool pivot = px * px + py * py < hw * hw * 0.5f;
        if (co <= 0 && cn <= 0 && !pivot) continue;
        lset(x, y, labG_nePaper);
        if (cn > 0) { if (labG_neVar == 0) lblend(x, y, tn > 0 ? lrgb(214, 38, 38) : lrgb(24, 22, 28), cn); else lpaint(x, y, cn); }
        if (pivot && labG_neLen >= 9) lblend(x, y, labG_neVar == 0 ? lrgb(250, 240, 200) : labG_nePaper, 0.9f);
    }
    n.drawn = n.th; return (x1 - x0 + 1) * (y1 - y0 + 1);
}
static void labG_neStep(LabCtx& c) {
    if (c.step == 0) {
        labG_neOn = false; labG_Rect b = labG_box(c); if (b.w < 6 || b.h < 6) return;
        float s = tmax(5.f, c.size); labG_neLen = s * 0.86f; labG_neVar = c.variant; labG_neT0 = c.t;
        labG_nePaper = c.variant == 0 ? lrgb(246, 232, 222) : labG_opaque(c.c2);
        int nx = tmax(1, (int)(b.w / s)), ny = tmax(1, (int)(b.h / s)); float ox = b.x0 + (b.w - nx * s) * 0.5f, oy = b.y0 + (b.h - ny * s) * 0.5f;
        float range = 3.1415927f * (0.15f + 0.7f * c.str);
        lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) { lset(x, y, labG_nePaper); });
        labG_neN.clear();
        for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
            float cx = ox + (i + 0.5f) * s, cy = oy + (j + 0.5f) * s; float tone = 0; int n = 0;
            for (int y = (int)(cy - s * 0.5f); y < (int)(cy + s * 0.5f); y++) for (int x = (int)(cx - s * 0.5f); x < (int)(cx + s * 0.5f); x++) { tone += labG_lum(lsrc(x, y)); n++; }
            tone = n ? tone / n : 0;
            labG_Needle nd; nd.cx = cx; nd.cy = cy;
            nd.target = tone * range;   // dark points north, brighter turns further clockwise (a quarter turn at the default strength)
            nd.th = (lhash(i, j, c.seed) - 0.5f) * 0.5f; nd.om = 0; nd.k = 28.f + 26.f * lhash(i, j, c.seed + 3); nd.drawn = nd.th;
            labG_neN.push_back(nd); labG_neDraw(labG_neN.back(), true);
        }
        labG_neOn = true; labG_neRR = 0; return;
    }
    if (!labG_neOn) { c.done = true; return; }
    float dt = lclampf(c.dt, 0.001f, 0.05f), age = c.t - labG_neT0;
    for (auto& n : labG_neN)
        for (int k = 0; k < 2; k++) { float h = dt * 0.5f; float acc = -n.k * (n.th - n.target) - 2.f * 0.17f * sqrtf(n.k) * n.om; n.om += acc * h; n.th += n.om * h; }
    // redraw round-robin within a pixel budget per frame, so a huge box still animates smoothly
    size_t M = labG_neN.size(); int work = 0;
    for (size_t k = 0; k < M && work < 45000; k++) { labG_Needle& n = labG_neN[(labG_neRR + k) % M]; work += labG_neDraw(n, false); labG_neRR2 = (labG_neRR + k + 1) % M; }
    labG_neRR = labG_neRR2;
    if (age > 2.6f) c.done = true;   // end() snaps every needle home
}
static void labG_neEnd(LabCtx&) {
    if (!labG_neOn) return;
    for (auto& n : labG_neN) { n.th = n.target; labG_neDraw(n, false); }
    labG_neOn = false;
}

// ================================================================ 18. Geodesic ================================================================
// drag a box: only a grid is drawn, and dark areas have mass. Every grid point is pulled down the gravity well of
// the picture (as hard as it can go without folding), so the lines crowd into the heavy parts.
static void labG_geStep(LabCtx& c) {
    labG_Rect b = labG_box(c); if (b.w < 12 || b.h < 12) return;
    const int q = 3; int gw = b.w / q + 2, gh = b.h / q + 2;
    std::vector<float> M((size_t)gw * gh);
    for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) { float l = labG_lum(lsample(b.x0 + i * q + 0.5f, b.y0 + j * q + 0.5f)); M[(size_t)j * gw + i] = (1 - l) * (1 - l); }
    float s = tmax(4.f, c.size);
    std::vector<float> P1 = M, P2 = M;
    labG_blur(P1, gw, gh, tmax(1, (int)(s * 1.8f / q)), 3); labG_blur(P2, gw, gh, tmax(2, (int)(s * 4.f / q)), 3);
    std::vector<float> P((size_t)gw * gh); float pmax = 1e-6f, pmin = 1e9f;
    for (size_t k = 0; k < P.size(); k++) { P[k] = P1[k] + 0.5f * P2[k]; pmax = tmax(pmax, P[k]); pmin = tmin(pmin, P[k]); }
    // strongest pull that keeps the grid from folding: 1 - K * (most negative curvature) stays positive
    float worst = 1e-6f;
    for (int j = 1; j < gh - 1; j++) for (int i = 1; i < gw - 1; i++) {
        const float* p = &P[(size_t)j * gw + i];
        float xx = (p[1] - 2 * p[0] + p[-1]) / (q * q), yy = (p[gw] - 2 * p[0] + p[-gw]) / (q * q), xy = (p[gw + 1] - p[gw - 1] - p[-gw + 1] + p[-gw - 1]) / (4.f * q * q);
        float m = (xx + yy) * 0.5f, d = sqrtf((xx - yy) * (xx - yy) * 0.25f + xy * xy), lo = m - d; worst = tmax(worst, -lo);
    }
    float K = (0.6f + 1.4f * c.str) / worst;
    auto disp = [&](float x, float y, float& dx, float& dy) {
        float gx = (x - b.x0) / q, gy = (y - b.y0) / q;
        dx = (labG_at(P, gw, gh, gx + 0.5f, gy) - labG_at(P, gw, gh, gx - 0.5f, gy)) / q * K;
        dy = (labG_at(P, gw, gh, gx, gy + 0.5f) - labG_at(P, gw, gh, gx, gy - 0.5f)) / q * K;
        float e = tmin(tmin(x - b.x0, b.x1 - x), tmin(y - b.y0, b.y1 - y)); float tp = labG_smooth(0, s * 2.f, e); dx *= tp; dy *= tp;
    };
    bool ink = c.variant == 1;
    lbox(b.x0, b.y0, b.x1, b.y1, [&](int x, int y) {
        if (ink) { lset(x, y, c.c2); return; }
        float pn = (labG_at(P, gw, gh, (x - b.x0 + 0.5f) / q, (y - b.y0 + 0.5f) / q) - pmin) / (pmax - pmin + 1e-6f);
        float k = 1.f - 0.75f * pn; lset(x, y, lrgb((int)(18 * k), (int)(52 * k), (int)(178 * k)));
    });
    u32 lineC = lrgb(205, 226, 255);
    auto seg = [&](float x0, float y0, float x1, float y1) {
        float ax, ay, bx, by; disp(x0, y0, ax, ay); disp(x1, y1, bx, by);
        labG_line(x0 + ax, y0 + ay, x1 + bx, y1 + by, 0.45f, b, [&](int x, int y, float a) { if (ink) lpaint(x, y, a); else lblend(x, y, lineC, 0.95f * a); });
    };
    int nx = tmax(1, (int)lroundf(b.w / s)), ny = tmax(1, (int)lroundf(b.h / s)); float sx = (b.w - 1.f) / nx, sy = (b.h - 1.f) / ny;
    const float st = 2.f;
    for (int j = 0; j <= ny; j++) { float y = b.y0 + j * sy; for (float x = (float)b.x0; x < b.x1; x += st) seg(x, y, tmin(x + st, (float)b.x1), y); }
    for (int i = 0; i <= nx; i++) { float x = b.x0 + i * sx; for (float y = (float)b.y0; y < b.y1; y += st) seg(x, y, x, tmin(y + st, (float)b.y1)); }
}

// ================================================================ 19. Pelt ================================================================
// brush: noise is combed into strands that run along the picture's edges (and, where there are no edges, the way
// you brush), keeping the colours underneath, until the picture is a pelt.
static std::vector<float> labG_peA, labG_peB, labG_peC; static int labG_peW = 0, labG_peH = 0; static float labG_peDx = 0, labG_peDy = 1;
static const int LABG_PEQ = 2;
static void labG_peBegin(LabCtx& c) {
    int gw = c.W / LABG_PEQ + 2, gh = c.H / LABG_PEQ + 2; labG_peW = gw; labG_peH = gh;
    labG_peA.assign((size_t)gw * gh, 0); labG_peB.assign((size_t)gw * gh, 0); labG_peC.assign((size_t)gw * gh, 0);
    for (int j = 0; j < gh; j++) for (int i = 0; i < gw; i++) {
        int x = i * LABG_PEQ, y = j * LABG_PEQ;
        float gx = labG_lum(lsrc(x + 1, y - 1)) + 2 * labG_lum(lsrc(x + 1, y)) + labG_lum(lsrc(x + 1, y + 1)) - labG_lum(lsrc(x - 1, y - 1)) - 2 * labG_lum(lsrc(x - 1, y)) - labG_lum(lsrc(x - 1, y + 1));
        float gy = labG_lum(lsrc(x - 1, y + 1)) + 2 * labG_lum(lsrc(x, y + 1)) + labG_lum(lsrc(x + 1, y + 1)) - labG_lum(lsrc(x - 1, y - 1)) - 2 * labG_lum(lsrc(x, y - 1)) - labG_lum(lsrc(x + 1, y - 1));
        size_t k = (size_t)j * gw + i; labG_peA[k] = gx * gx - gy * gy; labG_peB[k] = 2 * gx * gy; labG_peC[k] = gx * gx + gy * gy;
    }
    labG_blur(labG_peA, gw, gh, 3, 2); labG_blur(labG_peB, gw, gh, 3, 2); labG_blur(labG_peC, gw, gh, 3, 2);
    for (size_t k = 0; k < labG_peA.size(); k++) {   // keep the edge orientation as a doubled-angle unit vector, and how edgy it is
        float a = labG_peA[k], b = labG_peB[k], l = sqrtf(a * a + b * b);
        labG_peC[k] = labG_smooth(0.004f, 0.06f, l) * labG_smooth(0.f, 0.02f, labG_peC[k]);
        if (l > 1e-7f) { labG_peA[k] = a / l; labG_peB[k] = b / l; } else { labG_peA[k] = 1; labG_peB[k] = 0; }
    }
    labG_peDx = 0; labG_peDy = 1;
}
static inline void labG_peDir(float x, float y, float fx, float fy, float& dx, float& dy) {   // (fx, fy): the combing direction
    float gx = x / LABG_PEQ, gy = y / LABG_PEQ;
    float c2 = labG_at(labG_peA, labG_peW, labG_peH, gx, gy), s2 = labG_at(labG_peB, labG_peW, labG_peH, gx, gy), e = labG_at(labG_peC, labG_peW, labG_peH, gx, gy);
    float l = sqrtf(c2 * c2 + s2 * s2) + 1e-6f; c2 /= l; s2 /= l;
    float cx = sqrtf(tmax(0.f, (1 + c2) * 0.5f)), sy = sqrtf(tmax(0.f, (1 - c2) * 0.5f)); if (s2 < 0) sy = -sy;   // the gradient's direction (half angle)
    float tx = -sy, ty = cx;   // along the edge, not across it
    if (tx * fx + ty * fy < 0) { tx = -tx; ty = -ty; }
    dx = tx * e + fx * (1 - e); dy = ty * e + fy * (1 - e); float n = sqrtf(dx * dx + dy * dy) + 1e-6f; dx /= n; dy /= n;
}
static void labG_peStep(LabCtx& c) {
    float mx = c.x - c.px, my = c.y - c.py, ml = sqrtf(mx * mx + my * my);
    if (ml > 0.5f) { labG_peDx = labG_peDx * 0.6f + mx / ml * 0.4f; labG_peDy = labG_peDy * 0.6f + my / ml * 0.4f; float l = sqrtf(labG_peDx * labG_peDx + labG_peDy * labG_peDy) + 1e-6f; labG_peDx /= l; labG_peDy /= l; }
    bool shaggy = c.variant == 1, ink = c.variant == 2;
    int L = (int)(4 + c.str * 16) * (shaggy ? 2 : 1); float curl = shaggy ? 2.6f : 1.0f;
    u32 sd = c.seed;
    ldisc(c.x, c.y, c.r, [&](int x, int y, float d) {
        float px = x + 0.5f, py = y + 0.5f, acc = 0, ws = 0, d0x, d0y;
        float wv = (lnoise(px * 0.03f, py * 0.03f, sd) - 0.5f) * curl, ca = cosf(wv), sa = sinf(wv);
        float fx = labG_peDx * ca - labG_peDy * sa, fy = labG_peDx * sa + labG_peDy * ca;   // the combing direction, a little wavy
        labG_peDir(px, py, fx, fy, d0x, d0y);
        for (int sgn = -1; sgn <= 1; sgn += 2) {
            float qx = px, qy = py, dx = d0x * sgn, dy = d0y * sgn;
            for (int s = (sgn < 0 ? 0 : 1); s <= L; s++) {
                if (s > 0) {
                    qx += dx; qy += dy; float ex, ey; labG_peDir(qx, qy, fx, fy, ex, ey);
                    if (ex * dx + ey * dy < 0) { ex = -ex; ey = -ey; }
                    dx = ex; dy = ey;
                }
                float wt = 1.f - (float)s / (L + 1); acc += lnoise(qx * 0.85f, qy * 0.85f, sd) * wt; ws += wt;
            }
        }
        float v = acc / ws; v = lclampf((v - 0.5f) * (2.2f + sqrtf((float)L) * 0.55f) + 0.5f, 0, 1);
        float clump = lfbm(px * 0.05f, py * 0.05f, sd + 5);
        v = lclampf(v * (0.75f + 0.5f * clump), 0, 1);
        float a = ink ? 1.f : labG_smooth(1.f, 0.7f, d);
        u32 base = labG_opaque(lsample(px - d0x * L * 0.35f, py - d0y * L * 0.35f));
        if (ink) {
            float cov = lclampf((1.f - labG_lum(base)) * 1.5f * (1.15f - v) + (0.35f - v) * 0.8f, 0, 1);
            lset(x, y, c.c2); lpaint(x, y, cov);
            return;
        }
        float k = 0.38f + 1.05f * v; u32 col = labG_scale(base, k);
        if (v > 0.82f) col = lmix(col, HEX(0xFFF4E0), (v - 0.82f) * 1.6f);
        lblend(x, y, col, a);
    });
}

// ================================================================ 20. Radarism ================================================================
// click: a radar scope opens over the picture and a beam sweeps round it. The picture is only seen as echoes the beam
// lights up (in range-and-bearing blocks), glowing and then fading away behind it.
static labG_Rect labG_raB; static float labG_raT0 = 0; static bool labG_raOn = false; static int labG_raVar = 0;
static std::vector<u8> labG_raKind, labG_raLast; static float labG_raGlow[1024]; static std::vector<float> labG_raAng, labG_raEcho; static std::vector<u32> labG_raBase; static float labG_raFade[1024];
static const float LABG_RATOTAL = 6.2831853f * 1.3f, LABG_RADUR = 3.4f;
static void labG_raRender(const LabCtx& c, float S) {
    const labG_Rect& b = labG_raB; const float TAU = 6.2831853f;
    float pr = labG_raVar == 1 ? 255.f : 70.f, pg = labG_raVar == 1 ? 168.f : 255.f, pb = labG_raVar == 1 ? 40.f : 130.f;
    for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
        size_t k = (size_t)y * b.w + x; if (labG_raKind[k] != 2) continue;
        float a = labG_raAng[k], v = 0;
        if (a <= S) { float D = S - a; if (D >= TAU) D -= TAU; int qi = tmin(1023, (int)(D * (1024.f / TAU))); v = labG_raEcho[k] * labG_raFade[qi] + labG_raGlow[qi]; }
        int qv = tmin(254, (int)(v * 100.f)); if (qv == labG_raLast[k]) continue;   // only what visibly changed
        labG_raLast[k] = (u8)qv; int px = b.x0 + x, py = b.y0 + y;
        if (labG_raVar == 2) { lset(px, py, labG_raBase[k]); lpaint(px, py, lclampf(v, 0, 1)); }
        else { u32 bs = labG_raBase[k]; float o = v > 1 ? (v - 1) * 120 : 0; lset(px, py, labG_add(bs, pr * v + o, pg * v + o, pb * v + o)); }
    }
    (void)c;
}
static void labG_raStep(LabCtx& c) {
    const float TAU = 6.2831853f;
    if (c.step == 0) {
        labG_raOn = false; float R = tmax(10.f, c.r); labG_raVar = c.variant; labG_raT0 = c.t;
        float Rb = R + tmax(3.f, R * 0.05f);
        labG_Rect b; b.x0 = tmax(0, (int)floorf(c.x - Rb - 1)); b.y0 = tmax(0, (int)floorf(c.y - Rb - 1)); b.x1 = tmin(c.W - 1, (int)ceilf(c.x + Rb + 1)); b.y1 = tmin(c.H - 1, (int)ceilf(c.y + Rb + 1));
        b.w = b.x1 - b.x0 + 1; b.h = b.y1 - b.y0 + 1; if (b.w < 4 || b.h < 4) return;
        labG_raB = b;
        size_t N = (size_t)b.w * b.h; labG_raKind.assign(N, 0); labG_raLast.assign(N, 255); labG_raAng.assign(N, 0); labG_raEcho.assign(N, 0); labG_raBase.assign(N, 0);
        float B0 = -1.5707963f + lhash(1, 2, c.seed) * 0.5f;   // the beam starts near twelve o'clock
        float dr = tmax(2.f, R / 48.f), dA = TAU / tmax(90.f, tmin(360.f, R * 2.2f));
        bool ink = labG_raVar == 2; u32 bgc = ink ? labG_opaque(c.c2) : labG_raVar == 1 ? lrgb(18, 10, 2) : lrgb(3, 16, 9);
        u32 gridc = ink ? lmix(labG_opaque(c.c2), labG_opaque(c.c1), 0.25f) : labG_raVar == 1 ? lrgb(70, 42, 8) : lrgb(14, 62, 34);
        // strength: how faint a return still shows (a share of the scope's own brightness range, so dark pictures echo too)
        float hist[64] = { 0 }; int hn = 0;
        for (int k = 0; k < 4000; k++) { float rr = R * sqrtf(lrand()), aa = lrand() * TAU; hist[tmin(63, (int)(labG_lum(lsrc((int)(c.x + cosf(aa) * rr), (int)(c.y + sinf(aa) * rr))) * 64))]++; hn++; }
        float want = hn * (0.75f - 0.45f * c.str), cum = 0, th = 0.5f;
        for (int i = 0; i < 64; i++) { cum += hist[i]; if (cum >= want) { th = i / 64.f; break; } }
        th = lclampf(th - 0.08f, 0.05f, 0.85f);
        for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) {
            size_t k = (size_t)y * b.w + x; float dx = b.x0 + x + 0.5f - c.x, dy = b.y0 + y + 0.5f - c.y, rho = sqrtf(dx * dx + dy * dy);
            if (rho > Rb) continue;
            if (rho > R) {   // the bezel, with bearing ticks
                float a = atan2f(dy, dx); float deg = (a + 3.1415927f) / TAU * 360.f; bool tk = fmodf(deg + 0.6f, 10.f) < 1.2f && rho < R + (Rb - R) * 0.7f;
                lset(b.x0 + x, b.y0 + y, ink ? (tk ? labG_opaque(c.c2) : labG_opaque(c.c1)) : tk ? lrgb(150, 160, 150) : lrgb(34, 38, 36)); continue;
            }
            labG_raKind[k] = 2;
            float a = atan2f(dy, dx) - B0; while (a < 0) a += TAU; while (a >= TAU) a -= TAU;
            labG_raAng[k] = a;
            // the return of the range/bearing block this pixel is in
            float rb = (floorf(rho / dr) + 0.5f) * dr, ab = (floorf(a / dA) + 0.5f) * dA + B0;
            float l = labG_lum(lsrc((int)(c.x + cosf(ab) * rb), (int)(c.y + sinf(ab) * rb)));
            float e = labG_smooth(th, th + 0.3f, l) * 0.95f;
            e += 0.35f * powf(lhash((int)(rho / dr), (int)(a / dA), c.seed), 9.f);           // speckle
            e += 0.5f * powf(lhash((int)(rho / dr), (int)(a / dA), c.seed + 1), 3.f) * expf(-rho / (R * 0.08f));   // ground clutter
            labG_raEcho[k] = e;
            bool ring = fabsf(fmodf(rho + R / 8.f, R / 4.f) - R / 8.f) < 0.55f || rho > R - 1.2f, cross = fabsf(dx) < 0.5f || fabsf(dy) < 0.5f;
            labG_raBase[k] = ring || cross ? gridc : bgc;
        }
        for (int i = 0; i < 1024; i++) { float D = (i + 0.5f) / 1024.f * TAU; labG_raFade[i] = 0.14f + 0.86f * expf(-D / 1.7f); labG_raGlow[i] = (D < 0.35f ? expf(-D / 0.09f) * 0.42f : 0.f) + (D < 0.025f ? 0.7f : 0.f); }
        labG_raRender(c, 0); labG_raOn = true; return;
    }
    if (!labG_raOn) { c.done = true; return; }
    float S = tmin(LABG_RATOTAL, (c.t - labG_raT0) / LABG_RADUR * LABG_RATOTAL);
    labG_raRender(c, S);
    if (S >= LABG_RATOTAL) { labG_raOn = false; c.done = true; }
}
static void labG_raEnd(LabCtx& c) { if (labG_raOn) { labG_raRender(c, LABG_RATOTAL); labG_raOn = false; } }

// ================================================================ the table ================================================================
static const LabTool LAB_TOOLS_G[] = {
    { "Scintillism", "Hold over the picture: it goes dark and single photons land at random, kept more often where it was bright. Hold longer for a longer exposure; strength sets the light.",
      "f1,1,14,14,k p3,3,w p11,2,w p12,4,w p10,3,y p13,2,w p9,5,w p12,6,w p6,4,g p13,9,w p4,10,g p8,8,w p11,11,g p2,7,g p7,12,g p11,8,w p13,5,y r1,1,14,14,g",
      LK_HOLD, 0, labG_scBegin, labG_scStep, nullptr, "Silver|Colour|Your Paint", 60 },
    { "Spectrography", "Drag a box: the picture becomes its own spectrogram (frequency bands, harmonics and all), recorded left to right by a playhead. Size sets the band height, strength the contrast.",
      "f1,1,14,14,k l3,12,12,12,m l2,10,13,10,R l4,8,11,8,r l5,6,10,6,o l6,4,9,4,y l7,3,8,3,w l1,1,1,14,g l1,14,14,14,g l11,2,11,13,e",
      LK_BOX, 3, nullptr, labG_spStep, labG_spEnd, "Magma|Green|Your Paint", 4 },
    { "Anamorph", "Drag a box: the picture is wrapped mirror-backwards round a ring, and a chrome cylinder in the middle reflects it the right way again. Strength sets the cylinder size.",
      "O8,8,7,s o8,8,7,k o8,8,5,o t8,9,5,15,11,15,w O8,8,3,G o8,8,3,k p7,6,w p7,7,w l8,9,5,15,k l8,9,11,15,k",
      LK_BOX, 0, nullptr, labG_anStep, nullptr, "Ring|Horseshoe|Fan", 0 },
    { "Cymatism", "Drag a box: it becomes a ringing plate strewn with sand. Bright parts ring at a higher pitch (more, closer lines), and the sand dances until it rests on the still lines.",
      "f1,1,14,14,k l2,2,13,13,y l13,2,2,13,y o8,8,4,y p3,8,Y p12,8,Y p8,3,Y p8,12,Y p5,13,Y r1,1,14,14,g",
      LK_BOX, 4, nullptr, labG_cyStep, labG_cyEnd, "Brass Plate|Your Paint|Round Plate", 0 },
    { "Drainage", "Drag a box: rain runs down the picture's brightness and off the edge; only the water channels are inked, the rivers first, then their streams. Strength sets how many streams.",
      "f1,1,14,14,w r1,1,14,14,k l8,14,8,10,n l7,14,7,10,n l8,10,4,5,b l8,10,12,4,b l5,6,2,5,b l11,5,13,7,b l4,5,4,2,b l12,4,13,2,b",
      LK_BOX, 3, nullptr, labG_drStep, labG_drEnd, "Bright Is High|Dark Is High", 0 },
    { "Xorism", "Brush over the picture: a grid cell lights only if its tone beats its column XOR its row, so it shows through a Sierpinski lattice. Strength sets the cell size.",
      "f1,1,14,14,k f1,1,2,2,y f3,3,2,2,y f5,1,2,2,y f1,5,2,2,y f7,3,2,2,y f9,1,2,2,y f1,9,2,2,y f3,7,2,2,y f5,5,2,2,c f9,5,2,2,y f5,9,2,2,y f11,3,2,2,y f3,11,2,2,y f13,1,2,2,y f1,13,2,2,y f7,7,2,2,c",
      LK_BRUSH, 0, nullptr, labG_xoStep, nullptr, "Gold|Colour|Your Paint", 40 },
    { "Needlefield", "Drag a box: it fills with identical compass needles and only their angle shows the tone. They swing and settle. Size sets the spacing, strength how far they can turn.",
      "f1,1,14,14,s l2,5,5,2,r l3,6,6,3,k l8,2,8,5,r l8,5,8,7,k l11,6,14,3,k l12,4,14,3,r l3,10,3,13,k l3,9,3,10,r l7,12,10,9,r l6,13,7,12,k l11,10,14,13,k l11,10,12,11,r r1,1,14,14,k",
      LK_BOX, 3.2f, nullptr, labG_neStep, labG_neEnd, "Compass|Your Paint", 10 },
    { "Geodesic", "Drag a box: only a grid is drawn, pulled toward dark areas as if they had mass. Size sets the grid spacing, strength the pull.",
      "f1,1,14,14,b r1,1,14,14,k Q2,4,5,4,7,6,9,6,11,4,14,4,c Q2,11,5,11,7,9,9,9,11,11,14,11,c Q4,2,4,5,6,7,6,9,4,11,4,14,c Q11,2,11,5,9,7,9,9,11,11,11,14,c O8,8,1,n",
      LK_BOX, 0, nullptr, labG_geStep, nullptr, "Blueprint|Your Paint", 10 },
    { "Pelt", "Brush over the picture to comb noise into fur that runs along its edges (and your stroke where there are none). Strength sets the hair length.",
      "f1,1,14,14,B Q2,14,3,9,5,5,k Q5,14,6,9,8,4,s Q8,14,9,10,11,6,o Q11,14,12,10,14,7,s Q3,12,4,7,7,2,Y Q9,13,10,8,13,3,Y Q13,13,14,9,15,6,k",
      LK_BRUSH, 0, labG_peBegin, labG_peStep, nullptr, "Natural|Shaggy|Your Paint", 36 },
    { "Radarism", "Click: a radar scope opens and a beam sweeps round, showing the picture only as echoes that glow and fade behind it. Size sets the scope, strength how faint an echo shows.",
      "O8,8,7,k O8,8,6,E o8,8,3,e l8,2,8,14,E l2,8,14,8,E t8,8,13,3,14,6,e l8,8,13,3,w p5,10,y p10,11,e p4,5,e",
      LK_CLICK, 3.6f, nullptr, labG_raStep, labG_raEnd, "Green|Amber|Your Paint", 160 },
};

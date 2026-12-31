// marlburek.h - a pack of Marlburek Red. A real box in 3D (55 x 76 x 22 mm) with cigarettes in it, turned into dots: PACKS designs of the front,
// tex() says which color is at (u, v), in millimeters from the upper left. Included by jugo_dos.h
#pragma once

namespace jugo {
static const int PACKS = 10; static int packPick = 3;      // the one in the game
static bool coarse = false;                                 // drawn very small: thicker lines, no paper, fewer cigarettes
static const float PW = 55, PH = 76, PD = 22;
static const u32 R0 = 0x8C0810, R1 = 0xDC1418, R2 = 0xF84030, G0 = 0x7C3C10, G1 = 0xC87420, G2 = 0xF0AC40, G3 = 0xFFE090, CARD = 0xFFFCF4, SOOT = 0x141014;

// words in a stretched book face, drawn once by Windows and then looked up
struct Word { std::vector<u8> on; int w = 0, h = 0; };
static Word setWord(const wchar_t* s, bool slim) {
    const int W = 1400, H = 260; BITMAPINFO bi = {}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = W; bi.bmiHeader.biHeight = -H; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32; void* bits = nullptr; HDC dc = CreateCompatibleDC(nullptr); HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0); Word o; if (!bm) { DeleteDC(dc); return o; } HGDIOBJ b0 = SelectObject(dc, bm);
    HFONT f = CreateFontW(-190, 0, 0, 0, slim ? FW_NORMAL : FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, 0, L"Times New Roman"); HGDIOBJ f0 = SelectObject(dc, f); SetTextColor(dc, 0xFFFFFF); SetBkColor(dc, 0); RECT r = { 20, 10, W, H }; DrawTextW(dc, s, -1, &r, DT_SINGLELINE | DT_NOPREFIX); GdiFlush(); const u32* p = (const u32*)bits; int x0 = W, x1 = 0, y0 = H, y1 = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if ((p[y * W + x] & 255) > 127) x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y); if (x1 > x0) { o.w = x1 - x0 + 1; o.h = y1 - y0 + 1; o.on.resize((size_t)o.w * o.h); for (int y = 0; y < o.h; y++) for (int x = 0; x < o.w; x++) o.on[(size_t)y * o.w + x] = (p[(y + y0) * W + x + x0] & 255) > 127; } SelectObject(dc, f0); SelectObject(dc, b0); DeleteObject(f); DeleteObject(bm); DeleteDC(dc); return o;
}
static bool inWord(const Word& w, float u, float v, float x, float y, float wide, float high) { if (!w.w || u < x || v < y || u >= x + wide || v >= y + high) return false; return w.on[(size_t)((v - y) / high * w.h) * w.w + (size_t)((u - x) / wide * w.w)] != 0; }

// ------------------------------------------------------------------ pastry
static u32 rolled(float u, float v, float cx, float cy, float pitch, const u32 (&c)[4], bool* gap = nullptr) {      // dough rolled up into a snail
    const float seam = coarse ? .27f : .13f, x = u - cx, y = v - cy, r = hypotf(x, y), a = atan2f(y, x), q = r / pitch - a / TAU, t = q - floorf(q), light = -(x * .5f + y * .8f) / (r + .01f) * (t - .5f) * 1.5f + .55f - fabsf(t - .5f) * .7f + (bNoise(a * 7 + floorf(q) * 9, t * 3, 7) - .5f) * .35f; if (gap) *gap = t < seam; return t < seam ? c[0] : coarse ? c[2] : light > .62f ? c[3] : light > .36f ? c[2] : c[1];
}
static u32 leaves(float along, float t) { const float w = t * 4 + .35f * sinf(along * .55f) + .5f * bNoise(along * .35f, 3, 9); const float k = w - floorf(w); return k < .26f ? G0 : k < .55f ? G1 : k < .82f ? G2 : G3; }      // the layers, seen from the side
static const u32 GOLDEN[4] = { G0, G1, G2, G3 }, REDDISH[4] = { R0, 0xC41014, R1, R2 };
static float roofAt(float u, float eave = 42, float rise = 20) { return eave - (1 - fabsf(u - 27.5f) / 27.5f) * rise; }

// ------------------------------------------------------------------ the ten fronts
static u32 tex(int d, float u, float v) {
    const float m = u - 27.5f, am = fabsf(m), line = roofAt(u), under = (v - line) * .81f;       // under: how far below the slope of the roof
    switch (d) {
    case 0: {                                               // a red burek fills the top, and the slice that is missing is the white peak
        if (under > 4.2f) return CARD; if (under > 0) return leaves(m * 1.3f, under / 4.2f); if (under > -.8f) return G3; const float a = atan2f(v - 22, m), s = fabsf(sinf(a * 2)) * hypotf(m, v - 22); if (s < .55f && v < 30) return R0; return rolled(u, v, 27.5f, 22, 6.2f, REDDISH); }
    case 1: {                                               // the peak is a slice, on its way up
        const float y = v - 13, half = y * .62f; if (y > 0 && am < half && v < 41) { const float e = half - am; if (e < 1) return G0; const float n = fog(u * .35f, v * .35f, 5, 3); return y < 4 ? G1 : n > .60f ? G1 : n < .40f ? G3 : G2; } if (v >= 41 && v < 47 && am < 17.4f) return v < 41.8f ? G3 : leaves(m, (v - 41) / 6); if (v >= 47 && v < 48 && am < 17.4f) return G0; return v < roofAt(u, 46, 38) ? R1 : CARD; }
    case 2: { if (under < 0) return under > -1 ? R0 : R1; if (under < 11) { const float w = under + .9f * sinf(u * .42f) * sat(under / 3); return leaves(u, w / 11 * 1.35f); } return CARD; }      // the eaves are filo
    case 3: { if (under > 0) return under < 1.3f ? G1 : CARD; bool gap = false; static const u32 C[4] = { G2, 0xB80C10, R1, R2 }; return rolled(u, v, 27.5f, coarse ? 12.f : 11.f, coarse ? 9.5f : 7.4f, C, &gap); }                 // the whole roof is one snail, with gold in the joint
    case 4: {                                               // home. Tiles, a chimney, and the window is round for a reason
        const float top = 9 + am * 1.12f, in = v - top; const float sx = u - 42 - 1.8f * sinf(v * .7f); if (v < 12 && fabsf(sx) < 1.1f && v > 1) return 0xB8B0C0; if (v >= 12 && in < 0 && u > 38.5f && u < 45.5f) return v < 14 ? R0 : ((int)(v / 2.4f) + (int)(u / 3.5f)) & 1 ? 0xA83020 : 0xC84830; if (in < 0 || v > 42) return v > 42 && v < 43.2f ? R0 : CARD; const float r = hypotf(m, v - 29.5f); if (r < 9) return r > 7.7f ? CARD : rolled(u, v, 27.5f, 29.5f, 2.7f, GOLDEN); if (in < 2.6f) return in < .6f ? R0 : R2; const int row = (int)(v / 4.4f); const float tx = fmodf(u + (row & 1) * 2.75f + 55, 5.5f) - 2.75f, ty = v - row * 4.4f, e = ty - sqrtf(std::max(0.f, 7.6f - tx * tx)) * 1.45f; return fabsf(e) < .55f ? R0 : tx < -1 && ty < 2.4f ? R2 : R1; }
    case 5: {                                               // it rises over the valley like every morning
        const float r = hypotf(m, v - 40); if (v < 40 && r < 16) return r > 15 ? G0 : rolled(u, v, 27.5f, 40, 4.6f, GOLDEN); if (v > 40) return v < 41.2f ? G0 : CARD; if (r < 18) return G3; const float a = atan2f(40 - v, m) / PI_ * 15; return ((int)floorf(a + .5f)) & 1 ? R1 : 0xFF6040; }
    case 6: {                                               // a burek with ajvar running off it
        if (v < 17 + 1.5f * sinf(u * .5f)) return rolled(u, v, 27.5f, -4, 6.6f, GOLDEN); static const float LEN[] = { 36, 45, 33, 42, 47, 35, 43 }, FAT[] = { 2.6f, 3, 2.3f, 2.7f, 3.2f, 2.4f, 2.8f }; float in = -99; int near_ = 0; for (int k = 0; k < 7; k++) { const float x = u - 3.9f - k * 7.86f, e = v < LEN[k] - FAT[k] ? FAT[k] - fabsf(x) + 2.6f * expf(-(std::max(0.f, v - 27)) * .55f) : FAT[k] - hypotf(x, v - LEN[k] + FAT[k]); if (e > in) in = e, near_ = k; } if (v < 27) in = 9;
        if (in < 0) return CARD; const float x = u - 3.9f - near_ * 7.86f; return in < .7f ? R0 : v > 22 && v < LEN[near_] - 3 && x > -1.7f && x < -.7f ? 0xFFA088 : R1; }
    case 7: {                                               // somebody could not wait
        static const float B[][3] = { { 27.5f, 45, 12 }, { 15, 48, 8.5f }, { 40, 48, 8.5f }, { 21, 38, 7 }, { 34.5f, 38, 7 } }; float e = 99; for (auto& b : B) e = std::min(e, hypotf(u - b[0], v - b[1]) - b[2]); static const float C[][3] = { { 24, 43, 1.3f }, { 31, 39, 1 }, { 28, 47.5f, 1.1f }, { 36, 46, 1.4f }, { 17, 47, 1 } }; for (auto& q : C) if (hypotf(u - q[0], v - q[1]) < q[2]) return G2; if (e < 0 || v > 44) return CARD; if (e < 5) return e < .6f ? G3 : leaves(atan2f(v - 45, m) * 14, (e - .6f) / 4.4f); if (v > 42.5f) return R0; return R1; }
    case 8: {                                               // by appointment to nobody
        const float l = roofAt(u, 44, 12); if (v > l) return v < l + 1.2f ? G1 : CARD; const float r = hypotf(m, v - 20); if (r < 8.6f) return r > 7.7f ? G0 : rolled(u, v, 27.5f, 20, 3.4f, GOLDEN);
        if (v > 2 && v < 10 && am < 7.5f) { if (v > 8) return G3; const float tip = fabsf(fmodf(m + 7.5f, 5) - 2.5f), high = fabsf(m) < 2.5f ? 2.f : 3.4f; if (v > high + tip * 1.7f) return G2; }      // three points, one is taller
        const float a = atan2f(v - 20, am); if (a > -.75f && a < 1.35f && r > 10.2f && r < 16.4f) { const float q = (a + .75f) / .30f, t = q - floorf(q), mid = 13.2f, out = (r - mid) / 3.2f, lean = t - .30f - fabsf(out) * .45f; if (fabsf(r - mid) < .55f) return G1; if (fabsf(lean) < .24f * (1.05f - fabsf(out) * .75f)) return out > 0 ? G3 : G2; } return R1; }      // and a wreath of wheat
    default: {                                              // grandmother's carpet
        const float edge = 40 - 2.6f * floorf((1 - fabsf(fmodf(am + 4.6f, 18.4f) - 9.2f) / 9.2f) * 4.99f); if (v > edge + 5) return CARD; if (v > edge + 2.6f) return SOOT; if (v > edge) return G2; const float x = fmodf(u + 50.4f, 18.4f) - 9.2f - 0.f, y = v - 15.5f, k = fabsf(m - roundf(m / 18.4f) * 18.4f) + fabsf(y) * .92f; (void)x; if (v < 2.6f) return ((int)(u / 2.3f)) & 1 ? G2 : SOOT; if (k < 6.2f) return rolled(m - roundf(m / 18.4f) * 18.4f, y, 0, 0, 2.7f, GOLDEN); if (k < 7.6f) return CARD; if (k < 9.2f) return SOOT; if (k > 11.6f && k < 13.2f) return G2; return R1; }
    }
}

// ------------------------------------------------------------------ the box
struct V3d { float x, y, z; };
struct Pack {
    Pic& p; int d; float X, Y, s, cy, sy, cp, sp; bool small_; int W, H, x0, y0; struct Dot { float z = 1e9f, light = 1; u32 c = 0; int id = 0; }; std::vector<Dot> b;
    static const int SS = 3;
    Pack(Pic& to, int design, float midX, float ground, float scale, float yaw, float pitch, bool tinyOne) : p(to), d(design), X(midX), Y(ground), s(scale), cy(cosf(yaw)), sy(sinf(yaw)), cp(cosf(pitch)), sp(sinf(pitch)), small_(tinyOne) { W = (int)(scale * 90) + 8; H = (int)(scale * 120) + 8; x0 = (int)midX - W / 2; y0 = (int)ground - H + (int)(scale * 12) + 4; b.resize((size_t)W * SS * H * SS); }
    V3d see(V3d a) const { const float x = a.x * cy - a.z * sy, z = a.x * sy + a.z * cy, y = a.y * cp - z * sp, q = z * cp + a.y * sp, k = 420 / (420 - q); return { X + x * k * s, Y - y * k * s, 420 - q }; }
    // f(u, v, light): the color. The corners go around: (0,0) (1,0) (1,1) (0,1)
    template <class F> void quad(V3d a, V3d e, V3d f0, V3d g, int id, F col) {
        const V3d q[4] = { see(a), see(e), see(f0), see(g) }; static const float U[4] = { 0, 1, 1, 0 }, V[4] = { 0, 0, 1, 1 }; for (int t = 0; t < 2; t++) { const int i0 = 0, i1 = t + 1, i2 = t + 2; const V3d &A = q[i0], &B = q[i1], &C = q[i2]; const float den = (B.x - A.x) * (C.y - A.y) - (C.x - A.x) * (B.y - A.y); if (fabsf(den) < 1e-5f) continue;
            const int ax = std::max(0, (int)((std::min({ A.x, B.x, C.x }) - x0) * SS)), bx = std::min(W * SS - 1, (int)((std::max({ A.x, B.x, C.x }) - x0) * SS) + 1), ay = std::max(0, (int)((std::min({ A.y, B.y, C.y }) - y0) * SS)), by = std::min(H * SS - 1, (int)((std::max({ A.y, B.y, C.y }) - y0) * SS) + 1);
            for (int y = ay; y <= by; y++) for (int x = ax; x <= bx; x++) { const float px = x0 + (x + .5f) / SS, py = y0 + (y + .5f) / SS, w1 = ((px - A.x) * (C.y - A.y) - (C.x - A.x) * (py - A.y)) / den, w2 = ((B.x - A.x) * (py - A.y) - (px - A.x) * (B.y - A.y)) / den, w0 = 1 - w1 - w2; if (w0 < -1e-4f || w1 < -1e-4f || w2 < -1e-4f) continue; const float iz = w0 / A.z + w1 / B.z + w2 / C.z, z = 1 / iz; Dot& o = b[(size_t)y * W * SS + x]; if (z >= o.z) continue; const float u = (w0 * U[i0] / A.z + w1 * U[i1] / B.z + w2 * U[i2] / C.z) * z, v = (w0 * V[i0] / A.z + w1 * V[i1] / B.z + w2 * V[i2] / C.z) * z; float l = 1; const u32 c = col(sat(u), sat(v), l); o = { z, l, c, id }; } }
    }
    void cigarette(float x, float z, float top, int id) {
        const float r = small_ ? 5.2f : 3.7f, low = PH - 3; const int N = 14; for (int i = 0; i < N; i++) { const float a = i * TAU / N, e = (i + 1) * TAU / N; quad({ x + cosf(a) * r, top, z + sinf(a) * r }, { x + cosf(e) * r, top, z + sinf(e) * r }, { x + cosf(e) * r, low, z + sinf(e) * r }, { x + cosf(a) * r, low, z + sinf(a) * r }, id, [&](float u, float v, float& l) { const float t = a + u * TAU / N, sx = cosf(t) * cy - sinf(t) * sy; l = .98f - .34f * sx - .24f * sat(sx * 2 - .8f); const float mm = v * (top - low); return mm < 11 ? (bNoise(t * 5, mm * .9f, 3) > .74f ? 0xFFD890u : 0xF0A040u) : mm < 12.2f ? 0xC89020u : 0xF8F8F8u; }); quad({ x, top, z }, { x + cosf(a) * r, top, z + sinf(a) * r }, { x + cosf(e) * r, top, z + sinf(e) * r }, { x, top, z }, id + 20, [&](float u, float, float& l) { l = 1.05f; return u > .85f ? 0xE8A050u : bNoise(a * 3, u * 5, 4) > .6f ? 0xF0D8A8u : 0xFFF0D0u; }); }
    }
    void draw() {
        static const Word name = setWord(L"Marlburek", false), red = setWord(L"RED", false); const float w = PW / 2, z = PD / 2; const int design = d; const bool big = !small_;
        // paper is never quite flat: it bulges, and there are folds near the top and the bottom
        coarse = small_; auto paper = [](float u, float v, float wide) { if (coarse) return .05f * cosf(u / wide * PI_); const float fold = (fog(u * .16f + v * .05f, v * .10f, 61, 3) - .5f) * .34f, ends = (v < 5 || v > PH - 4) ? (bNoise(u * .8f, v * .2f, 62) - .5f) * .30f : 0; return fold + ends + .10f * cosf(u / wide * PI_); };
        quad({ -w, PH, z }, { w, PH, z }, { w, 0, z }, { -w, 0, z }, 1, [&](float a, float e, float& l) { const float u = a * PW, v = e * PH; l = 1.0f + paper(u, v, PW) - (v > PH - 8 ? .010f * (v - PH + 8) : 0); const float g = u + v * .55f; if (u < 1.3f || v < .9f) l += .30f; else if (big && (g > 17 && g < 21) || (g > 23 && g < 24.4f)) l += .26f;      // cellophane
            if (big) { if (inWord(name, u, v, 3.5f, 50, 48, 13.5f)) return SOOT; if (inWord(red, u, v, 17.5f, 66, 20, 7)) return R1; } return tex(design, u, v); });
        quad({ w, PH, z }, { w, PH, -z }, { w, 0, -z }, { w, 0, z }, 2, [&](float a, float e, float& l) { const float u = a * PD, v = e * PH; l = .60f + paper(u + 60, v, PD) * .55f - .10f * a; if (fabsf(u - 11 - (v < 10 ? (10 - v) * .6f : v > PH - 10 ? (v - PH + 10) * .6f : 99)) < .5f || fabsf(u - 11 + (v < 10 ? (10 - v) * .6f : v > PH - 10 ? (v - PH + 10) * .6f : 99)) < .5f) l -= .18f; if (u < .8f) l += .16f;      // folded like a present
            if (big && v > 49 && v < 64 && u > 4 && u < 18 && fmodf(v, 3) < 1.2f && bNoise(u * 1.4f, floorf(v / 3) * 5, 8) > .30f) return 0x504858u; return tex(design, PW - u, v); });
        quad({ -w, PH, -z }, { w, PH, -z }, { w, PH, z }, { -w, PH, z }, 3, [&](float a, float e, float& l) { const float u = a * PW, v = e * PD, hole = std::max(fabsf(u - 14.5f) - 14.5f, fabsf(v - 11) - 9.5f) + 2.2f * (bNoise(u * .5f, v * .5f, 12) - .3f); if (hole < 0) { l = .8f; return 0x2C2018u; } l = 1.02f + (bNoise(u * .45f + v * .3f, v * .5f, 13) - .5f) * .55f; if (hole < 1.4f) { l = 1.15f; return 0xFFFFFFu; } if (u > 33 && u < 44) return u < 34 || u > 43 ? 0x2850A0u : fmodf(v + u, 4) < 1.4f ? 0x5080D0u : 0xE8F0FFu; return 0xC8CCD8u; });
        if (small_) { cigarette(-20, 1, PH + 18, 4); cigarette(-7, 1, PH + 10, 5); } else { cigarette(-19.5f, 4, PH + 15, 4); cigarette(-11.5f, 4, PH + 7, 5); cigarette(-19.5f, -4.2f, PH + 5, 6); cigarette(-11.5f, -4.2f, PH + 10, 7); cigarette(-3.6f, -4.2f, PH + 3, 8); cigarette(-3.8f, 4, PH + 2.5f, 9); }
        // 3 x 3 samples make a dot: the part most of them hit, and its most common color
        std::vector<int> id((size_t)W * H, 0); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            const Dot* o[SS * SS]; int n = 0; for (int j = 0; j < SS; j++) for (int i = 0; i < SS; i++) o[n++] = &b[(size_t)(y * SS + j) * W * SS + x * SS + i]; int best = 0, many = 0; for (int i = 0; i < n; i++) { int k = 0; for (int j = 0; j < n; j++) k += o[j]->id == o[i]->id; if (k > many) many = k, best = o[i]->id; } id[(size_t)y * W + x] = best; if (!best) continue;
            u32 c = 0; many = 0; float l = 0; int q = 0; for (int i = 0; i < n; i++) if (o[i]->id == best) { int k = 0; for (int j = 0; j < n; j++) k += o[j]->id == best && o[j]->c == o[i]->c; if (k > many) many = k, c = o[i]->c; l += o[i]->light; q++; } l = floorf(l / q * 8 + Canvas::bayer(x + x0, y + y0)) / 8; const C3 a = rgb(c); dotAt(p, x + x0, y + y0, l <= 1 ? mix(rgb(0x100418), a, l) : mix(a, rgb(0xFFFFFF), sat((l - 1) * 1.6f))); }
        auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= W || y >= H ? 0 : id[(size_t)y * W + x]; }; auto cig = [](int i) { return i >= 4 ? (i - 4) % 20 + 1 : 0; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { const int i = at(x, y); bool ink = false; for (int k = 0; k < 4; k++) { const int j = at(x + (k == 0) - (k == 1), y + (k == 2) - (k == 3)); if (!i && j) ink = true; if (i && j && k % 2 == 0 && cig(i) != cig(j)) ink = true; } if (ink) dotAt(p, x + x0, y + y0, INK); }
        if (small_) { Pic t(22, 6, 1), r(22, 6, 1); tiny(t, 0, 0, "MARL", SOOT); tiny(r, 0, 0, "BUREK", SOOT); auto place = [&](const Pic& f, int wide, float v) { const V3d A = see({ -w, PH - v, z }), B = see({ w, PH - v, z }); const int left = (int)((A.x + B.x - wide) / 2 + .5f); for (int x = 0; x < wide; x++) { const int whole = &f == &t ? (x < 6 ? 2 : 7 + (x - 6) / 4 * 4) : 1 + x / 4 * 4, y = (int)(A.y + (B.y - A.y) * (left + whole + .5f - A.x) / (B.x - A.x)); for (int j = 0; j < 5; j++) if (f.a[(size_t)j * f.w + x] > .5f) dotAt(p, left + x, y + j, f.c[(size_t)j * f.w + x]); } }; place(t, 17, 46.5f); place(r, 19, 60); }
    }
};
static void marlburek(Pic& p, int x, int y, int design = packPick) { Pack(p, design, x + 15.f, y - 2.f, .48f, .42f, .40f, true).draw(); }
static Pic packSheet() {
    const int W = 176, H = 200; Pic p(W * 5, H * 2, 1); p.dos = true; for (int i = 0; i < PACKS; i++) { const int X = i % 5 * W, Y = i / 5 * H; box(p, X, Y, W, H, (i % 5 + i / 5) & 1 ? 0x4C7C94 : 0x5890A8);
        for (int k = 0; k < 2; k++) { const float cx = X + (k ? 144.f : 59.f), gy = Y + 187.f, r = k ? 25.f : 50.f; p.each(Oval(cx + 4, gy + 1, r, k ? 3.5f : 6), 0, [&](size_t j, float, float, const Hit& t) { if (t.d < 0) p.c[j] = mix(p.c[j], rgb(0x101828), .45f); }); } Pack(p, i, X + 55.f, Y + 183.f, 1.62f, .52f, .44f, false).draw(); marlburek(p, X + 119, Y + 188, i);
        static const char* const D[] = { "010110010010111", "110001010100111", "110001010001110", "101101111001001", "111100110001110", "011100111101111", "111001010010010", "111101111101111", "111101111001110", "111101101101111" }; auto digit = [&](int n, int x) { for (int j = 0; j < 15; j++) if (D[n][j] == '1') box(p, x + j % 3 * 3, Y + 7 + j / 3 * 3, 3, 3, 0xFFF0C0); }; if (i == 9) digit(0, X + 120), digit(9, X + 132); else digit(i, X + 132); } return p;
}
}

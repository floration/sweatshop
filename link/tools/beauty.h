#pragma once
// THE BEAUTY PASS: paints a map over, as one picture, without touching it. The rooms' tiles say what is where (sand, grass,
// water, cliff, tree...) and every thing is drawn anew, one at a time, so no two are the same and nothing stops at the edge
// of a tile or of a room. Collision, objects and the tiles themselves stay as they are; src\beauty.h shows the picture in
// place of each cell that is still what it was when this was painted. At most 4 colors in every 8x8, like everything else.
#ifdef _MSC_VER
#define BAKE_NOINLINE __declspec(noinline)
#else
#define BAKE_NOINLINE __attribute__((noinline))
#endif
static const int BF = 8;  // frames of moving water
struct Painter {
    int X0 = 0, Y0 = 0, W = 0, H = 0; std::vector<const Room*> rs; Img G[BF], O, B, C;   // ground by frame, things on it, bushes, cut bushes
    u32 K = 0, G1, G2, G3 = 0x84D850, B1, B2, B3 = 0xCC9C40, S, S2 = SAND_WET, S3 = 0xFCF0B4, DEEP = 0x0058F8, LITE = SEA_LIGHT, FOAMC = FOAM, RED = 0xE85038, PINK = 0xF8A8B8, YEL = 0xF8E040;
    std::vector<u8> stone, flat, grass, blades; std::vector<float> wild;   // by pixel: cliff, the top of a cliff, grass, thick with blades; by column: how much of a jungle it is
    struct At { int s = -1, x = 0, y = 0; };

    // ---- chance and noise, always the same for the same place ----
    static u32 hs(int a, int b, int c) { u32 h = (u32)a * 374761393u + (u32)b * 668265263u + (u32)c * 2246822519u; h = (h ^ h >> 13) * 1274126177u; h = (h ^ h >> 16) * 2654435761u; return h ^ h >> 15; }
    static float rf(int a, int b, int c) { return (hs(a, b, c) & 0xFFFF) / 65536.f; }
    static float vn(float x, float y, int s) { int i = (int)floorf(x), j = (int)floorf(y); float u = x - i, v = y - j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v); float a = rf(i, j, s), b = rf(i + 1, j, s), c = rf(i, j + 1, s), d = rf(i + 1, j + 1, s); return (a + (b - a) * u) * (1 - v) + (c + (d - c) * u) * v; }
    struct Rng { u32 s; int k = 0; Rng(u32 v) : s(v) {} float f() { return rf((int)s, k++, 77); } int n(int m) { return std::min(m - 1, (int)(f() * m)); } float in(float a, float b) { return a + (b - a) * f(); } };
    bool ok(int x, int y) const { return x >= 0 && y >= 0 && x < W && y < H; }
    static u8 get(const std::vector<u8>& m, int x, int y, int w, int h) { x = std::max(0, std::min(w - 1, x)); y = std::max(0, std::min(h - 1, y)); return m[(size_t)y * w + x]; }

    // ---- what the tiles say ----
    const Room* room(int cx, int cy, size_t& k) const { for (auto r : rs) if (r->in(cx + X0 - r->x, cy + Y0 - r->y)) { k = (size_t)(cy + Y0 - r->y) * r->w + (cx + X0 - r->x); return r; } return 0; }
    At tile(int l, int cx, int cy) const { size_t k; At a; const Room* r = room(cx, cy, k); if (!r || !r->L[l][k].t) return a; int t = r->L[l][k].t; for (int s = 0; s < SHEET_N; s++) if (t >= SHEETS[s].first) a.s = s; int n = t - SHEETS[a.s].first; a.x = n % SHEETS[a.s].cols * 8; a.y = n / SHEETS[a.s].cols * 8; return a; }
    int col(int cx, int cy) const { size_t k; const Room* r = room(cx, cy, k); return r ? r->col[k] : (int)C_SOLID; }
    static bool is(const At& a, int s, int x, int y, int w, int h) { return a.s == s && a.x >= x && a.y >= y && a.x < x + w && a.y < y + h; }

    // ---- brushes ----
    void line(Img& I, float x0, float y0, float x1, float y1, u32 c) { int n = (int)std::max(1.f, std::max(fabsf(x1 - x0), fabsf(y1 - y0))); for (int i = 0; i <= n; i++) I.set((int)roundf(x0 + (x1 - x0) * i / n), (int)roundf(y0 + (y1 - y0) * i / n), c); }
    // a blade growing up from x,y, bending dx to the side, w wide at its foot
    void blade(Img& I, float x, float y, float dx, float h, int w, u32 lit, u32 dark) { for (int j = 0; j <= (int)h; j++) { float t = j / h; int xx = (int)roundf(x + dx * powf(t, 1.7f)), ww = std::max(1, (int)roundf(w * (1 - t * .8f))); for (int i = 0; i < ww; i++) I.set(xx + i, (int)y - j, i == ww - 1 && ww > 1 ? dark : lit); } }
    void tuft(Img& I, int x, int y, Rng& r, u32 a, u32 b) { int n = 2 + r.n(3); for (int i = 0; i < n; i++) { float d = (i - (n - 1) / 2.f) * r.in(1.1f, 2.1f); blade(I, x + d * .5f, (float)y, d, r.in(2, 5), 1, r.f() < .3f ? b : a, a); } }
    void flower(Img& I, int x, int y, u32 c, u32 mid) { I.set(x, y - 1, c); I.set(x - 1, y, c); I.set(x + 1, y, c); I.set(x, y + 1, c); I.set(x, y, mid); }

    // a stone about w x h round cx,cy, flat sides catching light from the upper left. moss 0..1
    void rock(Img& I, float cx, float cy, float w, float h, u32 seed, float moss) {
        Rng r(seed); int n = 6 + r.n(3); float ang[9], cut[9], t0 = r.f() * 6; for (int i = 0; i < n; i++) { ang[i] = t0 + i * 6.2832f / n + r.in(-.25f, .25f); cut[i] = r.in(.84f, 1.02f); }
        auto in = [&](float x, float y, int* side) { float dx = (x - cx) / w, dy = (y - cy) / h, m = 0; for (int i = 0; i < n; i++) { float d = (dx * cosf(ang[i]) + dy * sinf(ang[i])) / cut[i]; if (d > m) { m = d; if (side) *side = i; } } return std::max(m, sqrtf(dx * dx + dy * dy) * .97f); };
        float hx = r.in(-.25f, .05f), hy = r.in(-.35f, -.1f);   // where the faces meet
        for (int y = (int)(cy - h) - 1; y <= (int)(cy + h) + 1; y++) for (int x = (int)(cx - w) - 1; x <= (int)(cx + w) + 1; x++) {
            int s = 0; float d = in((float)x, (float)y, &s); if (d >= 1) continue; bool rim = in(x - 1.f, (float)y, 0) >= 1 || in(x + 1.f, (float)y, 0) >= 1 || in((float)x, y - 1.f, 0) >= 1 || in((float)x, y + 1.f, 0) >= 1; if (rim) { I.set(x, y, K); continue; }
            float dx = (x - cx) / w - hx, dy = (y - cy) / h - hy; int f = 0; float m = -9; for (int i = 0; i < n; i++) { float q = dx * cosf(ang[i]) + dy * sinf(ang[i]); if (q > m) { m = q; f = i; } }
            float lit = -(cosf(ang[f]) * .55f + sinf(ang[f]) * .85f) + (rf(f, (int)seed, 9) - .5f) * .35f + (vn(x * .6f, y * .6f, seed & 511) - .5f) * .7f; u32 c = m < .24f ? (lit > -.2f ? B2 : B1) : lit > .55f ? B3 : lit > 0 ? B2 : lit > -1.1f ? B1 : K; if (dy > .85f) c = c == B3 ? B2 : c == B2 ? B1 : K; I.set(x, y, c); }
        { float x = cx + r.in(-.2f, .3f) * w, y = cy - h * .3f; for (int i = 0; i < (int)(h * .7f); i++) { if (in(x, y, 0) < .85f) I.set((int)x, (int)y, K); x += r.in(-1.1f, 1.3f); y += 1; } }   // a crack
        if (moss > .15f) for (int x = (int)(cx - w); x <= (int)(cx + w); x++) { if (vn(x * .3f, seed * .1f, 31) > .25f + moss * .6f) continue; int y = (int)(cy - h) - 1; while (y < cy && in((float)x, (float)y, 0) >= 1) y++; int n2 = 1 + (int)(hs(x, seed, 8) % 3) + (moss > .6f); for (int j = 0; j < n2; j++) if (in((float)x, (float)(y + j), 0) < 1) I.set(x, y + j, j == 0 ? G3 : j == n2 - 1 ? G1 : G2); }
    }
#include "beauty_plants.h"
    // the color at x,y in frame f, d pixels from the shore (land below 0) with the water come in as far as `in`; was: what lies there.
    // Kept out of line on purpose: written out inside the loop, MSVC 19 dropped every other few rows of it
    BAKE_NOINLINE u32 sea(int x, int y, int f, float d, float in, u32 was) const {
        float e = d - in, lace = vn(x / 4.f, y / 4.f, 51);
        if (e < -1.4f) { float wet = -8.2f + (vn(x / 6.f, y / 9.f, 54) - .5f) * 3.4f; if (d <= wet) return was; return d + 3.2f > in && lace > .62f ? FOAMC : hs(x, y, 55) % 41 == 0 ? S : S2; }
        if (e < 1.2f + lace * 3.4f) return lace < .2f && e > .3f ? LITE : FOAMC;
        float nd = (vn(x / 14.f, y / 10.f, 52) - .5f) * 13 + (vn(x / 4.f, y / 2.5f, 53) - .5f) * 7; if (d > 27 + nd || (d > 23 + nd && (y + (int)(vn(x / 5.f, y / 5.f, 56) * 3)) % 3 == 0)) return DEEP;
        // a second line of foam coming in, broken up
        float roll = 13.5f - f * 7.f / BF + (vn(0, y / 12.f, 57) - .5f) * 6; return fabsf(d - roll) < .8f && vn(x / 6.f, y / 5.f, 58) > .38f && !(f > 5 && hs(x, y, 59) % 2) ? FOAMC : LITE;
    }
    int dry = 0;   // water that didn't get painted: must stay 0
    void paint(const std::vector<const Room*>& rooms) {
        rs = rooms; int x1 = -99999, y1 = -99999; X0 = Y0 = 99999; for (auto r : rs) { X0 = std::min(X0, r->x); Y0 = std::min(Y0, r->y); x1 = std::max(x1, r->x + r->w); y1 = std::max(y1, r->y + r->h); } int cw = x1 - X0, ch = y1 - Y0; W = cw * 8; H = ch * 8;
        for (auto& g : G) g.make(W, H); O.make(W, H); B.make(W, H); C.make(W, H); const Img& F = g_sheet[SH_FIELD]; G2 = F.at(116, 108); S = F.at(244, 116);
        { std::map<int, u32> d; for (int y = 160; y < 192; y++) for (int x = 128; x < 160; x++) { u32 c = F.at(x, y); if (c != G2 && lum(c) > 60) d[lum(c)] = c; } G1 = d.empty() ? 0x005800 : d.begin()->second; d.clear(); for (int y = 144; y < 160; y++) for (int x = 304; x < 320; x++) { u32 c = F.at(x, y); if (groundRank(c) == 99 && lum(c) > 60) d[lum(c)] = c; } B1 = d.begin()->second; B2 = d.rbegin()->second; }
        size_t n = (size_t)W * H; stone.assign(n, 0); flat.assign(n, 0); grass.assign(n, 0); blades.assign(n, 0); std::vector<u8> g0(n), w0(n), tall(n), wood(n); wild.assign(W, 0);
        // read the tiles
        struct Thing { int kind, x, y; }; std::vector<Thing> things; std::set<std::pair<int, int>> trees; static const int TR[5][2] = { { 160, 96 }, { 192, 96 }, { 176, 112 }, { 160, 128 }, { 192, 128 } };
        for (int cy = 0; cy < ch; cy++) for (int cx = 0; cx < cw; cx++) {
            At a = tile(0, cx, cy), b = tile(1, cx, cy); bool sandy = is(a, SH_FIELD, 80, 192, 32, 16) || is(a, SH_FIELD, 96, 176, 16, 16) || a.y >= 192 + 48, tufts = is(a, SH_FIELD, 112, 160, 16, 48); size_t k; if (!room(cx, cy, k)) continue;
            for (int i = 0; i < 64; i++) { int x = cx * 8 + i % 8, y = cy * 8 + i / 8; size_t p = (size_t)y * W + x; g0[p] = !sandy && col(cx, cy) != C_WATER && a.s == SH_FIELD && groundRank(F.at(a.x + i % 8, a.y + i / 8)) != 2; w0[p] = col(cx, cy) == C_WATER; blades[p] = tufts;
                if (is(b, SH_FIELD, 0, 96, 80, 96)) { u32 c = F.at(b.x + i % 8, b.y + i / 8); if (groundRank(c) == 0) continue; bool inside = b.x >= 16 && b.x < 64 && b.y >= 112 && b.y < 160; if (inside && (groundRank(c) == 2 || c == G1)) flat[p] = 1; else stone[p] = 1; }
                if (is(b, SH_FIELD, 160, 96, 64, 64)) wood[p] = 1; if (is(b, SH_FIELD, 304, 0, 32, 16)) tall[p] = 1; }
            if (is(b, SH_FIELD, 160, 96, 64, 64)) for (auto& t : TR) if (is(b, SH_FIELD, t[0], t[1], 32, 32)) trees.insert({ (cy - (b.y - t[1]) / 8) * 8, (cx - (b.x - t[0]) / 8) * 8 });
            static const struct { int s, x, y; } AT[5] = { { SH_FIELD, 304, 144 }, { SH_ISLE, 48, 96 }, { SH_FIELD, 160, 192 }, { SH_FIELD, 128, 160 }, { SH_FIELD, 272, 0 } }; for (int i = 0; i < 5; i++) if (b.s == AT[i].s && b.x == AT[i].x && b.y == AT[i].y) things.push_back({ i, cx * 8, cy * 8 });
            if (sandy && a.y < 240 && !(cx & 1) && !(cy & 1)) things.push_back({ 5, cx * 8, cy * 8 });
        }
        for (int x = 0; x < W; x++) { int k = 0, m = 0; for (int i = -72; i <= 72; i += 4) { int q = std::max(0, std::min(W - 1, x + i)); for (int y = 0; y < H; y += 4) { m++; k += g0[(size_t)y * W + q] && !stone[(size_t)y * W + q]; } } wild[x] = k / (float)m; }
        // grass and water with an edge of their own instead of the tiles'
        auto soft = [&](const std::vector<u8>& m, int x, int y, int r) { int k = 0, c = 0; for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) { if (i * i + j * j > r * r) continue; c++; k += get(m, x + i, y + j, W, H); } return k / (float)c; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float f = soft(g0, x, y, 6); if (f > 0 && f < 1) f += (vn(x / 11.f, y / 9.f, 1) - .5f) * .62f + (vn(x / 3.6f, y / 3.3f, 2) - .5f) * .3f; grass[(size_t)y * W + x] = f > .5f; }
        std::vector<float> dist_(n, -99); { std::vector<u8> wet(n); bool any = false; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float f = soft(w0, x, y, 7); if (f > 0 && f < 1) f += (vn(x / 9.f, y / 8.f, 3) - .5f) * .16f; wet[(size_t)y * W + x] = f > .5f; any |= f > .5f; }
          if (any) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { bool a = wet[(size_t)y * W + x] != 0; int best = 45 * 45; for (int j = -44; j <= 44; j++) for (int i = -44; i <= 44; i++) { int d = i * i + j * j; if (d < best && ok(x + i, y + j) && (wet[(size_t)(y + j) * W + x + i] != 0) != a) best = d; } dist_[(size_t)y * W + x] = a ? sqrtf((float)best) - .5f : .5f - sqrtf((float)best); } }

        // ---- things: cliffs first, then everything from the back to the front ----
        auto st = [&](int x, int y) { int i = x + (int)roundf((vn(x / 5.f, y / 5.f, 11) - .5f) * 4), j = y + (int)roundf((vn(x / 6.f, y / 5.f, 12) - .5f) * 4); return get(stone, i, j, W, H) != 0; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            if (!st(x, y)) { if (get(flat, x, y, W, H)) O.set(x, y, hs(x, y, 14) % 37 == 0 ? S2 : S); continue; }
            int foot = 0; while (foot < 34 && y + foot < H && st(x, y + foot)) foot++; bool low = y + foot >= H; int up = 0; while (up < 6 && y - up >= 0 && st(x, y - up)) up++;
            float gx = low ? 9.f : 12.f, gy = low ? 7.f : 9.f, b1 = 99, b2 = 99, bx = 0, by = 0, bs = 1; int ci = (int)floorf(x / gx), cj = (int)floorf(y / gy); u32 id = 0;
            for (int j = cj - 2; j <= cj + 2; j++) for (int i = ci - 2; i <= ci + 2; i++) { float qx = (i + .5f + (j & 1) * .5f + (rf(i, j, 15) - .5f) * .75f) * gx, qy = (j + .5f + (rf(i, j, 16) - .5f) * .7f) * gy, sz = .72f + rf(i, j, 17) * .62f, dx = (x - qx) / 1.3f, dy = y - qy, d = sqrtf(dx * dx + dy * dy) / sz; if (d < b1) { b2 = b1; b1 = d; bx = dx; by = dy; bs = sz; id = hs(i, j, 18); } else if (d < b2) b2 = d; }
            float t = (by * 1.05f + bx * .5f) / (4.6f * bs) + (vn(x * .55f, y * .55f, 19) - .5f) * .7f + (id % 7) * .05f - .1f, seam = 15 + (vn(x / 13.f, 0, 20) - .5f) * 9, jun = wild[x]; if (!low) t += foot < 5 ? .5f : fabsf(foot - seam) < 3 && foot > seam ? .55f : 0;
            u32 c = b2 - b1 < 1.15f ? K : t < -.95f ? B3 : t < .12f ? B2 : t < .85f ? B1 : K; if (!low && fabsf(foot - seam) < .8f) c = K; if (up <= 1 || foot <= 1) c = K; else if (up == 2 && c == K && low) c = B1;
            if (c == K && b2 - b1 < .5f && hs(x, y, 22) % 5 == 0) c = B1;
            // moss and hanging green, more of it the deeper into the jungle
            float m = vn(x / 10.f, y / 6.f, 23) + vn(x / 3.f, y / 3.f, 24) * .35f; if (m > 1.16f - jun * .9f && by < 0) c = c == K ? G1 : t < -.3f ? G3 : G2;
            O.set(x, y, c); }
        for (int x = 0; x < W; x++) { int y = 0; if (!st(x, 0) || hs(x, 1, 25) % 100 > 3 + wild[x] * 42) continue; int l = 6 + (int)(rf(x, 2, 26) * (10 + wild[x] * 24)); for (; y < l && O.at(x, y) != CLEAR; y++) O.set(x + (int)roundf(sinf(y * .45f + x)), y, y % 4 == 3 ? G3 : y % 4 == 1 ? G1 : G2); }
        // the feet of the trees are dark
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (soft(wood, x + (int)((vn(x / 5.f, y / 5.f, 62) - .5f) * 6), y + (int)((vn(x / 4.f, y / 7.f, 63) - .5f) * 7), 3) > .6f) O.set(x, y, get(wood, x, y + 7, W, H) ? (hs(x, y, 27) % 9 == 0 ? G1 : K) : hs(x, y, 27) % 11 == 0 ? K : G1);
        struct Draw { int foot; std::function<void()> f; }; std::vector<Draw> q; int last = -1;
        for (auto& t : trees) { int x = t.second, y = t.first; u32 s = hs(x, y, 28); int kind = s % 13 < 4 ? 0 : s % 13 < 7 ? 1 : s % 13 < 11 ? 2 : 3; if (kind == last) kind = (kind + 1 + (int)(s / 13 % 2)) % 3; last = kind; float rx = 16 + rf(x, y, 29) * 5, ry = 16 + rf(x, y, 30) * 3, cx = x + 16 + (rf(x, y, 31) - .5f) * 5, foot = y + 33 + (rf(x, y, 32) - .5f) * 5; bool front = y + 36 < H && !wood[(size_t)(y + 34) * W + std::max(0, std::min(W - 1, x + 16))]; if (front) { foot -= 5; ry -= 2; }
            q.push_back({ (int)foot, [=] { if (front) { Rng r(s + 9); int tw = 4 + r.n(3), tx = (int)cx - tw / 2 + r.n(5) - 2; for (int j = -6; j < 7; j++) for (int i = -1 - (j > 4); i <= tw + (j > 4); i++) O.set(tx + i, (int)foot + j, i < 0 || i >= tw ? K : (i + (j > 1)) % 3 == 1 ? B1 : j < 0 ? B1 : B2); for (int i = 0; i < 7; i++) tuft(O, x + i * 5 + r.n(4) - 1, (int)foot + 6 + r.n(2), r, G1, G2); } crown(O, cx, foot - ry, rx, ry, s, kind); } }); }
        for (auto& t : things) { int x = t.x, y = t.y; u32 s = hs(x, y, 33); float jun = wild[x]; int k = t.kind;
            if (k == 0) q.push_back({ y + 16 + (jun > .3f ? 40 : 0), [=] { Rng r(s); float w = r.in(7.6f, 9), h = r.in(7.2f, 9); rock(O, x + 7.5f + r.in(-.8f, .8f), y + 15.5f - h, w, h, s, w0[(size_t)y * W + x] ? .2f : std::min(.3f, jun)); if (r.f() < .6f && jun < .3f && !w0[(size_t)y * W + x]) rock(O, x + (r.n(2) ? 1.f : 14.f), y + 13.f, 3.4f, 2.8f, s + 3, 0); } });
            if (k == 1) q.push_back({ y + 32, [=] { palm(x, y, s); } }); if (k == 2) q.push_back({ y + 16, [=] { log(x, y, s); } });
            if (k == 3) q.push_back({ y + 48, [=] { trunk(x + 16, y + 28, s); crown(O, x + 16.f, y + 16.5f, 18.5f, 17.5f, s, 1); } }); if (k == 4) q.push_back({ y + 16, [=] { bush(x, y, s); } });
            if (k == 5) q.push_back({ 0, [=] { Rng r(s); int m = 1 + r.n(3); for (int i = 0; i < m; i++) { int a = x + 2 + r.n(12), b = y + 5 + r.n(10); if (O.at(a, b) == CLEAR) tuft(O, a, b, r, G2, G1); } } }); }
        std::stable_sort(q.begin(), q.end(), [](const Draw& a, const Draw& b) { return a.foot < b.foot; }); for (auto& d : q) d.f();
        // tall grass, blade by blade
        for (int y = 0; y < H + 3; y++) for (int x = 0; x < W; x++) { if (!ok(x, y) || !tall[(size_t)y * W + x] || O.at(x, y) != CLEAR) continue; B.set(x, y, hs(x, y, 34) % 3 ? G1 : G2); C.set(x, y, B.at(x, y)); }
        for (int y = 2; y < H; y += 3) for (int x = y % 2; x < W; x += 2) { int a = x + (int)(hs(x, y, 35) % 2); if (!ok(a, y) || !tall[(size_t)y * W + a] || hs(x, y, 38) % 9 == 0) continue; float h = 4 + rf(x, y, 36) * 4, d = (rf(x, y, 37) - .5f) * 5; u32 l = hs(x, y, 39) % 4 == 0 ? G3 : G2; for (int j = 0; j <= (int)h; j++) { int xx = (int)roundf(a + d * powf(j / h, 1.7f)), yy = y - j; if (!ok(xx, yy) || !get(tall, xx, yy + 2, W, H) || O.at(xx, yy) != CLEAR) continue; for (Img* I : { &B, &C }) { I->set(xx, yy, l); if (j < h * .6f && ok(xx + 1, yy) && O.at(xx + 1, yy) == CLEAR) I->set(xx + 1, yy, hs(x, y, 40) % 2 ? K : G1); } } }

        // ---- the ground ----
        auto gr = [&](int x, int y) { return get(grass, x, y, W, H) != 0; }; Img base; base.make(W, H);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { bool g = gr(x, y); u32 c = g ? G2 : S;
            if (g && !gr(x, y + 1)) c = G1; else if (g && (!gr(x - 1, y) || !gr(x + 1, y))) c = G1; else if (g && !gr(x, y - 1)) c = hs(x, 0, 41) % 3 ? G3 : G1; else if (!g && gr(x, y - 1) && hs(x, y, 42) % 3 == 0) c = G1; base.set(x, y, c); }
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (gr(x, y) && !gr(x, y - 1) && hs(x, y, 43) % 3 == 0) { Rng r(hs(x, y, 44)); blade(base, (float)x, (float)y, r.in(-1.6f, 1.6f), r.in(2, 4), 1, r.n(3) ? G2 : G1, G1); }
        // marks on it: jittered so they never line up. On sand little drifts, stones, shells; on grass blades and flowers
        for (int j = -1; j <= H / 7; j++) for (int i = -1; i <= W / 9; i++) { Rng r(hs(i, j, 45)); int x = (int)((i + r.f()) * 9), y = (int)((j + r.f()) * 7); if (!ok(x, y)) continue; float d = dist_[(size_t)y * W + x];
            if (gr(x, y)) { bool thick = get(blades, x, y, W, H) != 0; if (!gr(x - 3, y) || !gr(x + 3, y) || !gr(x, y - 4) || !gr(x, y + 2)) continue; if (r.f() < (thick ? .95f : .42f)) tuft(base, x, y, r, G1, G3); if (thick && r.f() < .8f) { int a = x + 4 + r.n(3), b = y + 2 + r.n(3); if (gr(a + 2, b) && gr(a, b + 2)) tuft(base, a, b, r, r.n(3) ? G1 : G3, G3); } if (r.f() < .07f) { static const int CN = 3; u32 c[CN] = { FOAMC, YEL, PINK }; u32 f = c[(x / 90 + y / 50) % CN]; int m = 1 + r.n(3); for (int k = 0; k < m; k++) flower(base, x + k * 5 - 3, y + r.n(5) - 2, f, f == YEL ? RED : YEL); } continue; }
            if (d > -13 || gr(x + 5, y) || gr(x - 5, y) || gr(x, y - 3) || gr(x, y + 3)) continue; float p = r.f(), drift = vn(x / 40.f, y / 22.f, 46);
            if (p < .26f * (drift > .5f ? 1.9f : .5f)) { int l = 4 + r.n(7), up = r.n(2); for (int k = 0; k < l; k++) base.set(x + k, y + (k * 2 / l ^ up), S2); for (int k = 1; k < l - 1; k++) if (r.n(3)) base.set(x + k, y + 1 + (k * 2 / l ^ up), S3); }   // the wind's drifts
            else if (p > .93f) { base.set(x, y, B2); base.set(x + 1, y, S2); base.set(x, y + 1, S2); if (r.n(2)) { base.set(x + 1, y, B2); base.set(x + 1, y + 1, B1); base.set(x, y + 1, B1); } }
            else if (p > .905f && wild[x] < .25f) { u32 a = r.n(2) ? PINK : FOAMC; for (int k = -2; k <= 2; k++) for (int m = 0; m < 3; m++) if (abs(k) + m < 4) base.set(x + k, y + m, m == 2 || (k + m) & 1 ? a : S2); base.set(x, y + 3, S2); }   // a shell
            else if (p > .8f) base.set(x, y, S2); else if (p > .76f) base.set(x, y, S3); }
        // tide line: what the sea left behind
        for (int y = 3; y < H - 3; y++) for (int x = 0; x < W; x++) { float d = dist_[(size_t)y * W + x]; if (d < -12.4f + (vn(0, y / 7.f, 47) - .5f) * 3 || d > -11.4f + (vn(0, y / 7.f, 47) - .5f) * 3 || hs(x, y, 48) % 5 > 2) continue; base.set(x, y, hs(x, y, 49) % 7 == 0 ? G1 : S2); }

        for (int f = 0; f < BF; f++) {
            const float ph = f * 6.2832f / BF; Img& I = G[f]; I = base;
            std::vector<float> swell(H); for (int y = 0; y < H; y++) swell[y] = 1.6f * sinf(ph + vn(0, y / 26.f, 50) * 2.5f);
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float d = dist_[(size_t)y * W + x]; if (d >= -14) I.px[(size_t)y * W + x] = sea(x, y, f, d, swell[y], I.px[(size_t)y * W + x]); }
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (dist_[(size_t)y * W + x] > 5) { u32 c = I.at(x, y); dry += c != LITE && c != DEEP && c != FOAMC; }
            // glints and little crests, each with a time of its own
            for (int j = 0; j <= H / 9; j++) for (int i = 0; i <= W / 15; i++) { Rng r(hs(i, j, 60)); int x = (int)((i + r.f()) * 15), y = (int)((j + r.f()) * 9), t = (f + r.n(BF)) % BF; if (!ok(x, y) || !ok(x + 8, y) || dist_[(size_t)y * W + x] < 17 || t > 4) continue; bool dp = I.at(x, y) == DEEP; int l = t == 0 || t == 4 ? 3 : t == 2 ? 7 : 5; u32 c = dp ? LITE : FOAMC; if (dist_[(size_t)y * W + x + 8] < 15) continue; for (int k = 0; k < l; k++) I.set(x + 4 - l / 2 + k, y + (k == 0 || k == l - 1), c); if (dp && t == 2) for (int k = 2; k < 5; k++) I.set(x + 1 + k, y - 1, FOAMC); }
            // foam round whatever stands in the water, and a shadow to the lower right of everything on land
            Img J = I; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
                if (O.at(x, y) != CLEAR) continue; auto on = [&](int a, int b) { return O.at(a, b) != CLEAR; }; float d = dist_[(size_t)y * W + x];
                if (d > 1.5f) { int r = 1 + (sinf(ph + x * .35f + y * .3f) > .25f); bool by = false; for (int b = -r; b <= r; b++) for (int a = -r; a <= r; a++) by |= on(x + a, y + b); if (by) J.set(x, y, FOAMC); continue; }
                bool deep = on(x - 1, y - 1) || on(x, y - 1) || on(x, y - 2), edge = on(x - 2, y - 2) || on(x - 1, y - 3) || on(x, y - 3); if (deep || (edge && (x + y) & 1)) { u32 c = I.at(x, y); J.set(x, y, c == S || c == S3 ? S2 : c == G2 || c == G3 ? G1 : c); } }
            I = J;
        }
    }
    // the finished picture, 4 colors to a cell: the rarest goes to what looks most like it
    Img final_(int f, bool cut) const {
        Img I = G[f]; I.blit(O, 0, 0, W, H, 0, 0); I.blit(cut ? C : B, 0, 0, W, H, 0, 0);
        for (int cy = 0; cy < H; cy += 8) for (int cx = 0; cx < W; cx += 8) { std::map<u32, int> n; for (int i = 0; i < 64; i++) n[I.at(cx + i % 8, cy + i / 8)]++;
            while (n.size() > 4) { u32 a = 0, b = 0; double bd = 1e18; for (auto& e : n) for (auto& g : n) if (e.first != g.first && e.second <= g.second) { double d = (double)::dist(e.first, g.first) * (e.second + 1) * (e.first == K || g.first == K ? 4 : 1); if (d < bd) { bd = d; a = e.first; b = g.first; } } n[b] += n[a]; n.erase(a); for (int i = 0; i < 64; i++) if (I.at(cx + i % 8, cy + i / 8) == a) I.set(cx + i % 8, cy + i / 8, b); } }
        return I;
    }
};

// src\beauty.inc: colors, 8x8 pieces (4 colors and 2 bits a pixel), then for every room its pieces by frame, whole and with the bushes cut
static bool beautyPass(int map) {
    std::vector<const Room*> v; for (auto& r : P.rooms) if (r.map == map) v.push_back(&r); std::vector<u8> o; auto u16le = [&](int x) { o.push_back((u8)x); o.push_back((u8)(x >> 8)); };
    std::vector<u32> cols; std::map<u32, int> cid; std::vector<std::vector<u8>> pieces; std::map<std::vector<u8>, int> pid; std::vector<u8> rooms;
    if (!v.empty()) {
        static Painter p; p.paint(v); if (p.dry) { printf("beauty: %d pixels of water are not water\n", p.dry); return false; } std::vector<Img> all; for (int c = 0; c < 2; c++) for (int f = 0; f < BF; f++) all.push_back(p.final_(f, c == 1));
        CreateDirectoryA("test_results", 0);
        for (size_t i = 0; i < v.size(); i++) savePNG(sf("test_results\\beauty_%d.png", (int)i), all[0], (v[i]->x - p.X0) * 8, (v[i]->y - p.Y0) * 8, v[i]->w * 8, v[i]->h * 8, 4);
        for (auto r : v) { auto s16 = [&](int x) { rooms.push_back((u8)x); rooms.push_back((u8)(x >> 8)); }; rooms.push_back((u8)r->name.size()); rooms.insert(rooms.end(), r->name.begin(), r->name.end()); s16(r->w); s16(r->h);
            for (auto& im : all) for (int y = 0; y < r->h; y++) for (int x = 0; x < r->w; x++) { int px = (r->x - p.X0 + x) * 8, py = (r->y - p.Y0 + y) * 8; std::vector<u8> t; std::vector<int> c4; for (int i = 0; i < 64; i++) { u32 c = im.at(px + i % 8, py + i / 8); if (c == CLEAR) c = 0; auto e = cid.emplace(c, (int)cols.size()); if (e.second) cols.push_back(c); int q = 0; while (q < (int)c4.size() && c4[q] != e.first->second) q++; if (q == (int)c4.size()) c4.push_back(q >= 4 ? 0 : e.first->second); if (i % 4 == 0) t.push_back(0); t.back() |= (q & 3) << (i % 4 * 2); }
                c4.resize(4); std::vector<u8> k; for (int c : c4) k.push_back((u8)c); k.insert(k.end(), t.begin(), t.end()); auto e = pid.emplace(k, (int)pieces.size()); if (e.second) pieces.push_back(k); s16(e.first->second); } }
    }
    if (cols.size() > 255 || pieces.size() > 65535) { printf("beauty: too much of it\n"); return false; }
    u16le((int)cols.size()); for (u32 c : cols) { o.push_back((u8)(c >> 16)); o.push_back((u8)(c >> 8)); o.push_back((u8)c); } u16le((int)pieces.size()); for (auto& t : pieces) o.insert(o.end(), t.begin(), t.end()); u16le((int)v.size()); u16le(BF); o.insert(o.end(), rooms.begin(), rooms.end());
    FILE* f = fopen("src\\beauty.inc", "wb"); if (!f) return false; for (size_t i = 0; i < o.size(); i++) { fprintf(f, "%d,", o[i]); if (i % 40 == 39) fputc('\n', f); } fclose(f); printf("beauty: %d rooms, %d pieces, %d colors, %d KB\n", (int)v.size(), (int)pieces.size(), (int)cols.size(), (int)o.size() / 1024); return true;
}

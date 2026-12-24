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
    std::vector<u8> abyss, stone, flat, grass, blades; std::vector<float> wild;   // by pixel: cliff, the top of a cliff, grass, thick with blades; by column: how much of a jungle it is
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

#include "beauty_plants.h"
    // the color at x,y in frame f, d pixels from the shore (land below 0) with the water come in as far as `in`; was: what lies there.
    // Kept out of line on purpose: written out inside the loop, MSVC 19 dropped every other few rows of it
    BAKE_NOINLINE u32 sea(int x, int y, int f, float d, float in, u32 was) const {
        float e = d - in; if (e < 0) return d > -7.5f ? S2 : was;                          // wet sand, one clean band
        float bump = 1.2f * fabsf(sinf((x - y) * .28f)); if (e < 2 + bump) return FOAMC;   // foam in even scallops
        if (abyss[(size_t)y * W + x]) return DEEP;
        // a second line of foam rolling in, in long dashes
        float roll = 13.f - f * 5.f / BF; return fabsf(d - roll) < .6f && ((x + y * 2) % 26 + 26) % 26 < 17 ? FOAMC : LITE;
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
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float f = soft(g0, x, y, 7); if (f > 0 && f < 1) f += (vn(x / 19.f, y / 15.f, 1) - .5f) * .5f + .2f * sinf(y * .23f + x * .04f) * (fabsf(soft(g0, x + 4, y, 4) - soft(g0, x - 4, y, 4)) > .3f); grass[(size_t)y * W + x] = f > .5f; }
        std::vector<float> dist_(n, -99); { std::vector<u8> wet(n); bool any = false; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { wet[(size_t)y * W + x] = soft(w0, x, y, 8) > .5f; any |= wet[(size_t)y * W + x] != 0; }
          if (any) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { bool a = wet[(size_t)y * W + x] != 0; int best = 45 * 45; for (int j = -44; j <= 44; j++) for (int i = -44; i <= 44; i++) { int d = i * i + j * j; if (d < best && ok(x + i, y + j) && (wet[(size_t)(y + j) * W + x + i] != 0) != a) best = d; } dist_[(size_t)y * W + x] = a ? sqrtf((float)best) - .5f : .5f - sqrtf((float)best); } }
        { std::vector<u8> m(n); for (size_t i = 0; i < n; i++) m[i] = dist_[i] > 24; abyss.assign(n, 0); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (dist_[(size_t)y * W + x] > 16) abyss[(size_t)y * W + x] = soft(m, x, y, 9) > .5f; }

        // ---- things: cliffs first, then everything from the back to the front ----
        // cliffs: flat stones with straight sides, a light edge up and left, a dark one down and right
        std::vector<u8> st_(n); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) st_[(size_t)y * W + x] = soft(stone, x, y, 3) > .66f; auto st = [&](int x, int y) { return get(st_, x, y, W, H) != 0; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
            if (!st(x, y)) { if (get(flat, x, y, W, H) || soft(flat, x, y, 3) > .2f) O.set(x, y, S); continue; }
            int foot = 0; while (foot < 34 && y + foot < H && st(x, y + foot)) foot++; bool low = y + foot >= H || foot + 0 > 33; int up = 0; while (up < 6 && y - up >= 0 && st(x, y - up)) up++;
            const float AX = 1.35f, gx = 11.5f, gy = 10.5f; float px = x / AX; int ci = (int)floorf(px / gx), cj = (int)floorf(y / gy); float q[25][2], bd = 1e9f; int n1 = 0, me = 0; u32 id = 0;
            for (int j = cj - 2; j <= cj + 2; j++) for (int i = ci - 2; i <= ci + 2; i++) { float *c = q[n1]; c[0] = (i + .5f + (j & 1) * .5f + (rf(i, j, 15) - .5f) * .5f) * gx; c[1] = (j + .5f + (rf(i, j, 16) - .5f) * .42f) * gy; float d = (px - c[0]) * (px - c[0]) + (y - c[1]) * (y - c[1]); if (d < bd) { bd = d; me = n1; id = hs(i, j, 18); } n1++; }
            // how far to the nearest side of this stone, and which way that side looks; two sides together round off the corner
            float e = 99, e2 = 99, nx = 0, ny = 0; for (int k = 0; k < n1; k++) { if (k == me) continue; float ax = q[k][0] - q[me][0], ay = q[k][1] - q[me][1], l = sqrtf(ax * ax + ay * ay), d = ((q[k][0] + q[me][0]) / 2 - px) * ax / l + ((q[k][1] + q[me][1]) / 2 - y) * ay / l; if (d < e) { e2 = e; e = d; nx = ax / l; ny = ay / l; } else if (d < e2) e2 = d; }
            float face = -(nx * .45f + ny * .9f); bool line = e < .62f || e + e2 < 2.4f; int t = line ? 0 : face > .3f && e < 1.75f ? 3 : face < -.25f && e < (id % 2 ? 3.4f : 2.7f) ? 1 : 2;
            // some have a crack, always the same small stroke
            int kx = x - (int)roundf(q[me][0] * AX), ky = y - (int)roundf(q[me][1]); if (id % 4 == 0 && t == 2 && ((kx == 0 && ky == -1) || (kx == 1 && ky == 0) || (kx == 1 && ky == 1) || (kx == 2 && ky == 2))) t = 1;
            if (!low && foot <= 4 && t) t = t == 3 ? 2 : 1; if (up <= 1 || foot <= 1 || !st(x - 1, y) || !st(x + 1, y)) t = 0; else if (up == 2 && t) t = 3;
            O.set(x, y, t == 0 ? K : t == 1 ? B1 : t == 2 ? B2 : B3); }
        // the wall doesn't end on a line: whole stones sit all along its edge and hang over it a little
        { struct Edge { int x, y; }; std::vector<Edge> es; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
              if (!st(x, y) || (st(x - 1, y) && st(x + 1, y) && st(x, y - 1) && st(x, y + 1))) continue; float gap = 9.5f + hs(x / 6, y / 6, 70) % 3; bool room_ = true; for (auto& o : es) { float a = (x - o.x) / 1.2f, b = (float)(y - o.y); room_ &= a * a + b * b > gap * gap; } if (room_) es.push_back({ x, y }); }
          for (auto& o : es) { Rng r(hs(o.x, o.y, 71)); float ix_ = 0, iy_ = 0; for (int b = -4; b <= 4; b++) for (int a = -4; a <= 4; a++) if (st(o.x + a, o.y + b)) { ix_ += a; iy_ += b; } float l = std::max(1.f, sqrtf(ix_ * ix_ + iy_ * iy_)); boulder(o.x + ix_ / l * 2, o.y + iy_ / l * 1.5f, r.in(7.2f, 9.4f), r.in(5.4f, 7), r); } }
        // creepers over the edge, one here and there, more of them toward the jungle
        for (int i = 0; i < W / 14; i++) { int x = i * 14 + (int)(hs(i, 0, 25) % 9); if (!st(x, 0) || !st(x + 2, 12) || rf(i, 1, 25) > .22f + wild[std::min(W - 1, x)] * 1.6f) continue; int l = 8 + (int)(hs(i, 2, 26) % 4) * 4; for (int y = 0; y < l; y++) { O.set(x + 1, y, G1); if (y % 4 == 1) { O.set(x + 2, y, G2); O.set(x + 3, y, G2); O.set(x + 2, y + 1, G2); } if (y % 4 == 3) { O.set(x, y, G2); O.set(x - 1, y, G2); O.set(x, y + 1, G2); } } }
        // under the trees it is dark: black between them, green shade in front
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (soft(wood, x, y, 6) > .55f && get(wood, x, y + 6, W, H)) O.set(x, y, get(wood, x, y + 9, W, H) && get(wood, x, y - 6, W, H) && get(wood, x - 5, y, W, H) && get(wood, x + 5, y, W, H) ? K : G1);
        // and more trees stand further back, only their dark round tops to be seen
        for (int j = 0; j * 9 < H + 9; j++) for (int i = 0; i * 13 < W + 13; i++) { int x = i * 13 + (j & 1) * 6, y = j * 9; if (!get(wood, x, y, W, H) || !get(wood, x, y + 14, W, H) || !get(wood, x - 4, y, W, H) || !get(wood, x + 4, y, W, H) || !get(wood, x, y - 3, W, H)) continue; u32 s = hs(i, j, 61); int r = 7 + (int)(s % 3); x += (int)(s / 3 % 5) - 2; y += (int)(s / 15 % 3) - 1; for (int b = -r - 1; b <= r + 1; b++) for (int a = -r - 1; a <= r + 1; a++) { float d = sqrtf((float)(a * a + b * b)); if (d <= r + .3f) O.set(x + a, y + b, d > r - .8f ? K : G1); } }
        struct Draw { int foot; std::function<void()> f; }; std::vector<Draw> q; int last = -1, lastKind = -1;
        for (auto& t : trees) { int x = t.second, y = t.first; u32 s = hs(x, y, 28); int form = (int)(s % 6), kind = s / 6 % 7 < 3 ? 0 : s / 6 % 7 < 5 ? 1 : s / 6 % 7 < 6 ? 0 : 2; if (form == last) form = (form + 1 + (int)(s / 42 % 4)) % 6; if (kind == lastKind && kind) kind = 0; last = form; lastKind = kind;
            int cx = x + (int)(s >> 8) % 3 - 1, cy = y + (int)(s >> 12) % 3 - 1; bool front = y + 36 < H && !wood[(size_t)(y + 34) * W + std::max(0, std::min(W - 1, x + 16))]; if (front) cy -= 7; if (front) q.push_back({ -1, [=] { int w = 19 + (int)(s >> 5) % 5, h = 7 + (int)(s >> 9) % 3; for (int b = -h; b <= h; b++) for (int a = -w; a <= w; a++) if (a * a * h * h + b * b * w * w <= w * w * h * h) { u32 u = O.at(cx + 16 + a, y + 28 + b); if (u == CLEAR && get(grass, cx + 16 + a, y + 28 + b, W, H) && get(grass, cx + 19 + a, y + 28 + b, W, H) && get(grass, cx + 13 + a, y + 28 + b, W, H)) O.set(cx + 16 + a, y + 28 + b, G1); } } });   // its round shade
            q.push_back({ y + 33, [=] { if (front) { stamp(O, s & 64 ? Art{ "#1111#", "#1211#", "#2211#", "#3211#", "#3211#", "#32211#", "######" } : Art{ "#11111#", "#21211#", "#32211#", "#32111#", "#32211#", "#33211#", "#######" }, cx + 12 + (int)(s >> 16) % 3, y + 25); for (int i = 0; i < 3; i++) stamp(O, tuftArt((int)(s >> i * 3)), x + i * 11 + (int)(s >> i * 2) % 4, y + 30); } crown(O, cx, cy, form, s, kind); } }); }
        for (auto& t : things) { int x = t.x, y = t.y; u32 s = hs(x, y, 33); float jun = wild[x]; int k = t.kind; bool wet = w0[(size_t)y * W + x] != 0;
            if (k == 0) q.push_back({ y + 16 + (jun > .3f ? 40 : 0), [=] { rock(x, y, s, jun > .06f && jun < .3f && s % 2, wet); } }); if (k == 1) q.push_back({ y + 32, [=] { palm(x, y, s); } }); if (k == 2) q.push_back({ y + 16, [=] { log(x, y, s); } });
            if (k == 3) q.push_back({ y + 48, [=] { trunk(x + 4, y + 32); crown(O, x, y, 0, s, 0, 1); } }); if (k == 4) q.push_back({ y + 16, [=] { bush(x, y, s); } }); }
        std::stable_sort(q.begin(), q.end(), [](const Draw& a, const Draw& b) { return a.foot < b.foot; }); for (auto& d : q) d.f();
        // tall grass: rows of blades, each a light side and a dark one, every other row shifted
        // it starts from a rounded patch and its tips reach out over the edge
        const Img mown = B; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (soft(tall, x, y, 5) > .5f && O.at(x, y) == CLEAR && mown.at(x, y) == CLEAR) { B.set(x, y, G1); C.set(x, y, G1); }
        for (int y = 5; y < H; y++) { if (y % 5) continue; for (int x = 0; x < W; x += 4) { int row = y / 5, a = x + (row & 1) * 2, h = 5 + (int)(hs(x / 4, row, 36) % 3), tip = hs(x / 4, row, 37) % 2 ? 1 : -1; for (int j = 0; j <= h; j++) { int yy = y - j; if (!ok(a - 1, yy) || !ok(a + 2, yy) || !ok(a, y) || soft(tall, a, y, 5) < .42f) continue; for (Img* I : { &B, &C }) { if (O.at(a, yy) != CLEAR || mown.at(a, yy) != CLEAR || mown.at(a + 1, yy) != CLEAR) continue; if (j < h - 1) { I->set(a, yy, j > 1 ? G3 : G2); I->set(a + 1, yy, G2); } else I->set(a + (tip > 0), yy, G3); } } } }

        // ---- the ground: flat color, and an edge that means something. Grass hangs over the sand below it and stands up above it ----
        auto gr = [&](int x, int y) { return get(grass, x, y, W, H) != 0; }; Img base; base.make(W, H);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { bool g = gr(x, y); u32 c = g ? G2 : S; if (g && (!gr(x, y + 1) || !gr(x, y + 2) || !gr(x - 1, y) || !gr(x + 1, y))) c = G1; else if (!g && (gr(x, y - 1) || gr(x, y - 2) || gr(x - 1, y - 1))) c = S2; base.set(x, y, c); }
        static const Art UP[3] = { { "....m....", ".m..mm.m.", ".mm.mm.mm", "dmmdmmdmm", "mmmmmmmmm" }, { "..m....", "m.mm.m.", "mmmmmm.", "dmmdmmd", "mmmmmmm" }, { ".m...m..", ".mm.mm..", "dmmdmmm.", "mmmmmmmm" } };
        static const Art DN[3] = { { "mmmmmmm", "dmmdmmd", ".dm.dm.", "..d..d." }, { "mmmmm", "dmmmd", ".dmd.", "..d.." }, { "mmmmmmmmm", "dmmdmmdmm", ".dm.dd.dm", "..d.....d" } };
        for (int i = 0; i < W / 9; i++) { int x = i * 9 + (int)(hs(i, 0, 43) % 3); for (int y = 4; y < H - 4; y++) { if (gr(x + 3, y) && !gr(x + 3, y - 1) && gr(x + 7, y + 3) && gr(x, y + 3)) stamp(base, UP[hs(i, y, 44) % 3], x, y - 3); if (gr(x + 3, y) && !gr(x + 3, y + 1) && gr(x + 6, y - 3) && gr(x, y - 3) && hs(i, y, 45) % 3) stamp(base, DN[hs(i, y, 46) % 3], x, y - 1); } }
        // and a few leaves poke out sideways
        static const Art LF[2] = { { "....mmm", "..mmmmm", "mmmmdmm", "..ddmmm", ".mmmmmm", "mmmddmm", "..d.dmm" }, { "...mmm", ".mmmmm", "mmmdmm", ".dd.mm" } }, RT[2] = { { "mmm....", "mmmmm..", "mmdmmmm", "mmmdd..", "mmmmmm.", "mmddmmm", "mmd.d.." }, { "mmm...", "mmmmm.", "mmdmmm", "mm.dd." } };
        for (int j = 0; j < H / 11; j++) for (int x = 8; x < W - 8; x++) { int y = j * 11 + (int)(hs(j, x / 24, 67) % 5); u32 s = hs(x / 24, j, 68); if (s % 5 == 0 || y < 4 || y > H - 9) continue; bool a = gr(x, y + 2), b = gr(x + 1, y + 2); if (a == b || gr(x - 7, y + 2) != a || gr(x + 8, y + 2) != b || gr(b ? x + 4 : x - 3, y - 3) != true || gr(b ? x + 4 : x - 3, y + 7) != true) continue; if (b) stamp(base, LF[s / 5 % 2], x - 3, y); else stamp(base, RT[s / 5 % 2], x - (s / 5 % 2 ? 1 : 2), y); }
        // drawn details, spread out so each has room around it
        static const Art FLOW[2] = { { ".w.", "wyw", ".w.", ".d." }, { "w.w", ".y.", "w.w", ".d." } }, RIP[4] = { { "..ssssss........", "ss......sssss..." }, { ".sssss..........", "s.....ssssss....", "............ss.." }, { "...sssssss", "sss......." }, { "sssss....", ".....ssss" } };
        static const Art PEB[3] = { { ".33.", "3221", "2211", ".sss" }, { "33..", "2132", "ss21" }, { ".32.", "3221", ".sss" } }, SEEN[3] = { { "..p..", ".psp.", "pspsp", ".ppp.", "..s.." }, { "..r..", "rrrrr", ".rrr.", ".r.r.", "s...s" }, { ".www.", "wswsw", "wswsw", ".www.", "..s.." } };
        auto room4 = [&](int x, int y, int w, int h, bool g) { for (int j = -1; j <= h; j++) for (int i = -1; i <= w; i++) if (!ok(x + i, y + j) || gr(x + i, y + j) != g || O.at(x + i, y + j) != CLEAR || B.at(x + i, y + j) != CLEAR) return false; return g ? gr(x + w / 2, y - 3) && gr(x + w / 2, y + h + 3) : dist_[(size_t)y * W + x] < -12; };
        for (int j = 0; j <= H / 9; j++) for (int i = 0; i <= W / 13; i++) { u32 s = hs(i, j, 47); int x = i * 13 + (j & 1) * 6 + (int)(s % 4), y = j * 9 + (int)(s / 4 % 3); s /= 12; if (!ok(x, y)) continue;
            if (gr(x, y)) { bool thick = get(blades, x, y, W, H) != 0; if (!room4(x, y, 7, 4, true)) continue; if (s % 13 == 0) { stamp(base, FLOW[s / 13 % 2], x, y); stamp(base, FLOW[s / 13 % 2], x + 5, y + 2); } else if (thick || s % 3 == 0) stamp(base, tuftArt((int)(s / 3)), x, y); continue; }
            if (s % 100 < 4 && wild[x] < .3f && room4(x, y, 5, 5, false)) stamp(base, SEEN[s / 100 % 3], x, y); else if (s % 100 < 11 && room4(x, y, 4, 4, false)) stamp(base, PEB[s / 100 % 3], x, y); else if (s % 100 < 34 && room4(x, y, 16, 3, false)) stamp(base, RIP[s / 100 % 4], x, y); }
        for (auto& t : things) if (t.kind == 5 && ((t.x ^ t.y) & 8 || true)) { u32 s = hs(t.x, t.y, 48); int x = t.x + 1 + (int)(s % 4), y = t.y + 5 + (int)(s / 4 % 4); if (room4(x, y, 7, 5, false)) stamp(base, sandTuft((int)(s / 16)), x, y); }

        for (int f = 0; f < BF; f++) {
            const float ph = f * 6.2832f / BF; Img& I = G[f]; I = base;
            std::vector<float> swell(H); for (int y = 0; y < H; y++) swell[y] = 1.5f * sinf(ph + y * .045f);
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { float d = dist_[(size_t)y * W + x]; if (d >= -14) I.px[(size_t)y * W + x] = sea(x, y, f, d, swell[y], I.px[(size_t)y * W + x]); }
            for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (dist_[(size_t)y * W + x] > 6) { u32 c = I.at(x, y); dry += c != LITE && c != DEEP && c != FOAMC; }
            // small waves, each with a time of its own
            for (int j = 0; j <= H / 13; j++) for (int i = 0; i <= W / 20; i++) { u32 s = hs(i, j, 60); int x = i * 20 + (j & 1) * 10 + (int)(s % 5), y = j * 13 + (int)(s / 5 % 5), t = (f + (int)(s / 25 % BF)) % BF; if (!ok(x, y) || !ok(x + 9, y) || t > 4 || dist_[(size_t)y * W + x] < 17 || dist_[(size_t)y * W + x + 9] < 17) continue; u32 c = I.at(x + 4, y) == DEEP ? LITE : FOAMC; int l = t == 0 || t == 4 ? 1 : 2; for (int k = -l; k <= l; k++) I.set(x + 4 + k, y - (abs(k) < l), c); I.set(x + 4 - l - 1, y + 1, c); I.set(x + 4 + l + 1, y + 1, c); }
            // an even ring of foam round what stands in the water, and one hard shadow, three pixels down and right, on land
            Img J = I; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
                if (O.at(x, y) != CLEAR && O.at(x, y) != S) continue; auto on = [&](int a, int b) { u32 c = O.at(a, b); return (c != CLEAR && c != S) || B.at(a, b) == K; }; float d = dist_[(size_t)y * W + x]; if (O.at(x, y) != CLEAR) continue;
                if (d > 1.5f) { int r = f < BF / 2 ? 2 : 1; bool by = false; for (int b = -r; b <= r; b++) for (int a = -r; a <= r; a++) by |= a * a + b * b <= r * r + 1 && on(x + a, y + b); if (by) J.set(x, y, FOAMC); continue; }
                if (on(x - 1, y - 1) || on(x - 2, y - 2) || on(x - 3, y - 3)) { u32 c = I.at(x, y); J.set(x, y, c == S || c == S3 ? S2 : c == G2 || c == G3 ? G1 : c); } }
            I = J;
        }
    }
    // the finished picture, 4 colors to a cell: the rarest goes to what looks most like it. No pixel is left standing by itself
    Img final_(int f, bool cut) const {
        Img I = G[f]; I.blit(O, 0, 0, W, H, 0, 0); I.blit(cut ? C : B, 0, 0, W, H, 0, 0);
        for (int cy = 0; cy < H; cy += 8) for (int cx = 0; cx < W; cx += 8) { std::map<u32, int> n; for (int i = 0; i < 64; i++) n[I.at(cx + i % 8, cy + i / 8)]++;
            while (n.size() > 4) { u32 a = 0, b = 0; double bd = 1e18; for (auto& e : n) for (auto& g : n) if (e.first != g.first && e.second <= g.second) { double d = (double)::dist(e.first, g.first) * (e.second + 1) * (e.first == K || g.first == K ? 4 : 1); auto sandy = [&](u32 c) { return c == S || c == S2 || c == S3; }; if (sandy(e.first) != sandy(g.first)) d *= 3; if (sandy(e.first) && sandy(g.first)) d *= 2; if (d < bd) { bd = d; a = e.first; b = g.first; } } n[b] += n[a]; n.erase(a); for (int i = 0; i < 64; i++) if (I.at(cx + i % 8, cy + i / 8) == a) I.set(cx + i % 8, cy + i / 8, b); } }
        Img J = I; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 c = I.at(x, y); if (c == YEL || c == RED || c == PINK || c == FOAMC) continue; bool alone = true; std::map<u32, int> n; for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { if ((!i && !j) || !ok(x + i, y + j)) continue; u32 o = I.at(x + i, y + j); alone &= o != c; if ((x + i) >> 3 == x >> 3 && (y + j) >> 3 == y >> 3) n[o]++; } if (!alone || n.empty()) continue; auto m = n.begin(); for (auto i = n.begin(); i != n.end(); ++i) if (i->second > m->second) m = i; J.set(x, y, m->first); }
        return J;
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

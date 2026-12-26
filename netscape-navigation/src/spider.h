// spider.h - Spider Solitaire. It is Klondike. The spiders are spiders.
// They walk across the window, and now and then one notices your cursor. If it bites, the game is over.
// Leave the window during a chase and they break through its frame and come after you across the desktop.
#pragma once
#include "cardbacks.h"

static const int KX = 82;   // the step from pile to pile
struct Cards {   // the rules, without any picture. A card is suit * 13 + rank; +64 when it lies face up. Suits: spades, hearts, clubs, diamonds
    enum { STOCK, WASTE, FOUND, TAB = 6, PILES = 13 }; std::vector<u8> p[PILES]; std::vector<std::array<std::vector<u8>, PILES>> old;
    static int rank(u8 c) { return (c & 63) % 13; } static int suit(u8 c) { return (c & 63) / 13; } static bool red(u8 c) { return suit(c) & 1; } static bool up(u8 c) { return (c & 64) != 0; }
    void deal(Rng& r) { old.clear(); for (auto& q : p) q.clear(); std::vector<u8> d(52); for (int i = 0; i < 52; i++) d[i] = (u8)i; for (int i = 51; i > 0; i--) std::swap(d[i], d[r.i(i + 1)]); for (int i = 0; i < 7; i++) for (int j = 0; j <= i; j++) { p[TAB + i].push_back((u8)(d.back() | (j == i ? 64 : 0))); d.pop_back(); } p[STOCK] = d; }
    void keep() { std::array<std::vector<u8>, PILES> s; for (int i = 0; i < PILES; i++) s[i] = p[i]; old.push_back(s); if (old.size() > 400) old.erase(old.begin()); }
    bool undo() { if (old.empty()) return false; for (int i = 0; i < PILES; i++) p[i] = old.back()[i]; old.pop_back(); return true; }
    int done() const { int n = 0; for (int i = 0; i < 4; i++) n += (int)p[FOUND + i].size(); return n; }
    bool may(int from, int idx, int to) const {   // may the cards of a pile, from idx up, go onto another pile?
        if (from == to || to < FOUND || idx < 0 || idx >= (int)p[from].size() || from == STOCK) return false; u8 c = p[from][idx]; if (!up(c) || (from < TAB && idx + 1 != (int)p[from].size())) return false; const auto& t = p[to];
        if (to < TAB) return idx + 1 == (int)p[from].size() && (t.empty() ? rank(c) == 0 : suit(t.back()) == suit(c) && rank(t.back()) + 1 == rank(c)); return t.empty() ? rank(c) == 12 : up(t.back()) && red(t.back()) != red(c) && rank(t.back()) == rank(c) + 1;
    }
    bool move(int from, int idx, int to) { if (!may(from, idx, to)) return false; keep(); p[to].insert(p[to].end(), p[from].begin() + idx, p[from].end()); p[from].resize(idx); if (from >= TAB && idx) p[from].back() |= 64; return true; }
    bool draw() { if (p[STOCK].empty() && p[WASTE].empty()) return false; keep(); if (p[STOCK].empty()) { for (size_t i = p[WASTE].size(); i-- > 0;) p[STOCK].push_back(p[WASTE][i] & 63); p[WASTE].clear(); } else { p[WASTE].push_back(p[STOCK].back() | 64); p[STOCK].pop_back(); } return true; }
    int home(int from) const { for (int i = 0; i < 4; i++) if (may(from, (int)p[from].size() - 1, FOUND + i)) return FOUND + i; return -1; }
    int finish() {   // a simple player: home first, then turn cards over, then draw. The number of moves when it wins, or -1
        int idle = 0, st = 0; for (; st < 3000 && idle < 60 && done() < 52; st++) {
            bool did = false; for (int i : { 6, 7, 8, 9, 10, 11, 12, 1 }) if (!did && !p[i].empty()) { const int h = home(i); if (h >= 0) did = move(i, (int)p[i].size() - 1, h); }
            for (int i = 12; i >= TAB && !did; i--) { int j = 0; while (j < (int)p[i].size() && !up(p[i][j])) j++; if (j < (int)p[i].size() && (j || rank(p[i][j]) != 12)) for (int q = TAB; q < PILES && !did; q++) did = move(i, j, q); }
            if (!did && !p[WASTE].empty()) for (int q = TAB; q < PILES && !did; q++) did = move(WASTE, (int)p[WASTE].size() - 1, q); if (did) idle = 0; else { idle++; if (!draw()) break; }
        } return done() == 52 ? st : -1;
    }
    void dealSure(Rng& r) {   // the shortest of many deals that the simple player really has played to the end
        Cards best; int few = -1; for (int i = 0; i < 40 || few < 0; i++) { deal(r); Cards c = *this; const int n = c.finish(); if (n >= 0 && (few < 0 || n < few)) { few = n; best = *this; } } *this = best;
    }
};
// ---- the deck, painted once
static u32 KFACE[52][KW * KH]; static u8 KOK[52];
static bool pipIn(int s, float u, float v) {   // -1..1 both ways
    auto ci = [](float a, float b, float r) { return a * a + b * b < r * r; }; auto heart = [&](float a, float b) { return ci(fabsf(a) - .46f, b + .38f, .52f) || (b > -.30f && b < .98f && fabsf(a) < (.98f - b) * .76f); }; auto stem = [](float a, float b) { return b > .2f && b < .98f && fabsf(a) < .10f + .38f * sat((b - .55f) / .43f); };
    switch (s) { case 0: return heart(u, .15f - v * 1.12f) || stem(u, v); case 1: return heart(u, v); case 2: return ci(u, v + .48f, .44f) || ci(fabsf(u) - .48f, v - .16f, .44f) || ci(u, v, .3f) || stem(u, v); default: return fabsf(u) * 1.25f + fabsf(v) < 1; }
}
static void pip(int cx, int cy, int r, int s, bool flip = false) { for (int j = -r; j <= r; j++) for (int i = -r; i <= r; i++) if (pipIn(s, i / (r + .3f), (flip ? -j : j) / (r + .3f))) dot1(cx + i, cy + j, s & 1 ? 0xC81420 : 0x101014); }
static const u32* cardPic(int c) {   // the front of a card
    u32* q = KFACE[c]; if (KOK[c]) return q; Surf s = { q, KW, KH, { 0, 0, KW, KH } }, *o = SF; SF = &s; bool ok = true;
    {
        const int r = c % 13, su = c / 13; const u32 ink = su & 1 ? 0xC81420 : 0x101014; static const char* const N[] = { "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K" }; fillB(0, 0, KW, KH, 0xFFFFFF); auto corner = [&] { int tw = textW(UIB(), N[r]); ut(9 - tw / 2, 4, N[r], ink, true); pip(8, 21, 4, su); }; corner(); for (int j = 0; j < KH / 2; j++) for (int i = 0; i < KW; i++) q[(KH - 1 - j) * KW + KW - 1 - i] = q[j * KW + i];
        if (r >= 10) { static const char* const M[] = { "clown", "witch", "wizard" }; fillB(16, 8, KW - 32, KH - 16, su & 1 ? 0xF6E3C0 : 0xD8E2EE); lineB(16, 8, KW - 32, KH - 16, 0x26315C); lineB(18, 10, KW - 36, KH - 20, 0xC79A2A); auto g = POOL.ready(iconPic(M[r - 10], 48)); if (g) { ClipTo k({ 17, 9, KW - 34, KH - 18 }); blitTo(*g, 0, 35 - g->w / 2, 48 - g->h / 2, g->w, g->h); } else ok = false; pip(24, 18, 4, su); pip(KW - 25, KH - 19, 4, su, true); }
        else if (!r) pip(35, 48, 15, su); else {
            struct P { int x; float y; }; static const std::vector<P> L[] = { { { 1, 0 }, { 1, 1 } }, { { 1, 0 }, { 1, .5f }, { 1, 1 } }, { { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 } }, { { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 }, { 1, .5f } }, { { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 }, { 0, .5f }, { 2, .5f } }, { { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 }, { 0, .5f }, { 2, .5f }, { 1, .25f } }, { { 0, 0 }, { 2, 0 }, { 0, 1 }, { 2, 1 }, { 0, .5f }, { 2, .5f }, { 1, .25f }, { 1, .75f } }, { { 0, 0 }, { 2, 0 }, { 0, .333f }, { 2, .333f }, { 0, .667f }, { 2, .667f }, { 0, 1 }, { 2, 1 }, { 1, .5f } }, { { 0, 0 }, { 2, 0 }, { 0, .333f }, { 2, .333f }, { 0, .667f }, { 2, .667f }, { 0, 1 }, { 2, 1 }, { 1, .167f }, { 1, .833f } } };
            for (auto& a : L[r - 1]) pip(22 + a.x * 13, 15 + (int)(a.y * 65 + .5f), 6, su, a.y > .51f); }
    }
    trimCard(q); SF = o; KOK[c] = ok; return q;
}
static void putCard(int x, int y, u8 c) { putPic(x, y, Cards::up(c) ? cardPic(c & 63) : backPic(GS.spiBack)); }

// ---- choosing the back of the cards: a panel over the table. The spiders wait while it is open
struct BackPicker {
    static const int COLS = 4, CW = 140, CH = 102, W = COLS * CW + 12, H = 22 + SPI_BACKS / COLS * CH + 36;
    bool open = false;
    static Box cell(Box f, int i) { return { f.x + 6 + i % COLS * CW, f.y + 24 + i / COLS * CH, CW, CH }; }
    static Box place(int x, int y, int w, int h) { return { x + (w - W) / 2, y + (h - H) / 2, W, H }; }
    static void choose(int i) { if (i == GS.spiBack) return; GS.spiBack = i; sClick(); saveState(); }
    void run(Box f, bool act) {   // f: where place() put it
        if (act) {
            const int i = GS.spiBack; int to = i;
            if (keyHit(VK_LEFT)) to = i - 1; if (keyHit(VK_RIGHT)) to = i + 1; if (keyHit(VK_UP)) to = i - COLS; if (keyHit(VK_DOWN)) to = i + COLS;
            if (to >= 0 && to < SPI_BACKS) choose(to);
            if (keyHit(VK_RETURN) || keyHit(VK_ESCAPE)) open = false;
        }
        bevel(f.x, f.y, f.w, f.h, false); ut(f.x + 10, f.y + 9, "Click on a card back. The spiders are waiting.");
        for (int i = 0; i < SPI_BACKS; i++) {
            const Box c = cell(f, i); const bool on = i == GS.spiBack;
            if (on) fillB(c.x, c.y, c.w - 2, c.h - 1, U_SEL); else if (hot(c)) lineB(c.x, c.y, c.w - 2, c.h - 1, U_LO);
            putPic(c.x + 3, c.y + 2, backPic(i));
            int y = c.y + 6; for (auto& l : wrapText(UI(), CARD_BACKS[i].name, CW - KW - 12)) { ut(c.x + KW + 8, y, l, on ? 0xFFFFFF : U_INK); y += 14; }
            if (IN_.press && hot(c)) { choose(i); if (IN_.dbl) open = false; }
        }
        if (button(f.x + f.w - 88, f.y + f.h - 31, 80, 24, "OK")) { sClick(); open = false; }
    }
};

// ---- the spiders
static const float PI_ = TAU / 2;
struct Spi { float x, y, a, tx, ty, r, sp, walk = 0, stop = 0, go = 1, notice = 2, hunt = 0, rear = 0; int kind = 0; bool gone = false; float loose = 0; bool back = false, was = true, aimed = false, flat = false; float vx = 0, vy = 0, spin = 0, roll = 0, rollv = 0, curl = 0, hit = 0, dead = 0; bool out = false, low = false; };   // loose: seconds left of a chase across the desktop; back: walking home after it; was: still inside the field a moment ago. flat: dead, and from then on a body that is thrown around; out: it lies on the desktop; low: on a floor
static const u32 SPAL[3][4] = { { 0x0C0A0E, 0x2A2430, 0x5A5264, 0xC8C0D8 }, { 0x1C0E06, 0x4A2A14, 0x8A5A30, 0xE8C890 }, { 0x0A1208, 0x24381A, 0x4F7030, 0xC8E890 } };
static void spiLine(float x0, float y0, float x1, float y1, u32 c, int w) { int n = (int)std::max(fabsf(x1 - x0), fabsf(y1 - y0)) + 1; for (int i = 0; i <= n; i++) fillB((int)floorf(x0 + (x1 - x0) * i / n), (int)floorf(y0 + (y1 - y0) * i / n), w, w, c); }
static void drawSpider(const Spi& s, int X, int Y) {
    const u32* P = SPAL[s.kind]; float c = cosf(s.a), n = sinf(s.a), r = s.r; auto at2 = [&](float f, float l, float& x, float& y) { x = X + s.x + (f * c - l * n) * r; y = Y + s.y + (f * n + l * c) * r; };
    for (int pass = 0; pass < 2; pass++) {   // the shadow first
        auto ball = [&](float f, float R, float sq, int k) { float cx, cy; at2(f, 0, cx, cy); int q = (int)(R * r) + 2; for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) { float u = (i * c + j * n) / (R * r), v = (-i * n + j * c) / (R * r * sq), e = u * u + v * v; if (e > 1) continue; int px = (int)floorf(cx) + i, py = (int)floorf(cy) + j; if (!pass) { if ((px + py) & 1) dot1(px + 4, py + 6, 0x06140C); continue; } float l = (-i * .5f - j * .75f) / (R * r) * .7f + sqrtf(1 - e) * .6f; int t = l > .92f ? 3 : l > .55f ? 2 : l > .12f ? 1 : 0; u32 co = P[t]; if (k && fabsf(v) < .34f - .25f * fabsf(fmodf(u * 2 + 4, 1) - .5f) * 2 && u < .6f && u > -.8f) co = s.kind == 0 ? 0xD02018 : P[std::min(3, t + 1)]; dot1(px, py, co); } };
        for (int e = -1; e <= 1; e += 2) for (int k = 0; k < 4; k++) {
            float ph = s.walk + ((k + (e > 0)) & 1 ? 3.1416f : 0), sw = sinf(ph) * .32f, lift = std::max(0.f, cosf(ph)) * .15f, f = 1.55f - k * 1.05f + sw, l = (k == 0 ? 1.45f : k == 3 ? 1.6f : 2.05f) - lift; if (k == 0 && s.rear > 0) { f = 2.3f; l = .8f + .2f * sinf(s.rear * 40); }
            float x0, y0, x1, y1, x2, y2; at2(.45f - k * .22f, e * .35f, x0, y0); at2((.45f - k * .22f + f) * .5f + (k < 2 ? .15f : -.15f), e * (l * .62f + .2f), x1, y1); at2(f, e * l, x2, y2); y1 -= r * .55f; int w = r > 9 ? 3 : 2; if (!pass) { for (int t = 0; t <= 16; t++) { float q = t / 16.f, x = q < .5f ? x0 + (x1 - x0) * q * 2 : x1 + (x2 - x1) * (q * 2 - 1), y = q < .5f ? y0 + (y1 - y0) * q * 2 : y1 + (y2 - y1) * (q * 2 - 1), h = 1 - q; for (int g = 0; g < 2; g++) { int px = (int)(x + 4 * h) + g, py = (int)(y + 6 * h); if ((px + py) & 1) dot1(px, py, 0x06140C); } } continue; }
            spiLine(x0, y0, x1, y1, P[0], w); spiLine(x1, y1, x2, y2, P[0], 2); spiLine(x0, y0, x1, y1, P[2], 1); spiLine(x1, y1, (x1 + x2) / 2, (y1 + y2) / 2, P[1], 1); }
        ball(-1.05f, 1.05f, .86f, 1); ball(.25f, .66f, .9f, 0);
        if (pass) for (int e = -1; e <= 1; e += 2) { float x, y; at2(.95f, e * .2f, x, y); fillB((int)x, (int)y, 2, 2, P[0]); at2(.5f, e * .27f, x, y); x -= 1; y -= 1; fillB((int)x, (int)y, 2, 2, s.hunt > 0 || s.rear > 0 ? 0xFF3020 : 0xFFFFFF); dot1((int)x + 1, (int)y + 1, s.hunt > 0 || s.rear > 0 ? 0xFFD040 : 0x202020); }
    }
}

// The same spider, dead. It is a solid thing here: a is where the head points, roll turns it around its long axis (half a turn is on its back), and curl folds the legs over the belly.
static void drawDead(const Spi& s, int X, int Y) {
    const u32* P = SPAL[s.kind]; const float c = cosf(s.a), n = sinf(s.a), cr = cosf(s.roll), sr = sinf(s.roll), r = s.r, k = s.curl; struct V { float x, y, z; };
    auto at3 = [&](float f, float l, float h) { const float L = l * cr - h * sr, H = l * sr + h * cr, d = f * n + L * c; return V{ X + s.x + (f * c - L * n) * r, Y + s.y + (d * .72f - H * .7f) * r, d * .7f + H * .72f }; };
    if (s.low) { const int w = (int)(r * 2); for (int j = -3; j <= 3; j++) for (int i = -w; i <= w; i++) { const int px = X + (int)s.x + i + 2, py = Y + (int)(s.y + r * .85f) + j; if (i * i / (float)(w * w) + j * j / 10.f < 1 && (px + py) & 1) dot1(px, py, 0x06140C); } }
    struct Leg { V a, b, c; }; Leg leg[8]; const float twitch = s.dead < 3.5f && fractf(s.dead * 1.3f + r) < .35f ? .22f : 0.f, flop = std::min(.5f, hypotf(s.vx, s.vy) / 900);
    for (int i = 0; i < 8; i++) { const int q = i / 2; const float e = i & 1 ? 1.f : -1.f, r0 = .45f - q * .22f, f1 = 1.55f - q * 1.05f, l1 = q == 0 ? 1.45f : q == 3 ? 1.6f : 2.05f, w = twitch * sinf(s.dead * 34 + i * 2.1f) + flop * sinf(s.dead * 19 + i * 1.7f);
        leg[i] = { at3(r0, e * .35f, -.1f), at3(mixf((r0 + f1) * .5f + (q < 2 ? .15f : -.15f), f1 * .72f, k), e * mixf(l1 * .62f + .2f, 1.12f + .1f * (q & 1), k), mixf(.55f, -.75f, k) + w * .4f), at3(mixf(f1, f1 * .42f + w, k), e * mixf(l1, .3f + .12f * (q & 1), k) + w * .5f, mixf(0, -1.7f + .16f * q, k)) }; }
    auto legs = [&](bool front) { for (auto& q : leg) if ((q.b.z + q.c.z > 0) == front) { spiLine(q.a.x, q.a.y, q.b.x, q.b.y, P[0], r > 9 ? 3 : 2); spiLine(q.b.x, q.b.y, q.c.x, q.c.y, P[0], 2); spiLine(q.a.x, q.a.y, q.b.x, q.b.y, P[2], 1); spiLine(q.b.x, q.b.y, (q.b.x + q.c.x) / 2, (q.b.y + q.c.y) / 2, front ? P[2] : P[1], 1); } };
    float ax = c, ay = n * .72f; const float al = hypotf(ax, ay), ct = cosf(.75f * c), st = sinf(.75f * c); ax /= al; ay /= al;
    auto ball = [&](float f, float R, float sq, bool abdomen) { const V o = at3(f, 0, 0); const int q = (int)(R * r) + 2; for (int j = -q; j <= q; j++) for (int i = -q; i <= q; i++) {
            const float u = (i * ax + j * ay) / (R * r * (.6f + .4f * al)), v = (-i * ay + j * ax) / (R * r * sq), e = u * u + v * v; if (e > 1) continue; const float w = sqrtf(1 - e), L = v * ct + w * st, H = w * ct - v * st, l = L * cr + H * sr, h = H * cr - L * sr, li = (-i * .5f - j * .75f) / (R * r) * .7f + w * .6f; const int t = li > .92f ? 3 : li > .55f ? 2 : li > .12f ? 1 : 0; u32 co = P[t];
            if (abdomen && h > 0 && fabsf(l) < .34f - .25f * fabsf(fmodf(u * 2 + 4, 1) - .5f) * 2 && u < .6f && u > -.8f) co = s.kind == 0 ? 0xD02018 : P[std::min(3, t + 1)];
            if (abdomen && h < 0 && fabsf(u) < .58f && fabsf(l) < .1f + .62f * fabsf(u)) co = s.kind == 0 ? 0xE82818 : P[std::min(3, t + 1)];   // the hourglass is on the belly
            dot1((int)floorf(o.x) + i, (int)floorf(o.y) + j, co); } };
    legs(false); if (n > 0) { ball(-1.05f, 1.05f, .86f, true); ball(.25f, .66f, .9f, false); } else { ball(.25f, .66f, .9f, false); ball(-1.05f, 1.05f, .86f, true); } legs(true);
    const V o = at3(.5f, 0, 0); const int g = r > 9 ? 3 : 2; for (int e : { -1, 1 }) for (int i = -1; i <= 1; i++) for (int m : { -1, 1 }) dot1((int)o.x + e * g + i, (int)o.y + i * m, 0xFFFFFF);
}

struct SpiderWin : Win {
    static const int FW = 7 * KX + 11, FH = 500; Cards k; std::vector<Spi> sp; float t = 0, next = 6; int from = -1, idx = -1, gx = 0, gy = 0, lx = 0, ly = 0; bool bitten = false, won = false; float endT = 0; int bx = 0, by = 0; std::vector<u32> trail; struct Fly { float x, y, vx, vy; u8 c; bool on; } fly = {}; int flown = 0; bool counted = false; struct Hole { int x, y; u32 s; }; std::vector<Hole> holes; int wasX = 0, wasY = 0, seeX = 0, seeY = 0; BackPicker picker;
    // The panel was in the way, so nobody could see the spiders below it: they step back from the cursor
    void pickerClosed(int mx, int my) {
        for (auto& s : sp) if (s.loose <= 0 && !s.back && !s.flat) {
            const float dx = s.x - mx + .1f, dy = s.y - my + .1f, d = hypotf(dx, dy); if (d > 120) continue;
            s.x = mx + dx / d * 120; s.y = my + dy / d * 120; s.hunt = s.rear = 0; s.notice = 2;
        }
    }
    SpiderWin() { title = "Spider Solitaire"; icon = "spider"; w = FW + 8; h = FH + 20 + 22 + 28; x = 240; y = 40; deal(); }
    float heat() const { return k.done() / 52.f; }   // 0 at the deal, 1 at the win: how many spiders there are and how much they want you
    void deal(bool sure = false) { if (sure) k.dealSure(DR); else k.deal(DR); sp.clear(); holes.clear(); t = 0; next = 6; from = -1; bitten = won = counted = false; endT = 0; flown = 0; fly.on = false; trail.clear(); }
    static int px(int i) { return 11 + (i < Cards::FOUND ? i : i < Cards::TAB ? i + 1 : i - Cards::TAB) * KX; } static int py(int i) { return i < Cards::TAB ? 10 : 122; }
    int cy(int i, int j) const { int y_ = py(i); if (i < Cards::TAB) return y_; for (int q = 0; q < j; q++) y_ += Cards::up(k.p[i][q]) ? 21 : 6; return y_; }
    void played() { if (!counted) { counted = true; GS.spi[0]++; } sfx(900, 500, .03f, .08f, WV_NOISE); if (k.done() == 52) { won = true; endT = 0; for (auto& s : sp) { s.hunt = s.rear = s.stop = 0; s.tx = DR.r(40, FW - 40.f); s.ty = DR.r(140, FH - 40.f); } GS.spi[1]++; saveState(); sKey(); helperEvent("spider", "won"); trail.assign((size_t)FW * FH, 0xFF000000); } }
    void tidy() { bool any = true, did = false; while (any) { any = false; for (int i : { 1, 6, 7, 8, 9, 10, 11, 12 }) { int h_ = k.p[i].empty() ? -1 : k.home(i); if (h_ >= 0) { k.move(i, (int)k.p[i].size() - 1, h_); any = did = true; } } } if (did) played(); }
    void bite(int a, int b) { bitten = true; bx = a; by = b; endT = 0; from = -1; if (!counted) { counted = true; GS.spi[0]++; } GS.spi[2]++; saveState(); sfx(1800, 200, .12f, .25f, WV_SAW); sfx(200, 50, .7f, .25f, WV_SQR, .1f); helperEvent("spider", "bite"); }
    // mx, my: where the cursor is on the field, or -1 when it is somewhere safe
    void crawl(float dt, int mx, int my) {
        const float hot_ = heat(); t += dt; next -= dt; if (next <= 0) { next = std::max(4.5f, 8 - t / 60) * DR.r(.7f, 1.3f) * (1 - .72f * hot_); if ((int)sp.size() < std::min(4, 2 + (int)(t / 90)) + (int)(hot_ * 7)) { Spi s = {}; int e = DR.i(4); float u = DR.r(.12f, .88f), v = DR.r(.12f, .88f); auto side = [&](int q, float z, float& X, float& Y) { X = q == 0 ? -26.f : q == 1 ? FW + 26.f : z * FW; Y = q == 2 ? -26.f : q == 3 ? FH + 26.f : z * FH; }; side(e, u, s.x, s.y); side(e ^ 1, v, s.tx, s.ty); s.a = atan2f(s.ty - s.y, s.tx - s.x); s.r = DR.ch(.3f) ? DR.r(9.5f, 12) : DR.r(5.5f, 8); s.sp = 105 - s.r * 5; s.kind = DR.i(3); s.walk = s.stop = s.rear = s.hunt = 0; s.go = 1.2f; s.notice = 2; s.gone = false; sp.push_back(s); } }
        for (auto& s : sp) {
            if (s.loose > 0 || s.back) continue; float dx = mx - s.x, dy = my - s.y, d = mx < 0 ? 1e9f : hypotf(dx, dy); bool in = s.x > 0 && s.y > 0 && s.x < FW && s.y < FH; if (in && d < s.r * 1.25f + 2) { bite(mx, my); return; }
            float want = atan2f(s.ty - s.y, s.tx - s.x) + .5f * sinf(t * 1.7f + s.r * 9), v = s.sp; s.notice -= dt;
            if (s.rear > 0) { s.rear -= dt; v = 0; if (d < 1e8f) want = atan2f(dy, dx); if (s.rear <= 0) { s.hunt = 1.6f + 1.4f * hot_; sfx(500, 900, .08f, .06f, WV_SAW); } } else if (s.hunt > 0) { s.hunt -= dt; if (s.hunt <= 0 && d < 115 + 55 * hot_) s.hunt = .25f; if (d > 230 + 90 * hot_) s.hunt = 0; else { want = atan2f(dy, dx); v = 165 + 60 * hot_; } if (s.hunt <= 0) { s.notice = 5 - 3.5f * hot_; s.stop = .8f; } }   // it only lets go of a cursor that got away
            else { if (in && d < 105 + 75 * hot_ && s.notice <= 0) { if (DR.ch(.5f + .4f * hot_)) s.rear = .6f - .25f * hot_; s.notice = 1.5f - hot_; } if (s.stop > 0) { s.stop -= dt; v = 0; if (s.stop <= 0) s.go = DR.r(.5f, 1.6f); } else if ((s.go -= dt) <= 0) s.stop = DR.r(.15f, .7f); }
            float q = want - s.a; q -= TAU * floorf(q / TAU + .5f); if (v > 0 || s.rear > 0) s.a += clampv(q, (-5 - 3 * hot_) * dt, (5 + 3 * hot_) * dt); s.x += cosf(s.a) * v * dt; s.y += sinf(s.a) * v * dt; s.walk += v * dt / s.r * 1.5f; if (hypotf(s.tx - s.x, s.ty - s.y) < 14 || s.x < -40 || s.y < -40 || s.x > FW + 40 || s.y > FH + 40) s.gone = true;
        }
        sp.erase(std::remove_if(sp.begin(), sp.end(), [](const Spi& s) { return s.gone; }), sp.end());
    }
    // Leaving the window does not help: a spider that is after you breaks out, runs faster and does not give up for a while.
    // The desktop calls this for every frame, also when another window is in front. mx, my: the cursor on the desktop; safe: it is still on the card table
    static constexpr float LOOSE = 6, LOOSEV = 290, HOLD = 200;   // seconds, speed, and how far away the cursor must be before one gives up
    void stalk(float dt, int mx, int my, bool safe) {
        const int X = x + 4, Y = y + 44; for (auto& s : sp) if (s.loose > 0 || s.back || s.out) { s.x -= X - wasX; s.y -= Y - wasY; } wasX = X; wasY = Y; if (picker.open) { if (mx >= 0) { seeX = mx; seeY = my; } return; } if (bitten) return; if (won) for (auto& s : sp) if (s.loose > 0) { s.loose = 0; s.back = true; } const bool here = mx >= 0; if (won) tumble(dt, X, Y, mx, my, safe); if (here) { seeX = mx; seeY = my; }
        for (auto& s : sp) {
            if (s.loose <= 0 && !s.back) { if (won || safe || (s.hunt <= 0 && s.rear <= 0)) continue; s.loose = LOOSE; s.hunt = 1; s.rear = 0; s.was = true; sfx(300, 1400, .15f, .1f, WV_SAW); }
            const float dx = seeX - X - s.x, dy = seeY - Y - s.y; float want, v; if (s.loose > 0) { if (here && hypotf(dx, dy) < s.r * 1.25f + 2) { bite((int)(s.x + dx), (int)(s.y + dy)); mini = false; g_front = this; return; } s.loose -= dt; if (s.loose <= 0 && here && hypotf(dx, dy) < HOLD) s.loose = .25f; want = atan2f(dy, dx); v = LOOSEV + 70 * heat(); if (s.loose <= 0) { s.back = true; s.hunt = 0; } }
            else { if (mini) { s.gone = true; continue; } want = atan2f(clampv(s.y, 40.f, FH - 40.f) - s.y, clampv(s.x, 40.f, FW - 40.f) - s.x); v = won ? 340.f : 140.f; if (s.x > 20 && s.y > 20 && s.x < FW - 20 && s.y < FH - 20) { s.back = false; s.notice = 5; s.go = 1; s.stop = 0; continue; } }
            float q = want - s.a; q -= TAU * floorf(q / TAU + .5f); s.a += clampv(q, -9 * dt, 9 * dt); v *= .35f + .65f * std::max(0.f, cosf(q)); s.x += cosf(s.a) * v * dt; s.y += sinf(s.a) * v * dt; s.walk += v * dt / s.r * 1.5f;
            const bool in = s.x > 0 && s.y > 0 && s.x < FW && s.y < FH; if (s.was && !in && !mini) { if (holes.size() < 12) holes.push_back({ (int)clampv(s.x, 0.f, (float)FW), (int)clampv(s.y, 0.f, (float)FH), (u32)DR.i(1000) }); sfx(2600, 300, .12f, .2f, WV_NOISE); helperEvent("spider", "loose"); } s.was = in;
        }
        sp.erase(std::remove_if(sp.begin(), sp.end(), [](const Spi& s) { return s.gone; }), sp.end());
    }
    void drawLoose() { for (auto& s : sp) if (s.out) drawDead(s, x + 4, y + 44); else if (s.loose > 0 || s.back) drawSpider(s, x + 4, y + 44); }
    // ---- the dead ones are thrown around: by the cards, by each other and by a fast mouse
    static void knock(Spi& s, float vx, float vy) { s.vx = vx; s.vy = vy; s.spin = clampv(vx * .03f, -9.f, 9.f) + DR.r(-4, 4); s.rollv = (DR.i(2) ? 1 : -1) * DR.r(6, 15); s.hit = .3f; s.low = false; }
    void breakOut(Spi& s) { s.out = true; if (holes.size() < 12) holes.push_back({ (int)clampv(s.x, 0.f, (float)FW), (int)clampv(s.y, 0.f, (float)FH), (u32)DR.i(1000) }); sfx(2600, 300, .12f, .2f, WV_NOISE); }
    void tumble(float dt, int X, int Y, int mx, int my, bool safe) {
        if (dt <= 0) return; const float mvx = (mx - seeX) / dt, mvy = (my - seeY) / dt, mv = hypotf(mvx, mvy);
        if (mx >= 0 && mv > 250) for (auto& s : sp) if (s.flat && s.hit <= 0 && (s.out || (safe && !mini))) { const float ux = (float)(mx - seeX), uy = (float)(my - seeY), px_ = s.x + X - seeX, py_ = s.y + Y - seeY, u = clampv((px_ * ux + py_ * uy) / (ux * ux + uy * uy), 0.f, 1.f); if (hypotf(px_ - ux * u, py_ - uy * u) > s.r * 1.7f) continue; const float f = std::min(1.f, 700 / mv) * .8f; knock(s, mvx * f, mvy * f - 170); sfx(300, 120, .06f, .12f, WV_NOISE); }
        const int steps = (int)ceilf(dt * 120); const float d = dt / steps; for (int st = 0; st < steps; st++) {
            for (auto& s : sp) { if (!s.flat || (mini && !s.out)) continue; s.dead += d; s.hit -= d; s.curl = std::min(1.f, s.curl + d * 1.8f); s.vy += 900 * d; s.x += s.vx * d; s.y += s.vy * d; s.a += s.spin * d; s.roll += s.rollv * d;
                const float R = s.r * .85f, x0 = s.out ? -X + s.r : s.r, x1 = s.out ? SW - X - s.r : FW - s.r, y1 = (s.out ? (float)(SH - BAR - Y) : (float)FH) - R; s.low = false;
                if ((s.x < x0 && s.vx < 0) || (s.x > x1 && s.vx > 0)) { if (!s.out && fabsf(s.vx) > 180 && DR.ch(.6f)) { breakOut(s); continue; } s.x = clampv(s.x, x0, x1); s.vx *= -.55f; s.spin *= -.7f; }
                if (!s.out && s.y < s.r && s.vy < 0) { if (s.vy < -330 && DR.ch(.5f)) { breakOut(s); continue; } s.y = s.r; s.vy *= -.4f; }
                if (s.y < y1) continue; if (!s.out && s.vy > 480 && DR.ch(.35f)) { breakOut(s); continue; } s.y = y1; s.low = true;
                if (s.vy > 120) { sfx(220, 70, .05f, .1f * std::min(1.f, s.vy / 600), WV_NOISE); s.vy *= -.42f; s.vx *= .8f; s.spin = s.vx / s.r * .5f; s.rollv *= .6f; }
                else { s.vy = 0; s.vx -= s.vx * std::min(1.f, 5 * d); s.spin = s.vx / s.r * .6f; s.rollv -= s.rollv * std::min(1.f, 8 * d); if (fabsf(s.vx) < 45) { const float q = floorf(s.a / PI_ + .5f) * PI_, w = floorf(s.roll / TAU) * TAU + PI_, z = std::min(1.f, 9 * d); s.a += (q - s.a) * z; s.roll += (w - s.roll) * z; } } }   // they come to rest on their backs
            for (size_t i = 0; i < sp.size(); i++) for (size_t j = i + 1; j < sp.size(); j++) { Spi &a = sp[i], &b = sp[j]; if (!a.flat || !b.flat || a.out != b.out) continue; float dx = b.x - a.x, dy = b.y - a.y, l = hypotf(dx, dy); const float R = (a.r + b.r) * 1.05f; if (l >= R) continue; if (l < .1f) { dx = l = 1; dy = 0; } dx /= l; dy /= l; const float p = (R - l) * .25f, v = (b.vx - a.vx) * dx + (b.vy - a.vy) * dy; a.x -= dx * p; a.y -= dy * p; b.x += dx * p; b.y += dy * p; if (v < 0) { const float f = v * .7f; a.vx += dx * f; a.vy += dy * f; b.vx -= dx * f; b.vy -= dy * f; } }
        }
    }
    void drawHoles() {   // where they broke through the frame
        const Box o = SF->c; SF->c = meet({ x, y, w, h }, { 0, 0, SF->w, SF->h }); for (auto& q : holes) { const int X = x + 4 + q.x, Y = y + 44 + q.y; auto R = [&](float a, int k) { return hashf(((int)floorf(a / TAU * 11 + 22)) % 11, k, q.s); };
            for (int i = 0; i < 11; i++) { const float a = (i + .5f) / 11 * TAU, l = 15 + 17 * R(a, 2), b = a + .5f * (R(a, 3) - .5f), x1 = X + cosf(a) * l * .6f, y1 = Y + sinf(a) * l * .6f, x2 = X + cosf(b) * l, y2 = Y + sinf(b) * l; spiLine(X + 1.f, Y + 1.f, x1 + 1, y1 + 1, 0xF7F5EE, 1); spiLine(x1 + 1, y1 + 1, x2 + 1, y2 + 1, 0xF7F5EE, 1); spiLine((float)X, (float)Y, x1, y1, 0x101010, 1); spiLine(x1, y1, x2, y2, 0x101010, 1); }
            for (int j = -16; j <= 16; j++) for (int i = -16; i <= 16; i++) { const float l = hypotf((float)i, (float)j), r = 8 + 6 * R(atan2f((float)j, (float)i), 1); if (l < r) dot1(X + i, Y + j, l > r - 1.6f ? (i + j < 0 ? 0x2E2B28 : 0xF7F5EE) : 0x08060A); } } SF->c = o;
    }
    void bounce(float dt) {   // you know this one
        endT += dt; for (auto& s : sp) if (!s.flat && !s.aimed && !s.back) {   // they run in circles, and the one a card is aimed at freezes and looks up
            float q = atan2f(s.ty - s.y, s.tx - s.x) + .6f * sinf(endT * 9 + s.r * 7) - s.a; q -= TAU * floorf(q / TAU + .5f); s.a += clampv(q, -8 * dt, 8 * dt); s.x += cosf(s.a) * 150 * dt; s.y += sinf(s.a) * 150 * dt; s.walk += 150 * dt / s.r * 1.5f; if (hypotf(s.tx - s.x, s.ty - s.y) < 30) { s.tx = DR.r(40, FW - 40.f); s.ty = DR.r(140, FH - 40.f); } }
        if (endT < .6f || flown >= 52) return; Surf s = { trail.data(), FW, FH, { 0, 0, FW, FH } }, *o = SF; SF = &s; for (float q = 0; q < dt; q += 1 / 90.f) { if (!fly.on) { if (flown >= 52) break; int f = Cards::FOUND + flown % 4; fly = { (float)px(f), (float)py(f), (DR.i(2) ? 1.f : -1.f) * DR.r(90, 330), DR.r(-160, 40), (u8)(k.p[f][12 - flown / 4]), true };
                for (auto& e : sp) if (!e.flat && !e.back && e.x > 10 && e.y > 10 && e.x < FW - 10 && e.y < FH - 10) { const float fall = std::min(e.y - KH * .6f, FH - KH - 4.f) - fly.y, v = fall < 40 ? 400.f : DR.r(60, 220), sec = (v + sqrtf(std::max(0.f, v * v + 1800 * fall))) / 900; fly.vy = -v; fly.vx = (e.x - KW / 2.f - fly.x) / sec; e.aimed = true; e.rear = 1; break; } }
            fly.vy += 900 / 90.f; fly.x += fly.vx / 90; fly.y += fly.vy / 90;
            for (auto& e : sp) if (e.flat && !e.out && e.hit <= 0 && e.x > fly.x - 4 && e.x < fly.x + KW + 4 && e.y > fly.y - 4 && e.y < fly.y + KH + 4) { knock(e, fly.vx * DR.r(.7f, 1.3f) + (e.x - fly.x - KW / 2.f) * 3, std::min(fly.vy * .3f, 0.f) - DR.r(120, 380)); sfx(400, 120, .06f, .12f, WV_NOISE); }   // a dead one is kicked along
            if (fly.vy > 0) for (auto& e : sp) if (!e.flat && !e.back && e.x > fly.x && e.x < fly.x + KW && e.y > fly.y && e.y < fly.y + KH) { e.flat = true; e.aimed = false; e.rear = e.hunt = 0; knock(e, fly.vx * .9f + (e.x - fly.x - KW / 2.f) * 4, -DR.r(260, 460)); if (fabsf(fly.vx) < 90) fly.vx = (e.x < FW / 2 ? 1 : -1) * 130.f; sfx(700, 90, .16f, .25f, WV_NOISE); sfx(260, 60, .12f, .2f, WV_SQR, .02f); } if (fly.y > FH - KH && fly.vy > 0) { fly.y = (float)FH - KH; fly.vy *= -.78f; } putCard((int)fly.x, (int)fly.y, fly.c); if (fly.x < -KW || fly.x > FW) { fly.on = false; flown++; for (auto& e : sp) { e.aimed = false; e.rear = 0; } } } SF = o;
    }
    static void web(int x, int y, int sx, int sy) { for (int i = 0; i < 5; i++) { float a = i * TAU / 16; spiLine((float)x, (float)y, x + sx * 58 * cosf(a), y + sy * 58 * sinf(a), 0x6FA58A, 1); } for (int q = 1; q < 6; q++) for (int i = 0; i < 4; i++) { float a = i * TAU / 16, b = a + TAU / 16, m = (a + b) / 2, r = q * 11.f; spiLine(x + sx * r * cosf(a), y + sy * r * sinf(a), x + sx * r * .88f * cosf(m), y + sy * r * .88f * sinf(m), 0x6FA58A, 1); spiLine(x + sx * r * .88f * cosf(m), y + sy * r * .88f * sinf(m), x + sx * r * cosf(b), y + sy * r * sinf(b), 0x6FA58A, 1); } }
    void run(Box c, bool act) override {
        int nx; if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "Deal (F2)", [] { if (auto* m = findW<SpiderWin>()) m->deal(); } }, { "Undo (Backspace)", [] { if (auto* m = findW<SpiderWin>()) if (!m->bitten && !m->won) m->k.undo(); } }, { "Dev: a deal that can be won", [] { if (auto* m = findW<SpiderWin>()) m->deal(true); } } });
        const int sx = nx; if (barWord(sx, c.y + 1, "Settings", nx)) openMenu(sx, c.y + 19, { { "Card back...", [] { if (auto* m = findW<SpiderWin>()) m->picker.open = true; } } });
        helpWord(nx, c.y + 1, "spider", "Spider Solitaire", "Build each suit from ace to king at the top. Below, go down in red and black.\n\nDo not touch the spiders. If one lifts its front legs, it has seen you. Move away. Do not leave the window. They can leave it too, and out there they are faster.\n\nThey do not want you to win. The more cards are home, the more of them come.", nx);
        if (picker.open) {   // the game stands still below the panel, and only the panel gets the mouse and the keys
            const Inp real = IN_; IN_ = Inp(); table(c, false); IN_ = real; const Box f = BackPicker::place(c.x, c.y + 20, FW, FH); ClipTo k({ c.x, c.y + 20, FW, FH });
            picker.run(f, act); if (!picker.open) pickerClosed(IN_.mx - c.x, IN_.my - c.y - 20);
        } else table(c, act);
    }
    void table(Box c, bool act) {
        const int X = c.x, Y = c.y + 20; Box F = { X, Y, FW, FH }; bool in = hot(F); if (act) { if (keyHit(VK_F2)) deal(); if (keyHit(VK_BACK) && !bitten && !won && from < 0) k.undo(); }
        int mx = in ? IN_.mx - X : -1, my = in ? IN_.my - Y : -1; if (mx >= 0) { lx = mx; ly = my; } float dt = act ? std::min(g_dt, .1f) : 0; if (won) bounce(dt); else if (bitten) endT += dt; else for (float q = dt; q > 0 && !bitten; q -= 1 / 60.f) crawl(std::min(q, 1 / 60.f), mx, my);
        if (act && !bitten && !won && in && IN_.rpress && from < 0) tidy();
        if (act && !bitten && !won && in && IN_.press && from < 0) for (int i = 0; i < Cards::PILES; i++) {
            Box b0 = { px(i), py(i), KW, KH }; if (i == Cards::STOCK) { if (b0.in(mx, my) && k.draw()) { played(); break; } continue; } bool hit = false; for (int j = (int)k.p[i].size(); j-- > 0 && !hit;) { if (i < Cards::TAB && j + 1 < (int)k.p[i].size()) break; if (!Box{ px(i), cy(i, j), KW, KH }.in(mx, my)) continue; hit = true; if (!Cards::up(k.p[i][j])) break; if (IN_.dbl && j + 1 == (int)k.p[i].size() && (i == Cards::WASTE || i >= Cards::TAB)) { int h_ = k.home(i); if (h_ >= 0) { k.move(i, j, h_); played(); break; } } from = i; idx = j; gx = mx - px(i); gy = my - cy(i, j); g_drag = this; } if (hit) break; }
        if (from >= 0 && !IN_.down) { int best = -1, ba = 0; for (int i = Cards::FOUND; i < Cards::PILES; i++) { int n = (int)k.p[i].size(); Box o = meet({ lx - gx, ly - gy, KW, KH }, { px(i), cy(i, std::max(0, n - 1)), KW, i >= Cards::TAB ? KH + 30 : KH }); if (o.w > 0 && o.h > 0 && o.w * o.h > ba && k.may(from, idx, i)) { ba = o.w * o.h; best = i; } } int f = from; from = -1; if (best >= 0 && in) { k.move(f, idx, best); played(); } }
        // the table
        { ClipTo kk(F); for (int j = 0; j < FH; j++) for (int i = 0; i < FW; i++) dot1(X + i, Y + j, (i + j * 3) % 7 == 0 && (i ^ j) & 2 ? 0x0B5A38 : 0x0E6440); web(X, Y + FH - 1, 1, -1); web(X + FW - 1, Y + FH - 1, -1, -1);
          for (int i = 0; i < Cards::PILES; i++) { int x0 = X + px(i), y0 = Y + py(i), n = (int)k.p[i].size(); if (from == i) n = idx; if (i != Cards::WASTE) { lineB(x0, y0, KW, KH, 0x094A2E); lineB(x0 + 1, y0 + 1, KW, KH, 0x2C8860); if (i == Cards::STOCK) for (int q = 0; q < 360; q += 3) for (int e = 0; e < 3; e++) dot1(x0 + KW / 2 + (int)((17 + e) * cosf(q * TAU / 360)), y0 + KH / 2 + (int)((17 + e) * sinf(q * TAU / 360)), 0x2C8860); } if (won && i < Cards::TAB && i >= Cards::FOUND) { n = 13 - (flown + (fly.on ? 1 : 0) + 3 - (i - Cards::FOUND)) / 4; } int a = i < Cards::TAB ? std::max(0, n - 1) : 0; if (i == Cards::STOCK && n > 1) for (int q = std::min(3, n / 9 + 1); q > 0; q--) putCard(x0 - q * 2 + 2, y0 - q + 1, 0); for (int j = a; j < n; j++) putCard(x0, Y + cy(i, j), k.p[i][j]); }
          if (won) { for (int j = 0; j < FH; j++) for (int i = 0; i < FW; i++) { u32 q = trail[(size_t)j * FW + i]; if (q != 0xFF000000) dot1(X + i, Y + j, q); } for (auto& e : sp) if (e.flat && !e.out) drawDead(e, X, Y); if (flown >= 52) { int n = 0; for (auto& e : sp) n += e.flat; const str s = !n ? "YOU WIN. THE SPIDERS LEFT." : n == 1 ? "YOU WIN. ONE SPIDER DID NOT." : "YOU WIN. " + num(n) + " SPIDERS DID NOT."; int tw = textW(face(TF_UI, 24, true), s); fillB(X + FW / 2 - tw / 2 - 12, Y + 226, tw + 24, 40, 0x0A3A24); text(face(TF_UI, 24, true), X + FW / 2 - tw / 2, Y + 234, s, 0xFFE070); } }
          if (from >= 0) for (int j = idx; j < (int)k.p[from].size(); j++) { int x0 = X + lx - gx, y0 = Y + ly - gy + (j - idx) * 21; if (j == idx) ditherB(x0 + 4, y0 + 5, KW, KH + ((int)k.p[from].size() - 1 - idx) * 21, 0x06140C); putCard(x0, y0, k.p[from][j]); }
          drawHoles(); for (auto& s : sp) if (s.loose <= 0 && !s.back && !s.flat) drawSpider(s, X, Y);
          if (bitten) {   // the cursor, after the bite
              float z = sat(endT * 1.6f); ditherB(X, Y, FW, FH, 0x30080C); int x0 = X + FW / 2 - 150, y0 = Y + 130; bevel(x0, y0, 300, 196, false); bevel(x0 + 14, y0 + 14, 92, 128, true, 0xFFFFFF); static const char* const A[] = { "X", "XX", "X.X", "X..X", "X...X", "X....X", "X.....X", "X......X", "X.......X", "X........X", "X.....XXXXX", "X..X..X", "X.XX..X", "XX  X..X", "X   X..X", "     X..X", "     X..X", "      XX" };
              const float th = 1 + .18f * sinf(endT * 9) * z; for (int j = 0; j < 122; j++) for (int i = 0; i < 86; i++) { float u = i - 40.f, v = j - 50.f, l = hypotf(u, v) / (30 * th), m = l < 1 ? 1 - .5f * z * (1 - l) * (1 - l) * 1.6f : 1; int a = (int)floorf((40 + u * m - 12) / 6), b = (int)floorf((50 + v * m - 7) / 6); if (b < 0 || b > 17 || a < 0 || a >= (int)strlen(A[b]) || A[b][a] == ' ') continue; u32 co = A[b][a] == 'X' ? 0x101010 : mixu(0xF4F4F4, l < .45f ? 0xC01830 : 0xF08070, z * sat(1.15f - l)); if (A[b][a] == '.') for (int e = -1; e <= 1; e += 2) if ((u - e * 5) * (u - e * 5) + (v + 1) * (v + 1) < 5) co = 0x400008; dot1(x0 + 17 + i, y0 + 17 + j, co); }
              Face& B = face(TF_UI, 24, true); text(B, x0 + 120, y0 + 18, "GAME OVER", 0xA01020); int yy = y0 + 56; for (auto& l : wrapText(UI(), "A spider bit your cursor. It is swelling up. You can not play cards like this.", 168)) { ut(x0 + 120, yy, l); yy += 16; } ut(x0 + 120, y0 + 126, num(k.done()) + " of 52 cards home"); if (button(x0 + 95, y0 + 156, 110, 26, "New cursor") || (act && endT > .7f && keyHit(VK_RETURN))) deal(); } }
        int s = (int)t; str l = "Time " + num(s / 60) + (s % 60 < 10 ? ":0" : ":") + num(s % 60) + "    Home " + num(k.done()) + " of 52", r = "Won " + num(GS.spi[1]) + "   Bitten " + num(GS.spi[2]); ut(X + 8, Y + FH + 6, l); ut(X + FW - 8 - textW(UI(), r), Y + FH + 6, r);
    }
};

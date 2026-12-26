// hateris.h - Hateris. The game with the falling pieces, except that somebody who hates you made the pieces.
// Each one is rolled at random in a field of 4 x 4 and must have a gap in it, or it is thrown away and rolled again.
#pragma once

static const char* const DUMB_NAMES = "The Regret|Gary|Left Gary|Wet Corner|The Landlord|Two Chairs|Bad Tooth|Stairs (broken)|Cousin of L|Not a T|The Divorce|Half a Table|Tuesday|A Comb|Soup|The Fence|Dial-up|Ex-square|Gravel|Debbie|Some Holes|My Knee|The Parking Lot|Almost|Two Friends (fighting)|Cheese|The Committee|A Mistake|Hotel Balcony|S, but worse|Uncle|Loose Change|The Reason|Dental Plan|Yes and No|This Again";
struct Dumb {
    u16 m = 0; int c = 0; str name;                          // which of the 16 cells, the color, what it is called
    static bool on(u16 m, int x, int y) { return m >> (y * 4 + x) & 1; }
    bool on(int x, int y) const { return on(m, x, y); }
    static int cells(u16 m) { int n = 0; for (int i = 0; i < 16; i++) n += m >> i & 1; return n; }
    // a gap: something empty between two cells of the same row or column
    static bool gap(u16 m) {
        for (int k = 0; k < 4; k++) for (int a = 0; a < 2; a++) for (int b = a + 2; b < 4; b++) for (int e = a + 1; e < b; e++)
            if ((on(m, a, k) && on(m, b, k) && !on(m, e, k)) || (on(m, k, a) && on(m, k, b) && !on(m, k, e))) return true;
        return false;
    }
    static Dumb roll(Rng& g) {
        Dumb d; const float full = g.r(.24f, .46f);
        do { d.m = 0; for (int i = 0; i < 16; i++) if (g.ch(full)) d.m |= 1 << i; } while (cells(d.m) < 3 || cells(d.m) > 5 || !gap(d.m));   // with 6 or 7 cells nobody ever fills a row
        d.c = g.i(7); d.name = pick(DUMB_NAMES, g); return d;
    }
    Dumb turned() const { Dumb d = *this; d.m = 0; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (on(x, y)) d.m |= 1 << (x * 4 + 3 - y); return d; }
};
struct HatePit {   // the rules, without a window
    static const int BW = 10, BH = 20;
    u8 cell[BH][BW] = {}; Dumb cur, next; int px = 3, py = 0, score = 0, lines = 0, pieces = 0; bool over = false; std::vector<int> full;
    void start(Rng& g) { *this = HatePit(); next = Dumb::roll(g); spawn(g); }
    int level() const { return 1 + pieces / 14; }
    float wait() const { return std::max(.07f, .80f * powf(.86f, (float)level() - 1)); }
    bool fits(const Dumb& d, int X, int Y) const { for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (d.on(x, y)) { const int a = X + x, b = Y + y; if (a < 0 || a >= BW || b >= BH || (b >= 0 && cell[b][a])) return false; } return true; }
    void spawn(Rng& g) { cur = next; next = Dumb::roll(g); px = 3; py = 0; while (py > -3 && !(cur.m >> (-py * 4) & 15)) py--; if (!fits(cur, px, py)) over = true; pieces++; }
    bool move(int dx, int dy) { if (over || !fits(cur, px + dx, py + dy)) return false; px += dx; py += dy; return true; }
    bool turn() { if (over) return false; const Dumb d = cur.turned(); for (int k : { 0, -1, 1, -2, 2 }) if (fits(d, px + k, py)) { cur = d; px += k; return true; } if (fits(d, px, py - 1)) { cur = d; py--; return true; } return false; }
    int landing() const { int y = py; while (fits(cur, px, y + 1)) y++; return y; }
    void lock() {   // it stays. full: the rows that are done, until clear() takes them away
        for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (cur.on(x, y)) { if (py + y < 0) over = true; else cell[py + y][px + x] = (u8)(cur.c + 1); }
        full.clear(); for (int y = 0; y < BH; y++) { bool all = true; for (int x = 0; x < BW; x++) all &= cell[y][x] != 0; if (all) full.push_back(y); }
    }
    void clear() { const int n = (int)full.size(); for (int r : full) { for (int y = r; y > 0; y--) memcpy(cell[y], cell[y - 1], BW); memset(cell[0], 0, BW); } lines += n; score += 100 * n * n; full.clear(); }
    int holes() const { int n = 0; for (int x = 0; x < BW; x++) { bool roof = false; for (int y = 0; y < BH; y++) { roof |= cell[y][x] != 0; n += roof && !cell[y][x]; } } return n; }
};

// one block of a piece, n dots wide; color 7 is a dead one
static void hateBlock(int x, int y, int n, int c) {
    static const u32 K[8][3] = { { 0xFF9090, IR, IM }, { 0xFFFFC0, IY, IO }, { 0x90FF90, IG, IE }, { 0x9090FF, IB, IN9 }, { 0xE0FFFF, IC, IT }, { 0xFFB0FF, IP, IU }, { IW, IS, ID }, { IS, ID, 0x404040 } };
    const int edge = n > 24 ? 4 : n > 16 ? 3 : 2;
    fillB(x, y, n, n, IK); fillB(x, y, n - 1, n - 1, K[c][1]);
    for (int i = 0; i < edge; i++) {
        const int len = n - 1 - i * 2, far_ = n - 2 - i;
        fillB(x + i, y + i, len, 1, K[c][0]); fillB(x + i, y + i, 1, len, K[c][0]); fillB(x + i, y + far_, len, 1, K[c][2]); fillB(x + far_, y + i, 1, len, K[c][2]);
    }
}
#include "hatead.h"

struct HaterisWin : Win {
    enum { READY, PLAY, FLASH, OVER };
    const int C = SH >= 600 ? 24 : 19;                       // the size of a cell
    HatePit pit; int st = READY; bool paused = false, best = false, hard = false, turnHeld = false, sideHeld[2] = {}; float fall = 0, tst = 0, side[2] = {}; str note = "You liked the old pieces. We changed them. You are welcome.";
    const HateAd ad{ HatePit::BW * C, HatePit::BH * C };
    HaterisWin() { title = "Hateris"; icon = "hateris"; w = HatePit::BW * C + 174; h = HatePit::BH * C + 64; }
    ~HaterisWin() { memset(HELD, 0, sizeof HELD); }
    void fresh() {
        if (GS.hateLines > 0) achieve(ACH_HATERIS_ROW);      // did it before there was a trophy for it
        pit.start(DR); st = PLAY; paused = best = false; fall = tst = 0; hard = HELD[VK_DOWN] || HELD['S']; note = "This one is called " + pit.cur.name + "."; GS.hatePlays++;
    }
    void piece() { pit.spawn(DR); fall = 0; if (pit.over) { end(); return; } st = PLAY; note = DR.ch(.3f) ? pick("It was made for somebody else.|You can turn it. It will not help.|It has a gap where you need it to be full.|We rolled this one twice to be sure.|There is no good place. There are only places.|Somebody approved this shape.|It is not broken. It came like this.|The hole is a feature.", DR) : "This one is called " + pit.cur.name + "."; }
    void end() {
        st = OVER; tst = 0; best = pit.score > GS.hateTop; GS.hateTop = std::max(GS.hateTop, pit.score); GS.hateLines = std::max(GS.hateLines, pit.lines); saveState(); sfx(300, 60, .8f, .18f, WV_SAW); sfx(160, 40, .9f, .14f, WV_SQR, .1f);
        note = "You left " + num(pit.holes()) + " holes. They were there before you."; helperEvent("hateris", num(pit.lines));
    }
    void land() {
        const int was = pit.holes(); pit.lock(); hard = true; sfx(140, 60, .07f, .2f, WV_NOISE); sfx(110, 70, .06f, .12f, WV_SQR);
        if (pit.over) { end(); return; }
        if (!pit.full.empty()) { st = FLASH; tst = 0; achieve(ACH_HATERIS_ROW); for (int i = 0; i < (int)pit.full.size() + 1; i++) sfx(500.f + i * 160, 520.f + i * 170, .12f, .12f, WV_SQR, i * .08f); return; }
        const int more = pit.holes() - was; piece(); if (st == PLAY && more > 3 && DR.ch(.5f)) note = "That made " + num(more) + " new holes. Thank you.";
    }
    void keys() {
        auto held = [](int a, int b) { return HELD[a] || HELD[b]; };
        for (int s = 0; s < 2; s++) {                        // left and right: at once, and then quickly while the key is down
            const int a = s ? VK_RIGHT : VK_LEFT, b = s ? 'D' : 'A', d = s ? 1 : -1; int hits = 0; while (keyHit(a) || keyHit(b)) hits++;
            if (!sideHeld[s]) for (; hits > 0; hits--) if (pit.move(d, 0)) sfx(700, 640, .02f, .06f, WV_SQR);
            sideHeld[s] = held(a, b); side[s] = sideHeld[s] ? side[s] + g_dt : 0; while (side[s] > .20f) { side[s] -= .045f; pit.move(d, 0); }
        }
        bool t = false; while (keyHit(VK_UP) || keyHit('W')) t = true; if (t && !turnHeld) { const bool ok = pit.turn(); sfx(ok ? 900.f : 200.f, ok ? 1200.f : 160.f, .03f, .07f, WV_SQR); } turnHeld = held(VK_UP, 'W');
        int down = 0; while (keyHit(VK_DOWN) || keyHit('S')) down++; if (!held(VK_DOWN, 'S')) hard = false; if (down && !hard) fall = std::max(fall, pit.wait());
        if (keyHit(VK_SPACE)) { pit.py = pit.landing(); land(); }
    }
    void step() {
        const float dt = std::min(g_dt, .1f); tst += dt;
        if (st == FLASH && tst > .36f) { pit.clear(); piece(); return; }
        if (st != PLAY) return;
        keys(); if (st != PLAY) return;
        const bool quick = (HELD[VK_DOWN] || HELD['S']) && !hard; const float w8 = quick ? std::min(.04f, pit.wait()) : pit.wait(); fall += dt;
        while (st == PLAY && fall >= w8) { fall -= w8; if (!pit.move(0, 1)) land(); }
    }
    // ---- pictures
    void field(int x, int y, const char* s, int v) const { ut(x, y + 4, s); const str t = num(v); bevel(x + 54, y, 78, 20, true, 0); ut(x + 126 - textW(UIB(), t), y + 5, t, IG, true); }
    void box(int X, int Y, const std::vector<str>& l) const { const int bw = std::min(HatePit::BW * C - 12, 176), bh = (int)l.size() * 16 + 18, x = X + (HatePit::BW * C - bw) / 2, y = Y + (HatePit::BH * C - bh) / 2; bevel(x, y, bw, bh, false); for (size_t i = 0; i < l.size(); i++) { const str s = fitText(i ? UI() : UIB(), l[i], bw - 10); ut(x + (bw - textW(i ? UI() : UIB(), s)) / 2, y + 11 + (int)i * 16, s, U_INK, !i); } }
    void run(Box c, bool act) override {
        if (act) {
            const bool enter = keyHit(VK_RETURN); if (keyHit(VK_F2)) fresh();
            if (enter && (st == READY || (st == OVER && tst > .5f))) fresh();
            if (keyHit('P') && (st == PLAY || st == FLASH)) paused = !paused;
            if (!paused) step();
            IN_.ch.clear();
        }
        int nx; if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New game (F2)", [] { if (auto* m = findW<HaterisWin>()) m->fresh(); } }, { "Pause (P)", [] { if (auto* m = findW<HaterisWin>()) if (m->st == PLAY) m->paused = !m->paused; } } });
        helpWord(nx, c.y + 1, "hateris", "Hateris", "Fill a row and it goes away.\n\nThe pieces are rolled in a field of 4 x 4. Each one has a gap in it. This was checked.\n\nLeft and right move, up turns, down is faster, Space gives up on this piece.", nx);
        const int X = c.x + 8, Y = c.y + 25, W = HatePit::BW * C, H = HatePit::BH * C; bevel(X - 3, Y - 3, W + 6, H + 6, true, 0);
        for (int y = 0; y < HatePit::BH; y++) for (int x = 0; x < HatePit::BW; x++) if (!pit.cell[y][x]) dot1(X + x * C + C / 2, Y + y * C + C / 2, 0x404040);
        { ClipTo k({ X, Y, W, H }); const bool blind = paused || !act;   // nobody plans in a pause
            const int gray = st == OVER ? HatePit::BH - (int)(tst * 30) : HatePit::BH;
            for (int y = 0; y < HatePit::BH; y++) for (int x = 0; x < HatePit::BW; x++) { const int v = pit.cell[y][x]; if (!v) continue; const bool done = st == FLASH && std::find(pit.full.begin(), pit.full.end(), y) != pit.full.end(); if (done && fmodf(tst, .12f) < .06f) fillB(X + x * C, Y + y * C, C, C, 0xFFFFFF); else hateBlock(X + x * C, Y + y * C, C, y >= gray ? 7 : v - 1); }
            if (st == PLAY && !blind) { const int g = pit.landing(); for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (pit.cur.on(x, y)) { const int a = X + (pit.px + x) * C, b = Y + (g + y) * C; for (int i = 0; i < C - 1; i += 2) { dot1(a + i, b, ID); dot1(a + i, b + C - 2, ID); dot1(a, b + i, ID); dot1(a + C - 2, b + i, ID); } } }
            if (st == PLAY) for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (pit.cur.on(x, y)) hateBlock(X + (pit.px + x) * C, Y + (pit.py + y) * C, C, pit.cur.c);
            if (st == READY) ad.draw(X, Y, g_now);
            else if (st == OVER && tst > .8f) box(X, Y, { "It is full", "", num(pit.score) + (best ? " points. A record!" : " points"), pit.lines ? num(pit.lines) + (pit.lines == 1 ? " row. One." : " rows, somehow") : str("0 rows. Normal."), "", "Enter: again" });
            else if (paused) box(X, Y, { "Paused", "", "They are still like that." }); else if (!act && st == PLAY) ditherB(X, Y, W, H, 0);
        }
        const int R = X + W + 14; ut(R, Y, "Next, sorry:", U_INK, true); const int k = 20; bevel(R, Y + 16, 132, 4 * k + 12, true, 0);
        if (st != READY) { int a = 4, b = -1, d = 4, e = -1; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (pit.next.on(x, y)) { a = std::min(a, x); b = std::max(b, x); d = std::min(d, y); e = std::max(e, y); } const int ox = R + (132 - (b - a + 1) * k) / 2 - a * k, oy = Y + 16 + (4 * k + 12 - (e - d + 1) * k) / 2 - d * k; for (int y = 0; y < 4; y++) for (int x = 0; x < 4; x++) if (pit.next.on(x, y)) hateBlock(ox + x * k, oy + y * k, k, pit.next.c); ut(R, Y + 112, fitText(UI(), pit.next.name, 132)); }
        field(R, Y + 138, "Score", pit.score); field(R, Y + 162, "Rows", pit.lines); field(R, Y + 186, "Level", pit.level()); field(R, Y + 210, "Best", GS.hateTop);
        int y = Y + 246; for (auto& l : wrapText(UI(), note, 134)) { ut(R, y, l); y += 15; }
    }
};

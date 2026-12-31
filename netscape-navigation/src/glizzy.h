// glizzy.h - Glizzy's World of Rizz & Holes: the window, its pages, the putter, sounds, and what he says after a hole.
// The rules and the courses are in glizzy_play.h, the look of a course in glizzy_draw.h, he and the title in glizzy_art.h.
#pragma once
#include "glizzy_draw.h"
#include "glizzy_art.h"

// after a hole: in one putt, better than par, exactly at par, and out of rizz
static const char* const GLIZZY_ONE = "One putt. I did not even look. I looked a little.|Hole in one. Put that on my story.|That was not luck, digga. That was hair.|One. My barber will hear about this.";
static const char* const GLIZZY_GOOD = "Easy. I was not even warm, and I am wearing the jacket.|Rizz saved. I will need it for the train inspector.|Clean. Like the shoes. Do not step on the shoes.|Did somebody film that? Somebody has to have filmed that.|My cousin plays golf for real. He is worse.";
static const char* const GLIZZY_PAR = "Was close. It was planned that it was close.|I let the hole feel safe first.|All the rizz is gone, but I still have the jacket.|Nobody saw that. Good.";
static const char* const GLIZZY_OUT = "The hole is broken. I will write a review.|My battery was at 2 percent. The phone, not me.|It is the shoes. They are too clean for this.|I was sweating. It is July.|Do not tell anybody in the park.";
static const char* const GLIZZY_DONE = "All nine. Mom has kept the food warm. She is on the phone with your mom.";
static const char* const GLIZZY_HELP = "Click the ball, pull the mouse back and let go. The further back, the harder. The ball goes the other way. A right-click lets it go without a putt.\n\nEvery hole gives you its par in rizz, and every putt costs 1. What you save goes with you to the next hole. At 0 rizz the evening is over. A gold chain is worth 1 rizz.\n\nThe small pictures are for practice: one hole, any hole.\n\nEsc goes back, F2 starts again.";

struct GlizzyWin : Win {
    enum Page { TITLE, MENU_, PLAY, CARD, OVER_ }; static const int DOT = 2, VW = gz::W * DOT, VH = gz::H * DOT; static constexpr float REACH = 60;      // REACH: how many dots of pulling are all of the power
    std::shared_ptr<gz::Art> art = gz::art(); std::unique_ptr<gz::Game> g; gz::Layer L{ gz::W, gz::H }; Page page = TITLE; Box at_ = {}; float t = 0, pageT = 0, dt_ = 0, sayT = 0, musicAt = 0, hit[16] = {}, px = 0, py = 0; int players = 1, beat = 0, pickd = -1; bool pulling = false, more = false, record = false, still_ = false; str said;

    GlizzyWin() { title = "Glizzy's World of Rizz & Holes"; icon = "glizzy"; w = VW + 8; h = VH + 48; }
    void turnTo(Page p) { page = p; pageT = 0; pulling = false; IN_.press = false; }
    void say(const str& s, float secs = 2.4f) { said = s; sayT = secs; }
    void begin(int from = -1) { if (art->ok < 2) return; pickd = from; g = std::make_unique<gz::Game>(art->holes, from < 0 ? players : 1, from); record = false; turnTo(PLAY); arrived(); }
    void arrived() { std::fill(hit, hit + 16, 0.f); say(g->map ? "Second part. Same rizz." : art->holes[g->hole].tip, 6); tune({ 67, 71, 74 }, .06f, .10f, .09f); }

    // ---- sounds
    static void tune(std::initializer_list<int> n, float step, float len, float vol, int wave = WV_SQR) { int i = 0; for (int k : n) sfx(midiHz(k), midiHz(k), len, vol, wave, step * i++); }
    void events(int e) {
        using namespace gz; const float v = g->b.speed(), loud = clampv(v / 9, .15f, 1.f);
        if (e & E_RAIL) { sfx(520, 380, .045f, .22f * loud, WV_TRI); sfx(1800, 700, .02f, .10f * loud, WV_NOISE); } if (e & E_LAND) sfx(170, 90, .09f, .20f, WV_TRI); if (e & E_POT) { sfx(300, 900, .12f, .13f, WV_SQR); sfx(1300, 1200, .25f, .06f, WV_FM); if (g->b.pot >= 0 && g->b.pot < 16) hit[g->b.pot] = 1; }
        if (e & E_KNIFE) { sfx(3000, 1700, .16f, .13f, WV_FM); sfx(4200, 2600, .07f, .08f, WV_NOISE); } if (e & E_TRAIN) { sfx(554, 554, .10f, .12f, WV_SQR); sfx(415, 415, .28f, .12f, WV_SQR, .11f); } if (e & E_DOOR) sfx(110, 70, .14f, .3f, WV_TRI); if (e & E_STICK) { sfx(260, 90, .18f, .16f, WV_SINE); } if (e & E_LIP) { sfx(700, 900, .06f, .1f, WV_SQR); say("Too fast. It saw the hole and left."); }
        if (e & E_CHAIN) { tune({ 84, 88, 91, 96 }, .045f, .12f, .10f); say("Real gold! +1 rizz"); } if (e & E_PIPE) { sfx(900, 90, .5f, .16f, WV_SINE); } if (e & E_OUT) { sfx(90, 700, .22f, .16f, WV_SINE); sfx(2000, 500, .1f, .1f, WV_NOISE); } if (e & E_GONE) { sfx(1200, 60, 1.1f, .12f, WV_SINE); say("It is in space now. We have another one."); }
        if (e & E_NOPE) { sfx(120, 100, .35f, .25f, WV_SAW); sfx(90, 80, .4f, .2f, WV_SAW, .3f); say(pick("\"Not tonight.\"|\"Not with those shoes.\"|\"Who are you with?\"|\"Private party.\"", DR)); } if (e & E_CUP) { sfx(300, 140, .16f, .22f, WV_TRI); tune({ 72, 76, 79, 84 }, .07f, .16f, .11f); }
    }
    void music(float dt) {                                  // bouncy and a bit too happy, with the bass of a parked car under it
        if (!GS.music || still_) return; musicAt -= dt; if (musicAt > 0) return; const float step = .112f; musicAt = std::max(.02f, musicAt + step); static const int ROOT[8] = { 45, 45, 41, 41, 48, 48, 43, 43 }; static const int ARP[8][3] = { { 69, 72, 76 }, { 69, 72, 76 }, { 65, 69, 72 }, { 65, 69, 72 }, { 67, 72, 76 }, { 67, 72, 76 }, { 67, 71, 74 }, { 67, 71, 74 } }; static const int LEAD[32] = { 81, 0, 84, 0, 88, 0, 86, 84, 0, 81, 0, 84, 81, 0, 79, 0, 77, 0, 81, 0, 84, 0, 83, 81, 0, 79, 0, 83, 79, 0, 74, 0 };
        const int bar = beat / 16 % 8, k = beat % 16; const bool full = beat / 128 & 1; if (k % 2 == 0) { const int n = ARP[bar][(k / 2 + bar) % 3]; sfx(midiHz(n), midiHz(n), .09f, .026f, WV_SQR); } if (k == 0 || k == 6 || k == 11) { sfx(midiHz(ROOT[bar]), midiHz(ROOT[bar] - 12), .26f, .13f, WV_SINE); } if (k == 8) sfx(1600, 900, .07f, .045f, WV_NOISE); if (k % 4 == 2 || (full && k % 2) || k > 13) sfx(8000, 6000, .02f, .022f, WV_NOISE); if (full || page == TITLE) if (const int n = LEAD[beat % 32]) { sfx(midiHz(n), midiHz(n), .13f, .030f, WV_TRI); } beat++;
    }

    // ---- the pointer in dots of the game, and the putt
    float mx() const { return (IN_.mx - at_.x) / (float)DOT; } float my() const { return (IN_.my - at_.y) / (float)DOT; } bool here = false;      // here: the pointer is over the picture
    bool over(Box b) const { return here && b.in((int)floorf(mx()), (int)floorf(my())); }
    const gz::Stage& stage() const { return art->st[g->hole][g->map]; }
    Pt ballAt() const { const gz::View& e = stage().e; const gz::P3 p = { g->b.x, g->b.y, g->b.z + gz::BALL_R }; return { e.sx(p), e.sy(p) }; }
    bool aim(float& ang, float& power) const { const Pt b = ballAt(); const float dx = b.x - px, dy = b.y - py, d = hypotf(dx, dy); float x, y; stage().e.plan(dx, dy, x, y); ang = atan2f(y, x); power = std::min(1.f, d / REACH); return d > 4; }
    void putt() { float a, p; pulling = false; if (!g->canPutt() || !aim(a, p)) return; g->putt(a, p); sfx(1500, 500, .03f, .10f + .15f * p, WV_SQR); sfx(400, 200, .05f, .2f * p + .05f, WV_TRI); if (sayT > 2) sayT = 0; }
    void hands() {
        if (IN_.mx >= 0 || !pulling) { px = mx(); py = my(); }      // one can pull out of the window, too. In the moment of letting go out there nobody says where it is: then it is where it was last
        const Pt b = ballAt(); if (IN_.press && over({ 0, 0, gz::W, gz::H })) { if (over(bye())) { leave(); return; } if (g->canPutt() && hypotf(px - b.x, py - b.y) < 15) pulling = true, g_drag = this; } if (IN_.rpress) pulling = false; if (pulling && !IN_.down) putt();
    }
    void leave() { if (art->ok >= 1) turnTo(MENU_); g.reset(); sayT = 0; }
    static Box bye() { return { 270, 118, 46, 24 }; }

    // ---- the evening goes on
    void rules(float dt) {
        const int e = g->step(dt); if (e) events(e); for (float& q : hit) q = std::max(0.f, q - dt * 5); const bool in = g->holed(); if (!in && !g->broke()) return; if (in && !g->lastMap()) { g->nextMap(); arrived(); return; }
        const int left = g->rizz[g->who], par = art->holes[g->hole].par; said = !in ? pick(GLIZZY_OUT, DR) : g->strokes == 1 ? pick(GLIZZY_ONE, DR) : g->strokes < par ? pick(GLIZZY_GOOD, DR) : pick(GLIZZY_PAR, DR); if (!in) tune({ 64, 63, 62, 57 }, .2f, .24f, .12f, WV_SAW); shownHole = g->hole; shownWho = g->who; shownIn = in; shownLeft = left; shownPutts = g->strokes; more = g->next(); turnTo(CARD);
    }
    int shownHole = 0, shownWho = 0, shownLeft = 0, shownPutts = 0; bool shownIn = false;
    void goOn() {
        if (g->practice) { if (shownIn) leave(); else begin(pickd); return; } if (more) { turnTo(PLAY); arrived(); return; }
        int best = -1; for (int i = 0; i < g->players; i++) if (!g->out[i]) best = std::max(best, g->rizz[i]); const bool done = best >= 0; record = done && best > GS.gzBest; if (done) GS.gzBest = std::max(GS.gzBest, best), GS.gzDone++; GS.gzFar = std::max(GS.gzFar, done ? gz::HOLES : shownHole); saveState(); helperEvent("glizzy", done ? "won" : "lost"); if (done) tune({ 60, 64, 67, 72, 76, 79, 84, 88 }, .09f, .25f, .12f); turnTo(OVER_);
    }

    // ---- pictures
    void copy(const gz::Dots_& d) { L.c = d; }
    static void words(int x, int y, const str& s, u32 c, bool bold = false, u32 ink = 0) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) ut(x + i, y + j, s, ink, bold); ut(x, y, s, c, bold); }
    static void mid(int cx, int y, const str& s, u32 c, bool bold = false) { words(cx - textW(bold ? UIB() : UI(), s) / 2, y, s, c, bold); }
    static void fat(int x, int y, const str& s, u32 c = 0xF8F0D8) { Face& F = face(TF_GEORGIA, 17, true); text(F, x + 2, y + 2, s, 0x301808); text(F, x + 1, y + 1, s, 0x805028); text(F, x, y, s, c); }
    // a sign that floats in space: wide at its ends, letters that do not stand still
    void sign(int X, int Y, int w_, int h_, float tilt, u32 paper, u32 rim, const std::vector<str>& rows, int size, bool under) {
        for (; size > 9; size--) { int most = 0; for (auto& r : rows) most = std::max(most, textW(face(TF_COMIC, size, true), r)); if (most <= w_ - 10) break; }      // as large as the longest row lets it be
        static std::vector<u32> t_; t_.assign((size_t)w_ * h_, 0); Surf s = { t_.data(), w_, h_, { 0, 0, w_, h_ } }, *was = SF; SF = &s; Face& F = face(TF_COMIC, size, true); const int lh = size; int y = (h_ - lh * (int)rows.size()) / 2 - size / 4; for (auto& r : rows) { int x = (w_ - textW(F, r)) / 2, n = 0; for (char c : r) { const int up = (n * 7 % 5) - 2; text(F, x, y + up / (size > 13 ? 1 : 2), str(1, c), 1); x += textW(F, str(1, c)); n++; } y += lh; } SF = was;
        for (int j = -6; j < h_ + 7; j++) for (int i = -4; i < w_ + 4; i++) {
            const float u = i / (float)w_, v = (j - h_ / 2.f) / (h_ / 2.f), side = fabsf(2 * u - 1), wide = .80f + .22f * side * side, end = 1 + .06f - .11f * (1 - sat(fabsf(v))); const float d = std::max(fabsf(v) / wide - 1, (side - end) * w_ / (float)h_); if (d > .12f) continue; const int x = X + i, yy = Y + j + (int)floorf(tilt * i); if (x < 0 || yy < 0 || x >= gz::W || yy >= gz::H) continue; if (under && L.d[(size_t)yy * gz::W + x] > -1e8f) continue;
            auto ink = [&](int a, int b) { return a >= 0 && b >= 0 && a < w_ && b < h_ && t_[(size_t)b * w_ + a]; }; const u32 c = d > .06f ? 0x100010 : d > -.10f ? (v < 0 ? mixu(rim, 0xFFFFFF, .4f) : rim) : ink(i, j) ? 0xFFFFFF : ink(i - 1, j - 1) || ink(i - 1, j) ? 0x180018 : (i * 7 + j * 13) % 23 == 0 ? mixu(paper, 0xFFFFFF, .5f) : v > .35f ? mixu(paper, 0, .22f) : paper; L.c[(size_t)yy * gz::W + x] = c; }
    }
    void flag() {
        const gz::Stage& s = stage(); const gz::Map& m = g->m(); const gz::P3 c = m.cup; const int x0 = (int)s.e.sx(c), y0 = (int)s.e.sy(c); const float d = s.e.deep(c) + .5f; int tx = 0, ty = 0; for (int i = 0; i < 38; i++) { const float u = i / 37.f; const int x = x0 + (int)(-5 * u + 13 * u * u), y = y0 - i; gz::dotIn(L, x - 1, y, d + u * 2, 0x202028); gz::dotIn(L, x, y, d + u * 2, i & 4 ? 0xF0F0F8 : 0xB0B0C0); tx = x; ty = y; }
        for (int i = 0; i < 17; i++) { const float wave = sinf(i * .45f - t * 6) * (i * .13f); const int hh = 11 - i * 11 / 17; for (int j = 0; j <= hh; j++) gz::dotIn(L, tx + 1 + i, ty + i / 4 + j + (int)wave, d + 3, j == 0 || j == hh || i == 16 ? 0x500008 : wave > .6f ? 0xFF6050 : wave < -.6f ? 0xA00818 : 0xE82028); }
    }
    void ball() {
        const gz::Ball& b = g->b; if (b.st == gz::Ball::PIPED || b.st == gz::Ball::GONE) return; const gz::Stage& s = stage(); float drop = 0; if (b.st == gz::Ball::IN_CUP) { drop = b.hold * 26; if (drop > 6) return; } const float ground = b.on >= 0 ? b.z : [&] { float o = -99; for (auto& q : g->m().p) if (q.in(b.x, b.y) && q.z(b.x, b.y) < b.z + .05f) o = std::max(o, q.z(b.x, b.y)); return o; }();
        if (ground > -9 && drop == 0) { const gz::P3 p = { b.x + .07f + (b.z - ground) * .8f, b.y + .03f + (b.z - ground) * .4f, ground }; const int x = (int)floorf(s.e.sx(p)), y = (int)floorf(s.e.sy(p)); for (int j = 0; j < 3; j++) for (int i = -2; i < 3; i++) if ((j == 1 || abs(i) < 2) && x + i >= 0 && x + i < gz::W && y + j - 1 >= 0 && y + j - 1 < gz::H) { u32& c = L.c[(size_t)(y + j - 1) * gz::W + x + i]; if (s.e.deep(p) + .2f > L.d[(size_t)(y + j - 1) * gz::W + x + i]) c = mixu(c, 0, .55f); } }
        const gz::P3 p = { b.x, b.y, b.z + gz::BALL_R }; const int x = (int)floorf(s.e.sx(p)), y = (int)floorf(s.e.sy(p) + drop); const float d = s.e.deep(p) + .25f; static const char* const P[7] = { "..KKK..", ".KWWSK.", "KWWWSSK", "KWWSSDK", "KSSSDDK", ".KSDDK.", "..KKK.." }; for (int j = 0; j < 7; j++) for (int i = 0; i < 7; i++) { const char k = P[j][i]; if (k == '.') continue; const int X = x + i - 3, Y = y + j - 3; if (X < 0 || Y < 0 || X >= gz::W || Y >= gz::H || (drop > 0 && j + drop > 6)) continue; const size_t q = (size_t)Y * gz::W + X; const u32 c = k == 'W' ? 0xFFFFFF : k == 'S' ? 0xD0D8E8 : k == 'D' ? 0x8890B0 : 0x181828; if (d > L.d[q] || ((X + Y) & 1 && k != 'K')) L.c[q] = c; }      // behind something every second dot can still be seen
    }
    void things() {
        using namespace gz; const Stage& s = stage(); const Map& m = g->m(); const float now = g->b.t; for (auto& q : m.p) if (q.kind == BELT) fill3(L, s.e, q.v, [&](const P3& p, int x, int y) { return Stage::belt(q, p, s.shadow(p) ? .27f : 0, now, x, y); }, .004f);
        for (size_t i = 0; i < m.th.size(); i++) {
            const gz::Thing& q = m.th[i]; float X, Y, a, b; spot(q, now, X, Y, a, b); if (q.k == POT) shisha(L, s.e, q, now, i < 16 ? hit[i] : 0); if (q.k == TRAIN) gz::train(L, s.e, q, X, Y, m.look); if (q.k == CAR) coupe(L, s.e, X, Y, b < 0);
            if (q.k == GUARD) { const P3 p = { X, Y, q.z }; const int bob = (int)(now * 5) & 1; spriteIn(L, art->guard, (int)s.e.sx(p), (int)s.e.sy(p) + 2 - bob, s.e.deep(p) + .7f, a < 0); }
            if (q.k == DOOR) { const float open = fmodf(now, q.a + q.b), k = open > q.a ? 1 - sat((open - q.a) * 6) : sat(open * 5), hh = q.h * (1 - k) + .04f; box3(L, s.e, q.x, q.y, q.z, q.hx, q.hy, hh, [&](int f, float u, float v, int x, int y) { if (f == 2) return 0xFF80D8u; const bool line = fabsf(u - .5f) < .03f || v < .08f; return line ? 0x080410u : tone(STEELS, .30f + (fabsf(fabsf(u - .5f) - .25f) < .05f ? .3f : 0) - f * .1f, x, y); }); for (int e = -1; e < 2; e += 2) box3(L, s.e, q.x + e * (q.hx + .1f), q.y, q.z, .10f, .16f, 1.15f, [&](int f, float, float v, int, int) { return v > .86f || f == 2 ? (open > q.a ? 0xFF2030u : 0x40FF60u) : f ? 0x201028u : 0x483058u; }); }
            if (q.k == CHAIN && !g->b.chain) { const P3 p = { q.x, q.y, q.z }; const int x = (int)s.e.sx(p), y = (int)s.e.sy(p), up = (int)(2 + 1.5f * sinf(t * 4)); for (int e = -3; e < 4; e++) if (e & 1 && x + e > 0 && x + e < gz::W && s.e.deep(p) + .2f > L.d[(size_t)y * gz::W + x + e]) L.c[(size_t)y * gz::W + x + e] = 0x100808; spriteIn(L, art->chain[fmodf(t, .8f) < .4f], x, y - up, s.e.deep(p) + .4f); }
            if (q.k == SPIT) {
                for (int k = 0; k < q.n; k++) { const float ang = q.c * now + k * TAU / q.n, ca = cosf(ang), sa = sinf(ang), hz = (q.hx > 0 ? .10f : -.24f) + q.z, half = .08f; auto P = [&](float u, float v, float z) { return P3{ q.x + ca * u - sa * v, q.y + sa * u + ca * v, hz + z }; }; const float r0 = q.a, r1 = q.r, n0 = r0 + (r1 - r0) * .26f; auto blade = [&](float u0, float u1, u32 top, u32 side) { fill3(L, s.e, { P(u0, -half, 0), P(u1, -half, 0), P(u1, -half, .20f), P(u0, -half, .20f) }, [&](const P3&, int, int) { return side; }); fill3(L, s.e, { P(u0, half, 0), P(u1, half, 0), P(u1, half, .20f), P(u0, half, .20f) }, [&](const P3&, int, int) { return side; }); fill3(L, s.e, { P(u1, -half, 0), P(u1, half, 0), P(u1, half, .20f), P(u1, -half, .20f) }, [&](const P3&, int, int) { return side; }); fill3(L, s.e, { P(u0, -half, .20f), P(u1, -half, .20f), P(u1, half, .20f), P(u0, half, .20f) }, [&](const P3&, int x, int y) { return (x + y) & 1 ? top : mixu(top, 0xFFFFFF, .3f); }); }; blade(r0, n0, 0x603010, 0x281008); blade(n0, r1, 0xC8D4E0, 0x586878); }
                if (q.hx > 0) kebab(L, s.e, q, now); }
        }
        // what falls into the far wall of a pipe can not be seen, but it can be heard
    }
    void hud() {
        using namespace gz; const Hole& h = art->holes[g->hole]; ballIn(L, 19, 180, 17, 0xB81020); ballIn(L, 301, 180, 17, 0xB81020); ballIn(L, 41, 194, 4, 0x3080E0); ballIn(L, 279, 194, 4, 0x40B040, 1, 0xF8E060); auto two = [](int x, const str& a, const str& b) { Face& F = face(TF_GEORGIA, 12, true); for (int k = 1; k >= 0; k--) { text(F, x - textW(F, a) / 2 + k, 168 + k, a, k ? 0x300008 : 0xFFF0E0); text(F, x - textW(F, b) / 2 + k, 179 + k, b, k ? 0x300008 : 0xFFF0E0); } }; two(19, "Hole", num(g->hole + 1)); two(301, "Par", num(h.par));
        const str a = g->practice ? "Practice" : "Player " + num(g->who + 1), b = "Rizz " + num(g->rizz[g->who]); Face& F = face(TF_GEORGIA, 17, true); fat(143 - textW(F, a), 177, a); fat(179, 177, b, g->rizz[g->who] > 1 ? 0xF8F0D8 : fmodf(t, .5f) < .3f ? 0xFF5040 : 0xFFC0A0); for (int y = -13; y < 14; y++) for (int x = -13; x < 14; x++) { const float r = hypotf((float)x, (float)y); if (r < 13.4f) L.c[(size_t)(185 + y) * gz::W + 161 + x] = r > 12.5f ? 0x201000 : r > 10.2f ? (x + y < 0 ? 0xFFE070 : 0xB07010) : tone(CARPETS[CLUB], .55f - (x + y) * .02f, x + 50, y + 50); } spriteIn(L, art->dog, 161, 185, 1e9f);
        if (sayT > 0 && !pulling) { const auto l = wrapText(UIB(), said, 304); int y = 166 - (int)l.size() * 12; for (auto& s : l) { mid(161, y, s, 0xFFF080, true); y += 12; } }
    }
    static std::vector<str> nameRows(const str& n) { std::vector<str> o(1); for (auto& w_ : split(n, ' ')) { if (!o.back().empty() && o.back().size() + w_.size() > 8) o.push_back(""); o.back() += (o.back().empty() ? "" : " ") + w_; } return o; }
    void field() {
        using namespace gz; const Stage& s = stage(); L = s.base; auto rows = nameRows(art->holes[g->hole].name); ballIn(L, 5, 20, 4, 0x3080E0, 1, 0xF060C0); if (rows.size() > 2) sign(6, 8, 78, 46, -.10f, 0xB01090, 0xE8D820, rows, 14, true); else sign(6, 11, 94, 40, -.12f, 0xB01090, 0xE8D820, rows, 16, true);
        const Box q = bye(); const bool on = over(q); sign(q.x + 3, q.y + 1, 40, 21, -.08f, on ? 0xF06020 : 0xA01070, 0x40C040, { "BYE" }, 14, true); things(); flag(); ball(); hud(); if (!g->canPutt() || still_) return; const Pt b = ballAt();
        if (pulling) { float a, p; const bool enough = aim(a, p); const float dx = px - b.x, dy = py - b.y, d = hypotf(dx, dy) + .01f; for (float k = 5; k < d; k += 3) { const int x = (int)(b.x + dx / d * k), y = (int)(b.y + dy / d * k); fillB(x, y, 1, 1, k > REACH ? 0x606070 : k > REACH * .7f ? 0xFF7050 : 0xFFFFFF); } if (enough) for (int k = 0; k < 4; k++) { const float r = 7 + k * 4.f + fmodf(t * 8, 4.f); fillB((int)(b.x - dx / d * r), (int)(b.y - dy / d * r), 1, 1, 0xFFE040); } const int bar = (int)(60 * p); fillB(130, 160, 62, 6, 0); fillB(131, 161, 60, 4, 0x302850); fillB(131, 161, bar, 4, p > .7f ? 0xFF5030 : p > .35f ? 0xF8C020 : 0x40D040); }
        else if (fmodf(t, .8f) < .5f) for (int k = 0; k < 16; k++) { const float a = k * TAU / 16 + t; if (k & 1) fillB((int)(b.x + cosf(a) * 7), (int)(b.y + sinf(a) * 7), 1, 1, 0xFFFFFF); }
    }
    void putter(int x, int y) const { static const char* const P[] = { ".......KK", "......KWK", "......KWK", ".....KWK.", ".....KWK.", "KKKKKKWK.", "KRWWSSSK.", "KRSSSDDK.", ".KKKKKK.." }; for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (P[j][i] != '.') dot1(x - 3 + i, y - 6 + j, Pen98::code(P[j][i])); }

    static Box pic(int i) { return { 10 + i % 5 * 61, 86 + i / 5 * 48, 56, 34 }; } static Box men(int i) { return { 92 + i * 22, 28, 18, 16 }; } static Box full() { return { 196, 26, 112, 20 }; }
    void menu() {
        copy(art->title); for (u32& c : L.c) c = mixu(c, 0x080020, .72f); words(12, 8, "WHO IS COMING?", 0xFFE040, true); words(12, 31, "Players", 0xFFFFFF); for (int i = 0; i < 4; i++) { const Box b = men(i); const bool on = i + 1 == players; fillB(b.x, b.y, b.w, b.h, on ? 0xE8C020 : 0x401858); lineB(b.x, b.y, b.w, b.h, over(b) ? 0xFFFFFF : 0x000000); ut(b.x + 7, b.y + 4, num(i + 1), on ? 0x000000 : 0xFFFFFF, true); }
        const Box f = full(); const bool ready = art->ok >= 2; fillB(f.x, f.y, f.w, f.h, over(f) && ready ? 0xF05020 : 0xB01090); lineB(f.x, f.y, f.w, f.h, 0xE8D820); mid(f.x + f.w / 2, f.y + 6, ready ? "ALL 9 HOLES" : "Loading...", 0xFFFFFF, true); const str best = GS.gzDone ? "Best: 9 holes with " + num(GS.gzBest) + " rizz left" : GS.gzFar ? "You got to hole " + num(GS.gzFar + 1) : "Nobody has made it home yet"; words(12, 52, best, 0xB0A0D0); words(12, 70, "Or only practice one:", 0xFFFFFF);
        if (ready) for (int i = 0; i < gz::HOLES; i++) { const Box b = pic(i); for (int y = 0; y < b.h; y++) for (int x = 0; x < b.w; x++) dot1(b.x + x, b.y + y, art->thumb[i][(size_t)y * b.w + x]); lineB(b.x - 1, b.y - 1, b.w + 2, b.h + 2, over(b) ? 0xFFFFFF : 0x6040A0); words(b.x + 2, b.y + 1, num(i + 1), 0xFFE040, true); } int on = -1; for (int i = 0; i < gz::HOLES; i++) if (over(pic(i))) on = i; if (on >= 0 && ready) mid(160, 184, str(art->holes[on].name) + ", par " + num(art->holes[on].par), 0xFFF080, true); else mid(160, 184, "Pull back from the ball and let go", 0xA090C0);
    }
    static void panel(Box b) { fillB(b.x + 3, b.y + 3, b.w, b.h, 0); fillB(b.x, b.y, b.w, b.h, 0x280838); lineB(b.x, b.y, b.w, b.h, 0); lineB(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 0xE8C020); lineB(b.x + 2, b.y + 2, b.w - 4, b.h - 4, 0x986008); }
    void card() {
        const gz::Hole& h = art->holes[shownHole]; L = art->st[shownHole].back().base; ditherB(0, 0, gz::W, gz::H, 0x080018); panel({ 14, 12, 292, 176 }); mid(160, 20, shownIn ? shownPutts == 1 ? "HOLE IN ONE" : str(h.name) + ": IN" : "OUT OF RIZZ", 0xFFE040, true); int y = 36; for (auto& l : wrapText(UIB(), "\"" + said + "\"", 256)) { mid(160, y, l, 0xFFFFFF, true); y += 13; } y = 66;
        const str p = g->practice ? "" : "Player " + num(shownWho + 1) + ": "; mid(160, y, p + num(shownPutts) + (shownPutts == 1 ? " putt" : " putts") + ", par " + num(h.par) + ". Rizz left: " + num(std::max(0, shownLeft)), 0xC0B0E0); if (g->practice) { mid(160, 110, shownIn ? "Practice makes rizz." : "Click to try it again.", 0xB0A0D0); return; }
        const int X = 78, S = 22; words(24, 86, "Hole", 0xE8C020); words(24, 98, "Par", 0xA090C0); for (int i = 0; i < gz::HOLES; i++) { mid(X + i * S, 86, num(i + 1), 0xE8C020); mid(X + i * S, 98, num(art->holes[i].par), 0xA090C0); } words(268, 86, "Rizz", 0xE8C020); for (int k = 0; k < g->players; k++) { const int q = 114 + k * 14; words(24, q, "Player " + num(k + 1), g->out[k] ? 0x907898 : 0xFFFFFF); for (int i = 0; i < gz::HOLES; i++) if (const int c = g->card[k][i]) mid(X + 4 + i * S, q, c < 0 ? "X" : num(c), c < 0 ? 0xFF5040 : c < art->holes[i].par ? 0x80FF80 : 0xFFFFFF); words(276, q, g->out[k] ? "out" : num(std::max(0, k == g->who && more ? g->saved : g->rizz[k])), 0xFFE880); } if (fmodf(t, 1.2f) < .85f) mid(160, 173, "Click", 0xFFFFFF);
    }
    void ending() {
        copy(art->title); for (int y = 60; y < gz::H; y++) for (int x = 0; x < 178; x++) if ((x + y) & 1) L.c[(size_t)y * gz::W + x] = 0x080018; panel({ 8, 66, 158, 124 }); bool any = false; int best = 0; for (int i = 0; i < g->players; i++) if (!g->out[i]) { if (!any || g->rizz[i] > g->rizz[best]) best = i; any = true; } mid(87, 74, any ? "HOME BEFORE DARK" : "THE EVENING IS OVER", 0xFFE040, true); int y = 92; const str s = any ? str(GLIZZY_DONE) : "You got to hole " + num(shownHole + 1) + ". \"I was going to leave anyway.\""; for (auto& l : wrapText(UI(), s, 138)) { words(18, y, l, 0xFFFFFF); y += 12; } y += 5; if (any) { words(18, y, (g->players > 1 ? "Player " + num(best + 1) + ": " : str()) + num(g->rizz[best]) + " rizz, " + num(g->total[best]) + " putts", 0x90FF90); y += 13; if (record) words(18, y, "The most rizz ever!", 0xFFE040, true); } if (fmodf(t, 1.2f) < .85f) mid(87, 176, "Click", 0xFFFFFF);
    }
    void paint(bool act) {
        Surf s = { L.c.data(), gz::W, gz::H, { 0, 0, gz::W, gz::H } }, *was = SF; const bool on = fmodf(t, 1.2f) < .85f; auto into = [&] { s.p = L.c.data(); SF = &s; }; into();
        if (page == TITLE) { if (art->ok >= 1) { copy(art->title); into(); { Face& F = face(TF_VERDANA, 15, true); for (int j = -1; j < 3; j++) for (int i = -1; i < 3; i++) text(F, 10 + i, 51 + j, "OF RIZZ & HOLES", 0x100008); text(F, 10, 51, "OF RIZZ & HOLES", 0xFFE800); } if (on) mid(62, 184, "Click to start", 0xFFFFFF, true); } else { fillB(0, 0, gz::W, gz::H, 0); ut(8, 8, "GLIZZY.EXE", 0xC0C0C0); ut(8, 20, "Looking for signal" + str((size_t)(t * 6) % 4, '.'), 0xC0C0C0); } }
        else if (page == MENU_) menu(); else if (page == PLAY) { L = stage().base; into(); field(); } else if (page == CARD) { L = art->st[shownHole].back().base; into(); card(); } else ending();
        if (act && here && page != TITLE) { putter((int)floorf(mx()), (int)floorf(my())); g_cursor = CU_NONE; } if (!act) ditherB(0, 0, gz::W, gz::H, 0); SF = was; const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* a = &L.c[(size_t)((y - at_.y) / DOT) * gz::W]; u32* d = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) d[x] = a[(x - at_.x) / DOT] & 0xFFFFFF; }
    }
    void run(Box c, bool act) override {
        dt_ = std::min(g_dt, .05f); int nx; const int bar = c.y + 1; auto me = [] { return findW<GlizzyWin>(); }; at_ = { c.x, c.y + 20, VW, VH };
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "Start again (F2)", [me] { if (auto* m = me()) m->begin(m->pickd); } }, { "Players and holes (Esc)", [me] { if (auto* m = me()) m->leave(); } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } }); helpWord(nx, bar, "glizzy", "Glizzy's World of Rizz & Holes", GLIZZY_HELP, nx); act = act && !MENU.open; here = hot(at_);
        if (act && !still_) {
            const bool click = IN_.press && hot(at_), go = keyHit(VK_RETURN) || keyHit(VK_SPACE); t += dt_; pageT += dt_; sayT -= dt_; if (keyHit(VK_F2)) begin(pickd); if (keyHit(VK_ESCAPE) && page != TITLE && page != MENU_) leave(); music(dt_);
            switch (page) {
            case TITLE: if ((click || go) && art->ok >= 1) { tune({ 72, 79 }, .07f, .12f, .11f); turnTo(MENU_); } break;
            case MENU_: { for (int i = 0; i < 4; i++) if ((click && over(men(i))) || keyHit('1' + i)) { players = i + 1; sfx(700, 900, .04f, .09f, WV_SQR); } if (go || (click && over(full()))) begin(); else if (click) for (int i = 0; i < gz::HOLES; i++) if (over(pic(i))) { begin(i); break; } break; }
            case PLAY: hands(); if (page == PLAY) rules(dt_); break;
            case CARD: if ((click || go) && pageT > .4f) goOn(); break;
            case OVER_: if ((click || go) && pageT > .5f) leave(); break;
            } IN_.ch.clear();
        } else if (!act) pulling = false;
        paint(act);
    }
};

// booby.h - Boobies: the window, the sling, sounds and pages. It is about the bird. The calculator gives it away, see calc.h.
// Rules in booby_play.h, pictures in booby_art.h.
#pragma once
#include "booby_art.h"

static const char* const BB_NONE = "It went swimming.|The fish are talking about it.|Very wet. Very hungry.|That was a bath.";
static const char* const BB_AWAY = "It is in Portugal now.|It has left the picture.|Somebody else's ocean.";
static const char* const BB_LOST = "Five boobies, and there is still fish.|The fish have won. They do not know what to do with it.|They will sit there and talk about you.";

struct BoobyWin : Win {
    enum Page { TITLE, PLAY, WON, LOST };
    const int DOT = SH >= 768 ? 3 : 2, VW = bb::W * DOT, VH = bb::H * DOT; Box at_ = {};
    Dots px; bb::Sea sea; bb::Game g; Page page = TITLE; float t = 0, pageT = 0, restT = 0, sayT = 0, musicAt = 0; int beat = 0; bool paused = false; str said;
    int score = 0, before = 0;                              // before: what it was when this ocean began
    bool pulling = false; Pt from = {}; bb::Dive aim = { .8f, .7f }; bool keysAim = false;
    std::vector<Pt> trail, lastTrail;
    struct Bit { float x, y, vx, vy, life; int kind; }; std::vector<Bit> bits;      // 0 drops of water, 1 bubbles
    struct Word { float x, y, t; str s; u32 c; }; std::vector<Word> words;

    BoobyWin() { title = "Boobies"; icon = "booby"; w = VW + 8; h = VH + 48; px.assign((size_t)bb::W * bb::H, 0); g.make(level()); }
    static int level() { return std::max(1, GS.bbOcean); }
    void turnTo(Page p) { page = p; pageT = 0; while (keyHit(VK_RETURN) || keyHit(VK_SPACE)) {} }
    void begin(int n) { g.make(n); GS.bbOcean = n; saveState(); score = before; trail.clear(); lastTrail.clear(); bits.clear(); words.clear(); pulling = paused = false; restT = 0; musicAt = .3f; turnTo(PLAY); say(n == 1 ? "Pull the booby back. Let go." : "Ocean " + num(n) + ". " + num(g.left) + " fish."); }
    void say(const str& s, float secs = 3) { said = s; sayT = secs; }
    bool resting() const { return g.b.st == bb::AFLOAT || g.b.st == bb::GONE; }

    // ---- the sling
    bb::Dive pulled(float x, float y) const { const float dx = from.x - x, dy = from.y - y, n = hypotf(dx, dy); return { clampv(atan2f(-dy, std::max(.01f, dx)), bb::LOW, bb::HIGH), std::min(1.f, n / bb::PULL) }; }
    void fire() { if (aim.power < .15f) return; g.launch(aim); trail.clear(); sfx(180, 520, .10f, .22f, WV_TRI); sfx(90, 60, .16f, .2f, WV_SAW); sfx(700 + 500 * aim.power, 380, .55f, .05f, WV_SINE, .08f, .05f); }
    void hands(bool act) {
        const float lx = (IN_.mx - at_.x) / (float)DOT, ly = (IN_.my - at_.y) / (float)DOT; if (!act || !g.ready()) { pulling = false; return; }
        if (IN_.press && hot(at_)) { pulling = true; keysAim = false; g_drag = this; const bool bird = hypotf(lx - bb::SLING.x, ly - bb::SLING.y) < 18; from = bird ? bb::SLING : Pt{ lx, ly }; }   // anywhere will do
        if (pulling && IN_.rpress) { pulling = false; return; }
        if (pulling) { aim = pulled(lx, ly); g_cursor = CU_HAND; if (!IN_.down) { pulling = false; fire(); } return; }
        if (hot(at_)) g_cursor = CU_HAND; const float q = std::min(g_dt, .1f); auto held = [](int k) { const bool b = keyHit(k); return HELD[k] || b; };
        const int up = (int)held(VK_UP) - (int)held(VK_DOWN), more = (int)held(VK_RIGHT) - (int)held(VK_LEFT); if (up || more) { keysAim = true; aim.angle = clampv(aim.angle + up * q * .7f, bb::LOW, bb::HIGH); aim.power = clampv(aim.power + more * q * .4f, .2f, 1.f); }
        if (keyHit(VK_SPACE)) { keysAim = false; fire(); }
    }

    // ---- what happens
    void splash(float x, int n, float v) { for (int i = 0; i < n; i++) bits.push_back({ x + DR.r(-3, 3), (float)bb::SEA - 1, DR.r(-34, 34), -DR.r(20, 90) * v, 1, 0 }); }
    void bubbles(float x, float y, int n) { for (int i = 0; i < n; i++) bits.push_back({ x + DR.r(-4, 4), y + DR.r(-4, 4), DR.r(-6, 6), -DR.r(14, 34), DR.r(.8f, 2), 1 }); }
    void events() {
        for (auto& e : g.ev) switch (e.e) {
        case bb::SPLASH: splash(e.x, 26, 1.2f); bubbles(e.x, e.y + 4, 10); sfx(2600, 300, .5f, .24f, WV_NOISE); sfx(140, 50, .22f, .2f, WV_SINE); break;
        case bb::EAT: { const int p = 100 * e.n; score += p; words.push_back({ e.x, e.y - 8, 0, num(p), e.n > 2 ? 0xFFE040u : 0xFFFFFFu }); bubbles(e.x, e.y, 5); const float f = midiHz(67 + 2 * std::min(e.n, 8)); sfx(f, f, .16f, .14f, WV_SQR); sfx(f * 1.5f, f * 1.5f, .2f, .10f, WV_SQR, .06f); sfx(900, 200, .07f, .16f, WV_NOISE); break; }
        case bb::BONK: bubbles(e.x, e.y, 12); sfx(130, 50, .2f, .3f, WV_TRI); say("That was the bottom."); break;
        case bb::STUNG: sfx(1800, 200, .4f, .16f, WV_SAW); words.push_back({ e.x, e.y - 8, 0, "OW", 0xF898E0 }); say("A jellyfish. It is not food."); break;
        case bb::UP: splash(e.x, 10, .6f); sfx(1200, 500, .2f, .1f, WV_NOISE); if (e.n) sfx(110, 70, .35f, .16f, WV_SAW, .35f, .05f); if (!g.b.stung) say(!e.n ? pick(BB_NONE, DR) : e.n == 1 ? "One fish." : num(e.n) + " fish in one dive."); break;
        case bb::AWAY: say(pick(BB_AWAY, DR)); sfx(900, 300, .7f, .06f, WV_SINE); break;
        case bb::ROCK: say("That was the cliff."); sfx(150, 60, .16f, .3f, WV_TRI); break;
        }
        g.ev.clear();
    }
    void rules(float dt) {
        g.step(dt); if (g.busy()) { if (trail.empty() || hypotf(trail.back().x - g.b.x, trail.back().y - g.b.y) > 5) trail.push_back({ g.b.x, g.b.y }); if (g.b.st == bb::WATER && DR.ch(dt * 22)) bubbles(g.b.x, g.b.y, 1); }
        events(); if (!resting()) { restT = 0; return; }
        restT += dt; if (restT < 1.3f) return; lastTrail = trail;
        if (g.won()) { score += 1000 * g.birds; GS.bbTop = std::max(GS.bbTop, score); GS.bbBest = std::max(GS.bbBest, g.level); GS.bbOcean = g.level + 1; saveState(); helperEvent("booby", "won"); static const int N[] = { 60, 64, 67, 72, 76, 79 }; for (int i = 0; i < 6; i++) sfx(midiHz(N[i]), midiHz(N[i]), .3f, .10f, WV_SQR, i * .09f); turnTo(WON); }
        else if (g.lost()) { helperEvent("booby", "lost"); said = pick(BB_LOST, DR); sayT = 0; for (int i = 0; i < 4; i++) sfx(midiHz(60 - i * 2), midiHz(59 - i * 2), .3f, .12f, WV_SAW, i * .22f); turnTo(LOST); }
        else { g.next(); restT = 0; sfx(500, 800, .06f, .08f, WV_SQR); }
    }
    void music(float dt) {                                  // slow, minor, under water
        if (!GS.music) return; musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.02f, musicAt + .24f);
        static const int ROOT[] = { 45, 41, 48, 43 }, ARP[] = { 0, 7, 12, 15, 19, 15, 12, 7 }; const int bar = beat / 16 % 4, n = ROOT[bar] + ARP[beat % 8] - (bar && (ARP[beat % 8] == 15) ? -1 : 0); const float f = midiHz(n + 12); sfx(f, f, .7f, .045f, WV_SINE, 0, .02f); sfx(f, f, .5f, .022f, WV_TRI, .24f, .02f);
        if (beat % 16 == 0) sfx(midiHz(ROOT[bar]), midiHz(ROOT[bar]), 3.4f, .10f, WV_SINE, 0, .2f); if (beat % 32 == 21) sfx(1500, 2300, .3f, .012f, WV_SINE, 0, .1f); beat++;
    }

    // ---- pictures
    static void label(int x, int y, const str& s, u32 c) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) ut(x + i, y + j, s, 0x080830); ut(x, y, s, c); }
    void living(float dt) {
        for (auto& q : bits) { q.life -= dt * (q.kind ? 1 : .9f); q.x += q.vx * dt; q.y += q.vy * dt; if (q.kind) { q.x += sinf(q.y * .4f + q.vx) * dt * 7; if (q.y < bb::SEA + 2) q.life = 0; } else { q.vy += 190 * dt; if (q.y > bb::SEA) q.life = 0; } }
        bits.erase(std::remove_if(bits.begin(), bits.end(), [](const Bit& q) { return q.life <= 0; }), bits.end()); for (auto& q : words) q.t += dt; words.erase(std::remove_if(words.begin(), words.end(), [](const Word& q) { return q.t > 1.2f; }), words.end());
    }
    void world() {
        using namespace bb; using bb::W; using bb::SLING; sea.paint(g.level); px = sea.c; lightBelow(t); surface(t);
        for (size_t i = 0; i < lastTrail.size(); i++) if (i % 2 == 0) dot1((int)lastTrail[i].x, (int)lastTrail[i].y, lastTrail[i].y < SEA ? 0xE8F0FF : 0x5868D0);
        for (size_t i = 0; i < trail.size(); i++) { dot1((int)trail[i].x, (int)trail[i].y, 0xFFFFFF); }
        for (size_t i = 0; i < g.jelly.size(); i++) { const Pt p = g.jellyAt((int)i); jellyfish(p.x, p.y, t + i); }
        for (size_t i = 0; i < g.fish.size(); i++) if (!g.fish[i].eaten) { const Pt p = g.at((int)i); swim(g.fish[i].kind, p.x, p.y, g.looksRight((int)i), t); }
        for (auto& q : bits) if (q.kind) { const int x = (int)q.x, y = (int)q.y; dot1(x, y - 1, 0xA0C8FF); dot1(x - 1, y, 0xA0C8FF); dot1(x + 1, y, 0x5878D8); dot1(x, y + 1, 0x5878D8); } else { dot1((int)q.x, (int)q.y, 0xFFFFFF); dot1((int)q.x, (int)q.y + 1, 0xA8C0F8); }
        for (auto& r : g.resting) sitting(r.x, SEA + 3 + sinf(t * 2 + r.x) * .8f, .78f, r.ate, r.ate > 2, 0, false, SEA + 1);
        // those who wait: two on the grass, two on the ledge above
        static const Pt SEAT[4] = { { 13, 51 }, { 0, 51 }, { 9, 34 }, { -4, 34 } }; const int wait = g.birds - (g.b.st == WAIT ? 1 : 0); for (int i = std::min(4, wait) - 1; i >= 0; i--) sitting(SEAT[i].x, SEAT[i].y, .74f, 0, fmodf(t + i * 1.7f, 4.1f) < .12f, g.busy() && ((int)(t * 6 + i) & 1) ? 1.f : 0.f);
        // the sling: a branch, and a rubber band
        auto wood = [](int x0, int y0, int x1, int y1) { const int n = std::max(abs(x1 - x0), abs(y1 - y0)); for (int i = 0; i <= n; i++) { const int x = x0 + (x1 - x0) * i / n, y = y0 + (y1 - y0) * i / n; dot1(x - 1, y, 0x281008); dot1(x, y, 0xC08048); dot1(x + 1, y, 0x804820); dot1(x + 2, y, 0x281008); } }; auto band = [](float x0, float y0, float x1, float y1) { for (int i = 0; i <= 30; i++) { const int x = (int)(x0 + (x1 - x0) * i / 30), y = (int)(y0 + (y1 - y0) * i / 30); dot1(x, y, 0xA02828); dot1(x, y + 1, 0x501010); } };
        Pt seat = SLING; const bool drawn = pulling || keysAim; if (drawn && g.ready()) { seat.x -= cosf(aim.angle) * aim.power * PULL * .5f; seat.y += sinf(aim.angle) * aim.power * PULL * .4f; }
        wood(44, 50, 44, 43); wood(44, 43, 49, 35); if (g.ready()) band(49, 36, seat.x - 3, seat.y + 1); wood(44, 43, 39, 35);
        if (g.ready()) { if (drawn) diving(seat.x, seat.y, -aim.angle, .78f, 0, 0, 0); else sitting(SLING.x + 1, 43, .74f, 0, fmodf(t, 3.7f) < .12f); band(39, 36, seat.x - 3, seat.y + 1); }
        if (drawn && g.ready() && aim.power >= .15f) { Bird q = shoot(aim.angle, aim.power); for (int i = 0; i < 60 && q.st == AIR; i++) { move(q, 1 / 90.f); if (i % 7 == 6) { fillB((int)q.x, (int)q.y, 2, 2, 0xFFFFFF); } } }
        const Bird& b = g.b; if (b.st == AIR) { if (b.y < -8) { const int x = (int)b.x; for (int i = 0; i < 5; i++) fillB(x - i, 14 + i, i * 2 + 1, 1, 0xFFFFFF); label(x - 6, 20, num((int)-b.y / 4) + "m", 0xFFFFFF); } else diving(b.x, b.y, atan2f(b.vy, b.vx), .85f, 0, b.vy < 20 ? .45f + .45f * sinf(t * 26) : 0, 0); }
        if (b.st == WATER) diving(b.x, b.y, b.stung ? -.3f + .3f * sinf(t * 5) : atan2f(b.vy, b.vx), .85f, b.ate, 0, .22f, b.stung);
        if (b.st == AFLOAT) sitting(b.x, SEA + 3 + sinf(t * 2 + b.x) * .8f, .78f, b.ate, b.stung, 0, false, SEA + 1);
        for (auto& q : words) label((int)q.x - textW(UI(), q.s) / 2, (int)(q.y - q.t * 14) - 6, q.s, q.c);
        // the numbers. The birds that are left can be counted on the cliff
        label(58, 3, "OCEAN " + num(g.level), 0xFFFFFF); { const str s = num(g.left) + " FISH"; label(W / 2 + 8 - textW(UI(), s) / 2, 3, s, g.left ? 0xFFE040 : 0x80FF80); const str p = num(score); label(W - 6 - textW(UI(), p), 3, p, 0xFFFFFF); }
    }
    void front() {                                          // the title
        using namespace bb; using bb::W; sea.paint(3); px = sea.c; lightBelow(t); surface(t);
        for (int i = 0; i < 7; i++) { const float x = fmodf(i * 47 + t * (9 + i % 3 * 4), W + 40.f) - 20; if (x > 60) swim(i % 5, x, 98 + i * 41 % 74 + 2 * sinf(t + i), true, t); }
        // he stands on a rock of his own
        for (int y = 150; y < H; y++) { const float r = 34 + (y - 150) * .8f + 6 * bNoise(y * .2f, 4, 65); for (int x = (int)(W / 2 - r); x < W / 2 + r; x++) { static const u32 R[] = { 0x181848, 0x343078, 0x6860A0, 0xA8A0C8 }; dot1(x, y, stepOf(R, .95f - (x - W / 2 + r) / (2 * r) * .8f - (y - 150) / 160.f + .7f * (bNoise(x * .13f, y * .25f, 66) - .5f), x, y)); } }
        for (int x = W / 2 - 34; x < W / 2 + 36; x++) fillB(x, 149, 1, 2 + (int)(6 * std::max(0.f, bNoise(x * .3f, 2, 67) - .4f)), 0xF4F4F8);
        sitting(W / 2 - 6.f, 153, 3.7f, 0, fmodf(t, 4.3f) < .12f, fmodf(t, 5.7f) < .5f ? 1.2f : 0.f); for (int i = 0; i < 4; i++) sitting((i < 2 ? 31.f : 14.f) - (i & 1) * 15, i < 2 ? 51.f : 34.f, .74f, 0, fmodf(t + i, 3.9f) < .12f);
        bigName("BOOBIES", 0, 58);
    }
    void paint() { Surf s = { px.data(), bb::W, bb::H, { 0, 0, bb::W, bb::H } }, *was = SF; SF = &s; if (page == TITLE) front(); else world(); SF = was; const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* a = &px[(size_t)((y - at_.y) / DOT) * bb::W]; u32* d = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) d[x] = a[(x - at_.x) / DOT] & 0xFFFFFF; } }
    void big(int y, const str& s, u32 c, int size = 24) const { Face& F = face(TF_UI, size); const int x = at_.x + (VW - textW(F, s)) / 2; for (int j = -2; j <= 2; j += 2) for (int i = -2; i <= 2; i += 2) if (i || j) text(F, x + i, at_.y + y + j, s, 0x080830); text(F, x, at_.y + y, s, c); }
    void texts() const {
        const bool on = fmodf(t, 1.2f) < .85f;
        if (page == TITLE) { big(VH - 62, "Sula nebouxii. The bird.", 0xC8E8FF, 12); if (on) big(VH - 40, "Press Enter", 0xFFE040); if (GS.bbBest) big(VH - 78, "Oceans emptied: " + num(GS.bbBest) + "   Best score: " + num(GS.bbTop), 0xFFFFFF, 12); return; }
        if (paused) big(VH / 2 - 12, "PAUSED", 0xFFE040);
        if (page == PLAY && sayT > 0) big(VH - 30, said, 0xFFFFFF);
        if (page != PLAY) ditherB(at_.x, at_.y + VH / 2 - 54, VW, 104, 0x080838);
        if (page == WON) { big(VH / 2 - 44, "There is no fish left in ocean " + num(g.level), 0xFFE040); if (g.birds) big(VH / 2 - 14, num(g.birds) + (g.birds == 1 ? " booby" : " boobies") + " stayed dry: " + num(1000 * g.birds), 0xFFFFFF); if (on && pageT > .6f) big(VH / 2 + 18, "Enter: the next ocean", 0xC8E8FF); }
        if (page == LOST) { big(VH / 2 - 44, num(g.left) + (g.left == 1 ? " fish is" : " fish are") + " still in there", 0xFF9090); big(VH / 2 - 14, said, 0xFFFFFF, textW(face(TF_UI, 24), said) < VW - 12 ? 24 : 12); if (on && pageT > .6f) big(VH / 2 + 18, "Enter: the same ocean again", 0xC8E8FF); }
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar = c.y + 1; auto me = [] { return findW<BoobyWin>(); }; at_ = { c.x, c.y + 20, VW, VH };
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "This ocean again (F2)", [me] { if (auto* m = me()) m->begin(m->g.level); } }, { "Back to ocean 1", [me] { if (auto* m = me()) { m->before = 0; m->begin(1); } } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == PLAY) m->paused ^= 1; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar, "booby", "Boobies", "A booby is a seabird. It has blue feet and it dives for fish.\n\nPull it back with the mouse and let go. How hard and how steep decides how far it flies and how deep it dives. It eats every fish it goes through, and then it comes up again.\n\nYou have 5 boobies for all the fish. More fish in one dive are worth more. Jellyfish are not fish.\n\nThe arrow keys aim too, Space lets go. A right-click puts the bird back. P: pause.", nx);
        if (act) {
            const bool go = keyHit(VK_RETURN) || (page != PLAY && ((IN_.press && hot(at_)) || keyHit(VK_SPACE))); if (keyHit('P') && page == PLAY) paused ^= 1; if (keyHit(VK_F2)) begin(g.level);
            else if (page == TITLE) { if (go) { before = 0; begin(level()); IN_.press = false; } }
            else if (page == WON) { if (go && pageT > .6f) { before = score; begin(g.level + 1); IN_.press = false; } }
            else if (page == LOST) { if (go && pageT > .6f) { begin(g.level); IN_.press = false; } }
            if (!paused) { t += dt; pageT += dt; sayT -= dt; if (page == PLAY) { hands(act); rules(dt); } else g.t += dt; living(dt); music(dt); } IN_.ch.clear();
        } else pulling = false;
        paint(); if (!act && page == PLAY) ditherB(at_.x, at_.y, VW, VH, 0x101040); texts();
    }
};

// jugo.h - Jugo: the window, the pages between the games, sounds and scores. Rules in jugo_play.h, pictures in jugo_stage.h, words in jugo_words.h.
#pragma once
#include "jugo_stage.h"
#include "jugo_words.h"

static bool jugoOpen() { for (int i = 0; i < 4; i++) if (GS.jugo[i] < jg::NEED) return false; return true; }      // whether the last game can be played

struct JugoWin : Win {
    enum Page { TITLE, SELECT, INTRO, PLAY, FACE, BOTTLES, RESULT, LOST, THEEND };
    static const int W = jg::W, H = jg::H; const int DOT = SH >= 600 ? 2 : 1, VW = jg::W * DOT, VH = jg::H * DOT; Box at_ = {};
    std::shared_ptr<jg::Art> art = jg::art(); jg::Eye eye; std::unique_ptr<jg::Game> g; Dots px; Page page = TITLE; float t = 0, pageT = 0, hurt = 0, sayT = 0, musicAt = 0, dt_ = 0; int which = 0, beat = 0, pick_ = 0, chosen = -1, order[3] = { 0, 1, 2 }, won_ = 0; bool paused = false, record = false, opened = false; str said;

    JugoWin() { title = "Jugo"; icon = "jugo"; w = VW + 8; h = VH + 48; px.assign((size_t)jg::W * jg::H, 0); }
    void turnTo(Page p) { page = p; pageT = 0; for (int k : { VK_RETURN, VK_SPACE, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }) while (keyHit(k)) {} IN_.press = false; }
    void say(const str& s, float secs = 2.2f) { said = s; sayT = secs; }
    void begin(int i) { which = i; g = jg::make(i, DR.next()); eye = jg::Eye(); hurt = 0; paused = false; sayT = 0; g->ev.clear(); musicAt = .3f; beat = 0; turnTo(PLAY); }
    static bool openTo(int i) { return i < 4 || jugoOpen(); }

    // ---- keys. A telephone has 2 at the top, the number pad has 8 there
    static jg::In keys() {
        static const struct { int bit, k[3]; } K[] = { { jg::LEFT, { VK_LEFT, '4', VK_NUMPAD4 } }, { jg::RIGHT, { VK_RIGHT, '6', VK_NUMPAD6 } }, { jg::UP, { VK_UP, '2', VK_NUMPAD8 } }, { jg::DOWN, { VK_DOWN, '8', VK_NUMPAD2 } }, { jg::ACT, { VK_SPACE, '5', VK_NUMPAD5 } } }; jg::In in; for (auto& q : K) for (int k : q.k) { if (keyHit(k)) in.hit |= q.bit; if (HELD[k]) in.held |= q.bit; } in.held |= in.hit; return in;
    }

    // ---- what is heard, and what he shouts
    static void tune(std::initializer_list<int> n, float step, float len, float vol, int wave = WV_SQR) { int i = 0; for (int k : n) sfx(midiHz(k), midiHz(k), len, vol, wave, step * i++); }
    void events() {
        using namespace jg; for (size_t i = 0; i < g->ev.size(); i++) { const Ev e = g->ev[i]; const float X = which == 0 ? g_roadX : g_himX, Y = which == 0 ? g_roadY - 40 : g_himY - 40; switch (e.w) {
        case GOT: if (!e.n) { sfx(300, 120, .2f, .2f, WV_NOISE); say("The dog is busy."); break; } tune({ 76, 83, 88 }, .05f, .12f, .12f); eye.burst(X, Y, 8, 90, { 0xFFFFFF, 0xFFE040, 0xF8A020 }); break;
        case HOP: if (which == 1) sfx(260, 620, .14f, .14f, WV_SQR); else if (which == 2) sfx(400, 500, .05f, .08f, WV_SQR); else sfx(140, 80, .05f, .16f, WV_NOISE); break;
        case LAND: sfx(190, 90, .10f, .16f, WV_TRI); sfx(1400, 600, .06f, .06f, WV_NOISE); break; case JUMP: sfx(300, 800, .18f, .14f, WV_SQR); break; case DUCK: sfx(500, 200, .12f, .12f, WV_SQR); break; case TURN: sfx(220, 200, .04f, .06f, WV_TRI); break;
        case BUMP: if (which == 0) { static const char* const PART[] = { "The bumper fell off.", "The mirror fell off.", "A door fell off. It was the good one.", "The radio fell off. It was playing.", "Something fell off. It still drives." }; say(PART[DR.i(5)]); eye.burst(X, Y + 10, 14, 150, { 0xC02820, 0x606070, 0xE0E0E8, 0x202020 }, 3); eye.shake = 1; sfx(160, 40, .25f, .35f, WV_NOISE); sfx(900, 300, .3f, .12f, WV_SQR, .06f); } else if (which == 4) { sfx(2200, 1500, .10f, .2f, WV_SQR); sfx(1900, 900, .3f, .2f, WV_NOISE, .05f); say("TINS! Everybody is awake!"); } else sfx(110, 70, .08f, .2f, WV_TRI); break;
        case SPLASH: sfx(2400, 260, .6f, .3f, WV_NOISE); sfx(150, 50, .25f, .2f, WV_SINE); eye.burst(g_himX, g_himY, 34, 170, { 0xFFFFFF, 0xB8F0EC, 0x60D0CC, 0x1488B8 }, 3); break;
        case WARN: sfx(70, 130, 1.2f, .16f, WV_SAW, 0, .3f); break; case HONK: for (int k = 0; k < 3; k++) { sfx(440, 436, k == 2 ? .6f : .16f, .13f, WV_SQR, k * .22f); sfx(554, 550, k == 2 ? .6f : .16f, .10f, WV_SQR, k * .22f); } say("Uncle Mile is overtaking!", 1.6f); break;
        case FUEL: if (e.n) { tune({ 60, 64, 67, 72 }, .05f, .1f, .12f, WV_TRI); say("Diesel. Maybe."); } else { say("No fuel! Roll, my beauty, roll!"); sfx(200, 60, .9f, .16f, WV_SAW); } break;
        case STEP: sfx(90, 50, .12f, e.n ? .5f : .26f, WV_TRI); sfx(400, 100, .05f, e.n ? .14f : .06f, WV_NOISE); break;
        case WAKE: sfx(500, 700, .10f, .12f, WV_TRI); break; case SNORE: sfx(70, 100, .5f, .13f, WV_SAW, 0, .2f); sfx(900, 600, .4f, .03f, WV_SINE, .5f, .1f); break; case THROW: sfx(700, 300, .2f, .1f, WV_SQR); break; case CARRY: tune({ 72, 79 }, .06f, .10f, .12f); break;
        case SAFE: tune({ 67, 72, 76 }, .08f, .15f, .12f); say("Halfway house. Breathe."); break; case CLEAR: tune({ 60, 64, 67, 72, 76 }, .07f, .18f, .12f); say(which == 3 ? "Out! And there is another cellar." : e.n ? num(e.n) + (e.n == 1 ? " carton" : " cartons") + " through. Next post!" : "Through with nothing. Like an honest man."); break;
        case DIE: hurt = .001f; eye.shake = 1; sfx(300, 60, .5f, .3f, WV_SAW); sfx(1200, 100, .35f, .3f, WV_NOISE); if (which == 0 && e.n != Road::NO_FUEL) eye.burst(X, Y, 30, 210, { 0xC02820, 0xF05840, 0x606070, 0xE0E0E8, 0xFFE040 }, 3); break;
        case WIN: tune({ 60, 64, 67, 72, 67, 72, 76 }, .11f, .2f, .13f); break;
        } } g->ev.clear();
    }
    void music(float dt) {                                  // seven beats, like at a wedding. An accordion that has heard about square waves
        if (!GS.music || paused) return; musicAt -= dt; if (musicAt > 0) return; const float fast = page == PLAY ? (which == 4 || which == 3 ? .17f : .125f) : .15f; musicAt = std::max(.02f, musicAt + fast);
        static const int A[28] = { 62, 0, 63, 66, 0, 67, 0, 69, 0, 67, 66, 0, 63, 0, 62, 0, 66, 69, 0, 70, 0, 69, 67, 66, 63, 0, 62, 0 }, B[28] = { 74, 0, 72, 70, 0, 69, 0, 70, 0, 69, 67, 0, 66, 0, 67, 0, 66, 63, 0, 66, 0, 63, 62, 0, 62, 0, 62, 0 }, BASS[4] = { 38, 38, 43, 38 }; const int n = beat % 28, bar = beat / 7 % 4; const bool sneak = page == PLAY && (which == 4 || which == 3); const int m = (beat / 56 & 1 ? B : A)[n]; const float v = sneak ? .022f : .040f;
        if (m) { sfx(midiHz(m), midiHz(m), fast * 1.5f, v, sneak ? WV_TRI : WV_SQR, 0, .006f); if (!sneak) sfx(midiHz(m) * 1.006f, midiHz(m) * 1.006f, fast * 1.4f, v * .6f, WV_SAW, 0, .006f); } const int k = beat % 7; if (k == 0) sfx(midiHz(BASS[bar]), midiHz(BASS[bar]), .22f, .11f, WV_TRI); else if (!sneak && (k == 2 || k == 3 || k == 5)) sfx(midiHz(BASS[bar] + 19), midiHz(BASS[bar] + 19), .06f, .035f, WV_SQR); if (k == 0 || k == 3) sfx(k ? 5000 : 120, k ? 3000 : 50, .05f, k ? .03f : .12f, k ? WV_NOISE : WV_TRI); beat++;
    }

    // ---- from page to page
    void insult() { const auto& q = JUGO_TEXT[which]; const char* s = q.insult[clampv(g->why, 0, 3)]; said = pick(s ? s : q.insult[0], DR); turnTo(FACE); hush(); }
    void keep() { int& best = GS.jugo[which]; const bool was = jugoOpen(); record = won_ > best; best = std::max(best, won_); opened = !was && jugoOpen(); if (which == 4 && g->won) GS.jugoDone++; saveState(); }
    void openBottles() { for (int i = 0; i < 3; i++) order[i] = i; for (int i = 2; i > 0; i--) std::swap(order[i], order[DR.i(i + 1)]); pick_ = 1; chosen = -1; turnTo(BOTTLES); }
    void potSounds(float was) const { auto now = [&](float at) { return was < at && hurt >= at; }; if (now(jg::POT_IN)) { sfx(120, 40, .5f, .4f, WV_SINE); sfx(1800, 200, .8f, .3f, WV_NOISE); } if (now(jg::POT_SIGN)) tune({ 62, 61, 60, 59 }, .22f, .3f, .13f, WV_SAW); }
    void rules(float dt, bool act) {
        const jg::In in = act ? keys() : jg::In(); if (g->down) { hurt += dt; if (hurt > 1.1f) insult(); return; }
        if (g->won) { const float was = hurt; hurt += dt; if (which == 2) potSounds(was); if (hurt > (which == 2 ? jg::POT_END : 1.4f) || (which == 2 && hurt > .8f && in.hit & jg::ACT)) openBottles(); return; } g->step(dt, in); events(); if (g->won) hurt = 0;
    }
    void pages(bool go, bool click) {                       // everything that is not a game
        using namespace jg; switch (page) {
        case TITLE: if ((go || click) && art->ok >= 1) { tune({ 74, 78, 81 }, .06f, .12f, .12f); turnTo(SELECT); } break;
        case SELECT: { const In in = keys(); if (art->ok < 2) break; const int was = pick_; if (in.hit & RIGHT) pick_ = (pick_ + 1) % 5; if (in.hit & LEFT) pick_ = (pick_ + 4) % 5; if (in.hit & (UP | DOWN)) pick_ = pick_ < 3 ? std::min(4, pick_ + 3) : pick_ - 3; for (int i = 0; i < 5; i++) if (over(cardAt(i))) { g_cursor = CU_HAND; if (IN_.mx != mx_ || IN_.my != my_ || click) pick_ = i; } mx_ = IN_.mx; my_ = IN_.my; if (was != pick_) { sfx(600, 700, .03f, .08f, WV_SQR); sayT = 0; }
            if (go || (in.hit & ACT) || (click && over(cardAt(pick_)))) { if (openTo(pick_)) { which = pick_; tune({ 69, 74 }, .06f, .1f, .12f); turnTo(INTRO); } else { sErr(); say(pick(JUGO_LOCKED, DR), 3); } } break; }
        case INTRO: if ((go || click) && pageT > .25f) begin(which); break;
        case FACE: if (fmodf(pageT, .13f) < dt_ && pageT < talkT()) sfx(DR.r(120, 190), DR.r(90, 150), .09f, .13f, WV_SAW); if (((go || click) && pageT > .5f) || pageT > talkT() + 3) { if (g->lives > 0) { g->revive(); eye.first = true; eye.bits.clear(); hurt = 0; sayT = 0; turnTo(PLAY); } else { won_ = g->score; keep(); helperEvent("jugo", "lost"); tune({ 62, 61, 60, 59, 50 }, .18f, .22f, .13f, WV_SAW); turnTo(LOST); } } break;
        case BOTTLES: { if (chosen >= 0) { if (pageT > 3.2f || ((go || click) && pageT > .8f)) { helperEvent("jugo", which == 4 ? "done" : "won"); turnTo(RESULT); } break; } const In in = keys(); const int was = pick_; if (in.hit & LEFT) pick_ = std::max(0, pick_ - 1); if (in.hit & RIGHT) pick_ = std::min(2, pick_ + 1); bool at = false; for (int i = 0; i < 3; i++) if (over({ 78 + i * 58, 119, 48, 104 })) { g_cursor = CU_HAND; if (IN_.mx != mx_ || click) pick_ = i; at = true; } mx_ = IN_.mx; my_ = IN_.my; if (was != pick_) sfx(900, 1000, .04f, .08f, WV_SINE);
            if (pageT > .4f && (go || (in.hit & ACT) || (click && at))) { chosen = order[pick_]; won_ = g->score * (chosen + 1); keep(); pageT = 0; if (chosen) tune(chosen == 2 ? std::initializer_list<int>{ 67, 72, 76, 79, 84 } : std::initializer_list<int>{ 67, 72, 76 }, .08f, .2f, .14f); else tune({ 55, 54, 53 }, .16f, .2f, .14f, WV_SAW); } break; }
        case RESULT: if ((go || click) && pageT > .4f) { if (which == 4) turnTo(THEEND); else backToGames(); } break;
        case LOST: if ((go || click) && pageT > .4f) backToGames(); break;
        case THEEND: if ((go || click) && pageT > .8f) backToGames(); break;
        case PLAY: break;
        }
    }
    void backToGames() { pick_ = opened ? 4 : which; g.reset(); turnTo(SELECT); if (opened) { say("There is a fifth one now. You did not hear it from me.", 6); tune({ 60, 67, 72, 76, 79, 84 }, .09f, .25f, .13f); opened = false; } else sayT = 0; }
    float talkT() const { return std::min(4.5f, .5f + said.size() * .045f); }
    int mx_ = -1, my_ = -1; bool over(Box b) const { return hot({ at_.x + b.x * DOT, at_.y + b.y * DOT, b.w * DOT, b.h * DOT }) && hot(at_); }
    static Box cardAt(int i) { return i < 3 ? Box{ 14 + i * 100, 36, 92, 88 } : Box{ 64 + (i - 3) * 100, 131, 92, 88 }; }

    // ---- pictures. All of it in 320 x 240, and at the end through the palette
    static void words(int x, int y, const str& s, u32 c, bool bold = false, u32 ink = 0) { for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) ut(x + i, y + j, s, ink, bold); ut(x, y, s, c, bold); }
    static void mid(int cx, int y, const str& s, u32 c, bool bold = false) { words(cx - textW(bold ? UIB() : UI(), s) / 2, y, s, c, bold); }
    static void chunky(int x, int y, const str& s, u32 c, u32 low) {      // the score: thick, white, a black line, and darker at the bottom
        Face& F = face(TF_UI, 24); for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (abs(i) + abs(j) < 4) text(F, x + i, y + j, s, 0); text(F, x, y, s, c); ClipTo k({ 0, y + 13, jg::W, 30 }); text(F, x, y, s, low); }
    static int block(int x, int y, int wide, const str& s, u32 c, bool center = false) { for (auto& l : wrapText(UI(), s, wide)) { if (center) mid(x + wide / 2, y, l, c); else words(x, y, l, c); y += 12; } return y; }
    static void panel(Box b, u32 c = 0x501810) { fillB(b.x + 3, b.y + 3, b.w, b.h, 0x000000); fillB(b.x, b.y, b.w, b.h, c); lineB(b.x, b.y, b.w, b.h, 0x000000); lineB(b.x + 1, b.y + 1, b.w - 2, b.h - 2, 0xE0A020); lineB(b.x + 2, b.y + 2, b.w - 4, b.h - 4, 0xFFE060); lineB(b.x + 3, b.y + 3, b.w - 6, b.h - 6, 0x7C4408); }
    void copy(const Dots& d) { if (d.size() == px.size()) std::copy(d.begin(), d.end(), px.begin()); }
    void hud() {
        using namespace jg; const bool reading = which == 3 && ((Cellar&)*g).map > 0; for (int i = 0; i < g->lives && !reading; i++) put(art->mini, 4.f + i * 27, 3, 1); const str s = num(g->score); chunky(W - 7 - textW(face(TF_UI, 24), s), 3, s, 0xFFFFFF, 0xB8C0D0); fillB(W - 87, 27, 81, 4, 0x000000); fillB(W - 86, 28, 79, 2, 0x404048); fillB(W - 86, 28, (int)(79 * g->part()), 2, 0x40E040);
        if (which == 0) { const float f = ((Road&)*g).fuel; words(6, H - 15, "FUEL", 0xFFFFFF); const int x = 34; fillB(x, H - 15, 84, 9, 0); fillB(x + 1, H - 14, 82, 7, 0x382020); fillB(x + 1, H - 14, (int)(82 * f), 7, f < .25f && fmodf(t, .4f) < .2f ? 0xFFFFFF : f < .25f ? 0xE02020 : f < .5f ? 0xF0B020 : 0x40C040); const str v = num((int)(((Road&)*g).v * 3.1f)) + " KM/H"; words(W - 6 - textW(UI(), v), H - 15, v, 0xFFFFFF); }
        if (which == 3) { const Cellar& c = (Cellar&)*g; if (reading) { mid(W / 2, 3, "Remember the red line", 0xFFE060, true); mid(W / 2, H - 15, "Cellar " + num(c.level + 1) + " of 3.  Space: go, " + num((int)ceilf(c.map)), 0xFFFFFF); } else { const int n = clampv((int)ceilf(13 * c.left / c.all), 0, 13); for (int i = 0; i < 13; i++) { const int x = 74 + i * 13, y = H - 6 - i; fillB(x, y, 13, 6 + i, 0); fillB(x + 1, y + 1, 12, 5 + i, i < n ? 0x806850 : 0xC03020); fillB(x + 1, y + 1, 12, 1, 0xD8C0A0); } put(art->mother, 74 + (n - .5f) * 13, H - 6.f - (n - 1), .085f); words(6, H - 15, n > 9 ? "She is praying" : n > 4 ? "She is coming" : "SHE IS HERE", n > 4 ? 0xFFFFFF : 0xFF5040); } }
        if (which == 4) { const Customs& c = (Customs&)*g; for (size_t i = 0; i < c.guards.size(); i++) { const auto m = c.guards[i].m; const int x = 96 + (int)i * 34; fillB(x, 4, 31, 15, 0); fillB(x + 1, 5, 29, 13, m == Customs::SLEEP ? 0x204080 : m == Customs::STIR ? 0xD8A010 : 0xD02020); const str q = m == Customs::SLEEP ? "Zzz" : m == Customs::STIR ? "hm?" : "LOOK"; ut(x + 16 - textW(UI(), q) / 2, 7, q, 0xFFFFFF); } words(6, H - 15, num((int)ceilf(c.time)) + " s to the next shift", c.time < 15 ? 0xFF6040 : 0xFFFFFF); str r = "Post " + num(c.stage + 1) + "/3   " + num(c.carry) + (c.carry == 1 ? " carton" : " cartons"); if (!c.dogs.empty()) r += "   " + num(c.food) + " cevapi"; words(W - 6 - textW(UI(), r), H - 15, r, 0xFFFFFF); }
        if (sayT > 0) { const int wide = textW(UIB(), said); mid(W / 2, which == 3 ? 40 : H - 34, wide > W - 10 ? fitText(UIB(), said, W - 10) : said, 0xFFF080, true); } if (g->won && which == 2) { if (hurt > jg::POT_SIGN + .5f) mid(W / 2 + 28, H - 15, "The next village made one of 901 kilos.", 0xFFE040, true); } else if (g->won) mid(W / 2, 100, which == 0 ? "HOME!" : which == 1 ? "DRAGANA!" : which == 3 ? "FRESH AIR!" : "NOTHING TO DECLARE!", 0xFFE040, true); if (paused) { ditherB(0, 0, W, H, 0); mid(W / 2, 112, "PAUSED", 0xFFE040, true); }
    }
    static std::unique_ptr<jg::Game> moment(int i) {        // a good moment of each game, for the small pictures and the site
        using namespace jg; std::unique_ptr<Game> q = make(i, 11 + i); if (i == 0) { ((Road&)*q).z = 372; ((Road&)*q).x = .2f; for (auto& a : ((Road&)*q).things) if (a.k == Road::GOAT) { a.z = 392; a.x = -.35f; break; } } if (i == 1) { ((Bay&)*q).row = 3; ((Bay&)*q).t = 1.4f; } if (i == 2) { auto& c = (Sarma&)*q; c.z = 100; c.things = { { Sarma::COW, 104, -1 }, { Sarma::PLATE, 103.4f, 1 } }; } if (i == 3) { auto& c = (Cellar&)*q; c.map = 0; c.gifts[0] = { 3, 1, 0, false }; c.gifts[1] = { 1, 3, 1, false }; } if (i == 4) ((Customs&)*q).row = ((Customs&)*q).fromRow = 3; return q;
    }
    void makeThumb(int i) {                                 // that moment, made smaller
        using namespace jg; auto q = moment(i); Eye e; Dots d((size_t)W * H); Surf s = { d.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &s; paintGame(i, *art, e, *q, 1.3f, 0, 0); SF = was; Dots_& o = art->thumb[i]; o.resize(80 * 60); for (int y = 0; y < 60; y++) for (int x = 0; x < 80; x++) { int c[3] = {}; for (int j = 0; j < 4; j++) for (int k = 0; k < 4; k++) { const u32 v = d[(size_t)(y * 4 + j) * W + x * 4 + k]; for (int b = 0; b < 3; b++) c[b] += v >> b * 8 & 255; } o[(size_t)y * 80 + x] = art->pal[i].to[jg::Pal::cell((u32)(c[2] / 16) << 16 | c[1] / 16 << 8 | c[0] / 16)]; }
    }
    void games() {
        using namespace jg; copy(art->title); ditherB(0, 0, W, H, 0x101838); if (art->ok < 2) { mid(W / 2, 112, "Please insert Jugo disk 2 of 7" + str((size_t)(t * 3) % 4, '.'), 0xFFFFFF, true); return; }
        for (int i = 0; i < 5; i++) if (art->thumb[i].empty()) { makeThumb(i); break; } mid(W / 2, 10, "WHERE TO, BOSS?", 0xFFE040, true); for (int i = 0; i < 5; i++) {
            const Box b = cardAt(i); const bool on = i == pick_, open = openTo(i); panel(b, on ? 0xA02818 : 0x401410); if (on) lineB(b.x - 1, b.y - 1, b.w + 2, b.h + 2, fmodf(t, .5f) < .3f ? 0xFFFFFF : 0xFFE040); const int X = b.x + 6, Y = b.y + 5; if (open && !art->thumb[i].empty()) for (int y = 0; y < 56; y++) for (int x = 0; x < 80; x++) dot1(X + x, Y + y, art->thumb[i][(size_t)(y + 2) * 80 + x]); else { fillB(X, Y, 80, 56, 0x100810); for (int y = 0; y < 56; y++) for (int x = 0; x < 80; x++) if (art->gr(x * 2, y * 2 + (int)(t * 6)) > 172 && ((x + y) & 1)) dot1(X + x, Y + y, 0x301828); chunky(X + 40 - textW(face(TF_UI, 24), "???") / 2, Y + 16, "???", 0xF8F0D8, 0xB09068); } lineB(X - 1, Y - 1, 82, 58, 0);
            if (open) { str n = JUGO_TEXT[i].name; if (textW(UI(), n) > b.w - 8 && n.substr(0, 4) == "THE ") n = n.substr(4); mid(b.x + b.w / 2, b.y + 63, n, on ? 0xFFFFFF : 0xF0D8A0); const bool good = GS.jugo[i] >= NEED; mid(b.x + b.w / 2, b.y + 75, i == 4 ? "Best " + num(GS.jugo[i]) : num(GS.jugo[i]) + (good ? "  OK" : " / " + num(NEED)), good ? 0x80FF80 : 0xC8B090); } else { int have = 0; for (int k = 0; k < 4; k++) have += GS.jugo[k] >= NEED; mid(b.x + b.w / 2, b.y + 63, "???", 0xF0D8A0); mid(b.x + b.w / 2, b.y + 75, num(have) + " of 4 games", 0xC8B090); }
        }
        if (sayT > 0) mid(W / 2, H - 15, said, 0xFFF080); else mid(W / 2, H - 15, openTo(pick_) ? "Enter: play" : num(NEED) + " points in each of the other four", 0xFFFFFF);
    }
    void intro() {
        using namespace jg; if (!art->thumb[which].empty()) for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) px[(size_t)y * W + x] = lit(art->thumb[which][(size_t)(y / 4) * 80 + x / 4], .45f); const auto& q = JUGO_TEXT[which]; Face& F = face(TF_UI, 24); chunky(W / 2 - textW(F, q.name) / 2, 22, q.name, 0xFFE040, 0xF09818); panel({ 24, 58, 272, 118 }); int y = block(36, 68, 248, q.what, 0xFFFFFF) + 6; y = block(36, y, 248, q.keys, 0xFFE880) + 6; words(36, y, str("Collect: ") + q.item, 0x90F0A0);
        const Set& s = which == 0 ? art->pack : which == 1 ? art->rakija : which == 2 ? art->meat : which == 3 ? art->vegetic : art->carton; put(s, 262, 170, which == 4 ? .5f : .8f); if (which < 4) mid(W / 2, 186, num(NEED) + " points are enough. Your best: " + num(GS.jugo[which]), 0xF0D8A0); else mid(W / 2, 186, "This is the last one. It is not nice.", 0xF0D8A0); if (fmodf(t, 1.2f) < .85f) mid(W / 2, 208, "Press Enter", 0xFFFFFF, true);
    }
    void close() {                                          // his face, from where the screen is
        using namespace jg; static const u32 RED[] = { 0x500810, 0x881018, 0xC02018, 0xE84820 }; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) px[(size_t)y * W + x] = RED[bb::tone(.95f - hypotf(x - 160.f, (y - 96.f) * 1.2f) / 230 + (((int)((atan2f(y - 96.f, x - 160.f) + t * .15f) * 5.1f + 100) & 1) ? .10f : 0), 4, x, y)]; const bool talks = pageT < talkT(); const float in = 1 - sat(pageT * 5); const int f = !talks ? 0 : fmodf(pageT, .26f) < .13f ? 0 : 1, sx = talks ? (int)(sinf(t * 43) * 2) : 0, sy = (int)(in * 90) + (talks ? (int)(sinf(t * 37) * 2) : 0);
        const Dots_& d = art->face[f]; for (int y = 0; y < 200; y++) for (int x = 0; x < W; x++) if (d[(size_t)y * W + x] != NO) dot1(x + sx, y + sy - 4, d[(size_t)y * W + x]); if (talks) for (int i = 0; i < 9; i++) { const float k = fmodf(t * 1.9f + i * .11f, 1); fillB((int)(160 + (i - 4) * 38 * k), (int)(170 + 60 * k * k + sy), 2 + (int)(k * 3), 2 + (int)(k * 3), 0xE8F8FF); }
        const auto l = wrapText(UIB(), said, 292); const int hh = (int)l.size() * 13 + 8, y0 = H - 6 - hh; fillB(8, y0, W - 16, hh, 0x000000); lineB(9, y0 + 1, W - 18, hh - 2, 0xF8F0D8); int left = (int)((pageT - .15f) * 38), y = y0 + 5; for (auto& s : l) { if (left > 0) ut(14, y, s.substr(0, left), 0xFFFFFF, true); left -= (int)s.size() + 1; y += 13; } for (int i = 0; i < g->lives; i++) put(art->mini, 4.f + i * 27, 3, 1);
    }
    void table() {
        using namespace jg; copy(art->bar); put(art->bust, 160, 177 + 1.5f * sinf(t * 1.6f), 1); for (int y = 176; y < H; y++) std::copy_n(art->bar.begin() + (size_t)y * W, W, px.begin() + (size_t)y * W);
        for (int i = 0; i < 3; i++) { const int x = 102 + i * 58; const bool on = i == pick_; const float lift = on ? (chosen >= 0 ? 10.f : 3 + 2 * sinf(t * 6)) : 0; for (int k = -13; k < 14; k++) for (int j = 0; j < 3; j++) if ((k + j) & 1) dot1(x + k, 219 + j, 0x301010); put(art->rakija, (float)x, 219 - lift, 1); if (on && chosen < 0) for (int k = 0; k < 6; k++) { fillB(x - 24 + k, 194 + k, 1, 11 - 2 * k, 0x104080); fillB(x + 24 - k, 194 + k, 1, 11 - 2 * k, 0x104080); } if (chosen >= 0) { const int m = order[i] + 1; const str s = m == 1 ? "WATER" : "x" + num(m); mid(x, 225, s, on ? 0xFFFFFF : 0xC0A0A0, on); } }
        panel({ 8, 8, W - 16, 32 }); if (chosen < 0) block(16, 13, W - 32, JUGO_PICK, 0xFFFFFF, true); else block(16, 13, W - 32, JUGO_BOTTLE[chosen], 0xFFE880, true); if (chosen < 0) mid(W / 2, 227, "Left, right, Enter", 0xF8E8A0);
    }
    void result() {
        using namespace jg; copy(page == LOST ? art->title : art->bar); ditherB(0, 0, W, H, page == LOST ? 0x300810 : 0x201008); panel({ 40, 44, 240, 140 }); const bool lost = page == LOST; mid(W / 2, 54, lost ? "THAT WAS ALL OF HIM" : str(JUGO_TEXT[which].name) + ", DONE", 0xFFE040, true); int y = 72; if (lost) y = block(52, 72, 216, JUGO_TEXT[which].lost, 0xF0D8A0, true); else mid(W / 2, 72, chosen == 0 ? num(g->score) + ", and a glass of water" : num(g->score) + " x " + num(chosen + 1), 0xF0D8A0); y = std::max(y + 4, 92); const str s = num((int)(won_ * sat(pageT * 1.6f))); Face& F = face(TF_UI, 24); chunky(W / 2 - textW(F, s) / 2, y, s, 0xFFFFFF, 0xF0C040); y += 30; if (record) mid(W / 2, y, "Your best so far!", 0x90F0A0); else mid(W / 2, y, "Best: " + num(GS.jugo[which]), 0xC8B090); y += 14; if (which < 4) mid(W / 2, y, GS.jugo[which] >= NEED ? "This one counts for the ???" : num(NEED - GS.jugo[which]) + " more and it counts for the ???", 0xFFE880); if (fmodf(t, 1.2f) < .85f) mid(W / 2, 200, "Press Enter", 0xFFFFFF, true);
    }
    void paint(bool act) {
        using namespace jg; Surf s = { px.data(), W, H, { 0, 0, W, H } }, *was = SF; SF = &s; const bool on = fmodf(t, 1.2f) < .85f; int pal = -1;
        switch (page) {
        case TITLE: if (art->ok >= 1) { copy(art->title); if (on) mid(82, 72, "Press Enter", 0xFFFFFF, true); } else { fillB(0, 0, W, H, 0); ut(8, 8, "JUGO.EXE", 0xC0C0C0); ut(8, 20, "Loading" + str((size_t)(t * 6) % 4, '.'), 0xC0C0C0); } break;
        case SELECT: games(); break; case INTRO: intro(); break; case FACE: close(); break; case BOTTLES: table(); pal = 5; break; case RESULT: case LOST: result(); break;
        case PLAY: paintGame(which, *art, eye, *g, t, act && !paused ? dt_ : 0, g->down || (g->won && which == 2) ? hurt : 0); hud(); if (!act) ditherB(0, 0, W, H, 0); pal = which; break;
        case THEEND: copy(art->finale); fillB(0, 0, W, 27, 0); block(6, 2, W - 12, "He declared nothing. She declared that he does the dishes now.", 0xFFE880, true); if (on && pageT > .8f) mid(W - 34, 226, "THE END", 0xFFE040, true); break;
        } SF = was; if (pal >= 0) art->pal[pal].on(px); const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* a = &px[(size_t)((y - at_.y) / DOT) * W]; u32* d = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) d[x] = a[(x - at_.x) / DOT] & 0xFFFFFF; }
    }
    void run(Box c, bool act) override {
        dt_ = std::min(g_dt, .05f); int nx; const int bar = c.y + 1; auto me = [] { return findW<JugoWin>(); }; at_ = { c.x, c.y + 20, VW, VH };
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "This game again (F2)", [me] { if (auto* m = me()) if (m->g) m->begin(m->which); } }, { "All games (Esc)", [me] { if (auto* m = me()) if (m->page > SELECT) m->backToGames(); } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == PLAY) m->paused ^= 1; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar, "jugo", "Jugo", JUGO_HELP, nx);
        if (act) {
            const bool click = IN_.press && hot(at_); const bool go = keyHit(VK_RETURN) || (page != PLAY && page != SELECT && page != BOTTLES && keyHit(VK_SPACE)); if (keyHit(VK_ESCAPE) && page > SELECT) backToGames(); if (keyHit('P') && page == PLAY) paused ^= 1; if (keyHit(VK_F2) && g) begin(which); if (page != PLAY && page != SELECT && page != TITLE && page != BOTTLES && hot(at_)) g_cursor = CU_HAND;
            if (!paused) { t += dt_; pageT += dt_; sayT -= dt_; if (page == PLAY) { rules(dt_, act); eye.tick(dt_); } else pages(go, click); music(dt_); } else if (go) paused = false; IN_.ch.clear();
        }
        paint(act);
    }
};

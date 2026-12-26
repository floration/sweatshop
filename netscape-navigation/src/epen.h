// epen.h - Epenstein3D, the window: keys, sounds, what is said, the bar at the bottom, the story and what comes after the bottle.
// The words are in epen_words.h, the house and the rules in epen_play.h, the people in epen_people.h, the title in epen_title.h and epen_logo.h,
// the other pictures in epen_art.h, the 3D view in epen_view.h.
#pragma once
#include "epen_view.h"

// A march for a man who is looking for something. Steps over the root, 99 is a rest
static const signed char EP_TUNE[4][8] = { { 0, 99, 0, 3, 7, 99, 6, 99 }, { 5, 99, 3, 99, 2, 3, 2, 99 }, { 0, 99, 0, 3, 8, 99, 7, 99 }, { 6, 5, 3, 2, 0, 99, 99, 99 } };
static const u8 EP_ROOT[8] = { 45, 45, 45, 45, 50, 50, 52, 45 };

struct EpWin : Win {
    // Painted on a small picture, LW x LH, and every dot of it covers DOT x DOT dots of the desktop. Only longer texts are finer
    static const int DOT = 2; enum Page { TITLE, STORY, GAME, TALLY };
    const int LH = BagWin::viewH() / DOT, LW = LH * 4 / 3, VH = LH * DOT, VW = LW * DOT; const float k = LH / 200.f;
    Dots low, old; std::shared_ptr<EpArt> art; std::unique_ptr<EpGame> g; EpView view;
    Page page = TITLE; int looks = 1, beat = 0, shown = 0; bool paused = false, best = false, front = true;
    float t = 0, pageT = 0, fizz = -1, sayT = 0, lookT = 0, glad = 0, musicAt = 0, thinkAt = 0; str said, by; Box at_ = {};

    EpWin() { title = "Epenstein3D"; icon = "epen"; w = VW + 8; h = VH + 48; art = epArt(LW, LH); low.assign((size_t)LW * LH, 0); }
    ~EpWin() { memset(HELD, 0, sizeof HELD); }
    void say(const str& s, float secs = 3.4f, const str& who = "") { said = s; sayT = secs; by = who; }
    bool waits() const { return paused || (!front && page == GAME); }
    void turnTo(Page p) { old = low; fizz = 0; page = p; pageT = 0; shown = 0; while (keyHit(VK_RETURN) || keyHit(VK_SPACE)) {} }
    void begin(u64 seed = 0) {
        g = std::make_unique<EpGame>(seed ? seed : (u64)DR.i(1 << 30) + 1); GS.epPlays++; saveState(); paused = best = false; musicAt = 1; thinkAt = 30; beat = 0; glad = 0; turnTo(GAME); for (int q : { VK_CONTROL, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }) while (keyHit(q)) {}
        helperEvent("epen", "start"); say(num((int)g->h.doors.size()) + " doors. One bottle. Space opens doors and asks people.", 6);
    }

    // ---- what is heard and said
    static void squeak(float vol, bool shut) {               // no two are the same, and all of them are awful
        const float a = DR.r(700, 1500), b = a * DR.r(1.3f, 2.2f), v = .085f * vol; if (shut) { sfx(b, a * .8f, .28f, v, WV_SAW, 0, .03f); sfx(90, 45, .12f, .20f * vol, WV_TRI, .38f); return; }
        sfx(a, b, .22f, v, WV_SAW, 0, .04f); sfx(b, a * 1.1f, .16f, v, WV_SAW, .20f, .02f); sfx(a * 1.2f, b * 1.25f, .30f, v, WV_SQR, .34f, .03f); sfx(300, 120, .5f, .05f * vol, WV_NOISE, 0, .05f);
    }
    str line(const EpWho& w) {
        const bool servant = w.kind < EpGame::SERVANTS; const int own = w.kind - (EpGame::SERVANTS + EpGame::MODELS - EP_NAMED); str s = own >= 0 && DR.ch(w.asked < 2 ? .85f : .6f) ? pick(EP_NAMES[own].says, DR) : !servant ? pick(EP_MODEL, DR) : !DR.ch(w.asked < 2 ? .62f : .35f) ? pick(EP_SERVANT, DR) : g->sameRoom() ? pick(EP_HINT_HERE, DR) : pick(EP_HINT, DR);
        return swapAll(swapAll(s, "{D}", g->toBottle()), "{N}", num((int)g->h.doors.size()));
    }
    static str called(int kind) {
        static const char* const JOB[EpGame::SERVANTS] = { "THE BUTLER", "THE MAID", "THE COOK", "THE FOOTMAN" }; const int own = kind - (EpGame::SERVANTS + EpGame::MODELS - EP_NAMED);
        return kind < EpGame::SERVANTS ? JOB[kind] : own < 0 ? "TOP MODEL" : EP_NAMES[own].name + str(", TOP MODEL");
    }
    void events() {
        for (size_t i = 0; i < g->ev.size(); i++) switch (g->ev[i]) {
        case EE_DOOR: squeak(1, false); if (sayT <= 0 || by.empty()) say(pick(EP_DOOR, DR), 1.1f); break;
        case EE_SHUT: squeak(.5f, true); break;
        case EE_WALL: sfx(170, 120, .10f, .14f, WV_TRI); say(pick(EP_WALL, DR), 2.6f); break;
        case EE_PORTRAIT: sfx(170, 120, .10f, .14f, WV_TRI); say(pick(EP_PORTRAIT, DR)); glad = 1.5f; break;
        case EE_TALK: { const EpWho& w = g->who[g->talker]; const float f = w.kind < EpGame::SERVANTS ? 150.f : 250.f; for (int j = 0; j < 5; j++) sfx(f * DR.r(.85f, 1.2f), f * DR.r(.8f, 1.1f), .07f, .09f, WV_SQR, j * .09f); say(line(w), 5, called(w.kind)); break; }
        case EE_OIL: sfx(520, 520, .07f, .12f, WV_SQR); sfx(780, 780, .12f, .12f, WV_SQR, .07f); say(EP_OIL[g->took].text, 4, "+" + num(EP_OIL[g->took].score) + "  " + EP_OIL[g->took].name); break;
        case EE_CALL: {                                      // three keys, each of them two tones as on a real one, and then it rings
            static const float LOW[] = { 697, 770, 852, 941 }, HIGH[] = { 1209, 1336, 1477 }; for (int j = 0; j < 3; j++) { const float a = LOW[DR.i(4)], b = HIGH[DR.i(3)]; sfx(a, a, .11f, .07f, WV_TRI, j * .16f); sfx(b, b, .11f, .06f, WV_TRI, j * .16f); }
            sfx(440, 440, .7f, .05f, WV_TRI, .75f); sfx(480, 480, .7f, .05f, WV_TRI, .75f); say(pick(EP_CALL, DR), 4.5f, "ON THE PHONE"); break; }
        case EE_FOUND: finish(); g->ev.clear(); return;
        }
        g->ev.clear(); if (g->clock > thinkAt && sayT <= 0) { thinkAt = (float)g->clock + DR.r(22, 40); say(pick(EP_THOUGHTS, DR), 4); }
    }
    void finish() {
        const int secs = std::max(1, (int)g->clock); GS.epDone++; best = !GS.epBest || secs < GS.epBest; if (best) GS.epBest = secs; saveState(); helperEvent("epen", "done"); turnTo(TALLY);
        static const u8 N[] = { 57, 60, 64, 69, 64, 69, 72 }; for (int i = 0; i < 7; i++) { const float f = midiHz(N[i]); sfx(f, f, i == 6 ? .9f : .13f, .09f, WV_SQR, .3f + i * .13f); sfx(f / 2, f / 2, i == 6 ? .9f : .13f, .07f, WV_TRI, .3f + i * .13f); }
    }
    void music(float dt) {
        if (!GS.music) return; musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.03f, musicAt + .165f); const int bar = beat / 8 % 8, in = beat % 8, n = EP_TUNE[bar % 4][in], root = EP_ROOT[bar]; beat++;
        if (n < 99 && beat / 64 % 3 != 1) { const float f = midiHz(root + 12 + n); sfx(f, f, .13f, .040f, WV_SQR); } if (in % 2 == 0) { const float f = midiHz(root - 12 + (in == 4 ? 7 : 0)); sfx(f, f, .13f, .085f, WV_TRI); } if (in == 4 || in == 7) sfx(1900, 1200, .05f, .035f, WV_NOISE);
    }
    void keys() {
        auto pressed = [](int q) { bool b = false; while (keyHit(q)) b = true; return b; }; auto on = [&](int a, int b) { const bool p = pressed(a), q = pressed(b); return HELD[a] || HELD[b] || p || q; };
        const bool l = on(VK_LEFT, VK_LEFT), r = on(VK_RIGHT, VK_RIGHT), alt = HELD[VK_MENU]; g->ahead = (int)on(VK_UP, 'W') - (int)on(VK_DOWN, 'S'); g->side = clampv((int)on('D', VK_OEM_PERIOD) - (int)on('A', VK_OEM_COMMA) + (alt ? (int)r - (int)l : 0), -1, 1); g->steer = alt ? 0 : (int)r - (int)l; g->run_ = HELD[VK_SHIFT] != 0;
        const bool a = pressed(VK_SPACE), b = pressed('E'); if (a || b) g->use = true; if (pressed(VK_CONTROL) || (IN_.press && hot(at_))) g->fire = true;
    }

    // ---- pictures. u, v: in the units of 320 x 200
    int X(float u) const { return (int)roundf(u * LW / 320); } int Y(float v) const { return (int)roundf(v * k); } int TX(float u) const { return at_.x + (int)roundf(u * LW / 320 * DOT); } int TY(float v) const { return at_.y + (int)roundf(v * k * DOT); }
    void big(float u, float v, const str& s, float size, u32 c, int al = 0) const {   // al: 0 in the middle, 1 ends there, 2 begins there
        Face& F = face(TF_IMPACT, std::max(9, (int)(size * k))); const int w_ = textW(F, s), x = X(u) - (al == 0 ? w_ / 2 : al == 1 ? w_ : 0), y = Y(v) - F.h / 2, d = std::max(1, (int)(k * .8f)); text(F, x + d, y + d, s, 0x000010); text(F, x, y, s, c);
    }
    void box(float u, float v, float a, float b, u32 c, u32 hi, u32 lo) const { const int x = X(u), y = Y(v), w_ = X(u + a) - x, h_ = Y(v + b) - y, d = std::max(1, (int)k); fillB(x, y, w_, h_, c); fillB(x, y, w_, d, hi); fillB(x, y, d, h_, hi); fillB(x, y + h_ - d, w_, d, lo); fillB(x + w_ - d, y, d, h_, lo); }
    void picture() const { const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &low[(size_t)((y - at_.y) / DOT) * LW]; u32* to = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) to[x] = from[(x - at_.x) / DOT]; } }
    static constexpr float BAR = 162, SIDE = 6, TOP = 5;     // where the bar begins, and how wide the frame around the view is

    void house() {
        fillB(0, 0, LW, LH, 0x004848); const int x0 = X(SIDE), y0 = Y(TOP), W = LW - 2 * x0, H = Y(BAR - 5) - y0; view.size(W, H); view.paint(*g, *art); const int e = std::max(1, (int)k); fillB(x0 - e, y0 - e, W + 2 * e, H + 2 * e, 0x002020); fillB(x0, y0 + H, W + e, e, 0x209090); fillB(x0 + W, y0, e, H + e, 0x209090);
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) low[(size_t)(y0 + y) * LW + x0 + x] = view.px[(size_t)y * W + x];
        ClipTo c({ x0, y0, W, H }); const float walk_ = std::min(1.f, g->pace / 4); const HvSpr& s = art->held; const int hx = LW / 2 - s.n / 2 + (int)(5 * k * walk_ * sinf(g->bob * PI_)) + (int)(48 * k), hy = y0 + H - s.n + (int)(4 * k + 3 * k * walk_ * fabsf(cosf(g->bob * PI_)) - 3 * k * smooth(0, .15f, g->call) * smooth(1.8f, 1.65f, g->call)); RoomWin::stamp(s, hx, hy);
        if (g->call > 0) {                                   // waves on both sides of the antenna, one after the other
            const float ax = hx + s.n * .405f, ay = hy + s.n * .05f + 2 * k; const int e = std::max(1, (int)(k * 1.2f)), n = 1 + (int)((1.8f - g->call) * 6) % 3; for (int i = 1; i <= n; i++) for (float a = -.75f; a <= .75f; a += .06f) for (int d : { -1, 1 }) fillB((int)(ax + d * (4 + i * 4.5f) * k * cosf(a)), (int)(ay + (4 + i * 4.5f) * k * sinf(a)), e, e, 0xF8E060);
        }
        if (waits()) ditherB(x0, y0, W, H, 0);
    }
    static const int HOLES = 7; static const Box& hole(int i) { static const Box H[HOLES] = { { 6, 165, 34, 31 }, { 42, 165, 56, 31 }, { 100, 165, 42, 31 }, { 144, 165, 32, 31 }, { 178, 165, 46, 31 }, { 226, 165, 40, 31 }, { 268, 165, 46, 31 } }; return H[i]; } static float mid(int i) { return hole(i).x + hole(i).w / 2.f; }
    void bar() {
        fillB(0, Y(BAR), LW, LH - Y(BAR), 0x0C2470); fillB(0, Y(BAR), LW, std::max(1, (int)k), 0x4878E0); for (int i = 0; i < HOLES; i++) { const Box& b = hole(i); box((float)b.x, (float)b.y, (float)b.w, (float)b.h, i == 3 ? 0x283040 : 0x101C58, 0x04082C, 0x4878E0); }
        const float v = 185; big(mid(0), v, "1", 16, 0xF8F8F8); big(mid(1), v, num(g->score), 16, 0xF8F8F8); big(mid(2), v, num(g->opened) + "/" + num((int)g->h.doors.size()), 13, 0xF8F8F8); big(mid(4), v, hvTime((float)g->clock), 15, 0xF8F8F8);
        static const char* const N[] = { "E", "SE", "S", "SW", "W", "NW", "N", "NE" }; big(mid(5), v, N[((int)roundf(g->yaw / (PI_ / 4)) + 8000) & 7], 16, 0xF8E060);
        lookT -= std::min(g_dt, .1f); if (lookT <= 0) { lookT = DR.r(.5f, 1.7f); looks = DR.i(3); } const HvSpr& s = art->face_[glad > 0 ? 3 : looks]; RoomWin::stamp(s, X(mid(3)) - s.n / 2, Y(180.5f) - s.n / 2);
        // what he is looking for: only its outline, as long as he does not have it
        const HvSpr& o = art->oil[EP_BABY]; const int H = Y(27), x0 = X(mid(6)) - H / 2, y0 = Y(167); for (int y = 0; y < H; y++) for (int x = 0; x < H; x++) if (o.c[(size_t)(y * o.n / H) * o.n + x * o.n / H] >> 24) dot1(x0 + x, y0 + y, 0x03061C);
        big(mid(6), 184, "?", 15, 0xF87CA8);
    }
    void labels() const { Face& F = face(TF_UI, 12); static const char* const L[] = { "FLOOR", "SCORE", "DOORS", "", "TIME", "FACING", "" }; for (int i = 0; i < HOLES; i++) text(F, TX(mid(i)) - textW(F, L[i]) / 2, TY(167.5f), L[i], 0xF8F8F8); }

    void backdrop(float f) { for (int i = 0; i < LW * LH; i++) low[i] = mixu(0, art->title.c[i], f); }
    void tally() {
        for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) low[(size_t)y * LW + x] = mixu(0, art->walls.t[EW_BLUE * ED_ALL][0][(size_t)(y & 63) * ET + (x & 63)], .42f); big(160, 18, "FLOOR 1", 22, 0xF8E060); big(160, 40, "OILED", 22, 0xF87CA8);
        const HvSpr& o = art->oil[EP_BABY]; const int N = Y(96), x0 = X(54) - N / 2, y0 = Y(74) + (int)(2 * k * sinf(t * 2)); for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { const u32 c = o.c[(size_t)(y * o.n / N) * o.n + x * o.n / N]; if (c >> 24) dot1(x0 + x, y0 + y, c & 0xFFFFFF); }
        static const char* const L[] = { "TIME", "PAR", "DOORS OPENED", "PEOPLE ASKED", "ENEMIES", "SQUEAKING", "SCORE" }; const int upTo = std::min(7, (int)((pageT - .9f) / .4f) + 1), secs = std::max(1, (int)g->clock);
        for (int i = 0; i < upTo; i++) { const float f = i + 1 == upTo ? sat((pageT - .9f - i * .4f) / .35f) : 1, v = 64 + i * 15.f + (i > 5) * 4; big(108, v, L[i], 12, 0xF8F8F8, 2); big(306, v, i == 0 ? hvTime((float)(int)(secs * f)) : i == 1 ? hvTime((float)g->par) : i == 2 ? num(g->opened) + " / " + num((int)g->h.doors.size()) : i == 3 ? num(g->asked) + " / " + num((int)g->who.size()) : i == 4 ? "0 / 0" : i == 5 ? num((int)(100 * (1 - f))) + "%" : num((int)(g->score * f)), 12, i == 0 && best ? 0xF8E060 : 0x70D8F8, 1); }
        if (upTo > shown) { shown = upTo; if (upTo > 0) { sfx(150, 60, .12f, .22f, WV_NOISE); sfx(120, 50, .12f, .22f, WV_TRI); } }
    }
    static void words(Face& F, int x, int y, const str& s, u32 c) { RoomWin::words(F, x, y, s, c); } static void wordsC(Face& F, int x, int y, const str& s, u32 c) { RoomWin::wordsC(F, x, y, s, c); }
    void fizzle(float dt) {                                  // the new picture comes through the old one dot by dot, in no order
        if (fizz < 0) return; fizz += dt; const u32 upTo = (u32)(std::min(1.f, fizz / .8f) * 4095); for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) if ((hash2(x, y, 398) & 4095) >= upTo) low[(size_t)y * LW + x] = old[(size_t)y * LW + x]; if (fizz >= .8f) fizz = -1;
    }
    void paint(float dt) {
        Surf s = { low.data(), LW, LH, { 0, 0, LW, LH } }, *was = SF; SF = &s; switch (page) { case TITLE: low = art->title.c; break; case STORY: backdrop(.26f); break; case GAME: house(); bar(); break; case TALLY: tally(); break; }
        SF = was; fizzle(dt); picture(); if (fizz >= 0) return; Face &F = face(TF_UI, 24), &S = face(TF_UI, 12); const int cx = at_.x + VW / 2; const bool on = fmodf(t, 1.2f) < .85f;
        if (page == TITLE) { if (on) wordsC(F, TX(186), TY(181), "Press Enter", 0xFFE060); if (GS.epBest) wordsC(S, TX(186), TY(181) - 14, "Best " + hvTime((float)GS.epBest), 0xF8C0D0); }
        else if (page == STORY) { Face& B = VH > 420 ? F : S; const int row = B.h + 2; int y = TY(16); for (auto* q : EP_STORY) { const u32 c = q == EP_STORY[0] ? 0xFFE060 : q == EP_STORY[3] ? 0xF8A0C0 : 0xFFFFFF; for (auto& l : wrapText(B, q, VW - TX(40) + at_.x)) { words(B, TX(20), y, l, c); y += row; } y += row / 2; } if (on) wordsC(F, cx, at_.y + VH - 34, "Press Enter", 0xFFE060); }
        else if (page == GAME) {
            labels(); if (sayT > 0) { int y = TY(TOP) + 6; const int x = TX(SIDE) + 8; Face& B = VH > 420 ? F : S; if (!by.empty()) { words(B, x, y, by, 0xF8A0C0); y += B.h + 1; } for (auto& l : wrapText(B, said, VW - 2 * (TX(SIDE) - at_.x) - 16)) { words(B, x, y, l, 0xFFF0B0); y += B.h + 1; } }
            if (waits()) wordsC(F, cx, TY(74), "PAUSED", 0xFFE060);
        } else if (pageT > 4.4f) { Face& B = VH > 420 ? F : S; int y = TY(168); for (auto& l : wrapText(B, "The first door opens without a sound. Nobody in the house has ever been this scared.", VW * 9 / 10)) { wordsC(B, cx, y, l, 0xFFF0B0); y += B.h + 1; } if (on) wordsC(F, cx, at_.y + VH - 30, "Press Enter", 0xFFE060); }
    }
    void loading(const Box& c) const {
        fillB(c.x, at_.y, c.w, VH, 0x004848); Face& F = face(TF_UI, 24); const float f = std::min(1.f, art->done / (float)std::max(1, art->all)); const str s = EP_LOADING[std::min(3, (int)(f * 4))]; const int bw = 300, bh = 96, x = c.x + (c.w - bw) / 2, y = at_.y + VH / 2 - bh / 2;
        wordsC(F, c.x + c.w / 2, y, "Get oiled!", 0xFFFFFF); wordsC(face(TF_UI, 12), c.x + c.w / 2, y + 34, s, 0xF8E060); fillB(x, y + 58, bw, 8, 0x002020); fillB(x, y + 58, (int)(bw * f), 8, 0xE02020); fillB(x, y + 58, (int)(bw * f), 2, 0xFF9090); if (hot(at_)) g_cursor = CU_BUSY;
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar_ = c.y + 1; auto me = [] { return findW<EpWin>(); }; at_ = { c.x, c.y + 20, VW, VH }; front = act;
        if (barWord(c.x + 2, bar_, "Game", nx)) openMenu(c.x + 2, bar_ + 18, { { "New game (F2)", [me] { if (auto* m = me()) if (m->art->ok) m->begin(); } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == GAME) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar_, "epen", "Epenstein3D", "Find the bottle of baby oil. It is somewhere in the house, and the house is large.\n\nArrow keys or W and S: walk and turn. A and D: step aside. Shift: run. Space or E: open a door, or ask somebody. Ctrl or the mouse button: call somebody. P: pause.\n\nServants often know which way it is. FACING at the bottom is your compass. Top models do not know.\n\nThere are no enemies.", nx);
        if (!art->ok) { loading(c); return; }
        if (act) {
            const bool click = IN_.press && hot(at_), enter = page != GAME && (keyHit(VK_RETURN) || keyHit(VK_SPACE)); if (!(page == GAME && waits())) { t += dt; pageT += dt; }
            if (keyHit(VK_F2)) begin(); else if (page == TITLE) { if ((enter || click) && fizz < 0) { turnTo(STORY); sfx(330, 330, .08f, .12f, WV_SQR); } }
            else if (page == STORY) { if ((enter || click) && fizz < 0) begin(); }
            else if (page == GAME) { if (keyHit('P')) paused = !paused; if (!paused) { sayT -= dt; glad -= dt; if (fizz < 0) { keys(); g->step(dt); music(dt); events(); } } }
            else if ((enter || click) && pageT > 1) { if (pageT < 4.4f) pageT = 4.4f; else turnTo(TITLE); }
            IN_.ch.clear();
        }
        paint(act ? dt : 0);
    }
};
// a game that needs the whole screen is in front, so Binny steps aside
static bool gameFront() { for (size_t i = WINS.size(); i-- > 0;) if (!WINS[i]->mini && !WINS[i]->dead) { Win* w = WINS[i].get(); return dynamic_cast<BagWin*>(w) || dynamic_cast<HooverWin*>(w) || dynamic_cast<RoomWin*>(w) || dynamic_cast<EpWin*>(w); } return false; }

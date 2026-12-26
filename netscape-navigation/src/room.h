// room.h - Room, the window: keys, sounds, what is said, the status bar, and what comes after the exit.
// The room is in room_level.h, the rules in room_play.h, the prerendered pictures in room_art.h, the 3D engine in quad_view.h.
#pragma once
#include "room_art.h"

// Sixteen bars for something with too much distortion. Steps over the root of the bar, 99 is a rest
static const signed char RM_RIFF[4][8] = { { 0, 0, 12, 0, 0, 10, 0, 7 }, { 0, 0, 12, 0, 3, 5, 6, 5 }, { 0, 0, 7, 0, 0, 8, 7, 3 }, { 12, 10, 7, 6, 5, 3, 1, 99 } };
static const u8 RM_ROOT[16] = { 33, 33, 33, 36, 33, 33, 31, 32, 38, 38, 33, 33, 41, 40, 33, 33 }, RM_LINE[16] = { 0, 1, 0, 1, 0, 1, 2, 3, 0, 1, 0, 1, 2, 2, 0, 3 };
static const char* const RM_ADDRESS[] = { "ROOMSOFT", "c/o Dennis's mother", "2nd door after the smell", "14 Carpet Road", "Dampford, Ohio 4430 1/2" };
static const char* const RM_PRINT = "PROVIDED BY ROOMSOFT FREE OF CHARGE  *  RETAIL PRICE $20.00  *  (C) 1997";
// what the man thinks when he has been in there for a while
static const char* const RM_THOUGHTS = "Nothing happens.|You have two arms. There is nothing for them.|Somebody has painted a horse.|It is quiet, apart from the music.|You could go back to the chair. It is still warm.|"
    "The boxes say ROOM. They are right.|You have been in worse rooms.|The coffee is moving. Nobody is stirring it.|You count the walls. Four again.";

struct RoomWin : Win {
    // Painted on a small picture, LW x LH, and every dot of it covers DOT x DOT dots of the desktop. Only longer texts are finer
    static const int DOT = 2, PAR = 15; enum Page { TITLE, GAME, TALLY, THANKS };
    const int LH = BagWin::viewH() / DOT, LW = LH * 4 / 3, VH = LH * DOT, VW = LW * DOT; const float k = LH / 200.f;
    Dots low, old; std::shared_ptr<RmArt> art; std::unique_ptr<RoomGame> g; QuadView view;
    Page page = TITLE; int VLH = 0, looks = 1, beat = 0, shown = 0; bool paused = false, best = false, front = true;
    float t = 0, pageT = 0, melt = -1, sayT = 0, lookT = 0, musicAt = 0, thinkAt = 0; str said; Box at_ = {}, link = {};

    RoomWin() { title = "Room"; icon = "room"; w = VW + 8; h = VH + 48; art = rmArt(LW, LH, (printFace().h + 4 + DOT - 1) / DOT); low.assign((size_t)LW * LH, 0); VLH = LH - art->bar; }
    ~RoomWin() { memset(HELD, 0, sizeof HELD); }
    Face& printFace() const { Face& F = face(TF_UI, 24); return textW(F, RM_PRINT) < VW - 8 ? F : face(TF_UI, 12); }   // the small print of the title
    void say(const str& s, float secs = 3.2f) { said = s; sayT = secs; }
    bool waits() const { return paused || (!front && g && g->st == RoomGame::PLAY); }
    void turnTo(Page p) { old = low; melt = 0; page = p; pageT = 0; shown = 0; sfx(90, 30, .9f, .16f, WV_NOISE); while (keyHit(VK_RETURN) || keyHit(VK_SPACE)) {} }
    void begin() {
        g = std::make_unique<RoomGame>(&art->room); GS.rmPlays++; saveState(); paused = best = false; musicAt = 1; thinkAt = 24; beat = 0; turnTo(GAME);
        for (int q : { VK_CONTROL, VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }) while (keyHit(q)) {}
        helperEvent("room", "start"); say(GS.rmDone ? pick("The same room again. It has been tidied.|You are back. It knew.|Room. Again.", DR) : str("This is the room. The exit is on the other side."), 5);
    }

    // ---- what is heard and said
    void events() {
        if (g->clock >= 60) achieve(ACH_ROOM_MINUTE);
        if (g->clock >= 3600) achieve(ACH_ROOM_HOUR);
        for (int e : g->ev) switch (e) {
        case RE_DOOR: sfx(60, 95, 1.4f, .26f, WV_SAW, 0, .1f); sfx(400, 200, 1.3f, .10f, WV_NOISE, 0, .1f); say("The door opens. There is nothing behind it", 4); break;
        case RE_NEAR: say("The exit. Space opens it", 4); break;
        case RE_NOTHING: sfx(170, 120, .10f, .14f, WV_TRI); say(pick("That does nothing|It is just there|You touch it. It stays the same|Only the exit does something", DR), 2.4f); break;
        case RE_SPLASH: sfx(900, 300, .25f, .14f, WV_NOISE); say(pick("Coffee. It is cold|You are standing in decaf", DR)); break;
        case RE_LAND: sfx(110, 50, .10f, .2f, WV_TRI); break;
        case RE_EXIT: finish(); g->ev.clear(); return;
        }
        g->ev.clear();
        if (g->clock > thinkAt && sayT <= 0 && !g->opening) { thinkAt = g->clock + DR.r(18, 30); say(pick(RM_THOUGHTS, DR), 4); }
    }
    void finish() {
        const int secs = std::max(1, (int)g->clock); GS.rmDone++; best = !GS.rmBest || secs < GS.rmBest; if (best) GS.rmBest = secs; saveState(); helperEvent("room", "done"); turnTo(TALLY);
        for (int i = 0; i < 5; i++) for (int o : { 0, 7, 12 }) { const float f = midiHz(45 + i * 3 + o); sfx(f, f, i == 4 ? 1.2f : .16f, .08f, WV_SAW, .2f + i * .15f); }
    }
    void music(float dt) {
        if (!GS.music || g->st != RoomGame::PLAY) return; musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.03f, musicAt + .136f);
        const int bar = beat / 8 % 16, in = beat % 8, n = RM_RIFF[RM_LINE[bar]][in]; beat++;
        if (n < 99) { const float f = midiHz(RM_ROOT[bar] + n); sfx(f, f, n ? .15f : .10f, .060f, WV_SAW); sfx(f * 1.498f, f * 1.498f, n ? .14f : .09f, .034f, WV_SAW); sfx(f * 2.01f, f * 2.01f, .12f, .020f, WV_SQR); }
        if (in % 4 == 0) sfx(130, 40, .10f, .16f, WV_TRI); if (in % 4 == 2) sfx(2400, 800, .09f, .07f, WV_NOISE); if (in & 1) sfx(7000, 5000, .03f, .022f, WV_NOISE);
    }
    void keys() {
        auto pressed = [](int q) { bool b = false; while (keyHit(q)) b = true; return b; }; auto on = [&](int a, int b) { const bool p = pressed(a), q = pressed(b); return HELD[a] || HELD[b] || p || q; };
        const bool l = on(VK_LEFT, VK_LEFT), r = on(VK_RIGHT, VK_RIGHT), alt = HELD[VK_MENU]; g->ahead = (int)on(VK_UP, 'W') - (int)on(VK_DOWN, 'S');
        g->side = clampv((int)on('D', VK_OEM_PERIOD) - (int)on('A', VK_OEM_COMMA) + (alt ? (int)r - (int)l : 0), -1, 1); g->steer = alt ? 0 : (int)l - (int)r; g->run_ = HELD[VK_SHIFT] != 0;
        const bool a = pressed(VK_SPACE), b = pressed('E'), c = pressed(VK_CONTROL), click = IN_.press && hot(at_) && IN_.my < at_.y + VLH * DOT; if (a || b || c || click) g->use = true;
    }

    // ---- pictures. u, v: in the units of 320 x 200
    // (those dots were taller than wide, so 320 of them are as long as 267 of ours)
    int X(float u) const { return (int)roundf(u * LW / 320); } int Y(float v) const { return (int)roundf(v * k); } int TX(float u) const { return at_.x + (int)roundf(u * LW / 320 * DOT); } int TY(float v) const { return at_.y + (int)roundf(v * k * DOT); }
    static void stamp(const HvSpr& s, int x, int y) { for (int j = 0; j < s.n; j++) for (int i = 0; i < s.n; i++) { const u32 c = s.c[(size_t)j * s.n + i]; if (c >> 24) dot1(x + i, y + j, c & 0xFFFFFF); } }
    void big(float u, float v, const str& s, float size, u32 c, int al = 0) const {   // chunky letters, in the small picture. al: 0 in the middle, 1 ends there, 2 begins there
        Face& F = face(TF_IMPACT, std::max(9, (int)(size * k))); const int w_ = textW(F, s), x = X(u) - (al == 0 ? w_ / 2 : al == 1 ? w_ : 0), y = Y(v) - F.h / 2, d = std::max(1, (int)(k * .8f)); for (int j = -d; j <= d; j++) for (int i = -d; i <= d; i++) if (i || j) text(F, x + i, y + j, s, 0x180400); text(F, x, y + d, s, mixu(c, 0, .55f)); text(F, x, y, s, c);
    }
    static void words(Face& F, int x, int y, const str& s, u32 c) { const int d = std::max(1, F.h / 12); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) text(F, x + i * d, y + j * d, s, 0); text(F, x, y, s, c); }
    static void wordsC(Face& F, int x, int y, const str& s, u32 c) { words(F, x - textW(F, s) / 2, y, s, c); }
    void picture() const { const Box q = meet(at_, SF->c); for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &low[(size_t)((y - at_.y) / DOT) * LW]; u32* to = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) to[x] = from[(x - at_.x) / DOT]; } }

    int lightAt(float a, float b) const { const float d = hypotf(a - g->x, b - g->y); return std::max(20, (int)view.dimmed(g->L->light(a, b), d)); }
    void chair() {
        const float x = RoomLevel::CHAIR_X, y = RoomLevel::CHAIR_Y; int dir = (int)roundf((atan2f(g->y - y, g->x - x) - (RoomLevel::CHAIR_YAW - PI_ / 2)) / (PI_ / 4) + 64) & 7; const bool flip = dir > 4; if (flip) dir = 8 - dir;
        view.sprite(art->chair[dir], { x, y, -.08f * RmArt::CHAIR }, RmArt::CHAIR, 0, VLH, lightAt(x, y), flip);
    }
    void world() {                                           // what one sees, onto the upper part of the small picture
        RoomLevel& L = *g->L; const float walk = std::min(1.f, g->pace / 4), sway = sinf(g->bob * TAU); for (size_t i : L.coffee) L.quads[i].tex = RT_COFFEE + (int)(g->clock * 5) % 4;
        view.size(LW, VLH, 1.28f, VLH * .5f + 1.2f * k * walk * sway); view.fade.resize(80); for (int i = 0; i < 80; i++) view.fade[i] = (int)(268 / (1 + .001f * i * i));
        view.look(L.quads, L.tex, { { g->x, g->y, g->z - g->sink + RoomGame::EYE + .035f * walk * sway }, g->yaw, false }); hvSplit(2, [&](int i) { view.surfaces(L.tex, VLH * i / 2, VLH * (i + 1) / 2); }); chair();
        const bool dim = waits(); for (int y = 0; y < VLH; y++) for (int x = 0; x < LW; x++) low[(size_t)y * LW + x] = dim && (x + y) & 1 ? 0 : view.px[(size_t)y * LW + x];
    }
    void status() {                                          // everything one could need to know
        const float v0 = VLH / k; const u32 R = 0xE03018; for (int y = 0; y < art->bar; y++) for (int x = 0; x < LW; x++) dot1(x, VLH + y, art->panel.c[(size_t)y * LW + x]);
        auto put = [&](int i, const str& s, float size, float du = 0) { big(RmArt::middle(i) + du, v0 + 13.5f, s, size, R); }; put(0, "1", 21); put(1, "100%", 21); put(3, "2", 21, -13); put(3, "2", 21, 13); put(4, hvTime(g->clock), 21);
        lookT -= std::min(g_dt, .1f); if (lookT <= 0) { lookT = DR.r(.4f, 1.4f); looks = DR.i(3); }
        const int heat = clampv((int)(g->clock / 20), 0, RmArt::HEAT - 1); const HvSpr& f = g->grin > 0 ? art->grin[heat] : art->face_[heat][looks]; stamp(f, X(160) - f.n / 2, VLH + Y(17) - f.n / 2);   // the longer he stays, the warmer it gets
    }
    void labels() const {                                    // the small lettering of the status bar
        Face& F = face(TF_UI, 12); const int y = TY(VLH / k + 25.5f) - 6; auto mid = [&](float u, const char* s) { text(F, TX(u) - textW(F, s) / 2, y, s, 0xE8C088); };
        mid(RmArt::middle(0), "ROOMS"); mid(RmArt::middle(1), "HEALTH"); mid(RmArt::middle(3) - 13, "ARMS"); mid(RmArt::middle(3) + 13, "LEGS"); mid(RmArt::middle(4), "TIME");
    }

    // ---- what comes after the exit
    static u32 hexDim(u32 c, float f) { return mixu(0, c, f); }
    void paper(float f, int t_) const { const HvTex& T = art->room.tex[t_]; const int n = 1 << T.bits; for (int y = 0; y < LH; y++) for (int x = 0; x < LW; x++) dot1(x, y, hexDim(T.m[0][(size_t)(n - 1 - (int)(y / k * 1.3f) % n) * n + (int)(x / k * 1.3f) % n] & 0xFFFFFF, f)); }
    void tally() {
        for (int i = 0; i < LW * LH; i++) low[i] = hexDim(art->title.c[i], .34f); big(160, 24, "THE ROOM", 26, 0xE8A848); big(160, 48, "IS FINISHED", 18, 0xE03018);
        const int secs = std::max(1, (int)g->clock), upTo = std::min(5, (int)((pageT - .9f) / .45f) + 1); static const char* const L[] = { "ROOMS", "EXITS", "TIME", "PAR", "BEST" };
        for (int i = 0; i < upTo; i++) {
            const float v = 82 + i * 18.f + (i > 1) * 8, f = i + 1 == upTo ? sat((pageT - .9f - i * .45f) / .4f) : 1; big(70, v, L[i], 14, 0xF0E0C0, 2);
            big(250, v, i < 2 ? num((int)(100 * f)) + "%" : hvTime(i == 2 ? (float)(int)(secs * f) : i == 3 ? (float)PAR : (float)GS.rmBest), 14, i == 4 && best ? 0xFFE060 : 0xE03018, 1);
        }
        if (upTo > shown) { shown = upTo; if (upTo > 0) { sfx(150, 60, .14f, .26f, WV_NOISE); sfx(120, 50, .12f, .24f, WV_TRI); } }
    }
    void thanks() { paper(.34f, RT_PAPER); const HvSpr& e = art->envelope; const int x = X(243) - e.n / 2, y = Y(78) - e.n / 2 + (int)(1.6f * k * sinf(t * 1.4f)); for (int j = 0; j < e.n; j++) for (int i = 0; i < e.n; i++) if (e.c[(size_t)j * e.n + i] >> 24) dot1(x + i + X(3), y + j + Y(4), 0x100C04); stamp(e, x, y); big(160, 17, "THANK YOU FOR PLAYING ROOM", 20,0xE8A848); }
    void thanksText() {                                      // the small print, and where to find us
        Face& F = face(TF_UI, VH > 450 ? 24 : 12); const int row = F.h + (VH > 450 ? 1 : 3), x = TX(14), wide = TX(178) - x; int y = TY(33); auto put = [&](const str& s, u32 c) { for (auto& l : wrapText(F, s, wide)) { words(F, x, y, l, c); y += row; } y += row / 3; };
        put("Shareware version. It has 1 room.", 0xFFFFFF); put("The registered version has MORE ROOMS:", 0xFFE060); static const char* const MORE[] = { "KITCHEN. It has a sink", "HALLWAY. It is long", "ROOM 2. Like this one, but 2", "BATHROOM. Somebody is in it", "OUTSIDE. Not finished" }; for (auto* s : MORE) { words(F, x + row / 2, y, str("- ") + s, 0xF0D8A8); y += row; }
        y += row / 3; put("If you want more rooms, send $20 in an envelope to Roomsoft.", 0xFFFFFF); const int ax = TX(243); int ay = TY(130); for (auto* s : RM_ADDRESS) { wordsC(F, ax, ay, s, s == RM_ADDRESS[0] ? 0xFFE060 : 0xFFFFFF); ay += row; }
        words(F, x, y, "No coins. They rattle.", 0xB8A070); const str url = gameUrl("room"); Face& U = face(TF_UI, 24); const int uw = textW(U, url); link = { at_.x + (VW - uw) / 2, at_.y + VH - 34, uw, 26 }; const bool over = hot(link); words(U, link.x, link.y, url, over ? 0xFFFFFF : 0x80C8FF); fillB(link.x, link.y + 23, uw, 2, over ? 0xFFFFFF : 0x80C8FF); if (over) { g_cursor = CU_HAND; if (IN_.press) { browse(url); IN_.press = false; } }
    }
    void titleText() const {                                 // the small print on its black strip, and what to press
        Face& P = printFace(); const int top = at_.y + (LH - art->strip) * DOT; text(P, at_.x + (VW - textW(P, RM_PRINT)) / 2, top + (art->strip * DOT - P.h) / 2, RM_PRINT, 0xE8B838);
        const int x = at_.x + VW * 86 / 100; if (fmodf(t, 1.2f) < .85f) wordsC(face(TF_UI, 24), x, at_.y + VH * 62 / 100, "Press Enter", 0xFFE060);
        if (GS.rmBest) wordsC(face(TF_UI, 12), x, at_.y + VH * 62 / 100 + 28, "Best " + hvTime((float)GS.rmBest), 0xF0B080);
    }
    void melting(float dt) {                                 // the old picture runs down, and the new one was behind it all the time
        if (melt < 0) return; melt += dt; bool any_ = false; for (int x = 0; x < LW; x++) { const int c = x / 2; const float wait = .10f * hash2(c / 3, 7, (int)page) / 4294967296.f + .42f * bNoise(c * .16f + page * 31, 3, 261), q = std::max(0.f, melt - wait), y = std::min(q * q * 900, q * 260 + 20) * k; const int s = (int)y; if (s >= LH) continue; any_ = true; for (int j = s; j < LH; j++) low[(size_t)j * LW + x] = old[(size_t)(j - s) * LW + x]; } if (!any_) melt = -1;
    }

    void paint(float dt) {
        Surf s = { low.data(), LW, LH, { 0, 0, LW, LH } }, *was = SF; SF = &s;
        switch (page) { case TITLE: low = art->title.c; break; case GAME: world(); status(); break; case TALLY: tally(); break; case THANKS: thanks(); break; }
        SF = was; melting(dt); picture(); if (melt >= 0) return; Face& F = face(TF_UI, 24); const int cx = at_.x + VW / 2;
        if (page == TITLE) titleText();
        else if (page == GAME) {
            labels(); if (sayT > 0) { int y = at_.y + 6; for (auto& l : wrapText(F, said, VW - 20)) { words(F, at_.x + 10, y, l, 0xFFE8A0); y += 25; } }
            if (waits()) wordsC(F, cx, TY(74), "PAUSED", 0xFFE060);
        } else if (page == TALLY) { if (pageT > 4 && fmodf(t, 1.2f) < .85f) wordsC(F, cx, at_.y + VH - 32, "Press Enter", 0xFFE060); } else thanksText();
    }
    void loading(const Box& c) const {
        fillB(c.x, at_.y, c.w, VH, 0); Face& F = face(TF_UI, 24); const float f = art->done / (float)std::max(1, art->all); const str s = f < .2f ? "Building the room" : f < .4f ? "Carrying everything out of it" : "Asking him to sit down";
        text(F, c.x + (c.w - textW(F, s)) / 2, at_.y + VH / 2 - 40, s, 0xE8A848);
        const int bw = 300, x = c.x + (c.w - bw) / 2, n = (int)((bw - 8) * std::min(1.f, f)); bevel(x, at_.y + VH / 2, bw, 22, true, 0); for (int i = 0; i + 9 <= n; i += 11) fillB(x + 4 + i, at_.y + VH / 2 + 4, 9, 14, 0xB84818); if (hot(at_)) g_cursor = CU_BUSY;
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar = c.y + 1; auto me = [] { return findW<RoomWin>(); }; at_ = { c.x, c.y + 20, VW, VH }; front = act;
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "New game (F2)", [me] { if (auto* m = me()) if (m->art->ok) m->begin(); } }, { "Pause (P)", [me] { if (auto* m = me()) if (m->page == GAME) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar, "room", "Room", "You are in a room. You want to be out of it.\n\nArrow keys or W and S: walk and turn. A and D: step aside. Shift: run. Space, Ctrl or the mouse button: open the exit. P: pause.\n\nThe exit is in the east wall, under the red sign. It is not locked.\n\nNothing else in here does anything.", nx);
        if (!art->ok) { loading(c); return; }
        if (act) {
            const bool click = IN_.press && hot(at_), enter = page != GAME && (keyHit(VK_RETURN) || keyHit(VK_SPACE)); if (!(page == GAME && waits())) { t += dt; pageT += dt; }
            if (keyHit(VK_F2)) begin(); else if (page == TITLE) { if ((enter || click) && melt < 0) begin(); }
            else if (page == GAME) { if (keyHit('P')) paused = !paused; if (!paused) { sayT -= dt; if (melt < 0 || melt > .5f) { keys(); g->step(dt); music(dt); events(); } } }
            else if (page == TALLY) { if ((enter || click) && pageT > 1) { if (pageT < 4) pageT = 4; else turnTo(THANKS); } }
            else if (page == THANKS) { if (enter && pageT > 1.5f) turnTo(TITLE); }
            IN_.ch.clear();
        }
        paint(act ? dt : 0);
    }
};
// a game that needs the whole screen is in front, so Binny steps aside
static bool gameFront() { for (size_t i = WINS.size(); i-- > 0;) if (!WINS[i]->mini && !WINS[i]->dead) { Win* w = WINS[i].get(); return dynamic_cast<BagWin*>(w) || dynamic_cast<HooverWin*>(w) || dynamic_cast<RoomWin*>(w); } return false; }

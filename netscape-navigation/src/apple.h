// apple.h - Apple Eater. The snake game from the telephone, except that there is only one row.
// The picture is a real 84 x 48 screen with ink that is on or off; the window shows it six times as big, with slow ink.
// The row goes around: out at one end, in at the other. Turning around means biting your own neck.
#pragma once

static const int LW = 84, LH = 48, LZ = 6, ROW = 20, ACELL = 4, APPLES = ROW - 3;
// The scores with an achievement. An apple is worth the level, so there are 17 on level 1 and 153 on level 9 for a full row. The third
// one is the smallest score that needs level 7 or 8 (it is 7 apples on level 7) and then a snake that bites its neck on purpose.
static constexpr int AP_SLOW = APPLES * 1, AP_FAST = APPLES * 9, AP_FULL = 49;
static constexpr bool apScore(int score, int lvl) { return score > 0 && score % lvl == 0 && score / lvl <= APPLES; }   // can this level end with it?
static constexpr bool apOnly(int score) {                    // level 7 or 8 can, before the row is full, and no other level can
    for (int l = 1; l <= 9; l++) if (l != 7 && l != 8 && apScore(score, l)) return false;
    return (apScore(score, 7) && score < APPLES * 7) || (apScore(score, 8) && score < APPLES * 8);
}
static constexpr int apSmallest() { int s = 1; while (!apOnly(s)) s++; return s; }
static_assert(AP_SLOW == 17 && AP_FAST == 153 && AP_FULL == apSmallest(), "the row has another size now: change the numbers in achieve_list.h too");
enum { AS_SPLASH, AS_MENU, AS_HELP, AS_PLAY, AS_BITE, AS_OVER };
struct AppleWin : Win {
    int st = AS_SPLASH, sel = 0, dir = 1, want = 1, apple = -1, score = 0, eaten = 0, noKey = 0; float t = 0, tst = 0, acc = 0, noT = 0; bool best = false; str why; std::vector<int> sn; u32 px[LW * LH]; float ink[LW * LH] = {};
    AppleWin() { title = "Apple Eater"; icon = "apple"; w = 556; h = 420 + 20; }
    void to(int s) { st = s; tst = 0; }
    static int cell(int c) { return (c + ROW) % ROW; }
    void place() { if ((int)sn.size() >= ROW) { apple = -1; return; } do apple = DR.i(ROW); while (std::find(sn.begin(), sn.end(), apple) != sn.end()); }
    void start() { sn = { 5, 4, 3 }; dir = want = 1; score = eaten = 0; acc = 0; noT = 0; best = false; place(); to(AS_PLAY); helperEvent("game", "apple"); }
    void beep(float a, float b, float d) { sfx(a, b, d, .12f, WV_SQR); }
    void step() {
        bool turned = want != dir; dir = want; int n = cell(sn[0] + dir);
        if (std::find(sn.begin(), sn.end(), n) != sn.end()) { why = turned ? "You bit your neck" : "You bit your tail"; best = score > GS.appleTop; if (best) GS.appleTop = score; saveState(); if (score == AP_SLOW) achieve(ACH_APPLE_17); if (score == AP_FAST) achieve(ACH_APPLE_153); if (score == AP_FULL) achieve(ACH_APPLE_49); to(AS_BITE); beep(300, 280, .16f); sfx(220, 200, .3f, .12f, WV_SQR, .18f); return; }
        sn.insert(sn.begin(), n); if (n == apple) { eaten++; score += GS.appleLvl; beep(1400, 1400, .05f); place(); } else sn.pop_back();
    }
    void press(int k) {   // the phone's keys: 2 up, 8 down, 4 left, 6 right, 5 the big one in the middle, 0 back
        if (k == 0) { if (st != AS_PLAY || tst > .2f) to(st == AS_MENU ? AS_SPLASH : AS_MENU); return; }
        switch (st) {
        case AS_PLAY: if (k == 4) want = -1; else if (k == 6) want = 1; else if (k == 2 || k == 8) { noKey = k; noT = 1; } break;
        case AS_MENU: if (k == 2 || k == 8) sel = (sel + (k == 2 ? 3 : 1)) % 4; else if (sel == 1 && k != 5) GS.appleLvl = clampv(GS.appleLvl + (k == 4 ? -1 : 1), 1, 9); else if (sel == 1) GS.appleLvl = GS.appleLvl % 9 + 1; else if (k == 5 && sel == 0) { beep(900, 900, .04f); start(); return; } else if (k == 5 && sel == 3) to(AS_HELP); beep(900, 900, .03f); break;
        case AS_BITE: break;
        case AS_OVER: if (k == 5 && tst > .4f) to(AS_MENU); break;
        default: to(AS_MENU); beep(900, 900, .03f); }
    }
    // ---- the little screen
    static void mid(int y, const str& s, bool b = false) { ut((LW - textW(b ? UIB() : UI(), s) + 1) / 2, y, s, 1, b); }
    static void row(int y) { fillB(0, y - 3, LW, 1, 1); fillB(0, y + 5, LW, 1, 1); }
    void snake(int y, const std::vector<int>& s, int d) {
        for (size_t i = 0; i < s.size(); i++) { int x = 2 + s[i] * ACELL; fillB(x, y, 3, 3, 1); if (i + 1 < s.size()) { int q = s[i + 1] - s[i]; if (q == 1) fillB(x + 3, y, 1, 3, 1); else if (q == -1) fillB(x - 1, y, 1, 3, 1); if (i & 1) dot1(x + 1, y + 1, 0); } if (!i) dot1(x + 1, y, 0); }
        if (!s.empty() && s.size() < ROW) { int x = 2 + s[0] * ACELL + (d > 0 ? 3 : -1); if (fmodf(t, .5f) < .2f) dot1(x, y + 1, 1); }
    }
    void screen() {
        std::fill_n(px, LW * LH, 0u); Surf s = { px, LW, LH, { 0, 0, LW, LH } }; Surf* old = SF; SF = &s;
        switch (st) {
        case AS_SPLASH: { mid(3, "Apple Eater", true); std::vector<int> b; int h = (int)(t * 7); for (int i = 0; i < 6; i++) b.push_back(cell(h - i)); row(23); snake(23, b, 1); if (fmodf(t, 1) < .6f) mid(34, "press 5"); break; }
        case AS_MENU: { const str L[4] = { "New game", "Level: " + num(GS.appleLvl), "Top: " + num(GS.appleTop), "Help" }; for (int i = 0; i < 4; i++) { if (i == sel) fillB(0, i * 12, LW, 12, 1); ut(4, i * 12 + 1, L[i], i == sel ? 0 : 1, i == sel); } break; }
        case AS_HELP: mid(0, "Eat apples."); mid(12, "Do not eat"); mid(24, "yourself."); mid(36, "1 row only."); break;
        case AS_PLAY: case AS_BITE: {
            if (st == AS_BITE) mid(1, eaten >= APPLES ? "No apples left" : "Ouch!"); else if (noT > 0) mid(1, noKey == 2 ? "There is no up" : "No down either"); else { str q = num(score); while (q.size() < 4) q = "0" + q; ut(2, 1, q, 1); }
            const int y = 24; row(y); if (st == AS_PLAY || fmodf(tst, .3f) < .17f) snake(y, sn, dir); if (apple >= 0) { int x = 2 + apple * ACELL; dot1(x + 1, y, 1); dot1(x, y + 1, 1); dot1(x + 2, y + 1, 1); dot1(x + 1, y + 2, 1); dot1(x + 2, y - 1, 1); } if (st == AS_BITE) mid(34, "B" + why.substr(5)); break; }
        case AS_OVER: mid(1, "Game over!", true); mid(17, "Score: " + num(score)); if (best) mid(32, "Top score!"); else if (eaten < APPLES) mid(32, num(APPLES - eaten) + " left"); break; }
        SF = old;
    }
    static void slab(Box b, int r, u32 a, u32 z) { for (int j = 0; j < b.h; j++) { int k = j < r ? r - j : j >= b.h - r ? j - (b.h - r) + 1 : 0, i = k ? r - (int)sqrtf((float)std::max(0, r * r - k * k)) : 0; fillB(b.x + i, b.y + j, b.w - 2 * i, 1, mixu(a, z, (float)j / b.h)); } }
    void run(Box c, bool act) override {
        static const int VK[][2] = { { VK_UP, 2 }, { VK_DOWN, 8 }, { VK_LEFT, 4 }, { VK_RIGHT, 6 }, { VK_RETURN, 5 }, { VK_SPACE, 5 }, { VK_ESCAPE, 0 }, { 'W', 2 }, { 'S', 8 }, { 'A', 4 }, { 'D', 6 }, { '2', 2 }, { '8', 8 }, { '4', 4 }, { '6', 6 }, { '5', 5 }, { VK_NUMPAD2, 2 }, { VK_NUMPAD8, 8 }, { VK_NUMPAD4, 4 }, { VK_NUMPAD6, 6 }, { VK_NUMPAD5, 5 } };
        if (act) { for (auto& k : VK) if (keyHit(k[0])) press(k[1]); IN_.ch.clear(); }
        auto me = [] { return findW<AppleWin>(); }; int nx; if (barWord(c.x + 2, c.y + 1, "Game", nx)) openMenu(c.x + 2, c.y + 19, { { "New game", [me] { if (auto* m = me()) m->start(); } }, { "Menu", [me] { if (auto* m = me()) m->to(AS_MENU); } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, c.y + 1, "apple", "Apple Eater", "You are the snake from the telephone. There is one row. It goes around.\n\nLeft and right, or 4 and 6: turn around. If you turn around you bite your neck. Up and down do nothing. There is no up.\n\nEat apples until there are none left. Each one makes you longer. 5 is yes, C is back.", nx);
        // the phone around it
        c.y += 20; c.h -= 20; fillB(c.x, c.y, c.w, c.h, U_FACE); slab({ c.x + 3, c.y + 3, c.w - 6, c.h - 6 }, 26, 0x46546C, 0x1C2433); slab({ c.x + 10, c.y + 10, c.w - 20, LH * LZ + 28 }, 18, 0x10141C, 0x1A202C); const int X = c.x + (c.w - LW * LZ) / 2, Y = c.y + 24;
        static const struct { int k; const char* s; } KEYS[] = { { 0, "C" }, { 4, "4  <" }, { 2, "2  ^" }, { 5, "5" }, { 8, "8  v" }, { 6, "6  >" } }; for (int i = 0; i < 6; i++) { Box b = { c.x + 30 + i * 83, c.y + c.h - 47, 74, 32 }; bool ov = hot(b), dn = ov && IN_.down; slab({ b.x, b.y + 2, b.w, b.h }, 15, 0x0C1018, 0x0C1018); slab({ b.x, b.y + dn, b.w, b.h }, 15, ov ? 0xF4F6F8 : 0xDCE0E4, 0x98A0AA); ut(b.x + (b.w - textW(UIB(), KEYS[i].s)) / 2, b.y + 10 + dn, KEYS[i].s, 0x1C2433, true); if (ov) g_cursor = 1; if (ov && IN_.press) press(KEYS[i].k); }
        if (act) { float dt = std::min(g_dt, .1f); t += dt; tst += dt; noT -= dt; if (st == AS_PLAY) { float s = .30f - .03f * GS.appleLvl; acc += dt; while (acc >= s && st == AS_PLAY) { acc -= s; step(); } } if (st == AS_BITE && tst > 1.7f) { to(AS_OVER); helperEvent("apple", num(score)); } }
        screen(); const float k = sat(g_dt * 22); fillB(X - 6, Y - 6, LW * LZ + 12, LH * LZ + 12, 0x9DB83A); for (int j = 0; j < LH; j++) for (int i = 0; i < LW; i++) { float& a = ink[j * LW + i]; a += ((px[j * LW + i] ? 1.f : 0.f) - a) * k; if (a < .02f) { fillB(X + i * LZ, Y + j * LZ, LZ - 1, LZ - 1, 0x98B337); continue; } fillB(X + i * LZ + 2, Y + j * LZ + 2, LZ, LZ, mixu(0x9DB83A, 0x7F9A30, a)); }
        for (int j = 0; j < LH; j++) for (int i = 0; i < LW; i++) { float a = ink[j * LW + i]; if (a >= .02f) fillB(X + i * LZ, Y + j * LZ, LZ - 1, LZ - 1, mixu(0x98B337, 0x1E2A12, a)); }
        if (!act) { ditherB(X, Y, LW * LZ, LH * LZ, 0x98B337); }
    }
};

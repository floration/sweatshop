// calc.h - the Calculator. 0 to 9, + - * / and = are correct. The other keys do something too.
//   a new key    one row in CALC_ODD, in the order they have on the calculator
//   a new word   one row in CALC_WORDS: the number, how it reads on its head, and what happens then
#pragma once

// ------------------------------------------------------------------ the keys that should not be there
struct CalcOdd { const char* s; u32 c; str (*f)(double& v, double old); };   // v: the number on the display. old: the result before that. Returns what the calculator says about it
static str calcDigits(double v) { return num((long long)std::min(9999999999.0, floor(fabs(v)))); }
static double calcBack(const str& s, double like) { const double v = strtod(s.empty() ? "0" : s.c_str(), nullptr); return like < 0 ? -v : v; }
static const u32 CK_RED = 0xC00000, CK_DARK = 0x800000, CK_BLUE = 0x0000C0, CK_NAVY = 0x000080;
static const CalcOdd CALC_ODD[] = {
    { "Flip", CK_DARK, nullptr },                           // the window does this one itself
    { "Nap", CK_DARK, [](double& v, double) { v -= 8; return str("It slept for 8 hours. They are gone."); } },
    { "Blame", CK_DARK, [](double& v, double) { v = -v; return str(v < 0 ? "It is your fault now." : "It was Gary. It is always Gary."); } },
    { "Egg", CK_RED, [](double& v, double) { v = (floor(v / 12) + 1) * 12; return str("Rounded up. They only come in twelves."); } },
    { "Mom", CK_RED, [](double& v, double) { if (v > 20) { v = 20; return str("Mom says 20 is plenty. Put it back."); } v += 2; return str("Mom says you are too thin. Have 2 more."); } },
    { "Wet", CK_RED, [](double& v, double) { str s = calcDigits(v); for (char& c : s) c = c == '9' ? '0' : c + 1; v = calcBack(s, v); return str("Every digit is a bit swollen."); } },
    { "Tue", CK_RED, [](double& v, double old) { v = old; return str("This is what it was on Tuesday."); } },
    { "Frog", CK_NAVY, [](double& v, double) { str s = calcDigits(v); if (s.size() < 2) { v += 1; return str("Nowhere to jump. It sat on it."); } s = s.back() + s.substr(0, s.size() - 1); v = calcBack(s, v); return str("The last one jumped to the front."); } },
    { "Duck", CK_NAVY, [](double& v, double) { str s = calcDigits(v), o; for (char c : s) if (c != '2') o += c; if (o.size() == s.size()) { v = calcBack(s + "2", v); return str("A duck came."); } v = calcBack(o, v); return str("The ducks have left."); } },
    { "Salt", CK_NAVY, [](double& v, double) { v += (1 + DR.i(9)) * .01; return str("A pinch. You can not take it out again."); } },
    { "+/or", CK_BLUE, [](double& v, double) { if (DR.i(2)) { v += 1; return str("And."); } return str("Or."); } },
    { "?", CK_BLUE, [](double& v, double) { const bool yes = DR.i(2) != 0; v = yes; return str(yes ? "Yes." : "No."); } },
};
static const int CALC_ODDS = (int)(sizeof CALC_ODD / sizeof *CALC_ODD);

// ------------------------------------------------------------------ what it can say when it stands on its head
struct CalcWord { const char *digits, *word; void (*f)(int x, int y); };      // x, y: where the calculator is, things can come out of it
static void binnyHello();                                   // binny.h
static const CalcWord CALC_WORDS[] = {
    { "5318008", "BOOBIES", [](int x, int y) { auto play = [] { showW<BoobyWin>(); }; if (GS.booby) { play(); return; } GS.booby = 1; saveState(); iconArrives("booby", x, y, play); } },
    { "7734", "hELL", [](int x, int y) { if (GS.hell) { toast("Room is already on your desktop. You can leave it alone."); return; } GS.hell = 1; saveState(); iconArrives("room", x, y, nullptr); } },
    { "07734", "hELLO", [](int, int) { binnyHello(); } },
};

struct CalcWin : Win {
    static constexpr double TURN = 620;                     // how long it takes to turn over
    str shown = "0", remark, told; double acc = 0, old = 0, lastB = 0; char op = 0, lastOp = 0; bool fresh = true, typed = false;
    bool head = false; double turnAt = -1e9, still = 0, napUntil = 0;       // head: it stands on it
    CalcWin() { title = "Calculator"; icon = "calc"; w = 276; h = 284; }

    // ---- counting
    double value() const { return shown == "E" ? 0 : strtod(shown.c_str(), nullptr); }
    static str write(double v) {
        if (!(fabs(v) < 1e10)) return "E"; char b[40]; const int whole = (int)calcDigits(v).size(); snprintf(b, sizeof b, "%.*f", std::max(0, 9 - whole), v); str s = b;
        if (has(s, ".")) { while (s.back() == '0') s.pop_back(); if (s.back() == '.') s.pop_back(); } return s == "-0" ? "0" : s;
    }
    void show(double v) { old = value(); shown = write(v); fresh = true; changed(); }
    void changed() { still = g_now; told.clear(); }
    static double count(double a, char o, double b) { return o == '+' ? a + b : o == '-' ? a - b : o == '*' ? a * b : a / b; }
    void digit(char c) { if (fresh) { old = value(); shown.clear(); fresh = false; } if (shown.size() < 10) shown += c; typed = true; remark.clear(); changed(); }   // a 0 in front stays: 07734 is not 7734
    void sign(char o) { if (op && typed) { const double b = value(); show(count(acc, op, b)); excuse(b); } acc = value(); op = o; fresh = true; typed = false; }
    void equals() { remark.clear(); if (op) { const double b = value(), a = acc; lastOp = op; lastB = b; op = 0; show(count(a, lastOp, b)); excuse(b); } else if (lastOp && !typed) { show(count(value(), lastOp, lastB)); excuse(lastB); } fresh = true; typed = false; }
    void excuse(double b) { remark.clear(); if (shown == "E") remark = b == 0 ? "Nobody has come back from there." : "That is more than there is."; }
    void odd(int i) {
        if (!i) { flip(); return; }
        double v = value(); remark = CALC_ODD[i].f(v, old); show(v); typed = true; if (i == 1) { napUntil = g_now + 1500; for (int k = 0; k < 2; k++) sfx(90, 60, .5f, .08f, WV_SAW, k * .75f, .2f); }
    }
    void press(char c) { if (g_now < napUntil) return; sClick(); if (c >= '0' && c <= '9') digit(c); else if (c == '=') equals(); else sign(c); }

    // ---- turning over
    bool turning() const { return g_now - turnAt < TURN; }
    void flip() { if (turning()) return; head ^= 1; turnAt = g_now; told.clear(); sfx(220, 700, .3f, .10f, WV_NOISE, 0, .1f); sfx(150, 70, .12f, .2f, WV_TRI, (float)TURN / 1000); }
    float spin() const override { if (g_now - turnAt >= TURN) return head ? PI_ : 0; const float k = (float)((g_now - turnAt) / TURN), q = k * k * (3 - 2 * k) + .10f * sinf(k * PI_) * k; return PI_ * (head ? q : 1 + q); }
    void read() {                                           // does it say something?
        if (!head || turning() || g_now - std::max(still, turnAt + TURN) < 450 || told == shown) return; told = shown;
        for (auto& q : CALC_WORDS) if (shown == q.digits) { remark = str("It says ") + q.word + "."; sKey(); q.f(g_spunX + x + w / 2, g_spunY + y + h / 2); return; }
    }

    // ---- what it looks like
    static void segs(int x, int y, char c, u32 ink) {        // a digit with seven lines, 11 x 19, because those can be read from the other side too
        static const u8 S[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F }; const int m = c == '-' ? 0x40 : c == 'E' ? 0x79 : c >= '0' && c <= '9' ? S[c - '0'] : 0;
        auto flat = [&](int a, int b) { fillB(x + 2, y + b, 7, 1, ink); fillB(x + 1 + a, y + b + 1, 9 - 2 * a, 1, ink); if (a) fillB(x + 2, y + b + 2, 7, 1, ink); };
        if (m & 1) { fillB(x + 1, y, 9, 1, ink); fillB(x + 2, y + 1, 7, 1, ink); } if (m & 8) { fillB(x + 2, y + 17, 7, 1, ink); fillB(x + 1, y + 18, 9, 1, ink); } if (m & 64) flat(1, 8);
        auto post = [&](int a, int b, bool l) { fillB(x + (l ? 0 : 10), y + b + a, 1, 8, ink); fillB(x + (l ? 1 : 9), y + b + a + 1, 1, 6, ink); };
        if (m & 32) post(0, 1, true); if (m & 2) post(0, 1, false); if (m & 16) post(0, 10, true); if (m & 4) post(0, 10, false);
    }
    void display(Box b) const {
        bevel(b.x, b.y, b.w, b.h, true, U_PAPER); const str s = g_now < napUntil ? str("222") : shown; int x = b.x + b.w - 8;     // 222: that is how it snores
        for (size_t i = s.size(); i-- > 0;) { if (s[i] == '.') { fillB(x - 3, b.y + b.h - 7, 2, 2, U_INK); x -= 4; continue; } x -= 11; segs(x, b.y + 4, s[i], U_INK); x -= 4; }
    }
    bool pad(Box b, const char* s, u32 c) const { const bool hit = button(b.x, b.y, b.w, b.h, ""); const int o = hot(b) && IN_.down; ut(b.x + (b.w - textW(UIB(), s)) / 2 + o, b.y + (b.h - 12) / 2 + o, s, c, true); return hit; }
    void run(Box c, bool act) override {
        if (act && !turning()) { for (char k : IN_.ch) if (strchr("0123456789+-*/=", k)) press(k); IN_.ch.clear(); if (keyHit(VK_RETURN)) press('='); }
        auto me = [] { return findW<CalcWin>(); }; int bx = c.x + 2, at = bx; static str hand;
        if (barWord(bx, c.y + 1, "Edit", bx)) openMenu(at, c.y + 19, { { "Write it on your hand", [me] { if (auto* m = me()) { hand = m->shown; m->remark = "It is on your hand now."; } } }, { "Read your hand", hand.empty() ? std::function<void()>() : [me] { if (auto* m = me()) { m->show(0); m->shown = hand; m->typed = true; m->remark = "You have not washed it. Good."; } } } });
        at = bx; if (barWord(bx, c.y + 1, "View", bx)) openMenu(at, c.y + 19, { { head ? "On its feet" : "On its head", [me] { if (auto* m = me()) m->flip(); } }, { "-" }, { "Scientific", [] { msg("Calculator", "It has read about that. It would rather not.", "calc"); } } });
        at = bx; if (barWord(bx, c.y + 1, "Help", bx)) openMenu(at, c.y + 19, { { "How to use it", [] { msg("Calculator", "The numbers, + - * / and = work. We checked.\n\nWe do not know what the other keys do. They were on it when it arrived.\n\nThere is no key to start over. Press = and type the next number.\n\nSome numbers are more interesting on their head: press Flip.", "calc"); } }, { "About Calculator", [] { msg("About Calculator", "Calculator for DoorWays 97\n\nTested up to 9999999999. After that he went home.", "calc"); } } });
        display({ c.x + 10, c.y + 25, 248, 28 });
        const Box o = { c.x + 11, c.y + 62, 28, 24 }; bevel(o.x, o.y, o.w, o.h, true); if (op) { const str s(1, op); ut(o.x + (o.w - textW(UIB(), s)) / 2, o.y + 6, s, CK_RED, true); }
        for (int i = 0; i < 3; i++) if (pad({ c.x + 98 + i * 54, c.y + 61, 49, 28 }, i == 0 && head ? "Flop" : CALC_ODD[i].s, CALC_ODD[i].c)) { sClick(); if (g_now >= napUntil) odd(i); }
        static const char* const ROWS[4] = { "789/", "456*", "123-", "0??+" }; static const int X[] = { 11, 62, 101, 140, 179, 220 };
        for (int r = 0; r < 4; r++) for (int k = 0; k < 6; k++) {
            const Box b = { c.x + X[k], c.y + 95 + r * 34, 36 + (k == 5) * 2, 28 }; int odd_ = k == 0 ? 3 + r : k == 5 && r < 3 ? 7 + r : r == 3 && (k == 2 || k == 3) ? 8 + k : -1;
            if (odd_ >= 0) { if (pad(b, CALC_ODD[odd_].s, CALC_ODD[odd_].c)) { sClick(); if (g_now >= napUntil) odd(odd_); } continue; }
            const char q = k == 5 ? '=' : ROWS[r][k - 1]; const char s[2] = { q, 0 }; if (pad(b, s, k < 4 ? CK_BLUE : CK_RED)) press(q);
        }
        sink(c.x + 1, c.y + c.h - 21, c.w - 2, 20); ut(c.x + 7, c.y + c.h - 16, fitText(UI(), remark, c.w - 14)); read();
    }
};

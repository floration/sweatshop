// hoover.h - Hoover!, the window: keys, sounds, what is said, and the instruments of the cockpit.
// The kitchen is in hoover_kitchen.h, the 3D engine in hoover_draw.h, the rules in hoover_play.h, and all prerendered pictures in hoover_title.h.
#pragma once
#include "hoover_title.h"

// somebody whistles while working: 16 bars of four steps, 0 is a breath
static const u8 WHISTLE[16][4] = { { 79, 0, 76, 0 }, { 77, 76, 74, 0 }, { 72, 0, 74, 76 }, { 79, 0, 0, 0 }, { 81, 0, 77, 0 }, { 79, 77, 76, 0 }, { 74, 0, 76, 74 }, { 72, 0, 0, 0 },
    { 76, 0, 76, 77 }, { 79, 0, 81, 0 }, { 84, 0, 81, 79 }, { 81, 0, 0, 0 }, { 77, 0, 81, 0 }, { 79, 76, 72, 0 }, { 74, 76, 74, 71 }, { 72, 0, 0, 0 } };
static const u8 WHISTLE_BASS[16] = { 48, 53, 48, 48, 53, 48, 43, 48, 48, 55, 45, 53, 53, 48, 43, 48 };
static str hvTime(float s) { char b[24]; snprintf(b, 24, "%d:%02d", (int)s / 60, (int)s % 60); return b; }
static str hvPercent(int permille) { char b[24]; snprintf(b, 24, "%d.%d%%", permille / 10, permille % 10); return b; }

struct HooverWin : Win {
    // Everything but the lettering is painted on a small picture, LW x LH, and every dot of it covers DOT x DOT dots of the desktop
    static const int DOT = 2;
    const int LH = BagWin::viewH() / DOT, LW = LH * 4 / 3, VH = LH * DOT, VW = LW * DOT;
    const float k = LH / 480.f, kText = VH / 480.f;          // dots per unit of the cockpit: on the small picture, and on the desktop
    Dots low;
    std::shared_ptr<HvArt> art; std::unique_ptr<HvGame> g; HvView view, back; HvSpr small_[HI_ALL]; bool paused = false, best = false; float t = 0, winT = 0, sayT = 0, humAt = 0, musicAt = 0, shake = 0, tick = 0, suckT = 0; int beat = 0; str said;

    HooverWin() { title = "Hoover!"; icon = "hoover"; w = VW + 8; h = VH + 48; art = hvArt(LW, LH); low.assign((size_t)LW * LH, 0); }
    ~HooverWin() { memset(HELD, 0, sizeof HELD); }
    void say(const str& s, float secs = 3.5f) { said = s; sayT = secs; }
    bool idle() const { return !g || g->st == HvGame::WAIT; }
    void fresh() {
        g = std::make_unique<HvGame>(&art->room); g->start(); GS.hvPlays++; paused = best = nag = false; winT = t = 0; beat = 0; musicAt = 1.5f; humAt = 0; for (int q : { VK_LEFT, VK_RIGHT, VK_UP, VK_DOWN }) while (keyHit(q)) {}
        sfx(60, 210, .7f, .20f, WV_SAW, 0, .1f); sfx(700, 2600, .7f, .12f, WV_NOISE, 0, .1f);
        say(GS.hvDone ? pick("The same kitchen. The same crumbs.|You have cleaned this before. All of it.|Level 1. There is no other one.|That sock was there last time, too.", DR) : str("Clean the floor. All of it."), 5);
    }

    // ---- after the only level: thanks, and where to send the money
    static constexpr float CHEER = 7;                        // seconds until it asks for money by itself
    bool nag = false;
    void beg() { nag = true; winT = 0; sfx(440, 440, .12f, .12f, WV_FM); sfx(330, 330, .3f, .12f, WV_FM, .13f); }
    void order() const {
        for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++) { u32* p = nullptr; const Box q = SF->c; if (q.in(at_.x + x, at_.y + y)) { p = &SF->p[(size_t)(at_.y + y) * SF->w + at_.x + x]; *p = mixu(art->title.c[(size_t)(y / DOT) * LW + x / DOT], 0x100818, .84f); } }
        struct Line { str s; u32 c; bool loud; };
        const Line L[] = {
            { "THANK YOU FOR PLAYING HOOVER!", 0xFFE060, true },
            { "You cleaned the kitchen in " + hvTime(g->clock) + (best ? ". That is your best time!" : ". Your best time is " + hvTime((float)GS.hvBest) + "."), 0xFFFFFF, false },
            { "This was the shareware version. It has 1 level. If you like being a vacuum cleaner, you have to buy the full version within 30 days, or stop liking it.", 0xFFFFFF, false },
            { "The full version of Hoover! has:", 0x80E8FF, false },
            { "* 24 more rooms, and 3 of them have a carpet", 0xFFFFFF, false },
            { "* The Stairs (you can not climb stairs)", 0xFFFFFF, false },
            { "* Under the bed. We are not allowed to say more", 0xFFFFFF, false },
            { "* The other sock", 0xFFFFFF, false },
            { "Send $19.95 + $4 for the bag to: Doris, P.O. Box 100%, Dustin, Ohio. Please allow 6 to 8 weeks. Please do not call. The phone wakes it up.", 0xFFE060, false } };
        Face &small12 = face(TF_UI, 12), &F = VH >= 520 ? face(TF_UI, 24) : small12, &H = VH >= 400 ? face(TF_UI, 24) : small12; const int cx = at_.x + VW / 2, wide = VW * 88 / 100;
        int all = 0; for (auto& l : L) all += (int)wrapText(l.loud ? H : F, l.s, wide).size() * (l.loud ? H : F).h;
        const int foot = F.h * 2, gap = std::max(2, (VH - foot - all) / (cnt(L) + 1)); int y = at_.y + gap;
        for (auto& l : L) { Face& f = l.loud ? H : F; for (auto& s : wrapText(f, l.s, wide)) { words(f, cx, y, s, l.c); y += f.h; } y += gap; }
        if (winT > 1 && fmodf(winT, 1.2f) < .85f) words(F, cx, at_.y + VH - F.h * 3 / 2, "Press Enter to clean it again", 0x48FF58);
    }

    // ---- what is heard and said
    void events() {
        for (auto& e : g->ev) switch (e.what) {
        case HE_BUMP: sfx(110 + 60 * e.power, 60, .12f, .12f + .2f * e.power, WV_TRI); sfx(320, 520, .10f, .10f * e.power, WV_SINE, .03f); shake = std::max(shake, e.power); if (e.power > .5f && DR.ch(.13f)) say(pick("That was a chair.|The bumper is there for this.|It will not move. It lives here.|Sorry, leg.", DR)); break;
        case HE_CRUMB: if (tick <= 0) { tick = .035f; sfx(DR.r(1500, 3200), DR.r(700, 1100), .03f, .07f + .06f * std::min(1.f, e.power), WV_NOISE); sfx(DR.r(900, 1700), 600, .025f, .06f, WV_SQR); } break;
        case HE_ITEM: sfx(660, 660, .07f, .13f, WV_FM); sfx(990, 990, .12f, .13f, WV_FM, .06f); say(e.power < .5f ? "A battery. Press A" : e.power < 1.5f ? "A spring. Press S to hop" : "A new bag. Press D"); break;
        case HE_TURBO: sfx(120, 520, .6f, .22f, WV_SAW, 0, .05f); sfx(900, 4200, .6f, .16f, WV_NOISE, 0, .05f); say("TURBO", 2); break;
        case HE_JUMP: sfx(180, 620, .16f, .2f, WV_TRI); sfx(240, 830, .18f, .10f, WV_SQR, .02f); break;
        case HE_LAND: sfx(130, 60, .10f, .22f, WV_TRI); shake = std::max(shake, .5f); break;
        case HE_BAG: sfx(500, 260, .12f, .2f, WV_NOISE); sfx(420, 640, .1f, .12f, WV_FM, .1f); say(pick("A new bag. It smells of nothing.|The old one is behind you now. Do not look.", DR)); break;
        case HE_FULL: sfx(400, 180, .4f, .16f, WV_SAW); say("The bag is full. Touch the trash can by the door, or press D", 6); break;
        case HE_EMPTY: sfx(700, 160, .5f, .22f, WV_NOISE); sfx(180, 90, .3f, .14f, WV_TRI, .1f); say(pick("Empty. You feel lighter.|All of it went into the can. It said nothing.|The can has seen worse.", DR)); break;
        case HE_SOCK: sfx(300, 90, .35f, .24f, WV_SAW); say(pick("A sock! Shake it off: left, right, left|You are choking on a sock. Left, right, left", DR), 8); break;
        case HE_WIGGLE: sfx(200, 260, .06f, .16f, WV_SQR); break;
        case HE_FREE: sfx(200, 1400, .16f, .22f, WV_NOISE); sfx(500, 900, .1f, .14f, WV_SINE, .05f); say(pick("It is inside you now.|One sock. The other one is not here.|Size 11. Nobody you know.|It was still warm.", DR)); break;
        case HE_SPLASH: if (tick <= 0 || e.power > 1) { tick = .06f; sfx(DR.r(500, 900), DR.r(1200, 1800), .05f, .06f, WV_SINE); sfx(2600, 900, .06f, .05f * e.power, WV_NOISE); } if (e.power > 1 && DR.ch(.4f)) say(pick("Wet. You are electric.|That is not water.|It is slippery here.", DR)); break;
        case HE_JAM: if (tick <= 0) { tick = .09f; sfx(160, 240, .07f, .07f, WV_SAW); if (DR.ch(.03f)) say(pick("Jam. Stay on it.|This was breakfast, years ago.", DR)); } break;
        case HE_RAIN: for (int i = 0; i < 9; i++) sfx(DR.r(1400, 2600), 900, .03f, .10f, WV_NOISE, .3f + i * .05f); say(e.power < 1.5f ? "Somebody is eating up there" : e.power < 2.5f ? "They are still eating" : "Toast, by the sound of it", 4); break;
        case HE_TEN: sfx(784, 784, .10f, .13f, WV_FM); sfx(1046, 1046, .2f, .13f, WV_FM, .09f); if (sayT <= 0) say(e.power == 5 ? "Half. The other half is looking at you" : num((int)e.power * 10) + "% clean", 2.5f); break;
        case HE_LAST: sfx(1318, 1318, .3f, .12f, WV_FM); say("Nearly. The map shows what is left", 5); break;
        case HE_ORANGE: sfx(210, 130, .08f, .20f * e.power, WV_TRI); if (DR.ch(.3f)) say(pick("That is an orange. It is not dirt.|The orange does not count.|You cannot eat it. You have tried.", DR)); break;
        case HE_WIN: {
            const int secs = std::max(1, (int)g->clock); best = !GS.hvBest || secs < GS.hvBest; if (best) GS.hvBest = secs; GS.hvDone++; saveState(); helperEvent("hoover", num(GS.hvDone)); winT = 0; sayT = 0; sfx(210, 40, 1.2f, .2f, WV_SAW); sfx(2600, 300, 1.2f, .12f, WV_NOISE);
            static const int N[] = { 72, 76, 79, 84, 79, 84, 88 }; for (int i = 0; i < 7; i++) for (int o : { 0, -12 }) sfx(midiHz(N[i] + o), midiHz(N[i] + o), i == 6 ? 1.2f : .2f, .11f, o ? WV_SAW : WV_FM, .5f + i * .13f); break; }
        }
        g->ev.clear();
    }
    void hum(float dt) {                                     // one motor, made of short pieces that run into each other
        humAt -= dt; if (humAt > 0 || g->st != HvGame::PLAY) return; humAt = std::max(.02f, humAt + .10f); const float a = std::min(1.f, fabsf(g->pace) / 2), f = (g->wiggle ? 175.f : 92 + 34 * a) * (g->turbo > 0 ? 1.45f : 1) * (1 + .12f * smooth(.8f, 1, g->bag));
        sfx(f, f, .24f, .040f, WV_SAW, 0, .09f); sfx(f * 2.02f, f * 2.02f, .24f, .022f, WV_TRI, 0, .09f); sfx(1500 + 900 * a, 1500 + 900 * a, .24f, g->wiggle ? .008f : .026f, WV_NOISE, 0, .09f);
    }
    void music(float dt) {
        if (!GS.music || g->st != HvGame::PLAY) return; musicAt -= dt; if (musicAt > 0) return; musicAt = std::max(.05f, musicAt + .235f); const int bar = beat / 4 % 32, in = beat % 4; beat++; if (bar >= 16) return;   // then it is quiet for a while
        if (const int v = WHISTLE[bar][in]) { int n = 1; while (in + n < 4 && !WHISTLE[bar][in + n]) n++; const float f = midiHz(v + 12), s = .22f * n + .06f; sfx(f * .97f, f, .06f, .035f, WV_SINE, 0, .01f); sfx(f, f * 1.004f, s, .050f, WV_SINE, .04f, .03f); }
        const int r = WHISTLE_BASS[bar]; if (in == 0) sfx(midiHz(r), midiHz(r), .22f, .09f, WV_TRI); if (in == 2) for (int n : { 12, 16, 19 }) sfx(midiHz(r + n), midiHz(r + n), .10f, .02f, WV_SQR);
    }
    void keys() {
        auto pressed = [](int q) { bool b = false; while (keyHit(q)) b = true; return b; }; const bool l = pressed(VK_LEFT), r = pressed(VK_RIGHT), u = pressed(VK_UP), d = pressed(VK_DOWN);
        g->steer = (int)(HELD[VK_LEFT] || l) - (int)(HELD[VK_RIGHT] || r); g->gas = HELD[VK_UP] || u; g->back = HELD[VK_DOWN] || d;
        auto item = [&](int what) { if (g->have[what] < 1) { sfx(170, 130, .09f, .12f, WV_SQR); say(what == HI_TURBO ? "No battery. They lie around" : what == HI_SPRING ? "No spring. They lie around" : "No bag. Try the trash can by the door", 2.5f); } g->use(what); };
        if (pressed('A')) item(HI_TURBO); if (pressed('S') || pressed(VK_SPACE)) item(HI_SPRING); if (pressed('D')) item(HI_BAG);
    }

    // ---- the instruments. All of them are measured in the units of the cockpit, 640 x 480
    Box at_ = {};                                            // where the picture is on the desktop
    int X(float x) const { return (int)roundf(x * k); }      // on the small picture
    int Y(float y) const { return (int)roundf(y * k); }
    int TX(float x) const { return at_.x + (int)roundf(x * kText); }   // on the desktop, for letters
    int TY(float y) const { return at_.y + (int)roundf(y * kText); }
    void fillU(float x, float y, float a, float b, u32 c) const { const int x0 = X(x), y0 = Y(y); fillB(x0, y0, std::max(1, X(x + a) - x0), std::max(1, Y(y + b) - y0), c); }
    template <class F> void dots(float x, float y, float a, float b, F f) const { for (int j = Y(y); j < Y(y + b); j++) for (int i = X(x); i < X(x + a); i++) f(i, j, (i + .5f) / k - x, (j + .5f) / k - y); }
    static void label(Face& F, int cx, int cy, const str& s, u32 c) { text(F, cx - textW(F, s) / 2, cy - F.h / 2 - F.h / 12, s, c); }
    void digit(float x, float y, char c, u32 on, u32 off) const {   // seven little lamps
        static const u8 SEG[] = { 0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F }; const int m = c >= '0' && c <= '9' ? SEG[c - '0'] : 0; const float W = 15, H = 26, R = 2.3f;
        dots(x, y, W + 5, H + 1, [&](int i, int j, float u, float v) {
            u -= (H - v) * .12f; for (int s = 0; s < 7; s++) {
                float a, b; if (s == 0 || s == 3 || s == 6) { a = fabsf(u - W / 2) - (W / 2 - 2 * R - .3f); b = fabsf(v - (s == 0 ? R : s == 3 ? H - R : H / 2)); } else { a = fabsf(v - (s == 1 || s == 5 ? H / 4 + .7f : H * 3 / 4 - .7f)) - (H / 4 - R - .9f); b = fabsf(u - (s == 1 || s == 2 ? W - R : R)); }
                if (std::max(a, 0.f) + b < R) { dot1(i, j, m >> s & 1 ? on : off); return; }
            }
        });
    }
    void led(int permille) const {
        const u32 on = permille == 1000 && fmodf(winT, .6f) > .42f ? 0x104810 : 0x48FF58, off = 0x0A280E; const int p = permille; const float x = HP_LED.x + 12.f, y = HP_LED.y + 4.f; const char c[4] = { p >= 1000 ? '1' : ' ', p >= 100 ? (char)('0' + p / 100 % 10) : ' ', (char)('0' + p / 10 % 10), (char)('0' + p % 10) };
        for (int i = 0; i < 4; i++) digit(x + i * 25 + (i == 3 ? 7 : 0), y, c[i], on, off); fillU(x + 73, y + 22, 4, 4, on);
        dots(x + 108, y, 24, 27, [&](int i, int j, float u, float v) { const float a = std::max(fabsf(u - 6), fabsf(v - 6)), b = std::max(fabsf(u - 17), fabsf(v - 20.5f)); if ((a < 5 && a > 2) || (b < 5 && b > 2) || fabsf(u - 11.5f + (v - 13.2f) * .62f) < 1.7f) dot1(i, j, on); });
    }
    void tiles(int permille) const {                         // ten tiles, and each stands for a tenth of the floor
        const int n = permille / 100, step = (int)(15.4f * k), S = step - 1;
        const int x0 = X(HP_TILES.x + 3.f), y0 = Y(HP_TILES.y + HP_TILES.h / 2.f) - step;
        for (int i = 0; i < 10; i++) {
            const int x = x0 + i % 5 * step, y = y0 + i / 5 * step; const bool on = i < n;
            const u32 c = on ? ((i % 5 + i / 5) & 1 ? 0x58B0E8 : 0xF4F0E0) : 0x4C3820, hi = mixu(c, 0xFFFFFF, on ? .7f : .2f), lo = mixu(c, 0, .45f);
            fillB(x, y, S, S, c);
            if (!on) for (int b = 1; b < S - 1; b++) for (int a = 1; a < S - 1; a++) if (hashf(x + a, y + b, 111) < .3f) dot1(x + a, y + b, 0x8C7048);
            fillB(x, y, S, 1, hi); fillB(x, y, 1, S, hi); fillB(x, y + S - 1, S, 1, lo); fillB(x + S - 1, y, 1, S, lo);
            if (on && S > 6) dot1(x + 2, y + 2, 0xFFFFFF);
        }
    }
    void labels() const {                                    // the small lettering of the cockpit
        const str s = hvTime(g->clock); label(face(TF_UI, textW(face(TF_UI, 24), s) < 37 * kText ? 24 : 12), TX(HP_TILES.x + 100.f), TY(HP_TILES.y + 17.5f), s, 0xFFB040);
        Face& F = face(TF_UI, kText > 1.2f ? 24 : 12); static const char* const KEY[] = { "A", "S", "D" };
        for (int i = 0; i < HI_ALL; i++) { const int n = g->have[i]; label(F, TX(HP_SLOT[i] + 10.f), TY(454.5f), KEY[i], 0xFFFFFF); label(F, TX(HP_SLOT[i] + 35.5f), TY(454.5f), num(n), n ? 0x48FF58 : 0x206028); }
    }
    static HvSpr shrink(const HvSpr& s, int n) {
        HvSpr o; o.n = n; o.c.assign((size_t)n * n, 0); for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) { int r = 0, g = 0, b = 0, m = 0, all = 0; for (int j = y * s.n / n; j < std::max(y * s.n / n + 1, (y + 1) * s.n / n); j++) for (int i = x * s.n / n; i < std::max(x * s.n / n + 1, (x + 1) * s.n / n); i++) { const u32 c = s.c[(size_t)j * s.n + i]; all++; if (!(c >> 24)) continue; m++; r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; } if (m * 2 >= all && m) o.c[(size_t)y * n + x] = 0xFF000000u | r / m << 16 | g / m << 8 | b / m; }
        return o;
    }
    static void stamp(const HvSpr& s, int x, int y, float dim = 1) { for (int j = 0; j < s.n; j++) for (int i = 0; i < s.n; i++) { const u32 c = s.c[(size_t)j * s.n + i]; if (c >> 24) dot1(x + i, y + j, mixu(0, c & 0xFFFFFF, dim)); } }
    void slots() const {
        for (int i = 0; i < HI_ALL; i++) {
            const float x = (float)HP_SLOT[i], y = i ? 402.f : 408.f; const int n = g->have[i]; stamp(small_[i], X(x + 17) - small_[i].n / 2, Y(y + 18) - small_[i].n / 2, n ? 1 : .32f);
            const float full = i == HI_TURBO ? g->turbo / HvGame::TURBO : i == HI_SPRING ? g->z / .16f : g->bag; if (full > 0) fillU(x + 39.5f, y + 35 - 34 * sat(full), 6, 34 * sat(full), i == HI_BAG ? mixu(0x40D040, 0xF02020, sat(full * 2 - 1)) : 0x50D8FF);        }
    }
    void gauges() const {
        // rows of little lamps, always whole dots with one dark dot between them
        const float v = sat(hypotf(g->vx, g->vy) / 2.9f); const int up = std::max(2, (int)roundf(4 * k)), top = Y(395), rows = (Y(459) - top) / up;
        for (int i = 0; i < rows; i++) { const float f = i / (float)rows; fillB(X(429), Y(459) - (i + 1) * up + 1, X(435) - X(429), up - 1, f < v ? (f > .78f ? 0xF03020 : f > .54f ? 0xF0D020 : 0x40E040) : 0x182018); }
        stamp(art->top, X(HP_TOP.x + HP_TOP.w / 2.f) - art->top.n / 2, Y(HP_TOP.y + HP_TOP.h / 2.f) - art->top.n / 2); if (g->wiggle && fmodf(t, .3f) < .17f) dots(HP_TOP.x + 20.f, HP_TOP.y + 2.f, 34, 12, [&](int i, int j, float, float) { if ((i + j) & 1) dot1(i, j, 0xFF2020); });
        const int right = std::max(2, (int)roundf(5 * k)), left = X(545.5f), n = (X(599.5f) - left) / right;
        auto bar = [&](float y, float f, u32 c) { for (int i = 0; i < n; i++) fillB(left + i * right, Y(y), right - 1, Y(y + 10) - Y(y), i < f * n - .02f ? c : 0x181C20); };
        const bool warn = g->bag > .8f && fmodf(t, .5f) < .25f; bar(410.5f, g->bag, warn ? 0x802018 : g->bag > .8f ? 0xFF4030 : 0xE8A848); bar(439.5f, g->suck() / 3 + (g->turbo > 0 || g->wiggle ? 0 : .30f * g->suck()), 0x60D8F0);
    }
    void map() const {                                       // the whole room, north is up
        const HvKitchen& K = art->room; const int x0 = X(HP_MAP.x + 7.f), y0 = Y((float)HP_MAP.y), W = X(HP_MAP.x + 135.f) - x0, H = Y((float)(HP_MAP.y + HP_MAP.h)) - y0; const bool blink = fmodf(t, .4f) < .24f;
        auto cell = [&](int i, int j) { return i < 0 || j < 0 || i >= W || j >= H ? -1 : (HGY - 1 - (int)((j + .5f) * HGY / H)) * HGX + (int)((i + .5f) * HGX / W); }; auto floor_ = [&](int c) { return c >= 0 && K.reach[c]; };
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
            const int c = cell(i, j); u32 o = 0; if (!floor_(c)) { if (floor_(cell(i - 1, j)) || floor_(cell(i + 1, j)) || floor_(cell(i, j - 1)) || floor_(cell(i, j + 1))) o = 0xF0F0F0; }
            else { int d = 0; for (int q : { 0, 1, HGX, HGX + 1 }) if (c + q < HGX * HGY) d |= g->dust[c + q]; o = !d ? 0x1868A8 : g->last ? (blink ? 0xFFE030 : 0x806000) : (i + j) & 1 ? 0x94703C : 0x38260E; } dot1(x0 + i, y0 + j, o);
        }
        auto put = [&](float x, float y, int& a, int& b) { a = x0 + (int)(x / HROOM_X * W); b = y0 + (int)((1 - y / HROOM_Y) * H); }; int a, b; put(K.CAN_X, K.CAN_Y, a, b); { const bool call = g->bag > .8f && blink; for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if (i * i + j * j < 6) dot1(a + i, b + j, call ? 0xFFFFFF : 0x40E060); }
        if (g->last && g->left > 0) { put(g->rest.x, g->rest.y, a, b); const int r = 4 + (int)(fmodf(t, .8f) * 8); for (int i = 0; i < 40; i++) dot1(a + (int)roundf(r * cosf(i * TAU / 40)), b + (int)roundf(r * sinf(i * TAU / 40)), 0xFFE030); }
        put(g->x, g->y, a, b); const float c = cosf(g->yaw), s = sinf(g->yaw), R = std::max(3.8f, 5.5f * k); for (int j = -9; j <= 9; j++) for (int i = -9; i <= 9; i++) { const float u = (i * c - j * s) / R, v = (i * s + j * c) / R, e = fabsf(v) - (1 - u) * .42f; if (u > -.8f && e < .02f) dot1(a + i, b + j, 0xFF2020); else if (u > -1.1f && e < .32f && u < 1.2f) dot1(a + i, b + j, 0x200000); }
    }
    static void words(Face& F, int cx, int y, const str& s, u32 c) { const int x = cx - textW(F, s) / 2, d = std::max(1, F.h / 12); for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) if (i || j) text(F, x + i * d, y + j * d, s, 0); text(F, x, y, s, c); }
    void picture(const Dots& p) const {                      // the small picture, blown up onto the desktop
        const Box q = meet(at_, SF->c);
        for (int y = q.y; y < q.y + q.h; y++) { const u32* from = &p[(size_t)((y - at_.y) / DOT) * LW]; u32* to = SF->p + (size_t)y * SF->w; for (int x = q.x; x < q.x + q.w; x++) to[x] = from[(x - at_.x) / DOT]; }
    }

    void cockpit() {
        const int p = g->permille();
        Surf s = { low.data(), LW, LH, { 0, 0, LW, LH } }, *was = SF;
        SF = &s; kitchen(); tiles(p); led(p); slots(); gauges(); map();
        if (g->st == HvGame::WIN && winT > .8f) words(face(TF_IMPACT, (int)(64 * k)), LW / 2, Y(112), "100%", 0xFFFFFF);
        SF = was;
        picture(low); labels(); speech();
    }
    bool dim = false;                                        // it waits, so every other dot of the kitchen is dark
    void kitchen() {                                        // what can be seen through the windshield and in the mirror
        HvArt& A = *art; const float spin = g->st == HvGame::WIN ? winT * .3f : 0; const V3 eye = { g->x, g->y, HEYE + g->z }; view.size(LW, A.vh, 1.30f, (212 - HV_Y0) * k + 5 * k * shake * sinf(t * 60)); view.paint(*g, { eye, g->yaw + spin, false }, A.items, 2);
        for (int y = 0; y < LH; y++) { const int v = y - A.v0; const u32 *o = &A.over.c[(size_t)y * LW], *p = v >= 0 && v < A.vh ? &view.px[(size_t)v * LW] : nullptr; u32* s = &low[(size_t)y * LW]; for (int x = 0; x < LW; x++) s[x] = !(o[x] >> 24 && p) ? o[x] & 0xFFFFFF : dim && (x + y) & 1 ? 0 : p[x]; }
        const int mx = X((float)HP_MIRROR.x), my = Y((float)HP_MIRROR.y), mw = X((float)(HP_MIRROR.x + HP_MIRROR.w)) - mx, mh = Y((float)(HP_MIRROR.y + HP_MIRROR.h)) - my; back.size(mw, mh, 1.75f, mh * .40f); back.paint(*g, { eye, g->yaw + spin + PI_, true }, A.items, 1); for (int j = 0; j < mh; j++) for (int i = 0; i < mw; i++) dot1(mx + i, my + j, back.px[(size_t)j * mw + i]);
    }
    void speech() const {
        Face& F = face(TF_UI, 24); if (sayT > 0 && g->st == HvGame::PLAY) { const auto l = wrapText(F, said, (int)(VW * .86f)); int y = TY(318) - (int)l.size() * 25; for (auto& s : l) { words(F, at_.x + VW / 2, y, s, 0xFFF080); y += 25; } }
        if (g->st == HvGame::WIN && winT > .8f) {
            int y = at_.y + (Y(112) + face(TF_IMPACT, (int)(64 * k)).h) * DOT + 4; words(F, at_.x + VW / 2, y, "The kitchen is clean. Nobody saw it.", 0xFFF080); y += 28;
            words(F, at_.x + VW / 2, y, hvTime(g->clock) + (best ? ", your best time" : ", best " + hvTime((float)GS.hvBest)), 0xFFFFFF);
        }
    }
    void run(Box c, bool act) override {
        const float dt = std::min(g_dt, .1f); int nx; const int bar = c.y + 1; auto me = [] { return findW<HooverWin>(); }; at_ = { c.x, c.y + 20, VW, VH };
        if (barWord(c.x + 2, bar, "Game", nx)) openMenu(c.x + 2, bar + 18, { { "New game (F2)", [me] { if (auto* m = me()) if (m->art->ok) m->fresh(); } }, { "Pause (P)", [me] { if (auto* m = me()) if (!m->idle()) m->paused = !m->paused; } }, { "-" }, { "Close", [me] { if (auto* m = me()) m->dead = true; } } });
        helpWord(nx, bar, "hoover", "Hoover!", "You are a vacuum cleaner. You are alone. This is the kitchen.\n\nArrow keys: drive. Clean everything you can reach, 100% of it. When the bag is full you suck less: touch the trash can by the door.\n\nA: turbo. S or Space: hop. D: a new bag. More of them lie around. A sock has to be shaken off: left, right, left.\n\nThe blue one on the box is not in the game.", nx);
        if (!art->ok) {
            fillB(c.x, at_.y, c.w, VH, 0); Face& F = face(TF_UI, 24); const str s = art->done < art->all / 2 ? "Making the kitchen dirty" : "Finding the outlet"; text(F, c.x + (c.w - textW(F, s)) / 2, at_.y + VH / 2 - 40, s, 0xFF6050);
            const int bw = 300, x = c.x + (c.w - bw) / 2, n = (int)((bw - 8) * std::min(1.f, art->done / (float)std::max(1, art->all))); bevel(x, at_.y + VH / 2, bw, 22, true, 0); for (int i = 0; i + 9 <= n; i += 11) fillB(x + 4 + i, at_.y + VH / 2 + 4, 9, 14, 0xD82838); if (hot(at_)) g_cursor = CU_BUSY; return;
        }
        if (!small_[0].n) for (int i = 0; i < HI_ALL; i++) small_[i] = shrink(art->items[i][i == HI_BAG ? 1 : 0], std::max(8, (int)(33 * k)));
        if (act) {
            const bool won = !idle() && g->st == HvGame::WIN, over = idle() || (won && winT > (nag ? 1.f : 1.5f)), yes = over && (keyHit(VK_RETURN) || (IN_.press && hot(at_)));
            if (keyHit(VK_F2) || (yes && (!won || nag))) fresh(); else if (yes || (won && !nag && winT > CHEER)) beg(); else while (keyHit(VK_RETURN)) {}
            if (keyHit('P') && !idle()) paused = !paused;
            if (!paused) { t += dt; if (!idle()) { sayT -= dt; tick -= dt; winT += dt; shake = std::max(0.f, shake - dt * 4); keys(); g->step(dt); events(); hum(dt); music(dt); } } IN_.ch.clear();
        }
        if (idle()) {
            picture(art->title.c); Face& F = face(TF_UI, 24); const int cx = at_.x + VW / 2, y = at_.y + VH - 34; if (fmodf(t, 1.2f) < .85f) words(F, cx, y, "Press Enter", 0xFFF080); if (GS.hvBest) words(F, cx, y - 27, "Best time " + hvTime((float)GS.hvBest) + (GS.hvDone > 1 ? ", cleaned " + num(GS.hvDone) + " times" : ""), 0xFFFFFF); return;
        }
        if (nag) { order(); return; }
        dim = paused || (!act && g->st == HvGame::PLAY); cockpit(); if (dim) words(face(TF_UI, 24), at_.x + VW / 2, TY(200), "PAUSED", 0xFFF080);
    }
};

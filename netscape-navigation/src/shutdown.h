// shutdown.h - "Turn off the computer": the windows close one after the other, then a word in orange, then the monitor goes off
// and the game ends. quitAll() starts it, desktop() asks byeTick() in every frame.
#pragma once

static const double BYE_FIRST = 450;                       // ms until the first window closes
static const double BYE_EACH[2] = { 190, 430 };            // and between two of them. It is not the same every time, that is what makes it look like work
static const double BYE_MANY = 3500;                       // all of them together do not take much longer than this
static const double BYE_QUIET = 500;                       // the empty desktop
static const double BYE_WORDS = 4000;                      // the orange words
static const double BYE_TUBE = 2300, BYE_FLAT = 700;       // from the switch to the end: a tube needs a while to get dark

static struct { enum Step { NO, CLOSING, QUIET, WORDS, OFF } step = NO; double at = 0, next = 0, each = 1; } BYE;
static bool leaving() { return BYE.step != BYE.NO; }
static bool wentOff() { return BYE.step == BYE.OFF; }
static void bnQuiet();

static void byeTo(decltype(BYE.step) s) { BYE.step = s; BYE.at = g_now; }
static void quitAll() {
    if (leaving()) return;
    saveState(); MENU.open = false; g_drag = nullptr; g_wd = nullptr; TOAST.until = 0; bnQuiet();
    byeTo(BYE.CLOSING); BYE.next = g_now + BYE_FIRST;
    BYE.each = std::min(1., BYE_MANY / (std::max<size_t>(1, WINS.size() + NEWW.size()) * (BYE_EACH[0] + BYE_EACH[1]) / 2));
}
// the window in front, or else one that is only in the task bar
static Win* byeWindow() {
    Win* m = nullptr;
    for (auto* L : { &NEWW, &WINS }) for (size_t i = L->size(); i-- > 0;) { Win* w = (*L)[i].get(); if (w->dead) continue; if (!w->mini) return w; if (!m) m = w; }
    return m;
}
// Two lines of fat letters, as coarse as the picture in the computer of 1995 was: 320 dots wide, with soft edges
static void byeWords() {
    static const int W = 320, H = 240, Z = 4; static std::vector<u32> pic;
    if (pic.empty()) {
        std::vector<u32> big((size_t)W * Z * H * Z, 0); Surf s = { big.data(), W * Z, H * Z, { 0, 0, W * Z, H * Z } }, *o = SF; SF = &s; Face& F = face(TF_ARIAL, 21 * Z, true); int y = 94 * Z;
        for (const char* l : { "It's never safe to turn on", "your computer." }) { text(F, (W * Z - textW(F, l)) / 2, y, l, 1); y += 24 * Z; }
        SF = o; pic.resize((size_t)W * H);
        for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) { int n = 0; for (int b = 0; b < Z; b++) for (int a = 0; a < Z; a++) n += big[(size_t)(j * Z + b) * W * Z + i * Z + a]; pic[(size_t)j * W + i] = mixu(0, 0xFF8418, n / (float)(Z * Z)); }
    }
    for (int j = 0; j < SH; j++) for (int i = 0; i < SW; i++) g_scr[(size_t)j * SW + i] = pic[(size_t)(j * H / SH) * W + i * W / SW];
}
// True: there is no desktop any more, this has painted the whole screen
static bool byeTick() {
    if (!leaving()) return false;
    SV.idle = g_now; memset(HELD, 0, sizeof HELD);
    { const int x = IN_.mx, y = IN_.my; IN_ = Inp(); IN_.mx = x; IN_.my = y; }   // the pointer still moves, but nobody listens
    if (BYE.step == BYE.CLOSING && g_now >= BYE.next) {
        if (Win* w = byeWindow()) { w->dead = true; BYE.next = g_now + DR.r((float)BYE_EACH[0], (float)BYE_EACH[1]) * BYE.each; }
        if (!byeWindow()) byeTo(BYE.QUIET);
    }
    if (BYE.step == BYE.QUIET && g_now - BYE.at >= BYE_QUIET) {
        byeTo(BYE.WORDS); saveState(); JUKE.stop(); g_tune = 0; hush(); g_online = false; VIR.kind = 0;
        if (MODES[0].w != SW) { setMode(0); sfx(170, 60, .06f, .22f, WV_NOISE); } g_modeAt = g_now;   // black for a moment, as when the size of the desktop changes
    }
    if (BYE.step == BYE.WORDS && g_now - BYE.at >= BYE_WORDS) {
        byeTo(BYE.OFF);
        if (g_crt && TV.show_cabinet >= .5f && POWER.on) { powerPress(crtClock()); g_speakers = false; sPower(false); }
    }
    if (BYE.step < BYE.WORDS) return false;
    const bool tube = tvOff();
    if (wentOff() && !tube) fillB(0, 0, SW, SH, 0); else byeWords();   // a tube gets dark by itself
    if (wentOff() && g_now - BYE.at >= (tube ? BYE_TUBE : BYE_FLAT)) g_exit = true;
    g_cursor = CU_NONE; return true;
}

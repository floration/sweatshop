// saver.h - the screen savers. The pictures come from ggeocities (src\geo\savers*.h); here is what starts, shows and stops them.
// A saver computes on threads of its own and the desktop only copies the newest picture, so waking it up is never slow.
#pragma once

static const int SV_KINDS = KD_CAM - KD_SAVER, SV_WAITS[] = { 1, 2, 3, 5, 10, 15, 30, 60 };   // minutes
static bool g_away = false, g_svTest = false;   // away: the window is minimized or somebody works in another program

static bool sameRec(const Recipe& a, const Recipe& b) { return !memcmp(a.v, b.v, sizeof a.v) && a.text == b.text && a.text2 == b.text2; }
static void clampRec(Recipe& r) { for (int k = 0; k < R_N; k++) r[k] = clampv(r[k], 0, std::max(1, fieldCount(r, k)) - 1); }
static Recipe rollSaver(Rng& g, int kind = -1, int trend = -1) {   // kind counts from 0
    RollOpts o; o.mode = 2; if (kind >= 0) { std::fill(o.kinds.begin(), o.kinds.end(), (u8)0); o.kinds[KD_SAVER + kind] = 1; } if (trend >= 0) { std::fill(o.trends.begin(), o.trends.end(), (u8)0); o.trends[trend] = 1; } const str w = upper(trim(GS.svText)); if (!w.empty()) o.words = { w }; Recipe r = rollRecipe(o, g); clampRec(r); return r;
}
struct SaverRun {
    struct Job { std::atomic<bool> stop{ false }, ready{ false }; std::atomic<double> seen{ 0 }; std::mutex m; std::vector<u32> px; Recipe r; int W = 0, H = 0; }; std::shared_ptr<Job> j;
    ~SaverRun() { stop(); } void stop() { if (j) j->stop = true; j.reset(); }
    void start(const Recipe& r, int W, int H, int cores, int ms) {
        stop(); j = std::make_shared<Job>(); j->r = r; j->W = W; j->H = H; j->seen = nowMs(); auto q = j;
        std::thread([q, cores, ms] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST); auto s = newSaver(q->r, q->W, q->H, cores, true); Quant few; few.setup(q->r, Quant::sample(q->r)); s->advance(.5f); double last = nowMs(); int tick = 0; std::vector<u32> p;
            while (!q->stop) { const double t0 = nowMs(); if (q->ready && t0 - q->seen > 500) { Sleep(40); last = t0; continue; }   // nobody is looking
                s->advance((float)clampv((t0 - last) / 1000, 0., .1)); last = t0; s->draw(); p = s->cv; monitor(p, q->W, q->H, q->r[R_SCR], tick++); few.apply(p, q->W); { std::lock_guard<std::mutex> l(q->m); q->px.swap(p); } q->ready = true; Sleep((DWORD)clampv(ms - (nowMs() - t0), 1., 50.)); }
        }).detach();
    }
    void want(const Recipe& r, int W, int H) { if (j && (sameRec(j->r, r) || !j->ready)) return; start(r, W, H, 1, 33); }   // for the little preview, which changes with every click
    bool show(int x, int y, int k, int w, int h) {   // k times as big, cut off at w x h
        if (!j) return false; j->seen = nowMs(); if (!j->ready) return false; std::lock_guard<std::mutex> l(j->m); const Box b = meet({ x, y, std::min(w, j->W * k), std::min(h, j->H * k) }, SF->c); if (b.w <= 0) return true;
        for (int Y = b.y; Y < b.y + b.h; Y++) { u32* d = SF->p + (size_t)Y * SF->w; if (Y > b.y && (Y - y) % k) { memcpy(d + b.x, d - SF->w + b.x, (size_t)b.w * 4); continue; } const u32* s = &j->px[(size_t)((Y - y) / k) * j->W]; for (int X = b.x; X < b.x + b.w; X++) d[X] = s[(X - x) / k] & 0xFFFFFF; } return true;
    }
};
static struct { bool on = false; SaverRun run; double since = 0, idle = 0; int k = 1, ax = 0, ay = 0, lx = -1, ly = -1; } SV;
static void saverStart(const Recipe& r) {
    SV.on = true; SV.since = g_now; SV.ax = IN_.mx; SV.ay = IN_.my; SV.k = std::max(1, (int)(SH / (float)LINES[r[R_RES]] + .5f)); SV.run.start(r, (SW + SV.k - 1) / SV.k, (SH + SV.k - 1) / SV.k, clampv((int)std::thread::hardware_concurrency() / 4, 1, 4), 16);
}
static Recipe saverNow() { if (GS.saver == 2) return GS.svRec; return rollSaver(DR); }
static void saverTick() {   // before anything else looks at the mouse: count the quiet minutes, and eat whatever wakes the computer up
    bool any = IN_.press || IN_.rpress || IN_.dbl || IN_.wheel || !IN_.keys.empty() || !IN_.ch.empty(); const int mx = IN_.mx, my = IN_.my;
    if (SV.on) {
        if (g_now - SV.since < 400) { SV.ax = mx; SV.ay = my; any = false; } if (any || g_away || abs(mx - SV.ax) > 3 || abs(my - SV.ay) > 3) { SV.on = false; SV.run.stop(); helperEvent("saver", ""); } IN_ = Inp(); IN_.mx = mx; IN_.my = my; SV.idle = g_now; SV.lx = mx; SV.ly = my; return;
    }
    if (IN_.down || mx != SV.lx || my != SV.ly) any = true; for (bool h : HELD) any |= h; SV.lx = mx; SV.ly = my; if (any || g_away || !SV.idle || !GS.started || (g_test && !g_svTest)) { SV.idle = g_now; return; }
    if (GS.saver && g_now - SV.idle > GS.svWait * 60000.) saverStart(saverNow());
}
static void saverShow() { if (!SV.on) return; if (!SV.run.show(0, 0, SV.k, SW, SH)) fillB(0, 0, SW, SH, 0); g_cursor = CU_NONE; }

// ------------------------------------------------------------------ the Control Panel: one row in CATS below for each category, and a window for its settings
static int stepper(int x, int y, int lw, int w, const str& label, const str& value) { ut(x, y + 6, label); int d = 0; if (button(x + lw, y, 22, 22, "<")) d = -1; bevel(x + lw + 24, y, w, 22, true, U_PAPER); str v = fitText(UI(), value, w - 8); ut(x + lw + 24 + (w - textW(UI(), v)) / 2, y + 5, v); if (button(x + lw + 26 + w, y, 22, 22, ">")) d = 1; if (d) sClick(); return d; }
static bool tick(int x, int y, const str& s, bool on, bool round_ = false) {   // a check box, or a round one where only one can be on
    const Box b = { x - 2, y - 2, 24 + textW(UI(), s), 18 }; if (round_) { for (int j = -6; j <= 6; j++) for (int i = -6; i <= 6; i++) { int q = i * i + j * j; if (q <= 40) dot1(x + 6 + i, y + 7 + j, q > 28 ? (i + j < 0 ? U_LO : U_HI) : q < 7 && on ? U_INK : U_PAPER); } } else { bevel(x, y, 13, 13, true, U_PAPER); if (on) for (int k = 0; k < 7; k++) fillB(x + 3 + k, y + (k < 3 ? 5 + k : 9 - k), 1, 3, U_INK); } ut(x + 20, y + 2, s); if (hot(b) && IN_.press) { sClick(); return true; } return false;
}
#include "crt_window.h"
static void tube(int x, int y, int w, int h) {   // the monitor around a preview; x, y is the corner of its glass
    fillB(x + w / 2 - 34, y + h + 14, 68, 12, U_LO); bevel(x + w / 2 - 58, y + h + 24, 116, 10, false); bevel(x - 14, y - 14, w + 28, h + 32, false); bevel(x - 3, y - 3, w + 6, h + 6, true, 0); fillB(x + w - 8, y + h + 8, 6, 4, 0x40C050);
}
static void rollWall() { Roll o; o.kind = KD_TILE; o.trend = DR.i(NWEB); o.size = DR.i(3); GS.paper = rollPic(DR, o)->r; GS.hasPaper = true; }
struct DisplayWin : Win {
    int tab = 1, sc = 0; bool typing = false; SaverRun pre; Recipe rnd; double rndAt = -1e9; DisplayWin() { title = "Display"; icon = "computer"; w = 520; h = 450; }   // as high as fits on 640 x 480
    void run(Box c, bool act) override {
        static const char* const TAB[] = { "Wallpaper", "Screen saver", "Monitor" }; const Box p = { c.x + 8, c.y + 30, c.w - 16, c.h - 38 }; bevel(p.x, p.y, p.w, p.h, false);
        for (int i = 0, x = p.x + 2; i < 3; i++) { const bool on = tab == i; Box b = { x, p.y - (on ? 24 : 21), 104, on ? 26 : 21 }; fillB(b.x, b.y + 2, b.w, b.h - 2, U_FACE); fillB(b.x + 2, b.y, b.w - 4, 1, U_HI); fillB(b.x, b.y + 2, 1, b.h - 2, U_HI); dot1(b.x + 1, b.y + 1, U_HI); fillB(b.x + b.w - 1, b.y + 2, 1, b.h - (on ? 3 : 2), U_DK); fillB(b.x + b.w - 2, b.y + 2, 1, b.h - (on ? 3 : 2), U_LO); ut(b.x + (b.w - textW(on ? UIB() : UI(), TAB[i])) / 2, b.y + 7, TAB[i], U_INK, on); if (IN_.press && hot(b) && !on) { tab = i; sClick(); typing = false; } x += 106; }
        if (tab == 1) savers(p, act); else pre.stop(); const int gw_ = 192, gh_ = 144, gx = p.x + (p.w - gw_) / 2, gy = p.y + 24;
        if (tab == 0) {
            tube(gx, gy, gw_, gh_); { ClipTo k({ gx, gy, gw_, gh_ }); PicP wp = GS.hasPaper ? POOL.get(GS.paper) : nullptr; auto g = wp ? POOL.ready(wp) : nullptr; if (g) { const int gw = std::max(8, g->w / 2), gh = std::max(8, g->h / 2); if (g->trans >= 0) fillB(gx, gy, gw_, gh_, 0x008080); if (g->trans >= 0 || g->w < 300) for (int y = 0; y < gh_; y += gh) for (int x = 0; x < gw_; x += gw) blitTo(*g, frameOf(*g, g_now), gx + x, gy + y, gw, gh); else blitTo(*g, frameOf(*g, g_now), gx, gy, gw_, gh_); } else fillB(gx, gy, gw_, gh_, 0x008080); }
            if (button(p.x + p.w / 2 - 164, p.y + 246, 160, 26, "Roll a new one")) { rollWall(); saveState(); sClick(); } if (button(p.x + p.w / 2 + 4, p.y + 246, 160, 26, "Plain")) { GS.hasPaper = false; saveState(); sClick(); } str s = "Any picture on the web can be a wallpaper, too: right-click it."; ut(p.x + (p.w - textW(UI(), s)) / 2, p.y + 290, s);
        }
        if (tab == 2) {
            tube(gx, gy, gw_, gh_); for (int y = 0; y < gh_; y++) for (int x = 0; x < gw_; x++) { static const u32 B[] = { 0xD8D8D8, 0xD8D030, 0x30C8D0, 0x38C040, 0xC840C0, 0xD03830, 0x3040C8, 0x181818 }; u32 q = y < 105 ? B[x / 24] : mixu(0, 0xFFFFFF, (x / 12) / 15.f); if (GS.crt) { float u = x / 96.f - 1, v = y / 72.f - 1; q = mixu(q, 0, sat((y & 1 ? .32f : 0) + .3f * (u * u + v * v) * .5f)); if (powf(fabsf(u), 9) + powf(fabsf(v), 9) > .93f) q = 0; } dot1(gx + x, gy + y, q); }
            const int tx = p.x + 124; ut(tx - 12, p.y + 216, "Desktop"); for (int i = 0, x = tx + 44; i < NMODE; i++, x += 92) if (tick(x, p.y + 214, num(MODES[i].w) + " x " + num(MODES[i].h), GS.res == i, true)) { GS.res = i; saveState(); }   // modeTick() does it
            groove(p.x + 12, p.y + 236, p.w - 24); if (tick(tx, p.y + 250, "Old and heavy (a real tube)", GS.crt != 0, true)) { GS.crt = 1; saveState(); } if (tick(tx, p.y + 352, "Flat, from the future", !GS.crt, true)) { GS.crt = 0; saveState(); }
            if (V.hdr.on || (V.wide && !GS.hdr)) if (tick(p.x + p.w - 86, p.y + 352, "HDR", GS.hdr != 0)) { GS.hdr = !GS.hdr; saveState(); }
            if (GS.crt && button(p.x + p.w - 112, p.y + 246, 96, 24, "Adjust...")) { sClick(); showW<TubeWin>(); }
            if (GS.crt) { static const char* const M[] = { "Dots", "Stripes", "Slots" }; for (int i = 0; i < 3; i++) if (tick(tx + 24 + i * 80, p.y + 275, M[i], GS.mask == i, true)) { GS.mask = i; saveState(); } if (tick(tx + 24, p.y + 299, "The cheap cable that came with it", GS.cable != 0)) { GS.cable = !GS.cable; saveState(); }
                static const char* const Q[] = { "Auto", "Low", "Medium", "High" }; ut(tx + 24, p.y + 325, "Quality"); for (int i = 0, x = tx + 78; i < 4; x += 32 + textW(UI(), Q[i]), i++) if (tick(x, p.y + 323, Q[i], GS.qual == i, true)) { GS.qual = i; saveState(); } }
        }
    }
    void savers(Box p, bool act) {
        const Box l = { p.x + 10, p.y + 10, 160, p.h - 58 }; const int n = SV_KINDS + 2, sel = GS.saver < 2 ? GS.saver : 2 + clampv(GS.svRec[R_KIND] - KD_SAVER, 0, SV_KINDS - 1); auto pick_ = [&](int i) { i = clampv(i, 0, n - 1); if (i == sel) return; sClick(); typing = false; GS.saver = std::min(i, 2); if (i > 1) GS.svRec = rollSaver(DR, i - 2); saveState(); };
        bevel(l.x, l.y, l.w, l.h, true, U_PAPER); if (hot(l)) sc -= IN_.wheel * 48; if (act && !typing) for (int k : { VK_UP, VK_DOWN }) while (keyHit(k)) { pick_(sel + (k == VK_UP ? -1 : 1)); sc = clampv(sc, (sel + 2) * 16 - l.h + 20, std::max(0, sel - 1) * 16); } scrollbar({ l.x + l.w - 18, l.y + 2, 16, l.h - 4 }, n * 16 + 4, sc, this);
        { ClipTo k({ l.x + 2, l.y + 2, l.w - 20, l.h - 4 }); for (int i = 0; i < n; i++) { const int y = l.y + 4 + i * 16 - sc; if (y < l.y - 16 || y > l.y + l.h) continue; if (i == sel) fillB(l.x + 2, y, l.w - 20, 16, U_SEL); ut(l.x + 8, y + 2, i == 0 ? "(none)" : i == 1 ? "Surprise me" : cap1(KD_NAMES[KD_SAVER + i - 2]), i == sel ? 0xFFFFFF : U_INK); if (IN_.press && hot({ l.x + 2, y, l.w - 20, 16 })) { if (IN_.dbl && i == sel && i) saverStart(saverNow()); else pick_(i); } } }
        const int gx = p.x + 256, gy = p.y + 20, rx = p.x + 184; tube(gx, gy, 160, 120); if (GS.saver == 1 && g_now - rndAt > 7000) { rnd = rollSaver(DR); rndAt = g_now; }
        if (GS.saver) { pre.want(GS.saver == 1 ? rnd : GS.svRec, 160, 120); pre.show(gx, gy, 1, 160, 120); } else pre.stop();
        int y = p.y + 184; Recipe& r = GS.svRec; if (GS.saver == 2) {
            auto turn = [&](int f, const char* s) { const int m = fieldCount(r, f), d = stepper(rx, y, 60, 186, s, cap1(fieldValue(r, f))); if (d) { if (f == R_TREND) { Recipe q = rollSaver(DR, r[R_KIND] - KD_SAVER, (r[f] + d + NWEB) % NWEB); q[R_LAYOUT] = r[R_LAYOUT]; q[R_PACE] = r[R_PACE]; q[R_RES] = r[R_RES]; clampRec(q); r = q; } else { r[f] = (r[f] + d + m) % m; clampRec(r); } saveState(); } y += 26; };
            turn(R_LAYOUT, "Version"); turn(R_TREND, "Style"); turn(R_PACE, "Speed"); turn(R_RES, "Pixels");
        } else { str s = GS.saver ? "A different one every time." : "The screen stays on. It is not afraid."; ut(rx, y + 6, s); if (GS.saver) ut(rx, y + 24, "36 kinds in 48 styles."); }
        const bool words = GS.saver == 1 || (GS.saver == 2 && svWords(r)); if (words) { const int wy = p.y + 288; ut(rx, wy + 6, "Words"); Box b = { rx + 60, wy, 234, 23 }; if (hot(b)) { g_cursor = CU_TEXT; if (IN_.press) typing = true; } else if (IN_.press) typing = false; if (act && typing) { if (typeIn(GS.svText, 24) && GS.saver == 2) { str t = upper(trim(GS.svText)); r.text = t.empty() ? rollSaver(DR, r[R_KIND] - KD_SAVER, r[R_TREND]).text : t; } if (keyHit(VK_RETURN)) { typing = false; saveState(); } } if (GS.svText.empty() && !(act && typing)) { bevel(b.x, b.y, b.w, b.h, true, U_PAPER); ut(b.x + 6, b.y + 6, "(whatever goes with it)", U_LO); } else fieldBox(b.x, b.y, b.w, b.h, GS.svText, act && typing, g_now); } else typing = false;
        if (button(rx, p.y + p.h - 66, 144, 24, "Mix it up", GS.saver > 0)) { sClick(); if (GS.saver == 1) rndAt = -1e9; else { r = rollSaver(DR, r[R_KIND] - KD_SAVER); saveState(); } } if (button(rx + 150, p.y + p.h - 66, 144, 24, "Test", GS.saver > 0)) { sClick(); saverStart(GS.saver == 1 ? rnd : r); }
        int wi = 0; for (int i = 0; i < (int)(sizeof SV_WAITS / sizeof *SV_WAITS); i++) if (SV_WAITS[i] <= GS.svWait) wi = i; if (int d = stepper(p.x + 10, p.y + p.h - 34, 110, 90, "Start after", num(GS.svWait) + (GS.svWait == 1 ? " minute" : " minutes"))) { GS.svWait = SV_WAITS[clampv(wi + d, 0, (int)(sizeof SV_WAITS / sizeof *SV_WAITS) - 1)]; saveState(); } ut(p.x + 280, p.y + p.h - 28, "without mouse or keys.");
    }
    static str cap1(str s) { if (!s.empty()) s[0] = (char)toupper((u8)s[0]); return s; }
};
struct MouseWin : Win { MouseWin() { title = "Mouse"; icon = "pcmouse"; w = 420; h = 320; } void run(Box c, bool) override {
    ut(c.x + 14, c.y + 14, "Pointer"); for (int i = 0; i < NMOUSE; i++) { Box b = { c.x + 14 + i * 97, c.y + 32, 92, 84 }; const bool on = GS.mouse == i; bevel(b.x, b.y, b.w, b.h, on, on ? 0xFFFFFF : U_FACE); CurImg m = curImg(CU_ARROW, i, curFrame(CU_ARROW, i, g_now), false); m.hx = m.hy = 0; { ClipTo k({ b.x + 2, b.y + 2, b.w - 4, b.h - 4 }); drawCur(m, b.x + 32, b.y + 12, 2); } ut(b.x + (b.w - textW(on ? UIB() : UI(), MOUSE_NAMES[i])) / 2, b.y + 64, MOUSE_NAMES[i], U_INK, on); if (hot(b) && IN_.press) { GS.mouse = i; saveState(); sClick(); } }
    bevel(c.x + 14, c.y + 126, 383, 46, true, 0x008080); static const int K[] = { CU_ARROW, CU_HAND, CU_TEXT, CU_BUSY, CU_WAIT, CU_SIZE, CU_AIM }; for (int i = 0; i < 7; i++) { CurImg m = curImg(K[i], GS.mouse, curFrame(K[i], GS.mouse, g_now), false); m.hx = m.hy = 0; drawCur(m, c.x + 28 + i * 53, c.y + 134); }
    trail(c.x + 16, c.y + 186);
    if (tick(c.x + 16, c.y + 246, "Keep it on the glass. Ctrl + Alt lets it out, a click takes it back", GS.keepIn != 0)) { GS.keepIn ^= 1; saveState(); } }
    // The check box, and a slider with one notch for each length
    static Box groove(int x, int y) { return { x + 58, y + 24, 150, 20 }; }
    static void trail(int x, int y) {
        if (tick(x, y, "Show pointer trails", GS.trails != 0)) { GS.trails ^= 1; saveState(); }
        const Box b = groove(x, y); const int thumb = 11, step = (b.w - thumb) / (NTRAIL - 1);
        static int me; const bool on = GS.trails != 0;
        if (IN_.press && hot(b)) g_drag = &me;
        if (g_drag == &me) {                               // it can be pulled while there is no trail, and then there is one
            const int to = clampv((IN_.mx - b.x - thumb / 2 + step / 2) / step, 0, NTRAIL - 1);
            if (to != GS.trailLen || !on) { GS.trailLen = to; GS.trails = 1; saveState(); }
        }
        const u32 ink = on ? U_INK : U_LO;
        ut(x + 22, y + 27, "Short", ink); ut(b.x + b.w + 10, y + 27, "Long", ink);
        bevel(b.x, b.y + 7, b.w, 4, true);
        for (int i = 0; i < NTRAIL; i++) fillB(b.x + thumb / 2 + i * step, b.y + 20, 1, 4, ink);
        bevel(b.x + GS.trailLen * step, b.y, thumb, 18, false);
    }
};
struct SoundWin : Win { SoundWin() { title = "Sounds"; icon = "speaker"; w = 380; h = 170; } void run(Box c, bool) override {
    drawIco("speaker", c.x + 10, c.y + 12); const int x = c.x + 84, y = c.y + 18; ut(x, y + 6, "Volume"); if (button(x + 60, y, 26, 24, "-") && GS.vol) { GS.vol--; saveState(); sClick(); } bevel(x + 90, y, 124, 24, true, U_PAPER); for (int i = 0; i < GS.vol; i++) fillB(x + 94 + i * 12, y + 5, 9, 14, U_SEL); if (button(x + 218, y, 26, 24, "+") && GS.vol < 10) { GS.vol++; saveState(); sClick(); }
    if (tick(x, y + 46, "Music on web pages and in games", GS.music != 0)) { GS.music ^= 1; saveState(); } if (button(x, y + 78, 130, 24, "Make a noise")) sDing(); } };
struct ModemWin : Win { ModemWin() { title = "Modem"; icon = "modem"; w = 380; h = 210; } void run(Box c, bool) override {
    drawIco("modem", c.x + 10, c.y + 12); const int x = c.x + 84; int y = c.y + 14; ut(x, y, "How fast is the line?"); y += 22; for (int i = 0; i < 3; i++, y += 22) if (tick(x, y, SPEED_NAMES[i], GS.speed == i, true)) { GS.speed = i; saveState(); } y += 14; if (button(x, y, 160, 24, "Hang up the phone", g_online)) { g_online = false; helperEvent("offline", ""); toast("Disconnected. The phone works again."); } ut(x, y + 34, "Pages visited so far: " + num(GS.pages)); } };
static str timeText(int s) { char b[16]; snprintf(b, sizeof b, "%d:%02d %s", (s / 3600 + 11) % 12 + 1, s / 60 % 60, s < 43200 ? "AM" : "PM"); return b; }
// Sets the time of this computer (clock.h). The light in the room around the television goes with it (crt_daylight.h)
struct ClockWin : Win {
    bool unsaved = false;
    ClockWin() { title = "Clock"; icon = "clock"; w = 400; h = 258; }
    void run(Box c, bool) override {
        const int now = osSeconds(), x = c.x + 158;
        face_(c.x + 78, c.y + 76, now);
        text(face(TF_UI, 24), x, c.y + 16, timeText(now), U_INK);
        if (int d = stepper(x, c.y + 54, 60, 90, "Hour", num((now / 3600 + 11) % 12 + 1) + (now < 43200 ? " AM" : " PM"))) set(now + d * 3600);
        if (int d = stepper(x, c.y + 82, 60, 90, "Minute", num(now / 60 % 60))) set(now + d * 60);
        if (button(x, c.y + 116, 198, 24, "Back to the real time", g_clockShift != 0)) { g_clockShift = 0; unsaved = true; sClick(); }
        day({ c.x + 14, c.y + 158, c.w - 28, 24 }, now);
        ut(c.x + 14, c.y + 208, "Only this computer changes. The sun outside believes it.");
        if (unsaved && !IN_.down) { unsaved = false; saveState(); }
    }
    void set(int second) { osSetTime(dayWrap(second)); unsaved = true; }
    // the whole day as a strip of sky, with a thumb to pull
    void day(Box b, int now) {
        const int thumb = 11, way = b.w - thumb;
        bevel(b.x - 2, b.y - 2, b.w + 4, b.h + 4, true);
        for (int i = 0; i < b.w; i++) {
            const Daylight d = dayAt(clampv((i - thumb / 2) * 24.f / way, 0.f, 24.f)); u32 q = 0;
            for (int k = 0; k < 3; k++) q = q << 8 | (u32)(255 * powf(sat(d.pane[k] / 3.6f), .55f));
            fillB(b.x + i, b.y, 1, b.h, q);
        }
        const int at = b.x + (int)((long long)now * way / 86400);
        if (IN_.press && hot(b)) { g_drag = this; g_dragOff = IN_.mx >= at && IN_.mx < at + thumb ? IN_.mx - at : thumb / 2; }
        if (g_drag == this) { const int to = clampv((IN_.mx - g_dragOff - b.x) * 288 / way, 0, 287) * 300; if (to / 300 != now / 300) set(to); }   // in steps of five minutes
        else if (hot(b) && IN_.wheel) set(now + IN_.wheel * 900);
        bevel(b.x + (int)((long long)osSeconds() * way / 86400), b.y - 1, thumb, b.h + 2, false);
        static const char* const T[] = { "12 AM", "6 AM", "12 PM", "6 PM", "12 AM" };
        for (int i = 0; i < 5; i++) { const int tw = textW(UI(), T[i]); ut(clampv(b.x + thumb / 2 + way * i / 4 - tw / 2, b.x, b.x + b.w - tw), b.y + b.h + 6, T[i], U_LO); }
    }
    static void hand(int cx, int cy, float turn, float len, int wide, u32 q) {
        const float a = turn * 6.2831853f, dx = sinf(a), dy = -cosf(a);
        for (float r = 0; r < len; r += .5f) fillB((int)floorf(cx + dx * r - (wide - 1) * .5f + .5f), (int)floorf(cy + dy * r - (wide - 1) * .5f + .5f), wide, wide, q);
    }
    static void face_(int cx, int cy, int s) {
        for (int y = -62; y <= 62; y++) for (int x = -62; x <= 62; x++) {
            const float r = hypotf((float)x, (float)y), side = (float)(x + y); if (r > 62) continue;
            dot1(cx + x, cy + y, r > 60.8f ? (side < 0 ? U_HI : U_DK) : r > 56 ? U_FACE : r > 54.6f ? (side < 0 ? U_LO : U_HI) : U_PAPER);
        }
        for (int i = 0; i < 60; i++) { const float a = i * 6.2831853f / 60; const int k = i % 5 ? 1 : 3; fillB((int)floorf(cx + sinf(a) * 49 - (k - 1) * .5f + .5f), (int)floorf(cy - cosf(a) * 49 - (k - 1) * .5f + .5f), k, k, i % 5 ? U_LO : i % 15 ? 0x008080 : 0x000080); }
        hand(cx, cy, s / 43200.f, 28, 4, U_INK); hand(cx, cy, s % 3600 / 3600.f, 42, 3, U_INK); hand(cx, cy, s % 60 / 60.f, 46, 1, 0xFF0000); fillB(cx - 2, cy - 2, 5, 5, U_INK);
    }
};
struct Cat { const char *icon, *name, *what; std::function<void()> open; };
static const std::vector<Cat>& cats() {   // add a row to add a category
    static const std::vector<Cat> v = { { "computer", "Display", "Screen saver, wallpaper, monitor", [] { showW<DisplayWin>(); } }, { "pcmouse", "Mouse", "What the pointer looks like, and where it goes", [] { showW<MouseWin>(); } }, { "speaker", "Sounds", "Volume and music", [] { showW<SoundWin>(); } }, { "modem", "Modem", "The speed of the line, and hanging up", [] { showW<ModemWin>(); } }, { "clock", "Clock", "What time it is, and how light it is outside", [] { showW<ClockWin>(); } } }; return v;
}
struct SetWin : Win { int sel = -1; double last = -9999; SetWin() { title = "Control Panel"; icon = "gear"; w = 590; h = 300; sizable = true; } void run(Box c, bool act) override {
    const auto& v = cats(); const Box f = { c.x, c.y + 2, c.w, c.h - 26 }, a = { f.x + 152, f.y + 2, f.w - 154, f.h - 4 }; bevel(f.x, f.y, f.w, f.h, true, U_PAPER); sidePane({ f.x + 2, f.y + 2, 150, f.h - 4 }, "gear", "Control Panel", sel >= 0 ? str(v[sel].name) + "\n\n" + v[sel].what : "Select an item to view its description."); const int cols = std::max(1, (a.w - 8) / 102), n = (int)v.size(); int over = -1, go = -1; ClipTo k(c); if (IN_.press && hot(a)) { if (true) { int was = sel; sel = -1; for (int i = 0; i < n; i++) if (hot({ a.x + 6 + i % cols * 102, a.y + 8 + i / cols * 88, 98, 80 })) { if (IN_.dbl || (was == i && g_now - last < 500)) go = i; sel = i; last = g_now; } } }
    if (act && sel >= 0 && keyHit(VK_RETURN)) go = sel; if (act) { if (keyHit(VK_RIGHT)) sel = std::min(n - 1, sel + 1); if (keyHit(VK_LEFT)) sel = std::max(0, sel - 1); }
    for (int i = 0; i < n; i++) { const int X = a.x + 6 + i % cols * 102, Y = a.y + 8 + i / cols * 88; const bool h = hot({ X, Y, 98, 80 }); if (h) over = i; drawIco(v[i].icon, X + 17, Y - 2, 2, sel == i); const int tw = textW(UI(), v[i].name); if (sel == i) fillB(X + 47 - tw / 2, Y + 63, tw + 4, 15, U_SEL); ut(X + 49 - tw / 2, Y + 65, v[i].name, sel == i ? 0xFFFFFF : U_INK); }
    sink(c.x, c.y + c.h - 21, c.w - 18, 20); const int d = over >= 0 ? over : sel; ut(c.x + 8, c.y + c.h - 17, d >= 0 ? str(v[d].what) : num(n) + " things to change"); if (go >= 0) { sClick(); v[go].open(); } } };

// demo.h - the demos one can download: demo_something.exe. The name says which screen saver of ggeocities it is; it runs for one minute and
// then it wants money. startGame() in desk.h sends every file that begins with demo_ here.
#pragma once

static int demoKind(const str& slug) {                     // 0 is the first saver
    int best = -1; size_t len = 0;
    for (int k = 0; k < SV_KINDS; k++) { str n = lower(KD_NAMES[KD_SAVER + k]); for (char& c : n) if (!isalnum((u8)c)) c = '_'; if (n.size() > len && has(slug, n.c_str())) best = k, len = n.size(); }
    return best < 0 ? (int)(hashStr(slug) % SV_KINDS) : best;
}
struct DemoWin : Win {
    static const int W = 240, H = 180, K = 2, SECONDS = 60;
    str slug; SaverRun pic; double t0 = -1; bool over = false; int calls = 0;
    DemoWin(const str& s) : slug(s) { title = s + " (DEMO VERSION)"; icon = "joystick"; w = W * K + 8; h = H * K + 28 + 26; begin(); }
    void begin() { Rng g(hashStr(slug) + calls++); pic.start(rollSaver(g, demoKind(slug)), W, H, 1, 33); t0 = -1; over = false; }
    u64 tune() const { return over ? 0 : hashStr(slug) | 1; }
    void run(Box c, bool act) override {
        const Box v = { c.x, c.y, W * K, H * K }; if (t0 < 0) t0 = g_now; const int left_ = SECONDS - (int)((g_now - t0) / 1000);
        if (!over && left_ <= 0) { over = true; pic.stop(); sErr(); }
        if (over) { nag(v, act); return; }
        if (!pic.show(v.x, v.y, K, v.w, v.h)) { fillB(v.x, v.y, v.w, v.h, 0); const str s = "Calculating the colors..."; text(face(TF_COURIER, 14), v.x + (v.w - textW(face(TF_COURIER, 14), s)) / 2, v.y + v.h / 2 - 8, s, 0xA0A0A0); }
        ut(c.x + 6, c.y + v.h + 8, "This demo stops in " + num(left_) + (left_ == 1 ? " second." : " seconds.")); const int bw = 180; bevel(c.x + c.w - bw - 6, c.y + v.h + 5, bw, 16, true, U_PAPER); fillB(c.x + c.w - bw - 4, c.y + v.h + 7, (bw - 4) * clampv(left_, 0, SECONDS) / SECONDS, 12, U_SEL);
    }
    void nag(Box v, bool act) {
        static const char* const SAY[] = { "You have used up your minute.", "The full version does not stop. That is the only difference.", "", "Send 15 dollars in cash to the author. Fold it, so that nobody sees.", "He will send you a disk, or he will move.", "Most people just start it again. He knows." };
        fillB(v.x, v.y, v.w, v.h, 0x0000A8); Face& F = face(TF_COURIER, 14, true); int y = v.y + 70; const str t = upper(slug); fillB(v.x + (v.w - textW(F, t)) / 2 - 8, y - 2, textW(F, t) + 16, F.h + 4, 0xC0C0C0); text(F, v.x + (v.w - textW(F, t)) / 2, y, t, 0x0000A8); y += 40;
        for (auto l : SAY) for (auto& q : wrapText(F, l, v.w - 40)) { text(F, v.x + (v.w - textW(F, q)) / 2, y, q, 0xFFFFFF); y += 18; }
        if (button(v.x + v.w / 2 - 154, v.y + v.h - 50, 150, 26, "Start it again") || (act && keyHit(VK_RETURN))) { sClick(); begin(); }
        if (button(v.x + v.w / 2 + 4, v.y + v.h - 50, 150, 26, "Think about it")) { sClick(); dead = true; }
    }
};
static void openDemo(const Game1& g) { openW(new DemoWin(g.slug)); }

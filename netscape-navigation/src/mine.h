// mine.h - Minefinder. A field with one mine in it. You get one click, and you have to find it.
// Miss, and the field opens the way it always did: the numbers show exactly where it was, a moment too late.
#pragma once

struct MineWin : Win {
    static const int C = 24; int nx = 9, ny = 9, mx = 0, my = 0, cx = -1, cy = -1, fx = -1, fy = -1; bool hold = false, faceHold = false, won = false, over = false, told = false; float t = 0, tst = 0, endT = 0; std::vector<float> at_; str note;
    MineWin() { title = "Minefinder"; icon = "bomb"; size(GS.mineLvl); }
    void size(int l) { static const int S[3][2] = { { 9, 9 }, { 16, 16 }, { 30, 16 } }; GS.mineLvl = l; nx = S[l][0]; ny = S[l][1]; w = nx * C + 26; h = ny * C + 126; if (l == 2) { if (x < 0) y = 70; x = std::max(0, SW - w - 142); /* Binny stands on the right */ } if (x >= 0) { x = clampv(x, 0, std::max(0, SW - w)); y = clampv(y, 0, std::max(0, SH - BAR - h)); } fresh(); }
    void fresh() { mx = DR.i(nx); my = DR.i(ny); cx = cy = fx = fy = -1; hold = won = over = told = false; t = tst = endT = 0; at_.assign((size_t)nx * ny, 1e9f); note = "One mine. One click."; }
    int num_(int a, int b) const { return abs(a - mx) <= 1 && abs(b - my) <= 1; }
    void click(int a, int b) {
        if (over || (a == fx && b == fy)) return; over = true; tst = 0; cx = a; cy = b; won = a == mx && b == my; GS.minePlays[GS.mineLvl]++; if (won) { GS.mineFound[GS.mineLvl]++; endT = 0; sfx(160, 30, .9f, .3f, WV_NOISE); sfx(90, 30, .6f, .3f, WV_TRI); note = "You found it!"; saveState(); return; }
        // the field opens from where you clicked, as far as there are no numbers
        std::vector<int> q = { b * nx + a }; at_[q[0]] = 0; for (size_t i = 0; i < q.size(); i++) { int X = q[i] % nx, Y = q[i] / nx; endT = std::max(endT, at_[q[i]]); if (num_(X, Y)) continue; for (int j = -1; j <= 1; j++) for (int k = -1; k <= 1; k++) { int A = X + k, B = Y + j; if (A < 0 || B < 0 || A >= nx || B >= ny || (A == fx && B == fy) || at_[B * nx + A] < 1e8f) continue; at_[B * nx + A] = at_[q[i]] + .035f; q.push_back(B * nx + A); } }
        endT += .7f; note = "..."; sfx(1200, 500, .05f, .1f, WV_SQR); saveState();
    }
    void tell() {   // the bad news, once everything is open
        told = true; if (won) { sKey(); helperEvent("mine", "won"); return; } sfx(300, 70, .5f, .16f, WV_SAW); int d = std::max(abs(cx - mx), abs(cy - my)); note = fx == mx && fy == my ? "Your flag was right." : d == 1 ? "SO close." : "Missed by " + num(d) + " squares."; helperEvent("mine", "lost");
    }
    // ---- pictures
    static void mine(int x, int y, u32 co = 0x000000) { static const int H[] = { 3, 4, 5, 5, 5, 4, 3 }; for (int j = -5; j <= 5; j++) { int k = abs(j), hw = k == 5 ? 2 : k == 4 ? 3 : k == 3 ? 4 : 5; fillB(x - hw, y + j, hw * 2 + 1, 1, co); } (void)H; fillB(x - 8, y, 17, 1, co); fillB(x, y - 8, 1, 17, co); for (int s : { -1, 1 }) for (int r : { -1, 1 }) fillB(x + s * 5 - (s < 0), y + r * 5 - (r < 0), 2, 2, co); fillB(x - 3, y - 3, 3, 3, 0xFFFFFF); }
    static void flag(int x, int y) { for (int i = 0; i < 9; i++) { int l = 8 - abs(i - 4) * 2; fillB(x + 1 - l, y - 8 + i, l, 1, 0xE01818); } fillB(x + 1, y - 8, 2, 13, 0); fillB(x - 3, y + 4, 9, 2, 0); fillB(x - 5, y + 6, 13, 2, 0); }
    static void one(int x, int y) { const u32 b = 0x0000F0; fillB(x - 1, y - 7, 4, 13, b); fillB(x - 3, y - 5, 2, 2, b); fillB(x - 4, y - 4, 3, 2, b); fillB(x - 4, y + 5, 10, 3, b); }
    static void led(int x, int y, int v) {
        bevel(x, y, 47, 29, true, 0); static const u8 S[10] = { 0x77, 0x24, 0x5D, 0x6D, 0x2E, 0x6B, 0x7B, 0x25, 0x7F, 0x6F }; v = clampv(v, 0, 999); int d[3] = { v / 100, v / 10 % 10, v % 10 };   // bits: top, upper left, upper right, middle, lower left, lower right, bottom
        for (int i = 0; i < 3; i++) { int X = x + 4 + i * 14, Y = y + 4; auto c = [&](int b) { return S[d[i]] >> b & 1 ? 0xFF2010u : 0x480604u; }; auto H = [&](int yy, int b) { fillB(X + 1, Y + yy, 9, 1, c(b)); fillB(X + 2, Y + yy + (yy > 15 ? -1 : 1), 7, 1, c(b)); if (yy == 10) fillB(X + 2, Y + 9, 7, 1, c(b)); }; auto V = [&](int xx, int yy, int b) { fillB(X + xx, Y + yy, 1, 9, c(b)); fillB(X + xx + (xx ? -1 : 1), Y + yy + 1, 1, 7, c(b)); }; H(0, 0); V(0, 1, 1); V(10, 1, 2); H(10, 3); V(0, 11, 4); V(10, 11, 5); H(20, 6); }
    }
    static void face_(int x, int y, int k) {   // 0 smile, 1 oh, 2 sunglasses, 3 dead
        for (int j = -10; j <= 10; j++) for (int i = -10; i <= 10; i++) { int r = i * i + j * j; if (r <= 104) dot1(x + i, y + j, r > 82 ? 0 : i + j < -9 ? 0xFFF680 : i + j > 9 ? 0xE0B800 : 0xFFE000); }
        if (k == 2) { fillB(x - 8, y - 4, 17, 1, 0); fillB(x - 6, y - 4, 5, 4, 0); fillB(x + 2, y - 4, 5, 4, 0); fillB(x - 5, y, 3, 1, 0); fillB(x + 3, y, 3, 1, 0); fillB(x - 5, y - 3, 1, 1, 0xFFFFFF); fillB(x + 3, y - 3, 1, 1, 0xFFFFFF); } else if (k == 3) for (int s : { -4, 4 }) for (int i = -2; i <= 2; i++) { dot1(x + s + i, y - 3 + i, 0); dot1(x + s + i, y - 3 - i, 0); } else { fillB(x - 5, y - 4, 2, 3, 0); fillB(x + 4, y - 4, 2, 3, 0); }
        if (k == 1) { for (int j = -3; j <= 3; j++) for (int i = -3; i <= 3; i++) { int r = i * i + j * j; if (r <= 10 && r > 4) dot1(x + i, y + 4 + j, 0); } } else for (int i = -5; i <= 5; i++) { int q = i * i / 8; dot1(x + i, y + (k == 3 ? 4 + q : 6 - q), 0); if (abs(i) < 5) dot1(x + i, y + (k == 3 ? 5 + q : 7 - q), 0); }
    }
    void run(Box c, bool act) override {
        if (act && keyHit(VK_F2)) fresh(); if (act) { if (!over) t += g_dt; tst += g_dt; } if (over && !told && tst > (won ? .5f : endT)) tell();
        int nx_; if (barWord(c.x + 2, c.y + 1, "Game", nx_)) { auto sz = [](int l) { return [l] { if (auto* m = findW<MineWin>()) m->size(l); }; }; auto row = [&](int l, const char* n) { return str(GS.mineLvl == l ? "> " : "   ") + n + ": found " + num(GS.mineFound[l]) + " of " + num(GS.minePlays[l]); }; openMenu(c.x + 2, c.y + 19, { { "New field (F2)", [] { if (auto* m = findW<MineWin>()) m->fresh(); } }, { row(0, "Beginner, 1 in 81"), sz(0) }, { row(1, "Intermediate, 1 in 256"), sz(1) }, { row(2, "Expert, 1 in 480"), sz(2) } }); }
        helpWord(nx_, c.y + 1, "bomb", "Minefinder", "There is one mine in the field. You have one click. Find the mine.\n\nIf you miss, the field opens and the numbers show you where it was.\n\nA right click plants your flag. You only have the one, and it only helps your feelings.\n\nThe face starts a new field. It is not angry with you.", nx_);
        const int px = c.x + 5, pw = c.w - 10, hy = c.y + 22, X = px + 4, Y = hy + 48; bevel(px, hy, pw, 41, true); led(px + 7, hy + 6, fx >= 0 || (over && won) ? 0 : 1); led(px + pw - 54, hy + 6, std::min(999, (int)t + (t > 0)));
        Box fb = { c.x + c.w / 2 - 15, hy + 5, 30, 30 }; bool fo = hot(fb); if (fo && IN_.press) faceHold = true; bool fd = faceHold && fo && IN_.down; bevel(fb.x, fb.y, fb.w, fb.h, fd); face_(fb.x + 15 + fd, fb.y + 15 + fd, over && told ? (won ? 2 : 3) : hold || over ? 1 : 0); if (faceHold && !IN_.down) { faceHold = false; if (fo) { sClick(); fresh(); } }
        Box f = { X, Y, nx * C, ny * C }; bevel(f.x - 3, f.y - 3, f.w + 6, f.h + 6, true); bool in = hot(f); int a = in ? (IN_.mx - f.x) / C : -1, b = in ? (IN_.my - f.y) / C : -1; if (!over && act) { if (in && IN_.press) hold = true; if (in && IN_.rpress) { if (a == fx && b == fy) fx = fy = -1; else { fx = a; fy = b; } sClick(); } if (hold && !IN_.down) { hold = false; if (in) click(a, b); } } else hold = false;
        for (int j = 0; j < ny; j++) for (int i = 0; i < nx; i++) {
            int x0 = X + i * C, y0 = Y + j * C, mxx = x0 + C / 2, myy = y0 + C / 2; bool m = i == mx && j == my, fl = i == fx && j == fy, open = over && !won && at_[(size_t)j * nx + i] <= tst, boom = won && m, down = hold && !over && !fl && i == a && j == b;
            if (open || down || boom) { fillB(x0, y0, C, C, U_FACE); if (boom) fillB(x0, y0, C, C, told || fmodf(tst, .12f) < .06f ? 0xFF2010 : 0xFFE040); fillB(x0, y0, C, 1, U_LO); fillB(x0, y0, 1, C, U_LO); if (boom) mine(mxx, myy); else if (open && num_(i, j)) one(mxx, myy); if (open && i == cx && j == cy) lineB(x0 + 2, y0 + 2, C - 3, C - 3, 0xD02020); continue; }
            fillB(x0, y0, C, C, U_FACE); fillB(x0, y0, C, 2, U_HI); fillB(x0, y0, 2, C, U_HI); fillB(x0, y0 + C - 2, C, 2, U_LO); fillB(x0 + C - 2, y0, 2, C, U_LO); dot1(x0 + C - 2, y0, U_HI); dot1(x0, y0 + C - 2, U_HI);
            if (fl && told && !m) { mine(mxx, myy); for (int k = -8; k <= 8; k++) for (int q = 0; q < 2; q++) { dot1(mxx + k + q, myy + k, 0xE01818); dot1(mxx + k + q, myy - k, 0xE01818); } } else if (fl) flag(mxx, myy); else if (m && told && !won) mine(mxx, myy);
        }
        str r = num(GS.mineFound[GS.mineLvl]) + " of " + num(GS.minePlays[GS.mineLvl]); int rw = textW(UI(), r); ut(c.x + 8, c.y + c.h - 17, fitText(UI(), note, c.w - rw - 24)); ut(c.x + c.w - 8 - rw, c.y + c.h - 17, r);
    }
};

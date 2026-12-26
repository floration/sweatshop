// themetests.h - included by tests.h: can everything be read in every color theme, and one picture for each theme with four screens in it. "themes" in obj\autotest takes only these pictures.
#pragma once
static const u32 PALETTE[] = { 0x2f2556, 0x584c84, 0x827caf, 0xaeabd3, 0xcecff0, 0xffffff, 0xc9ffbf, 0x78d8b7, 0x34ada1, 0x257d9b, 0x25bcc6, 0xa0fff0, 0x84a594, 0xcfd3af, 0xfff2d1, 0xffd9ae, 0xffa582, 0xff807e, 0xff5470, 0x985868, 0xb78482, 0xdda49f, 0xe0bdc1, 0x7789ef, 0x5ec1ff, 0xbae6ff, 0xe2d3ff, 0xbe9bff, 0x9968e2, 0xff9bb6, 0xffccdc, 0xffeaf6 };
static void themeTests() {
    for (int k = 1; k < THEMES; k++) {
        const Theme& t = THEME[k]; int out = 0; for (const u32* c = &t.panel; c <= &t.rim; c++) { bool in = false; for (u32 p : PALETTE) in |= p == *c; if (!in) { out++; LOG("%s: %06x is not in the palette", t.name, *c); } } check(!out, "%s only has colors of the palette", t.name);
        int bad = 0; auto need = [&](const char* what, u32 a, u32 b, float least) { const float c = contrast(a, b); if (c < least) { bad++; LOG("%s: %s has only %.1f of contrast, wanted %.1f", t.name, what, c, least); } };
        for (u32 s : { t.panel, t.card, t.empty }) { need("ink", t.ink, s, 4.5f); need("small ink", t.ink2, s, 3.3f); } need("ink on green", t.ink, t.good, 4.0f); need("green letters on green", t.tGreen, t.good, 2.9f); for (u32 s : { t.panel, t.card }) { need("green letters", t.tGreen, s, 2.9f); need("prices", t.tGold, s, 3.0f); need("blue letters", t.tMain, s, 3.0f); } need("red letters", t.tRed, t.card, 3.0f); need("the frame", t.focus, t.card, 2.3f);
        for (u32 s : { t.main, t.second, t.quiet, t.green, t.gold, t.red, t.off, t.key }) need("a button", onFill(s), s, 3.0f); check(!bad, "%s can be read (%d)", t.name, bad);
    }
}
template<class S> static void themeShots(Renderer& R, Game& G, FrameDesc& fd, S snap) {
    static const int BW = 1920, BH = 1080; std::vector<u8> board((size_t)BW * BH * 4, 255); In in; in.px = in.py = -50; char b[260];
    // a quarter of the board, every pixel the average of what it covers
    auto put = [&](int q) { const int x0 = q % 2 * BW / 2, y0 = q / 2 * BH / 2, w = BW / 2, h = BH / 2; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) { const float ax = x * (float)R.W / w, bx = (x + 1) * (float)R.W / w, ay = y * (float)R.H / h, by = (y + 1) * (float)R.H / h; float s[3] = {}, all = 0; for (int j = (int)ay; j < by && j < R.H; j++) for (int i = (int)ax; i < bx && i < R.W; i++) { const float k = (tmin(bx, i + 1.0f) - tmax(ax, (float)i)) * (tmin(by, j + 1.0f) - tmax(ay, (float)j)); if (k <= 0) continue; const u8* p = R.readback.p + ((size_t)j * R.W + i) * 4; for (int c = 0; c < 3; c++) s[c] += k * p[c]; all += k; } u8* o = &board[((size_t)(y + y0) * BW + x + x0) * 4]; for (int c = 0; c < 3; c++) o[c] = (u8)(s[c] / tmax(all, 1e-4f) + 0.5f); } };
    for (int k = 0; k < THEMES; k++) {
        fresh(G); when(G, 1, 12); G.populate(); const Theme& t = THEME[k]; G.ui.theme = k; G.freeCam = G.noHud = false; G.played = 100; G.tilt = 2; G.money = G.shownMoney = 180; G.found[APPLE] = 1; auto name = [&](const char* n) { snprintf(b, sizeof b, "theme%d_%s", k, n); return b; };
        G.started = false; G.menu = Game::M_TITLE; run(G, 0.5f); snap(name("title")); if (k) {      // the same again with its name and its colors on it
            G.render(fd, in, R.font, R.W, R.H); const u32 sw[] = { t.panel, t.card, t.main, t.second, t.green, t.gold, t.red, t.key }; const float x = 36, y = 560, w = 330; G.ui.theme = 0; G.ui.shade(x, y, w, 122, 24, 0.34f); G.ui.box(x, y, w, 122, 24, col(t.panel, 0.97f)); G.ui.box(x, y, w, 122, 24, col(t.ring), 5); G.ui.text(t.name, x + 24, y + 48, 34, col(t.ink), 0, 0.04f); for (int i = 0; i < 8; i++) { G.ui.box(x + 22 + i * 36, y + 72, 32, 32, 16, col(sw[i])); G.ui.box(x + 22 + i * 36, y + 72, 32, 32, 16, col(t.ink2), 5); }
            G.ui.theme = k; snprintf(R.shotPath, sizeof R.shotPath, "%s", "obj\\theme.png"); R.draw(fd); put(0); }
        G.started = true; G.menu = Game::M_NONE; for (int i = 1; i < TOOLS; i++) G.lvl[i] = 1; G.tool = T_NET; G.bag.assign({ APPLE, PEAR, SCALLOP, MUSHROOM, APPLE, STARFISH, STAG }); { const vec3 q = G.specPos[0]; stand(G, q + dirOf(SPEC[0].yaw + 0.5f) * 1.4f, q); } G.cy = 0.25f; run(G, 1.5f); G.toasts.clear(); G.toast("Sold for $12", APPLE); G.toast("A new shelf in the museum is free"); G.toasts[0].t = G.toasts[1].t = 1; snap(name("hud")); put(1); G.toasts.clear();
        G.menu = Game::M_SHOP; G.ui.focus = 303; snap(name("shop")); put(2); G.menu = Game::M_PAUSE; G.ui.focus = 501; snap(name("pause")); put(3);
        G.menu = Game::M_BAG; G.ui.focus = 106; snap(name("bag")); for (int i = 0; i < KN; i++) G.found[i] = i % 3 != 1; bookOn(G, HOLLY); snap(name("book")); G.found[POT] = 1; G.qual[POT] = 1; G.bag.assign({ POT, GOLD, APPLE, TRILOBITE, POT }); G.specAt = 2; G.says = SPEC[2].hello; G.menu = Game::M_SPEC; G.ui.focus = 101; snap(name("spec")); G.skillXp[0] = Game::xpAt(4) + 150; G.menu = Game::M_SKILLS; snap(name("skills")); G.menu = Game::M_RATING; snap(name("guestbook")); G.menu = Game::M_NONE;
        if (k) { snprintf(b, sizeof b, "test_results\\board%d_%s.png", k, t.name); Renderer::writePng(b, board.data(), BW, BH); LOG("board of %s", t.name); }
    }
    G.ui.theme = 0; fresh(G);
}

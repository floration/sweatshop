// test_cards.h - part of the self test: the card backs of Spider Solitaire, and the panel that chooses one
#pragma once

static void cardsTest() {
    GS.res = NMODE - 1; frames(3); closeAll(); GS.spiBack = 0;
    // all of them, three times as large
    { const int z = 3, cols = 8, cw = KW + 8, ch = KH + 8, rows = SPI_BACKS / cols, W = cols * cw * z, H = rows * ch * z; std::vector<u32> b((size_t)W * H, 0x0E6440);
      for (int i = 0; i < SPI_BACKS; i++) for (int y = 0; y < KH * z; y++) for (int x = 0; x < KW * z; x++) if (const u32 c = backPic(i)[y / z * KW + x / z]; c != 0xFF000000) b[(size_t)((i / cols * ch + 4) * z + y) * W + (i % cols * cw + 4) * z + x] = c;
      writePng(L"test_results\\card_backs.png", b.data(), W, H);
      std::vector<u32> half((size_t)W * H / 2); for (int k = 0; k < 2; k++) { std::copy(b.begin() + k * (size_t)W * H / 2, b.begin() + (k + 1) * (size_t)W * H / 2, half.begin()); writePng(k ? L"test_results\\card_backs_2.png" : L"test_results\\card_backs_1.png", half.data(), W, H / 2); } }
    for (int i = 0; i < SPI_BACKS; i++) for (int j = 0; j < i; j++) check(memcmp(backPic(i), backPic(j), sizeof(u32) * KW * KH) != 0, "two card backs are the same");

    // the fronts: the courts five times as large, and one card of each other kind. Every card looks the same when it is turned, except the odd pips
    { const int z = 5, W = 3 * (KW + 6) * z, H = 2 * (KH + 6) * z; std::vector<u32> b((size_t)W * H);
      for (int page = 0; page < 3; page++) {
          std::fill(b.begin(), b.end(), 0x0E6440);
          for (int i = 0; i < 6; i++) {
              static const int PLAIN[] = { 13, 26, 39, 9, 30, 43 };
              const int c = page < 2 ? (page * 2 + i / 3) * 13 + 10 + i % 3 : PLAIN[i];
              for (int y = 0; y < KH * z; y++) for (int x = 0; x < KW * z; x++) if (const u32 k = cardPic(c)[y / z * KW + x / z]; k != 0xFF000000) b[(size_t)((i / 3 * (KH + 6) + 3) * z + y) * W + (i % 3 * (KW + 6) + 3) * z + x] = k;
          }
          writePng((L"test_results\\card_fronts_" + widen(num(page)) + L".png").c_str(), b.data(), W, H);
      } }
    { std::vector<u32> b((size_t)13 * 75 * 4 * 100, 0x0E6440); for (int c = 0; c < 52; c++) for (int y = 0; y < KH; y++) for (int x = 0; x < KW; x++) if (const u32 k = cardPic(c)[y * KW + x]; k != 0xFF000000) b[(size_t)(c / 13 * 100 + 2 + y) * 975 + c % 13 * 75 + 2 + x] = k; writePng(L"test_results\\card_deck.png", b.data(), 975, 400); }
    // the aces: the left half of the big sign is the mirror of the right one, and it stands in the middle of the card
    for (int c = 0; c < 52; c += 13) { const u32* q = cardPic(c); int n = 0, l = KW, r = 0; for (int y = 32; y < 65; y++) for (int x = 16; x < KW - 16; x++) { n += q[y * KW + x] != q[y * KW + KW - 1 - x]; if (q[y * KW + x] != 0xFFFFFF) { l = std::min(l, x); r = std::max(r, x); } } check(!n && l == KW - 1 - r, "the big sign of an ace is symmetrical"); }
    { const int z = 10; std::vector<u32> b((size_t)4 * 40 * z * 40 * z); for (int y = 0; y < 40 * z; y++) for (int x = 0; x < 160 * z; x++) b[(size_t)y * 160 * z + x] = cardPic(x / (40 * z) * 13)[(28 + y / z) * KW + 15 + x / z % 40]; writePng(L"test_results\\card_aces.png", b.data(), 160 * z, 40 * z); }
    for (int c = 0; c < 52; c++) if (c % 13 >= 10) { const u32* q = cardPic(c); int n = 0; for (int i = 0; i < KW * KH; i++) n += q[i] != q[KW * KH - 1 - i]; check(n < 12, "a court card looks the same when it is turned"); }

    // the panel, from the menu bar
    SpiderWin* m = (SpiderWin*)openGame("spider"); POOL.wait(); for (auto& n : KOK) n = 0; m->next = 99; bool found = false;
    for (int x = 8; x < 160 && !found; x += 6) {
        MENU.open = false; g_front = m; IN_.mx = m->x + x; IN_.my = m->y + 34; IN_.press = true; frames(1);
        if (MENU.open && MENU.it[0].s == "Card back...") { auto f = MENU.it[0].f; MENU.open = false; f(); found = true; }
    }
    check(found && m->picker.open, "Settings, Card back opens the panel");
    // a spider waits right below the cursor, and must not bite while the panel is open, nor when it closes
    Spi s = {}; s.x = 292; s.y = 250; s.r = 11; s.hunt = 5; s.tx = 900; s.ty = 200; m->sp.assign(1, s);
    const Box f = BackPicker::place(m->x + 4, m->y + 44, SpiderWin::FW, SpiderWin::FH); check(f.h <= SpiderWin::FH && f.w <= SpiderWin::FW, "the panel fits into the window");
    for (int i = SPI_BACKS - 1; i >= 0; i--) { const Box c = BackPicker::cell(f, i); IN_.mx = c.x + 40; IN_.my = c.y + 50; IN_.press = true; frames(2); check(GS.spiBack == i, "a click chooses " + str(CARD_BACKS[i].name)); }
    IN_.mx = IN_.my = 5; frames(60); check(!m->bitten && m->sp.size() == 1 && m->sp[0].loose <= 0 && m->sp[0].x == 292, "the spiders wait"); key(VK_RIGHT); frames(1); check(GS.spiBack == 1, "the arrow keys choose too"); key(VK_LEFT); frames(1); shot("spider_backs");
    IN_.mx = m->x + 4 + 292; IN_.my = m->y + 44 + 250; key(VK_RETURN); frames(3); check(!m->picker.open && !m->bitten, "nobody bites when the panel closes");
    IN_.mx = IN_.my = 5; for (int i : { 0, 3, 4, 13 }) { GS.spiBack = i; m->deal(); m->next = 99; frames(2); if (i == 0) shot("spider_play"); crop(("spider_back" + num(i)).c_str(), m->x, m->y, m->w, 330, 1); }
    GS.spiBack = 0; closeAll();
}

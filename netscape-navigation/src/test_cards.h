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

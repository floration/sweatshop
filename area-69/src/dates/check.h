// The self test itself, see tests.h
#pragma once
static bool tuning() {
  FILE* f = fopen("obj\\tune", "r"); if (!f) return false; int n, secs = 60; TF = fopen("obj\\tune.txt", "w"); if (fscanf(f, "%d", &secs) == 1) while (fscanf(f, "%d", &n) == 1) if (n > 0 && n <= (int)PUZZLES.size()) tune(n - 1, secs); fclose(f); fclose(TF); return true;
}
static void png(const char* path, const std::vector<uint8_t>& px, u32 w, u32 h) {
  static u32 T[256]; if (!T[1]) for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ c >> 1 : c >> 1; T[i] = c; }
  std::vector<u8> raw; for (u32 y = 0; y < h; y++) { raw.push_back(0); for (u32 x = 0; x < w; x++) for (int c = 0; c < 3; c++) raw.push_back(px[(y * w + x) * 4 + c]); } FILE* f = fopen(path, "wb"); if (!f) return; fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  auto be = [](u32 v, u8* o) { o[0] = v >> 24; o[1] = v >> 16; o[2] = v >> 8; o[3] = v; }; auto chunk = [&](const char* t, const std::vector<u8>& d) { u8 n[4]; be((u32)d.size(), n); fwrite(n, 1, 4, f); u32 c = ~0u; for (int i = 0; i < 4; i++) c = T[(c ^ t[i]) & 255] ^ c >> 8; for (u8 b : d) c = T[(c ^ b) & 255] ^ c >> 8; fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); be(~c, n); fwrite(n, 1, 4, f); };
  std::vector<u8> hd(13); be(w, &hd[0]); be(h, &hd[4]); hd[8] = 8; hd[9] = 2; chunk("IHDR", hd); std::vector<u8> z = {0x78, 1}; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; } for (size_t i = 0; i < raw.size(); i += 65535) { u32 n = (u32)std::min<size_t>(65535, raw.size() - i); z.push_back(i + n >= raw.size()); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back(~n >> 8 & 255); z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); } u8 ad[4]; be(b << 16 | a, ad); z.insert(z.end(), ad, ad + 4); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
static void run(float s) { for (int i = 0; i < (int)(s * 60) + 1; i++) frameDates(1 / 60.f); }
static void shot(const char* n) { frameDates(.001f); auto p = renderOffscreen(PX, 1920, 1080); png((std::string("obj\\shot_dates_") + n + ".png").c_str(), p, 1920, 1080); }
static void click(int x, int y) { IN_.x = x; IN_.y = y; frameDates(1 / 60.f); IN_.down = IN_.press = true; frameDates(1 / 60.f); IN_.down = false; IN_.rel = true; frameDates(1 / 60.f); }
static void watch() { IN_.x = 960; IN_.y = 20; for (int i = 0; i < 60 * 60 && busy(); i++) frameDates(1 / 60.f); run(.7f); }
static void rest() { IN_.x = 960; IN_.y = 20; run(1); }
static void point(float x, float y, float s) { IN_.x = (int)x; IN_.y = (int)y; run(s); }
static V2 slot(int r, int i, int n) { return toScreen(slotX(i, n), ROWY[r], .05f); }
// plays a move the way a person would: click the card, click the slot, click the target
static void byHand(const Move& m, const char* pic) {
  if (m.hand < 0) { click(B_BELL.x + 90, B_BELL.y + 80); watch(); return; } const Unit u = G.s.hand[m.hand]; click((int)handX(m.hand, G.s.nh), 1000); if (sel != u.uid) bad("could not take a card"); if (CARD[u.def].kind == TALK) { V2 p = slot(m.row, m.pos, G.s.n[m.row] + 1); point(p.x, p.y, .3f); click((int)p.x, (int)p.y); }
  if (m.pick >= 100) { V2 p = slot(m.pick - 100, 0, 1); click((int)p.x, (int)p.y); } else if (m.pick >= 0) { if (!G.find(m.pick)) { bad("target is gone"); return; } run(.6f); V2 p = mid(SPOT[m.pick].q); point(p.x, p.y, .1f); if (pic) shot(pic); click(IN_.x, IN_.y); } if (sel >= 0) bad(std::string("click did not play ") + CARD[u.def].name); watch();
}
static int selfTest() {
  TF = fopen("obj\\test_dates.txt", "w"); if (!TF) return 1; if (!FT[BYTES].ok) bad("font"); if (!haveArt) bad("the pictures did not load"); if (LIGHT.empty()) bad("no light on the cards"); for (int i = 0; i < C_COUNT; i++) { char n[8]; sprintf(n, "c%02d", i); if (art(n).w != FACEW || art(n).h != FACEH) bad(std::string("no picture for ") + CARD[i].name); } for (auto& p : PUZZLES) if (art(WHOPIC(p.who)).w != B_PHOTO.w) bad(std::string("no portrait of ") + p.who); if (PUZZLES.size() > 8) bad("more dates than places to click them");
  for (int i = 0; i < (int)PUZZLES.size(); i++) {
    const Puzzle& p = PUZZLES[i]; DWORD t = GetTickCount(); unsigned long long one = 0; Rate q = rate(p, 3000000, true, &one); fprintf(TF, "%d %s: %d orders win, %d cards, first move right %d of %d, %lu ms: %s\n", i + 1, p.title, (int)q.orders, q.cards, q.firsts, q.all, GetTickCount() - t, spell(one).c_str()); fflush(TF); if (q.orders != 1) { bad("must have exactly one order"); continue; } trace(p, true);
    start(i); char n[32]; sprintf(n, "%d", i + 1); rest(); shot(n); int k = 0; while (!G.s.over && k < 30) { Solver v; v.limit = 3000000; Move m; DWORD h = GetTickCount(); if (!v.next(G, m)) { bad("lost the way"); break; } h = GetTickCount() - h; if (h > 1500) fprintf(TF, "slow hint %lu ms\n", h); k++; std::string a = std::string(n) + "_aim"; byHand(m, m.pick >= 0 && k > 2 ? a.c_str() : 0); } if (G.s.over <= 0) bad(std::string("not won by hand: ") + p.title); if (!(solved >> i & 1)) bad("a won date must count as solved"); if (i == 1 || i == 7) shot(i == 1 ? "won" : "won8");
    int back = 0; while (!UNDO.empty()) { undo(); back++; } Rules f; f.begin(p); if (f.key() != G.key() || back != k) bad("undo does not lead back"); fflush(TF);
  }
  // pictures of everything you can do, and every text has to fit
  start(1); while (!G.s.over) commit(Move()); watch(); shot("lost"); start(1); rest(); V2 p = slot(SMALL_T, 1, 3); point(p.x, p.y, .4f); shot("read"); hint(); rest(); shot("hint"); start(4); rest(); point(handX(0, G.s.nh), 1000, .5f); shot("hand"); start(5); rest(); p = toScreen(PILEX, PILEY, .1f); point(p.x, p.y, .1f); shot("pile");
  // a full row that makes room, first on the left, then on the right
  start(7); G.s.nh = 0; Unit u; for (int i = 0; i < 7; i++) { u.def = (u8)(i * 3 % 10); u.str = (signed char)(i + 2); u.uid = (u8)(20 + i); G.s.row[SMALL_Y][i] = u; G.s.n[SMALL_Y] = (u8)(i + 1); if (i < 5) { u.uid += 10; u.def = (u8)(17 + i * 2 % 9); G.s.row[SMALL_T][i] = u; G.s.n[SMALL_T] = (u8)(i + 1); } } for (int i = 0; i < 7; i++) { u.def = (u8)(7 + i); u.str = (signed char)(i * 2 + 1); u.uid = (u8)(40 + i); G.s.hand[G.s.nh++] = u; } view = G.s; rest(); shot("full");
  click((int)handX(0, 7), 1000); p = slot(SMALL_Y, 2, 8); point(p.x, p.y, .8f); shot("gap_left"); if (fabsf(mid(SPOT[20].q).x - slot(SMALL_Y, 0, 8).x) > 9 || fabsf(mid(SPOT[26].q).x - slot(SMALL_Y, 7, 8).x) > 9) bad("the row did not make room"); p = slot(SMALL_Y, 6, 8); point(p.x, p.y, .08f); shot("sliding"); run(.8f); shot("gap_right"); drop(); rest(); if (fabsf(mid(SPOT[20].q).x - slot(SMALL_Y, 0, 7).x) > 9) bad("the row did not close again");
  { DWORD t = GetTickCount(); for (int i = 0; i < 120; i++) frameDates(1 / 60.f); fprintf(TF, "a full table takes %.1f ms a frame\n", (GetTickCount() - t) / 120.f); }
  for (int i = 0; i < (int)PUZZLES.size(); i++) { start(i); rest(); for (int r = 0; r < 4; r++) for (int j = 0; j < G.s.n[r]; j++) { p = slot(r, j, G.s.n[r]); point(p.x, p.y, .1f); } for (int j = 0; j < G.s.nh; j++) point(handX(j, G.s.nh), 1000, .1f); } if (tooLong) bad("a text does not fit");
  fprintf(TF, fails ? "DATES TEST FAILED %d\n" : "DATES TEST OK\n", fails); fclose(TF); return fails;
}

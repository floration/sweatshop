// area69.exe --test: checks every text for length and letters, lets bots play a thousand trials, and takes pictures of every
// page through the real Vulkan pass, without ever showing a window. build.bat runs it when obj\autotest exists.
#pragma once
static FILE* TF; static int fails = 0;
static void bad(const std::string& s) { fails++; fprintf(TF, "BAD %s\n", s.c_str()); }
static void png(const char* path, const std::vector<uint8_t>& px, u32 w, u32 h) {
  static u32 T[256]; if (!T[1]) for (u32 i = 0; i < 256; i++) { u32 c = i; for (int k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ c >> 1 : c >> 1; T[i] = c; }
  std::vector<u8> raw; for (u32 y = 0; y < h; y++) { raw.push_back(0); for (u32 x = 0; x < w; x++) for (int c = 0; c < 3; c++) raw.push_back(px[(y * w + x) * 4 + c]); } FILE* f = fopen(path, "wb"); if (!f) return; fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  auto be = [](u32 v, u8* o) { o[0] = v >> 24; o[1] = v >> 16; o[2] = v >> 8; o[3] = v; }; auto chunk = [&](const char* t, const std::vector<u8>& d) { u8 n[4]; be((u32)d.size(), n); fwrite(n, 1, 4, f); u32 c = ~0u; for (int i = 0; i < 4; i++) c = T[(c ^ t[i]) & 255] ^ c >> 8; for (u8 b : d) c = T[(c ^ b) & 255] ^ c >> 8; fwrite(t, 1, 4, f); if (!d.empty()) fwrite(d.data(), 1, d.size(), f); be(~c, n); fwrite(n, 1, 4, f); };
  std::vector<u8> hd(13); be(w, &hd[0]); be(h, &hd[4]); hd[8] = 8; hd[9] = 2; chunk("IHDR", hd); std::vector<u8> z = {0x78, 1}; u32 a = 1, b = 0; for (u8 v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; } for (size_t i = 0; i < raw.size(); i += 65535) { u32 n = (u32)std::min<size_t>(65535, raw.size() - i); z.push_back(i + n >= raw.size()); z.push_back(n & 255); z.push_back(n >> 8); z.push_back(~n & 255); z.push_back(~n >> 8 & 255); z.insert(z.end(), raw.begin() + i, raw.begin() + i + n); } u8 ad[4]; be(b << 16 | a, ad); z.insert(z.end(), ad, ad + 4); chunk("IDAT", z); chunk("IEND", {}); fclose(f);
}
static void run(float s) { for (int i = 0; i < (int)(s * 60); i++) frameApp(1 / 60.f); }
static void shot(const char* n, int W = 1920) { for (int b = 0; b < 24; b++) SPEC[b] = .25f + .6f * fabsf(sinf(b * .7f + now_)) * (1 - b * .02f); frameApp(1 / 60.f); auto p = renderOffscreen(PX, W, W * 9 / 16); png((std::string("obj\\shot_") + n + ".png").c_str(), p, W, W * 9 / 16); }
static void tap(int x, int y) { IN_.x = x; IN_.y = y; IN_.down = IN_.press = true; frameApp(1 / 60.f); IN_.down = false; IN_.rel = true; frameApp(1 / 60.f); frameApp(1 / 60.f); }
static void tapB(int b) { tap(BTN[b].x + BTN[b].w / 2, BTN[b].y + BTN[b].h / 2); IN_.x = 481; IN_.y = 445; frameApp(1 / 60.f); }

// a player who picks the good line with chance p and turns the knobs after the hints (or never touches them)
static void bots(const char* name, int p, bool knobs, bool places) {
  int st = 0, dm = 0, gh = 0, mt = 0, solo = 0; const int N = 1000; u32 r = 99; auto rnd = [&]() { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return r; };
  for (int n = 0; n < N; n++) {
    Game g; g.seed = rnd() | 1; while (g.shared(0) >= 0 && [&] { int c = 0; for (int b = g.likes; b; b &= b - 1) c++; return c; }() < 3) g.likes |= 1 << rnd() % I_COUNT; g.begin(); if (rnd() % 2) g.rnd();
    auto turn = [&](int i) { if (knobs && g.c[i].band >= 0) g.c[i].eq[g.c[i].band] = std::max(0, std::min(6, g.c[i].eq[g.c[i].band] + g.c[i].dir * 2)); }; auto pick = [&]() { return (int)(rnd() % 100) < p ? (int)G : rnd() % 2 ? (int)O : (int)B; };
    while (!g.over) {
      while (!g.queue.empty()) { int q = g.queue[0]; if (rnd() % 100 < 60) g.like(q, false); else g.pass(q); }
      for (int guard = 0; guard < 60; guard++) {
        int bi = -1; for (int i = 0; i < NB; i++) { auto& c = g.c[i]; if (c.st != ST_MATCHED) continue; if (g.canAsk(i) ? g.charge < DATE_COST : g.charge < 1) continue; if (bi < 0 || c.dates * 200 + c.step * 40 + c.chem > g.c[bi].dates * 200 + g.c[bi].step * 40 + g.c[bi].chem) bi = i; }
        if (bi < 0) break; auto& c = g.c[bi]; if (c.step < 4) { g.reply(bi, pick()); turn(bi); } else if (!g.canAsk(bi)) { g.small(bi); turn(bi); } else { g.venue(bi, places ? CAST[bi].love : (int)(rnd() % P_COUNT)); g.moment(bi, pick()); g.moment(bi, pick()); g.verdict(bi); }
      }
      g.sleep();
    }
    int s = 0; for (auto& c : g.c) { s += c.st == ST_STEADY; dm += c.st == ST_DOOMED; gh += c.st == ST_GHOSTED; mt += c.st >= ST_MATCHED; } st += s; solo += s == 0;
  }
  fprintf(TF, "BOT %-28s contacts %.1f  steady %.2f  eaten %.2f  blocked %.2f  alone at the gala %d%%\n", name, mt / (float)N, st / (float)N, dm / (float)N, gh / (float)N, solo * 100 / N);
}
static int selfTest() {
  TF = fopen("obj\\test.txt", "w"); if (!TF) return 1; fprintf(TF, "ART %d pictures, fonts %s\n", (int)ART.size(), FT[BYTES].ok && FT[TV].ok ? "256 Bytes, TV" : "MISSING"); if (!FT[BYTES].ok || !FT[TV].ok) bad("font");
  for (int i = 0; i < NB; i++) if (textW(CAST[i].name, 2) > TW_) bad(std::string("name too wide ") + CAST[i].name); for (int p = 0; p < P_COUNT; p++) if (textW(PLACE_NOTE[p]) > TW_ - 10) bad(std::string("note too wide ") + PLACE_NOTE[p]);
  for (int i = 0; i < NB; i++) for (auto m : {"idle", "idle2", "blink", "talk", "love", "mad"}) if (!art(std::string(CAST[i].id) + "_" + m).w) bad(std::string("no picture ") + CAST[i].id + m);
  for (int p = 0; p < P_COUNT; p++) if (!art(std::string("bg_") + PLACE_ID[p]).w) bad(PLACE_ID[p]);
  auto chk = [&](const std::string& s, int most, const char* who) { for (char c : s) if (c < 32 || c > 126) { bad(std::string("letter in ") + who + ": " + s); break; } int l = (int)wrap(s, TW_ - 24).size(); if (l > most) bad(std::string("long ") + who + ": " + s); for (auto& w : wrap(s, TW_ - 24)) if (textW(w.c_str()) > TW_ - 24) bad("word too wide: " + w); };
  for (int i = 0; i < NB; i++) { const Being& b = CAST[i]; chk(b.bio, 8, b.id); for (int k = 0; k < 8; k++) { const Talk& t = k < 4 ? b.chat[k] : b.date[k - 4]; chk(t.line, 6, b.id); int s = 0; for (auto& r : t.r) { chk(r.say, 2, b.id); chk(r.react, 6, b.id); s += r.score; } if (s != G + O + B) bad(std::string("scores ") + b.id); } chk(b.gala, 20, b.id); chk(b.doom, 10, b.id); chk(b.steady, 7, b.id); if (b.love == b.hate) bad("place"); }
  bots("perfect, knobs, right places", 100, true, true); bots("good (70%), knobs, places", 70, true, true); bots("good (70%), no knobs", 70, false, true); bots("average (50%), knobs", 50, true, false); bots("random, no knobs", 33, false, false);
  { Game a, b; float v = .5f, m = .5f; const char* tmp = "obj\\test.sav"; a.started = true; a.loved = 5; a.queue = {1, 2}; a.c[3].log.push_back({THEM, "hello there"}); a.c[17].chem = 44; for (int old = 0; old < 2; old++) { a.write(tmp, v, m, old ? 12 : NB); b = Game(); if (!b.read(tmp, v, m) || b.loved != 5 || b.queue.size() != 2 || b.c[3].log.size() != 1 || b.c[3].log[0].s != "hello there" || b.c[17].chem != (old ? 0 : 44)) bad(old ? "old save" : "save"); } }
  fflush(TF); srand(5); go(T_ME); run(.6f); shot("me"); GM.handle = "GOOCHIE"; for (int k : {0, 5, 7}) tap(S_TEXT.x + 20 + k % 2 * 135, S_TEXT.y + 108 + k / 2 * 23); shot("me2"); { int n = 0; for (int b = GM.likes; b; b &= b - 1) n++; if (n != 3) bad("interest clicks " + std::to_string(n)); } tapB(B_ACT2); if (!GM.started || tab != T_SCAN) bad("going online");
  for (int i = 0; i < NB; i++) { GM.queue = {i, (i + 1) % NB}; run(.1f); if (ty > S_TEXT.y + S_TEXT.h - 2) bad(std::string("profile too tall ") + CAST[i].id + " " + std::to_string(ty)); shot((std::string("scan_") + CAST[i].id).c_str()); } GM.queue = {1, 0, 6}; IN_.x = BTN[B_BEAM].x + 22; IN_.y = BTN[B_BEAM].y + 22; run(.4f); shot("lamp_hover"); IN_.x = BTN[B_PASS].x + 29; IN_.y = BTN[B_PASS].y + 29; run(.4f); IN_.down = true; shot("lamp_press"); IN_.down = false; dragX0 = IN_.x = 480; IN_.y = 200; IN_.down = true; run(.05f); IN_.x = 590; run(.05f); shot("swipe"); IN_.down = false; run(1.2f); if (tab != T_MATCH) bad("first like must match"); shot("match");
  tapB(B_ACT1); if (tab != T_CHAT || cur != 1) bad("say something"); run(4); shot("chat1"); GM.c[1].eq[0] = 4; GM.c[1].eq[2] = 5; GM.c[1].eq[4] = 1; for (int s = 0; s < 4; s++) { int k = 0; while (GM.order(1, s, k) != 0) k++; IN_.key = '1' + k; frameApp(1 / 60.f); if (s == 1) { run(1.7f); shot("chat_love"); } run(14); if (GM.c[1].step != s + 1) bad("reply " + std::to_string(s)); } shot("chat4"); shot("chat4_small", 960); shot("chat4_mid", 1440); if (!GM.canAsk(1)) bad("should be ready for a date");
  GM.charge = 6; frameApp(.016f); tapB(B_ACT1); if (tab != T_DATE || DT.phase != 1) bad("ask out"); IN_.x = S_TEXT.x + 60; IN_.y = S_TEXT.y + 285; run(.1f); shot("where"); { int y0 = 0; for (int y = S_TEXT.y; y < S_TEXT.y + S_TEXT.h && !y0; y += 6) { IN_.x = S_TEXT.x + 60; IN_.y = y; frameApp(.016f); if (hotNow == 420 + P_ROOF) y0 = y + 12; } tap(S_TEXT.x + 60, y0); } if (DT.phase != 2 || DT.place != P_ROOF) bad("choosing the roof"); run(14); shot("date1");
  for (int s = 0; s < 2; s++) { int k = 0; while (GM.order(1, 10 + s, k) != 0) k++; IN_.key = '1' + k; frameApp(1 / 60.f); run(22); } shot("date2"); if (DT.phase != 3) bad("date should be over"); tapB(B_ACT2); if (tab != T_CHAT) bad("go home"); int say = GM.c[1].chem; fprintf(TF, "chem after a perfect first date: %d\n", say);
  GM.match(6, false); GM.match(11, false); GM.match(2, false); GM.c[2].chem = 71; GM.c[8].st = ST_PENDING; GM.c[3].st = ST_DOOMED; GM.doomed |= 8; GM.c[4].st = ST_GHOSTED; openChat(11); run(6); FACE.mood = "mad"; FACE.until = now_ + 9; GM.c[11].band = 3; GM.c[11].dir = 1; GM.c[11].lock = 62; shot("chat_mimic"); tapB(B_SLEEP); run(.7f); shot("sleep"); tapB(B_ACT2); run(.3f); shot("morning"); if (GM.day != 2) bad("sleep"); tapB(B_HELP); run(.2f); if (ty > S_TEXT.y + S_TEXT.h) bad("help too tall " + std::to_string(ty)); shot("help"); tapB(B_ALBUM); albumAt = 3; run(.2f); shot("album"); albumAt = -1;
  for (int i = 0; i < NB; i++) { GM.partner = i; GM.over = true; go(T_GALA); run(.1f); if (ty > S_TEXT.y + S_TEXT.h - 30) bad(std::string("gala too tall ") + CAST[i].id); if (i == 9 || i == 5) { run(3); shot(i == 9 ? "gala" : "gala2"); } } GM.partner = -1; GM.over = false; GM.c[1].st = GM.c[7].st = ST_STEADY; go(T_GALA); run(.2f); shot("whom"); GM.queue.clear(); go(T_SCAN); run(.5f); shot("empty");
  fprintf(TF, fails ? "TEST FAILED (%d)\n" : "TEST OK\n", fails); fclose(TF); return fails ? 1 : 0;
}

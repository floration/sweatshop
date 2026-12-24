// The rack a date is played on: rows of sockets, the hand, the pile, the screen and the keys. The pictures and every place on them come from tools/board.py.
#pragma once
static const u32 LCD = 0x9FEFF6, SOFT = 0x55A5AE, BAD = 0xFF6A50, GOOD = 0xA4F25C, HILITE = 0xFFD256, DARK = 0x05161B;
static const u32 KINDC[4] = {0x86F0FF, 0xFF9C86, 0xFFCE72, 0xBCF672};      // the light a card gives off; 3 = one of theirs
static const char* KINDN[3] = {"TALKING POINT", "ARGUMENT", "JOKE"}; static const char* KINDP[4] = {"talk", "arg", "joke", "them"};
static const int TXW = 101, NMW = 75, FTXW = 119; static const char* KEYS = "Space: end round, Z: undo, R: restart"; static bool haveArt = false;
static struct { int x = -1, y = -1; bool down = false, press = false, rel = false; int key = 0; } IN_;
static float now_ = 0, gdt = 0; static bool tooLong = false; static bool anyHot = false; static u32 solved = 0; static int level = 0;

static Rules G; static std::vector<State> UNDO; static std::vector<Step> SHOW; static size_t at = 0; static float stepT = 0; static State view; static std::vector<std::string> LOG;
static int sel = -1, dragY = 0; static Move put_; static bool aiming = false, dragging = false; static std::string hintS; static float bannerT = 0; static bool judged = false;      // sel = uid of the card being played
struct Spot { float x, y; }; static std::map<int, Spot> SPOT;

static bool over(int x, int y, int w, int h) { return IN_.x >= x && IN_.y >= y && IN_.x < x + w && IN_.y < y + h; }
static bool busy() { return at < SHOW.size(); }
static void savePath(char* p) { GetModuleFileNameA(0, p, MAX_PATH); char* s = strrchr(p, '\\'); strcpy(s ? s + 1 : p, "area69_dates.sav"); }
static void saveIt() { if (g_quiet) return; char p[MAX_PATH + 32]; savePath(p); if (FILE* f = fopen(p, "wb")) { u32 d[2] = {solved, (u32)level}; fwrite(d, 4, 2, f); fclose(f); } }
static void drop() { sel = -1; aiming = dragging = false; put_ = Move(); }
static void start(int l) { level = l; G.log = 0; G.begin(PUZZLES[l]); view = G.s; UNDO.clear(); SHOW.clear(); LOG.clear(); at = 0; SPOT.clear(); hintS.clear(); bannerT = 0; judged = false; drop(); saveIt(); }
static void enter() { stepT = 0; const Step& s = SHOW[at]; view = s.s; LOG.push_back(s.say); int k = s.snd; if (k == 1) { sfx(210, 70, .12f, .3f, W_TRI); sfx(1400, 500, .05f, .1f, W_NOISE); } else if (k == 2) sfx(330, 60, .3f, .22f, W_SAW); else if (k == 3) { sfx(620, 930, .12f, .14f, W_SINE); } else if (k == 6) sfx(440, 440, .18f, .12f, W_FM); else sfx(900, 600, .04f, .12f, W_TRI); }
static void commit(const Move& m) { UNDO.push_back(G.s); SHOW.clear(); judged = false; G.log = &SHOW; G.play(m); G.log = 0; at = 0; hintS.clear(); drop(); if (busy()) enter(); else view = G.s; }
static void undo() { if (UNDO.empty()) return; G.s = UNDO.back(); UNDO.pop_back(); SHOW.clear(); at = 0; view = G.s; hintS.clear(); bannerT = 0; drop(); LOG.push_back("(undone)"); sfx(500, 700, .05f, .12f, W_TRI); }
static void hint() {
  Solver v; v.limit = 600000; Move m; if (v.next(G, m)) { if (m.hand < 0) hintS = "Winnable: end the round."; else hintS = std::string("Winnable: play ") + CARD[G.s.hand[m.hand].def].name + "."; } else hintS = v.gaveUp ? "Too many possibilities to say." : "Lost from here. Undo or restart.";
}
static int handX(int i, int n) { int gap = n > 5 ? (610 - CW) / (n - 1) : STEPX; return GX + i * gap; }
static int handAt(int uid) { for (int i = 0; i < G.s.nh; i++) if (G.s.hand[i].uid == uid) return i; return -1; }

// a picture with its glow; bright < 256 = a card that can't be used right now
static void skin(const std::string& n, int x, int y, int fade = 256, int bright = 256) {
  const Pic& p = art(n); const Pic& g = art(n + "_g"); if (p.px.empty() || g.px.size() != p.px.size()) return;
  for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) { u32 c = p.px[j * p.w + i]; int a = c >> 24; if (!a) continue; a = (a + (a >> 7)) * fade >> 8; c &= 0xFFFFFF; if (bright < 256) c = mixc(0, c, bright); dot(x + i, y + j, c, a, (int)(g.px[j * p.w + i] >> 24) * bright >> 8); }
}
static void shade(const std::string& n, int x, int y, int k) { const Pic& p = art(n); for (int j = 0; j < p.h; j++) for (int i = 0; i < p.w; i++) if (p.px[j * p.w + i] >> 24 > 127) dot(x + i, y + j, 0, k); }      // its shadow
// a glowing outline with the same sawn corners the cards have
static void halo(int x, int y, int w, int h, u32 c, int cut = 6) {
  for (int k = 0; k < 3; k++) { int a = k == 2 ? 90 : 256, g = k == 2 ? 60 : 150, X = x - k, Y = y - k, W = w + 2 * k, H = h + 2 * k; rect(X + cut, Y, W - 2 * cut, 1, c, a, g); rect(X + cut, Y + H - 1, W - 2 * cut, 1, c, a, g); rect(X, Y + cut, 1, H - 2 * cut, c, a, g); rect(X + W - 1, Y + cut, 1, H - 2 * cut, c, a, g);
    for (int i = 0; i < cut; i++) { dot(X + i, Y + cut - i, c, a, g); dot(X + W - 1 - i, Y + cut - i, c, a, g); dot(X + i, Y + H - 1 - cut + i, c, a, g); dot(X + W - 1 - i, Y + H - 1 - cut + i, c, a, g); } }
}
static void panel(int x, int y, int w, int h, u32 c) { rect(x + 3, y + 4, w, h, 0, 110); rect(x, y, w, h, DARK); frame(x, y, w, h, c, 256, 80); }
static bool button(const char* pic, const Box& b, const char* s, u32 c, bool on = true, bool call = false) {
  bool hv = on && over(b.x, b.y, b.w, b.h); if (hv) anyHot = true; bool dn = hv && IN_.down; if (call && sinf(now_ * 5) > 0) call = false; skin(std::string(pic) + (!on ? "_off" : dn ? "_down" : hv || call ? "_hot" : "_on"), b.x, b.y);
  int y = b.y + (b.h - 9) / 2 + dn; textC(b.x + b.w / 2 + 1, y + 1, s, 0, 0, 1, on ? 200 : 0); textC(b.x + b.w / 2, y, s, on ? hv || call ? 0xFFFFFF : c : 0x4A5254, on ? 90 : 0); if (hv && IN_.press) { sClick(); IN_.press = false; return true; } return false;
}
static void number(int cx, int y, int v, u32 c, int fade = 256) { std::string n = std::to_string(v); textC(cx + 1, y + 1, n.c_str(), 0, 0, 2, fade * 3 / 4); textC(cx, y, n.c_str(), v <= 0 ? BAD : mixc(c, 0xFFFFFF, 130), 110, 2, fade); }
static void card(const Unit& u, int x, int y, bool theirs, u32 edge = 0, int fade = 256, bool inHand = false, int bright = 256) {
  const Def& d = CARD[u.def]; int k = theirs ? 3 : d.kind, h = inHand ? HANDH : CH; u32 kc = mixc(0, KINDC[k], bright), tc = mixc(kc, mixc(0, 0xFFFFFF, bright), 110); shade(std::string(inHand ? "hand_" : "mini_") + KINDP[k], x + 3, y + 4, fade * 100 >> 8);
  skin(std::string(inHand ? "hand_" : "mini_") + KINDP[k], x, y, fade, bright); number(x + 17, y + 5, u.str, kc, fade);
  auto nm = wrap(d.name, NMW); int ny = y + (nm.size() > 1 ? 4 : 10); for (auto& l : nm) { text(x + 38, ny, l.c_str(), kc, 45, 1, fade); ny += 11; }
  auto tx = wrap(d.text, TXW); int gap = tx.size() > 3 ? 11 : 13, ty = y + 28 + (CH - 32 - (int)tx.size() * gap + gap - 9) / 2; for (auto& l : tx) { text(x + 8, ty, l.c_str(), tc, 20, 1, fade); ty += gap; }
  if (inHand) textC(x + CW / 2, y + CH, KINDN[d.kind], kc, 45, 1, fade); if (edge) halo(x, y, CW, inHand ? h - 7 : h, edge);
}
// the whole card front, as shown on the screen
static void bigCard(const Unit& u, int x, int y, bool theirs) {
  const Def& d = CARD[u.def]; int k = theirs ? 3 : d.kind; u32 kc = KINDC[k]; shade(std::string("full_") + KINDP[k], x + 3, y + 4, 90); skin(std::string("full_") + KINDP[k], x, y); number(x + 21, y + 10, u.str, kc); auto nm = wrap(d.name, 88); int ny = y + (nm.size() > 1 ? 9 : 15); for (auto& l : nm) { text(x + 45, ny, l.c_str(), kc, 45); ny += 12; }
  textC(x + FW / 2, y + 117, KINDN[d.kind], kc, 45); auto tx = wrap(*d.text ? d.text : "Does nothing. Just sits there.", FTXW); int ty = y + 132 + (54 - (int)tx.size() * 12 + 3) / 2; for (auto& l : tx) { text(x + 12, ty, l.c_str(), mixc(kc, 0xFFFFFF, 110), 20); ty += 12; }
}
static void badge(int x, int y, const std::string& s, u32 c) { int w = textW(s.c_str(), 2) + 10; panel(x - w / 2, y, w, 24, c); textC(x + 1, y + 3, s.c_str(), c, 110, 2); }
static void dash(float x0, float y0, float x1, float y1, u32 c) { float l = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)); int n = (int)(l / 4); for (int i = 0; i < n; i++) if ((i + (int)(now_ * 20)) % 3) rect((int)(x0 + (x1 - x0) * i / n), (int)(y0 + (y1 - y0) * i / n), 2, 2, c, 256, 150); }
static Spot& ease(int uid, float x, float y) { auto f = SPOT.find(uid); if (f == SPOT.end()) return SPOT[uid] = {x, y}; float k = 1 - expf(-gdt * 16); f->second.x += (x - f->second.x) * k; f->second.y += (y - f->second.y) * k; if (fabsf(f->second.x - x) < .6f) f->second.x = x; if (fabsf(f->second.y - y) < .6f) f->second.y = y; return f->second; }
static std::string goalText(const Goal& g) {
  if (g.what == G_CLEAR) { for (auto& k : PUZZLES[level].goals) if (k.what == G_KEEP) for (auto& t : PUZZLES[level].table) if (t.card == k.card && t.row < 2) return std::string("Clear their side, except ") + CARD[k.card].name; return "Clear their side of the table"; }
  if (g.what == G_KEEP) return std::string("Keep ") + CARD[g.card].name + " alive"; if (g.what == G_TOTAL) return "Your cards add up to " + std::to_string(g.k) + " or more"; return std::string(CARD[g.card].name) + " ends at exactly " + std::to_string(g.k);
}

// the rack itself, with the light in the long tube drifting from their end to yours; it races while a round plays out
static void rack(float dt) {
  static std::vector<u32> B; if (B.empty()) { const Pic& p = art("board"); const Pic& g = art("board_g"); B.assign(WW * HH, 0); if (p.px.size() == B.size() && g.px.size() == B.size()) for (int i = 0; i < WW * HH; i++) B[i] = (p.px[i] & 0xFFFFFF) | (g.px[i] >> 24) << 24; }
  memcpy(PX, B.data(), sizeof PX); clearText(); static float ph = 0; ph += dt * (busy() ? 7.f : 1.4f);
  for (int x = 18; x < 672; x++) { float w = .5f + .5f * sinf(x * .055f - ph); w *= w; for (int y = 199; y < 208; y++) { u32& p = PX[y * WW + x]; int g = p >> 24; if (g < 40) continue; p = mixc(p & 0xFFFFFF, 0xFFFFFF, (int)(w * 90)) | (u32)std::min(255, (int)(g * (.65f + w * .7f))) << 24; } }
}

static void frameDates(float dt) {
  gdt = dt; now_ += dt; anyHot = false; noClip(); const Puzzle& P = PUZZLES[level]; int key = IN_.key; rack(dt);
  // what is happening
  if (busy()) { stepT += dt; float len = SHOW[at].hurt.empty() ? SHOW[at].snd == 2 ? .5f : .3f : .7f; if (IN_.press || key) { IN_.press = false; key = 0; while (busy()) { if (++at < SHOW.size()) enter(); } } else if (stepT > len && ++at < SHOW.size()) enter(); if (!busy()) view = G.s; }
  if (!busy() && G.s.over && !judged) { judged = true; if (G.s.over > 0) { solved |= 1u << level; saveIt(); sMatch(); } else sBad(); }
  bool still = !busy() && !G.s.over; if (G.s.over && !busy()) bannerT += dt; int hs = sel >= 0 ? handAt(sel) : -1; if (hs < 0) drop();

  // the head of the rack: which date
  textC(74, 7, "AREA 69: DATES", LCD, 60); int goTo = -1; for (int i = 0; i < (int)PUZZLES.size(); i++) { int x = TABX + i * TABSTEP; bool hv = over(x, TABY, TABW, TABH), done = solved >> i & 1, me = i == level; if (hv) anyHot = true; skin(std::string(done ? "done_" : "tab_") + (me ? "down" : hv ? "hot" : done ? "on" : "off"), x, TABY); char t[8]; sprintf(t, "%d", i + 1); textC(x + TABW / 2, TABY + 4, t, me ? 0xFFFFFF : done ? KINDC[3] : hv ? LCD : 0x7C8A8A, me || done ? 80 : 0); if (hv && IN_.press) goTo = i; }

  // pointing: what would happen if the mouse was clicked now
  int hover = -1; Unit hu; bool ready = false; Move m; std::vector<int> pk; int ghostR = -1, ghostP = 0; const Unit su = hs >= 0 ? G.s.hand[hs] : Unit(); const Def* sd = hs >= 0 ? &CARD[su.def] : 0; int rowAt = -1; for (int r = 0; r < 4; r++) if (over(4, ROWY[r] - 2, 676, CH + 4)) rowAt = r;
  if (sd) { G.picks(su.def, pk); if (aiming || sd->kind != TALK) { m = put_; m.hand = hs; } else if (rowAt >= 2 && G.s.n[rowAt] < CAP) { m.hand = hs; m.row = rowAt; m.pos = std::max(0, std::min((int)G.s.n[rowAt], (IN_.x - GX + 3) / STEPX)); ready = true; } if (m.row >= 2) { ghostR = m.row; ghostP = m.pos; } }

  // the sockets
  static const char* RN[2] = {"DEEP", "SMALL"}; struct Seen { int uid, x, y; }; std::vector<Seen> seen;
  for (int r = 0; r < 4; r++) { bool drop_ = sd && sd->kind == TALK && !aiming && r >= 2 && G.s.n[r] < CAP, rowPick = sd && std::find(pk.begin(), pk.end(), 100 + r) != pk.end() && still; bool hv = (drop_ || rowPick) && rowAt == r; if (hv) anyHot = true; if (rowPick && hv) { m.pick = 100 + r; ready = true; }
    if (drop_ || rowPick) halo(GX - 3, ROWY[r] - 2, STEPX * CAP, CH + 4, hv ? rowPick ? BAD : HILITE : 0x8F7A3C, 7); u32 c = KINDC[r < 2 ? 3 : 0]; textC(32, ROWY[r] + 21, RN[r == 1 || r == 2 ? 1 : 0], c, 50); textC(32, ROWY[r] + 32, "TALK", c, 50); textC(32, ROWY[r] + 47, r < 2 ? "them" : "you", mixc(0, c, 170), 20); }
  int late = -1, lx = 0, ly = 0; u32 le = 0;
  for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) {
    const Unit& u = view.row[r][j]; int slot = j + (ghostR == r && j >= ghostP); Spot& p = ease(u.uid, (float)(GX + slot * STEPX), (float)ROWY[r]); int x = (int)p.x, y = (int)p.y; u32 edge = 0; bool can = still && std::find(pk.begin(), pk.end(), (int)u.uid) != pk.end() && (aiming || sd->kind != TALK), hv = over(x, y, CW, CH); if (hv) { hover = u.uid; hu = u; }
    if (can) { edge = 0xD8A93C; if (hv) { edge = BAD; m.pick = u.uid; ready = true; anyHot = true; } } if (busy() && SHOW[at].src == u.uid) edge = HILITE; card(u, x, y, r < 2, edge); if (edge && (hv || busy())) { late = u.uid; lx = x; ly = y; le = edge; } seen.push_back({u.uid, x, y});
  }
  if (late >= 0) halo(lx, ly, CW, CH, le);
  if (ghostR >= 0) { int x = GX + ghostP * STEPX, y = ROWY[ghostR]; card(su, x, y, false, HILITE, aiming ? 256 : 190); SPOT[su.uid] = {(float)x, (float)y}; seen.push_back({su.uid, x, y}); }

  // the hand
  bool ended = G.s.over && !busy(); textC(GX + 41, 384, "YOUR HAND", LCD, 50); if (!ended && !view.nh) textC(GX + STEPX * CAP / 2, HANDY + 42, "Nothing left to say.", SOFT, 40);
  int hot = -1; if (!ended) for (int i = 0; i < view.nh; i++) if (over(handX(i, view.nh), HANDY, CW, HANDH)) hot = i;
  if (!ended) for (int i = 0; i < view.nh; i++) { const Unit& u = view.hand[i]; if (u.uid == sel && ghostR >= 0) continue; bool me = u.uid == sel; Spot& p = ease(u.uid, (float)handX(i, view.nh), (float)(HANDY - (me ? 14 : hot == i && still && G.s.plays ? 5 : 0))); if (hot == i) { hover = u.uid; hu = u; if (still && G.s.plays) anyHot = true; } card(u, (int)p.x, (int)p.y, false, me ? HILITE : 0, 256, true, still && !G.s.plays ? 130 : 256); seen.push_back({u.uid, (int)p.x, (int)p.y}); }
  if (sd && sd->kind == TALK && !aiming && ghostR < 0 && dragging) card(su, IN_.x - CW / 2, IN_.y - 30, false, HILITE, 220, true);
  if (sd && (aiming || sd->kind != TALK) && still) { float x = ghostR >= 0 ? GX + ghostP * STEPX + CW / 2.f : SPOT[su.uid].x + CW / 2, y = ghostR >= 0 ? (float)ROWY[ghostR] : SPOT[su.uid].y; dash(x, y, (float)IN_.x, (float)IN_.y, ready ? BAD : HILITE); }

  // numbers flying off cards, or, before a click, what that click will do right away
  if (busy()) { for (auto& h : SHOW[at].hurt) for (auto& q : seen) if (q.uid == h.uid) badge(q.x + CW - 18, q.y - 4 - (int)(std::min(stepT, .2f) * 30), (h.by > 0 ? "+" : "") + std::to_string(h.by), h.by > 0 ? GOOD : BAD); }
  else if (ready && still) { bool full = pk.empty() || m.pick >= 0; if (full) { Rules t = G; t.log = 0; if (t.play(m)) for (auto& q : seen) { int was = -999, is = -999; for (int k = 0; k < G.s.nh; k++) if (G.s.hand[k].uid == q.uid) was = G.s.hand[k].str; if (Unit* a = G.find(q.uid)) was = a->str; if (Unit* b = t.find(q.uid)) is = b->str; if (sd->kind != TALK && q.uid == su.uid) continue; bool inHand = handAt(q.uid) >= 0 && q.uid != su.uid; if (inHand || was == -999) continue; if (is == -999) badge(q.x + CW - 34, q.y + CH - 22, "DIES", BAD); else if (is != was) badge(q.x + CW - 18, q.y + CH - 22, (is > was ? "+" : "") + std::to_string(is - was), is > was ? GOOD : BAD); } } }

  // the screen: who it is, the goal and the round, and under that the card being looked at, or what has happened
  const int X0 = INFO.x + 5, TW = INFO.w - 12; int y = INFO.y + 5; text(X0, y, P.who, LCD, 90, 2); y += 23; text(X0, y, P.title, SOFT, 30); y += 16;
  { char t[64]; sprintf(t, "GOAL, by the end of round %d", P.rounds); text(X0, y, t, SOFT, 30); } y += 14; Rules now = G; now.s = view; for (auto& g : P.goals) { bool ok = now.goalMet(g); rect(X0 + 1, y + 1, 7, 7, ok ? GOOD : 0x0A2A30, 256, ok ? 170 : 0); frame(X0, y, 9, 9, ok ? GOOD : SOFT, 256, 40); std::string t = goalText(g); if (g.what == G_TOTAL) t += " (" + std::to_string(now.total()) + ")"; text(X0 + 14, y, t.c_str(), ok ? GOOD : LCD, 60); y += 14; } y += 4;
  { char t[80]; sprintf(t, "ROUND %d OF %d", view.round, P.rounds); int x = text(X0, y, t, LCD, 60) + 8; for (int i = 0; i < P.rounds; i++) { bool lit = i < view.round; rect(x + i * 10, y, 7, 9, lit ? HILITE : 0x12363C, 256, lit ? 110 : 0); } sprintf(t, "cards to play: %d", view.plays); text(X0 + TW - textW(t), y, t, view.plays ? HILITE : SOFT, view.plays ? 80 : 20); } y += 14; rect(X0, y, TW, 1, SOFT, 150, 30); y += 7;
  if (hover >= 0 || sd) {
    if (sd) { hover = su.uid; hu = su; } const Def& d = CARD[hu.def]; bool th = false; int hr = -1; for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) if (view.row[r][j].uid == hover) { hr = r; th = r < 2; }
    bigCard(hu, X0 - 2, y, th); std::vector<std::string> ex; int nx = X0 + FW + 7, nw = INFO.x + INFO.w - 4 - nx, ny = y + 3;
    if (sd) { ex.push_back(pk.empty() && sd->kind != TALK ? "There is nothing to use it on." : sd->kind == TALK && !aiming ? "Put it in one of your rows. The place in the row can matter." : !pk.empty() && pk[0] >= 100 ? "Pick a row, theirs or yours." : "Pick a card. The numbers show what happens right away."); ex.push_back("Right click puts it back."); }
    else { for (auto& a : d.a) { if (a.num == INROW) ex.push_back(hr >= 0 ? "Counts itself." : "Counts itself: " + std::to_string(view.n[2] + 1) + " in small talk, " + std::to_string(view.n[3] + 1) + " in deep talk."); if (a.num == GONE) ex.push_back("Died so far: " + std::to_string(view.gone) + ". It hits for " + std::to_string(hu.str + view.gone) + " now."); if (a.who == FACING) ex.push_back("Small talk is opposite small talk, deep opposite deep."); if (a.who == TOPFOE) ex.push_back("On a tie: the first from the top left."); if (a.when == END || a.when == START) ex.push_back("Rounds go top row first, left to right."); }
      if (d.a[0].act == MOVE || d.a[0].act == REPLAY || d.a[0].num == PICKED) ex.push_back("Its own number does nothing."); if (d.wall) ex.push_back("Damage that isn't aimed still gets through."); }
    for (auto& e : ex) { for (auto& l : wrap(e, nw)) { text(nx, ny, l.c_str(), LCD, 30); ny += 13; } ny += 7; } if (ny > INFO.y + INFO.h) tooLong = true;
  } else if (LOG.empty()) { for (auto& l : wrap(P.brief, TW)) { text(X0, y, l.c_str(), LCD, 40); y += 14; } y += 8; for (auto& l : wrap("Play a card, then end the round. Talking points stay on the table, arguments and jokes are used up. A card at 0 dies. Hover anything to read it.", TW)) { text(X0, y, l.c_str(), SOFT, 30); y += 13; } }
  else { std::vector<std::pair<std::string, u32>> L; for (size_t i = LOG.size() > 24 ? LOG.size() - 24 : 0; i < LOG.size(); i++) { bool rd = LOG[i].compare(0, 5, "Round") == 0 && LOG[i].size() < 11; for (auto& l : wrap(LOG[i], TW)) L.push_back({l, rd ? HILITE : LCD}); } int room = (INFO.y + INFO.h - 4 - y) / 13; for (size_t i = (int)L.size() > room ? L.size() - room : 0; i < L.size(); i++) { text(X0, y, L[i].first.c_str(), i + 1 < L.size() && L[i].second == LCD ? 0x74BCC4 : L[i].second, 40); y += 13; } }

  // the draw pile and the keys
  int left = (int)P.pile.size() - view.pile; for (int k = std::min(left, 3) - 1; k >= 0; k--) { shade("pile", PILEX + k * 2 + 2, PILEY + k * 2 + 2, 120); skin("pile", PILEX + k * 2, PILEY + k * 2); }
  if (left) { char t[8]; sprintf(t, "%d", left); int cx = PILEX + BW / 2 + 1, cy = PILEY + 38; for (int a = -2; a <= 2; a++) for (int b = -2; b <= 2; b++) textC(cx + a, cy + b, t, 0x02161C, 0, 2); textC(cx, cy, t, 0xFFFFFF, 120, 2); } else textC(PILEX + BW / 2, PILEY + BH / 2 - 6, "EMPTY", SOFT, 40);
  if (left && over(PILEX, PILEY, BW + 4, BH + 4)) { int h = 24 + left * 15, ty = PILEY - 10 - h; panel(INFO.x, ty, INFO.w, h, SOFT); char t[48]; sprintf(t, P.draw ? "Next, %d a round:" : "These are never drawn:", P.draw); text(INFO.x + 8, ty + 7, t, SOFT, 30); for (int i = 0; i < left; i++) { const Put& c = P.pile[view.pile + i]; std::string s = std::to_string(c.str) + "  " + CARD[c.card].name; text(INFO.x + 8, ty + 21 + i * 15, s.c_str(), KINDC[CARD[c.card].kind], 50); } }
  bool bEnd = button("end", B_ENDR, "END ROUND", KINDC[2], still, still && !G.s.plays) || (still && key == VK_SPACE), bUndo = button("undo", B_UNDO, "UNDO", KINDC[0], !UNDO.empty()) || key == 'Z', bAgain = button("undo", B_AGAIN, "RESTART", KINDC[0]) || key == 'R', bHint = button("stuck", B_STUCK, "STUCK?", KINDC[3], still) || (still && key == 'H');
  if (!hintS.empty()) textC(HINT.x + HINT.w / 2, HINT.y + 4, hintS.c_str(), hintS[0] == 'W' ? GOOD : hintS[0] == 'L' ? BAD : HILITE, 90); else textC(HINT.x + HINT.w / 2, HINT.y + 4, KEYS, SOFT, 30);

  if (ended) { bool w = G.s.over > 0; u32 c = w ? GOOD : BAD; const Box& E = ENDBOX; int cx = E.x + E.w / 2; shade("banner", E.x + 3, E.y + 5, 120); skin("banner", E.x, E.y); textC(cx, E.y + 17, w ? "THAT WENT WELL" : "THAT WAS AWKWARD", c, 130, 3); textC(cx, E.y + 54, w ? (std::string(P.who) + " would like to see you again.").c_str() : "Look at what happened, take it back, or start over.", LCD, 50);
    if (w) { if (level + 1 < (int)PUZZLES.size()) { if (button("stuck", {cx - 83, E.y + 73, 166, 24}, "NEXT DATE", KINDC[3]) || (bannerT > .5f && key == VK_RETURN)) goTo = level + 1; } else textC(cx, E.y + 78, "That was the last one for now.", SOFT, 40); } else { if (button("stuck", {cx - 176, E.y + 73, 166, 24}, "UNDO", KINDC[3])) bUndo = true; if (button("stuck", {cx + 10, E.y + 73, 166, 24}, "RESTART", KINDC[3])) bAgain = true; } }

  // the mouse: click or drag a card, click a slot, click a target
  if (still && IN_.press && goTo < 0) {
    if (!sd || (hot >= 0 && ghostR < 0 && !ready)) { if (hot >= 0 && G.s.plays && G.s.hand[hot].uid != sel) { drop(); sel = G.s.hand[hot].uid; dragging = true; dragY = IN_.y; sClick(); } else if (hot >= 0 && G.s.plays) { dragging = true; } else if (hot >= 0) hintS = "No plays left. End the round."; }
    else if (ready) { if (pk.empty() || m.pick >= 0) commit(m); else { put_ = m; aiming = true; sClick(); } }
    else if (aiming && rowAt >= 0) sNotch();
  } else if (still && IN_.rel && dragging) { dragging = false; if (ready && sel >= 0) { if (pk.empty() || m.pick >= 0) commit(m); else if (!aiming) { put_ = m; aiming = true; sClick(); } } }
  if (key == VK_ESCAPE) { drop(); } if (goTo >= 0) start(goTo); else if (bAgain) { start(level); sSend(); } else if (bUndo) undo(); else if (bEnd && still) commit(Move()); else if (bHint) hint();
  IN_.press = IN_.rel = false; IN_.key = 0;
}

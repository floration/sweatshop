// The sheet of paper the date is played on: rows, hand, pile, buttons. Plain on purpose, the real look comes later.
#pragma once
static const u32 PAPER = 0xF5F3EE, INK = 0x24262C, SOFT = 0x8A8880, FAINT = 0xD6D2C8, THEIRS = 0xE6E1D6, WHITE = 0xFFFFFF, BAD = 0xC03A2B, GOOD = 0x2E8B4A, HILITE = 0xF2C230;
static const u32 KINDC[3] = {0x3E5C8A, 0xA8402F, 0x9A7412}; static const char* KINDN[3] = {"TALKING POINT", "ARGUMENT", "JOKE"};
static struct { int x = -1, y = -1; bool down = false, press = false, rel = false; int key = 0; } IN_;
static float now_ = 0, gdt = 0; static bool anyHot = false; static u32 solved = 0; static int level = 0;
static const int CW = 116, CH = 80, GX = 66, STEPX = 122, HANDY = 420, PX0 = 692, PW = 256; static const int ROWY[4] = {28, 112, 204, 288};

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
  Solver v; v.limit = 600000; Move m; if (v.next(G, m)) { if (m.hand < 0) hintS = "Still winnable. End the round."; else hintS = std::string("Still winnable. Play ") + CARD[G.s.hand[m.hand].def].name + " now."; } else hintS = v.gaveUp ? "Too many possibilities from here to say." : "This can't be won any more. Undo, or restart.";
}
static int handX(int i, int n) { int gap = n > 5 ? (610 - CW) / (n - 1) : STEPX; return GX + i * gap; }
static int handAt(int uid) { for (int i = 0; i < G.s.nh; i++) if (G.s.hand[i].uid == uid) return i; return -1; }

static bool button(int x, int y, int w, int h, const char* s, bool on = true, bool big = false) {
  bool hv = on && over(x, y, w, h); if (hv) anyHot = true; rect(x, y, w, h, hv ? INK : big && on ? 0x3A3D46 : PAPER); frame(x, y, w, h, on ? INK : FAINT); textC(x + w / 2, y + (h - 9) / 2, s, !on ? FAINT : hv || big ? PAPER : INK); if (hv && IN_.press) { sClick(); IN_.press = false; return true; } return false;
}
static void card(const Unit& u, int x, int y, bool theirs, u32 edge = 0, int fade = 256, bool inHand = false) {
  const Def& d = CARD[u.def]; int h = inHand ? CH + 14 : CH; rect(x + 2, y + 2, CW, h, FAINT, fade); rect(x, y, CW, h, theirs ? THEIRS : WHITE, fade); u32 kc = d.kind == TALK && theirs ? 0x5A5650 : KINDC[d.kind];
  rect(x, y, 30, 25, u.str <= 0 ? BAD : kc, fade); std::string n = std::to_string(u.str); textC(x + 16, y + 4, n.c_str(), WHITE, 0, 2, fade); auto nm = wrap(d.name, CW - 36); int ny = y + (nm.size() > 1 ? 2 : 8); for (auto& l : nm) { text(x + 34, ny, l.c_str(), INK, 0, 1, fade); ny += 11; }
  rect(x, y + 25, CW, 1, kc, fade); int ty = y + 29; for (auto& l : wrap(d.text, CW - 8)) { text(x + 5, ty, l.c_str(), 0x3C3E46, 0, 1, fade); ty += 12; } if (inHand) { rect(x, y + h - 14, CW, 14, kc, fade / 6); textC(x + CW / 2, y + h - 11, KINDN[d.kind], kc, 0, 1, fade); }
  frame(x, y, CW, h, edge ? edge : kc, fade); if (edge) frame(x - 1, y - 1, CW + 2, h + 2, edge, fade);
}
static void badge(int x, int y, const std::string& s, u32 c) { int w = textW(s.c_str(), 2) + 8; rect(x - w / 2, y, w, 23, c); frame(x - w / 2, y, w, 23, WHITE); textC(x + 1, y + 3, s.c_str(), WHITE, 0, 2); }
static void dash(float x0, float y0, float x1, float y1, u32 c) { float l = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)); int n = (int)(l / 4); for (int i = 0; i < n; i++) if ((i + (int)(now_ * 20)) % 3) for (int k = 0; k < 4; k++) rect((int)(x0 + (x1 - x0) * i / n), (int)(y0 + (y1 - y0) * i / n), 2, 2, c); }
static Spot& ease(int uid, float x, float y) { auto f = SPOT.find(uid); if (f == SPOT.end()) return SPOT[uid] = {x, y}; float k = 1 - expf(-gdt * 16); f->second.x += (x - f->second.x) * k; f->second.y += (y - f->second.y) * k; if (fabsf(f->second.x - x) < .6f) f->second.x = x; if (fabsf(f->second.y - y) < .6f) f->second.y = y; return f->second; }
static std::string goalText(const Goal& g) {
  if (g.what == G_CLEAR) { for (auto& k : PUZZLES[level].goals) if (k.what == G_KEEP) for (auto& t : PUZZLES[level].table) if (t.card == k.card && t.row < 2) return std::string("Clear their side, except ") + CARD[k.card].name; return "Clear their side of the table"; }
  if (g.what == G_KEEP) return std::string("Keep ") + CARD[g.card].name + " alive"; if (g.what == G_TOTAL) return "Your cards add up to " + std::to_string(g.k) + " or more"; return std::string(CARD[g.card].name) + " ends at exactly " + std::to_string(g.k);
}

static void frameDates(float dt) {
  gdt = dt; now_ += dt; anyHot = false; noClip(); for (int i = 0; i < WW * HH; i++) PX[i] = PAPER; const Puzzle& P = PUZZLES[level]; int key = IN_.key;
  // what is happening
  if (busy()) { stepT += dt; float len = SHOW[at].hurt.empty() ? SHOW[at].snd == 2 ? .5f : .3f : .7f; if (IN_.press || key) { IN_.press = false; key = 0; while (busy()) { if (++at < SHOW.size()) enter(); } } else if (stepT > len && ++at < SHOW.size()) enter(); if (!busy()) view = G.s; }
  if (!busy() && G.s.over && !judged) { judged = true; if (G.s.over > 0) { solved |= 1u << level; saveIt(); sMatch(); } else sBad(); }
  bool still = !busy() && !G.s.over; if (G.s.over && !busy()) bannerT += dt; int hs = sel >= 0 ? handAt(sel) : -1; if (hs < 0) drop();

  // the top line: which date
  text(12, 8, "AREA 69", INK); text(66, 8, "DATES", SOFT); int goTo = -1; for (int i = 0; i < (int)PUZZLES.size(); i++) { int x = 116 + i * 24; bool hv = over(x, 3, 20, 18), done = solved >> i & 1; if (hv) anyHot = true; rect(x, 3, 20, 18, i == level ? INK : done ? 0xBFD9C4 : PAPER); frame(x, 3, 20, 18, hv ? INK : SOFT); char t[8]; sprintf(t, "%d", i + 1); textC(x + 10, 8, t, i == level ? PAPER : INK); if (hv && IN_.press) goTo = i; }
  rect(0, 24, WW, 1, FAINT);

  // pointing: what would happen if the mouse was clicked now
  int hover = -1; Unit hu; bool ready = false; Move m; std::vector<int> pk; int ghostR = -1, ghostP = 0; const Unit su = hs >= 0 ? G.s.hand[hs] : Unit(); const Def* sd = hs >= 0 ? &CARD[su.def] : 0; int rowAt = -1; for (int r = 0; r < 4; r++) if (over(4, ROWY[r] - 2, 676, CH + 4)) rowAt = r;
  if (sd) { G.picks(su.def, pk); if (aiming || sd->kind != TALK) { m = put_; m.hand = hs; } else if (rowAt >= 2 && G.s.n[rowAt] < CAP) { m.hand = hs; m.row = rowAt; m.pos = std::max(0, std::min((int)G.s.n[rowAt], (IN_.x - GX + 3) / STEPX)); ready = true; } if (m.row >= 2) { ghostR = m.row; ghostP = m.pos; } }

  // the table
  static const char* RN[2] = {"DEEP", "SMALL"}; struct Seen { int uid, x, y; }; std::vector<Seen> seen;
  for (int r = 0; r < 4; r++) { bool drop_ = sd && sd->kind == TALK && !aiming && r >= 2 && G.s.n[r] < CAP, rowPick = sd && std::find(pk.begin(), pk.end(), 100 + r) != pk.end() && still; bool hv = (drop_ || rowPick) && rowAt == r; if (hv) anyHot = true; if (rowPick && hv) { m.pick = 100 + r; ready = true; }
    for (int i = 0; i < CAP; i++) { int x = GX + i * STEPX; frame(x, ROWY[r], CW, CH, 0xE4E0D6); } if (drop_ || rowPick) frame(GX - 4, ROWY[r] - 3, STEPX * CAP + 2, CH + 6, hv ? HILITE : 0xDCC98A); textC(33, ROWY[r] + 24, RN[r == 1 || r == 2 ? 1 : 0], INK); textC(33, ROWY[r] + 36, "TALK", INK); textC(33, ROWY[r] + 52, r < 2 ? "theirs" : "yours", SOFT); }
  rect(8, 198, 664, 1, SOFT);
  for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) {
    const Unit& u = view.row[r][j]; int slot = j + (ghostR == r && j >= ghostP); Spot& p = ease(u.uid, (float)(GX + slot * STEPX), (float)ROWY[r]); int x = (int)p.x, y = (int)p.y; u32 edge = 0; bool can = still && std::find(pk.begin(), pk.end(), (int)u.uid) != pk.end() && (aiming || sd->kind != TALK), hv = over(x, y, CW, CH); if (hv) { hover = u.uid; hu = u; }
    if (can) { edge = 0xDCAF30; if (hv) { edge = BAD; m.pick = u.uid; ready = true; anyHot = true; } } if (busy() && SHOW[at].src == u.uid) edge = HILITE; card(u, x, y, r < 2, edge); seen.push_back({u.uid, x, y});
  }
  if (ghostR >= 0) { int x = GX + ghostP * STEPX, y = ROWY[ghostR]; card(su, x, y, false, HILITE, aiming ? 256 : 170); SPOT[su.uid] = {(float)x, (float)y}; seen.push_back({su.uid, x, y}); }

  // the hand
  bool ended = G.s.over && !busy(); if (!ended) { text(GX, HANDY - 14 - (HANDY - 392) + 4, "YOUR HAND", SOFT); if (!view.nh) text(GX, HANDY + 34, "Nothing left to say.", SOFT); }
  int hot = -1; if (!ended) for (int i = 0; i < view.nh; i++) { int x = handX(i, view.nh), y = HANDY - 22; if (over(x, y, CW, CH + 14)) hot = i; }
  if (!ended) for (int i = 0; i < view.nh; i++) { const Unit& u = view.hand[i]; if (u.uid == sel && ghostR >= 0) continue; bool me = u.uid == sel; Spot& p = ease(u.uid, (float)handX(i, view.nh), (float)(HANDY - 22 - (me ? 14 : hot == i && still && G.s.plays ? 5 : 0))); if (hot == i) { hover = u.uid; hu = u; if (still && G.s.plays) anyHot = true; } card(u, (int)p.x, (int)p.y, false, me ? HILITE : 0, still && !G.s.plays ? 120 : 256, true); seen.push_back({u.uid, (int)p.x, (int)p.y}); }
  if (sd && sd->kind == TALK && !aiming && ghostR < 0 && dragging) card(su, IN_.x - CW / 2, IN_.y - 30, false, HILITE, 200, true);
  if (sd && (aiming || sd->kind != TALK) && still) { float x = ghostR >= 0 ? GX + ghostP * STEPX + CW / 2.f : SPOT[su.uid].x + CW / 2, y = ghostR >= 0 ? (float)ROWY[ghostR] : SPOT[su.uid].y; dash(x, y, (float)IN_.x, (float)IN_.y, ready ? BAD : INK); }

  // numbers flying off cards, or, before a click, what that click will do right away
  if (busy()) { for (auto& h : SHOW[at].hurt) for (auto& q : seen) if (q.uid == h.uid) badge(q.x + CW - 18, q.y - 4 - (int)(std::min(stepT, .2f) * 30), (h.by > 0 ? "+" : "") + std::to_string(h.by), h.by > 0 ? GOOD : BAD); }
  else if (ready && still) { bool full = pk.empty() || m.pick >= 0; if (full) { Rules t = G; t.log = 0; if (t.play(m)) for (auto& q : seen) { int was = -999, is = -999; for (int k = 0; k < G.s.nh; k++) if (G.s.hand[k].uid == q.uid) was = G.s.hand[k].str; if (Unit* a = G.find(q.uid)) was = a->str; if (Unit* b = t.find(q.uid)) is = b->str; if (sd->kind != TALK && q.uid == su.uid) continue; bool inHand = handAt(q.uid) >= 0 && q.uid != su.uid; if (inHand || was == -999) continue; if (is == -999) badge(q.x + CW - 34, q.y + CH - 22, "dies", BAD); else if (is != was) badge(q.x + CW - 18, q.y + CH - 22, (is > was ? "+" : "") + std::to_string(is - was), is > was ? GOOD : BAD); } } }

  // the right side
  int y = 32; rect(682, 24, 1, HH, FAINT); text(PX0, y, P.who, INK, 0, 2); y += 24; text(PX0, y, P.title, SOFT); y += 15; for (auto& l : wrap(P.brief, PW)) { text(PX0, y, l.c_str(), INK); y += 13; } y += 7;
  int gh = 20 + (int)P.goals.size() * 14; rect(PX0, y, PW, gh, WHITE); frame(PX0, y, PW, gh, INK); { char t[64]; sprintf(t, "GOAL, by the end of round %d", P.rounds); text(PX0 + 7, y + 5, t, SOFT); } int gy = y + 18; Rules now = G; now.s = view; for (auto& g : P.goals) { bool ok = now.goalMet(g); rect(PX0 + 7, gy + 1, 8, 8, ok ? GOOD : PAPER); frame(PX0 + 7, gy + 1, 8, 8, ok ? GOOD : SOFT); std::string t = goalText(g); if (g.what == G_TOTAL) t += " (" + std::to_string(now.total()) + ")"; text(PX0 + 20, gy, t.c_str(), INK); gy += 14; } y += gh + 8;
  { char t[80]; sprintf(t, "ROUND %d OF %d", view.round, P.rounds); int x = text(PX0, y, t, INK) + 8; for (int i = 0; i < P.rounds; i++) { rect(x + i * 13, y, 10, 9, i < view.round ? INK : PAPER); frame(x + i * 13, y, 10, 9, INK); } sprintf(t, "cards to play: %d", view.plays); text(PX0 + PW - textW(t), y, t, view.plays ? INK : SOFT); } y += 17; rect(PX0, y, PW, 1, FAINT); y += 8;
  if (hover >= 0 && !sd) {
    const Def& d = CARD[hu.def]; bool th = false; int hr = -1; for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) if (view.row[r][j].uid == hover) { hr = r; th = r < 2; } u32 kc = th ? 0x5A5650 : KINDC[d.kind]; std::string n = std::to_string(hu.str); int w = std::max(30, textW(n.c_str(), 2) + 10); rect(PX0, y, w, 25, kc); textC(PX0 + w / 2 + 1, y + 4, n.c_str(), WHITE, 0, 2); text(PX0 + w + 8, y + 1, d.name, INK); text(PX0 + w + 8, y + 14, th ? "THEIR TALKING POINT" : KINDN[d.kind], kc); y += 34;
    for (auto& l : wrap(*d.text ? d.text : "Does nothing. Just sits there.", PW)) { text(PX0, y, l.c_str(), INK); y += 14; } y += 6; std::vector<std::string> ex; for (auto& a : d.a) { if (a.num == INROW) ex.push_back(hr >= 0 ? "Counts itself." : "Counts itself. In small talk that is " + std::to_string(view.n[2] + 1) + " now, in deep talk " + std::to_string(view.n[3] + 1) + "."); if (a.num == GONE) ex.push_back("Died so far: " + std::to_string(view.gone) + ". It would hit for " + std::to_string(hu.str + view.gone) + " now."); if (a.who == FACING) ex.push_back("Small talk is opposite small talk, deep talk is opposite deep talk."); if (a.who == TOPFOE) ex.push_back("On a tie: the first one, reading from the top left."); if (a.when == END || a.when == START) { ex.push_back("Rounds are read like a page: top row first, left to right."); } } if (d.a[0].act == MOVE || d.a[0].act == REPLAY || d.a[0].num == PICKED) ex.push_back("Its own number does nothing."); if (d.wall) ex.push_back("Damage that isn't aimed still gets through.");
    for (auto& e : ex) { for (auto& l : wrap(e, PW)) { text(PX0, y, l.c_str(), SOFT); y += 13; } y += 3; }
  } else if (sd) { const char* t = sd->kind == TALK && !aiming ? "Put it in one of your rows. Where in the row can matter." : "Pick a card. The numbers show what happens right away, not what the end of the round does."; if (sd->kind != TALK && !pk.empty() && pk[0] >= 100) t = "Pick a row, theirs or yours."; if (pk.empty() && sd->kind != TALK) t = "There is nothing it could be used on."; for (auto& l : wrap(t, PW)) { text(PX0, y, l.c_str(), INK); y += 14; } text(PX0, y + 4, "Right click puts it back.", SOFT); }
  else { std::vector<std::pair<std::string, u32>> L; for (size_t i = LOG.size() > 24 ? LOG.size() - 24 : 0; i < LOG.size(); i++) { bool rd = LOG[i].compare(0, 5, "Round") == 0 && LOG[i].size() < 11; for (auto& l : wrap(LOG[i], PW)) L.push_back({l, rd ? SOFT : INK}); } int room = (380 - y) / 13; for (size_t i = (int)L.size() > room ? L.size() - room : 0; i < L.size(); i++) { text(PX0, y, L[i].first.c_str(), L[i].second); y += 13; }
    if (L.empty()) for (auto& l : wrap("Play a card, then end the round. Talking points stay on the table, arguments and jokes are used up. A card at 0 dies. Hover anything to read it.", PW)) { text(PX0, y, l.c_str(), SOFT); y += 13; } }

  // the draw pile and the buttons
  int left = (int)P.pile.size() - view.pile, by = 392; text(PX0, by, "DRAW PILE", SOFT); for (int k = std::min(left, 3) - 1; k >= 0; k--) { rect(PX0 + k * 3, by + 14 + k * 3, 74, 60, WHITE); frame(PX0 + k * 3, by + 14 + k * 3, 74, 60, INK); } if (!left) frame(PX0, by + 14, 74, 60, FAINT); { char t[24]; sprintf(t, "%d", left); textC(PX0 + 38, by + 28, t, left ? INK : FAINT, 0, 2); sprintf(t, P.draw ? "%d a round" : "no draws", P.draw); textC(PX0 + 38, by + 54, t, SOFT); }
  if (left && over(PX0, by + 14, 84, 68)) { int h = 22 + left * 15; int ty = by + 8 - h; rect(PX0, ty, PW, h, WHITE); frame(PX0, ty, PW, h, INK); text(PX0 + 7, ty + 6, "Next, in this order:", SOFT); for (int i = 0; i < left; i++) { const Put& c = P.pile[view.pile + i]; std::string s = std::to_string(c.str) + "  " + CARD[c.card].name; text(PX0 + 7, ty + 20 + i * 15, s.c_str(), KINDC[CARD[c.card].kind]); } }
  int bx = PX0 + 96, bw = PW - 96; bool bEnd = button(bx, by, bw, 34, "END ROUND", still, still && !G.s.plays) || (still && key == VK_SPACE), bUndo = button(bx, by + 40, bw / 2 - 3, 22, "UNDO", !UNDO.empty()) || key == 'Z', bAgain = button(bx + bw / 2 + 3, by + 40, bw / 2 - 3, 22, "RESTART") || key == 'R', bHint = button(bx, by + 68, bw, 22, "STUCK?", still) || (still && key == 'H');
  if (!hintS.empty()) { int hy = by + 100; for (auto& l : wrap(hintS, PW)) { text(PX0, hy, l.c_str(), hintS[0] == 'T' ? BAD : GOOD); hy += 13; } } else text(PX0, 524, "Space ends the round, Z undoes, R restarts", SOFT);

  if (ended) { bool w = G.s.over > 0; int bh = 112, x = GX, y0 = 396; rect(x, y0, STEPX * CAP - 6, bh, WHITE); frame(x, y0, STEPX * CAP - 6, bh, w ? GOOD : BAD); textC(x + 302, y0 + 16, w ? "THAT WENT WELL" : "THAT WAS AWKWARD", w ? GOOD : BAD, 0, 3); textC(x + 302, y0 + 52, w ? (std::string(P.who) + " would like to see you again.").c_str() : "Look at what happened, take it back, or start over.", INK);
    if (w) { if (level + 1 < (int)PUZZLES.size()) { if (button(x + 212, y0 + 74, 180, 26, "NEXT DATE", true, true) || (bannerT > .5f && key == VK_RETURN)) goTo = level + 1; } else textC(x + 302, y0 + 80, "That was the last one for now.", SOFT); } else { if (button(x + 152, y0 + 74, 140, 26, "UNDO", true, true)) bUndo = true; if (button(x + 312, y0 + 74, 140, 26, "RESTART")) bAgain = true; } }

  // the mouse: click or drag a card, click a slot, click a target
  if (still && IN_.press && goTo < 0) {
    if (!sd || (hot >= 0 && ghostR < 0 && !ready)) { if (hot >= 0 && G.s.plays && G.s.hand[hot].uid != sel) { drop(); sel = G.s.hand[hot].uid; dragging = true; dragY = IN_.y; sClick(); } else if (hot >= 0 && G.s.plays) { dragging = true; } else if (hot >= 0) hintS = "No plays left. End the round."; }
    else if (ready) { if (pk.empty() || m.pick >= 0) commit(m); else { put_ = m; aiming = true; sClick(); } }
    else if (aiming && rowAt >= 0) sNotch();
  } else if (still && IN_.rel && dragging) { dragging = false; if (ready && sel >= 0) { if (pk.empty() || m.pick >= 0) commit(m); else if (!aiming) { put_ = m; aiming = true; sClick(); } } }
  if (key == VK_ESCAPE) { drop(); } if (goTo >= 0) start(goTo); else if (bAgain) { start(level); sSend(); } else if (bUndo) undo(); else if (bEnd && still) commit(Move()); else if (bHint) hint();
  IN_.press = IN_.rel = false; IN_.key = 0;
}

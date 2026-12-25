// The table a date is played on: rows that stay centered and slide open, the hand, the pile, the bell, and what a card says when
// you point at it. The room, the cards and every place on the table come from tools/table.py, the drawing of them from felt.h.
#pragma once
static const u32 CREAM = 0xF2E4C8, SOFT = 0xC8B49C, BAD = 0xFF7050, GOOD = 0xB4EC64, HILITE = 0xFFC850;
static const u32 KINDC[4] = {0x5CC4CC, 0xF07858, 0xF0B848, 0xB890C8};      // 3 = one of theirs
static const char* KINDN[3] = {"Talking point", "Argument", "Joke"}; static const char* TOPICN[5] = {"", "Sweet", "Heated", "Personal", "Dull"}; static const u32 TOPICC[5] = {0, 0xFFA0B8, 0xFF9058, 0xC8A8FF, 0xB8C4CC}; static const char* KEYS = "Space: end round, Z: undo, R: restart"; static bool haveArt = false;
static const float HANDW = 172; static const int HANDTOP = 893, TIPW = 408;
static struct { int x = -1, y = -1; bool down = false, press = false, rel = false; int key = 0, wheel = 0; } IN_;
static float now_ = 0, gdt = 0; static bool tooLong = false; static bool anyHot = false; static int level = 0, page = 0;      // page = which eighteen of them the beads show
static u8 won_[NBE]; static bool solved(int i) { return won_[i / 3] >> i % 3 & 1; }      // one bit for each of the three dates
// how attracted everybody is to you, in percent, and what that means for the date. The app starts people at about 20, so this does too
static int att[NBE]; static const int MARK[4] = {20, 50, 80, 100};      // a hard date won lifts them to 50, the next to 80, the easy one to 100
static int tierFor(int a) { return a >= MARK[2] ? 2 : a >= MARK[1] ? 1 : 0; }
static int hearts(int a) { return a >= MARK[3] ? 3 : tierFor(a); }

static Rules G; static std::vector<State> UNDO; static std::vector<Step> SHOW; static size_t at = 0; static float stepT = 0; static State view; static std::string said; static float saidT = 0;
static int sel = -1, hot = -1; static Move put_; static bool aiming = false, dragging = false; static bool peek = false; static std::string hintS; static float bannerT = 0; static bool judged = false;      // peek = the draw pile is spread out, sel = uid of the card being played, hot = uid of the card in the hand under the mouse
struct Spot { Quad q = {}; float z = 0; Unit u; bool theirs = false; int seen = 0; }; static std::map<int, Spot> SPOT; static int frameNo = 0;
struct Ghost { Spot s; float t; }; static std::vector<Ghost> GHOSTS;

static bool over(const Box& b, int m = 0) { return IN_.x >= b.x - m && IN_.y >= b.y - m && IN_.x < b.x + b.w + m && IN_.y < b.y + b.h + m; }
static bool busy() { return at < SHOW.size(); }
static Box pageBox(int k) { const int n = (NBE + NBEAD - 1) / NBEAD, x = (B_BEAD[0].x + B_BEAD[5].x + B_BEAD[5].w) / 2; return {x - n * 17 + k * 34, B_BEAD[0].y - 34, 34, 32}; }      // the little balls over the beads
static void savePath(char* p) { GetModuleFileNameA(0, p, MAX_PATH); char* s = strrchr(p, '\\'); strcpy(s ? s + 1 : p, "area69_dates.sav"); }
static void saveIt() { if (g_quiet) return; char p[MAX_PATH + 32]; savePath(p); if (FILE* f = fopen(p, "wb")) { u32 v[2] = {0x33443938, NBE}; fwrite(v, 4, 2, f); fwrite(&level, 4, 1, f); fwrite(att, 4, NBE, f); fwrite(won_, 1, NBE, f); fclose(f); } }
static void loadIt() {
  for (int& a : att) a = MARK[0]; char p[MAX_PATH + 32]; savePath(p); FILE* f = g_quiet ? 0 : fopen(p, "rb"); if (!f) return; u32 v = 0; unsigned long long s = 0; int l = 0; u32 n = 18; std::vector<int> a(NBE, MARK[0]); std::vector<u8> w(NBE); bool ok = fread(&v, 4, 1, f) == 1 && (v >= 0x33443936 && v <= 0x33443938);      // the older kind of file knew eighteen beings
  if (v != 0x33443936) ok = ok && fread(&n, 4, 1, f) == 1 && n <= NBE && fread(&l, 4, 1, f) == 1 && fread(a.data(), 4, n, f) == n && fread(w.data(), 1, n, f) == n; else { ok = ok && fread(&s, 8, 1, f) == 1 && fread(&l, 4, 1, f) == 1 && fread(a.data(), 4, n, f) == n; for (u32 i = 0; i < n; i++) w[i] = (u8)(s >> i * 3 & 7); } fclose(f);
  if (!ok) return; if (v != 0x33443938) for (int i = 0; i < NBE; i++) { a[i] = std::min(a[i], MARK[1]); w[i] &= 1; }      // from before the medium and easy dates were made anew: those are still to be won
  if (l >= 0 && l < (int)PUZZLES.size()) level = l; for (int i = 0; i < NBE; i++) { att[i] = std::max(0, std::min(100, a[i])); won_[i] = w[i] & 7; }
}
static void drop() { sel = -1; peek = false; aiming = dragging = false; put_ = Move(); }
static void say(const std::string& s) { said = s; saidT = 0; }
static void start(int l) { level = l; page = l / 3 / NBEAD; G.log = 0; G.begin(PUZZLES[l]); view = G.s; UNDO.clear(); SHOW.clear(); at = 0; SPOT.clear(); GHOSTS.clear(); hintS.clear(); say(PUZZLES[l].brief); bannerT = 0; judged = false; hot = -1; drop(); saveIt(); }
static void visit(int b) { start(b * 3 + tierFor(att[b])); }      // the date they would go on with you right now
static void enter() { stepT = 0; const Step& s = SHOW[at]; view = s.s; say(s.say); int k = s.snd; if (k == 1) { sfx(210, 70, .12f, .3f, W_TRI); sfx(1400, 500, .05f, .1f, W_NOISE); } else if (k == 2) sfx(330, 60, .3f, .22f, W_SAW); else if (k == 3) { sfx(620, 930, .12f, .14f, W_SINE); } else if (k == 6) sfx(440, 440, .18f, .12f, W_FM); else if (k == 8) { sfx(1900, 1700, .03f, .09f, W_TRI); sfx(1300, 1200, .03f, .05f, W_NOISE); } else if (k == 9) { sfx(1320, 1310, .5f, .12f, W_SINE); sfx(1980, 1960, .4f, .07f, W_SINE); } else { sfx(160, 90, .06f, .2f, W_TRI); sfx(900, 300, .03f, .06f, W_NOISE); } }
static void commit(const Move& m) { UNDO.push_back(G.s); SHOW.clear(); judged = false; if (m.hand < 0) { sfx(1760, 1740, .9f, .12f, W_SINE); sfx(2640, 2630, .5f, .05f, W_SINE); } G.log = &SHOW; G.play(m); G.log = 0; at = 0; hintS.clear(); drop(); if (busy()) enter(); else view = G.s; }
static void undo() { if (UNDO.empty()) return; G.s = UNDO.back(); UNDO.pop_back(); SHOW.clear(); at = 0; view = G.s; hintS.clear(); bannerT = 0; drop(); say("Taken back."); for (auto i = SPOT.begin(); i != SPOT.end();) { bool in = G.find(i->first) != 0; for (int h = 0; h < G.s.nh; h++) in |= G.s.hand[h].uid == i->first; if (in) ++i; else i = SPOT.erase(i); } sfx(500, 700, .05f, .12f, W_TRI); }
static void hint() {
  Solver v; v.limit = 600000; Move m; if (v.next(G, m)) { if (m.hand < 0) hintS = "Winnable: end the round."; else { const Unit& u = G.s.hand[m.hand]; bool two = false; for (int i = 0; i < G.s.nh; i++) two |= G.s.hand[i].def == u.def && G.s.hand[i].str != u.str; hintS = std::string("Winnable: play ") + CARD[u.def].name + (two ? " " + std::to_string(u.str) : "") + (m.pick >= 60 && Rules::puller(u.def) ? std::string(" and pull ") + CARD[PUZZLES[level].pile[m.pick - 60].card].name : "") + "."; } } else hintS = v.gaveUp ? "Too many possibilities to say." : "Lost from here. Undo or restart.";
}
static int handAt(int uid) { for (int i = 0; i < G.s.nh; i++) if (G.s.hand[i].uid == uid) return i; return -1; }
static float slotX(int i, int n) { return (i - (n - 1) * .5f) * STEP; }      // rows are always centered
static float handGap(int n) { return n > 1 ? std::min(152.f, 900.f / (n - 1)) : 152.f; }
static float handX(int i, int n) { return WW / 2 + (i - (n - 1) * .5f) * handGap(n); }
// the draw pile spread out: where the k-th of n cards lies
static float pileGap(int n) { return std::min(250.f, 1700.f / std::max(1, n)); }
static float pileX(int k, int n) { return WW / 2 + (k - (n - 1) * .5f) * pileGap(n); }
static const float PILEROW = 520;
static int bornWith(int uid) { const Puzzle& P = PUZZLES[level]; if (uid >= 60) return uid - 60 < (int)P.pile.size() ? P.pile[uid - 60].str : 0; if (uid >= 40) return uid - 40 < (int)P.hand.size() ? P.hand[uid - 40].str : 0; return uid >= 1 && uid <= (int)P.table.size() ? P.table[uid - 1].str : 0; }

// a card moves toward where it belongs, corner by corner, so it can come from the hand onto the table in one swing
static Spot& ease(const Unit& u, const Quad& to, float z, bool theirs, float speed = 13) {
  auto f = SPOT.find(u.uid); if (f == SPOT.end()) { Spot s; s.q = u.uid >= 40 ? flat(PILEX, PILEY, .2f) : to; s.z = 0; f = SPOT.emplace((int)u.uid, s).first; }
  Spot& s = f->second; float k = 1 - expf(-gdt * speed); for (int i = 0; i < 4; i++) { s.q.x[i] += (to.x[i] - s.q.x[i]) * k; s.q.y[i] += (to.y[i] - s.q.y[i]) * k; if (fabsf(to.x[i] - s.q.x[i]) + fabsf(to.y[i] - s.q.y[i]) < .15f) { s.q.x[i] = to.x[i]; s.q.y[i] = to.y[i]; } } s.z += (z - s.z) * k; s.u = u; s.theirs = theirs; s.seen = frameNo; return s;
}
static V2 mid(const Quad& q) { return {(q.x[0] + q.x[1] + q.x[2] + q.x[3]) / 4, (q.y[0] + q.y[1] + q.y[2] + q.y[3]) / 4}; }
static float wide(const Quad& q) { return hypotf(q.x[2] - q.x[3], q.y[2] - q.y[3]); }
static bool inside(const Quad& q, float x, float y) { for (int i = 0; i < 4; i++) { int j = (i + 1) & 3; if ((q.x[j] - q.x[i]) * (y - q.y[i]) - (q.y[j] - q.y[i]) * (x - q.x[i]) < 0) return false; } return true; }
static void halo(const Quad& q, u32 c, int a = 256) { quad(HALO, grow(q, HM, HM), a, 0, c); }
static void card(const Spot& s, int lit, int alpha = 256, u32 edge = 0, int ea = 256) {      // shadow, the edge of the slab, the face
  float w = wide(s.q), up = 3 + s.z * w * .28f; quad(SHADOW, grow(s.q, HM, HM, up * .7f, up), alpha * 200 >> 8, 0, 0); if (edge) halo(s.q, edge, ea);
  const Tex& f = face(s.u.def, s.theirs, s.u.str, bornWith(s.u.uid), s.u.t, s.u.tal); float t = w * .034f, yb = std::min(s.q.y[2], s.q.y[3]) - 12; static const u32 SIDE[4] = {0x143236, 0x43160E, 0x4C3210, 0x1C101E}; Quad d = s.q; for (int i = 0; i < 4; i++) d.y[i] += t; quad(f, d, alpha, 0, SIDE[s.theirs ? 3 : CARD[s.u.def].kind], yb); quad(f, s.q, alpha, lit);
}
// three fonts, all the same unless somebody picks others in the dev menu: BYTES for text, HEAD for titles and whatever is big, NUMS for numbers
static const int NOTEW = 400;      // the note next to a face grows with its text, up to this
static int bigW(const char* s, int k = 1) { In t(HEAD); return textW(s, k); }
static void inkC(int cx, int y, const char* s, u32 c, int k = 1, int a = 256) { In t(k > 1 && TYPE == BYTES ? HEAD : TYPE); for (int i = -1; i <= 2; i++) for (int j = -1; j <= 3; j++) if (i || j) textC(cx + i, y + j, s, 0x0A0608, 0, k, a / 4); textC(cx, y, s, c, 0, k, a); }      // pressed into clay
static void ink(int x, int y, const char* s, u32 c, int a = 256) { text(x + 1, y + 2, s, 0x0A0608, 0, 1, a * 3 / 4); text(x, y, s, c, 0, 1, a); }
static void badge(float cx, float cy, const std::string& s, u32 c, float pop = 1) { In t(NUMS); int w = textW(s.c_str(), 2) + 30, h = 50; int x = (int)cx - w / 2, y = (int)(cy - h / 2 - 14 * (1 - pop)); slab(x, y, w, h); inkC((int)cx, y + 9, s.c_str(), c, 2); }
static bool button(const Box& b, const char* s, bool on, float& lit, bool call = false, const Box* also = 0) {
  bool hv = on && (over(b) || (also && over(*also))); if (hv) anyHot = true; float to = hv ? (IN_.down ? .55f : 1.f) : call ? .5f + .4f * sinf(now_ * 4.5f) : 0; lit += (to - lit) * (1 - expf(-gdt * 14)); touch(b, lit); if (also) touch(*also, lit);
  In t(HEAD); inkC(b.x + b.w / 2, b.y + (b.h - 17) / 2 + (hv && IN_.down ? 2 : 0), s, on ? hv ? 0xFFFFFF : CREAM : 0x7A6C64, 1, on ? 256 : 170); if (hv && IN_.press) { sClick(); IN_.press = false; return true; } return false;
}
static std::string many(int card, int n) { return n == 1 ? std::string(CARD[card].name) : (n == 2 ? "both " : "all " + std::to_string(n) + " ") + CARD[card].name + "s"; }
static std::string goalText(const Goal& g) {
  if (g.what == G_CLEAR) { for (auto& k : PUZZLES[level].goals) if (k.what == G_KEEP) for (auto& t : PUZZLES[level].table) if (t.card == k.card && t.row < 2) return Rules::had(PUZZLES[level], k.card) > 1 ? "Clear the rest of their side" : std::string("Clear their side, except ") + CARD[k.card].name; return "Clear their side of the table"; }
  if (g.what == G_KEEP) return "Keep " + many(g.card, Rules::had(PUZZLES[level], g.card)) + " alive"; if (g.what == G_TOTAL) return "Your cards add up to " + std::to_string(g.k) + " or more"; return std::string(CARD[g.card].name) + " ends at exactly " + std::to_string(g.k);
}
static const char* WHOPIC(int puzzle) { return BEINGS[puzzle / 3].pic; }
// everybody's face, small and round, for the beads
static const Tex& faceOf(int b) {
  static Tex T[NBE]; if (T[b].n) return T[b]; const Pic& s = art(BEINGS[b].pic); const int N = 72; Pic p; p.w = p.h = N; p.px.assign(N * N, 0); if (s.w < N) return T[b] = texOf(p);
  for (int y = 0; y < N; y++) for (int x = 0; x < N; x++) { float d = hypotf(x + .5f - N / 2, y + .5f - N / 2), a = std::max(0.f, std::min(1.f, (N / 2 - d) / 5)), k = 1 - .5f * std::max(0.f, d / (N / 2) - .6f) / .4f, u = (x + .5f) * s.w / N - .5f, v = (y + .5f) * s.h / N - .5f; float c[3] = {}; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int X = std::max(0, std::min(s.w - 1, (int)floorf(u) + i)), Y = std::max(0, std::min(s.h - 1, (int)floorf(v) + j)); float w = (i ? u - floorf(u) : 1 - u + floorf(u)) * (j ? v - floorf(v) : 1 - v + floorf(v)); u32 q = s.px[Y * s.w + X]; for (int z = 0; z < 3; z++) c[z] += w * (q >> (16 - 8 * z) & 255); } p.px[y * N + x] = (u32)(a * 255) << 24 | (u32)(c[0] * k) << 16 | (u32)(c[1] * k) << 8 | (u32)(c[2] * k); }
  return T[b] = texOf(p);
}
static Quad square(float x, float y, float r) { return {{x - r, x + r, x + r, x - r}, {y - r, y - r, y + r, y + r}}; }
static const char* TIERN[3] = {"Hard to get", "Warming up", "Smitten"};

// what a card says, on a slab next to it
static void tip(const Unit& u, bool theirs, int row, const Quad& q, bool above, const std::vector<std::string>& ask, int under = 0) {      // under = right below the card, at this height
  const Def& d = CARD[u.def]; std::vector<std::pair<std::string, u32>> L; std::string tx = *d.text ? d.text : "Does nothing. Just sits there."; size_t kw = tx.find(':'); if (kw == std::string::npos || kw > 14) kw = 0; else kw++; for (auto& l : wrap(tx, TIPW - 44)) L.push_back({l, CREAM});
  std::vector<std::string> ex = ask; if (ask.empty()) for (auto& a : d.a) { if (a.num == INROW) ex.push_back(row >= 0 ? "It counts itself." : "It counts itself: " + std::to_string(view.n[2] + 1) + " in small talk, " + std::to_string(view.n[3] + 1) + " in deep talk."); if (a.num == GONE) ex.push_back("Died so far: " + std::to_string(view.gone) + ". It hits for " + std::to_string(u.str + view.gone) + " now."); if (a.who == FACING) ex.push_back("Small talk is opposite small talk, deep opposite deep."); if (a.who == TOPFOE) ex.push_back("On a tie: the first from the top left."); if (a.when == END || a.when == START) ex.push_back("Rounds go top row first, left to right."); if (a.num == NEXTSUM && row < 0) ex.push_back("Put it between big numbers."); if (a.act == PULL && a.when && a.who != ANYPILE) { Rules now = G; now.s = view; int i = now.pulls(a.who); ex.push_back(i < 0 ? "There is none left in there." : std::string("Right now that is ") + CARD[PUZZLES[level].pile[i].card].name + "."); }
    for (Topic q : {a.twice, a.half, a.flip}) if (q) { std::string on; for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) if (CARD[view.row[r][j].def].topic == q && view.row[r][j].uid != u.uid) on += (on.empty() ? "" : ", ") + std::string(CARD[view.row[r][j].def].name); ex.push_back(on.empty() ? std::string("Nothing ") + TOPICN[q] + " on the table." : std::string(TOPICN[q]) + " on the table: " + on + "."); } }
  if (ask.empty() && d.clock.rounds) { if (!u.t) ex.push_back("It already went off."); else { if (row < 0) ex.push_back("Counts down at the end of every round, this one too."); else ex.push_back(u.t == 1 ? "Goes off at the end of this round." : "Goes off in " + std::to_string(u.t) + " rounds, this one counts."); if (d.clock.on) ex.push_back("The tally is " + std::to_string(u.tal) + (row < 0 ? " to begin with." : " now.")); } }
  if (ask.empty() && d.wall) ex.push_back("Damage that isn't aimed still gets through."); size_t own = L.size(); for (size_t i = 0; i < ex.size(); i++) if (std::find(ex.begin(), ex.begin() + i, ex[i]) == ex.begin() + i) for (auto& l : wrap(ex[i], TIPW - 44)) L.push_back({l, SOFT});
  const int LH2 = 25; int body = 34 + (int)L.size() * LH2 + (L.size() > own ? 10 : 0), h = 74 + body, x, y; float x0 = std::min(q.x[0], q.x[3]), x1 = std::max(q.x[1], q.x[2]), yt = std::min(q.y[0], q.y[1]); if (above) { x = (int)((x0 + x1) / 2) - TIPW / 2; y = (int)yt - h - 18; } else { x = (int)x1 + 18; if (x + TIPW > 1640) x = (int)x0 - 18 - TIPW; y = (int)yt - 10; } if (under) { x = (int)((x0 + x1) / 2) - TIPW / 2; y = under; } x = std::max(12, std::min(x, WW - TIPW - 12)); y = std::max(12, std::min(y, HH - h - 12)); if (h > HH - 100) tooLong = true;
  slab(x + 4, y + 62, TIPW - 8, body + 12); u32 kc = KINDC[theirs ? 3 : d.kind]; slab(x, y, TIPW, 74, mixc(0, kc, 92), 230); { In t(HEAD); ink(x + 22, y + 15, d.name, 0xFFFFFF); } std::string of = theirs ? "One of theirs" : KINDN[d.kind]; if (d.topic) of += ", "; ink(x + 22, y + 41, of.c_str(), mixc(kc, 0xFFFFFF, 150)); if (d.topic) ink(x + 22 + textW(of.c_str()), y + 41, TOPICN[d.topic], TOPICC[d.topic]); if (bigW(d.name) > TIPW - 44) tooLong = true;
  int ty = y + 90; for (size_t i = 0; i < L.size(); i++) { if (i == own) ty += 10; if (!i && kw) { std::string a = L[0].first.substr(0, kw), b = L[0].first.substr(std::min(kw, L[0].first.size())); ink(x + 22, ty, a.c_str(), HILITE); ink(x + 22 + textW(a.c_str()), ty, b.c_str(), CREAM); } else ink(x + 22, ty, L[i].first.c_str(), L[i].second); ty += LH2; }
}
// a string of clay balls from a card to the mouse
static void trail(V2 a, V2 b, bool good) {
  V2 c = {(a.x + b.x) / 2, std::min(a.y, b.y) - 90 + fabsf(a.x - b.x) * .05f}; float len = hypotf(b.x - a.x, b.y - a.y); int n = std::max(3, (int)(len / 34)); float ph = now_ * 1.6f; ph -= floorf(ph);
  for (int i = 0; i < n; i++) { float t = (i + ph) / n, u = 1 - t, x = u * u * a.x + 2 * u * t * c.x + t * t * b.x, y = u * u * a.y + 2 * u * t * c.y + t * t * b.y, r = (8 + 5 * t) * std::min(1.f, std::min(t, 1 - t) * 8 + .25f); quad(SHADOW, {{x - r * 1.6f + 3, x + r * 1.6f + 3, x + r * 1.6f + 3, x - r * 1.6f + 3}, {y - r + 7, y - r + 7, y + r * 1.8f + 7, y + r * 1.8f + 7}}, 70, 0, 0); ball(x, y, r); }
  ball(b.x, b.y, good ? 17.f + 2 * sinf(now_ * 9) : 12.f);
}

static void frameDates(float dt) {
  gdt = dt; now_ += dt; saidT += dt; frameNo++; anyHot = false; noClip(); const Puzzle& P = PUZZLES[level]; int key = IN_.key; room(now_);
  // what is happening
  if (busy()) { stepT += dt; float len = SHOW[at].hurt.empty() ? SHOW[at].snd == 2 ? .55f : SHOW[at].snd == 7 ? .45f : SHOW[at].snd == 9 ? .6f : SHOW[at].snd == 8 ? .5f : SHOW[at].snd == 4 ? .5f : .35f : .85f; if (IN_.press || key) { IN_.press = false; key = 0; while (busy()) { if (++at < SHOW.size()) enter(); } } else if (stepT > len && ++at < SHOW.size()) enter(); if (!busy()) view = G.s; }
  if (!busy() && G.s.over && !judged) { judged = true; if (G.s.over > 0) { won_[level / 3] |= 1 << level % 3; att[level / 3] = std::max(att[level / 3], MARK[level % 3 + 1]); saveIt(); sMatch(); } else sBad(); }
  bool still = !busy() && !G.s.over, ended = G.s.over && !busy(); if (ended) bannerT += dt; int hs = sel >= 0 ? handAt(sel) : -1; if (hs < 0 && sel >= 0) drop(); int goTo = -1;
  // the draw pile spread out over the table, to look through or to choose from. The table below doesn't feel the mouse then
  const Ability* na = hs >= 0 ? Rules::need(G.s.hand[hs].def) : 0; const bool choose = still && na && na->who == ANYPILE && G.left(); if (!still || !G.left() || (hs >= 0 && !choose)) peek = false; const bool look = choose || peek; const int realX = IN_.x, realY = IN_.y, lookKey = look ? key : 0; const bool tap = look && IN_.press; if (look) { IN_.press = false; IN_.x = IN_.y = -9999; key = 0; }
  const float mx = (float)IN_.x, my = (float)IN_.y; static float LIT[8 + NBEAD + 3]; const int who = level / 3; int tipB = -1; bool tipH = false;

  // the board on the left: who it is and what they want
  { const Pic& w = art(WHOPIC(level)); for (int j = 4; j < w.h - 4; j++) for (int i = 4; i < w.w - 4; i++) { int e = std::min(std::min(i, j), std::min(w.w - 1 - i, w.h - 1 - j)); dot(B_PHOTO.x + i, B_PHOTO.y + j, mixc(0, w.px[j * w.w + i] & 0xFFFFFF, e < 16 ? 90 + e * 8 : 218)); }
    int x = B_PHOTO.x + B_PHOTO.w + 14, y = B_PHOTO.y + 6; { In t_(HEAD); auto tl = wrap(P.title, 142); if (tl.size() > 2) tooLong = true; for (auto& l : tl) { if (textW(l.c_str()) > 150) tooLong = true; ink(x, y, l.c_str(), HILITE); y += 25; } } char t[64]; y = B_PHOTO.y + 68; sprintf(t, "Round %d of %d", view.round, P.rounds); ink(x, y, t, CREAM); float gap = std::min(27.f, 106.f / std::max(1, P.rounds - 1)); for (int i = 0; i < P.rounds; i++) ball(x + 10.f + i * gap, y + 38.f, i < view.round ? std::min(11.f, gap * .5f) : 5.f, i < view.round ? 256 : 110);
    y = B_PHOTO.y + B_PHOTO.h + 18; int k = bigW(P.who, 2) > B_BOARD.w - 40 ? 1 : 2; In t_(HEAD); inkC(B_BOARD.x + B_BOARD.w / 2, y + (k == 1 ? 8 : 0), P.who, CREAM, k); y += 50; TYPE = BYTES; Rules now = G; now.s = view;
    for (auto& g : P.goals) { bool ok = now.goalMet(g); std::string s = goalText(g); if (g.what == G_TOTAL) s += " (now " + std::to_string(now.total()) + ")"; ball(B_BOARD.x + 32.f, y + 9.f, ok ? 10.f : 5.f, ok ? 256 : 110); for (auto& l : wrap(s, B_BOARD.w - 76)) { ink(B_BOARD.x + 52, y, l.c_str(), ok ? GOOD : CREAM); y += 24; } y += 8; } if (y > B_BOARD.y + B_BOARD.h - 48) tooLong = true;
    // how much they like you. Until the app is the one to say so, the hearts can be pressed
    y = B_BOARD.y + B_BOARD.h - 44; char a[32]; sprintf(a, "Attraction %d%%", att[who]); ink(B_BOARD.x + 26, y + 4, a, CREAM); static Tex H_; if (!H_.n) H_ = texOf(art("heart_you")); int n = hearts(att[who]);
    for (int k = 0; k < 3; k++) { Box b = {B_BOARD.x + 192 + k * 30, y - 6, 30, 34}; bool hv = sel < 0 && over(b); float& l = LIT[8 + NBEAD + k]; l += ((hv ? 1.f : 0.f) - l) * (1 - expf(-dt * 14)); if (hv) { anyHot = tipH = true; } float cx = b.x + 15.f, cy = b.y + 17.f, r = 16 + 2 * l; quad(H_, square(cx + 2, cy + 3, r), 130, 0, 0); quad(H_, square(cx, cy, r), 256, k < n ? 140 + (int)(40 * l) : 58 + (int)(40 * l)); if (hv && IN_.press) { IN_.press = false; sClick(); att[who] = k < n ? MARK[k] : MARK[k + 1]; goTo = who * 3 + tierFor(att[who]); } } }

  // pointing: what would happen if the mouse was clicked now
  bool ready = false; Move m; std::vector<int> pk; int ghostR = -1, ghostP = 0; const Unit su = hs >= 0 ? G.s.hand[hs] : Unit(); const Def* sd = hs >= 0 ? &CARD[su.def] : 0; int rowAt = -1; V2 tb = toTable(mx, my); if (my < HANDTOP || (sd && my < HANDTOP + 20)) for (int r = 0; r < 4; r++) if (!look && fabsf(tb.y - ROWY[r]) < .77f && fabsf(tb.x) < LANE + .15f) rowAt = r;
  if (sd) { G.picks(su.def, pk); if (aiming || sd->kind != TALK) { m = put_; m.hand = hs; if (sd->kind != TALK && !Rules::need(su.def) && my < HANDTOP && still) { ready = true; anyHot = true; } } else if (rowAt >= 2 && G.s.n[rowAt] < CAP) { m.hand = hs; m.row = rowAt; m.pos = std::max(0, std::min((int)G.s.n[rowAt], (int)floorf(tb.x / STEP + G.s.n[rowAt] * .5f + .5f))); ready = true; } if (m.row >= 2) { ghostR = m.row; ghostP = m.pos; } }
  bool floats = sd && sd->kind == TALK && !aiming;      // it hangs on the mouse

  // the lanes
  static const char* RN[4] = {"their deep talk", "their small talk", "your small talk", "your deep talk"};
  for (int r = 0; r < 4; r++) { bool dropHere = floats && r >= 2 && G.s.n[r] < CAP, rowPick = sd && still && std::find(pk.begin(), pk.end(), 100 + r) != pk.end() && !floats, hv = (dropHere || rowPick) && rowAt == r; if (hv) anyHot = true; if (rowPick && hv) { m.pick = 100 + r; ready = true; }
    if (dropHere || rowPick) { Quad q; float a = LANE - .08f, b = CARDH / 2 + .05f; static const float U[4] = {-1, 1, 1, -1}, V[4] = {1, 1, -1, -1}; for (int i = 0; i < 4; i++) { V2 p = toScreen(U[i] * a, ROWY[r] + V[i] * b, .05f); q.x[i] = p.x; q.y[i] = p.y; } quad(SOFTROW, q, hv ? 120 : 54 + (int)(14 * sinf(now_ * 4)), 0, hv && rowPick ? BAD : HILITE); }
    { In t(HEAD); V2 p = toScreen(-LANE + .55f, ROWY[r], .05f); const u32 c = r < 2 ? 0xC090B4 : 0x84B8B8; textC((int)p.x, (int)p.y - 22, r == DEEP_T || r == DEEP_Y ? "Deep" : "Small", c, 0, 1, 190); textC((int)p.x, (int)p.y + 4, "talk", c, 0, 1, 190); }      // which row it is matters to some cards
    if (!view.n[r] && ghostR != r) { V2 p = toScreen(0, ROWY[r], .05f); textC((int)p.x, (int)p.y - 8, RN[r], r < 2 ? 0xC090B4 : 0x84B8B8, 0, 1, 120); } }

  // the cards on the table
  struct Mark { int uid; u32 c; }; std::vector<int> late; int tipU = -1; bool tipTheirs = false, tipHand = false; int tipRow = -1; Unit tu;
  auto quiver = [&](int uid, Quad q) { if (busy() && SHOW[at].snd == 1 && stepT < .3f) for (auto& h : SHOW[at].hurt) if (h.uid == uid) { float o = sinf(stepT * 70) * 5 * (1 - stepT / .3f); for (int i = 0; i < 4; i++) q.x[i] += o; } return q; };
  auto edgeOf = [&](int uid, int& a) -> u32 { a = 256; if (busy() && SHOW[at].src == uid && SHOW[at].snd != 7) return HILITE; if (still && sd && !floats && std::find(pk.begin(), pk.end(), uid) != pk.end()) { if (m.pick == uid) return BAD; a = 130 + (int)(50 * sinf(now_ * 5)); return HILITE; } if (tipU == uid) { a = 200; return CREAM; } return 0; };
  auto lay = [&](int uid) { Spot& s = SPOT[uid]; int a; u32 e = edgeOf(uid, a); Spot d = s; d.q = quiver(uid, s.q); card(d, -1, 256, e, a); };
  for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) {
    const Unit& u = view.row[r][j]; bool open = ghostR == r && still; int n = view.n[r] + open, slot = j + (open && j >= ghostP); float acts = busy() && SHOW[at].src == u.uid && SHOW[at].snd != 7 ? .3f : 0; bool hv = still && SPOT.count(u.uid) && inside(SPOT[u.uid].q, mx, my) && my < HANDTOP; if (hv && !floats) { bool can = std::find(pk.begin(), pk.end(), (int)u.uid) != pk.end(); if (sd && can) { m.pick = u.uid; ready = true; anyHot = true; acts = .12f; } tipU = u.uid; tu = u; tipTheirs = r < 2; tipRow = r; if (!sd) acts = .08f; }
    ease(u, flat(slotX(slot, n), ROWY[r], .05f + acts, 1, ((u.uid * 37 % 9) - 4) * .0045f), acts, r < 2); if (acts > .1f) late.push_back(u.uid);
  }
  for (int r = 0; r < 4; r++) for (int j = 0; j < view.n[r]; j++) { int id = view.row[r][j].uid; if (std::find(late.begin(), late.end(), id) == late.end()) lay(id); } for (int id : late) lay(id);
  V2 from = {WW / 2.f, HANDTOP + 20.f}; if (busy()) { auto f = SPOT.find(SHOW[at].src); if (f != SPOT.end()) from = mid(f->second.q); else for (auto& g : GHOSTS) if (g.s.u.uid == SHOW[at].src) from = mid(g.s.q); }

  // the draw pile
  Rules vr = G; vr.s = view; const int left = vr.left(); Quad pq = flat(PILEX, PILEY, .06f); for (int k = 0; k < left; k++) { Quad q = flat(PILEX + .02f * (k * 7 % 3 - 1), PILEY + .015f * (k * 5 % 3 - 1), .06f + k * .06f, 1, (k * 5 % 4 - 1.5f) * .02f); if (!k) quad(SHADOW, grow(q, HM, HM, 6, 7), 220, 0, 0); Quad d = q; for (int i = 0; i < 4; i++) d.y[i] += 5; quad(BACK, d, 256, 0, 0x0E0810); quad(BACK, q); pq = q; }
  bool overPile = left && !sd && still && !look && inside(pq, mx, my); if (overPile) { halo(pq, CREAM, 200); anyHot = true; } if ((overPile && IN_.press) || (key == 'D' && still && !sd && left)) { IN_.press = false; key = 0; peek = true; sClick(); } if (left) { V2 c = mid(pq); char t[8]; sprintf(t, "%d", left); inkC((int)c.x, (int)c.y + 58, t, CREAM, 2); }

  // the hand
  std::vector<int> H; if (!ended) for (int i = 0; i < view.nh; i++) if (!(sd && view.hand[i].uid == sel && (floats || aiming))) H.push_back(i); int hn = (int)H.size(), was = hot; hot = -1;
  if (hn && still && !(sd && rowAt >= 0) && !aiming) { if (was >= 0) for (int k = 0; k < hn; k++) if (view.hand[H[k]].uid == was && my > HH - HANDW * 1.25f * CARDH - 14 && fabsf(mx - handX(k, hn)) < std::min(HANDW * .62f, handGap(hn) * .5f + 14)) hot = was; if (hot < 0 && my >= HANDTOP) { int k = (int)floorf((mx - handX(0, hn)) / handGap(hn) + .5f); if (k >= -0 && k < hn && fabsf(mx - handX(k, hn)) < HANDW / 2) hot = view.hand[H[k]].uid; } }
  if (hot >= 0 && hot != was) sfx(700, 760, .02f, .05f, W_TRI); int up = !floats && sd ? sel : hot;
  if (!ended && !view.nh && !busy()) inkC(WW / 2, 990, "Nothing left to say.", SOFT);
  for (int pass = 0; pass < 2; pass++) for (int k = 0; k < hn; k++) { const Unit& u = view.hand[H[k]]; bool top = u.uid == up; if (top != (pass == 1)) continue; float o = k - (hn - 1) * .5f; Quad to = top ? held(handX(k, hn), HH - HANDW * 1.25f * CARDH / 2 - 16, HANDW * 1.25f) : held(handX(k, hn), HANDTOP + HANDW * CARDH / 2 + o * o * 5 + 6, HANDW, o * .035f); Spot& s = ease(u, to, .25f, false, top ? 18.f : 13.f); if (hot == u.uid) { tipU = u.uid; tu = u; tipHand = true; tipTheirs = false; tipRow = -1; if (G.s.plays) anyHot = true; }
    card(s, still && !G.s.plays ? 70 : 118, 256, u.uid == sel ? HILITE : top && G.s.plays ? CREAM : 0, 220); if (busy() || (hs >= 0 && !floats && u.uid == sel)) {} }

  // the card in your fingers
  if (sd && (floats || aiming)) { Quad to; float z; if (ghostR >= 0) { z = aiming ? .12f : .34f + .03f * sinf(now_ * 4); to = flat(slotX(ghostP, G.s.n[ghostR] + 1), ROWY[ghostR], .05f + z); } else { z = 1.1f; to = held(mx, my, 150, std::max(-.2f, std::min(.2f, (mx - mid(SPOT[sel].q).x) * .0015f))); } Spot& s = ease(su, to, z, false, 20); card(s, ghostR >= 0 ? -1 : 128, 256, HILITE, 230); }
  // cards that have left: they sink away
  for (auto i = SPOT.begin(); i != SPOT.end();) if (i->second.seen != frameNo && !ended) { GHOSTS.push_back({i->second, 0}); i = SPOT.erase(i); } else { if (ended) i->second.seen = frameNo; ++i; }
  for (size_t i = 0; i < GHOSTS.size();) { Ghost& g = GHOSTS[i]; g.t += dt; bool used = CARD[g.s.u.def].kind != TALK; float len = used ? .9f : .5f, t = g.t / len; if (t >= 1) { GHOSTS.erase(GHOSTS.begin() + i); continue; } Spot s = g.s; float k = used ? .1f * t : -.13f * t; s.q = grow(s.q, k, k * (used ? 1 : .4f), 0, used ? -70 * t * (2 - t) : 10 * t); card(s, (int)(128 * (used ? 1 : 1 - t * .8f)), (int)(256 * (used ? std::min(1.f, 2.2f * (1 - t)) : 1 - t * t))); i++; }

  if (sd && !floats && still && !look) trail(mid(SPOT[su.uid].q), {mx, my}, ready); if (sd && aiming && ghostR >= 0) from = mid(SPOT[su.uid].q);
  // clay thrown at whoever gets hurt
  if (busy() && SHOW[at].snd == 1 && stepT < .16f && SHOW[at].src >= 0) for (auto& h : SHOW[at].hurt) if (h.uid != SHOW[at].src && SPOT.count(h.uid)) { V2 b = mid(SPOT[h.uid].q); float t = stepT / .16f; ball(from.x + (b.x - from.x) * t, from.y + (b.y - from.y) * t - 60 * 4 * t * (1 - t), 14); }
  // the numbers: what just happened, or, before a click, what that click will do right away
  if (busy()) { for (auto& h : SHOW[at].hurt) { auto f = SPOT.find(h.uid); if (f == SPOT.end() || (SHOW[at].snd == 1 && stepT < .12f)) continue; V2 c = mid(f->second.q); badge(c.x, handAt(h.uid) >= 0 ? f->second.q.y[0] + 40 : c.y, (h.by > 0 ? "+" : "") + std::to_string(h.by), h.by > 0 ? GOOD : h.by ? BAD : SOFT, std::min(1.f, stepT * 8)); } }
  else if (ready && still && (pk.empty() || m.pick >= 0)) { Rules t = G; t.log = 0; if (t.play(m)) for (auto& e : SPOT) { int id = e.first, a = -999, b = -999; if (Unit* q = G.find(id)) a = q->str; else if (id == su.uid && sd->kind == TALK) a = su.str; else continue; if (Unit* q = t.find(id)) b = q->str; if (a == b) continue; V2 c = mid(e.second.q); if (b == -999) badge(c.x, c.y + 20, "DIES", BAD); else badge(c.x, c.y + 20, (b > a ? "+" : "") + std::to_string(b - a), b > a ? GOOD : BAD); } }

  // which date, the bell and the small keys
  { const int pages = (NBE + NBEAD - 1) / NBEAD; const Box all = {B_BEAD[0].x, B_BEAD[0].y - 40, B_BEAD[NBEAD - 1].x + B_BEAD[NBEAD - 1].w - B_BEAD[0].x, B_BEAD[NBEAD - 1].y + B_BEAD[NBEAD - 1].h - B_BEAD[0].y + 40}; int to = page; if (IN_.wheel && over(all) && !look) to = std::max(0, std::min(pages - 1, page - (IN_.wheel > 0 ? 1 : -1)));
    for (int k = 0; k < pages; k++) { Box b = pageBox(k); bool hv = over(b); if (hv) { anyHot = true; if (IN_.press) { to = k; IN_.press = false; } } ball(b.x + b.w / 2.f, b.y + b.h / 2.f, k == page ? 11.f : hv ? 9.f : 7.f, k == page ? 256 : hv ? 220 : 130); } if (to != page) { page = to; sClick(); } }
  for (int i = page * NBEAD; i < NBE && i < (page + 1) * NBEAD; i++) {
    const Box& b = B_BEAD[i % NBEAD]; bool hv = over(b), me = i == who; if (hv) { anyHot = true; if (!sd) tipB = i; } float& l = LIT[8 + i % NBEAD]; l += ((hv ? 1.f : me ? .8f : 0) - l) * (1 - expf(-dt * 14)); touch(b, l); float cx = b.x + b.w / 2.f, cy = b.y + b.h / 2.f; quad(faceOf(i), square(cx, cy, 17 + 2 * l), 256, me ? 150 : 84 + (int)(50 * l));
    int won = won_[i], n = (won & 1) + (won >> 1 & 1) + (won >> 2); for (int k = 0; k < n; k++) ball(cx + (k - (n - 1) * .5f) * 11, cy + 18, 5); if (hv && IN_.press) { goTo = i * 3 + tierFor(att[i]); IN_.press = false; sClick(); } }
  bool bUndo = button(B_UNDO, "UNDO", !UNDO.empty(), LIT[0]) || key == 'Z', bAgain = button(B_AGAIN, "RESTART", true, LIT[1]) || key == 'R', bHint = button(B_STUCK, "STUCK?", still, LIT[2]) || (still && key == 'H'), bEnd = button(B_SIGN, "END ROUND", still, LIT[3], still && !G.s.plays, &B_BELL) || (still && key == VK_SPACE);

  // one line at the top: what just happened, or an answer
  { const std::string& s = !hintS.empty() ? hintS : said; float a = !hintS.empty() ? 1.f : std::min(1.f, std::max(0.f, (busy() ? 9.f : UNDO.empty() ? 9.f : 3.f) - saidT)); if (!s.empty() && a > 0 && !ended) { int w = textW(s.c_str()) + 56; if (w > 1160) tooLong = true; slab(WW / 2 - w / 2, 24, w, 52, 0, 0, (int)(a * 256)); inkC(WW / 2, 41, s.c_str(), hintS.empty() ? CREAM : hintS[0] == 'W' ? GOOD : hintS[0] == 'L' ? BAD : HILITE, 1, (int)(a * 256)); } }

  // the slab with what a card says
  if (still && !dragging && !floats && !look && !peek) {
    if (sd && tipU < 0) { std::vector<std::string> ask; ask.push_back(!Rules::need(su.def) ? "Click anywhere on the table to play it." : pk.empty() ? "There is nothing to use it on." : pk[0] >= 100 ? "Pick a row, theirs or yours." : "Pick a card. The numbers show what happens right away."); ask.push_back("Right click puts it back."); if (!aiming) tip(su, false, -1, SPOT[su.uid].q, true, ask); }
    else if (tipU >= 0 && SPOT.count(tipU) && !(sd && ready)) tip(tu, tipTheirs, tipRow, SPOT[tipU].q, tipHand, {});
    else if (overPile) { int h = 96 + left * 28, w = 372, x = WW - w - 14, y = (int)std::min(pq.y[0], pq.y[1]) - h - 22; slab(x, y, w, h); char t[48]; sprintf(t, P.draw ? "Next, %d a round:" : "These are never drawn:", P.draw); ink(x + 24, y + 18, t, SOFT); for (int i = 0; i < left; i++) { const Put& c = P.pile[vr.inPile(i)]; if (numbered(CARD[c.card])) ink(x + 24, y + 48 + i * 28, std::to_string(c.str).c_str(), CREAM); ink(x + 58, y + 48 + i * 28, CARD[c.card].name, KINDC[CARD[c.card].kind]); } ink(x + 24, y + 56 + left * 28, "Click to look through it.", SOFT); }
  }

  // whose bead that is, and what the hearts are for
  if (tipB >= 0) { const Box& b = B_BEAD[tipB % NBEAD]; const int t = tierFor(att[tipB]); char a[64]; sprintf(a, "Attraction %d%%: %s", att[tipB], TIERN[t]); bool dn = solved(tipB * 3 + t); std::string s = std::string(PUZZLES[tipB * 3 + t].title) + (dn ? ", done" : ""); const int w = std::max(330, std::max(textW(a), textW(s.c_str())) + 44), h = 116, x = B_BEAD[0].x - w - 14, y = b.y - 8; slab(x, y, w, h); ink(x + 22, y + 16, BEINGS[tipB].name, HILITE); ink(x + 22, y + 46, a, CREAM); ink(x + 22, y + 74, s.c_str(), dn ? GOOD : SOFT); if (w > NOTEW) tooLong = true; }
  if (tipH) { auto L = wrap("The more they like you, the easier the date. Click a heart to try their other dates.", 380); int y = B_BOARD.y + B_BOARD.h - 62; slab(B_BOARD.x + B_BOARD.w + 12, y, 420, 36 + (int)L.size() * 25); for (size_t i = 0; i < L.size(); i++) ink(B_BOARD.x + B_BOARD.w + 34, y + 20 + (int)i * 25, L[i].c_str(), CREAM); }

  if (ended) { bool w = G.s.over > 0; float t = std::min(1.f, bannerT * 3.5f); t = t * (2 - t); rect(0, 0, WW, HH, 0x060308, (int)(70 * t)); const int bw = 860, bh = 254, x = (WW - bw) / 2, y = 812 + (int)(90 * (1 - t)), cx = WW / 2; slab(x, y, bw, bh, 0, 0, (int)(256 * t), "slab"); if (t > .9f) { const char* big = w ? "THAT WENT WELL" : "THAT WAS AWKWARD"; if (bigW(big, 3) > bw - 50) tooLong = true; inkC(cx, y + 40, big, w ? GOOD : BAD, 3); inkC(cx, y + 118, w ? (std::string(P.who) + (level % 3 == 2 ? " can't get enough of you." : " likes you more now. The next date is easier.")).c_str() : "Look at what happened, take it back, or start over.", CREAM);
      auto key_ = [&](int kx, const char* s, u32 c) { Box b = {kx, y + 172, 230, 56}; bool hv = over(b); if (hv) anyHot = true; slab(b.x, b.y, b.w, b.h, c, hv ? 250 : 190); In t(HEAD); inkC(b.x + b.w / 2, b.y + 19, s, hv ? 0xFFFFFF : CREAM); if (hv && IN_.press) { sClick(); IN_.press = false; return true; } return false; };
      if (w) { int nb = (who + 1) % NBE; bool again = level % 3 < 2, ret = bannerT > .5f && key == VK_RETURN; if (again) { if (key_(cx - 246, "SEE AGAIN", 0x3E8A40) || ret) goTo = who * 3 + tierFor(att[who]); if (key_(cx + 16, "SOMEONE ELSE", 0x2F7A82)) goTo = nb * 3 + tierFor(att[nb]); } else if (key_(cx - 115, "SOMEONE ELSE", 0x3E8A40) || ret) goTo = nb * 3 + tierFor(att[nb]); } else { if (key_(cx - 246, "UNDO", 0x2F7A82)) bUndo = true; if (key_(cx + 16, "RESTART", 0x9A4030)) bAgain = true; } } }

  // the draw pile, in the order it will be drawn
  if (look) {
    IN_.x = realX; IN_.y = realY; anyHot = false; rect(0, 0, WW, HH, 0x060308, 186); const int n = G.left(); const float w = std::min(212.f, pileGap(n) - 22); int on = -1; Quad oq = {}; Unit ou;
    inkC(WW / 2, 176, choose ? "TAKE ONE" : "DRAW PILE", CREAM, 3); inkC(WW / 2, 262, choose ? "Click the card you want. Right click: never mind." : "You draw them from left to right. Click anywhere to close.", SOFT);
    for (int k = 0; k < n; k++) {
      int i = G.inPile(k); Spot s; s.u = Rules::make(P.pile[i], 60 + i); s.z = .3f; const float x = pileX(k, n); s.q = held(x, PILEROW, w); bool hv = inside(s.q, (float)realX, (float)realY); if (hv) { on = i; oq = s.q; ou = s.u; s.q = held(x, PILEROW - 8, w * 1.05f); if (choose) anyHot = true; } card(s, hv ? 140 : 122, 256, hv ? choose ? HILITE : CREAM : 0, 230);
      int r = P.draw ? G.s.round + 1 + k / P.draw : 99; char t[24]; sprintf(t, "%d", k + 1); inkC((int)x, (int)(PILEROW - w * CARDH / 2) - 58, t, HILITE, 2); sprintf(t, "Round %d", r); inkC((int)x, (int)(PILEROW + w * CARDH / 2) + 26, r > P.rounds ? P.draw ? "Too late" : "Only if pulled" : t, r > P.rounds ? BAD : CREAM);
    }
    if (on >= 0) tip(ou, false, -1, oq, false, {}, (int)(PILEROW + w * CARDH / 2) + 62); if (tap && choose && on >= 0) { m = Move(); m.hand = hs; m.pick = 60 + on; commit(m); } else if (choose ? lookKey == VK_ESCAPE : tap || lookKey == VK_ESCAPE || lookKey == 'D' || lookKey == VK_SPACE) { drop(); sClick(); }
    IN_.press = IN_.rel = false; IN_.key = IN_.wheel = 0; dragging = false; return;
  }

  // the mouse: click or drag a card, click a place in a row, click a target
  if (still && IN_.press && goTo < 0) {
    if (hot >= 0 && !ready) { if (!G.s.plays) hintS = "No plays left. Ring the bell."; else if (hot != sel) { drop(); sel = hot; dragging = true; hintS.clear(); sClick(); } else drop(); }
    else if (ready) { if (pk.empty() || m.pick >= 0) commit(m); else { put_ = m; aiming = true; sClick(); } }
    else if (sd) sNotch();
  } else if (still && IN_.rel && dragging) { dragging = false; if (ready && sel >= 0) { if (pk.empty() || m.pick >= 0) commit(m); else if (!aiming) { put_ = m; aiming = true; sClick(); } } }
  if (key == VK_ESCAPE) drop(); if (goTo >= 0) start(goTo); else if (bAgain) { start(level); sSend(); } else if (bUndo) undo(); else if (bEnd && still) commit(Move()); else if (bHint) hint();
  IN_.press = IN_.rel = false; IN_.key = IN_.wheel = 0;
}

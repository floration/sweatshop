// The rules: ten nights, six charges a night, sixty beings. No drawing in here, so the self test can play it too.
#pragma once
enum { ST_NEW, ST_PASSED, ST_PENDING, ST_MATCHED, ST_STEADY, ST_GHOSTED, ST_DOOMED };
enum { THEM, ME, SYS };
static const int NIGHTS = 10, CHARGES = 6, DATE_COST = 3, ASK_AT = 55, STEADY_AT = 80, DOOM_AT = 40, GHOST_AT = 8;
struct Msg { int who; std::string s; };
struct Chat { int st = ST_NEW, step = 0, chem = 0, dates = 0, eq[5] = {3, 3, 3, 3, 3}, lock = -1, band = -1, dir = 0, talked = 0; bool unread = false; std::vector<Msg> log; };
struct Game {
  u32 seed = 1; int day = 1, charge = CHARGES, likes = 0, partner = -1, runs = 0; unsigned long long loved = 0, doomed = 0; bool started = false, over = false, firstLike = true; std::string handle = "HUMAN"; Chat c[NB]; std::vector<int> queue;
  u32 rnd() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return seed; }
  bool chance(int pct) { return (int)(rnd() % 100) < pct; }
  int shared(int i) const { int n = 0; for (int b = likes & CAST[i].likes; b; b &= b - 1) n++; return n; }
  static bool alien(int i) { return i == 0 || (i >= 12 && i < 18) || i >= 48; }   // from space, not out of a fairy tale
  // new faces first, and two aliens for every monster as long as there are any
  void fill() { queue.clear(); std::vector<int> v; for (int i = 0; i < NB; i++) if (c[i].st == ST_NEW || c[i].st == ST_PASSED) v.push_back(i); for (size_t i = v.size(); i > 1; i--) std::swap(v[i - 1], v[rnd() % i]); std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return c[a].st < c[b].st; }); while (queue.size() < 5 && !v.empty()) { bool want = queue.size() % 3 != 2; size_t k = 0; while (k < v.size() && c[v[k]].st == c[v[0]].st && alien(v[k]) != want) k++; if (k >= v.size() || c[v[k]].st != c[v[0]].st) k = 0; queue.push_back(v[k]); v.erase(v.begin() + k); } }
  void begin() { int l = likes, r = runs; auto lo = loved, d = doomed; std::string h = handle; u32 s = seed; *this = Game(); seed = s ? s : 1; handle = h; likes = l; loved = lo; doomed = d; runs = r; started = true; fill(); }
  void match(int i, bool beam) { Chat& k = c[i]; k.st = ST_MATCHED; k.chem = 20 + 8 * shared(i) + (beam ? 6 : 0); k.log.push_back({SYS, "You and " + std::string(CAST[i].name) + " are in contact."}); k.log.push_back({THEM, CAST[i].chat[0].line}); k.unread = true; }
  void next() { if (!queue.empty()) queue.erase(queue.begin()); }
  void pass(int i) { c[i].st = ST_PASSED; next(); }
  bool like(int i, bool beam) { next(); if (beam) charge--; bool m = beam || firstLike || chance(48 + 16 * shared(i)); firstLike = false; if (m) match(i, beam); else c[i].st = ST_PENDING; return m; }
  // how well the equalizer fits this one's taste: -8 to 6. Also works out the hint
  int deliver(int i) { Chat& k = c[i]; int err = 0, worst = 0, most = 0; k.band = -1; for (int b = 0; b < 5; b++) { int d = CAST[i].taste[b] - k.eq[b]; err += abs(d); most += std::max(CAST[i].taste[b], 6 - CAST[i].taste[b]); if (abs(d) > worst) { worst = abs(d); k.band = b; k.dir = d > 0 ? 1 : -1; } } k.lock = 100 - 100 * err / most; return std::max(-8, 6 - err); }
  void add(int i, int v) { c[i].chem = std::max(0, std::min(100, c[i].chem + v)); if (c[i].chem <= GHOST_AT && c[i].st == ST_MATCHED) c[i].st = ST_GHOSTED; }
  int reply(int i, int score) { int d = deliver(i); charge--; c[i].step++; add(i, score + d); return score + d; }
  int small(int i) { int d = deliver(i); charge--; c[i].talked++; add(i, d + 1); return d; }
  bool canAsk(int i) const { return i >= 0 && c[i].st == ST_MATCHED && c[i].step >= 4 && c[i].chem >= ASK_AT; }
  int venue(int i, int p) { charge -= DATE_COST; int v = p == CAST[i].love ? 10 : p == CAST[i].hate ? -12 : 2; add(i, v); return v; }
  void moment(int i, int score) { add(i, score == G ? 11 : score == O ? 2 : -12); }
  // 0 goes on, 1 steady, 2 eaten or similar
  int verdict(int i) { Chat& k = c[i]; if (k.st == ST_GHOSTED || k.chem < DOOM_AT) { k.st = ST_DOOMED; doomed |= 1ull << i; charge = 0; return 2; } k.dates++; if (k.dates >= 2 && k.chem >= STEADY_AT) { k.st = ST_STEADY; return 1; } return 0; }
  std::vector<std::string> sleep() {
    std::vector<std::string> n; day++; charge = CHARGES; if (day > NIGHTS) { over = true; return n; }
    for (int i = 0; i < NB; i++) if (c[i].st == ST_PENDING) { if (chance(60)) { match(i, false); n.push_back(std::string(CAST[i].name) + " liked you back while you slept."); } else { c[i].st = ST_PASSED; n.push_back(std::string(CAST[i].name) + " read your profile and did not reply."); } }
    fill(); return n;
  }
  void write(const char* path, float vol, float mus, int nb = NB) const; bool read(const char* path, float& vol, float& mus);
  int order(int who, int step, int slot) const { static const int P[6][3] = {{0, 1, 2}, {0, 2, 1}, {1, 0, 2}, {1, 2, 0}, {2, 0, 1}, {2, 1, 0}}; return P[(u32)(who * 7919 + step * 104729 + runs * 31 + 13) * 2654435761u >> 16 & 0xFFF ? ((u32)(who * 7919 + step * 104729 + runs * 31 + 13) * 2654435761u >> 16) % 6 : 0][slot]; }
};
static std::string savePath() { char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); std::string s = p; return s.substr(0, s.find_last_of("\\/") + 1) + "area69.sav"; }
void Game::write(const char* path, float vol, float mus, int nb) const {
  const Game& g = *this; FILE* f = fopen(path, "wb"); if (!f) return;
  fprintf(f, "AREA69 1\n%u %d %d %d %llu %llu %d %d %d %d %d %.3f %.3f\n%s\n%d", g.seed, g.day, g.charge, g.likes, g.loved, g.doomed, g.partner, g.runs, g.started, g.over, g.firstLike, vol, mus, g.handle.c_str(), (int)g.queue.size()); for (int q : g.queue) fprintf(f, " %d", q); fprintf(f, "\n");
  for (int i = 0; i < nb; i++) { auto& c = g.c[i]; fprintf(f, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", c.st, c.step, c.chem, c.dates, c.eq[0], c.eq[1], c.eq[2], c.eq[3], c.eq[4], c.lock, c.band, c.dir, c.talked, c.unread, (int)c.log.size()); for (auto& m : c.log) fprintf(f, "%d%s\n", m.who, m.s.c_str()); }
  fclose(f);
}
bool Game::read(const char* path, float& vol, float& mus) {
  Game& out = *this; FILE* f = fopen(path, "rb"); if (!f) return false; Game g; char ln[2048]; int st = 0, ov = 0, fl = 0, n = 0; bool ok = false;
  auto get = [&]() { if (!fgets(ln, sizeof ln, f)) return false; ln[strcspn(ln, "\r\n")] = 0; return true; };
  do {
    if (!get() || strcmp(ln, "AREA69 1") || !get()) break; float v, m; if (sscanf(ln, "%u %d %d %d %llu %llu %d %d %d %d %d %f %f", &g.seed, &g.day, &g.charge, &g.likes, &g.loved, &g.doomed, &g.partner, &g.runs, &st, &ov, &fl, &v, &m) != 13) break; g.started = st; g.over = ov; g.firstLike = fl;
    if (!get()) break; g.handle = ln; if (!get()) break; char* p = ln; n = strtol(p, &p, 10); for (int i = 0; i < n && i < NB; i++) { int q = strtol(p, &p, 10); if (q >= 0 && q < NB) g.queue.push_back(q); }
    ok = g.partner >= -1 && g.partner < NB && g.seed; for (auto& c : g.c) { int u = 0; n = 0; if (&c - g.c >= 12 && !get()) break; if ((&c - g.c < 12 && !get()) || sscanf(ln, "%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d", &c.st, &c.step, &c.chem, &c.dates, &c.eq[0], &c.eq[1], &c.eq[2], &c.eq[3], &c.eq[4], &c.lock, &c.band, &c.dir, &c.talked, &u, &n) != 15 || c.band < -1 || c.band > 4 || c.step < 0) { ok = false; break; } c.unread = u; for (int& e : c.eq) e = std::max(0, std::min(6, e)); for (int i = 0; i < n; i++) { if (!get() || !ln[0]) { ok = false; break; } c.log.push_back({std::max(0, std::min(2, ln[0] - '0')), ln + 1}); } if (!ok) break; }
    if (ok) { vol = v; mus = m; out = g; }
  } while (0);
  fclose(f); return ok;
}
static void saveGame(const Game& g, float vol, float mus) { if (!g_quiet) g.write(savePath().c_str(), vol, mus); }
static bool loadGame(Game& g, float& vol, float& mus) { return g.read(savePath().c_str(), vol, mus); }

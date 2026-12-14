// Shared bits every minigame uses: input, random numbers, the game registry, results/best scores, the save file,
// buttons, particles, backgrounds and the shared art (the four faces, card suits, casino symbols).
#pragma once
#include <vector>
#include <algorithm>

// ---- input (canvas coordinates) ----
struct Mouse { float x, y; bool down, pressed, released, rdown, rpressed; float wheel; };
static Mouse M;
static bool g_kd[256], g_kp[256];
static float g_time = 0;  // seconds since launch, for animation

// ---- random ----
static uint32_t g_rs = 0x2545F491u;
static inline uint32_t rnd32() { g_rs ^= g_rs << 13; g_rs ^= g_rs >> 17; g_rs ^= g_rs << 5; return g_rs; }
static inline float frand() { return (rnd32() >> 8) * (1.0f / 16777216.0f); }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }
static inline int irand(int n) { return n <= 0 ? 0 : (int)(rnd32() % (uint32_t)n); }
template <class T> static void shuffleV(T* a, int n) { for (int i = n - 1; i > 0; i--) { int j = irand(i + 1); T t = a[i]; a[i] = a[j]; a[j] = t; } }
// seeded generator for levels, so level N is always the same puzzle
struct Rng { uint32_t s; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } int i(int n) { return (int)(next() % (uint32_t)n); }
             float f() { return (next() >> 8) * (1.0f / 16777216.0f); } };
static inline Rng seeded(uint32_t a) { Rng r; r.s = a * 2654435761u + 0x9E3779B9u; if (!r.s) r.s = 1; for (int i = 0; i < 8; i++) r.next(); return r; }

static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float lerpf(float a, float b, float t) { return a + (b - a) * t; }
static inline bool inRect(float x, float y, float rx, float ry, float rw, float rh) { return x >= rx && y >= ry && x < rx + rw && y < ry + rh; }
static inline float dist(float ax, float ay, float bx, float by) { return sqrtf((ax - bx) * (ax - bx) + (ay - by) * (ay - by)); }
static inline float ease(float t) { t = clampf(t, 0, 1); return t * t * (3 - 2 * t); }
static inline float backOut(float t) { t = clampf(t, 0, 1); float c = 1.70158f; t -= 1; return 1 + t * t * ((c + 1) * t + c); }

// ---- games ----
enum { CAT_LEVELS, CAT_SCORE, CAT_REFLEX, CAT_CASINO, CAT_OTHER, NCAT };
static const char* CAT_NAME[NCAT] = {"LEVELS", "SCORE", "REFLEX", "CASINO", "OTHER"};
static const unsigned CAT_COL[NCAT] = {0x63C74D, 0xE43B44, 0x0099DB, 0xFEAE34, 0xB55088};
enum { B_NONE, B_HIGH, B_LOW, B_LEVEL, B_COINS };
enum { U_PTS, U_SEC, U_MS };
struct GameDef {
  const char* name; const char* how; int cat, best, unit, maxLevel; unsigned col;
  void (*start)(int level); void (*tick)(float dt); void (*icon)(float x, float y, float s);
};
static std::vector<GameDef>& games() { static std::vector<GameDef> g; return g; }
static int REG(GameDef g) { games().push_back(g); return (int)games().size() - 1; }

// ---- save ----
static const int MAXG = 40;
struct Save { uint32_t magic; float best[MAXG]; int lvl[MAXG]; int coins; int played[MAXG]; };
static Save g_save;
static char g_savePath[MAX_PATH];
static void saveWrite() { FILE* f = fopen(g_savePath, "wb"); if (f) { fwrite(&g_save, sizeof g_save, 1, f); fclose(f); } }
static void saveLoad() {
  GetModuleFileNameA(0, g_savePath, MAX_PATH);
  char* sl = strrchr(g_savePath, '\\'); if (sl) sl[1] = 0; else g_savePath[0] = 0;
  strcat(g_savePath, "fpts.sav");
  memset(&g_save, 0, sizeof g_save);
  FILE* f = fopen(g_savePath, "rb");
  if (f) { Save s; if (fread(&s, sizeof s, 1, f) == 1 && s.magic == 0xF9750001u) g_save = s; fclose(f); }
  if (g_save.magic != 0xF9750001u) { memset(&g_save, 0, sizeof g_save); g_save.magic = 0xF9750001u; g_save.coins = 100; }
  for (int i = 0; i < MAXG; i++) if (g_save.lvl[i] < 1) g_save.lvl[i] = 1;
}

// ---- results (set by games, shown by main.cpp) ----
enum { ST_MENU, ST_INTRO, ST_PLAY, ST_PAUSE, ST_RESULT };
enum { R_OVER, R_CLEAR, R_FAIL };
static int g_state = ST_MENU, g_cur = 0, g_level = 1;
static int g_result = R_OVER; static float g_resScore = 0, g_resT = 0; static bool g_newBest = false;
static char g_resMsg[128];

static const char* scoreStr(int gi, float v) {
  const GameDef& g = games()[gi];
  if (g.unit == U_SEC) return fmt("%.1f s", v);
  if (g.unit == U_MS) return fmt("%d ms", (int)(v + 0.5f));
  return fmt("%d", (int)(v + 0.5f));
}
static void finishCommon(int kind, const char* msg) {
  g_result = kind; g_resT = 0; g_state = ST_RESULT;
  snprintf(g_resMsg, sizeof g_resMsg, "%s", msg ? msg : "");
  g_save.played[g_cur]++;
  saveWrite();
}
static void gameOver(float score, const char* msg = 0) {
  const GameDef& g = games()[g_cur];
  g_resScore = score; g_newBest = false;
  float& b = g_save.best[g_cur];
  if (g.best == B_HIGH && score > b) { b = score; g_newBest = score > 0; }
  if (g.best == B_LOW && score > 0 && (b <= 0 || score < b)) { b = score; g_newBest = true; }
  if (g_newBest) jWin(); else jLose();
  finishCommon(R_OVER, msg);
}
static void levelClear(const char* msg = 0) {
  const GameDef& g = games()[g_cur];
  g_newBest = false;
  if (g_level + 1 > g_save.lvl[g_cur] && g_level < g.maxLevel) { g_save.lvl[g_cur] = g_level + 1; g_newBest = true; }
  if (g_level >= g.maxLevel && g_save.best[g_cur] < 1) { g_save.best[g_cur] = 1; g_newBest = true; }
  jClear();
  finishCommon(R_CLEAR, msg);
}
static void levelFail(const char* msg = 0) { g_newBest = false; jLose(); finishCommon(R_FAIL, msg); }

// ---- coins (casino) ----
static void addCoins(int n) { g_save.coins += n; if (g_save.coins < 0) g_save.coins = 0; saveWrite(); }

// ---- particles + popups ----
struct Part { float x, y, vx, vy, life, max, r; Col c; int kind; };
static std::vector<Part> g_parts;
struct Pop { float x, y, t; char s[32]; Col c; };
static std::vector<Pop> g_pops;
static void burst(float x, float y, Col c, int n, float spd = 260, float r = 5, int kind = 0) {
  for (int i = 0; i < n; i++) {
    float a = frand() * 2 * PI, s = spd * (0.3f + frand() * 0.7f);
    g_parts.push_back({x, y, cosf(a) * s, sinf(a) * s - spd * 0.3f, 0, 0.5f + frand() * 0.5f, r * (0.6f + frand() * 0.6f), c, kind});
  }
}
static void popText(float x, float y, const char* s, Col c) { Pop p; p.x = x; p.y = y; p.t = 0; p.c = c; snprintf(p.s, 32, "%s", s); g_pops.push_back(p); }
static void fxTick(float dt) {
  for (auto& p : g_parts) { p.life += dt; p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 600 * dt; p.vx *= 1 - dt * 1.5f; }
  g_parts.erase(std::remove_if(g_parts.begin(), g_parts.end(), [](const Part& p) { return p.life >= p.max; }), g_parts.end());
  for (auto& p : g_pops) p.t += dt;
  g_pops.erase(std::remove_if(g_pops.begin(), g_pops.end(), [](const Pop& p) { return p.t > 0.9f; }), g_pops.end());
}
static void fxDraw() {
  for (auto& p : g_parts) {
    float k = 1 - p.life / p.max;
    if (p.kind == 1) star(p.x, p.y, p.r * 1.6f * k + 1, withA(p.c, k), p.life * 6);
    else disc(p.x, p.y, p.r * k + 0.5f, withA(p.c, fminf(1, k * 2)));
  }
  for (auto& p : g_pops) {
    float a = p.t < 0.6f ? 1 : 1 - (p.t - 0.6f) / 0.3f;
    textS(p.x, p.y - 40 * ease(p.t / 0.9f) - 16, p.s, 30, withA(p.c, a), 1);
  }
}

// ---- UI ----
static bool button(float x, float y, float w, float h, const char* label, Col c, bool enabled = true, float size = 0) {
  bool hov = enabled && inRect(M.x, M.y, x, y, w, h);
  bool held = hov && M.down;
  Col cc = enabled ? (hov ? shade(c, 0.18f) : c) : hexc(E_GREY);
  float lip = 8, dy = held ? 6 : 0;
  rbox(x - 4, y - 4, w + 8, h + lip + 8, 14, hexc(E_DARK));
  rbox(x, y + lip, w, h, 10, shade(cc, -0.45f));
  rbox(x, y + dy, w, h, 10, cc);
  rbox(x + 8, y + dy + 4, w - 16, 4, 2, withA(WHITE, enabled ? 0.45f : 0.2f));
  if (size <= 0) size = h * 0.5f;
  size = fitSize(label, size, w - 16);
  textS(x + w / 2, y + dy + (h - size) / 2, label, size, enabled ? WHITE : hexc(E_PALE), 1);
  if (hov && M.pressed) { sClick(); return true; }
  return false;
}
// moving diagonal pattern of rounded squares, the handheld menu wallpaper
static void bgPattern(Col a, Col b, float speed = 20) {
  rectF(0, 0, LW, LH, a);
  float off = fmodf(g_time * speed, 96);
  for (int y = -1; y < 9; y++)
    for (int x = -1; x < 12; x++) {
      if ((x + y) & 1) continue;
      rbox(x * 96 + off - 48 + 20, y * 96 + off - 48 + 20, 56, 56, 8, b);
    }
}
static void hud(const char* l, const char* m, const char* r, Col c) {
  Col bar = shade(c, -0.5f);
  rectF(0, 0, LW, 60, bar);
  rectF(0, 60, LW, 4, hexc(E_DARK));
  rectF(0, 52, LW, 8, shade(bar, -0.3f));
  for (int i = 0; i < 20; i++) rectF(i * 48 + fmodf(g_time * 20, 48) - 48, 52, 24, 8, shade(bar, -0.15f));
  if (l) textS(20, 10, l, fitSize(l, 32, m ? 300 : 520), WHITE, 0);
  if (m) textS(LW / 2, 10, m, 32, hexc(E_YELLOW), 1);
  if (r) textS(LW - 20, 10, r, 32, WHITE, 2);
}
// timer bar under the HUD
static void timeBar(float frac, Col c) {
  frac = clampf(frac, 0, 1);
  rbox(20, 70, LW - 40, 14, 4, hexc(E_DARK));
  if (frac > 0) rbox(22, 72, (LW - 44) * frac, 10, 3, frac < 0.25f && fmodf(g_time, 0.4f) < 0.2f ? hexc(E_RED) : c);
}

// ---- shared art ----
// The four "faces" (original characters): 0 Bop (red cap, moustache), 1 Zed (tall, green hat, glasses),
// 2 Grub (wide, yellow, toothy grin), 3 Pip (blue one-eyed alien with an antenna).
static const char* FACE_NAME[4] = {"BOP", "ZED", "GRUB", "PIP"};
static void eye(float x, float y, float r, float look = 0) {
  ellipse(x, y, r * 0.75f, r, WHITE);
  disc(x + look * r * 0.3f, y + r * 0.15f, r * 0.42f, INK);
  disc(x + look * r * 0.3f - r * 0.15f, y - r * 0.05f, r * 0.14f, WHITE);
}
static void drawFace(int id, float x, float y, float s, float look = 0) {
  Col outl = rgba(0.1f, 0.08f, 0.12f);
  switch (id) {
    case 0: {  // Bop
      Col skin = hexc(0xF6C08E), cap0 = hexc(0xE53935);
      disc(x, y + s * 0.08f, s * 0.86f, outl);
      disc(x, y + s * 0.08f, s * 0.8f, skin);
      ellipse(x, y - s * 0.42f, s * 0.82f, s * 0.5f, outl);
      ellipse(x, y - s * 0.42f, s * 0.76f, s * 0.44f, cap0);
      rectF(x - s * 0.9f, y - s * 0.38f, s * 1.8f, s * 0.2f, outl);
      rectF(x - s * 0.86f, y - s * 0.35f, s * 1.72f, s * 0.13f, shade(cap0, -0.2f));
      disc(x, y - s * 0.58f, s * 0.18f, WHITE);
      eye(x - s * 0.28f, y - s * 0.05f, s * 0.2f, look); eye(x + s * 0.28f, y - s * 0.05f, s * 0.2f, look);
      disc(x, y + s * 0.22f, s * 0.2f, shade(skin, -0.15f));
      ellipse(x - s * 0.22f, y + s * 0.42f, s * 0.26f, s * 0.13f, hexc(0x4A2B1A));
      ellipse(x + s * 0.22f, y + s * 0.42f, s * 0.26f, s * 0.13f, hexc(0x4A2B1A));
    } break;
    case 1: {  // Zed
      Col skin = hexc(0xC9E6B5), hat = hexc(0x2E9E4F);
      ellipse(x, y + s * 0.12f, s * 0.68f, s * 0.9f, outl);
      ellipse(x, y + s * 0.12f, s * 0.62f, s * 0.84f, skin);
      rbox(x - s * 0.45f, y - s * 1.05f, s * 0.9f, s * 0.6f, s * 0.15f, outl);
      rbox(x - s * 0.4f, y - s * 1.0f, s * 0.8f, s * 0.52f, s * 0.12f, hat);
      rectF(x - s * 0.8f, y - s * 0.52f, s * 1.6f, s * 0.16f, outl);
      rectF(x - s * 0.76f, y - s * 0.49f, s * 1.52f, s * 0.1f, shade(hat, -0.25f));
      eye(x - s * 0.24f, y - s * 0.1f, s * 0.16f, look); eye(x + s * 0.24f, y - s * 0.1f, s * 0.16f, look);
      ring(x - s * 0.24f, y - s * 0.08f, s * 0.22f, s * 0.06f, outl); ring(x + s * 0.24f, y - s * 0.08f, s * 0.22f, s * 0.06f, outl);
      line(x - s * 0.04f, y - s * 0.08f, x + s * 0.04f, y - s * 0.08f, s * 0.06f, outl);
      ellipse(x, y + s * 0.22f, s * 0.1f, s * 0.2f, shade(skin, -0.18f));
      line(x - s * 0.18f, y + s * 0.56f, x + s * 0.18f, y + s * 0.56f, s * 0.08f, outl);
    } break;
    case 2: {  // Grub
      Col skin = hexc(0xF5D547), band = hexc(0x8E3FC9);
      ellipse(x, y + s * 0.1f, s * 0.98f, s * 0.78f, outl);
      ellipse(x, y + s * 0.1f, s * 0.92f, s * 0.72f, skin);
      ellipse(x, y - s * 0.38f, s * 0.8f, s * 0.24f, band);
      disc(x + s * 0.8f, y - s * 0.4f, s * 0.14f, band);
      eye(x - s * 0.32f, y - s * 0.12f, s * 0.15f, look); eye(x + s * 0.32f, y - s * 0.12f, s * 0.15f, look);
      line(x - s * 0.5f, y - s * 0.32f, x - s * 0.16f, y - s * 0.24f, s * 0.08f, outl);
      line(x + s * 0.5f, y - s * 0.32f, x + s * 0.16f, y - s * 0.24f, s * 0.08f, outl);
      rbox(x - s * 0.5f, y + s * 0.18f, s * 1.0f, s * 0.36f, s * 0.16f, outl);
      rbox(x - s * 0.44f, y + s * 0.22f, s * 0.88f, s * 0.28f, s * 0.12f, WHITE);
      for (int i = 1; i < 5; i++) line(x - s * 0.44f + i * s * 0.176f, y + s * 0.23f, x - s * 0.44f + i * s * 0.176f, y + s * 0.49f, s * 0.03f, outl);
      line(x - s * 0.44f, y + s * 0.36f, x + s * 0.44f, y + s * 0.36f, s * 0.03f, outl);
    } break;
    default: {  // Pip
      Col skin = hexc(0x5BB8F0);
      line(x, y - s * 0.7f, x + s * 0.2f, y - s * 1.05f, s * 0.08f, outl);
      disc(x + s * 0.2f, y - s * 1.08f, s * 0.15f, hexc(0xFF6FA8));
      disc(x, y, s * 0.82f, outl);
      disc(x, y, s * 0.76f, skin);
      ellipse(x - s * 0.55f, y + s * 0.15f, s * 0.12f, s * 0.08f, hexc(0xFF9EC4, 0.8f));
      ellipse(x + s * 0.55f, y + s * 0.15f, s * 0.12f, s * 0.08f, hexc(0xFF9EC4, 0.8f));
      disc(x, y - s * 0.12f, s * 0.38f, outl);
      eye(x, y - s * 0.12f, s * 0.32f, look);
      arc(x, y + s * 0.18f, s * 0.26f, 0.5f, PI - 0.5f, s * 0.08f, outl);
    }
  }
}

// casino symbols: 0 leaf, 1 moon, 2 heart, 3 gem, 4 crown, 5 star, 6 seven
static const unsigned SYM_COL[7] = {0x43B649, 0x9FB4FF, 0xE8364A, 0x2BC8D8, 0xF0B323, 0xFFD43B, 0xE53935};
static void drawSym(int k, float x, float y, float r) {
  Col c = hexc(SYM_COL[k]), d = shade(c, -0.35f);
  switch (k) {
    case 0:
      ellipse(x, y, r * 0.55f, r * 0.85f, d); ellipse(x, y - r * 0.03f, r * 0.48f, r * 0.78f, c);
      line(x, y - r * 0.6f, x, y + r * 0.95f, r * 0.09f, d);
      for (int i = 0; i < 3; i++) { float yy = y - r * 0.35f + i * r * 0.3f; line(x, yy + r * 0.1f, x - r * 0.3f, yy - r * 0.1f, r * 0.06f, d); line(x, yy + r * 0.1f, x + r * 0.3f, yy - r * 0.1f, r * 0.06f, d); }
      break;
    case 1:
      disc(x, y, r * 0.85f, d); disc(x, y, r * 0.78f, c); disc(x + r * 0.4f, y - r * 0.25f, r * 0.68f, WHITE);
      break;
    case 2: heart(x, y + r * 0.05f, r * 0.9f, d); heart(x, y, r * 0.8f, c); disc(x - r * 0.4f, y - r * 0.35f, r * 0.15f, withA(WHITE, 0.7f)); break;
    case 3:
      diamond(x, y, r * 0.8f, r * 0.95f, d); diamond(x, y, r * 0.7f, r * 0.85f, c);
      tri(x, y - r * 0.85f, x + r * 0.35f, y - r * 0.1f, x - r * 0.35f, y - r * 0.1f, shade(c, 0.4f));
      break;
    case 4:
      tri(x - r * 0.8f, y + r * 0.5f, x - r * 0.8f, y - r * 0.6f, x - r * 0.2f, y, c);
      tri(x + r * 0.8f, y + r * 0.5f, x + r * 0.8f, y - r * 0.6f, x + r * 0.2f, y, c);
      tri(x - r * 0.45f, y, x, y - r * 0.8f, x + r * 0.45f, y, c);
      rectF(x - r * 0.8f, y - r * 0.05f, r * 1.6f, r * 0.6f, c);
      rectF(x - r * 0.8f, y + r * 0.42f, r * 1.6f, r * 0.18f, d);
      disc(x, y - r * 0.8f, r * 0.12f, hexc(0xE8364A)); disc(x - r * 0.8f, y - r * 0.6f, r * 0.1f, d); disc(x + r * 0.8f, y - r * 0.6f, r * 0.1f, d);
      disc(x, y + r * 0.2f, r * 0.13f, hexc(0x2BC8D8));
      break;
    case 5: star(x, y + r * 0.06f, r * 0.98f, d); star(x, y, r * 0.9f, c); break;
    default:
      text(x + r * 0.06f, y - r * 0.92f + r * 0.08f, "7", r * 1.8f, d, 1, 0.15f);
      text(x, y - r * 0.92f, "7", r * 1.8f, c, 1, 0.15f);
  }
}

// playing cards: suit 0 spade 1 heart 2 diamond 3 club; rank 1..13
static void suitShape(float x, float y, float r, int suit) {
  Col red = hexc(0xD62839), blk = INK;
  switch (suit) {
    case 0:
      disc(x - r * 0.45f, y + r * 0.15f, r * 0.5f, blk); disc(x + r * 0.45f, y + r * 0.15f, r * 0.5f, blk);
      tri(x - r * 0.93f, y + r * 0.1f, x + r * 0.93f, y + r * 0.1f, x, y - r * 0.9f, blk);
      tri(x, y + r * 0.2f, x - r * 0.35f, y + r * 0.9f, x + r * 0.35f, y + r * 0.9f, blk);
      break;
    case 1: heart(x, y - r * 0.05f, r * 0.9f, red); break;
    case 2: diamond(x, y, r * 0.7f, r * 0.95f, red); break;
    default:
      disc(x, y - r * 0.42f, r * 0.42f, blk); disc(x - r * 0.45f, y + r * 0.12f, r * 0.42f, blk); disc(x + r * 0.45f, y + r * 0.12f, r * 0.42f, blk);
      tri(x, y, x - r * 0.35f, y + r * 0.9f, x + r * 0.35f, y + r * 0.9f, blk);
  }
}
static const char* RANKS[14] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
static void drawCard(float x, float y, float w, float h, int rank, int suit, bool up, float lift = 0) {
  y -= lift;
  rbox(x + 3, y + 5, w, h, 10, withA(BLACK, 0.3f));
  if (!up) {
    rbox(x, y, w, h, 10, WHITE);
    rbox(x + 5, y + 5, w - 10, h - 10, 7, hexc(0x2D5BD1));
    for (int i = 0; i < 4; i++) diamond(x + w / 2, y + h * (0.2f + i * 0.2f), w * 0.2f, h * 0.08f, hexc(0x5E86F0));
    return;
  }
  rbox(x, y, w, h, 10, WHITE);
  rbox(x, y, w, h, 10, rgba(0.8f, 0.8f, 0.85f), true);
  Col c = (suit == 1 || suit == 2) ? hexc(0xD62839) : INK;
  text(x + 8, y + 4, RANKS[rank], w * 0.3f, c, 0, 0.1f);
  suitShape(x + 8 + w * 0.09f, y + w * 0.45f, w * 0.09f, suit);
  if (rank >= 11) {
    rbox(x + w * 0.22f, y + h * 0.26f, w * 0.56f, h * 0.56f, 8, (suit == 1 || suit == 2) ? hexc(0xFCE1E4) : hexc(0xE1E6FC));
    drawFace(rank == 11 ? 1 : rank == 12 ? 3 : 0, x + w / 2, y + h * 0.56f, w * 0.18f);
    text(x + w * 0.5f, y + h * 0.3f - 6, RANKS[rank], w * 0.18f, c, 1, 0.1f);
  } else suitShape(x + w / 2, y + h * 0.55f, w * 0.26f, suit);
}

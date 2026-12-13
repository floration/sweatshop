// beamr game logic + drawing.
// You are the pen in an endless dot-to-dot. Every dot you connect extends the ink line, and the line is a fuse: the
// rot started at the source (dot 1) and crawls along your line toward you. It also bleeds out of the line into the
// world (a cellular field). Loop the pen around landmarks to seal them (they ward off the rot and knock it back),
// loop around spores to kill them, loop around rot to burn it away.
#pragma once
#include <vector>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include "draw.h"
#include "audio.h"

// ---------------------------------------------------------------- math
struct V2 { float x, y; };
static inline V2 operator+(V2 a, V2 b) { return {a.x + b.x, a.y + b.y}; }
static inline V2 operator-(V2 a, V2 b) { return {a.x - b.x, a.y - b.y}; }
static inline V2 operator*(V2 a, float s) { return {a.x * s, a.y * s}; }
static inline float dot2(V2 a, V2 b) { return a.x * b.x + a.y * b.y; }
static inline float len(V2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static inline V2 norm(V2 a) { float l = len(a); return l > 1e-6f ? a * (1.0f / l) : V2{0, 0}; }
static inline V2 perp(V2 a) { return {-a.y, a.x}; }
static inline V2 lerp2(V2 a, V2 b, float t) { return a + (b - a) * t; }
static inline V2 dirv(float a) { return {cosf(a), sinf(a)}; }
static inline float clampf(float x, float a, float b) { return x < a ? a : (x > b ? b : x); }
static inline float smooth01(float x) { x = clampf(x, 0, 1); return x * x * (3 - 2 * x); }

static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rnd() >> 8) * (1.0f / 16777216.0f); }
static inline float frange(float a, float b) { return a + (b - a) * frand(); }

// same noise as post.frag, so the CPU knows where the rot's visible edge really is
static inline float fractf(float x) { return x - floorf(x); }
static float ghash(float px, float py) {
  px = fractf(px * 123.34f); py = fractf(py * 456.21f);
  float d = px * (px + 45.32f) + py * (py + 45.32f);
  px += d; py += d;
  return fractf(px * py);
}
static float gvnoise(float x, float y) {
  float ix = floorf(x), iy = floorf(y), fx = x - ix, fy = y - iy;
  float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
  float a = ghash(ix, iy), b = ghash(ix + 1, iy), c = ghash(ix, iy + 1), d = ghash(ix + 1, iy + 1);
  return (a + (b - a) * ux) + ((c + (d - c) * ux) - (a + (b - a) * ux)) * uy;
}
static float gfbm(float x, float y) {
  float s = 0, m = 0.5f;
  for (int i = 0; i < 4; i++) { s += gvnoise(x, y) * m; x = x * 2.03f + 17.1f; y = y * 2.03f + 9.7f; m *= 0.5f; }
  return s;
}

// ---------------------------------------------------------------- infection field
static const float CELL = 14.0f;
static const int FN = 256;
static const float SPAN = CELL * FN;
static float F[FN * FN], G2[FN * FN], RES[FN * FN];
static uint8_t g_fieldTex[FN * FN];
static int g_fox = INT_MIN, g_foy = INT_MIN;

static inline int wrapi(int g) { return g & (FN - 1); }
static inline int floorDiv(float x) { return (int)floorf(x / CELL); }
static float resistAt(int gx, int gy) {
  float a = gvnoise(gx * 0.11f, gy * 0.11f), b = gvnoise(gx * 0.37f + 50, gy * 0.37f - 20), h = ghash(gx * 0.137f, gy * 0.291f);
  float r = a * 0.6f + b * 0.3f + h * 0.25f;
  r = clampf((r - 0.25f) * 1.6f, 0.02f, 1.0f);
  return r * r;
}
static inline bool inWin(int gx, int gy) { return gx >= g_fox && gx < g_fox + FN && gy >= g_foy && gy < g_foy + FN; }
static inline int gxOf(int tx) { return g_fox + ((tx - g_fox) & (FN - 1)); }
static inline int gyOf(int ty) { return g_foy + ((ty - g_foy) & (FN - 1)); }

static void fieldRecenter(V2 c, bool force) {
  int nox = floorDiv(c.x) - FN / 2, noy = floorDiv(c.y) - FN / 2;
  if (!force && nox == g_fox && noy == g_foy) return;
  int ox = g_fox, oy = g_foy;
  g_fox = nox; g_foy = noy;
  if (force || ox == INT_MIN || abs(nox - ox) >= FN || abs(noy - oy) >= FN) {
    for (int ty = 0; ty < FN; ty++)
      for (int tx = 0; tx < FN; tx++) { F[ty * FN + tx] = 0; RES[ty * FN + tx] = resistAt(gxOf(tx), gyOf(ty)); }
    return;
  }
  // newly exposed columns / rows get cleared and their resistance computed
  int c0 = nox > ox ? ox + FN : nox, c1 = nox > ox ? nox + FN : ox;
  for (int gx = c0; gx < c1; gx++) {
    int tx = wrapi(gx);
    for (int ty = 0; ty < FN; ty++) { F[ty * FN + tx] = 0; RES[ty * FN + tx] = resistAt(gx, gyOf(ty)); }
  }
  int r0 = noy > oy ? oy + FN : noy, r1 = noy > oy ? noy + FN : oy;
  for (int gy = r0; gy < r1; gy++) {
    int ty = wrapi(gy);
    for (int tx = 0; tx < FN; tx++) { F[ty * FN + tx] = 0; RES[ty * FN + tx] = resistAt(gxOf(tx), gy); }
  }
}
static inline float& cellRef(int gx, int gy) { return F[wrapi(gy) * FN + wrapi(gx)]; }
static void stamp(V2 p, float v, int rad = 0) {
  int gx = floorDiv(p.x), gy = floorDiv(p.y);
  for (int y = gy - rad; y <= gy + rad; y++)
    for (int x = gx - rad; x <= gx + rad; x++) {
      if (!inWin(x, y)) continue;
      if (rad && (x - gx) * (x - gx) + (y - gy) * (y - gy) > rad * rad) continue;
      float& f = cellRef(x, y); if (f < v) f = v;
    }
}
// bilinear like the GPU sampler (texel centres at (i+0.5)*CELL)
static float fieldRaw(V2 p) {
  float u = p.x / CELL - 0.5f, v = p.y / CELL - 0.5f;
  int x0 = (int)floorf(u), y0 = (int)floorf(v);
  float fx = u - x0, fy = v - y0;
  float s[4];
  for (int k = 0; k < 4; k++) {
    int x = x0 + (k & 1), y = y0 + (k >> 1);
    s[k] = inWin(x, y) ? cellRef(x, y) : 0;
  }
  return (s[0] + (s[1] - s[0]) * fx) + ((s[2] + (s[3] - s[2]) * fx) - (s[0] + (s[1] - s[0]) * fx)) * fy;
}
// the value whose 0.075 contour is the visible edge (time only matters a little: the warp drifts slowly)
static float fieldVis(V2 p, float time) {
  float n1 = gfbm(p.x * 0.010f, p.y * 0.010f + time * 0.04f);
  float n2 = gfbm(p.x * 0.027f - time * 0.07f, p.y * 0.027f);
  V2 w = {(n1 - 0.5f) * 46.0f, (n2 - 0.5f) * 46.0f};
  return fieldRaw(p + w) + (n2 - 0.5f) * 0.10f;
}

// ---------------------------------------------------------------- game state
enum { ST_TITLE, ST_PLAY, ST_DEAD };
enum { D_PENDING, D_DONE, D_LOST };
enum { L_IDLE, L_SEALED, L_LOST };
static const float DOT_HIT = 28, SEAL_R = 215, LM_LOOP_R = 64, PEN_SPEED = 430;
static const char* LM_NAMES[7] = {"LIGHTHOUSE", "OLD OAK", "HOMESTEAD", "WINDMILL", "OBSERVATORY", "RADIO MAST", "CHAPEL"};

struct Dot { V2 p; int num, state; float t; bool inf; int fig = -1; bool closes = false; };
// a figure: a run of dots that traces a picture; closing it makes a permanent ward
enum { F_DRAWING, F_DONE, F_BROKEN };
struct Figure { std::vector<V2> pts; V2 c; float R; int type, state, first, last; float t; bool ann = false; };
static const Col GOLD_C = {1.0f, 0.82f, 0.42f, 1};
// a tendril that lashes out of the rot at the pen: telegraph, strike, hold, retract
struct Grasp { V2 o, tip; float t; bool grazed = false; };
// perks offered in drafts (after every picture and every boss)
enum { P_SWIFT, P_TAIL, P_TWIN, P_SHIELD, P_POCKETS, P_FLOW, P_SCORCH, P_BURN, P_MAGNET, P_HUNTER, P_STILL, P_GOLDEN, NPERK };
struct PerkDef { const char* name; const char* desc; const char* desc2; int max; };
static const PerkDef PERKS[NPERK] = {
  {"SWIFT NIB", "the pen moves 9% faster", "", 3},
  {"LONG TAIL", "your loop trail lasts longer", "so bigger loops are easy", 2},
  {"TWIN DASH", "+1 dash charge", "", 2},
  {"INK SHIELD", "survive one death", "re-pick it once it breaks", 1},
  {"DEEP POCKETS", "+1 max eraser", "and refill them all", 2},
  {"FLOW STATE", "flow lasts 35% longer", "between dots", 2},
  {"SCORCHED LOOPS", "every loop that catches", "something knocks the rot back", 1},
  {"BURNING DASH", "dashing burns rot", "and kills spores you touch", 1},
  {"MAGNET NIB", "dots snap to you", "from much further away", 1},
  {"SPORE HUNTER", "every 3 kills", "gives an eraser", 1},
  {"STILL HEART", "the rot crawls 10% slower", "", 2},
  {"GOLDEN TOUCH", "sealing a landmark", "gives an eraser too", 1},
};
static const char* CHAPTERS[6] = {"THE BLANK PAGE", "SEPIA", "THE VIOLET HOUR", "DEEP WATER", "BONE", "THE LAST PAGE"};
static const char* ROMAN[6] = {"I", "II", "III", "IV", "V", "VI"};
static const float CH_BG[6][3] = {{0.050f, 0.058f, 0.082f}, {0.075f, 0.058f, 0.042f}, {0.062f, 0.042f, 0.085f},
                                  {0.030f, 0.066f, 0.075f}, {0.095f, 0.092f, 0.088f}, {0.040f, 0.018f, 0.022f}};
static const float CH_GRID[6][3] = {{0.09f, 0.11f, 0.15f}, {0.16f, 0.12f, 0.08f}, {0.13f, 0.09f, 0.17f},
                                    {0.06f, 0.14f, 0.15f}, {0.17f, 0.16f, 0.15f}, {0.14f, 0.05f, 0.06f}};
static const int NFIG = 8;
static const char* FIG_NAMES[NFIG] = {"TRIANGLE", "SQUARE", "STAR", "HOUSE", "DIAMOND", "HEART", "HEXAGON", "FISH"};
static std::vector<V2> figTemplate(int type) {
  std::vector<V2> p;
  auto ring = [&](int n, float a0) { for (int i = 0; i < n; i++) p.push_back(dirv(a0 + i * 2 * PI / n)); };
  switch (type) {
    case 0: ring(3, -PI / 2); break;
    case 1: p = {{-0.72f, -0.72f}, {0.72f, -0.72f}, {0.72f, 0.72f}, {-0.72f, 0.72f}}; break;
    case 2: for (int i = 0; i < 5; i++) p.push_back(dirv(-PI / 2 + (i * 2 % 5) * 2 * PI / 5)); break;
    case 3: p = {{-0.7f, 0.8f}, {0.7f, 0.8f}, {0.7f, -0.1f}, {0, -0.85f}, {-0.7f, -0.1f}}; break;
    case 4: p = {{0, -1}, {0.6f, 0}, {0, 1}, {-0.6f, 0}}; break;
    case 5: p = {{0, 0.9f}, {-0.85f, 0.05f}, {-0.78f, -0.55f}, {-0.38f, -0.82f}, {0, -0.45f}, {0.38f, -0.82f}, {0.78f, -0.55f}, {0.85f, 0.05f}}; break;
    case 6: ring(6, 0); break;
    default: p = {{1, 0}, {0.3f, -0.5f}, {-0.4f, -0.32f}, {-1, -0.62f}, {-0.75f, 0}, {-1, 0.62f}, {-0.4f, 0.32f}, {0.3f, 0.5f}}; break;
  }
  return p;
}
struct Landmark { V2 p; int type, state; float t, seed; };
struct Spore { V2 p, v; float t, seed, dep; };
struct TrailPt { V2 p; float t; };
struct Particle { V2 p, v; float life, max, r; Col c; bool over; };
struct LoopFx { std::vector<V2> pts; float t; };
struct Msg { char s[64]; float t, dur; int kind; };

struct Game {
  int state = ST_TITLE;
  float time = 0, clock = 0, stateT = 0;
  V2 pen{0, 0}, penV{0, 0}, cam{0, 0}, aim{0, 0};
  float userZoom = 1, ppu = 1;
  float dashT = 0, dashCD = 0, invuln = 0;
  std::vector<Dot> dots; int nextIdx = 1, dotsGen = 0; float heading = 0;
  std::vector<V2> line; std::vector<float> cum; std::vector<int> lineDot; int infLine = 0;
  float infDist = 0, infSpeed = 0, infPause = 0; bool infOn = false;
  std::vector<Landmark> lms;
  std::vector<Spore> spores;
  std::vector<TrailPt> trail;
  std::vector<Particle> parts;
  std::vector<LoopFx> loops;
  std::vector<Msg> msgs;
  int score = 0, best = 0, dotsDone = 0, sealedN = 0, killed = 0, lostLm = 0;
  float danger = 0, heartT = 0, sinceLub = 9, sinceDub = 9, dubIn = -1, shake = 0, glitch = 0, flash = 0, redFlash = 0;
  float deathT = 0; const char* cause = "";
  float sporeT = 0, fieldAcc = 0, whisperT = 3, beat = 0;
  bool firstLm = true, firstSpore = true, firstFig = true, firstGrasp = true;
  int nextScary = 10;
  // figures
  std::vector<Figure> figs; std::vector<Dot> figQueue; int nextFigAt = 7;
  // flow combo
  int combo = 0; float flowLeft = 0, flowMax = 1;
  // rot behaviour
  float surgeT = 32, surgeWarn = 0, surgeOn = 0, graspT = 0;
  std::vector<Grasp> grasps;
  // eraser charges
  int erasers = 1; float eraseFx = 0; V2 eraseAt{0, 0};
  // perks + drafting
  int perk[16] = {}; bool drafting = false; float draftT = 0, draftIn = -1; int choice[3] = {0, 1, 2}, hover = -1; int kills3 = 0;
  int dashCharges = 1; bool shield = false;
  // the boss
  bool bossOn = false; V2 bossP{0, 0}, bossV{0, 0}; int bossHp = 0, bossN = 0, nextBossAt = 32; float bossT = 0, bossStun = 0, bossFire = 2, bossHit = 0;
  // chapters
  int chapter = 0; float chapterT = 99; float bg[3] = {0.050f, 0.058f, 0.082f}, grid[3] = {0.09f, 0.11f, 0.15f};
  // juice
  float slowT = 0; int nearMiss = 0;
  // music
  float musT = 0; int musStep = 0;
};
static Game g;
static float g_W = 1600, g_H = 900;
static inline float vtime() { return fmodf(g.clock, 1000.0f); }  // the time the post shader sees

static inline float trailLife() { return 2.4f + 0.9f * g.perk[P_TAIL]; }
static inline int maxErasers() { return 3 + g.perk[P_POCKETS]; }
static inline int maxDash() { return 1 + g.perk[P_TWIN]; }
static void gainEraser() { if (g.erasers < maxErasers()) g.erasers++; }

// ---------------------------------------------------------------- persistence
static void savePath(char* out, int n) {
  GetModuleFileNameA(0, out, n);
  char* s = strrchr(out, '\\'); if (s) s[1] = 0; else out[0] = 0;
  strcat(out, "beamr.sav");
}
static void loadBest() { char p[MAX_PATH]; savePath(p, MAX_PATH); FILE* f = fopen(p, "r"); if (f) { if (fscanf(f, "%d", &g.best) != 1) g.best = 0; fclose(f); } }
static void saveBest() { char p[MAX_PATH]; savePath(p, MAX_PATH); FILE* f = fopen(p, "w"); if (f) { fprintf(f, "%d\n", g.best); fclose(f); } }

// ---------------------------------------------------------------- helpers
static void message(const char* s, int kind, float dur = 2.6f) {
  Msg m; strncpy(m.s, s, 63); m.s[63] = 0; m.t = 0; m.dur = dur; m.kind = kind;
  if (g.msgs.size() > 3) g.msgs.erase(g.msgs.begin());
  g.msgs.push_back(m);
  if (kind == 1) { g.glitch = fmaxf(g.glitch, 0.8f); sfx(90, 40, 0.9f, 0.35f, W_SAW, 0.01f); sfx(3000, 400, 0.5f, 0.12f, W_NOISE, 0.002f); }
}
static void burst(V2 p, int n, Col c, float sp, float life, float r, bool over = false) {
  for (int i = 0; i < n; i++) {
    float a = frand() * 2 * PI, s = sp * (0.3f + 0.7f * frand());
    g.parts.push_back({p, dirv(a) * s, 0, life * (0.6f + 0.4f * frand()), r * (0.6f + 0.6f * frand()), c, over});
  }
}
static float penFuse() { return g.cum.back() + len(g.pen - g.line.back()); }
static V2 pointAt(float d) {
  if (d <= 0) return g.line[0];
  if (d >= g.cum.back()) {
    float tl = len(g.pen - g.line.back());
    if (tl < 1e-3f) return g.line.back();
    return lerp2(g.line.back(), g.pen, clampf((d - g.cum.back()) / tl, 0, 1));
  }
  int lo = 0, hi = (int)g.cum.size() - 1;
  while (hi - lo > 1) { int m = (lo + hi) / 2; if (g.cum[m] <= d) lo = m; else hi = m; }
  float sl = g.cum[hi] - g.cum[lo];
  return lerp2(g.line[lo], g.line[hi], sl > 0 ? (d - g.cum[lo]) / sl : 0);
}
static bool pointInPoly(V2 p, const std::vector<V2>& poly) {
  bool in = false;
  for (size_t i = 0, j = poly.size() - 1; i < poly.size(); j = i++) {
    const V2 &a = poly[i], &b = poly[j];
    if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x) in = !in;
  }
  return in;
}
// non-zero winding (so a star counts as filled)
static bool pointInPolyNZ(V2 p, const std::vector<V2>& poly) {
  int w = 0;
  for (size_t i = 0; i < poly.size(); i++) {
    V2 a = poly[i], b = poly[(i + 1) % poly.size()];
    float cr = (b.x - a.x) * (p.y - a.y) - (p.x - a.x) * (b.y - a.y);
    if (a.y <= p.y) { if (b.y > p.y && cr > 0) w++; }
    else if (b.y <= p.y && cr < 0) w--;
  }
  return w != 0;
}
static float segDist(V2 p, V2 a, V2 b) {
  V2 ab = b - a; float l2 = dot2(ab, ab);
  float t = l2 > 0 ? clampf(dot2(p - a, ab) / l2, 0, 1) : 0;
  return len(p - (a + ab * t));
}
static bool inWard(V2 p) {
  for (auto& f : g.figs) if (f.state == F_DONE && len(p - f.c) < f.R * 1.2f && pointInPolyNZ(p, f.pts)) return true;
  return false;
}
static bool segHit(V2 a, V2 b, V2 c, V2 d, V2& out) {
  V2 r = b - a, s = d - c;
  float den = r.x * s.y - r.y * s.x;
  if (fabsf(den) < 1e-6f) return false;
  V2 ca = c - a;
  float t = (ca.x * s.y - ca.y * s.x) / den, u = (ca.x * r.y - ca.y * r.x) / den;
  if (t < 0 || t > 1 || u < 0 || u > 1) return false;
  out = a + r * t;
  return true;
}

// ---------------------------------------------------------------- world generation
static void spawnLandmark(V2 a, V2 b) {
  V2 mid = lerp2(a, b, 0.5f), n = perp(norm(b - a));
  if (frand() < 0.5f) n = n * -1;
  V2 p = mid + n * frange(165, 205);
  for (int i = (int)g.dots.size() - 1; i >= 0 && i > (int)g.dots.size() - 20; i--)
    if (len(g.dots[i].p - p) < 95) return;
  for (auto& l : g.lms) if (len(l.p - p) < 300) return;
  Landmark l; l.p = p; l.type = (int)(rnd() % 7); l.state = L_IDLE; l.t = 0; l.seed = frand() * 100;
  g.lms.push_back(l);
}
static void genDot() {
  if (!g.figQueue.empty()) {
    Dot d = g.figQueue.front(); g.figQueue.erase(g.figQueue.begin());
    d.num = (int)g.dots.size() + 1;
    g.dots.push_back(d);
    Figure& f = g.figs[d.fig];
    if (d.closes) { f.last = (int)g.dots.size() - 1; g.heading = atan2f(d.p.y - f.c.y, d.p.x - f.c.x); }
    else if (f.first < 0) f.first = (int)g.dots.size() - 1;
    return;
  }
  V2 last = g.dots.back().p;
  if (g.dotsGen >= g.nextFigAt) {
    // try to lay out a picture ahead: its first point faces us, ~230 units away
    int type = (int)(rnd() % NFIG);
    std::vector<V2> tp = figTemplate(type);
    float R = (type == 5 || type == 7) ? frange(200, 230) : frange(160, 200);
    for (int tries = 0; tries < 14; tries++) {
      float h = g.heading + frange(-0.8f, 0.8f);
      V2 dir = dirv(h);
      float rot = atan2f(-dir.y, -dir.x) - atan2f(tp[0].y, tp[0].x) + frange(-0.3f, 0.3f);
      if (frand() < 0.5f) {  // mirror for variety
        for (auto& p : tp) p.x = -p.x;
        rot = atan2f(-dir.y, -dir.x) - atan2f(tp[0].y, tp[0].x);
      }
      V2 c = last + dir * (230 + R);
      std::vector<V2> pts;
      for (auto& p : tp) pts.push_back(c + V2{p.x * cosf(rot) - p.y * sinf(rot), p.x * sinf(rot) + p.y * cosf(rot)} * R);
      bool ok = true;
      for (size_t i = 0; i < pts.size() && ok; i++) {
        V2 m = lerp2(pts[i], pts[(i + 1) % pts.size()], 0.5f);
        if (fieldRaw(pts[i]) > 0.01f || fieldRaw(m) > 0.01f || fieldRaw(c) > 0.01f) ok = false;
        for (int k = (int)g.dots.size() - 1; ok && k >= 0 && k > (int)g.dots.size() - 80; k--)
          if (len(g.dots[k].p - pts[i]) < 130 || len(g.dots[k].p - c) < R * 0.9f) ok = false;
        for (auto& l : g.lms) if (len(l.p - pts[i]) < 150) ok = false;
      }
      if (!ok) continue;
      Figure f; f.pts = pts; f.c = c; f.R = R; f.type = type; f.state = F_DRAWING; f.first = -1; f.last = -1; f.t = 0;
      int fi = (int)g.figs.size();
      g.figs.push_back(f);
      for (auto& p : pts) { Dot d; d.p = p; d.num = 0; d.state = D_PENDING; d.t = 0; d.inf = false; d.fig = fi; g.figQueue.push_back(d); }
      Dot cl; cl.p = pts[0]; cl.num = 0; cl.state = D_PENDING; cl.t = 0; cl.inf = false; cl.fig = fi; cl.closes = true;
      g.figQueue.push_back(cl);
      g.nextFigAt = g.dotsGen + (int)frange(7, 11);
      g.dotsGen++;
      genDot();
      return;
    }
    g.nextFigAt = g.dotsGen + 2;
  }
  V2 bestP = last; float bestS = -1e30f, bestH = g.heading;
  g.heading += frange(-0.35f, 0.35f);
  for (int k = 0; k < 16; k++) {
    float h = g.heading + frange(-1.15f, 1.15f), d = frange(190, 320);
    V2 c = last + dirv(h) * d;
    float s = -fabsf(h - g.heading) * 40;
    s -= fieldRaw(c) * 3000 + fieldRaw(c + dirv(h) * 120) * 1500;
    for (int i = (int)g.dots.size() - 1; i >= 0 && i > (int)g.dots.size() - 80; i--) {
      float dd = len(g.dots[i].p - c);
      if (dd < 170) s -= (170 - dd) * 8;
    }
    for (auto& l : g.lms) { float dd = len(l.p - c); if (dd < 130) s -= (130 - dd) * 10; }
    for (auto& f : g.figs) { float dd = len(f.c - c); if (dd < f.R + 110) s -= (f.R + 110 - dd) * 10; }
    if (s > bestS) { bestS = s; bestP = c; bestH = h; }
  }
  g.heading = g.heading * 0.6f + bestH * 0.4f;
  Dot d; d.p = bestP; d.num = (int)g.dots.size() + 1; d.state = D_PENDING; d.t = 0; d.inf = false;
  g.dots.push_back(d);
  g.dotsGen++;
  if (g.dotsGen >= 4 && g.dotsGen % 6 == 4) spawnLandmark(last, bestP);
}
static void ensureDots() {
  while (g.nextIdx < (int)g.dots.size() && g.dots[g.nextIdx].state == D_LOST) g.nextIdx++;
  while ((int)g.dots.size() - g.nextIdx < 5) genDot();
}

static void newRun() {
  Game keep = g;
  g = Game();
  g.best = keep.best; g.userZoom = keep.userZoom;
  g.heading = frand() * 2 * PI;
  Dot s; s.p = {0, 0}; s.num = 1; s.state = D_DONE; s.t = 1; s.inf = false;
  g.dots.push_back(s);
  g.line.push_back(s.p); g.cum.push_back(0); g.lineDot.push_back(0);
  g.nextIdx = 1;
  ensureDots();
  g.pen = {0, 0}; g.cam = {0, 0}; g.aim = {0, 0};
  fieldRecenter(g.cam, true);
}

static void die(const char* why) {
  if (g.state != ST_PLAY) return;
  if (g.shield) {  // the ink shield takes it instead
    g.shield = false; g.invuln = 1.5f;
    g.infDist = fmaxf(0, fminf(g.infDist, penFuse() - 400));
    int gx = floorDiv(g.pen.x), gy = floorDiv(g.pen.y);
    for (int y = gy - 8; y <= gy + 8; y++)
      for (int x = gx - 8; x <= gx + 8; x++) if (inWin(x, y) && (x - gx) * (x - gx) + (y - gy) * (y - gy) <= 64) cellRef(x, y) = 0;
    burst(g.pen, 60, rgba(0.6f, 0.9f, 1), 420, 1.0f, 3.5f, true);
    g.flash = 0.3f; g.shake = 14; g.slowT = 0.5f;
    sfx(1500, 200, 0.7f, 0.25f, W_TRI, 0.002f); sfx(300, 60, 0.6f, 0.3f, W_SINE);
    message("SHIELD BROKEN", 0, 1.6f);
    return;
  }
  g.state = ST_DEAD; g.stateT = 0; g.deathT = 0; g.cause = why;
  g.glitch = 1.5f; g.shake = 30; g.redFlash = 0.8f;
  if (g.score > g.best) { g.best = g.score; saveBest(); }
  sfx(220, 30, 2.6f, 0.6f, W_SAW, 0.002f);
  sfx(160, 25, 3.0f, 0.5f, W_SINE, 0.002f);
  sfx(4000, 200, 1.6f, 0.4f, W_NOISE, 0.001f);
  sfx(55, 30, 4.0f, 0.6f, W_SQUARE, 0.05f);
  burst(g.pen, 60, rgba(1, 0.1f, 0.1f), 420, 1.2f, 4, true);
  stamp(g.pen, 1.0f, 3);
}

// ---------------------------------------------------------------- the Scribbler (boss)
// A huge eye wrapped in thorns that climbs out of the rot and hunts the pen, spitting tendrils and leaving rot
// behind. Loop it three times to kill it. It can't be looped while it's stunned or still rising.
static const float BOSS_R = 46;
static void spawnBoss() {
  V2 p = g.pen;
  for (int tries = 0; tries < 80; tries++) {
    V2 c = g.pen + dirv(frand() * 2 * PI) * frange(450, 700);
    if (fieldRaw(c) > 0.3f) { p = c; break; }
    if (tries == 79) p = pointAt(g.infDist);
  }
  g.bossOn = true; g.bossP = p; g.bossV = {0, 0}; g.bossN++;
  g.bossHp = 3; g.bossT = 0; g.bossStun = 0; g.bossFire = 3.0f; g.bossHit = 0;
  message("THE SCRIBBLER", 1, 3.0f);
  message("LOOP IT THREE TIMES", 2, 3.0f);
  g.redFlash = 0.6f; g.shake = 20; g.glitch = 1.2f;
  sfx(40, 80, 3.0f, 0.6f, W_SAW, 0.8f);
  sfx(30, 25, 3.5f, 0.6f, W_SINE, 0.3f);
  sfx(2000, 100, 2.0f, 0.2f, W_NOISE, 0.5f);
}
static void bossHurt() {
  g.bossHp--; g.bossStun = 1.1f; g.bossHit = 1;
  g.bossV = norm(g.bossP - g.pen) * 500;
  burst(g.bossP, 50, rgba(1, 0.2f, 0.15f), 420, 1.0f, 4, true);
  burst(g.bossP, 20, rgba(1, 1, 1), 300, 0.6f, 2.5f, true);
  g.shake = 18; g.flash = 0.15f; g.slowT = 0.35f;
  sfx(90, 30, 0.9f, 0.6f, W_SQUARE, 0.002f); sfx(1800, 200, 0.5f, 0.3f, W_NOISE, 0.001f);
  if (g.bossHp > 0) { message(g.bossHp == 2 ? "IT SCREAMS" : "ONCE MORE", 1, 1.4f); return; }
  // dead
  g.bossOn = false;
  int pts = 1500 * g.bossN;
  g.score += pts;
  char b[64]; snprintf(b, 64, "THE SCRIBBLER IS UNWRITTEN  +%d", pts);
  message(b, 2, 3.0f);
  int gx = floorDiv(g.bossP.x), gy = floorDiv(g.bossP.y), R = 24;
  for (int y = gy - R; y <= gy + R; y++)
    for (int x = gx - R; x <= gx + R; x++) if (inWin(x, y) && (x - gx) * (x - gx) + (y - gy) * (y - gy) <= R * R) cellRef(x, y) = 0;
  for (auto& s : g.spores) if (s.t >= 0 && len(s.p - g.bossP) < 450) { s.t = -1; burst(s.p, 12, rgba(1, 0.3f, 0.2f), 200, 0.6f, 2.5f, true); }
  g.grasps.clear();
  g.infDist = fmaxf(0, g.infDist - 500); g.infPause = 2.5f;
  burst(g.bossP, 140, rgba(1, 0.85f, 0.45f), 700, 2.0f, 4.5f, true);
  burst(g.bossP, 80, rgba(1, 0.15f, 0.1f), 500, 1.6f, 4, true);
  g.flash = 0.45f; g.shake = 40; g.slowT = 1.2f;
  g.nextBossAt = g.dotsDone + 40;
  gainEraser(); gainEraser();
  g.draftIn = 2.0f;
  float ch[6] = {261.63f, 329.63f, 392.0f, 523.25f, 659.25f, 783.99f};
  for (int i = 0; i < 6; i++) sfx(ch[i], ch[i], 3.0f, 0.13f, W_TRI, 0.05f + i * 0.12f);
  sfx(65, 65, 3.0f, 0.4f, W_SINE, 0.05f);
}
static void updateBoss(float dt) {
  if (!g.bossOn) return;
  g.bossT += dt; g.bossHit = fmaxf(0, g.bossHit - dt * 2);
  float sp = 175 + 20 * g.bossN + (3 - g.bossHp) * 35;
  if (g.bossStun > 0) {
    g.bossStun -= dt;
    g.bossV = g.bossV * expf(-4 * dt);
  } else if (g.bossT > 1.5f) {
    V2 to = g.pen - g.bossP;
    V2 want = norm(to) * sp + perp(norm(to)) * sinf(g.bossT * 1.3f) * sp * 0.6f;
    g.bossV = g.bossV + (want - g.bossV) * fminf(1, 1.6f * dt);
    g.bossFire -= dt;
    if (g.bossFire <= 0) {
      g.bossFire = fmaxf(1.6f, 3.2f - g.bossN * 0.3f - (3 - g.bossHp) * 0.4f);
      int n = 3 + (3 - g.bossHp);
      V2 aimP = g.pen + g.penV * 0.5f;
      float base = atan2f(aimP.y - g.bossP.y, aimP.x - g.bossP.x), L = len(aimP - g.bossP) + 120;
      for (int i = 0; i < n; i++) {
        float a = base + (i - (n - 1) * 0.5f) * 0.32f;
        Grasp gr; gr.o = g.bossP; gr.tip = g.bossP + dirv(a) * fminf(L, 620); gr.t = 0.1f;
        g.grasps.push_back(gr);
      }
      sfx(60, 180, 0.8f, 0.2f, W_SAW, 0.5f);
    }
  }
  g.bossP = g.bossP + g.bossV * dt;
  static float dep = 0; dep += dt;
  if (dep > 0.12f) { dep = 0; stamp(g.bossP, 0.55f, 1); }
  if (g.bossT > 1.5f && g.invuln <= 0 && len(g.bossP - g.pen) < BOSS_R + 6) die("THE SCRIBBLER ATE THE PEN");
}

// ---------------------------------------------------------------- perks
static void openDraft() {
  int pool[NPERK], n = 0;
  for (int i = 0; i < NPERK; i++) {
    if (i == P_SHIELD ? g.shield : g.perk[i] >= PERKS[i].max) continue;
    pool[n++] = i;
  }
  if (n == 0) return;
  for (int i = n - 1; i > 0; i--) { int j = rnd() % (i + 1); int t = pool[i]; pool[i] = pool[j]; pool[j] = t; }
  for (int i = 0; i < 3; i++) g.choice[i] = i < n ? pool[i] : -1;
  g.drafting = true; g.draftT = 0; g.hover = -1;
  sfx(523.25f, 523.25f, 1.0f, 0.12f, W_TRI, 0.05f); sfx(784, 784, 1.0f, 0.08f, W_TRI, 0.15f);
}
static void pickPerk(int k) {
  int p = g.choice[k];
  if (p < 0) return;
  g.perk[p]++;
  if (p == P_SHIELD) g.shield = true;
  if (p == P_POCKETS) g.erasers = maxErasers();
  if (p == P_TWIN) g.dashCharges = maxDash();
  g.drafting = false;
  char b[64]; snprintf(b, 64, "%s", PERKS[p].name);
  message(b, 2, 1.8f);
  sfx(784, 1568, 0.4f, 0.15f, W_SINE); sfx(392, 392, 0.8f, 0.12f, W_TRI, 0.02f);
  g.flash = fmaxf(g.flash, 0.08f);
}

// ---------------------------------------------------------------- lasso
static void onLoop(const std::vector<V2>& poly) {
  float minx = 1e30f, miny = 1e30f, maxx = -1e30f, maxy = -1e30f;
  for (auto& p : poly) { minx = fminf(minx, p.x); maxx = fmaxf(maxx, p.x); miny = fminf(miny, p.y); maxy = fmaxf(maxy, p.y); }
  bool any = false;
  for (auto& l : g.lms) {
    if (l.state != L_IDLE || !pointInPoly(l.p, poly)) continue;
    l.state = L_SEALED; l.t = 0; any = true;
    g.sealedN++; g.score += 100;
    if (g.perk[P_GOLDEN]) gainEraser();
    float back = 260;
    g.infDist = fmaxf(0, g.infDist - back);
    char b[64]; snprintf(b, 64, "%s SEALED  +100", LM_NAMES[l.type]);
    message(b, 2);
    burst(l.p, 70, rgba(1, 0.85f, 0.45f), 380, 1.3f, 3.5f, true);
    g.flash = fmaxf(g.flash, 0.10f);
    float ch[4] = {523.25f, 659.25f, 783.99f, 1046.5f};
    for (int i = 0; i < 4; i++) sfx(ch[i], ch[i] * 1.002f, 1.6f + i * 0.15f, 0.16f, W_TRI, 0.01f + i * 0.04f);
    sfx(130.8f, 130.8f, 1.8f, 0.25f, W_SINE, 0.02f);
  }
  for (auto& s : g.spores) {
    if (s.t < 0 || !pointInPoly(s.p, poly)) continue;
    s.t = -1; any = true;
    g.killed++; g.score += 25;
    if (g.perk[P_HUNTER] && ++g.kills3 >= 3) { g.kills3 = 0; gainEraser(); }
    burst(s.p, 26, rgba(1, 0.25f, 0.2f), 300, 0.8f, 3, true);
    burst(s.p, 12, rgba(1, 1, 1), 200, 0.5f, 2, true);
    sfx(1400, 300, 0.25f, 0.2f, W_NOISE, 0.001f);
    sfx(880, 1760, 0.18f, 0.12f, W_SINE);
  }
  // burn the rot inside the loop
  int burned = 0;
  int gx0 = floorDiv(minx), gx1 = floorDiv(maxx), gy0 = floorDiv(miny), gy1 = floorDiv(maxy);
  for (int y = gy0; y <= gy1; y++)
    for (int x = gx0; x <= gx1; x++) {
      if (!inWin(x, y)) continue;
      float& f = cellRef(x, y);
      if (f <= 0.02f) continue;
      V2 c = {(x + 0.5f) * CELL, (y + 0.5f) * CELL};
      if (!pointInPoly(c, poly)) continue;
      if (f > 0.08f && (burned++ % 3) == 0) g.parts.push_back({c, {frange(-30, 30), frange(-60, -10)}, 0, frange(0.4f, 0.9f), frange(1.5f, 3), rgba(1, 0.5f, 0.2f), true});
      f = 0;
    }
  if (burned > 4) { sfx(600, 90, 0.6f, 0.18f, W_NOISE, 0.01f); any = true; }
  if (g.bossOn && g.bossStun <= 0 && g.bossT > 1.5f && pointInPoly(g.bossP, poly)) { bossHurt(); any = true; }
  if (any && g.perk[P_SCORCH]) g.infDist = fmaxf(0, g.infDist - 140);
  LoopFx fx; fx.pts = poly; fx.t = 0; g.loops.push_back(fx);
  sfx(any ? 700 : 500, any ? 1400 : 760, 0.3f, any ? 0.14f : 0.06f, W_SINE, 0.01f);
}

static void updateTrail() {
  float now = g.clock;
  while (!g.trail.empty() && now - g.trail.front().t > trailLife()) g.trail.erase(g.trail.begin());
  if (!g.trail.empty() && len(g.pen - g.trail.back().p) < 7) return;
  V2 np = g.pen;
  int n = (int)g.trail.size();
  if (n >= 4) {
    V2 a = g.trail.back().p;
    for (int j = n - 3; j >= 0; j--) {
      V2 hit;
      if (!segHit(a, np, g.trail[j].p, g.trail[j + 1].p, hit)) continue;
      std::vector<V2> poly;
      poly.push_back(hit);
      for (int k = j + 1; k < n; k++) poly.push_back(g.trail[k].p);
      float area = 0;
      for (size_t i = 0, k = poly.size() - 1; i < poly.size(); k = i++) area += (poly[k].x * poly[i].y - poly[i].x * poly[k].y);
      area = fabsf(area) * 0.5f;
      if (area < 2200) continue;
      onLoop(poly);
      g.trail.clear();
      g.trail.push_back({hit, now});
      break;
    }
  }
  g.trail.push_back({np, now});
}

// ---------------------------------------------------------------- field simulation (30 Hz)
static void fieldTick() {
  float t = g.time;
  float rate = 0.10f + fminf(0.13f, t / 1300.0f), atten = 0.865f + fminf(0.085f, t / 2200.0f);
  if (g.state == ST_DEAD) { rate = 0.55f; atten = 0.97f; }
  if (g.state == ST_TITLE) return;
  // the infected stretch of the line feeds the rot
  if (g.infOn) {
    int ns = (int)g.line.size();
    for (int i = 0; i + 1 < ns; i++) {
      if (g.cum[i] >= g.infDist) break;
      V2 a = g.line[i], b = g.line[i + 1];
      int ax = floorDiv(a.x), ay = floorDiv(a.y), bx = floorDiv(b.x), by = floorDiv(b.y);
      if ((ax < g_fox && bx < g_fox) || (ax >= g_fox + FN && bx >= g_fox + FN) || (ay < g_foy && by < g_foy) || (ay >= g_foy + FN && by >= g_foy + FN)) continue;
      float sl = g.cum[i + 1] - g.cum[i], upto = fminf(sl, g.infDist - g.cum[i]);
      for (float d = 0; d <= upto; d += CELL * 0.7f) stamp(lerp2(a, b, sl > 0 ? d / sl : 0), 1.0f);
    }
    if (g.infDist > g.cum.back()) {
      V2 a = g.line.back(); float tl = len(g.pen - a), upto = fminf(tl, g.infDist - g.cum.back());
      for (float d = 0; d <= upto; d += CELL * 0.7f) stamp(lerp2(a, g.pen, tl > 0 ? d / tl : 0), 1.0f);
    }
    g.dots[0].inf = true;
    stamp(g.line[0], 1.0f, 2);
  }
  memcpy(G2, F, sizeof(F));
  for (int y = 0; y < FN; y++) {
    int oy = (y - g_foy) & (FN - 1);
    int yu = (y - 1) & (FN - 1), yd = (y + 1) & (FN - 1);
    for (int x = 0; x < FN; x++) {
      float s = F[y * FN + x];
      if (s < 0.1f) continue;
      int ox = (x - g_fox) & (FN - 1);
      int nb[4] = {ox > 0 ? y * FN + ((x - 1) & (FN - 1)) : -1, ox < FN - 1 ? y * FN + ((x + 1) & (FN - 1)) : -1,
                   oy > 0 ? yu * FN + x : -1, oy < FN - 1 ? yd * FN + x : -1};
      for (int k = 0; k < 4; k++) {
        int n = nb[k];
        if (n < 0 || F[n] >= s * 0.8f) continue;
        float r = RES[n];
        if (frand() < rate * (0.15f + 0.85f * r)) {
          float v = s * atten * (0.82f + 0.18f * r);
          if (G2[n] < v) G2[n] = v;
        }
      }
    }
  }
  memcpy(F, G2, sizeof(F));
  // completed pictures are wards: nothing grows inside them
  for (auto& f : g.figs) {
    if (f.state != F_DONE) continue;
    int R = (int)(f.R / CELL) + 2, gx = floorDiv(f.c.x), gy = floorDiv(f.c.y);
    if (!inWin(gx - R, gy - R) && !inWin(gx + R, gy + R) && !inWin(gx - R, gy + R) && !inWin(gx + R, gy - R)) continue;
    for (int y = gy - R; y <= gy + R; y++)
      for (int x = gx - R; x <= gx + R; x++)
        if (inWin(x, y) && cellRef(x, y) > 0 && pointInPolyNZ(V2{(x + 0.5f) * CELL, (y + 0.5f) * CELL}, f.pts)) cellRef(x, y) = 0;
  }
  // sealed landmarks keep their ground clean
  for (auto& l : g.lms) {
    if (l.state != L_SEALED) continue;
    int gx = floorDiv(l.p.x), gy = floorDiv(l.p.y), R = (int)(SEAL_R / CELL) + 1;
    for (int y = gy - R; y <= gy + R; y++)
      for (int x = gx - R; x <= gx + R; x++) {
        if (!inWin(x, y)) continue;
        float d = len(V2{(x + 0.5f) * CELL, (y + 0.5f) * CELL} - l.p);
        if (d < SEAL_R) cellRef(x, y) = 0;
        else if (d < SEAL_R + 20) cellRef(x, y) *= 0.9f;
      }
  }
}

// ---------------------------------------------------------------- update
static void startPlay() {
  newRun();
  g.state = ST_PLAY; g.stateT = 0; g.chapterT = 0;
  message("CONNECT THE DOTS", 0, 2.2f);
  sfx(392, 392, 0.6f, 0.15f, W_TRI, 0.01f);
}

static int flowMult() { int m = 1 + g.combo / 4; return m > 6 ? 6 : m; }

static void completeFigure(int fi, int mult) {
  Figure& f = g.figs[fi];
  f.state = F_DONE; f.t = 0;
  const std::vector<V2>& poly = f.pts;
  int pts = 60 * (int)poly.size() * mult;
  g.score += pts;
  g.infDist = fmaxf(0, g.infDist - 420);
  g.infPause = 1.2f;
  gainEraser();
  g.draftIn = 1.2f;  // a perk draft follows the fanfare
  g.slowT = fmaxf(g.slowT, 0.6f);
  char b[64]; snprintf(b, 64, "%s COMPLETE  +%d", FIG_NAMES[f.type], pts);
  message(b, 2, 2.6f);
  message("+1 ERASER", 2, 1.8f);
  // everything inside the picture is purified
  for (auto& l : g.lms) if (l.state == L_IDLE && pointInPolyNZ(l.p, poly)) { l.state = L_SEALED; l.t = 0; g.sealedN++; g.score += 100; }
  for (auto& s : g.spores) if (s.t >= 0 && pointInPolyNZ(s.p, poly)) { s.t = -1; g.killed++; g.score += 25; burst(s.p, 20, rgba(1, 0.3f, 0.2f), 260, 0.8f, 3, true); }
  for (auto& gr : g.grasps) if (pointInPolyNZ(gr.o, poly)) gr.t = 9;
  int R = (int)(f.R / CELL) + 2, gx = floorDiv(f.c.x), gy = floorDiv(f.c.y);
  for (int y = gy - R; y <= gy + R; y++)
    for (int x = gx - R; x <= gx + R; x++)
      if (inWin(x, y) && pointInPolyNZ(V2{(x + 0.5f) * CELL, (y + 0.5f) * CELL}, poly)) cellRef(x, y) = 0;
  for (size_t i = 0; i < poly.size(); i++)
    for (int k = 0; k < 6; k++) burst(lerp2(poly[i], poly[(i + 1) % poly.size()], frand()), 2, GOLD_C, 180, 1.0f, 3, true);
  burst(f.c, 60, GOLD_C, 420, 1.4f, 3.5f, true);
  LoopFx fx; fx.pts = poly; fx.t = 0; g.loops.push_back(fx);
  g.flash = fmaxf(g.flash, 0.18f); g.shake = fmaxf(g.shake, 8);
  float ch[5] = {392.0f, 493.88f, 587.33f, 783.99f, 987.77f};
  for (int i = 0; i < 5; i++) sfx(ch[i], ch[i] * 1.003f, 2.2f, 0.15f, W_TRI, 0.02f + i * 0.06f);
  sfx(98, 98, 2.4f, 0.3f, W_SINE, 0.03f);
}

static void connectDot(int idx) {
  g.dots[idx].state = D_DONE; g.dots[idx].t = 0;
  V2 p = g.dots[idx].p;
  g.lineDot.push_back(idx);
  g.line.push_back(p);
  g.cum.push_back(g.cum.back() + len(p - g.line[g.line.size() - 2]));
  int figIdx = g.dots[idx].fig; bool closes = g.dots[idx].closes;
  // flow: reach each dot about as fast as a straight run would, and the multiplier climbs
  if (g.flowLeft > 0) g.combo++; else g.combo = 1;
  int mult = flowMult();
  g.dotsDone++; g.score += 10 * mult;
  g.nextIdx++;
  ensureDots();
  float nd = len(g.dots[g.nextIdx].p - p);
  g.flowMax = g.flowLeft = (nd / PEN_SPEED * 1.5f + 0.55f) * powf(1.35f, (float)g.perk[P_FLOW]);
  static const float pent[5] = {0, 2, 4, 7, 9};
  int k = (g.combo - 1) % 15;
  float f = 523.25f * powf(2.0f, (pent[k % 5] + 12 * (k / 5)) / 12.0f) * 0.5f;
  sfx(f, f, 0.7f, 0.17f, W_SINE, 0.003f);
  sfx(f * 2, f * 2, 0.35f, 0.05f, W_TRI, 0.003f);
  if (g.combo > 1 && g.combo % 4 == 1) { char b[32]; snprintf(b, 32, "FLOW x%d", mult); message(b, 0, 1.2f); sfx(f * 1.5f, f * 3, 0.3f, 0.08f, W_TRI); }
  burst(p, 18, rgba(0.7f, 0.95f, 1), 260, 0.6f, 2.5f);
  if (figIdx >= 0 && closes && g.figs[figIdx].state == F_DRAWING) completeFigure(figIdx, mult);
  if (g.dotsDone == g.nextScary) {
    static const char* lines[] = {"IT FOLLOWS THE LINE", "YOU DREW THIS PATH FOR IT", "DON'T LOOK BACK", "IT IS LEARNING YOUR SHAPE",
                                  "THERE IS NO LAST DOT", "KEEP DRAWING", "IT REMEMBERS EVERY LINE", "WE ARE THE PICTURE",
                                  "IT WANTS THE PEN", "FASTER"};
    static int li = 0;
    message(lines[li % 10], 1, 2.8f); li++;
    g.nextScary += g.nextScary < 30 ? 12 : 20;
  }
}

static int g_pickKey = -1;
static void draftCard(int i, float& x, float& y, float& w, float& h) {
  float u = g_H / 1080.0f;
  w = 330 * u; h = 300 * u;
  float gap = 36 * u, total = w * 3 + gap * 2;
  x = g_W * 0.5f - total * 0.5f + i * (w + gap);
  y = g_H * 0.5f - h * 0.5f + 30 * u;
}

// ---- procedural score: a slow minor progression, a pulse that follows the danger, an arpeggio that follows the flow
static void updateMusic(float dt) {
  if (g.state == ST_TITLE) { g.musT = 0; return; }
  float step = 60.0f / 92.0f / 4.0f;  // 16ths at 92 bpm
  g.musT += dt;
  static const float chords[4][3] = {{110.0f, 130.81f, 164.81f}, {87.31f, 110.0f, 130.81f}, {73.42f, 87.31f, 110.0f}, {82.41f, 103.83f, 123.47f}};
  static const float chordsB[4][3] = {{110.0f, 130.81f, 164.81f}, {98.0f, 116.54f, 146.83f}, {87.31f, 103.83f, 130.81f}, {82.41f, 98.0f, 123.47f}};
  while (g.musT >= step) {
    g.musT -= step;
    int s = g.musStep++;
    int bar = (s / 16) % 8, chi = bar / 2, in = s % 16;
    const float* c = (g.chapter % 2 ? chordsB : chords)[chi];
    float lvl = g.state == ST_DEAD ? 0.4f : 1.0f;
    if (in == 0 && bar % 2 == 0)
      for (int i = 0; i < 3; i++) sfx(c[i] * 2, c[i] * 2 * 1.002f, step * 30, 0.035f * lvl, W_TRI, 1.2f);
    if (g.state != ST_PLAY) continue;
    // pulse bass on the beat, doubling when it's close
    if (in % 4 == 0 || (g.danger > 0.6f && in % 2 == 0)) sfx(c[0] * 0.5f, c[0] * 0.49f, step * 1.6f, 0.07f + 0.08f * g.danger, W_TRI, 0.005f);
    // ticking when the rot is near
    if (g.danger > 0.35f && (in % 2 == 1)) sfx(6000, 3000, 0.03f, 0.02f + 0.03f * g.danger, W_NOISE, 0.001f);
    // flow arpeggio
    int m = flowMult();
    if (m >= 2 && (in % (m >= 4 ? 1 : 2) == 0)) {
      static const int pat[8] = {0, 1, 2, 1, 0, 2, 1, 2};
      float f = c[pat[(s / (m >= 4 ? 1 : 2)) % 8]] * (m >= 5 ? 8 : 4);
      sfx(f, f, step * 1.8f, 0.025f + 0.006f * m, W_SINE, 0.003f);
    }
    if (g.bossOn && in % 8 == 4) sfx(c[0] * 0.25f, c[0] * 0.24f, step * 4, 0.15f, W_SAW, 0.01f);
  }
}

static void useEraser() {
  if (g.erasers <= 0 || !g.infOn) { sfx(120, 100, 0.12f, 0.1f, W_SQUARE); return; }
  g.erasers--;
  g.eraseAt = pointAt(g.infDist);
  g.eraseFx = 1;
  g.infDist = fmaxf(0, g.infDist - 360);
  g.infPause = 1.8f;
  // scrub the rot around the old front
  int gx = floorDiv(g.eraseAt.x), gy = floorDiv(g.eraseAt.y), R = 9;
  for (int y = gy - R; y <= gy + R; y++)
    for (int x = gx - R; x <= gx + R; x++)
      if (inWin(x, y) && (x - gx) * (x - gx) + (y - gy) * (y - gy) <= R * R) cellRef(x, y) = 0;
  burst(g.eraseAt, 50, rgba(0.9f, 0.97f, 1), 380, 0.9f, 3, true);
  g.flash = fmaxf(g.flash, 0.12f);
  sfx(2400, 300, 0.5f, 0.2f, W_NOISE, 0.002f);
  sfx(880, 220, 0.6f, 0.15f, W_TRI, 0.005f);
  message("ERASED", 0, 1.0f);
}

static void update(float dt, V2 mouseS, bool useMouse, V2 keyDir, bool dashPressed, bool clickPressed, bool erasePressed) {
  g.clock += dt;
  g.stateT += dt;
  float gdt = g.state == ST_DEAD ? dt * 0.35f : dt;
  g.ppu = g_H / 1050.0f * g.userZoom;

  if (g.state == ST_TITLE) {
    g.danger = 0;
    if (clickPressed && g.stateT > 0.3f) startPlay();
  } else if (g.state == ST_DEAD) {
    g.deathT = fminf(1, g.deathT + dt * 0.7f);
    if (clickPressed && g.stateT > 1.4f) { startPlay(); return; }
  }

  updateMusic(dt);
  if (g.state == ST_PLAY && g.drafting) {
    // the world holds its breath while you choose
    g.draftT += dt;
    g.hover = -1;
    for (int i = 0; i < 3; i++) {
      float x, y, w, h; draftCard(i, x, y, w, h);
      if (g.choice[i] >= 0 && mouseS.x >= x && mouseS.x <= x + w && mouseS.y >= y && mouseS.y <= y + h) g.hover = i;
    }
    int pick = -1;
    if (g_pickKey >= 0 && g_pickKey < 3 && g.choice[g_pickKey] >= 0) pick = g_pickKey;
    if (clickPressed && g.hover >= 0 && g.draftT > 0.35f) pick = g.hover;
    g_pickKey = -1;
    if (pick >= 0) pickPerk(pick);
    for (auto& m : g.msgs) m.t += dt * 0.25f;
    g_droneTarget = 0.08f;
    return;
  }
  g_pickKey = -1;
  if (g.slowT > 0) { g.slowT -= dt; dt *= 0.35f; gdt *= 0.35f; }

  if (g.state == ST_PLAY) {
    g.time += dt;
    if (g.draftIn > 0) { g.draftIn -= dt; if (g.draftIn <= 0) { g.draftIn = -1; openDraft(); return; } }
    // chapters: every 30 dots the page changes
    int ch = g.dotsDone / 30; if (ch > 5) ch = 5;
    if (ch != g.chapter) {
      g.chapter = ch; g.chapterT = 0;
      sfx(110, 110, 4.0f, 0.3f, W_TRI, 1.0f); sfx(164.8f, 164.8f, 4.0f, 0.2f, W_TRI, 1.2f); sfx(220, 220, 4.0f, 0.15f, W_SINE, 1.5f);
      g.glitch = 1.0f;
    }
    g.chapterT += dt;
    for (int i = 0; i < 3; i++) {
      g.bg[i] += (CH_BG[ch][i] - g.bg[i]) * fminf(1, dt * 0.6f);
      g.grid[i] += (CH_GRID[ch][i] - g.grid[i]) * fminf(1, dt * 0.6f);
    }
    // the boss
    if (!g.bossOn && g.dotsDone >= g.nextBossAt && g.infOn) { spawnBoss(); g.nextBossAt = 1 << 30; }
    updateBoss(dt);
    // ---- pen movement
    V2 desired = {0, 0};
    float maxSp = PEN_SPEED * (1 + fminf(0.22f, (flowMult() - 1) * 0.045f) + 0.09f * g.perk[P_SWIFT]);  // flow makes the pen quicker
    if (useMouse) {
      V2 mw = g.cam + (mouseS - V2{g_W * 0.5f, g_H * 0.5f}) * (1.0f / g.ppu);
      V2 d = mw - g.pen; float l = len(d);
      if (l > 4) desired = d * (fminf(l * 5.0f, maxSp) / l);
      g.aim = mw;
    } else {
      desired = norm(keyDir) * maxSp;
    }
    if (erasePressed) useEraser();
    if (g.flowLeft > 0) {
      g.flowLeft -= dt;
      if (g.flowLeft <= 0 && g.combo >= 4) { sfx(300, 150, 0.3f, 0.08f, W_TRI); }
    }
    if (g.flowLeft <= 0) g.combo = 0;
    if (dashPressed && g.dashCharges > 0) {
      V2 dd = len(desired) > 10 ? norm(desired) : norm(g.penV);
      if (len(dd) > 0.5f) {
        g.dashT = 0.16f; g.invuln = 0.28f;
        g.dashCharges--; if (g.dashCD <= 0) g.dashCD = 2.0f;
        g.penV = dd * 1250;
        sfx(300, 1200, 0.22f, 0.13f, W_NOISE, 0.002f);
        sfx(200, 600, 0.2f, 0.1f, W_SINE);
      }
    }
    if (g.dashT > 0) {
      g.dashT -= dt;
      if ((int)(g.dashT * 120) % 2 == 0) g.parts.push_back({g.pen, g.penV * -0.05f, 0, 0.35f, 5, g.perk[P_BURN] ? rgba(1, 0.6f, 0.3f) : rgba(0.6f, 0.9f, 1), true});
      if (g.perk[P_BURN]) {
        int gx = floorDiv(g.pen.x), gy = floorDiv(g.pen.y);
        for (int y = gy - 4; y <= gy + 4; y++)
          for (int x = gx - 4; x <= gx + 4; x++) if (inWin(x, y) && (x - gx) * (x - gx) + (y - gy) * (y - gy) <= 16) cellRef(x, y) = 0;
        for (auto& s : g.spores) if (s.t >= 0 && len(s.p - g.pen) < 34) { s.t = -1; g.killed++; g.score += 25; burst(s.p, 20, rgba(1, 0.5f, 0.2f), 260, 0.7f, 3, true); sfx(1400, 300, 0.25f, 0.2f, W_NOISE, 0.001f); }
      }
    } else {
      float k = 1 - expf(-11 * dt);
      g.penV = g.penV + (desired - g.penV) * k;
    }
    if (g.dashCharges < maxDash()) {
      g.dashCD -= dt;
      if (g.dashCD <= 0) { g.dashCharges++; g.dashCD = g.dashCharges < maxDash() ? 2.0f : 0; sfx(1200, 1200, 0.08f, 0.04f, W_SINE); }
    }
    g.invuln -= dt;
    g.pen = g.pen + g.penV * dt;
    updateTrail();

    // ---- dots
    if (len(g.dots[g.nextIdx].p - g.pen) < DOT_HIT + 42 * g.perk[P_MAGNET]) connectDot(g.nextIdx);
    for (int i = g.nextIdx; i < (int)g.dots.size(); i++) {
      Dot& d = g.dots[i];
      if (d.state == D_PENDING && fieldVis(d.p, vtime()) > 0.075f) {
        d.state = D_LOST; d.t = 0;
        burst(d.p, 14, rgba(1, 0.15f, 0.1f), 160, 0.7f, 2.5f, true);
        sfx(110, 55, 0.4f, 0.25f, W_SAW);
        if (i == g.nextIdx) message("THE ROT TOOK A DOT", 1, 1.6f);
        if (d.fig >= 0 && g.figs[d.fig].state == F_DRAWING) { g.figs[d.fig].state = F_BROKEN; message("THE PICTURE IS RUINED", 1, 2.0f); }
      }
    }
    ensureDots();
    {
      Dot& t = g.dots[g.nextIdx];
      if (t.fig >= 0 && g.figs[t.fig].state == F_DRAWING && !g.figs[t.fig].ann) {
        g.figs[t.fig].ann = true;
        char b[64]; snprintf(b, 64, "DRAW THE %s", FIG_NAMES[g.figs[t.fig].type]);
        message(b, 2, 2.2f);
        if (g.firstFig) { g.firstFig = false; message("CLOSE THE PICTURE TO MAKE A WARD", 2, 3.0f); }
        sfx(587.33f, 587.33f, 0.8f, 0.1f, W_TRI, 0.05f);
      }
    }
    for (auto& d : g.dots) d.t += dt;

    // ---- the rot along the line
    if (!g.infOn && g.time > 2.6f) {
      g.infOn = true;
      message("THE SOURCE IS INFECTED", 1, 2.8f);
      g.redFlash = 0.5f; g.shake = 14;
      stamp(g.line[0], 1.0f, 3);
      burst(g.line[0], 40, rgba(1, 0.1f, 0.12f), 300, 1.0f, 3, true);
      sfx(70, 35, 2.0f, 0.5f, W_SINE, 0.005f);
    }
    if (g.infOn) {
      float fuse = penFuse(), gap = fuse - g.infDist;
      float sp = fminf(64 + g.time * 1.2f + g.chapter * 12.0f, 330.0f) * (1 - 0.1f * g.perk[P_STILL]);
      if (gap > 1050) sp *= 1 + (gap - 1050) / 450;  // it never falls far behind
      V2 fp = pointAt(g.infDist);
      bool warded = inWard(fp);
      for (auto& l : g.lms) if (l.state == L_SEALED && len(l.p - fp) < SEAL_R) warded = true;
      if (warded) sp *= 0.3f;
      // lunges: warned, then a burst of speed
      g.surgeT -= dt;
      if (g.surgeT <= 0 && g.surgeWarn <= 0 && g.surgeOn <= 0 && g.time > 20) {
        g.surgeWarn = 1.6f;
        message("IT LUNGES", 1, 1.8f);
        sfx(55, 110, 1.6f, 0.45f, W_SAW, 1.2f);
        sfx(400, 2400, 1.6f, 0.12f, W_NOISE, 1.2f);
      }
      if (g.surgeWarn > 0) {
        g.surgeWarn -= dt;
        g.shake = fmaxf(g.shake, 3);
        if (g.surgeWarn <= 0) { g.surgeOn = 2.4f; g.redFlash = fmaxf(g.redFlash, 0.4f); g.shake = 16; sfx(90, 30, 1.2f, 0.6f, W_SQUARE, 0.005f); }
      }
      if (g.surgeOn > 0) {
        g.surgeOn -= dt;
        sp *= warded ? 1.4f : 2.7f;
        g.glitch = fmaxf(g.glitch, 0.3f);
        if (g.surgeOn <= 0) g.surgeT = fmaxf(14, frange(24, 34) - g.time / 25);
      }
      if (g.infPause > 0) { g.infPause -= dt; sp *= 0.15f; }
      g.infSpeed = sp;
      g.infDist += sp * dt;
      for (; g.infLine < (int)g.line.size() && g.cum[g.infLine] <= g.infDist; g.infLine++) {
        Dot* dp = &g.dots[g.lineDot[g.infLine]];
        if (!dp->inf) {
          dp->inf = true;
          stamp(dp->p, 1.0f, 2);
          burst(dp->p, 22, rgba(0.9f, 0.05f, 0.1f), 200, 0.9f, 3, true);
          float v = clampf(1 - len(dp->p - g.pen) / 900, 0.1f, 1);
          sfx(80, 40, 0.5f, 0.35f * v, W_SINE, 0.003f);
          sfx(400, 80, 0.3f, 0.12f * v, W_NOISE, 0.002f);
          g.shake = fmaxf(g.shake, 5 * v);
          g.infPause = 0.15f;
        }
      }
      if (g.infDist >= penFuse()) die("IT CRAWLED UP THE LINE INTO YOU");
    }

    // ---- touching the rot
    if (g.invuln <= 0 && fieldVis(g.pen, vtime()) > 0.085f) die("YOU TOUCHED THE ROT");

    // ---- landmarks
    for (auto& l : g.lms) {
      l.t += dt;
      if (l.state == L_IDLE && len(l.p - g.pen) < 1400) {
        if (g.firstLm && len(l.p - g.pen) < 600) { g.firstLm = false; message("LOOP AROUND LANDMARKS TO SEAL THEM", 2, 3.2f); }
        if (fieldVis(l.p, vtime()) > 0.075f) {
          l.state = L_LOST; l.t = 0; g.lostLm++;
          char b[64]; snprintf(b, 64, "THE %s IS GONE", LM_NAMES[l.type]);
          message(b, 1, 2.6f);
          for (int i = 0; i < 3; i++) {
            Spore s; s.p = l.p + dirv(i * 2.1f) * 20; s.v = dirv(i * 2.1f) * 120; s.t = 0; s.seed = frand() * 50; s.dep = 0;
            g.spores.push_back(s);
          }
          burst(l.p, 50, rgba(0.9f, 0.05f, 0.1f), 300, 1.2f, 3.5f, true);
          sfx(300, 40, 1.4f, 0.35f, W_SAW, 0.003f);
          g.shake = fmaxf(g.shake, 10);
        }
      }
    }

    // ---- spores
    if (g.time > 45) {
      g.sporeT -= dt;
      if (g.sporeT <= 0) {
        g.sporeT = fmaxf(2.6f, 9.0f - g.time / 45.0f);
        for (int tries = 0; tries < 80; tries++) {
          V2 p = g.pen + dirv(frand() * 2 * PI) * frange(420, 1000);
          if (fieldRaw(p) > 0.45f) {
            Spore s; s.p = p; s.v = norm(g.pen - p) * 60; s.t = 0; s.seed = frand() * 50; s.dep = 0;
            g.spores.push_back(s);
            sfx(150, 260, 0.5f, 0.1f, W_SAW, 0.1f);
            break;
          }
        }
      }
    }
    // tendrils lash out of the rot at where the pen is heading
    if (g.time > 55) {
      g.graspT -= dt;
      if (g.graspT <= 0) {
        g.graspT = fmaxf(2.8f, 8.5f - g.time / 50.0f);
        for (int tries = 0; tries < 60; tries++) {
          V2 o = g.pen + dirv(frand() * 2 * PI) * frange(240, 560);
          if (fieldRaw(o) < 0.4f || inWard(o)) continue;
          V2 aimP = g.pen + g.penV * 0.55f;
          V2 tip = o + norm(aimP - o) * (len(aimP - o) + 90);
          Grasp gr; gr.o = o; gr.tip = tip; gr.t = 0;
          g.grasps.push_back(gr);
          sfx(180, 900, 0.9f, 0.08f, W_NOISE, 0.6f);
          sfx(70, 140, 0.9f, 0.12f, W_SAW, 0.6f);
          if (g.firstGrasp) { g.firstGrasp = false; message("IT REACHES FOR YOU", 1, 1.8f); }
          break;
        }
      }
    }
    for (auto& gr : g.grasps) {
      float pt = gr.t;
      gr.t += dt;
      if (pt < 0.9f && gr.t >= 0.9f) { sfx(140, 40, 0.35f, 0.4f, W_SQUARE, 0.002f); sfx(3000, 300, 0.25f, 0.2f, W_NOISE, 0.001f); g.shake = fmaxf(g.shake, 6); }
      if (gr.t > 0.95f && gr.t < 1.8f && g.invuln <= 0) {
        float ext = clampf((gr.t - 0.9f) / 0.15f, 0, 1);
        float dd = segDist(g.pen, gr.o, lerp2(gr.o, gr.tip, ext));
        if (dd < 15) die("A TENDRIL TOOK YOU");
        else if (dd < 48 && !gr.grazed && g.state == ST_PLAY) {
          gr.grazed = true; g.nearMiss++; g.score += 50 * flowMult();
          g.slowT = fmaxf(g.slowT, 0.3f);
          message("CLOSE", 0, 0.8f);
          sfx(1800, 2400, 0.15f, 0.08f, W_SINE);
        }
      }
    }
    for (size_t i = 0; i < g.grasps.size();) { if (g.grasps[i].t > 2.1f) g.grasps.erase(g.grasps.begin() + i); else i++; }
    if (g.firstSpore && !g.spores.empty()) { g.firstSpore = false; message("SPORES. LOOP AROUND THEM TO KILL THEM", 2, 3.2f); }
  }

  // spores move in every state (slowed while dead)
  for (auto& s : g.spores) {
    if (s.t < 0) continue;
    s.t += gdt;
    float sp = 140 + fminf(150, g.time * 0.5f);
    V2 to = g.pen - s.p;
    V2 want = norm(to) * sp + perp(norm(to)) * (sinf(g.clock * 2.3f + s.seed) * sp * 0.5f);
    s.v = s.v + (want - s.v) * fminf(1, 1.8f * gdt);
    for (auto& o : g.spores) if (&o != &s && o.t >= 0) { V2 d = s.p - o.p; float l = len(d); if (l < 30 && l > 0.1f) s.v = s.v + d * (40 * gdt / l); }
    s.p = s.p + s.v * gdt;
    s.dep += gdt;
    if (s.dep > 0.3f) { s.dep = 0; if (g.state == ST_PLAY) stamp(s.p, 0.16f); }
    if (g.state == ST_PLAY && g.invuln <= 0 && len(s.p - g.pen) < 20) die("A SPORE FOUND YOU");
    if (s.t > 32) s.t = -1;
  }
  for (size_t i = 0; i < g.spores.size();) { if (g.spores[i].t < 0) g.spores.erase(g.spores.begin() + i); else i++; }

  // ---- field
  fieldRecenter(g.cam, false);
  g.fieldAcc += dt;
  int ticks = 0;
  while (g.fieldAcc >= 1.0f / 30 && ticks < 3) { g.fieldAcc -= 1.0f / 30; fieldTick(); ticks++; }
  if (g.fieldAcc > 0.1f) g.fieldAcc = 0;
  if (g.state == ST_DEAD) { g.infDist += 900 * dt; stamp(g.pen, 1.0f, (int)(g.stateT * 6) % 8); }
  for (int i = 0; i < FN * FN; i++) { float v = F[i] * 255.0f; g_fieldTex[i] = (uint8_t)(v > 255 ? 255 : v); }

  // ---- danger, heartbeat, drone
  float dn = 0;
  if (g.state == ST_PLAY && g.infOn) {
    float gap = penFuse() - g.infDist;
    dn = 1 - clampf((gap - 60) / 650, 0, 1);
    for (int k = 0; k < 8; k++) {
      V2 o = dirv(k * PI / 4);
      if (fieldRaw(g.pen + o * 70) > 0.08f) dn = fmaxf(dn, 0.85f);
      else if (fieldRaw(g.pen + o * 150) > 0.08f) dn = fmaxf(dn, 0.55f);
    }
    for (auto& s : g.spores) if (s.t >= 0) dn = fmaxf(dn, 1 - clampf((len(s.p - g.pen) - 40) / 320, 0, 1));
    if (g.bossOn) dn = fmaxf(dn, 0.35f + 0.65f * (1 - clampf((len(g.bossP - g.pen) - 70) / 450, 0, 1)));
  }
  if (g.state == ST_DEAD) dn = 1;
  g.danger += (dn - g.danger) * fminf(1, dt * 3);
  g_droneTarget = g.state == ST_TITLE ? 0.06f : (g.state == ST_DEAD ? 0.55f : 0.10f + g.danger * 0.5f);
  g_dronePitch = 1 + g.danger * 0.06f;
  if (g.state != ST_TITLE) {
    g.heartT += dt; g.sinceLub += dt; g.sinceDub += dt;
    float iv = 1.2f - 0.82f * g.danger;
    if (g.state == ST_DEAD) iv = 0.3f + g.stateT * 0.5f;
    if (g.heartT >= iv && g.infOn) {
      g.heartT = 0; g.sinceLub = 0; g.dubIn = 0.17f;
      sfx(72, 42, 0.16f, 0.35f + g.danger * 0.4f, W_SINE, 0.004f);
    }
    if (g.dubIn > 0) { g.dubIn -= dt; if (g.dubIn <= 0) { g.sinceDub = 0; sfx(64, 38, 0.13f, 0.25f + g.danger * 0.3f, W_SINE, 0.004f); } }
    g.beat = expf(-g.sinceLub * 7) + 0.6f * expf(-g.sinceDub * 7);
    g.whisperT -= dt;
    if (g.whisperT <= 0 && g.state == ST_PLAY) {
      g.whisperT = frange(3, 9) * (1.3f - g.danger);
      if (g.danger > 0.35f) {
        float f = frange(900, 2200);
        sfx(f, f * frange(0.5f, 0.9f), frange(0.6f, 1.4f), 0.05f + 0.07f * g.danger, W_NOISE, 0.25f);
        if (frand() < 0.4f) sfx(frange(180, 300), frange(90, 140), 1.2f, 0.05f * g.danger, W_SAW, 0.4f);
      }
    }
  }

  // ---- camera
  V2 tgtC = g.pen + g.penV * 0.22f;
  if (g.state == ST_PLAY && g.nextIdx < (int)g.dots.size()) {
    V2 toT = g.dots[g.nextIdx].p - g.pen; float l = len(toT);
    if (l > 1) tgtC = tgtC + toT * (fminf(l, 450.0f) / l * 0.22f);
  }
  float ck = 1 - expf(-3.5f * dt);
  g.cam = g.cam + (tgtC - g.cam) * ck;

  // ---- fx decay
  g.shake *= expf(-6 * dt); g.glitch *= expf(-3.2f * dt); g.flash *= expf(-6 * dt); g.redFlash *= expf(-3 * dt);
  if (g.state == ST_PLAY && g.danger > 0.75f && frand() < dt * 2) g.glitch = fmaxf(g.glitch, 0.25f);
  for (auto& p : g.parts) { p.life += gdt; p.p = p.p + p.v * gdt; p.v = p.v * expf(-2.5f * gdt); }
  for (size_t i = 0; i < g.parts.size();) { if (g.parts[i].life >= g.parts[i].max) { g.parts[i] = g.parts.back(); g.parts.pop_back(); } else i++; }
  g.eraseFx = fmaxf(0, g.eraseFx - dt * 1.4f);
  for (auto& f : g.figs) f.t += dt;
  for (auto& l : g.loops) l.t += dt;
  for (size_t i = 0; i < g.loops.size();) { if (g.loops[i].t > 0.9f) g.loops.erase(g.loops.begin() + i); else i++; }
  for (auto& m : g.msgs) m.t += dt;
  for (size_t i = 0; i < g.msgs.size();) { if (g.msgs[i].t > g.msgs[i].dur) g.msgs.erase(g.msgs.begin() + i); else i++; }
}

// ---------------------------------------------------------------- drawing
static V2 g_shakeOff{0, 0};
static inline V2 w2s(V2 p) { return (p - g.cam) * g.ppu + V2{g_W * 0.5f, g_H * 0.5f} + g_shakeOff; }
static inline void wcap(V2 a, V2 b, float r, Col c, float glow = 0, bool add = false) {
  V2 sa = w2s(a), sb = w2s(b);
  capS(sa.x, sa.y, sb.x, sb.y, r * g.ppu, c, glow * g.ppu, add);
}
static inline void wdisc(V2 p, float r, Col c, float glow = 0, bool add = false) { V2 s = w2s(p); discS(s.x, s.y, r * g.ppu, c, glow * g.ppu, add); }
static inline void wring(V2 p, float R, float th, Col c, float glow = 0, bool add = false) { V2 s = w2s(p); ringS(s.x, s.y, R * g.ppu, th * g.ppu, c, glow * g.ppu, add); }
static inline void wsoft(V2 p, float r, Col c) { V2 s = w2s(p); softS(s.x, s.y, r * g.ppu, c); }
static inline bool onScreen(V2 p, float m) { V2 s = w2s(p); return s.x > -m && s.y > -m && s.x < g_W + m && s.y < g_H + m; }

static const Col INK = {0.80f, 0.95f, 1.0f, 1}, GOLD = {1.0f, 0.82f, 0.42f, 1}, ROT = {0.95f, 0.08f, 0.12f, 1};

// landmark line art, local units (y down), roughly within radius 40
struct Seg { float a, b, c, d; };
static const Seg LH[] = {{-12, 32, -7, -20}, {12, 32, 7, -20}, {-17, 32, 17, 32}, {-10.5f, 16, 10.5f, 16}, {-9, 0, 9, 0}, {-11, -20, 11, -20},
                         {-8, -20, -8, -30}, {8, -20, 8, -30}, {-10, -30, 10, -30}, {-10, -30, 0, -38}, {0, -38, 10, -30}};
static const Seg TREE[] = {{0, 32, 0, 14}, {-24, 14, 24, 14}, {-24, 14, 0, -6}, {24, 14, 0, -6}, {-18, 0, 0, -20}, {18, 0, 0, -20},
                           {-12, -14, 0, -34}, {12, -14, 0, -34}, {-8, 32, 8, 32}};
static const Seg HOUSE[] = {{-20, 32, -20, 2}, {20, 32, 20, 2}, {-25, 32, 25, 32}, {-26, 4, 0, -21}, {0, -21, 26, 4}, {-5, 32, -5, 17},
                            {-5, 17, 5, 17}, {5, 17, 5, 32}, {9, 7, 15, 7}, {15, 7, 15, 13}, {15, 13, 9, 13}, {9, 13, 9, 7},
                            {11, -11, 11, -20}, {11, -20, 16, -20}, {16, -20, 16, -6}};
static const Seg MILL[] = {{-13, 32, -7, -8}, {13, 32, 7, -8}, {-16, 32, 16, 32}, {-7, -8, 0, -16}, {0, -16, 7, -8}, {-4, 32, -4, 22}, {4, 32, 4, 22}, {-4, 22, 4, 22}};
static const Seg OBS[] = {{-24, 32, 24, 32}, {-19, 32, -19, 8}, {19, 32, 19, 8}, {-22, 8, 22, 8}, {3, -2, 20, -24}, {-6, 32, -6, 20}, {6, 32, 6, 20}};
static const Seg MAST[] = {{-15, 32, 0, -34}, {15, 32, 0, -34}, {-11.6f, 17, 11.6f, 17}, {-8.1f, 1, 8.1f, 1}, {-4.6f, -15, 4.6f, -15},
                           {-11.6f, 17, 8.1f, 1}, {11.6f, 17, -8.1f, 1}, {-8.1f, 1, 4.6f, -15}, {8.1f, 1, -4.6f, -15}, {0, -34, 0, -42}};
static const Seg CHAPEL[] = {{-17, 32, -17, 4}, {17, 32, 17, 4}, {-21, 32, 21, 32}, {-20, 6, 0, -12}, {0, -12, 20, 6}, {0, -12, 0, -24},
                             {-6, -24, 6, -24}, {0, -24, 0, -40}, {-5, -34, 5, -34}, {-5, 32, -5, 22}, {5, 32, 5, 22}};
static const Seg* LMSEG[7] = {LH, TREE, HOUSE, MILL, OBS, MAST, CHAPEL};
static const int LMSEGN[7] = {sizeof(LH) / sizeof(Seg), sizeof(TREE) / sizeof(Seg), sizeof(HOUSE) / sizeof(Seg), sizeof(MILL) / sizeof(Seg),
                              sizeof(OBS) / sizeof(Seg), sizeof(MAST) / sizeof(Seg), sizeof(CHAPEL) / sizeof(Seg)};

static void drawLandmark(const Landmark& l) {
  float t = g.clock;
  bool lost = l.state == L_LOST, sealed = l.state == L_SEALED;
  Col c = sealed ? GOLD : (lost ? rgba(0.75f, 0.04f, 0.08f) : INK);
  float jit = lost ? 2.5f : 0;
  float s = 1.15f, w = sealed ? 2.4f : 2.0f, gl = sealed ? 7 : (lost ? 6 : 3.5f);
  if (sealed) {
    float k = smooth01(l.t / 0.8f);
    wring(l.p, SEAL_R * (0.6f + 0.4f * k), 1.6f, withA(GOLD, 0.22f * k), 6);
    for (int i = 0; i < 3; i++) {
      float a0 = t * 0.25f + i * 2.094f;
      V2 sp = w2s(l.p);
      arcS(sp.x, sp.y, (SEAL_R - 8) * g.ppu, a0, a0 + 0.7f, 2.2f * g.ppu, withA(GOLD, 0.35f * k), 5 * g.ppu);
    }
    wsoft(l.p, 120, withA(GOLD, 0.12f + 0.05f * sinf(t * 2)));
  } else if (!lost) {
    // the invitation: a slowly turning dashed ring
    V2 sp = w2s(l.p);
    float pulse = 0.5f + 0.5f * sinf(t * 2.4f + l.seed);
    for (int i = 0; i < 12; i++) {
      float a0 = t * 0.4f + i * PI / 6;
      arcS(sp.x, sp.y, LM_LOOP_R * g.ppu, a0, a0 + 0.26f, 2.0f * g.ppu, withA(GOLD, 0.35f + 0.3f * pulse), 4 * g.ppu);
    }
    wsoft(l.p, 70, withA(INK, 0.05f));
  }
  if (lost) VL = &VO;
  const Seg* sg = LMSEG[l.type];
  for (int i = 0; i < LMSEGN[l.type]; i++) {
    V2 a = l.p + V2{sg[i].a, sg[i].b} * s, b = l.p + V2{sg[i].c, sg[i].d} * s;
    if (jit > 0) { a = a + V2{frange(-jit, jit), frange(-jit, jit)}; b = b + V2{frange(-jit, jit), frange(-jit, jit)}; }
    wcap(a, b, w * 0.5f, c, gl);
  }
  // moving parts
  if (l.type == 0) {  // lighthouse beam
    V2 lamp = l.p + V2{0, -25} * s;
    wdisc(lamp, 3, c, 6);
    if (!lost) for (int k = 0; k < 2; k++) {
      float a = t * 1.3f + k * PI;
      wcap(lamp, lamp + dirv(a) * 110, 6, withA(sealed ? GOLD : INK, 0.07f), 14, true);
    }
  } else if (l.type == 3) {  // windmill blades
    V2 hub = l.p + V2{0, -12} * s;
    float sp = lost ? 0.4f : 1.2f;
    for (int k = 0; k < 4; k++) {
      float a = t * sp + l.seed + k * PI / 2;
      V2 d = dirv(a), n = perp(d);
      wcap(hub, hub + d * 34, w * 0.5f, c, gl);
      wcap(hub + d * 12 + n * 6, hub + d * 34 + n * 6, w * 0.4f, c, gl * 0.6f);
      wcap(hub + d * 34, hub + d * 34 + n * 6, w * 0.4f, c, gl * 0.6f);
    }
    wdisc(hub, 3, c, 4);
  } else if (l.type == 4) {  // observatory dome
    V2 cc = w2s(l.p + V2{0, 8} * s);
    arcS(cc.x, cc.y, 19 * s * g.ppu, PI, 2 * PI, w * g.ppu, c, gl * g.ppu);
  } else if (l.type == 5) {  // mast light
    float b = 0.5f + 0.5f * sinf(t * 4 + l.seed);
    wdisc(l.p + V2{0, -43} * s, 3, lost ? c : withA(sealed ? GOLD : rgba(1, 1, 1), 0.4f + 0.6f * b), 8 * b);
  } else if (l.type == 6) {  // chapel door arch
    V2 cc = w2s(l.p + V2{0, 22} * s);
    arcS(cc.x, cc.y, 5 * s * g.ppu, PI, 2 * PI, w * g.ppu, c, gl * g.ppu);
  }
  VL = &VW;
  if (!lost && onScreen(l.p, 0)) {
    V2 sp = w2s(l.p + V2{0, 50});
    text(sp.x, sp.y, LM_NAMES[l.type], 13 * g.ppu, withA(sealed ? GOLD : INK, sealed ? 0.8f : 0.45f), 1, 0, 0, 2 * g.ppu);
  }
}

static void drawWorld() {
  VL = &VW;
  float t = g.clock;
  // preview of the dots still to come: faint dotted guide
  for (int i = g.nextIdx; i + 1 < (int)g.dots.size() && i < g.nextIdx + 3; i++) {
    V2 a = g.dots[i].p, b = g.dots[i + 1].p;
    if (g.dots[i].state == D_LOST || g.dots[i + 1].state == D_LOST) continue;
    float l = len(b - a); int n = (int)(l / 18);
    for (int k = 1; k < n; k++) wdisc(lerp2(a, b, (float)k / n), 1.2f, withA(INK, 0.12f / (1 + (i - g.nextIdx))));
  }
  // pictures: a dotted gold ghost while being drawn, a glowing ward once closed
  for (auto& f : g.figs) {
    if (!onScreen(f.c, f.R * g.ppu + 80) || f.state == F_BROKEN) continue;
    size_t n = f.pts.size();
    V2 cs = w2s(f.c);
    if (f.state == F_DRAWING) {
      float a = 0.22f + 0.08f * sinf(t * 3);
      for (size_t i = 0; i < n; i++) {
        V2 p0 = f.pts[i], p1 = f.pts[(i + 1) % n];
        float l = len(p1 - p0); int m = (int)(l / 14);
        for (int k = 1; k < m; k++) wdisc(lerp2(p0, p1, (float)k / m), 1.5f, withA(GOLD, a));
      }
      text(cs.x, cs.y - 10 * g.ppu, FIG_NAMES[f.type], 16 * g.ppu, withA(GOLD, 0.35f), 1, 0, 0, 4 * g.ppu);
    } else {
      float k = smooth01(f.t / 0.6f);
      wsoft(f.c, f.R * 1.1f, withA(GOLD, 0.10f + 0.03f * sinf(t * 1.7f)));
      for (size_t i = 0; i < n; i++) wcap(f.pts[i], f.pts[(i + 1) % n], 2.4f, withA(GOLD, 0.85f * k), 9);
      for (size_t i = 0; i < n; i++) {
        float s = fmodf(t * 0.35f + (float)i / n, 1.0f);
        wdisc(lerp2(f.pts[i], f.pts[(i + 1) % n], s), 2.2f, withA(rgba(1, 1, 1), 0.7f * k), 6, true);
      }
      text(cs.x, cs.y - 10 * g.ppu, "WARD", 15 * g.ppu, withA(GOLD, 0.5f * k), 1, 0.3f, 0, 5 * g.ppu);
    }
  }
  // landmarks
  for (auto& l : g.lms) if (onScreen(l.p, SEAL_R * g.ppu + 50)) drawLandmark(l);
  // the ink line: clean beyond the infection front, rotten before it
  int ns = (int)g.line.size();
  float inf = g.infOn ? g.infDist : -1;
  for (int i = 0; i + 1 < ns; i++) {
    V2 a = g.line[i], b = g.line[i + 1];
    if (!onScreen(a, 400) && !onScreen(b, 400) && !onScreen(lerp2(a, b, 0.5f), 400)) continue;
    float c0 = g.cum[i], c1 = g.cum[i + 1];
    if (inf >= c1) wcap(a, b, 3.2f, rgba(0.35f, 0.02f, 0.05f), 4);
    else if (inf <= c0) wcap(a, b, 2.6f, INK, 7);
    else {
      V2 m = lerp2(a, b, (inf - c0) / (c1 - c0));
      wcap(a, m, 3.2f, rgba(0.35f, 0.02f, 0.05f), 4);
      wcap(m, b, 2.6f, INK, 7);
    }
  }
  if (g.state != ST_TITLE) {
    // the taut tail to the pen
    V2 a = g.line.back(), b = g.pen;
    float cb = g.cum.back();
    if (inf <= cb) wcap(a, b, 2.2f, withA(INK, 0.85f), 6);
    else { V2 m = pointAt(inf); wcap(a, m, 3.2f, rgba(0.35f, 0.02f, 0.05f), 4); wcap(m, b, 2.2f, withA(INK, 0.85f), 6); }
    // flowing ticks along the tail
    float tl = len(b - a);
    for (float d = fmodf(t * 90, 40); d < tl; d += 40) wdisc(lerp2(a, b, d / tl), 1.6f, withA(rgba(1, 1, 1), 0.5f));
  }
  // dots
  for (int i = 0; i < (int)g.dots.size(); i++) {
    Dot& d = g.dots[i];
    if (!onScreen(d.p, 60)) continue;
    V2 sp = w2s(d.p);
    char num[16]; snprintf(num, 16, "%d", d.num);
    if (d.state == D_DONE) {
      if (d.inf) wdisc(d.p, 5.5f, rgba(0.4f, 0.02f, 0.06f), 3);
      else {
        float k = smooth01(d.t / 0.4f);
        wdisc(d.p, 5.5f, INK, 8);
        if (k < 1) wring(d.p, 8 + 40 * k, 2.5f * (1 - k), withA(INK, 1 - k), 6);
        text(sp.x + 9 * g.ppu, sp.y - 24 * g.ppu, num, 15 * g.ppu, withA(INK, 0.35f));
      }
    } else if (d.state == D_LOST) {
      VL = &VO;
      float r = 6;
      wcap(d.p + V2{-r, -r}, d.p + V2{r, r}, 1.4f, withA(ROT, 0.8f), 4);
      wcap(d.p + V2{-r, r}, d.p + V2{r, -r}, 1.4f, withA(ROT, 0.8f), 4);
      VL = &VW;
    } else {
      int ahead = i - g.nextIdx;
      bool figd = d.fig >= 0 && g.figs[d.fig].state == F_DRAWING;
      Col dc = figd ? mixc(INK, GOLD, 0.65f) : INK;
      // the closing dot sits on top of the picture's first dot: ring it and label it below
      float lx = d.closes ? sp.x - 14 * g.ppu : sp.x + 13 * g.ppu;
      int al = d.closes ? 2 : 0;
      if (ahead == 0) {
        float p = 0.5f + 0.5f * sinf(t * 5);
        wsoft(d.p, 60, withA(dc, 0.16f));
        wdisc(d.p, 7.5f, rgba(1, 1, 1), 12);
        wring(d.p, 17 + 4 * p, 1.6f, withA(dc, 0.6f), 6);
        if (d.closes) wring(d.p, 27 + 4 * p, 1.6f, withA(GOLD, 0.6f), 6);
        text(lx, d.closes ? sp.y + 8 * g.ppu : sp.y - 34 * g.ppu, num, 24 * g.ppu, rgba(1, 1, 1), al, 0.6f);
      } else {
        float a = fmaxf(0.75f / ahead, figd ? 0.4f : 0.0f);
        wring(d.p, d.closes ? 11 : 6, 1.8f, withA(dc, a), 3);
        text(d.closes ? sp.x - 12 * g.ppu : sp.x + 10 * g.ppu, d.closes ? sp.y + 8 * g.ppu : sp.y - 27 * g.ppu, num, 18 * g.ppu, withA(dc, a * 0.9f), al);
      }
    }
  }
  // lasso trail (comet)
  if (g.state == ST_PLAY) {
    for (size_t i = 1; i < g.trail.size(); i++) {
      float age = g.clock - g.trail[i].t;
      float a = clampf(1 - age / trailLife(), 0, 1);
      wcap(g.trail[i - 1].p, g.trail[i].p, 1.4f * a + 0.4f, withA(rgba(0.55f, 0.85f, 1), a * 0.55f), 4 * a);
    }
  }
}

static void drawOverlay() {
  VL = &VO;
  float t = g.clock;
  // the infection front: a burning head with fingers reaching up the line
  if (g.infOn && g.state != ST_TITLE) {
    V2 fp = pointAt(g.infDist);
    if (onScreen(fp, 200)) {
      float pulse = 0.5f + 0.5f * g.beat;
      for (float d = 0; d < 140; d += 7) {
        V2 a = pointAt(g.infDist - d), b = pointAt(g.infDist - d - 7);
        V2 j = {frange(-1, 1) * 1.5f, frange(-1, 1) * 1.5f};
        float k = 1 - d / 140;
        wcap(a + j, b, 2.0f + 3 * k, rgba(0.25f, 0.0f, 0.03f, k), 0);
        wcap(a + j, b, 0.9f, withA(ROT, k), 5 * k, true);
      }
      for (int f = 0; f < 5; f++) {
        float reach = (25 + 55 * (0.5f + 0.5f * sinf(t * (3 + f) + f * 1.7f))) * (0.6f + 0.4f * pulse);
        V2 prev = fp;
        for (float d = 8; d <= reach; d += 8) {
          V2 p = pointAt(g.infDist + d);
          V2 dir = norm(pointAt(g.infDist + d + 1) - p);
          float wob = sinf(t * 9 + f * 2.3f + d * 0.15f) * (2 + d * 0.12f) * (f % 2 ? 1 : -1);
          p = p + perp(dir) * wob;
          float k = 1 - d / reach;
          wcap(prev, p, 0.5f + 0.9f * k, withA(ROT, 0.8f * k), 3 * k, true);
          prev = p;
        }
      }
      wdisc(fp, 5 + 2 * pulse, rgba(0.15f, 0, 0.02f), 0);
      wdisc(fp, 2.5f + pulse, rgba(1, 0.3f, 0.2f), 14 + 10 * pulse, true);
      wsoft(fp, 70 + 30 * pulse, withA(ROT, 0.25f));
    }
  }
  // tendrils: a flickering warning line, then the lash
  for (auto& gr : g.grasps) {
    V2 dir = norm(gr.tip - gr.o), n = perp(dir);
    float L = len(gr.tip - gr.o);
    if (gr.t < 0.9f) {
      float k = gr.t / 0.9f, fl = 0.5f + 0.5f * sinf(t * 40);
      for (float d = 0; d < L; d += 22) wcap(gr.o + dir * d, gr.o + dir * fminf(L, d + 10), 1.0f, withA(ROT, (0.25f + 0.45f * k) * (0.6f + 0.4f * fl)), 4, true);
      V2 ts = w2s(gr.tip);
      ringS(ts.x, ts.y, (30 - 18 * k) * g.ppu, 1.5f * g.ppu, withA(ROT, 0.5f + 0.5f * k), 5 * g.ppu, true);
      wsoft(gr.o, 40 + 30 * k, withA(ROT, 0.3f * k));
    } else {
      float ext = gr.t < 1.05f ? clampf((gr.t - 0.9f) / 0.15f, 0, 1) : (gr.t < 1.8f ? 1 : clampf(1 - (gr.t - 1.8f) / 0.3f, 0, 1));
      float len2 = L * ext;
      V2 prev = gr.o;
      for (float d = 12; d <= len2 + 0.1f; d += 12) {
        float k = d / fmaxf(L, 1);
        V2 p = gr.o + dir * d + n * (sinf(d * 0.06f - t * 14) * 7 * (1 - k * 0.5f));
        float w = 9 * (1 - k * 0.75f);
        wcap(prev, p, w, rgba(0.10f, 0.0f, 0.02f), 0);
        wcap(prev, p, w * 0.35f, withA(ROT, 0.9f), 6, true);
        if (((int)(d / 12)) % 3 == 0) wcap(p, p + n * (w + 6) * (((int)(d / 12)) % 2 ? 1.0f : -1.0f), 1.2f, rgba(0.35f, 0.02f, 0.05f), 2);
        prev = p;
      }
      wdisc(prev, 6, rgba(0.15f, 0, 0.02f), 0);
      wdisc(prev, 2.5f, rgba(1, 0.4f, 0.3f), 8, true);
    }
  }
  // the Scribbler
  if (g.bossOn && onScreen(g.bossP, 300)) {
    V2 b = g.bossP;
    float rise = smooth01(g.bossT / 1.5f), hit = g.bossHit;
    float rage = (3 - g.bossHp) / 3.0f;
    wsoft(b, 190 * rise, withA(ROT, 0.35f + 0.2f * g.beat));
    int ns = 18;
    for (int i = 0; i < ns; i++) {
      float a = i * 2 * PI / ns + t * (0.4f + rage * 0.6f) * (i % 2 ? 1 : -1);
      float L = (BOSS_R + 18 + 26 * (0.5f + 0.5f * sinf(t * 5 + i * 1.7f)) + rage * 14) * rise;
      V2 p0 = b + dirv(a) * BOSS_R * 0.7f * rise, p1 = b + dirv(a + 0.15f * sinf(t * 3 + i)) * L;
      wcap(p0, p1, 3.2f * rise, rgba(0.12f, 0.0f, 0.03f), 0);
      wcap(p0, p1, 1.1f * rise, withA(ROT, 0.8f), 5, true);
    }
    wdisc(b, BOSS_R * rise, rgba(0.07f, 0.0f, 0.02f), 0);
    wring(b, BOSS_R * rise, 2.5f, withA(ROT, 0.7f + 0.3f * g.beat), 10);
    float open = g.bossStun > 0 ? 0.15f : (0.35f + 0.65f * smooth01((sinf(t * 0.9f) + 1) * 3)) ;
    open *= rise;
    // the eye is a horizontal pill: tall when open, a slit when shut
    float er = fmaxf(1.5f, 21 * open) * rise, ehl = (30 - 16 * open) * rise;
    V2 look = norm(g.pen - b) * 8 * rise;
    look.y *= open;
    wcap(b - V2{ehl, 0}, b + V2{ehl, 0}, er + 2.5f, withA(ROT, 0.9f), 8);
    wcap(b - V2{ehl, 0}, b + V2{ehl, 0}, er, mixc(rgba(0.78f, 0.70f, 0.56f), rgba(1, 1, 1), hit), 0);
    float ir = fminf(14 * rise, er);
    if (ir > 2) {
      wdisc(b + look, ir, rgba(1, 0.32f, 0.08f), 8);
      wdisc(b + look, ir * 0.65f, rgba(0.7f, 0.02f, 0.04f), 0);
      float pl = fminf(9 * rise, er - 1);
      wcap(b + look + V2{0, -pl}, b + look + V2{0, pl}, (2.2f + rage * 1.5f) * rise, rgba(0, 0, 0), 0);
    }
    if (rise > 0.9f) {
      V2 sp = w2s(b + V2{0, -BOSS_R - 70});
      for (int i = 0; i < 3; i++) {
        float x = sp.x + (i - 1) * 18 * g.ppu;
        if (i < g.bossHp) discS(x, sp.y, 5 * g.ppu, ROT, 6 * g.ppu); else ringS(x, sp.y, 5 * g.ppu, 1.2f * g.ppu, withA(ROT, 0.4f));
      }
    }
  } else if (g.bossOn && g.state == ST_PLAY) {
    // point at it
    V2 sp = w2s(g.bossP), c = {g_W * 0.5f, g_H * 0.5f}, dd = norm(sp - c);
    float m = 50;
    float sx = dd.x != 0 ? (g_W * 0.5f - m) / fabsf(dd.x) : 1e9f, sy = dd.y != 0 ? (g_H * 0.5f - m) / fabsf(dd.y) : 1e9f;
    V2 e = c + dd * fminf(sx, sy);
    discS(e.x, e.y, 9, withA(ROT, 0.6f + 0.4f * g.beat), 12);
  }
  // eraser sweep
  if (g.eraseFx > 0) {
    float k = 1 - g.eraseFx;
    wring(g.eraseAt, 30 + 180 * k, 6 * g.eraseFx, withA(rgba(0.9f, 0.97f, 1), g.eraseFx), 12 * g.eraseFx, true);
  }
  // spores: spiked, breathing dark cores with a red halo
  for (auto& s : g.spores) {
    if (s.t < 0 || !onScreen(s.p, 80)) continue;
    float in = smooth01(s.t / 0.6f), fade = s.t > 29 ? clampf((32 - s.t) / 3, 0, 1) : 1;
    float a = in * fade;
    wsoft(s.p, 46, withA(ROT, 0.3f * a));
    for (int k = 0; k < 9; k++) {
      float ang = k * 2 * PI / 9 + t * 0.8f + s.seed;
      float L = 13 + 5 * sinf(t * 6 + k * 1.3f + s.seed);
      wcap(s.p, s.p + dirv(ang) * L * a, 1.1f, withA(rgba(0.7f, 0.03f, 0.07f), a), 3);
    }
    wdisc(s.p, 8 * a, rgba(0.08f, 0, 0.02f, a), 0);
    wdisc(s.p + norm(g.pen - s.p) * 2.5f, 2.6f * a, rgba(1, 0.35f, 0.2f, a), 6, true);
  }
  // loops just closed
  for (auto& l : g.loops) {
    float k = l.t / 0.9f, a = 1 - k;
    for (size_t i = 0; i < l.pts.size(); i++) {
      V2 p0 = l.pts[i], p1 = l.pts[(i + 1) % l.pts.size()];
      wcap(p0, p1, 2.5f * a + 0.5f, withA(rgba(0.85f, 0.97f, 1), a), 10 * a, true);
    }
  }
  // particles
  for (auto& p : g.parts) {
    float k = p.life / p.max;
    VL = p.over ? &VO : &VW;
    wdisc(p.p, p.r * (1 - k * 0.5f), withA(p.c, (1 - k) * (1 - k)), p.r * 1.5f, true);
  }
  VL = &VO;
  // the pen
  {
    float alive = g.state == ST_DEAD ? clampf(1 - g.stateT * 1.5f, 0, 1) : 1;
    if (alive > 0) {
      wsoft(g.pen, 55, withA(INK, 0.22f * alive));
      wdisc(g.pen, 7, withA(rgba(1, 1, 1), alive), 12);
      wdisc(g.pen, 3, withA(rgba(0.55f, 0.9f, 1), alive), 0);
      if (g.state == ST_PLAY) {
        V2 sp = w2s(g.pen);
        int md = maxDash();
        if (g.dashCharges < md) {
          float cd = clampf(1 - g.dashCD / 2.0f, 0, 1);
          arcS(sp.x, sp.y, 15 * g.ppu, -PI / 2, -PI / 2 + cd * 2 * PI, 1.6f * g.ppu, withA(INK, 0.35f));
        } else ringS(sp.x, sp.y, 15 * g.ppu, 1.4f * g.ppu, withA(INK, 0.25f + 0.15f * sinf(t * 4)));
        for (int i = 0; i < md; i++) {
          float a = -PI / 2 + (i - (md - 1) * 0.5f) * 0.5f;
          V2 q = sp + dirv(a) * 24 * g.ppu;
          if (i < g.dashCharges) discS(q.x, q.y, 2.4f * g.ppu, withA(INK, 0.8f), 3 * g.ppu); else ringS(q.x, q.y, 2.4f * g.ppu, 0.8f * g.ppu, withA(INK, 0.3f));
        }
        if (g.shield) ringS(sp.x, sp.y, 30 * g.ppu, 1.5f * g.ppu, withA(rgba(0.6f, 0.9f, 1), 0.35f + 0.2f * sinf(t * 3)), 6 * g.ppu, true);
        if (g.invuln > 0) ringS(sp.x, sp.y, 22 * g.ppu, 2 * g.ppu, withA(rgba(0.6f, 0.9f, 1), clampf(g.invuln * 4, 0, 1)), 6 * g.ppu, true);
      }
    }
  }
}

static void glitchText(float x, float y, const char* s, float size, Col c, int align, float amt, float spacing = 0) {
  char buf[96]; strncpy(buf, s, 95); buf[95] = 0;
  static const char junk[] = "#%&@$?!/\\<>";
  for (char* p = buf; *p; p++) if (*p != ' ' && frand() < amt * 0.08f) *p = junk[rnd() % (sizeof(junk) - 1)];
  float jx = frange(-1, 1) * amt * size * 0.08f, jy = frange(-1, 1) * amt * size * 0.04f;
  float off = size * (0.03f + amt * 0.06f);
  text(x + jx - off, y + jy, buf, size, rgba(1, 0, 0.1f, 0.55f), align, 0, 0, spacing);
  text(x + jx + off, y + jy, buf, size, rgba(0, 0.8f, 1, 0.35f), align, 0, 0, spacing);
  text(x + jx, y + jy, buf, size, c, align, 0.5f, 0, spacing);
}

static void drawHud() {
  VL = &VO;
  float u = g_H / 1080.0f, t = g.clock;
  char b[96];
  if (g.state == ST_PLAY || g.state == ST_DEAD) {
    snprintf(b, 96, "%d", g.score);
    text(40 * u, 30 * u, b, 54 * u, rgba(1, 1, 1, 0.95f), 0, 0.3f);
    snprintf(b, 96, "DOT %d   SEALED %d   SPORES %d", g.dotsDone + 1, g.sealedN, g.killed);
    text(42 * u, 92 * u, b, 17 * u, withA(INK, 0.5f), 0, 0, 0, 2 * u);
    snprintf(b, 96, "BEST %d", g.best);
    text(g_W - 40 * u, 38 * u, b, 20 * u, withA(INK, 0.5f), 2, 0, 0, 2 * u);
    // flow multiplier and its draining timer
    if (g.combo > 0 && g.state == ST_PLAY) {
      int m = flowMult();
      float k = clampf(g.flowLeft / fmaxf(g.flowMax, 0.01f), 0, 1);
      Col fc = m >= 4 ? GOLD : INK;
      snprintf(b, 96, "FLOW x%d", m);
      text(42 * u, 124 * u, b, 22 * u, withA(fc, 0.9f), 0, m >= 3 ? 0.5f : 0, 0, 3 * u);
      snprintf(b, 96, "%d", g.combo);
      text(42 * u + textW("FLOW x0", 22 * u) + 30 * u, 128 * u, b, 15 * u, withA(fc, 0.5f));
      capS(42 * u, 160 * u, 42 * u + 170 * u, 160 * u, 1.5f * u, rgba(1, 1, 1, 0.08f));
      capS(42 * u, 160 * u, 42 * u + 170 * u * k, 160 * u, 2 * u, withA(fc, 0.9f), 5 * u);
    }
    // eraser charges
    if (g.state == ST_PLAY) {
      float ex = g_W * 0.5f + 230 * u, ey = g_H - 52 * u;
      for (int i = 0; i < maxErasers(); i++) {
        bool have = i < g.erasers;
        if (have) discS(ex + i * 22 * u, ey, 6 * u, rgba(0.92f, 0.97f, 1), 6 * u);
        else ringS(ex + i * 22 * u, ey, 6 * u, 1.2f * u, rgba(1, 1, 1, 0.25f));
      }
      text(ex - 8 * u, ey - 34 * u, "ERASE  RMB / E", 12 * u, withA(INK, 0.5f), 0, 0, 0, 2 * u);
      if (g.surgeWarn > 0 || g.surgeOn > 0) {
        float p = 0.5f + 0.5f * sinf(t * 25);
        text(g_W * 0.5f - 230 * u, ey - 10 * u, g.surgeOn > 0 ? "LUNGING" : "!!", 16 * u, withA(ROT, 0.5f + 0.5f * p), 2, 0.6f, 0, 3 * u);
      }
    }
    // distance between the rot and the pen, measured along the line
    if (g.infOn && g.state == ST_PLAY) {
      float gap = fmaxf(0, penFuse() - g.infDist);
      float k = clampf(gap / 1300, 0, 1);
      float bw = 360 * u, bx = g_W * 0.5f - bw * 0.5f, by = g_H - 52 * u;
      Col bc = mixc(ROT, INK, smooth01(k * 1.6f));
      capS(bx, by, bx + bw, by, 2 * u, rgba(1, 1, 1, 0.08f));
      if (k > 0.005f) capS(bx + bw * (1 - k), by, bx + bw, by, 2.5f * u, bc, 6 * u);
      capS(bx, by, bx + bw * (1 - k), by, 2.5f * u, withA(ROT, 0.55f + 0.3f * g.beat), 4 * u);
      snprintf(b, 96, "%d", (int)gap);
      text(g_W * 0.5f, by - 34 * u, b, 20 * u, withA(bc, 0.9f), 1, 0.3f);
      text(bx, by - 26 * u, "ROT", 13 * u, withA(ROT, 0.7f), 0, 0, 0, 3 * u);
      text(bx + bw, by - 26 * u, "PEN", 13 * u, withA(INK, 0.6f), 2, 0, 0, 3 * u);
    }
    // off-screen target arrow
    if (g.state == ST_PLAY) {
      Dot& d = g.dots[g.nextIdx];
      V2 sp = w2s(d.p);
      float m = 60 * u;
      if (sp.x < m || sp.y < m || sp.x > g_W - m || sp.y > g_H - m) {
        V2 c = {g_W * 0.5f, g_H * 0.5f}, dd = norm(sp - c);
        float sx = dd.x != 0 ? (g_W * 0.5f - m) / fabsf(dd.x) : 1e9f, sy = dd.y != 0 ? (g_H * 0.5f - m) / fabsf(dd.y) : 1e9f;
        V2 e = c + dd * fminf(sx, sy), n = perp(dd);
        V2 tip = e + dd * 14 * u, l = e - dd * 6 * u + n * 10 * u, r = e - dd * 6 * u - n * 10 * u;
        capS(tip.x, tip.y, l.x, l.y, 2 * u, INK, 6 * u); capS(tip.x, tip.y, r.x, r.y, 2 * u, INK, 6 * u);
        snprintf(b, 96, "%d", d.num);
        V2 tp = e - dd * 30 * u;
        text(tp.x, tp.y - 10 * u, b, 18 * u, withA(INK, 0.8f), 1);
      }
    }
    // perks held
    float py = g_H - 40 * u;
    for (int i = NPERK - 1; i >= 0; i--) {
      int n = i == P_SHIELD ? (g.shield ? 1 : 0) : g.perk[i];
      if (!n) continue;
      if (n > 1) snprintf(b, 96, "%s x%d", PERKS[i].name, n); else snprintf(b, 96, "%s", PERKS[i].name);
      text(40 * u, py - 14 * u, b, 13 * u, withA(GOLD, 0.55f), 0, 0, 0, 2 * u);
      py -= 22 * u;
    }
    // chapter title card
    if (g.state == ST_PLAY && g.chapterT < 4.5f) {
      float a = clampf(g.chapterT / 0.8f, 0, 1) * clampf((4.5f - g.chapterT) / 1.0f, 0, 1);
      float cy = g_H * 0.40f;
      snprintf(b, 96, "CHAPTER %s", ROMAN[g.chapter]);
      text(g_W * 0.5f, cy, b, 18 * u, withA(INK, 0.6f * a), 1, 0, 0, 10 * u);
      text(g_W * 0.5f, cy + 30 * u, CHAPTERS[g.chapter], 52 * u, withA(rgba(1, 1, 1), 0.9f * a), 1, 0.6f, 0, 12 * u);
      float lw = 220 * u * smooth01(g.chapterT / 1.2f);
      capS(g_W * 0.5f - lw, cy + 100 * u, g_W * 0.5f + lw, cy + 100 * u, 1 * u, withA(INK, 0.4f * a), 4 * u);
    }
  }
  // perk draft
  if (g.drafting) {
    float k = smooth01(g.draftT / 0.35f);
    rectF(0, 0, g_W, g_H, rgba(0.01f, 0.01f, 0.02f, 0.6f * k));
    text(g_W * 0.5f, g_H * 0.5f - 230 * u, "CHOOSE A GIFT", 34 * u, withA(GOLD, k), 1, 0.6f, 0, 10 * u);
    for (int i = 0; i < 3; i++) {
      int p = g.choice[i];
      if (p < 0) continue;
      float x, y, w, h; draftCard(i, x, y, w, h);
      float ki = smooth01((g.draftT - i * 0.07f) / 0.35f);
      y += (1 - ki) * 50 * u;
      bool hv = g.hover == i;
      Col bc = hv ? GOLD : withA(INK, 0.5f);
      rectF(x, y, w, h, rgba(0.05f, 0.06f, 0.09f, 0.94f * ki));
      if (hv) softS(x + w * 0.5f, y + h * 0.5f, w * 0.9f, withA(GOLD, 0.12f));
      float r = 1.5f * u, gl = hv ? 8 * u : 3 * u;
      capS(x, y, x + w, y, r, withA(bc, ki), gl); capS(x + w, y, x + w, y + h, r, withA(bc, ki), gl);
      capS(x + w, y + h, x, y + h, r, withA(bc, ki), gl); capS(x, y + h, x, y, r, withA(bc, ki), gl);
      snprintf(b, 96, "%d", i + 1);
      text(x + 20 * u, y + 16 * u, b, 18 * u, withA(INK, 0.4f * ki));
      text(x + w * 0.5f, y + 70 * u, PERKS[p].name, 28 * u, withA(hv ? GOLD : rgba(1, 1, 1), ki), 1, hv ? 0.6f : 0.2f, 0, 3 * u);
      capS(x + w * 0.3f, y + 122 * u, x + w * 0.7f, y + 122 * u, 1 * u, withA(GOLD, 0.4f * ki));
      text(x + w * 0.5f, y + 150 * u, PERKS[p].desc, 19 * u, withA(INK, 0.85f * ki), 1);
      text(x + w * 0.5f, y + 180 * u, PERKS[p].desc2, 19 * u, withA(INK, 0.85f * ki), 1);
      int have = g.perk[p], mx = PERKS[p].max;
      if (mx > 1)
        for (int s = 0; s < mx; s++) {
          float px = x + w * 0.5f + (s - (mx - 1) * 0.5f) * 20 * u, pyy = y + h - 36 * u;
          if (s < have) discS(px, pyy, 5 * u, GOLD, 4 * u);
          else if (s == have) discS(px, pyy, 5 * u, withA(GOLD, 0.5f + 0.5f * sinf(t * 6)), 6 * u);
          else ringS(px, pyy, 5 * u, 1.2f * u, withA(GOLD, 0.3f));
        }
    }
    text(g_W * 0.5f, g_H * 0.5f + 230 * u, "CLICK OR PRESS 1 / 2 / 3", 15 * u, withA(INK, 0.45f * k), 1, 0, 0, 4 * u);
  }
  // messages
  float my = g_H * 0.2f;
  for (auto& m : g.msgs) {
    float a = clampf(m.t / 0.15f, 0, 1) * clampf((m.dur - m.t) / 0.4f, 0, 1);
    if (m.kind == 1) {
      float amt = clampf(1 - m.t / 0.6f, 0.15f, 1);
      glitchText(g_W * 0.5f, my, m.s, 40 * u, withA(rgba(1, 0.12f, 0.15f), a), 1, amt, 6 * u);
    } else {
      text(g_W * 0.5f, my, m.s, 28 * u, withA(m.kind == 2 ? GOLD : INK, a), 1, 0.5f, 0, 4 * u);
    }
    my += 56 * u;
  }
  if (g.state == ST_TITLE) {
    float cy = g_H * 0.3f;
    float gl = frand() < 0.04f ? 1.0f : 0.0f;
    if (gl > 0) glitchText(g_W * 0.5f, cy, "BEAMR", 150 * u, rgba(1, 1, 1), 1, 1, 24 * u);
    else text(g_W * 0.5f, cy, "BEAMR", 150 * u, rgba(1, 1, 1), 1, 0.7f, 0, 24 * u);
    text(g_W * 0.5f, cy + 175 * u, "AN ENDLESS DOT TO DOT", 22 * u, withA(INK, 0.7f), 1, 0, 0, 8 * u);
    const char* how[4] = {"connect the dots in order.", "the source is rotten. the rot crawls along the line you draw. stay ahead of it.",
                         "loop around landmarks to seal them. loop around spores to kill them. loop around rot to burn it.",
                         "finish the gold pictures to raise wards. keep a straight fast line for flow."};
    for (int i = 0; i < 4; i++) text(g_W * 0.5f, cy + (240 + i * 38) * u, how[i], 22 * u, withA(INK, 0.55f), 1);
    float p = 0.5f + 0.5f * sinf(t * 3);
    text(g_W * 0.5f, g_H * 0.78f, "CLICK TO BEGIN", 26 * u, withA(rgba(1, 1, 1), 0.5f + 0.5f * p), 1, 0.6f, 0, 6 * u);
    text(g_W * 0.5f, g_H - 60 * u, "MOUSE / WASD steer     SPACE / CLICK dash     RMB / E erase     WHEEL zoom     F11 fullscreen     ESC quit", 16 * u, withA(INK, 0.35f), 1, 0, 0, 2 * u);
    if (g.best > 0) { snprintf(b, 96, "BEST %d", g.best); text(g_W * 0.5f, g_H * 0.78f + 50 * u, b, 18 * u, withA(GOLD, 0.6f), 1, 0, 0, 3 * u); }
  }
  if (g.state == ST_DEAD && g.stateT > 0.5f) {
    float a = clampf((g.stateT - 0.5f) / 0.6f, 0, 1);
    float cy = g_H * 0.36f;
    glitchText(g_W * 0.5f, cy, "CONSUMED", 120 * u, withA(rgba(1, 0.1f, 0.14f), a), 1, clampf(1.6f - g.stateT * 0.5f, 0.12f, 1), 18 * u);
    text(g_W * 0.5f, cy + 150 * u, g.cause, 24 * u, withA(INK, 0.7f * a), 1, 0, 0, 4 * u);
    snprintf(b, 96, "SCORE %d     DOTS %d     SEALED %d     SPORES %d", g.score, g.dotsDone, g.sealedN, g.killed);
    text(g_W * 0.5f, cy + 200 * u, b, 22 * u, withA(rgba(1, 1, 1), 0.85f * a), 1, 0, 0, 3 * u);
    if (g.score >= g.best && g.score > 0) text(g_W * 0.5f, cy + 245 * u, "NEW BEST", 22 * u, withA(GOLD, a), 1, 0.6f, 0, 6 * u);
    if (g.stateT > 1.4f) {
      float p = 0.5f + 0.5f * sinf(t * 3);
      text(g_W * 0.5f, g_H * 0.8f, "CLICK TO DRAW AGAIN", 24 * u, withA(rgba(1, 1, 1), 0.4f + 0.5f * p), 1, 0.4f, 0, 6 * u);
    }
  }
}

static void drawCursor(V2 ms, bool useMouse) {
  if (!useMouse || g.state == ST_DEAD) return;
  VL = &VO;
  float u = g_H / 1080.0f;
  ringS(ms.x, ms.y, 7 * u, 1.5f * u, rgba(1, 1, 1, 0.7f), 3 * u);
  discS(ms.x, ms.y, 1.5f * u, rgba(1, 1, 1, 0.9f));
}

static void buildPost(PostPC& pc) {
  pc = {};
  pc.a[0] = g_W; pc.a[1] = g_H; pc.a[2] = vtime(); pc.a[3] = g.danger;
  V2 c = g.cam - g_shakeOff * (1.0f / g.ppu);
  pc.b[0] = c.x; pc.b[1] = c.y; pc.b[2] = 1.0f / g.ppu; pc.b[3] = SPAN;
  pc.c[0] = g.pen.x; pc.c[1] = g.pen.y; pc.c[2] = fminf(g.glitch, 1.5f); pc.c[3] = g.flash;
  for (int i = 0; i < 3; i++) { pc.e[i] = g.bg[i]; pc.f[i] = g.grid[i]; }
  pc.e[3] = g.drafting ? 1.0f : 0.0f;
  pc.d[0] = g.state == ST_DEAD ? g.deathT : 0; pc.d[1] = clampf(g.beat, 0, 1); pc.d[2] = g.redFlash; pc.d[3] = g.state == ST_TITLE;
}

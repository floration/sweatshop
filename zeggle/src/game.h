// zeggle: endless peg drop. The ball falls forever through pegs, bars, spinners and bumpers while a toothed ceiling
// chases it down. Hold the mouse to slow time to 1/10 and aim, release to dash (1 s cooldown).
#pragma once
#include <stdio.h>
#include "draw.h"
#include "audio.h"
#include "sprites.h"

static const float WORLD_W = 560;   // walls at x = 0 and x = WORLD_W (35 tiles of 16)
static const float BALL_R = 6;      // 12 px ball inside its 16x16 sprite
static const float PEG_R = 5;       // 10 px ring inside its 16x16 sprite
static const float BUMP_R = 8;      // full 16x16 sprite
static const float GRAV = 640;
static const float MAX_SPEED = 760;
static const float DASH_SPEED = 640;
static const float DASH_CD = 1.0f;  // real seconds
static const float SLOW = 0.1f;
static const float CAM_Y = 150;     // ball's fixed screen height (camera locked to the ball)
static const float PX_PER_M = 32;

static uint32_t g_rng = 0x9E3779B9u;
static inline uint32_t rnd() { g_rng ^= g_rng << 13; g_rng ^= g_rng >> 17; g_rng ^= g_rng << 5; return g_rng; }
static inline float frand() { return (rnd() >> 8) * (1.0f / 16777216.0f); }
static inline float frand(float a, float b) { return a + (b - a) * frand(); }
static inline int irand(int n) { return (int)(rnd() % (uint32_t)n); }
static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

enum { O_PEG, O_BUMP, O_BAR, O_SPIN, O_SPIKE };
// O_SPIKE: a strip of wall spikes on a vertical wall stretch; x = wall edge, y = top, len = height, av = side (0 L, 1 R)
struct Obj { int k; float x, y, r, len, ang, av, hitT, flash; bool hit, dead; };
struct Part { float x, y, vx, vy, life, max, size; Col c; };
struct WP { float y, x; };  // wall polyline point: world y (increasing) and the wall edge's world x

static struct Game {
  int state; // 0 play, 1 dead
  float bx, by, vx, vy;
  float doomY;
  float genY;
  float cd, dashT, ts, aimX, aimY;
  bool aiming, prevDown, dashedOnce, needRelease, spiked;
  const char* deathMsg;
  std::vector<WP> wall[2];  // [0] left edge, [1] right edge
  int score, combo, best, bestDepth;
  float comboT, gt, rt, deadT, readyPulse, wallSndT, barSndT;
  std::vector<Obj> objs;
  std::vector<Part> parts;
  float trail[40][2]; int trN;
} G;

static void burst(float x, float y, int n, float spd, Col c, float life = 0.5f, float size = 1.5f) {
  for (int i = 0; i < n; i++) {
    float a = frand(0, 2 * PI), s = frand(0.2f, 1.0f) * spd;
    G.parts.push_back({x, y, cosf(a) * s, sinf(a) * s, life * frand(0.6f, 1.0f), life, size * frand(0.7f, 1.3f), c});
  }
}

// ---------------------------------------------------------------- level generation
static float segDist(float px, float py, float ax, float ay, float bx, float by, float& cx, float& cy) {
  float dx = bx - ax, dy = by - ay, l2 = dx * dx + dy * dy;
  float t = l2 > 0 ? clampf(((px - ax) * dx + (py - ay) * dy) / l2, 0, 1) : 0;
  cx = ax + dx * t; cy = ay + dy * t;
  return sqrtf((px - cx) * (px - cx) + (py - cy) * (py - cy));
}
static void barEnds(const Obj& o, float& ax, float& ay, float& bx, float& by) {
  float c = cosf(o.ang) * o.len, s = sinf(o.ang) * o.len;
  ax = o.x - c; ay = o.y - s; bx = o.x + c; by = o.y + s;
}
// ---- the side walls: two polylines that wander in and out with slopes, notches, bumpers and (rarely) spikes
static const float MAX_INSET = 140;  // how far a wall may push in from the outer bound (gap stays >= 280)
static float wallX(int s, float y) {
  auto& w = G.wall[s];
  if (w.empty()) return s ? WORLD_W : 0;
  if (y <= w.front().y) return w.front().x;
  int lo = 0, hi = (int)w.size() - 1;
  if (y >= w[hi].y) return w[hi].x;
  while (hi - lo > 1) { int m = (lo + hi) / 2; if (w[m].y <= y) lo = m; else hi = m; }
  float t = (y - w[lo].y) / (w[hi].y - w[lo].y);
  return w[lo].x + (w[hi].x - w[lo].x) * t;
}
static inline float insetToX(int s, float in) { return floorf(s ? WORLD_W - in : in); }
static Obj mk(int k, float x, float y, float r) { Obj o = {}; o.k = k; o.x = x; o.y = y; o.r = r; return o; }
static void extendWall(int s, float upto) {
  auto& w = G.wall[s];
  while (w.back().y < upto) {
    float y = w.back().y, x = w.back().x, in = s ? WORLD_W - x : x;
    float r = frand();
    if (y < 500) { w.push_back({y + 64, x}); continue; }  // open start
    if (r < 0.32f) {  // straight stretch, maybe with a bumper or spikes on it
      if (y > 1600 && frand() < 0.12f) {
        float len = 48 + 16 * irand(3);
        Obj o = mk(O_SPIKE, x, y + 16, 8); o.len = len; o.av = (float)s;
        G.objs.push_back(o);
        w.push_back({y + len + 32, x});
      } else {
        float dy = floorf(frand(48, 160));
        w.push_back({y + dy, x});
        if (dy >= 64 && frand() < 0.4f) G.objs.push_back(mk(O_BUMP, x, y + floorf(dy * 0.5f), BUMP_R));
      }
    } else if (r < 0.75f) {  // slope to a new inset
      float ni = floorf(frand(0, MAX_INSET));
      float dy = fmaxf(32, floorf(fabsf(ni - in) * frand(0.9f, 1.7f)));
      w.push_back({y + dy, insetToX(s, ni)});
    } else {  // a ledge that juts in and back out
      float d = frand(30, 70); if (in + d > MAX_INSET) d = MAX_INSET - in;
      if (d < 16) { w.push_back({y + 48, insetToX(s, in * 0.3f)}); continue; }
      float d1 = floorf(d * frand(1.0f, 1.6f)), flat = floorf(frand(16, 48)), d2 = floorf(d * frand(0.8f, 1.4f));
      w.push_back({y + d1, insetToX(s, in + d)});
      w.push_back({y + d1 + flat, insetToX(s, in + d)});
      if (flat >= 32 && frand() < 0.3f) G.objs.push_back(mk(O_BUMP, insetToX(s, in + d), y + d1 + floorf(flat * 0.5f), BUMP_R));
      w.push_back({y + d1 + flat + d2, insetToX(s, in)});
    }
  }
}

// Is there room for something of radius rad at (x,y), leaving a ball-sized gap to everything else?
static bool freeAt(float x, float y, float rad) {
  if (x < rad + 16 || x > WORLD_W - rad - 16) return false;
  for (float dy = -rad - 14; dy <= rad + 14; dy += rad + 14)
    if (x - rad - 16 < wallX(0, y + dy) || x + rad + 16 > wallX(1, y + dy)) return false;
  for (auto& o : G.objs) {
    if (o.dead || o.k == O_SPIKE || fabsf(o.y - y) > 220) continue;
    float d;
    if (o.k == O_SPIN) d = hypotf(x - o.x, y - o.y) - o.len;
    else if (o.k == O_BAR) { float ax, ay, bx, by, cx, cy; barEnds(o, ax, ay, bx, by); d = segDist(x, y, ax, ay, bx, by, cx, cy); }
    else d = hypotf(x - o.x, y - o.y);
    if (d < rad + o.r + BALL_R * 2 + 8) return false;
  }
  return true;
}
static bool addPeg(float x, float y) { if (!freeAt(x, y, PEG_R)) return false; G.objs.push_back(mk(O_PEG, x, y, PEG_R)); return true; }
static void scatter(float y0, float h, int n) {
  for (int i = 0, placed = 0; i < n * 6 && placed < n; i++) placed += addPeg(frand(20, WORLD_W - 20), frand(y0, y0 + h));
}
static void addBar(float x0, float y0, float x1, float y1, int k, float av) {
  Obj o = mk(k, (x0 + x1) * 0.5f, (y0 + y1) * 0.5f, 3.5f);
  o.len = hypotf(x1 - x0, y1 - y0) * 0.5f; o.ang = atan2f(y1 - y0, x1 - x0); o.av = av;
  G.objs.push_back(o);
}

static void genChunk() {
  const float H = 240;
  float y0 = G.genY; G.genY += H;
  extendWall(0, y0 + H + 300); extendWall(1, y0 + H + 300);
  float diff = clampf(y0 / 30000.0f, 0, 1);
  int p = irand(7);
  switch (p) {
    case 0: scatter(y0, H, 12 + irand(6)); break;
    case 1: { // lattice
      int row = 0;
      for (float y = y0 + 26; y < y0 + H - 10; y += 50, row++)
        for (float x = 34 + (row & 1) * 27; x < WORLD_W - 30; x += 54)
          if (frand() < 0.72f) addPeg(x, y);
    } break;
    case 2: { // slanted bars
      int nb = 1 + irand(2);
      for (int i = 0; i < nb; i++) {
        float len = frand(40, 75), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 40, y0 + H - 40);
        float a = (irand(2) ? 1 : -1) * frand(0.3f, 0.65f);
        if (freeAt(x, y, len)) addBar(x - cosf(a) * len, y - sinf(a) * len, x + cosf(a) * len, y + sinf(a) * len, O_BAR, 0);
      }
      scatter(y0, H, 8);
    } break;
    case 3: { // spinners
      int ns = 1 + (frand() < 0.3f + diff * 0.5f);
      for (int i = 0; i < ns; i++) {
        float len = frand(36, 58), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 60, y0 + H - 60);
        float av = (irand(2) ? 1 : -1) * frand(1.2f, 2.4f + diff * 2);
        if (freeAt(x, y, len)) addBar(x - len, y, x + len, y, O_SPIN, av);
      }
      scatter(y0, H, 8);
    } break;
    case 4: { // bumpers
      int nb = 3 + irand(3);
      for (int i = 0; i < nb; i++) {
        float r = BUMP_R, x = frand(r + 30, WORLD_W - r - 30), y = frand(y0 + 30, y0 + H - 30);
        if (freeAt(x, y, r)) G.objs.push_back(mk(O_BUMP, x, y, r));
      }
      scatter(y0, H, 7);
    } break;
    case 5: { // ring of pegs with a gap
      float R = frand(55, 80), cx = frand(R + 40, WORLD_W - R - 40), cy = y0 + H * 0.5f;
      int n = (int)(2 * PI * R / 36), gap = irand(n);
      for (int i = 0; i < n; i++) {
        if ((i - gap + n) % n < 3) continue;
        float a = i * 2 * PI / n;
        addPeg(cx + cosf(a) * R, cy + sinf(a) * R);
      }
      scatter(y0, H, 4);
    } break;
    case 6: { // V funnel
      float cx = frand(170, WORLD_W - 170), y = y0 + 70;
      if (freeAt(cx - 75, y + 40, 60) && freeAt(cx + 75, y + 40, 60)) {
        addBar(cx - 135, y, cx - 26, y + 80, O_BAR, 0);
        addBar(cx + 135, y, cx + 26, y + 80, O_BAR, 0);
      }
      scatter(y0, H, 8);
    } break;
  }
  // later on, sprinkle extra spinners in
  if (frand() < diff * 0.4f) {
    float len = frand(30, 50), x = frand(len + 30, WORLD_W - len - 30), y = frand(y0 + 40, y0 + H - 40);
    if (freeAt(x, y, len)) addBar(x - len, y, x + len, y, O_SPIN, (irand(2) ? 1 : -1) * frand(2, 4));
  }
}

static void reset() {
  int best = G.best, bestDepth = G.bestDepth;
  G.objs.clear(); G.parts.clear();
  G = Game();
  G.best = best; G.bestDepth = bestDepth;
  G.bx = WORLD_W * 0.5f; G.by = 0; G.vx = frand(-30, 30); G.vy = 0;
  G.doomY = -320; G.genY = 140; G.ts = 1; G.aimX = 0; G.aimY = 1;
  G.prevDown = true; G.needRelease = true;
  G.deathMsg = "CAUGHT";
  for (int s = 0; s < 2; s++) { G.wall[s].push_back({-2000, insetToX(s, 0)}); G.wall[s].push_back({300, insetToX(s, 0)}); }
}

static void wallBounce(float nx, float ny) {
  float vn = G.vx * nx + G.vy * ny;
  if (vn >= 0) return;
  if (vn < -150 && G.wallSndT <= 0) { sfx(180, 120, 0.06f, 0.12f, W_SQUARE); G.wallSndT = 0.08f; }
  G.vx -= 1.55f * vn * nx; G.vy -= 1.55f * vn * ny;
}

// ---------------------------------------------------------------- simulation
static const int PENTA[5] = {0, 2, 4, 7, 9};
static void hitPeg(Obj& o) {
  o.hit = true; o.hitT = 0;
  G.combo++; G.comboT = 1.6f;
  int c = G.combo < 50 ? G.combo : 50;
  G.score += 10 * c;
  int i = G.combo - 1; if (i > 19) i = 19;
  float semi = (float)(PENTA[i % 5] + 12 * (i / 5));
  float f = 523.25f * powf(2, semi / 12);
  sfx(f, f * 1.01f, 0.22f, 0.22f, W_SINE);
  sfx(f * 2, f * 2, 0.08f, 0.05f, W_TRI);
  burst(o.x, o.y, 6, 90, WHITE, 0.35f, 1.4f);
}

static void collide(float h) {
  // walls
  if (G.bx < BALL_R) { G.bx = BALL_R; if (G.vx < 0) { if (G.vx < -150 && G.wallSndT <= 0) { sfx(180, 120, 0.06f, 0.12f, W_SQUARE); G.wallSndT = 0.08f; } G.vx = -G.vx * 0.7f; } }
  if (G.bx > WORLD_W - BALL_R) { G.bx = WORLD_W - BALL_R; if (G.vx > 0) { if (G.vx > 150 && G.wallSndT <= 0) { sfx(180, 120, 0.06f, 0.12f, W_SQUARE); G.wallSndT = 0.08f; } G.vx = -G.vx * 0.7f; } }
  // shaped side walls: each polyline segment pushes the ball back toward the play area
  for (int s = 0; s < 2; s++) {
    auto& w = G.wall[s];
    for (size_t i = 0; i + 1 < w.size(); i++) {
      WP p0 = w[i], p1 = w[i + 1];
      if (p1.y < G.by - BALL_R - 2 || p0.y > G.by + BALL_R + 2) continue;
      float dx = p1.x - p0.x, dy = p1.y - p0.y, l = sqrtf(dx * dx + dy * dy);
      if (l < 1e-3f) continue;
      float nx = (s == 0 ? dy : -dy) / l, ny = (s == 0 ? -dx : dx) / l;  // points into the play area
      float t = ((G.bx - p0.x) * dx + (G.by - p0.y) * dy) / (l * l);
      if (t >= 0 && t <= 1) {
        float sd = (G.bx - p0.x) * nx + (G.by - p0.y) * ny;
        if (sd < BALL_R && sd > -40) { G.bx += (BALL_R - sd) * nx; G.by += (BALL_R - sd) * ny; wallBounce(nx, ny); }
      } else {
        WP c = t < 0 ? p0 : p1;
        float ex = G.bx - c.x, ey = G.by - c.y, d = sqrtf(ex * ex + ey * ey);
        if (d < BALL_R && d > 1e-4f && ex * nx + ey * ny > 0) {
          ex /= d; ey /= d; G.bx = c.x + ex * BALL_R; G.by = c.y + ey * BALL_R; wallBounce(ex, ey);
        }
      }
    }
    // never end up inside a wall
    float wx = wallX(s, G.by);
    if (s == 0 && G.bx < wx + 1) { G.bx = wx + BALL_R; if (G.vx < 0) G.vx = -G.vx * 0.5f; }
    if (s == 1 && G.bx > wx - 1) { G.bx = wx - BALL_R; if (G.vx > 0) G.vx = -G.vx * 0.5f; }
  }
  for (auto& o : G.objs) {
    if (o.dead) continue;
    if (o.k == O_SPIKE) {
      if (G.by + BALL_R - 2 > o.y && G.by - BALL_R + 2 < o.y + o.len &&
          (o.av < 0.5f ? G.bx - BALL_R < o.x + 6 : G.bx + BALL_R > o.x - 6)) G.spiked = true;
      continue;
    }
    float reach = (o.k == O_BAR || o.k == O_SPIN ? o.len : 0) + o.r + BALL_R + 2;
    if (fabsf(o.y - G.by) > reach || fabsf(o.x - G.bx) > reach) continue;
    float cx = o.x, cy = o.y, d;
    if (o.k == O_BAR || o.k == O_SPIN) { float ax, ay, bx, by; barEnds(o, ax, ay, bx, by); d = segDist(G.bx, G.by, ax, ay, bx, by, cx, cy); }
    else d = hypotf(G.bx - o.x, G.by - o.y);
    float rr = BALL_R + o.r;
    if (d >= rr) continue;
    float nx, ny;
    if (d > 1e-4f) { nx = (G.bx - cx) / d; ny = (G.by - cy) / d; } else { nx = 0; ny = -1; }
    G.bx = cx + nx * rr; G.by = cy + ny * rr;
    // surface velocity (spinners)
    float sx = 0, sy = 0;
    if (o.k == O_SPIN) { sx = -o.av * (cy - o.y); sy = o.av * (cx - o.x); }
    float rvx = G.vx - sx, rvy = G.vy - sy, vn = rvx * nx + rvy * ny;
    if (vn < 0) {
      float e = o.k == O_PEG ? 0.7f : (o.k == O_BUMP ? 1.0f : 0.5f);
      rvx -= (1 + e) * vn * nx; rvy -= (1 + e) * vn * ny;
      // a touch of friction along the surface
      float tn = rvx * nx + rvy * ny;
      rvx = (rvx - tn * nx) * 0.98f + tn * nx; rvy = (rvy - tn * ny) * 0.98f + tn * ny;
      G.vx = rvx + sx; G.vy = rvy + sy;
      if (o.k == O_BUMP) {
        float out = G.vx * nx + G.vy * ny;
        if (out < 420) { G.vx += nx * (420 - out); G.vy += ny * (420 - out); }
        o.flash = 1;
        sfx(160, 420, 0.18f, 0.25f, W_SINE);
        burst(cx + nx * o.r, cy + ny * o.r, 8, 120, WHITE, 0.3f);
        G.score += 5;
      } else if (o.k == O_PEG) {
        if (!o.hit) hitPeg(o);
      } else if (-vn > 90 && G.barSndT <= 0) {
        o.flash = 1; G.barSndT = 0.07f;
        sfx(o.k == O_SPIN ? 330.f : 220.f, 150, 0.07f, 0.12f, W_SQUARE);
      }
    } else {
      G.vx = rvx + sx; G.vy = rvy + sy;
    }
  }
  (void)h;
}

static void dash() {
  G.vx = G.aimX * DASH_SPEED; G.vy = G.aimY * DASH_SPEED;
  G.dashT = 0.14f; G.cd = DASH_CD; G.aiming = false; G.ts = 1; G.dashedOnce = true;
  sfx(1800, 300, 0.22f, 0.35f, W_NOISE);
  sfx(220, 660, 0.12f, 0.12f, W_TRI);
  for (int i = 0; i < 14; i++) {
    float a = atan2f(-G.aimY, -G.aimX) + frand(-0.5f, 0.5f), s = frand(60, 220);
    G.parts.push_back({G.bx, G.by, cosf(a) * s, sinf(a) * s, frand(0.2f, 0.45f), 0.45f, frand(1, 2.2f), YELLOW});
  }
}

static void die(const char* why) {
  G.state = 1; G.deadT = 0; G.aiming = false; G.ts = 1; G.deathMsg = why;
  int depth = (int)(G.by / PX_PER_M);
  if (G.score > G.best) G.best = G.score;
  if (depth > G.bestDepth) G.bestDepth = depth;
  burst(G.bx, G.by, 40, 260, YELLOW, 0.9f, 2.2f);
  sfx(320, 50, 0.9f, 0.35f, W_SQUARE);
  sfx(2000, 100, 0.6f, 0.25f, W_NOISE);
}

static void updateParts(float dt) {
  for (auto& p : G.parts) { p.x += p.vx * dt; p.y += p.vy * dt; p.vy += 300 * dt; p.vx *= 1 - 2 * dt; p.life -= dt; }
  size_t w = 0;
  for (size_t i = 0; i < G.parts.size(); i++) if (G.parts[i].life > 0) G.parts[w++] = G.parts[i];
  G.parts.resize(w);
}

// mx,my: mouse in virtual 640x360 coordinates
static void update(float rdt, bool down, float mx, float my) {
  G.rt += rdt;
  bool pressed = down && !G.prevDown;
  G.prevDown = down;
  if (G.state == 1) {
    G.deadT += rdt;
    updateParts(rdt);
    for (auto& o : G.objs) if (o.k == O_SPIN) o.ang += o.av * rdt;
    if (pressed && G.deadT > 0.6f) reset();
    return;
  }

  if (G.cd > 0) { G.cd -= rdt; if (G.cd <= 0) { G.cd = 0; G.readyPulse = 1; sfx(1400, 1500, 0.05f, 0.06f, W_SINE); } }
  G.readyPulse = fmaxf(0, G.readyPulse - rdt * 4);

  float ax = mx - VW * 0.5f, ay = my - CAM_Y, al = sqrtf(ax * ax + ay * ay);
  if (al > 3) { G.aimX = ax / al; G.aimY = ay / al; }
  if (!down) G.needRelease = false;
  if (!G.aiming && down && G.cd <= 0 && !G.needRelease) { G.aiming = true; sfx(300, 140, 0.3f, 0.12f, W_SINE); }
  if (G.aiming && !down) dash();
  float target = G.aiming ? SLOW : 1.0f;
  G.ts += (target - G.ts) * fminf(1, rdt * 30);
  if (fabsf(G.ts - target) < 0.005f) G.ts = target;

  float dt = rdt * G.ts;
  G.gt += dt;
  G.wallSndT -= rdt; G.barSndT -= rdt;

  // ball
  float sp = sqrtf(G.vx * G.vx + G.vy * G.vy);
  int steps = (int)ceilf(sp * dt / 2.5f); if (steps < 1) steps = 1; if (steps > 16) steps = 16;
  float h = dt / steps;
  for (int s = 0; s < steps; s++) {
    if (G.dashT > 0) G.dashT -= h; else G.vy += GRAV * h;
    float v = sqrtf(G.vx * G.vx + G.vy * G.vy);
    if (v > MAX_SPEED) { G.vx *= MAX_SPEED / v; G.vy *= MAX_SPEED / v; }
    G.bx += G.vx * h; G.by += G.vy * h;
    for (auto& o : G.objs) if (o.k == O_SPIN) o.ang += o.av * h;
    collide(h);
  }

  // trail
  if (G.trN < 40) G.trN++;
  for (int i = G.trN - 1; i > 0; i--) { G.trail[i][0] = G.trail[i - 1][0]; G.trail[i][1] = G.trail[i - 1][1]; }
  G.trail[0][0] = G.bx; G.trail[0][1] = G.by;

  // pegs that were hit pop shortly after
  for (auto& o : G.objs) {
    o.flash = fmaxf(0, o.flash - dt * 5);
    if (o.k == O_PEG && o.hit && !o.dead) {
      o.hitT += dt;
      if (o.hitT > 0.35f) { o.dead = true; burst(o.x, o.y, 5, 60, WHITE, 0.3f, 1.2f); }
    }
  }
  if (G.combo > 0) { G.comboT -= dt; if (G.comboT <= 0) G.combo = 0; }

  // the chasing ceiling
  float gap = G.by - G.doomY;
  float spd = 75 + fminf(G.gt, 400.0f) * 0.6f;
  if (gap > 430) spd += (gap - 430) * 2.2f;
  G.doomY += spd * dt;
  if (G.by - BALL_R < G.doomY) { die("CAUGHT"); return; }
  if (G.spiked) { die("SPIKED"); return; }

  updateParts(dt);

  while (G.genY < G.by + 700) genChunk();
  for (int s = 0; s < 2; s++) {
    auto& wl = G.wall[s];
    size_t drop = 0;
    while (drop + 2 < wl.size() && wl[drop + 1].y < G.by - 800) drop++;
    if (drop) wl.erase(wl.begin(), wl.begin() + drop);
  }
  size_t w = 0;
  for (size_t i = 0; i < G.objs.size(); i++) {
    Obj& o = G.objs[i];
    if (o.dead || o.y < G.by - 700) continue;
    G.objs[w++] = o;
  }
  G.objs.resize(w);
}

// ---------------------------------------------------------------- drawing
static void drawWorld() {
  // camera snapped to whole pixels so the 1-bit art never shimmers
  float cx = floorf(G.bx - VW * 0.5f), cy = floorf(G.by - CAM_Y);
  // brick walls, filled row by row so slopes come out as clean pixel staircases with a 2 px edge
  float lw = -cx, rw = WORLD_W - cx;
  float prevL = 0, prevR = 0;
  for (int sy = -1; sy < (int)VH; sy++) {
    float wy = cy + sy + 0.5f;
    float L = floorf(wallX(0, wy) - cx + 0.5f), Rr = floorf(wallX(1, wy) - cx + 0.5f);
    if (sy >= 0) {
      int by = (((int)(cy + sy)) % 16 + 16) % 16;
      const char* row = SPR_BRICK[by];
      for (int side = 0; side < 2; side++) {
        float x0 = side ? Rr + 3 : 0, x1 = side ? VW : L - 3;
        if (x1 <= x0) continue;
        int wx0 = (int)floorf(x0 + cx), wx1 = (int)ceilf(x1 + cx);
        for (int t = (int)floorf(wx0 / 16.0f) * 16; t < wx1; t += 16) {
          int c = 0;
          while (c < 16) {
            if (row[c] != '#') { c++; continue; }
            int e = c; while (e < 16 && row[e] == '#') e++;
            float a = fmaxf(t + c - cx, x0), b = fminf(t + e - cx, x1);
            if (b > a) rect(a, (float)sy, b - a, 1, WHITE);
            c = e;
          }
        }
      }
      float l0 = fminf(prevL, L), l1 = fmaxf(prevL, L);
      rect(l0 - 2, (float)sy, l1 - l0 + 2, 1, WHITE);
      float r0 = fminf(prevR, Rr), r1 = fmaxf(prevR, Rr);
      rect(r0, (float)sy, r1 - r0 + 2, 1, WHITE);
    }
    prevL = L; prevR = Rr;
  }
  // depth markers every 25 m
  float step = 25 * PX_PER_M;
  for (float y = floorf(cy / step) * step; y < cy + VH + step; y += step) {
    if (y <= 0) continue;
    float sy = y - cy, lx = floorf(wallX(0, y) - cx);
    char b[16]; snprintf(b, sizeof b, "%dM", (int)(y / PX_PER_M));
    for (float x = lx + 3; x < lx + 13; x += 2) rect(x, sy, 1, 1, WHITE);
    text(lx + 15, sy - 2, b, 1, WHITE);
  }

  for (auto& o : G.objs) {
    float sx = floorf(o.x - cx + 0.5f), sy = floorf(o.y - cy + 0.5f);
    float reach = o.len + o.r + 16;
    if (sx < -reach || sx > VW + reach || sy < -reach || sy > VH + reach) continue;
    switch (o.k) {
      case O_PEG:
        if (!o.hit) sprC(SPR_PEG, sx, sy);
        else if (o.hitT < 0.25f) sprC(SPR_PEG_HIT, sx, sy);
        else sprC(SPR_POP, sx, sy);
        break;
      case O_BUMP:
        disc(sx, sy, 8, Col{0, 0, 0, 1});  // cut out of the brick when it sits on a wall
        sprC(o.flash > 0.3f ? SPR_BUMPER_HIT : SPR_BUMPER, sx, sy);
        break;
      case O_SPIKE:
        for (float y = 0; y < o.len; y += 16) {
          if (o.av < 0.5f) spr(SPR_SPIKE, sx, sy + y);
          else spr(SPR_SPIKE, sx - 16, sy + y, WHITE, 1, true);
        }
        break;
      case O_BAR:
      case O_SPIN: {
        float ax, ay, bx, by; barEnds(o, ax, ay, bx, by);
        capsule(ax - cx, ay - cy, bx - cx, by - cy, o.r, WHITE);
        if (o.flash < 0.3f) capsule(ax - cx, ay - cy, bx - cx, by - cy, o.r - 1.6f, Col{0, 0, 0, 1});
        if (o.k == O_SPIN) sprC(SPR_HUB, sx, sy);
      } break;
    }
  }

  // ceiling of teeth
  float dsy = floorf(G.doomY - cy);
  if (dsy > -2) {
    float top = dsy - 9;
    if (top > 0) rect(0, 0, VW, top, withA(WHITE, 0.5f));
    for (float tx = lw + floorf(-lw / 16) * 16; tx < VW; tx += 16) spr(SPR_TEETH, tx, top);
  } else {
    float a = clampf(1 - (-dsy) / 260.0f, 0, 1);
    if (a > 0 && fmodf(G.rt, 0.3f) < 0.18f) spr(SPR_WARN, VW * 0.5f - 8, 2, WHITE, 0.4f + 0.6f * a);
  }

  // particles: whole-pixel squares
  for (auto& p : G.parts) {
    float k = clampf(p.life / p.max, 0, 1);
    float s = p.size >= 1.8f ? 2.0f : 1.0f;
    rect(floorf(p.x - cx), floorf(p.y - cy), s, s, withA(p.c, 0.3f + 0.7f * k));
  }

  if (G.state == 1) return;
  float bsx = floorf(G.bx - cx + 0.5f), bsy = floorf(G.by - cy + 0.5f);
  // trail
  for (int i = 1; i < G.trN; i++) {
    float k = 1 - (float)i / G.trN;
    line(G.trail[i - 1][0] - cx, G.trail[i - 1][1] - cy, G.trail[i][0] - cx, G.trail[i][1] - cy, BALL_R * 1.6f * k, withA(YELLOW, 0.5f * k));
  }
  // cooldown arc / ready pulse
  if (G.cd > 0) {
    float k = 1 - G.cd / DASH_CD;
    arc(bsx, bsy, 11, 1.2f, -PI / 2, -PI / 2 + k * 2 * PI, WHITE);
  }
  if (G.readyPulse > 0) ring(bsx, bsy, 10 + (1 - G.readyPulse) * 12, 1.2f, withA(YELLOW, 0.3f + 0.7f * G.readyPulse));

  if (G.aiming) {
    // predicted dash path
    float px = G.bx, py = G.by, pvx = G.aimX * DASH_SPEED, pvy = G.aimY * DASH_SPEED, t = 0, dT = 0.14f;
    for (int i = 0; i < 26; i++) {
      for (int s = 0; s < 4; s++) {
        float hh = 0.008f;
        if (dT > 0) dT -= hh; else pvy += GRAV * hh;
        px += pvx * hh; py += pvy * hh; t += hh;
        float wl = wallX(0, py) + BALL_R, wr = wallX(1, py) - BALL_R;
        if (px < wl) { px = wl; pvx = fabsf(pvx) * 0.5f; }
        if (px > wr) { px = wr; pvx = -fabsf(pvx) * 0.5f; }
      }
      if (i >= 2 && (i & 1) == 0) rect(floorf(px - cx), floorf(py - cy), 2, 2, WHITE);
    }
    ring(bsx, bsy, 18, 1, withA(YELLOW, 0.5f));
    float dx = G.aimX, dy = G.aimY, nx = -dy, ny = dx;
    line(bsx + dx * 10, bsy + dy * 10, bsx + dx * 34, bsy + dy * 34, 2.5f, YELLOW);
    tri(bsx + dx * 46, bsy + dy * 46, bsx + dx * 33 + nx * 7, bsy + dy * 33 + ny * 7, bsx + dx * 33 - nx * 7, bsy + dy * 33 - ny * 7, YELLOW);
  }
  sprC(SPR_PLAYER, bsx, bsy);
  // eyes look where you're aiming, or where you're going
  float ex = G.aimX, ey = G.aimY;
  if (!G.aiming) { float v = sqrtf(G.vx * G.vx + G.vy * G.vy); ex = v > 20 ? G.vx / v : 0; ey = v > 20 ? G.vy / v : 0; }
  float ox = roundf(ex * 1.4f), oy = roundf(ey * 1.4f);
  Col k = {0, 0, 0, 1};
  rect(bsx - 8 + 5 + ox, bsy - 8 + 6 + oy, 1, 2, k);
  rect(bsx - 8 + 10 + ox, bsy - 8 + 6 + oy, 1, 2, k);
}

static void drawHud() {
  char b[64];
  int depth = (int)(fmaxf(0, G.by) / PX_PER_M);
  snprintf(b, sizeof b, "DEPTH %dM", depth); text(8, 8, b, 2, WHITE);
  snprintf(b, sizeof b, "SCORE %d", G.score); text(VW - 8 - textW(b, 2), 8, b, 2, WHITE);
  if (G.combo > 1 && G.state == 0) {
    snprintf(b, sizeof b, "X%d", G.combo);
    float sc = G.combo >= 10 ? 3.0f : 2.0f;
    text(VW - 8 - textW(b, sc), 22, b, sc, withA(WHITE, clampf(G.comboT * 2, 0, 1)));
  }
  if (G.state == 0) {
    if (G.rt < 3.5f) {
      float a = clampf(3.5f - G.rt, 0, 1);
      textC(VW * 0.5f, 54, "ZEGGLE", 7, withA(WHITE, a));
    }
    if (!G.dashedOnce) {
      float a = 0.55f + 0.45f * sinf(G.rt * 4);
      textC(VW * 0.5f, VH - 34, "HOLD CLICK TO AIM - RELEASE TO DASH", 2, withA(WHITE, a));
      textC(VW * 0.5f, VH - 18, "DONT LET THE TEETH CATCH YOU", 1, withA(WHITE, a * 0.7f));
    }
  } else {
    float a = clampf(G.deadT * 3, 0, 1);
    rect(0, VH * 0.5f - 70, VW, 140, withA(Col{0, 0, 0, 1}, 0.85f * a));
    textC(VW * 0.5f, VH * 0.5f - 56, G.deathMsg, 6, withA(WHITE, a));
    snprintf(b, sizeof b, "DEPTH %dM   SCORE %d", depth, G.score);
    textC(VW * 0.5f, VH * 0.5f - 18, b, 2, withA(WHITE, a));
    snprintf(b, sizeof b, "BEST DEPTH %dM   BEST SCORE %d", G.bestDepth, G.best);
    textC(VW * 0.5f, VH * 0.5f + 2, b, 1, withA(YELLOW, a));
    if (G.deadT > 0.6f) textC(VW * 0.5f, VH * 0.5f + 34, "CLICK TO DROP AGAIN", 2, withA(WHITE, a * (0.6f + 0.4f * sinf(G.rt * 5))));
  }
}

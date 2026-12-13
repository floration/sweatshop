// The track generator. A "turtle" (position, yaw, pitch, roll, estimated speed) lays samples 1 m apart, one piece at a
// time: camelback hills sized so the crest gives airtime at the natural speed, banked turns that bank for the speed
// you'll actually be doing, flat turns that don't (brake!), helices, teardrop loops sized for your speed, heartline
// corkscrews, chain-lift drops, launched top hats, gap jumps with the landing ramp placed on the ballistic arc, and
// forks where two branches are generated and you pick one. Every sample stores the heartline curvature and the speed
// above which you'd derail, so the HUD can warn you.
#pragma once
#include "world.h"
#include "mesh.h"
#include "vk.h"

static const float DS = 1.0f;          // sample spacing (m)
static const float EJECT = 1.6f;       // negative g that throws you out
static const float LATG = 2.1f;        // sideways g that derails you (more if you lean into it)
static const float LEANG = 0.9f;
static const float HARDLAND = 15.0f;   // m/s into the rails on landing
static const float BOOST_TOP = 46.0f;  // booster target speed
static const float CHAIN_V = 7.0f;
static const float LAND_BELOW = 1.2f;  // how far under the landing rails the wheels may be and still catch them

enum { F_CHAIN = 1, F_BOOST = 2, F_LAUNCH = 4, F_LANDING = 8, F_WARN = 16, F_APPROACH = 32, F_STATION = 64 };
enum { K_NONE, K_HILL, K_TURN, K_FLAT, K_HELIX, K_LOOP, K_ROLL, K_JUMP, K_DROP, K_TOPHAT, K_DIVE, K_SBEND };
static const char* KNAME[] = {"STRAIGHT", "HILL", "TURN", "FLAT TURN", "HELIX", "LOOP", "CORKSCREW", "JUMP", "DROP", "TOP HAT", "DIVE", "S-BEND"};

struct TP {
  V3 p, f, u;
  V3 k;          // heartline curvature (1/m, pointing toward the centre)
  float vmax;    // derail speed (m/s)
  float vest;    // natural speed estimate at generation
  float ja, jb;  // jump window (approach + launch samples)
  uint32_t piece;
  uint16_t flags;
  uint8_t kind, biome;
};
struct Turtle { V3 p; float yaw, pitch, roll, v; };
struct Coin { V3 p; bool taken; };

struct GenState {
  Rng rng;
  uint32_t piece = 0;
  int sinceFork = 0, sinceStunt = 0;
  float homeYaw = 0, cruise = 14;
  int coinStreak = 0;
  float coinUp = 1.5f;
};
static GenState g_gen;
static std::vector<TP> g_main;
static std::vector<TP> g_br[2];
static Turtle g_brT[2];
static bool g_forkPending = false;
static char g_brLabel[2][48];
static Turtle g_turtle;
static std::vector<Coin> g_coins;
static std::vector<TP>* g_out = &g_main;
static int g_finalMain = 0;
static int g_mainBuilt = 0;

static inline float wrapPi(float a) { return remainderf(a, TAU); }
static inline V3 headV(float yaw) { return {sinf(yaw), 0, cosf(yaw)}; }
static void tframe(const Turtle& T, V3& F, V3& U) {
  V3 H = headV(T.yaw);
  F = H * cosf(T.pitch) + UPV * sinf(T.pitch);
  V3 R0 = norm(cross(F, UPV));
  V3 U0 = cross(R0, F);
  U = U0 * cosf(T.roll) + R0 * sinf(T.roll);
}
static float hAbove(V3 p) { float t = terrainRaw(p.x, p.z); return p.y - (t > WATER_Y ? t : WATER_Y); }
static float groundAhead(const Turtle& T, float d) {
  V3 a = T.p + headV(T.yaw) * d;
  float t = terrainRaw(a.x, a.z);
  return t > WATER_Y ? t : WATER_Y;
}

// append a sample at T.p with frame F/U; updates the speed estimate from the height change
static void put(Turtle& T, V3 F, V3 U, uint16_t fl, uint8_t kind) {
  std::vector<TP>& o = *g_out;
  if (!o.empty()) {
    float dy = T.p.y - o.back().p.y;
    float v2 = T.v * T.v - 2 * G * dy - 2 * (0.08f + 0.00032f * T.v * T.v) * DS;
    if ((fl & F_BOOST) && T.v < BOOST_TOP) { v2 += 2 * 14 * DS; if (v2 > BOOST_TOP * BOOST_TOP) v2 = BOOST_TOP * BOOST_TOP; }
    T.v = sqrtf(v2 > 1 ? v2 : 1);
    if ((fl & F_CHAIN) && T.v < CHAIN_V) T.v = CHAIN_V;
  }
  TP s = {};
  s.p = T.p; s.f = F; s.u = U; s.flags = fl; s.kind = kind; s.piece = g_gen.piece; s.vmax = 99; s.vest = T.v;
  s.biome = (uint8_t)biomeAt(T.p.x, T.p.z);
  o.push_back(s);
  if (o.size() % 2 == 0) hashInsert(T.p);
  if (g_gen.coinStreak > 0 && o.size() % 5 == 0) {
    g_coins.push_back({T.p + U * g_gen.coinUp, false});
    g_gen.coinStreak--;
  }
}
static void stepT(Turtle& T, uint16_t fl, uint8_t kind) {
  V3 F, U; tframe(T, F, U);
  T.p += F * DS;
  put(T, F, U, fl, kind);
}
// n samples: yaw changes by dyaw (eased), pitch eases to pitchTo, the track banks for the speed (scaled by bankF)
static void run(Turtle& T, int n, float dyaw, float pitchTo, float bankF, uint16_t fl, uint8_t kind) {
  if (n < 1) n = 1;
  float p0 = T.pitch;
  for (int k = 1; k <= n; k++) {
    float t = (float)k / n, tp = (float)(k - 1) / n;
    float ys = dyaw * (smooth01(t) - smooth01(tp));
    T.yaw += ys;
    T.pitch = lerpf(p0, pitchTo, smooth01(t));
    // bank for the curvature a few metres ahead so the roll is in place when the turn bites
    float ta = clampf((float)(k + 9) / n, 0, 1), tb = clampf((float)(k + 8) / n, 0, 1);
    float ysA = dyaw * (smooth01(ta) - smooth01(tb));
    float kh = ysA / (DS * fmaxf(cosf(T.pitch), 0.3f));
    float target = -atanf(T.v * T.v * kh / G) * bankF;
    target = clampf(target, -1.25f, 1.25f);
    T.roll += clampf(target - T.roll, -0.075f, 0.075f);
    stepT(T, fl, kind);
  }
}
static void level(Turtle& T, int n, uint16_t fl = 0, uint8_t kind = K_NONE) {
  int need = (int)(fabsf(T.roll) / 0.075f) + 4;
  run(T, n > need ? n : need, 0, 0, 1, fl, kind);
  T.roll = 0; T.pitch = 0;
}
static float aimPitch(const Turtle& T, float dist) {
  float g = fmaxf(groundAhead(T, dist), groundAhead(T, dist * 0.5f));
  float want = g + g_gen.cruise;
  return clampf(atan2f(want - T.p.y, dist) * 1.1f, -0.3f, 0.3f);
}
static float turnDir(const Turtle& T) {
  float d = wrapPi(T.yaw - g_gen.homeYaw);
  if (d > 0.9f) return -1;
  if (d < -0.9f) return 1;
  return g_gen.rng.chance(0.5f) ? 1.0f : -1.0f;
}

// ---- pieces ----
static void pStraight(Turtle& T, int n) { run(T, n, 0, aimPitch(T, (float)n), 1, 0, K_NONE); }

static void pHill(Turtle& T) {
  Rng& r = g_gen.rng;
  float a = r.r(0.3f, 0.62f), crest = r.r(-0.5f, 0.15f);
  float L = 80;
  for (int it = 0; it < 6; it++) {
    float h = L * sinf(a) * 0.26f;
    float vc2 = T.v * T.v - 2 * G * h - 0.4f * L;
    if (vc2 < 90) { a *= 0.8f; L *= 0.9f; continue; }
    float kneed = (1 - crest) * G / vc2;
    L = clampf(6 * a / kneed, 30, 240);
  }
  int q = (int)(L * 0.25f);
  run(T, q, 0, a, 1, 0, K_HILL);
  if (r.chance(0.45f)) { g_gen.coinStreak = 4; g_gen.coinUp = 1.6f; }
  run(T, q * 2, 0, -a, 1, 0, K_HILL);
  g_gen.coinStreak = 0;
  run(T, q, 0, 0, 1, 0, K_HILL);
}
static void pTurn(Turtle& T, float scale = 1, float forceDir = 0) {
  Rng& r = g_gen.rng;
  float dir = forceDir != 0 ? forceDir : turnDir(T);
  float ang = r.r(0.9f, 2.4f) * scale;
  float R = fmaxf(r.r(28, 70), T.v * T.v * 1.2f / (3.5f * G));
  int n = (int)(ang * R * 1.3f);
  run(T, n, ang * dir, aimPitch(T, (float)n * 0.6f), 1, 0, K_TURN);
}
static void pFlat(Turtle& T) {
  Rng& r = g_gen.rng;
  float dir = turnDir(T);
  float ang = r.r(1.2f, 2.0f), R = r.r(17, 27);
  level(T, 12);
  run(T, (int)(ang * R * 1.5f), ang * dir, 0, 0.18f, F_WARN, K_FLAT);
}
static void pHelix(Turtle& T, bool down) {
  Rng& r = g_gen.rng;
  float dir = turnDir(T);
  float ang = r.r(TAU * 0.95f, TAU * 1.7f), R = fmaxf(r.r(24, 34), T.v * T.v * 1.2f / (3.8f * G));
  run(T, (int)(ang * R * 1.25f), ang * dir, down ? -0.13f : 0.05f, 1, 0, K_HELIX);
}
static bool pLoop(Turtle& T) {
  float rmax = (T.v * T.v - 110) / (4 * G * 1.2f);
  if (rmax < 8) return false;
  level(T, 20);
  float v = T.v;
  rmax = (v * v - 110) / (4 * G * 1.2f);
  float rr = clampf(rmax * 0.75f, 7.5f, 17);
  Rng& r = g_gen.rng;
  float off = (r.chance(0.5f) ? 1 : -1) * 4.0f;
  V3 H = headV(T.yaw), Rt = norm(cross(H, UPV));
  auto rad = [&](float th) { float s = sinf(th * 0.5f); return rr * (1.12f - 0.45f * s * s); };
  int n = 0;
  for (float th = 0; th < TAU; n++) th += DS / rad(th);
  float th = 0;
  for (int k = 1; k <= n; k++) {
    th = k == n ? TAU : fminf(TAU, th + DS / rad(th));
    V3 F = H * cosf(th) + UPV * sinf(th);
    V3 U = H * -sinf(th) + UPV * cosf(th);
    T.p += F * DS + Rt * (off / n);
    put(T, F, U, 0, K_LOOP);
  }
  T.pitch = 0; T.roll = 0;
  return true;
}
static void pRoll(Turtle& T) {
  Rng& r = g_gen.rng;
  level(T, 16);
  int n = (int)r.r(34, 50);
  float dir = r.chance(0.5f) ? 1.0f : -1.0f;
  const float HL = 1.2f;
  V3 H = headV(T.yaw), Rt = norm(cross(H, UPV));
  V3 base = T.p + UPV * HL;
  if (r.chance(0.5f)) { g_gen.coinStreak = 6; g_gen.coinUp = 1.4f; }
  for (int k = 1; k <= n; k++) {
    float ph = TAU * smooth01((float)k / n) * dir;
    V3 U = UPV * cosf(ph) + Rt * sinf(ph);
    T.p = base + H * (k * DS) - U * HL;
    put(T, H, U, 0, K_ROLL);
  }
  g_gen.coinStreak = 0;
  T.pitch = 0; T.roll = 0;
}
// hold a steep dive until low enough, then pull out at <= ~4.5 g
static void pullOut(Turtle& T, uint8_t kind) {
  float pch = T.pitch;
  for (int guard = 0; guard < 400; guard++) {
    float vb2 = T.v * T.v + 2 * G * 20;
    float kmax = 3.3f * G / vb2;
    float Lp = fabsf(pch) * 1.5f / kmax;
    float drop = Lp * 0.42f * sinf(fabsf(pch));
    if (T.p.y - groundAhead(T, Lp * 0.6f) < drop + 7) break;
    stepT(T, 0, kind);
  }
  float vb2 = T.v * T.v + 2 * G * 10;
  float Lp = fabsf(pch) * 1.5f / (3.3f * G / vb2);
  run(T, (int)clampf(Lp, 20, 160), 0, 0, 1, 0, kind);
}
static void pDrop(Turtle& T) {
  Rng& r = g_gen.rng;
  float hT = r.r(38, 75);
  level(T, 10, F_CHAIN, K_DROP);
  run(T, 18, 0, 0.55f, 1, F_CHAIN, K_DROP);
  for (int guard = 0; guard < 260 && hAbove(T.p) < hT; guard++) stepT(T, F_CHAIN, K_DROP);
  run(T, 10, 0, 0.0f, 1, F_CHAIN, K_DROP);
  float pd = -r.r(0.95f, 1.2f);
  float twist = r.chance(0.4f) ? (r.chance(0.5f) ? 1.0f : -1.0f) * r.r(0.6f, 1.3f) : 0;
  run(T, 16, 0, pd, 1, 0, K_DROP);
  if (twist != 0) run(T, 30, twist, pd, 0.6f, 0, K_DROP);
  pullOut(T, K_DROP);
}
static void pTopHat(Turtle& T) {
  Rng& r = g_gen.rng;
  level(T, 14);
  run(T, (int)r.r(60, 80), 0, 0, 1, F_BOOST, K_TOPHAT);
  float up = 1.38f;
  float L1 = up * 1.5f / (3.4f * G / (T.v * T.v));
  run(T, (int)clampf(L1, 30, 170), 0, up, 1, 0, K_TOPHAT);
  const float vc = 13.5f;
  float kc = 0.95f * G / (vc * vc);
  float Lc = 2 * up * 1.5f / kc;
  float gain = Lc * 0.25f * sinf(up);
  for (int guard = 0; guard < 300; guard++) {
    if (T.v * T.v - 2 * G * gain < vc * vc) break;
    stepT(T, 0, K_TOPHAT);
  }
  if (r.chance(0.6f)) { g_gen.coinStreak = 3; g_gen.coinUp = 1.6f; }
  run(T, (int)Lc / 2, 0, 0, 1, 0, K_TOPHAT);
  g_gen.coinStreak = 0;
  run(T, (int)Lc / 2, 0, -up, 1, 0, K_TOPHAT);
  pullOut(T, K_TOPHAT);
}
static void pDive(Turtle& T) {
  run(T, 30, 0, -0.55f, 1, 0, K_DIVE);
  pullOut(T, K_DIVE);
}

// flight sim shared by the generator (to find the jump window) and the game (same rules)
static bool landTest(const std::vector<TP>& a, int from, V3 p, V3 v, int& j, float& along, float& vperp) {
  int n = (int)a.size();
  for (int i = from; i < from + 140 && i < n; i++) {
    const TP& q = a[i];
    if (i > from && (q.flags & F_LANDING)) break;
    V3 d = p - q.p;
    float al = dot(d, q.f);
    if (al < -0.05f || al > DS * 1.05f) continue;
    float h = dot(d, q.u);
    float lat = dot(d, cross(q.f, q.u));
    if (fabsf(lat) < 2.4f && h < 0.45f && h > -LAND_BELOW) {
      j = i; along = al; vperp = -dot(v, q.u);
      return true;
    }
  }
  return false;
}
static int simJump(const std::vector<TP>& a, int iLaunch, float v) {  // 1 = clean, 0 = miss/hard
  V3 p = a[iLaunch].p, vel = a[iLaunch].f * v;
  float dt = 1 / 120.0f;
  float startY = p.y;
  for (int k = 0; k < 120 * 7; k++) {
    vel.y -= G * dt;
    p += vel * dt;
    int j; float al, vp;
    if (landTest(a, iLaunch + 1, p, vel, j, al, vp)) return (vp < HARDLAND && dot(vel, a[j].f) > 2) ? 1 : 0;
    if (p.y < startY - 80) return 0;
  }
  return 0;
}
static bool pJump(Turtle& T) {
  Rng& r = g_gen.rng;
  if (T.v < 19 || T.v > 44) return false;
  level(T, 22, F_APPROACH, K_JUMP);
  float a = r.r(0.22f, 0.4f);
  run(T, 14, 0, a, 1, F_APPROACH, K_JUMP);
  std::vector<TP>& o = *g_out;
  int iL = (int)o.size() - 1;
  o[iL].flags |= F_LAUNCH;
  bool needBoost = r.chance(0.3f);
  float vnat = T.v;
  float vd = vnat * (needBoost ? 1.13f : 0.97f);
  V3 P0 = T.p, H = headV(T.yaw);
  float drop = fmaxf(fminf(r.r(2, 10), P0.y - WATER_Y - 5), -2.0f);  // never land in the water
  float vx = vd * cosf(a), vy = vd * sinf(a);
  drop = fmaxf(drop, -vy * vy / (2 * G) * 0.5f);
  float t =(vy + sqrtf(vy * vy + 2 * G * drop)) / G;
  V3 Lp = P0 + H * (vx * t) - UPV * (drop + 0.6f);  // a touch under the arc so you come down onto it
  float lp = atan2f(vy - G * t, vx);
  V3 Ld = H * cosf(lp) + UPV * sinf(lp);
  for (float tt = 0.1f; tt < t; tt += 0.12f) {  // carve the ground under the arc
    V3 q = P0 + H * (vx * tt) + UPV * (vy * tt - 0.5f * G * tt * tt);
    hashInsert(q);
  }
  T.p = Lp - Ld * 8; T.pitch = lp; T.roll = 0; T.v = vd;
  V3 F, U; tframe(T, F, U);
  put(T, F, U, F_LANDING, K_JUMP);
  T.v = sqrtf(vd * vd + 2 * G * (P0.y - T.p.y)) * 0.97f;
  o.back().vest = T.v;
  run(T, 20, 0, lp, 1, 0, K_JUMP);
  run(T, 34, 0, 0, 1, 0, K_JUMP);
  // the window of launch speeds that land cleanly
  float vmin = vd, vmax = vd;
  if (simJump(o, iL, vd)) {
    while (vmin > vd * 0.5f && simJump(o, iL, vmin - 0.25f)) vmin -= 0.25f;
    while (vmax < vd * 1.8f && simJump(o, iL, vmax + 0.25f)) vmax += 0.25f;
  }
  for (int i = iL; i >= 0 && (o[i].flags & F_APPROACH); i--) { o[i].ja = vmin; o[i].jb = vmax; }
  // coins along the arc for a slightly hot launch
  float vc = (vd + vmax) * 0.5f;
  float cx = vc * cosf(a), cy = vc * sinf(a);
  float tc = (cy + sqrtf(fmaxf(cy * cy + 2 * G * drop, 0))) / G;
  for (int k = 1; k <= 5; k++) {
    float tt = tc * (0.15f + 0.14f * k);
    g_coins.push_back({P0 + H * (cx * tt) + UPV * (cy * tt - 0.5f * G * tt * tt + 1.4f), false});
  }
  return true;
}

static void genPiece(Turtle& T, int force) {
  Rng& r = g_gen.rng;
  g_gen.piece++;
  g_gen.homeYaw += r.r(-0.25f, 0.25f);
  if (r.chance(0.2f)) g_gen.cruise = r.r(8, 24);
  float ha = hAbove(T.p);
  int k = force;
  if (k < 0) {
    if (T.v < 13) k = r.chance(0.55f) ? K_DROP : K_TOPHAT;
    else if (ha > 55) k = r.chance(0.5f) ? K_DIVE : K_HELIX;
    else {
      float w[12] = {0.6f, 3.0f, 2.4f, 1.1f, 0.8f, T.v > 22 ? 1.3f : 0, T.v > 15 ? 1.0f : 0, (T.v > 20 && T.v < 44) ? 1.4f : 0,
                     0.35f, 0.25f, 0, 1.2f};
      if (g_gen.sinceStunt > 3) { w[K_LOOP] *= 2; w[K_ROLL] *= 2; w[K_JUMP] *= 2; }
      float tot = 0;
      for (float x : w) tot += x;
      float pick = r.f() * tot;
      k = 0;
      for (int i = 0; i < 12; i++) { pick -= w[i]; if (pick <= 0) { k = i; break; } }
    }
  }
  bool stunt = false;
  switch (k) {
    case K_NONE: pStraight(T, (int)r.r(25, 60)); break;
    case K_HILL: pHill(T); break;
    case K_TURN: pTurn(T); break;
    case K_FLAT: pFlat(T); break;
    case K_HELIX: pHelix(T, ha > 30); stunt = true; break;
    case K_LOOP: stunt = pLoop(T); if (!stunt) pHill(T); break;
    case K_ROLL: pRoll(T); stunt = true; break;
    case K_JUMP: stunt = pJump(T); if (!stunt) pHill(T); break;
    case K_DROP: pDrop(T); break;
    case K_TOPHAT: pTopHat(T); stunt = true; break;
    case K_DIVE: pDive(T); break;
    case K_SBEND: { float d = turnDir(T); pTurn(T, 0.6f, d); g_gen.piece++; pTurn(T, 0.6f, -d); } break;
    default: pHill(T);
  }
  g_gen.sinceStunt = stunt ? 0 : g_gen.sinceStunt + 1;
}

// heartline curvature + derail speed for samples whose neighbours exist
static float calcVmax(const TP& s, V3 k) {
  V3 R = cross(s.f, s.u);
  float kn = dot(k, s.u), kl = dot(k, R);
  float v2 = 99 * 99;
  if (kn < -1e-5f) v2 = fminf(v2, (G * s.u.y + EJECT * G) / -kn);
  if (kl > 1e-5f) v2 = fminf(v2, (LATG * G - G * R.y) / kl);
  else if (kl < -1e-5f) v2 = fminf(v2, (LATG * G + G * R.y) / -kl);
  return sqrtf(fmaxf(v2, 0));
}
static void finalize(std::vector<TP>& a, int from) {
  int n = (int)a.size();
  if (from < 1) from = 1;
  for (int i = from; i < n - 1; i++) {
    TP& s = a[i];
    if ((s.flags & (F_LAUNCH | F_LANDING)) || (a[i + 1].flags & F_LANDING)) { s.k = {0, 0, 0}; continue; }
    V3 h0 = a[i - 1].p + a[i - 1].u * 1.1f, h1 = s.p + s.u * 1.1f, h2 = a[i + 1].p + a[i + 1].u * 1.1f;
    V3 d0 = h1 - h0, d1 = h2 - h1;
    float l0 = len(d0), l1 = len(d1);
    if (l0 < 1e-4f || l1 < 1e-4f) { s.k = {0, 0, 0}; continue; }
    s.k = (d1 * (1 / l1) - d0 * (1 / l0)) * (2 / (l0 + l1));
  }
  for (int i = from > 2 ? from - 1 : 1; i < n - 2; i++) {
    V3 k = (a[i - 1].k + a[i].k + a[i + 1].k) * (1.0f / 3);
    a[i].vmax = calcVmax(a[i], k);
  }
}

// ---- forks ----
static void makeFork() {
  Rng& r = g_gen.rng;
  int risky = r.i(2);
  for (int b = 0; b < 2; b++) {
    g_br[b].clear();
    g_br[b].push_back(g_main.back());
    g_out = &g_br[b];
    Turtle T = g_turtle;
    g_gen.piece++;
    size_t c0 = g_coins.size();
    run(T, 46, (b == 0 ? 1.0f : -1.0f) * r.r(0.55f, 0.85f), aimPitch(T, 40), 1, 0, K_TURN);
    char lab[48] = "";
    if (b == risky) {
      g_gen.piece++;
      g_gen.coinStreak = 10; g_gen.coinUp = 1.5f;
      int f = (T.v > 21 && T.v < 44) ? K_JUMP : T.v > 23 ? K_LOOP : K_ROLL;
      genPiece(T, f);
      g_gen.coinStreak = 0;
      snprintf(lab, sizeof lab, "%s", KNAME[f]);
    } else {
      g_gen.coinStreak = 3; g_gen.coinUp = 1.5f;
      genPiece(T, K_HILL);
      g_gen.coinStreak = 0;
      snprintf(lab, sizeof lab, "EASY");
    }
    while (g_br[b].size() < 430) {
      int before = (int)g_br[b].size();
      genPiece(T, -1);
      if ((int)g_br[b].size() == before) break;
    }
    int nc = (int)(g_coins.size() - c0);
    snprintf(g_brLabel[b], sizeof g_brLabel[b], "%s  %d COINS", lab, nc);
    finalize(g_br[b], 1);
    g_brT[b] = T;
  }
  g_out = &g_main;
  g_forkPending = true;
}

static void genReset(uint32_t seed) {
  g_main.clear(); g_br[0].clear(); g_br[1].clear(); g_coins.clear();
  g_forkPending = false; g_finalMain = 0;
  g_gen = GenState();
  g_gen.rng.s = seed * 2654435761u + 12345; if (!g_gen.rng.s) g_gen.rng.s = 1;
  g_gen.homeYaw = g_gen.rng.r(0, TAU);
  g_out = &g_main;
  float gy = terrainRaw(0, 0);
  Turtle T = {{0, fmaxf(gy, WATER_Y) + 7, 0}, g_gen.homeYaw, 0, 0, 3};
  V3 F, U; tframe(T, F, U);
  put(T, F, U, F_STATION, K_NONE);
  for (int i = 0; i < 40; i++) stepT(T, F_STATION, K_NONE);
  g_gen.piece++;
  pDrop(T);
  g_turtle = T;
}
static void genMore(size_t upTo) {
  g_out = &g_main;
  while (!g_forkPending && g_main.size() < upTo) {
    if (g_gen.sinceFork > 8 && g_gen.rng.chance(0.35f)) { g_gen.sinceFork = 0; makeFork(); break; }
    genPiece(g_turtle, -1);
    g_gen.sinceFork++;
  }
  finalize(g_main, g_finalMain > 3 ? g_finalMain - 3 : 1);
  g_finalMain = (int)g_main.size();
}
static void commitFork(int b) {
  if (!g_forkPending) return;
  int at = (int)g_main.size();
  for (size_t i = 1; i < g_br[b].size(); i++) g_main.push_back(g_br[b][i]);
  g_turtle = g_brT[b];
  g_forkPending = false;
  g_br[0].clear(); g_br[1].clear();
  finalize(g_main, at - 3);
  g_finalMain = (int)g_main.size();
  g_mainBuilt = (int)g_main.size() - 1;  // the branch was meshed when the fork was made
}

// sample access along the committed track, continuing into the chosen branch while a fork is pending
static int g_forkChoice = 0;
static const TP& S(int i) {
  if (i < 0) i = 0;
  int n = (int)g_main.size();
  if (i < n) return g_main[i];
  if (g_forkPending) {
    const std::vector<TP>& b = g_br[g_forkChoice];
    int j = i - n + 1;
    return b[j < (int)b.size() ? j : (int)b.size() - 1];
  }
  return g_main.back();
}
static int trackLen() { return (int)g_main.size() + (g_forkPending ? (int)g_br[g_forkChoice].size() - 1 : 0); }

// ---- track meshes ----
struct TrackMesh { GpuMesh gm; V3 c; };
static std::vector<TrackMesh> g_tmesh;

static void buildTrack(const std::vector<TP>& a, int from, int to) {
  static Mesh o;
  o.clear();
  V3 cen = {0, 0, 0};
  int cnt = 0;
  for (int i = from; i < to && i + 1 < (int)a.size(); i++) {
    const TP& s0 = a[i];
    const TP& s1 = a[i + 1];
    if (s0.flags & F_LAUNCH) continue;
    const Biome& B = g_bio[s0.biome];
    V3 R0 = cross(s0.f, s0.u), R1 = cross(s1.f, s1.u);
    cen += s0.p; cnt++;
    bool glow = B.glowTrack;
    V3 rc = B.rail;
    if ((s0.flags & F_WARN) && ((i / 3) & 1)) rc = v3(1, 1, 1);
    if (s0.flags & F_WARN && !((i / 3) & 1)) rc = hexc(0xe8202a);
    uint32_t railC = rgba(rc), spineC = rgba(B.spine), supC = rgba(B.support);
    for (int sd = -1; sd <= 1; sd += 2) {
      V3 c0 = s0.p + R0 * (0.62f * sd) + s0.u * 0.1f, c1 = s1.p + R1 * (0.62f * sd) + s1.u * 0.1f;
      tubeSeg(o, c0, R0, s0.u, c1, R1, s1.u, 0.1f, 6, railC, railC, glow);
    }
    tubeSeg(o, s0.p - s0.u * 0.45f, R0, s0.u, s1.p - s1.u * 0.45f, R1, s1.u, 0.24f, 5, spineC, spineC, false);
    if ((i & 1) == 0) {
      uint32_t tc = spineC;
      bool tglow = false;
      if (s0.flags & F_APPROACH) tc = rgba(((i / 2) & 1) ? hexc(0xffd21a) : hexc(0x202020));
      if (s0.flags & F_BOOST) { tc = rgba(hexc(0x3dff8a)); tglow = true; }
      if (s0.flags & F_STATION) tc = rgba(hexc(0x8a6a4a));
      box(o, s0.p - s0.u * 0.08f, R0 * 0.7f, s0.u * 0.06f, s0.f * 0.13f, tc, tglow);
      box(o, s0.p - s0.u * 0.28f, R0 * 0.07f, s0.u * 0.17f, s0.f * 0.09f, spineC);
      if (s0.flags & F_CHAIN) box(o, s0.p, R0 * 0.12f, s0.u * 0.04f, s0.f * 0.5f, rgba(hexc(0x303030)));
      if (s0.flags & F_BOOST) {
        box(o, s0.p + s0.u * 0.08f, R0 * 0.04f, s0.u * 0.12f, s0.f * 0.35f, rgba(hexc(0x7dffb0)), true);
      }
    }
    // supports
    if (i % 9 == 0 && s0.u.y > 0.5f && !(s0.flags & F_LANDING)) {
      V3 base = s0.p - s0.u * 0.6f;
      float gy = groundH(base.x, base.z);
      if (gy < WATER_Y - 2) gy = WATER_Y - 2;
      float h = base.y - gy;
      if (h > 0.7f) {
        V3 Rf = norm(v3(R0.x, 0, R0.z));
        if (h < 16) {
          beam(o, base, v3(base.x, gy - 0.5f, base.z), 0.2f, 0.2f, s0.f, supC);
        } else {
          float spread = h * 0.16f;
          V3 fl = v3(base.x, gy - 0.5f, base.z) - Rf * spread, fr = v3(base.x, gy - 0.5f, base.z) + Rf * spread;
          beam(o, base, fl, 0.2f, 0.2f, s0.f, supC);
          beam(o, base, fr, 0.2f, 0.2f, s0.f, supC);
          for (float y = 8; y < h - 4; y += 9) {
            float t = y / h;
            V3 a1 = lerp(fl, base, t), b1 = lerp(fr, base, t);
            beam(o, a1, b1, 0.1f, 0.1f, s0.f, supC);
          }
          box(o, fl + v3(0, 0.2f, 0), v3(0.6f, 0, 0), v3(0, 0.4f, 0), v3(0, 0, 0.6f), rgba(hexc(0x8d8d8d)));
          box(o, fr + v3(0, 0.2f, 0), v3(0.6f, 0, 0), v3(0, 0.4f, 0), v3(0, 0, 0.6f), rgba(hexc(0x8d8d8d)));
        }
        box(o, v3(base.x, gy, base.z), v3(0.55f, 0, 0), v3(0, 0.45f, 0), v3(0, 0, 0.55f), rgba(hexc(0x8d8d8d)));
      }
    }
    if ((s0.flags & F_STATION) && i % 2 == 0) {
      V3 Rf = norm(v3(R0.x, 0, R0.z));
      box(o, s0.p + Rf * 2.6f - UPV * 0.3f, Rf * 1.5f, UPV * 0.25f, s0.f * 1.05f, rgba(hexc(0xb9a27c)));
      if (i % 8 == 0) {
        beam(o, s0.p + Rf * 3.8f, s0.p + Rf * 3.8f + UPV * 3.2f, 0.1f, 0.1f, s0.f, rgba(hexc(0x6b4a32)));
        box(o, s0.p + Rf * 2.3f + UPV * 3.3f, Rf * 2.2f, UPV * 0.08f, s0.f * 4.2f, rgba(hexc(0xd8382f)));
      }
    }
  }
  if (o.empty()) return;
  TrackMesh tm;
  tm.gm = uploadMesh(o);
  tm.c = cen * (1.0f / (cnt ? cnt : 1));
  g_tmesh.push_back(tm);
}
static const int TBLOCK = 48;
static void buildPendingTrack() {
  int n = (int)g_main.size();
  while (g_mainBuilt + TBLOCK < n - 1) { buildTrack(g_main, g_mainBuilt, g_mainBuilt + TBLOCK); g_mainBuilt += TBLOCK; }
  if (g_forkPending && g_mainBuilt < n - 1) {
    buildTrack(g_main, g_mainBuilt, n - 1);
    g_mainBuilt = n - 1;
    for (int b = 0; b < 2; b++)
      for (int i = 0; i < (int)g_br[b].size() - 1; i += TBLOCK) buildTrack(g_br[b], i, i + TBLOCK);
  }
}
static void clearTrackMeshes() {
  for (auto& t : g_tmesh) freeMesh(t.gm);
  g_tmesh.clear();
  g_mainBuilt = 0;
}

// Everything the player sees and touches: layout, the drops' metaball splats, pipettes, motes, the core, effects,
// the HUD, the shop panel, toasts, the tutorial footer, the title card and the finale. Also turns sim events into
// sound and particles.
#pragma once
#include "sim.h"
#include "draw.h"
#include "audio.h"

static Game G;

struct Layout { float W = 1600, H = 900, u = 1, px = 1100, pw = 500, cx = 550, cy = 450, D = 400, k = 0.4f; };
static Layout L;

static void doLayout(float W, float H) {
  L.W = W; L.H = H;
  L.u = std::max(0.45f, std::min(H / 900.0f, W / 1600.0f));
  L.pw = std::min(std::max(500.0f * L.u, W * 0.30f), W * 0.46f);
  L.px = W - L.pw;
  L.D = std::max(60.0f, std::min(L.px * 0.5f - 52 * L.u, H * 0.5f - 52 * L.u));
  L.cx = L.px * 0.5f; L.cy = H * 0.5f + 6 * L.u;
  L.k = L.D / DISH;
}
static inline float sx(float x) { return L.cx + x * L.k; }
static inline float sy(float y) { return L.cy + y * L.k; }

static const Col C_TEXT = {0.95f, 0.92f, 0.85f, 1};
static const Col C_DIM = {0.63f, 0.62f, 0.60f, 1};
static const Col C_FAINT = {0.42f, 0.42f, 0.44f, 1};
static const Col C_PANEL = {0.078f, 0.083f, 0.097f, 1};
static const Col C_CARD = {0.135f, 0.143f, 0.168f, 1};
static const Col C_GLOSS = {0.38f, 0.64f, 1.0f, 1};
static const Col C_PEARL = {0.99f, 0.86f, 0.90f, 1};
static const Col C_ESS = {0.74f, 0.55f, 1.0f, 1};
static const Col C_NOTE = {1.0f, 0.78f, 0.42f, 1};
static const Col C_INKD = {0.09f, 0.11f, 0.17f, 1};
static const Col C_STAR = {1.0f, 0.80f, 0.50f, 1};
static const Col TAB_COL[TAB_N] = {C_GLOSS, C_PEARL, C_ESS, C_NOTE, C_STAR};

static const char* F(double v, bool frac = false) {
  static char buf[8][40]; static int i = 0;
  i = (i + 1) & 7;
  fmtNum(v, buf[i], 40, frac);
  return buf[i];
}

// ---------------------------------------------------------------- input / ui state
struct Mouse { float x = -1, y = -1; bool l = false, r = false, lPressed = false, rPressed = false, shift = false; float wheel = 0; };
struct Particle { float x, y, vx, vy, t, life, size; Col c; int type; float x0, y0, cx, cy; };
struct Ring { float x, y, r0, r1, t, life, th; Col c; };
struct Popup { float x, y, t, life, size; Col c; char s[40]; };
struct Toast { char s[120]; float t, life; Col c; };
struct Sched { double t; float f0, f1, dur, vol; int wave; };
struct Star { float r, a, b, mag, hue, delay; };

struct UI {
  int tab = TAB_AP;
  int scroll[TAB_N] = {};
  float mvx = 0, mvy = 0, lastMx = -1, lastMy = -1;
  bool lInDish = false;   // the current left press started in the dish
  int holdId = -1; float holdT = 0, holdRep = 0;
  float distillArm = 0;
  float trialArm = 0; int trialArmId = -1;
  float wipeArm = 0;
  float flash = 0;
  float pearlPulse = 0, glossPulse = 0, essPulse = 0;
  float titleFade = 1;
  double t = 0;  // double: a float clock stops advancing after a day or two of play
  double lastMerge = -1, lastDrip = -1, lastAbsorb = -1, lastPop = -1, fullToast = -100;
  float cardFlash[64] = {};
  bool hideCursor = false;
  bool saved = false;
  float savedT = 0;
  float endClickArm = 0;
};
static UI ui;
static std::vector<Particle> g_parts;
static std::vector<Ring> g_rings;
static std::vector<Popup> g_pops;
static std::vector<Toast> g_toasts;
static std::vector<Sched> g_sched;
static std::vector<Star> g_stars;

static void toast(Col c, const char* fmt, ...) {
  Toast t = {};
  va_list ap; va_start(ap, fmt); vsnprintf(t.s, sizeof t.s, fmt, ap); va_end(ap);
  t.t = 0; t.life = 4.5f; t.c = c;
  if (g_toasts.size() >= 4) g_toasts.erase(g_toasts.begin());
  g_toasts.push_back(t);
}
static void later(float delay, float f0, float f1, float dur, float vol, int wave) { g_sched.push_back({ui.t + delay, f0, f1, dur, vol, wave}); }
static void popup(float x, float y, Col c, float size, const char* s) {
  if (g_pops.size() >= 48) g_pops.erase(g_pops.begin());
  Popup p = {}; p.x = x; p.y = y; p.t = 0; p.life = 1.1f; p.size = size; p.c = c;
  snprintf(p.s, sizeof p.s, "%s", s);
  g_pops.push_back(p);
}
static void ring(float x, float y, float r0, float r1, float life, float th, Col c) {
  if (g_rings.size() >= 80) g_rings.erase(g_rings.begin());
  g_rings.push_back({x, y, r0, r1, 0, life, th, c});
}
static void spark(float x, float y, float sp, float life, float size, Col c, int type = 0) {
  if (g_parts.size() >= 1500) return;
  float a = G.rng.f() * TAU, v = sp * (0.3f + 0.7f * G.rng.f());
  Particle p = {}; p.x = x; p.y = y; p.vx = cosf(a) * v; p.vy = sinf(a) * v; p.t = 0; p.life = life * (0.6f + 0.4f * G.rng.f());
  p.size = size; p.c = c; p.type = type;
  g_parts.push_back(p);
}

// where the HUD currency icons sit (particles fly there)
static void hudPearlPos(float& x, float& y) { x = 26 * L.u + 12 * L.u; y = 18 * L.u + 54 * L.u + 30 * L.u + 13 * L.u; }

static Col kindTint(int k) {
  switch (k) {
    case K_MERC: return rgba(0.82f, 0.85f, 0.90f);
    case K_LUCI: return rgba(0.62f, 1.0f, 0.38f);
    case K_ACID: return rgba(1.0f, 0.50f, 0.12f);
    default: return rgba(0.25f, 0.5f, 0.97f);
  }
}
static Col inkTint(float s, int crit) {
  float t = clampf(log2f(std::max(s, 1.0f)) / log2f((float)crit), 0, 1);
  static const Col st[4] = {{0.30f, 0.75f, 0.97f, 1}, {0.22f, 0.50f, 0.97f, 1}, {0.46f, 0.30f, 0.93f, 1}, {0.90f, 0.30f, 0.66f, 1}};
  float f = t * 3; int i = std::min(2, (int)f);
  return mixc(st[i], st[i + 1], f - i);
}

// ---------------------------------------------------------------- sim events -> sound, particles, toasts
static void handleEvents() {
  for (auto& e : G.ev) {
    float x = sx(e.x), y = sy(e.y);
    switch (e.type) {
      case EV_DRIP:
        if (e.a) {  // by hand
          if (ui.t - ui.lastDrip > 0.03f) { sfx(2300, 1500, 0.035f, 0.05f, W_SINE); ui.lastDrip = ui.t; }
          ring(x, y, 2 * L.u, 16 * L.u, 0.35f, 1.5f * L.u, rgba(0.1f, 0.14f, 0.25f, 0.35f));
        } else if (ui.t - ui.lastDrip > 0.09f) { sfx(1900, 1400, 0.025f, 0.025f, W_SINE); ui.lastDrip = ui.t; }
        break;
      case EV_MERGE: {
        bool twin = e.a != 0, gold = e.b != 0;
        float ls = log2f(std::max(1.0f, e.s));
        if (ui.t - ui.lastMerge > 0.045f) {
          int stp = 13 - (int)(ls * 1.6f) + std::min(G.combo / 6, 6);
          stp = std::max(-6, std::min(18, stp));
          float f = pent(stp);
          sfx(f, f * 1.6f, 0.07f + 0.02f * ls, 0.13f, W_SINE, 0.002f);
          if (twin) sfx(pent(stp + 2), pent(stp + 2) * 1.5f, 0.08f, 0.06f, W_SINE, 0.002f);
          ui.lastMerge = ui.t;
        }
        if (gold) {
          sfx(pent(14), pent(14), 0.9f, 0.10f, W_BELL);
          for (int i = 0; i < 14; i++) spark(x, y, 160 * L.u, 0.8f, 2.2f * L.u, rgba(1.0f, 0.85f, 0.35f), 0);
        }
        if (e.s >= 6) ring(x, y, R1 * sqrtf(e.s) * L.k * 0.8f, R1 * sqrtf(e.s) * L.k * 1.6f, 0.45f, 1.5f * L.u, rgba(0.1f, 0.14f, 0.25f, 0.22f));
        bool big = e.val >= std::max(1.0, (double)G.rate * 0.03);
        if ((big || gold || (twin && e.s >= 8)) && ui.t - ui.lastPop > 0.06f) {
          char s[40];
          if (gold) snprintf(s, 40, "GILDED +%s", F(e.val));
          else if (twin && e.s >= 8) snprintf(s, 40, "TWIN +%s", F(e.val));
          else snprintf(s, 40, "+%s", F(e.val));
          popup(x, y - R1 * sqrtf(e.s) * L.k, gold ? rgba(1.0f, 0.86f, 0.4f) : twin ? rgba(0.75f, 0.9f, 1.0f) : C_TEXT,
                (gold ? 20 : twin ? 17 : 15) * L.u, s);
          ui.lastPop = ui.t;
        }
      } break;
      case EV_BLOOM: {
        float r = R1 * sqrtf(e.s) * L.k;
        ring(x, y, r, r * 4.0f, 0.8f, 3 * L.u, rgba(0.12f, 0.12f, 0.2f, 0.4f));
        ring(x, y, r * 0.5f, r * 3.0f, 0.6f, 2 * L.u, rgba(1.0f, 0.75f, 0.9f, 0.9f));
        int b = 2 + (int)(G.rng.f() * 4);
        float v = 0.075f;
        sfx(pent(b), pent(b), 1.6f, v, W_BELL, 0.01f);
        later(0.05f, pent(b + 2), pent(b + 2), 1.5f, v, W_BELL);
        later(0.10f, pent(b + 4), pent(b + 4), 1.4f, v * 0.9f, W_BELL);
        sfx(3200, 500, 0.5f, 0.05f, W_NOISE, 0.03f);
        sfx(95, 45, 0.3f, 0.25f, W_SINE, 0.004f);
        int np = std::max(1, std::min(10, (int)ceil(e.val)));
        float hx, hy; hudPearlPos(hx, hy);
        for (int i = 0; i < np; i++) {
          Particle p = {}; p.type = 1; p.x0 = x; p.y0 = y; p.x = x; p.y = y;
          p.cx = (x + hx) * 0.5f + G.rng.r(-200, 200) * L.u; p.cy = std::min(y, hy) - G.rng.r(60, 220) * L.u;
          p.t = -i * 0.05f; p.life = 0.9f + G.rng.f() * 0.3f; p.size = 5 * L.u; p.c = C_PEARL;
          g_parts.push_back(p);
        }
        for (int i = 0; i < 18; i++) spark(x, y, 260 * L.u, 0.7f, 2.5f * L.u, rgba(1.0f, 0.8f, 0.92f), 0);
        char s[40]; snprintf(s, 40, "BLOOM +%s pearl%s", F(e.val, true), e.val >= 1.05 ? "s" : "");
        popup(x, y - r - 10 * L.u, C_PEARL, 20 * L.u, s);
        ui.flash = std::max(ui.flash, 0.04f);
      } break;
      case EV_ACID: {
        for (int i = 0; i < 16; i++) spark(x, y, 120 * L.u, 0.6f, 2.0f * L.u, rgba(1.0f, 0.55f, 0.15f), 0);
        sfx(5200, 1800, 0.35f, 0.05f, W_NOISE, 0.01f);
        char s[40]; snprintf(s, 40, "DISSOLVED +%s", F(e.val));
        popup(x, y, rgba(1.0f, 0.7f, 0.4f), 16 * L.u, s);
      } break;
      case EV_ABSORB:
        for (int i = 0; i < 4; i++) spark(x, y, 60 * L.u, 0.5f, 2.0f * L.u, rgba(1.0f, 0.6f, 0.25f), 0);
        if (ui.t - ui.lastAbsorb > 0.12f) { sfx(75, 38, 0.25f, 0.10f, W_SINE, 0.005f); ui.lastAbsorb = ui.t; }
        break;
      case EV_MOTE_ON:
        sfx(pent(17), pent(17), 0.6f, 0.05f, W_BELL); later(0.12f, pent(19), pent(19), 0.6f, 0.05f, W_BELL);
        if (G.motes == 0) toast(C_TEXT, "A mote is drifting through the dish. Click it!");
        break;
      case EV_MOTE: {
        for (int i = 0; i < 5; i++) later(i * 0.06f, pent(10 + i * 2), pent(10 + i * 2), 0.5f, 0.07f, W_BELL);
        for (int i = 0; i < 30; i++) spark(x, y, 300 * L.u, 0.9f, 2.5f * L.u, hsv(G.rng.f(), 0.5f, 1.0f), 0);
        switch (e.a) {
          case MO_FRENZY: toast(rgba(1, 0.85f, 0.4f), "FRENZY: all gloss x7 for %d seconds", (int)frenzyDur(G)); break;
          case MO_DOWNPOUR: toast(C_GLOSS, "DOWNPOUR: pipettes drip 4x as fast for 20 seconds"); break;
          case MO_WINDFALL: toast(C_TEXT, "WINDFALL: +%s gloss", F(e.val)); break;
          case MO_PEARLS: toast(C_PEARL, "PEARL RAIN: +%s pearls", F(e.val)); break;
          case MO_BLOOMS: toast(C_PEARL, "EARLY BLOOM: every large drop blooms now"); break;
        }
      } break;
      case EV_FULL:
        if (ui.t - ui.fullToast > 30) { toast(rgba(1, 0.6f, 0.5f), "The dish is full. Drops must merge before more can fall."); ui.fullToast = ui.t; }
        break;
      case EV_OBS:
        toast(C_NOTE, "Observation: %s  (+3%% gloss)", OBS_NAME[e.a]);
        sfx(pent(12), pent(12), 0.8f, 0.07f, W_BELL); later(0.1f, pent(15), pent(15), 0.8f, 0.07f, W_BELL);
        break;
      case EV_ENDING:
        toast(rgba(1, 0.7f, 0.4f), "The core is full.");
        break;
      case EV_FLASH: {
        float R = e.s * L.k;
        ring(x, y, R * 0.2f, R * 1.1f, 0.7f, 4 * L.u, rgba(0.75f, 1.0f, 0.45f, 0.9f));
        ring(x, y, R * 0.1f, R * 0.8f, 0.5f, 2 * L.u, rgba(1.0f, 0.65f, 0.2f, 0.9f));
        for (int i = 0; i < 40; i++) spark(x, y, 420 * L.u, 0.9f, 2.8f * L.u, G.rng.f() < 0.5f ? rgba(0.7f, 1.0f, 0.4f) : rgba(1.0f, 0.6f, 0.2f), 0);
        sfx(160, 40, 0.5f, 0.22f, W_SINE, 0.004f);
        sfx(6000, 900, 0.6f, 0.08f, W_NOISE, 0.01f);
        later(0.04f, pent(15), pent(15), 0.9f, 0.06f, W_BELL);
        char s[40]; snprintf(s, 40, "FLASHPOINT x%d +%s", e.a, F(e.val));
        popup(x, y - 20 * L.u, rgba(0.8f, 1.0f, 0.5f), 22 * L.u, s);
        ui.flash = std::max(ui.flash, e.a >= 12 ? 0.2f : 0.12f);
      } break;
      case EV_AMALGAM:
        for (int i = 0; i < 10; i++) spark(x, y, 120 * L.u, 0.6f, 2.0f * L.u, rgba(1.0f, 0.9f, 0.55f), 0);
        sfx(pent(16), pent(16) * 1.01f, 0.5f, 0.06f, W_BELL);
        popup(x, y - 14 * L.u, rgba(1.0f, 0.9f, 0.6f), 15 * L.u, "AMALGAM");
        break;
      case EV_ETCH:
        ring(x, y, 4 * L.u, R1 * sqrtf(e.s) * L.k * 2.2f, 0.45f, 2 * L.u, rgba(0.85f, 0.88f, 0.95f, 0.8f));
        for (int i = 0; i < 8; i++) spark(x, y, 160 * L.u, 0.5f, 1.8f * L.u, rgba(1.0f, 0.6f, 0.25f), 0);
        sfx(3800, 2400, 0.12f, 0.05f, W_TRI);
        break;
      case EV_TRIAL:
        if (e.b == 0) { toast(C_STAR, "Trial begun: %s. %s", TRIAL[e.a].name, TRIAL[e.a].rule); ui.flash = std::max(ui.flash, 0.5f); }
        else if (e.b == 1) {
          toast(C_STAR, "Trial complete: %s. %s, forever.", TRIAL[e.a].name, TRIAL[e.a].reward);
          for (int i = 0; i < 6; i++) later(i * 0.09f, pent(8 + i * 2), pent(8 + i * 2), 1.2f, 0.07f, W_BELL);
        } else if (e.b == 2) toast(C_DIM, "Trial abandoned: %s. The run carries on as normal.", TRIAL[e.a].name);
        else toast(rgba(1, 0.6f, 0.5f), "Trial failed: %s. That run fell short of its goal.", TRIAL[e.a].name);
        break;
      case EV_BUY:
        sfx(pent(9), pent(9) * 1.02f, 0.06f, 0.08f, W_TRI); later(0.05f, pent(11), pent(11), 0.09f, 0.07f, W_TRI);
        if (e.kind == TAB_AP) ui.glossPulse = 1;
        if (e.kind == TAB_FO && e.a == F_CORE) toast(rgba(1, 0.65f, 0.3f), "The core is open. Everything it swallows brings the cluster closer.");
        if (e.kind == TAB_FO && (e.a == F_MERC || e.a == F_LUCI || e.a == F_ACID))
          toast(C_ESS, "New reagent. Find its pipette in Apparatus.");
        break;
      case EV_DISTILL: {
        ui.flash = 0.9f;
        toast(C_ESS, "Distilled. +%s essence", F(e.val));
        sfx(400, 60, 1.2f, 0.12f, W_NOISE, 0.05f);
        for (int i = 0; i < 4; i++) later(0.15f + i * 0.12f, pent(5 + i * 2), pent(5 + i * 2), 1.4f, 0.08f, W_BELL);
        ui.essPulse = 1;
      } break;
    }
  }
}

// ---------------------------------------------------------------- effects update
static void updateEffects(float dt) {
  for (size_t i = 0; i < g_sched.size();) {
    if (g_sched[i].t <= ui.t) { auto s = g_sched[i]; sfx(s.f0, s.f1, s.dur, s.vol, s.wave); g_sched.erase(g_sched.begin() + i); }
    else i++;
  }
  float hx, hy; hudPearlPos(hx, hy);
  for (size_t i = 0; i < g_parts.size();) {
    Particle& p = g_parts[i];
    p.t += dt;
    if (p.type == 1) {
      float k = clampf(p.t / p.life, 0, 1);
      float e = k * k * (3 - 2 * k);
      float a = 1 - e;
      p.x = a * a * p.x0 + 2 * a * e * p.cx + e * e * hx;
      p.y = a * a * p.y0 + 2 * a * e * p.cy + e * e * hy;
      if (p.t >= p.life) { ui.pearlPulse = 1; g_parts[i] = g_parts.back(); g_parts.pop_back(); continue; }
    } else {
      float d = expf(-3.0f * dt);
      p.vx *= d; p.vy *= d;
      p.x += p.vx * dt; p.y += p.vy * dt;
      if (p.t >= p.life) { g_parts[i] = g_parts.back(); g_parts.pop_back(); continue; }
    }
    i++;
  }
  for (size_t i = 0; i < g_rings.size();) {
    g_rings[i].t += dt;
    if (g_rings[i].t >= g_rings[i].life) { g_rings.erase(g_rings.begin() + i); continue; }
    i++;
  }
  for (size_t i = 0; i < g_pops.size();) {
    g_pops[i].t += dt;
    if (g_pops[i].t >= g_pops[i].life) { g_pops.erase(g_pops.begin() + i); continue; }
    i++;
  }
  for (size_t i = 0; i < g_toasts.size();) {
    g_toasts[i].t += dt;
    if (g_toasts[i].t >= g_toasts[i].life) { g_toasts.erase(g_toasts.begin() + i); continue; }
    i++;
  }
  ui.flash = std::max(0.0f, ui.flash - dt * 1.6f);
  ui.pearlPulse = std::max(0.0f, ui.pearlPulse - dt * 3);
  ui.glossPulse = std::max(0.0f, ui.glossPulse - dt * 3);
  ui.essPulse = std::max(0.0f, ui.essPulse - dt * 1.5f);
  for (float& c : ui.cardFlash) c = std::max(0.0f, c - dt * 3);
  ui.distillArm = std::max(0.0f, ui.distillArm - dt);
  ui.trialArm = std::max(0.0f, ui.trialArm - dt);
  ui.wipeArm = std::max(0.0f, ui.wipeArm - dt);
  if (G.totalDrips > 0) ui.titleFade = std::max(0.0f, ui.titleFade - dt * 0.8f);
}

// ---------------------------------------------------------------- dish drawing
static void drawBlobs() {
  int crit = critSize(G);
  for (auto& b : G.globs) {
    float x = sx(b.x), y = sy(b.y), r = b.r * L.k;
    float scale = 1.0f + 0.022f * sinf(b.wob);
    if (b.age < 0.15f) scale *= 0.35f + 0.65f * smooth01(b.age / 0.15f);
    Col tc; float metal = 0, glow = 0, sparkle = 0;
    switch (b.kind) {
      case K_MERC: tc = kindTint(K_MERC); metal = 1; break;
      case K_LUCI: tc = kindTint(K_LUCI); glow = 0.8f + 0.2f * sinf(G.t * 3 + b.wob); break;
      case K_ACID: tc = kindTint(K_ACID); glow = 0.3f; scale *= 1.0f + 0.03f * sinf(G.t * 17 + b.wob * 3); break;
      default:
        tc = inkTint(b.s, crit);
        if (b.lit > 0) { float l = clampf(b.lit / 6.0f, 0, 1); tc = mixc(tc, rgba(0.5f, 1.0f, 0.62f), l * 0.6f); glow = l * 0.7f; }
    }
    if (b.gold) { tc = rgba(1.0f, 0.80f, 0.36f); metal = 0.9f; sparkle = 1; }
    if (b.bloom >= 0) {
      float k = clampf(b.bloom / 0.7f, 0, 1);
      scale *= 1.0f + 0.28f * k + 0.05f * k * sinf(G.t * 45);
      glow += 1.3f * k;
      tc = mixc(tc, rgba(1.0f, 0.78f, 0.92f), k * 0.6f);
    }
    blobS(x, y, std::max(r * scale, 1.5f), tc, 1.0f, metal, glow, sparkle);
  }
}

static void drawPipettes() {
  Pip pips[64];
  int n = pipetteLayout(G, pips, 64);
  float u = L.u;
  for (int i = 0; i < n; i++) {
    float c = cosf(pips[i].ang), s = sinf(pips[i].ang);
    float fl = clampf(G.pipFlash[pips[i].kind * PIP_SLOTS + pips[i].slot] / 0.25f, 0, 1);
    float tipR = L.D * 0.945f, baseR = L.D + 34 * u;
    float tx = L.cx + c * tipR, ty = L.cy + s * tipR, bx = L.cx + c * baseR, by = L.cy + s * baseR;
    Col liquid, bulb;
    switch (pips[i].kind) {
      case K_MERC: liquid = rgba(0.82f, 0.84f, 0.88f); bulb = rgba(0.50f, 0.53f, 0.58f); break;
      case K_LUCI: liquid = rgba(0.55f, 1.0f, 0.42f); bulb = rgba(0.25f, 0.52f, 0.22f); break;
      case K_ACID: liquid = rgba(1.0f, 0.55f, 0.12f); bulb = rgba(0.80f, 0.42f, 0.08f); break;
      default: liquid = rgba(0.22f, 0.40f, 0.90f); bulb = rgba(0.72f, 0.16f, 0.18f);
    }
    capS(tx + c * 2 * u, ty + s * 2 * u, bx, by, 4.6f * u, rgba(0.10f, 0.11f, 0.13f, 0.5f));   // shadow
    capS(tx, ty, bx, by, 4.0f * u, rgba(0.80f, 0.87f, 0.90f, 0.55f));
    capS(tx + c * 7 * u, ty + s * 7 * u, bx - c * 3 * u, by - s * 3 * u, 2.0f * u, liquid);
    capS(tx - s * 1.6f * u, ty + c * 1.6f * u, bx - s * 1.6f * u, by + c * 1.6f * u, 0.7f * u, rgba(1, 1, 1, 0.45f));
    float br = (9.5f - 2.5f * fl) * u;
    float ox = bx + c * (br + 2 * u), oy = by + s * (br + 2 * u);
    discS(ox + 2 * u, oy + 3 * u, br + 1 * u, rgba(0, 0, 0, 0.35f));
    discS(ox, oy, br, bulb);
    discS(ox - 3 * u, oy - 3 * u, br * 0.35f, rgba(1, 1, 1, 0.25f));
    if (fl > 0) discS(tx - c * 3 * u, ty - s * 3 * u, 2.5f * u * fl, withA(liquid, 0.9f));
  }
}

static void drawCore() {
  if (!coreOn(G)) return;
  float cr = coreRadius(G) * L.k;
  float t = G.t;
  float u = L.u;
  for (int i = 0; i < 6; i++) {
    float R = cr * (1.35f + 0.12f * i);
    float a0 = t * (1.2f - i * 0.12f) + i * 1.7f;
    arcS(L.cx, L.cy, R, a0, a0 + 1.1f + 0.2f * sinf(t + i), (2.0f - i * 0.2f) * u, rgba(1.0f, 0.55f + 0.05f * i, 0.2f, 0.35f), 3 * u, true);
  }
  double k = clampd(G.coreMass / G.coreGoal, 0, 1);
  arcS(L.cx, L.cy, cr * 2.25f, -PI * 0.5f, -PI * 0.5f + TAU * (float)k, 2.5f * u, rgba(1.0f, 0.7f, 0.35f, 0.75f), 2 * u, true);
}

static void drawMote() {
  if (!G.mote.on) return;
  const Mote& m = G.mote;
  float x = sx(m.x), y = sy(m.y), u = L.u;
  float a = smooth01(m.t / 0.5f);
  float left = m.life - m.t;
  if (left < 3) a *= 0.5f + 0.5f * (sinf(m.t * 18) > 0 ? 1.0f : 0.3f);
  float pulse = 1 + 0.15f * sinf(m.t * 5);
  Col hc = hsv(m.t * 0.25f, 0.55f, 1.0f, a);
  softS(x, y, 46 * u * pulse, withA(hc, 0.55f));
  discS(x, y, 8 * u * pulse, rgba(1, 1, 1, 0.95f * a), 6 * u);
  ringS(x, y, 15 * u * pulse, 1.4f * u, withA(hc, 0.9f));
  for (int i = 0; i < 3; i++) {
    float ang = m.t * 2.4f + i * TAU / 3;
    discS(x + cosf(ang) * 21 * u, y + sinf(ang) * 21 * u, 2.4f * u, withA(hsv(m.t * 0.25f + i * 0.33f, 0.6f, 1), a), 3 * u);
  }
}

static void drawRod() {
  if (!G.cat[C_ROD]) return;
  float x = sx(G.rodX), y = sy(G.rodY), u = L.u;
  discS(x + 4 * u, y + 6 * u, 12 * u, rgba(0.05f, 0.06f, 0.1f, 0.25f));
  discS(x, y, 12 * u, rgba(0.86f, 0.93f, 0.96f, 0.55f));
  ringS(x, y, 12 * u, 1.5f * u, rgba(0.4f, 0.5f, 0.55f, 0.7f));
  discS(x - 4 * u, y - 4 * u, 3.5f * u, rgba(1, 1, 1, 0.85f));
}

static void drawEffects() {
  for (auto& r : g_rings) {
    float k = r.t / r.life;
    float e = 1 - (1 - k) * (1 - k);
    ringS(r.x, r.y, r.r0 + (r.r1 - r.r0) * e, r.th * (1 - k * 0.5f), withA(r.c, 1 - k));
  }
  for (auto& p : g_parts) {
    if (p.type == 1) {
      if (p.t < 0) continue;
      discS(p.x, p.y, p.size, p.c, 4 * L.u);
      discS(p.x - p.size * 0.3f, p.y - p.size * 0.3f, p.size * 0.35f, rgba(1, 1, 1, 0.9f));
    } else {
      float k = p.t / p.life;
      discS(p.x, p.y, p.size * (1 - k * 0.6f), withA(p.c, 1 - k), 2 * L.u, true);
    }
  }
  for (auto& p : g_pops) {
    float k = p.t / p.life;
    float a = k < 0.15f ? k / 0.15f : 1 - smooth01((k - 0.5f) / 0.5f);
    float y = p.y - 34 * L.u * (1 - (1 - k) * (1 - k));
    // keep clear of the HUD in the top-left corner and of the panel
    float hw = textW(p.s, p.size) * 0.5f;
    float px = std::max(hw + 8 * L.u, std::min(p.x, L.px - hw - 8 * L.u));
    if (px - hw < 440 * L.u && y < 190 * L.u) y = 190 * L.u;
    text(px, y - p.size * 0.5f, p.s, p.size, withA(C_INKD, a * 0.85f), 1, 0.16f);
    text(px, y - p.size * 0.5f, p.s, p.size, withA(p.c, a), 1, 0.0f);
  }
}

// ---------------------------------------------------------------- icons
static void iconGloss(float x, float y, float s, Col c) {
  tri(x, y - s * 1.25f, x - s * 0.72f, y - s * 0.1f, x + s * 0.72f, y - s * 0.1f, c);
  discS(x, y + s * 0.15f, s * 0.8f, c);
  discS(x - s * 0.25f, y + s * 0.0f, s * 0.22f, rgba(1, 1, 1, 0.6f));
}
static void iconPearl(float x, float y, float s, Col c) {
  discS(x, y, s * 0.85f, c, s * 0.4f);
  discS(x - s * 0.28f, y - s * 0.28f, s * 0.28f, rgba(1, 1, 1, 0.9f));
}
static void iconEss(float x, float y, float s, Col c) {
  tri(x, y - s, x + s * 0.75f, y, x, y + s, c);
  tri(x, y - s, x, y + s, x - s * 0.75f, y, c);
  tri(x, y - s, x + s * 0.75f, y, x, y + s * 0.1f, rgba(1, 1, 1, 0.25f));
}
static void iconStar(float x, float y, float s, Col c) {
  for (int i = 0; i < 5; i++) {
    float a0 = -PI * 0.5f + i * TAU / 5, a1 = a0 + TAU / 10, am = a0 - TAU / 10;
    tri(x, y, x + cosf(a0) * s * 1.15f, y + sinf(a0) * s * 1.15f, x + cosf(a1) * s * 0.48f, y + sinf(a1) * s * 0.48f, c);
    tri(x, y, x + cosf(am) * s * 0.48f, y + sinf(am) * s * 0.48f, x + cosf(a0) * s * 1.15f, y + sinf(a0) * s * 1.15f, c);
  }
}
static void iconFor(int cur, float x, float y, float s, Col c) {
  if (cur == 0) iconGloss(x, y, s, c); else if (cur == 1) iconPearl(x, y, s, c); else if (cur == 2) iconEss(x, y, s, c); else iconStar(x, y, s, c);
}

// ---------------------------------------------------------------- HUD
static void drawHud(const Mouse& m) {
  float u = L.u;
  float x = 26 * u, y = 18 * u;
  float gp = ui.glossPulse;
  iconGloss(x + 12 * u, y + 28 * u, 13 * u * (1 + 0.15f * gp), C_GLOSS);
  text(x + 34 * u, y, F(G.gloss), 46 * u, C_TEXT, 0, 0.04f);
  y += 54 * u;
  char buf[96];
  snprintf(buf, 96, "%s gloss / sec", F(G.rate, true));
  text(x + 34 * u, y, buf, 18 * u, C_DIM);
  if (G.combo > 2 && G.t - G.lastMergeT < comboWindow(G)) {
    snprintf(buf, 96, "chain %d  x%.2f", G.combo, comboMul(G));
    text(x + 34 * u + textW(F(G.rate, true), 18 * u) + textW(" gloss / sec", 18 * u) + 16 * u, y, buf, 18 * u, rgba(0.6f, 0.82f, 1.0f));
  }
  y += 30 * u;
  if (catTabVisible(G)) {
    float px, py; hudPearlPos(px, py);
    iconPearl(px, py, 11 * u * (1 + 0.3f * ui.pearlPulse), C_PEARL);
    text(x + 34 * u, y, F(G.pearls), 26 * u, C_PEARL);
    y += 34 * u;
  }
  if (G.essenceTotal > 0) {
    iconEss(x + 12 * u, y + 13 * u, 11 * u * (1 + 0.3f * ui.essPulse), C_ESS);
    snprintf(buf, 96, "%s", F(G.essence));
    text(x + 34 * u, y, buf, 26 * u, C_ESS);
    snprintf(buf, 96, "+%s%% gloss", F(G.essenceTotal * 10));
    text(x + 34 * u + textW(F(G.essence), 26 * u) + 12 * u, y + 7 * u, buf, 16 * u, C_DIM);
    y += 34 * u;
  }
  if (G.stars > 0) {
    snprintf(buf, 96, "clusters gathered: %d  (x%s gloss)   %d star point%s", G.stars, F(pow(5.0, G.stars)), G.starPts, G.starPts == 1 ? "" : "s");
    text(x, y, buf, 15 * u, rgba(1, 0.8f, 0.5f));
    y += 24 * u;
  }
  // timed effects
  float ex = x;
  auto pill = [&](const char* s, Col c, float left, float total) {
    float w = textW(s, 15 * u) + 22 * u;
    boxS(ex, y, w, 24 * u, 12 * u, withA(c, 0.22f));
    boxS(ex, y + 20 * u, w * clampf(left / total, 0, 1), 4 * u, 2 * u, withA(c, 0.8f));
    text(ex + 11 * u, y + 3 * u, s, 15 * u, c);
    ex += w + 8 * u;
  };
  if (G.frenzyT > 0) { snprintf(buf, 96, "FRENZY x7  %ds", (int)ceilf(G.frenzyT)); pill(buf, rgba(1, 0.82f, 0.38f), G.frenzyT, frenzyDur(G)); }
  if (G.trial >= 0) {
    snprintf(buf, 96, "TRIAL: %s  %s / %s", TRIAL[G.trial].name, F(G.runGloss), F(G.trialGoal));
    pill(buf, C_STAR, (float)clampd(G.runGloss / std::max(1.0, G.trialGoal), 0, 1), 1);
  }
  if (G.downpourT > 0) { snprintf(buf, 96, "DOWNPOUR  %ds", (int)ceilf(G.downpourT)); pill(buf, C_GLOSS, G.downpourT, 20); }

  // bottom-left controls
  if (ui.savedT > 0) text(L.px - 20 * u, L.H - 30 * u, "saved", 13.5f * u, withA(C_FAINT, clampf(ui.savedT, 0, 1)), 2);

  // the dish is full
  if (G.full) {
    float a = 0.6f + 0.4f * sinf(ui.t * 6);
    const char* s = "DISH FULL";
    float w = textW(s, 16 * u) + 26 * u;
    boxS(L.cx - w * 0.5f, L.cy - L.D - 4 * u, w, 26 * u, 13 * u, rgba(0.5f, 0.12f, 0.1f, 0.85f * a));
    text(L.cx, L.cy - L.D - 1 * u, s, 16 * u, rgba(1, 0.85f, 0.8f, a), 1);
  }
  (void)m;
}

static void drawToasts() {
  float u = L.u;
  float y = 14 * u;
  for (auto& t : g_toasts) {
    float a = std::min(1.0f, t.t / 0.25f) * (1 - smooth01((t.t - (t.life - 0.6f)) / 0.6f));
    float s = 17 * u;
    float w = std::min(textW(t.s, s) + 36 * u, L.px - 40 * u);
    float x = L.cx - w * 0.5f;
    if (x < 300 * u && L.px > 900 * u) x = std::max(x, 300 * u);
    boxS(x, y, w, 34 * u, 17 * u, rgba(0.06f, 0.065f, 0.08f, 0.9f * a));
    boxS(x, y, 5 * u, 34 * u, 2.5f * u, withA(t.c, a));
    textFit(x + w * 0.5f, y + 8 * u, t.s, s, w - 30 * u, withA(t.c, a), 1);
    y += 40 * u;
  }
}

// ---------------------------------------------------------------- panel
struct CardOut { bool hover, clicked, held; };
static CardOut cardHit(int id, float x, float y, float w, float h, const Mouse& m) {
  CardOut o = {};
  o.hover = m.x >= x && m.x < x + w && m.y >= y && m.y < y + h;
  if (o.hover && m.lPressed) { o.clicked = true; ui.holdId = id; ui.holdT = 0; ui.holdRep = 0; }
  if (o.hover && m.l && ui.holdId == id && !m.lPressed) o.held = true;
  return o;
}

// one shop row; returns true when the player asked to buy (click, or hold-to-repeat)
static bool shopCard(int id, float x, float y, float w, float h, const char* name, const char* lvl, const char* desc,
                     double cost, int cur, bool afford, bool maxed, double have, Col accent, const Mouse& m, float dt) {
  float u = L.u;
  CardOut c = cardHit(id, x, y, w, h, m);
  bool buy = false;
  if (c.clicked && !maxed) buy = true;
  if (c.held && !maxed) {
    ui.holdT += dt;
    if (ui.holdT > 0.4f) { ui.holdRep += dt; if (ui.holdRep > 0.07f) { ui.holdRep = 0; buy = afford; } }
  }
  float fl = id >= 0 && id < 64 ? ui.cardFlash[id] : 0;
  Col bg = C_CARD;
  if (c.hover) bg = mixc(bg, rgba(0.22f, 0.23f, 0.27f), 0.7f);
  bg = mixc(bg, withA(accent, 1), fl * 0.25f);
  boxS(x, y, w, h, 9 * u, bg);
  if (afford && !maxed) boxS(x, y + 8 * u, 4 * u, h - 16 * u, 2 * u, accent);
  // cost pill, top right
  bool single = maxed && lvl && (!strcmp(lvl, "owned") || !strcmp(lvl, "known"));
  const char* cs = maxed ? (single ? (lvl[0] == 'o' ? "OWNED" : "KNOWN") : "MAXED") : F(cost);
  if (single) lvl = "";
  float pw = textW(cs, 15 * u) + (maxed ? 20 : 38) * u;
  float pxp = x + w - pw - 12 * u, pyp = y + 9 * u;
  textFit(x + 16 * u, y + 9 * u, name, 19 * u, pxp - x - 26 * u, maxed ? C_DIM : C_TEXT, 0, 0.03f);
  if (!maxed) {
    boxS(pxp, pyp, pw, 22 * u, 11 * u, afford ? accent : rgba(0.2f, 0.21f, 0.24f));
    iconFor(cur, pxp + 14 * u, pyp + 11 * u, 6.5f * u, afford ? C_INKD : withA(accent, 0.7f));
    text(pxp + 26 * u, pyp + 3 * u, cs, 15 * u, afford ? C_INKD : C_DIM);
  } else {
    text(x + w - 16 * u, pyp + 3 * u, cs, 14 * u, C_FAINT, 2);
  }
  textFit(x + 16 * u, y + 35 * u, desc, 13.5f * u, w - 32 * u, C_DIM);
  // level, bottom right; progress toward affording along the bottom
  float lw = 0;
  if (lvl && lvl[0]) { lw = textW(lvl, 12.5f * u); text(x + w - 14 * u, y + h - 20 * u, lvl, 12.5f * u, C_FAINT, 2); }
  if (!maxed && !afford && cost > 0) {
    float k = (float)clampd(have / cost, 0, 1);
    float bw = w - 46 * u - lw;
    boxS(x + 16 * u, y + h - 12 * u, bw, 3 * u, 1.5f * u, rgba(1, 1, 1, 0.06f));
    boxS(x + 16 * u, y + h - 12 * u, bw * k, 3 * u, 1.5f * u, withA(accent, 0.55f));
  }
  if (buy && !afford && c.clicked) sfx(180, 150, 0.07f, 0.06f, W_TRI);
  return buy && afford;
}

static const char* TUT[] = {
  "Hold the LEFT MOUSE button inside the dish to drip ink.",
  "Drops that touch coalesce. Every merge pays gloss, and two drops of the same size (twins) pay double.",
  "Buy a Pipette from the Apparatus list. It drips into the dish for you.",
  "Drag with the RIGHT MOUSE button to stir: herd drops together so they merge.",
  "Keep feeding one drop. At critical mass it blooms: it bursts into pearls and a spray of droplets.",
  "Pearls buy Catalysts. Gloss buys Apparatus. Shift-click buys as many as you can afford; hold to repeat.",
  "Costs climb faster than gloss. Once a single run has earned 10B gloss you can Distill it for essence.",
  "Distilling is ready. Open the DISTILL tab: essence makes every future run richer, and unlocks reagents.",
};

static void drawFooter(float x, float y, float w, float h) {
  float u = L.u;
  boxS(x, y, w, h, 10 * u, rgba(0.11f, 0.115f, 0.135f));
  char buf[200];
  const char* s = 0;
  Col c = C_NOTE;
  if (G.tut < 8) s = TUT[G.tut];
  else if (G.ending) s = "...";
  else if (coreOn(G)) {
    snprintf(buf, 200, "Feed the core. Everything it swallows counts toward the cluster: %.1f%%. Quicksilver counts x6, gilded drops x10.",
             100.0 * clampd(G.coreMass / G.coreGoal, 0, 1));
    s = buf;
  } else {
    static const char* tips[] = {
      "Motes drift through now and then. Click one for a frenzy, a downpour or a windfall.",
      "Quicksilver never mixes with ink. It shoulders drops aside and sweeps them together.",
      "Luciferin glows. Ink that swallows it lights up and earns gloss while it shines.",
      "Acid dissolves whatever it touches and pays for the whole drop at once. It never touches quicksilver.",
      "Bigger critical mass means slower blooms, but richer ones, and more merges on the way up.",
      "Twin merges pay double. Stir equal drops together.",
      "Gloss is lost when you distill. Essence, formulae and observations are forever.",
      "Acid that touches something glowing does not just dissolve it: it detonates, and eats everything nearby.",
      "Quicksilver brushing a gilded drop steals the gilding. Acid that touches big quicksilver splits it into twins.",
    };
    s = tips[((int)(ui.t / 12)) % 9];
    c = C_DIM;
  }
  textWrap(x + 16 * u, y + 11 * u, s, 14.5f * u, w - 32 * u, c, 1.3f);
  textFit(x + 16 * u, y + h - 21 * u, g_mute ? "LMB drip   RMB drag stir   wheel scroll   M unmute (muted)   F11 fullscreen"
                                            : "LMB drip   RMB drag stir   wheel scroll   M mute   F11 fullscreen",
          12 * u, w - 32 * u, g_mute ? rgba(1, 0.6f, 0.5f) : C_FAINT);
}

static int listRows(float y0, float y1, float rowH) { return std::max(1, (int)((y1 - y0) / rowH)); }

static void scrollBar(float x, float y0, float y1, int first, int vis, int total) {
  if (total <= vis) return;
  float u = L.u, h = y1 - y0;
  float a = (float)first / total, b = (float)(first + vis) / total;
  boxS(x, y0, 4 * u, h, 2 * u, rgba(1, 1, 1, 0.05f));
  boxS(x, y0 + h * a, 4 * u, h * (b - a), 2 * u, rgba(1, 1, 1, 0.25f));
}

// a trial row in the distill tab: begin (distills into it), abandon, or shows that it is won
static void trialCard(int t, float x, float y, float w, float h, const Mouse& m, double essReady) {
  float u = L.u;
  bool done = trialDone(G, t), active = G.trial == t, other = G.trial >= 0 && !active;
  bool can = !done && !other && (active || (essReady >= 1 && !G.ending));
  bool hov = m.x >= x && m.x < x + w && m.y >= y && m.y < y + h;
  bool armed = ui.trialArm > 0 && ui.trialArmId == t;
  Col bg = active ? rgba(0.20f, 0.16f, 0.10f) : C_CARD;
  if (hov && can) bg = mixc(bg, rgba(0.26f, 0.23f, 0.2f), 0.7f);
  boxS(x, y, w, h, 9 * u, bg);
  if (active || (can && !done)) boxS(x, y + 8 * u, 4 * u, h - 16 * u, 2 * u, C_STAR);
  char buf[200];
  snprintf(buf, 200, "TRIAL  %s", TRIAL[t].name);
  const char* tag = done ? "WON" : active ? (armed ? "click to abandon" : "ACTIVE") : other ? "" :
                    can ? (armed ? "click to confirm" : "distill into it") : "needs 10B to begin";
  float tw = textW(tag, 14 * u);
  textFit(x + 16 * u, y + 9 * u, buf, 18 * u, w - tw - 50 * u, done ? C_DIM : C_TEXT, 0, 0.03f);
  text(x + w - 16 * u, y + 11 * u, tag, 14 * u, done ? C_FAINT : armed ? rgba(1, 0.6f, 0.5f) : C_STAR, 2);
  snprintf(buf, 200, "%s  Reward: %s.", TRIAL[t].rule, TRIAL[t].reward);
  textFit(x + 16 * u, y + 35 * u, buf, 13.5f * u, w - 32 * u, C_DIM);
  if (active) snprintf(buf, 200, "Goal: %s gloss this run (now %s). Distill to finish.", F(G.trialGoal), F(G.runGloss));
  else if (!done) snprintf(buf, 200, "Goal: %sx the gloss of the run you distill to enter it.", F(TRIAL_GOAL_MUL));
  else buf[0] = 0;
  if (buf[0]) textFit(x + 16 * u, y + h - 22 * u, buf, 12.5f * u, w - 32 * u, C_FAINT);
  if (hov && m.lPressed && can) {
    if (!armed) { ui.trialArm = 3; ui.trialArmId = t; sfx(pent(6), pent(6), 0.1f, 0.06f, W_TRI); }
    else {
      ui.trialArm = 0; ui.trialArmId = -1;
      if (active) abandonTrial(G);
      else if (startTrial(G, t)) { g_parts.clear(); g_pops.clear(); }
    }
  }
}

static void drawPanel(const Mouse& m, float dt) {
  float u = L.u;
  float x0 = L.px, w = L.pw;
  rectF(x0, 0, w, L.H, C_PANEL);
  rectF(x0, 0, 2 * u, L.H, rgba(0, 0, 0, 0.4f));
  float pad = 18 * u;
  float cx = x0 + pad, cw = w - pad * 2;
  // wordmark
  text(cx, 16 * u, "GLOBULAR", 30 * u, C_TEXT, 0, 0.08f);
  float wx = cx + textW("GLOBULAR", 30 * u) + 14 * u;
  for (int i = 0; i < 4; i++) discS(wx + i * 13 * u, 32 * u, (4.5f - i * 0.5f) * u, kindTint(i == 0 ? K_INK : i));
  char buf[200];
  { char t[32]; fmtTime(G.playTime, t, 32); text(x0 + w - pad, 24 * u, t, 14 * u, C_FAINT, 2); }

  // tabs
  static const char* names[TAB_N] = {"APPARATUS", "CATALYSTS", "DISTILL", "NOTES", "STARS"};
  bool vis[TAB_N] = {true, catTabVisible(G), foTabVisible(G), true, starTabVisible(G)};
  int ntab = vis[TAB_STAR] ? TAB_N : 4;  // the stars tab only appears once a cluster has been gathered
  float ty = 62 * u, th = 36 * u, tw = (cw - (ntab - 1) * 6 * u) / ntab;
  for (int i = 0; i < ntab; i++) {
    float tx = cx + i * (tw + 6 * u);
    bool hov = m.x >= tx && m.x < tx + tw && m.y >= ty && m.y < ty + th;
    bool sel = ui.tab == i;
    if (hov && m.lPressed && vis[i]) { ui.tab = i; sfx(pent(8), pent(8), 0.05f, 0.05f, W_TRI); }
    Col bg = sel ? withA(TAB_COL[i], 0.22f) : hov && vis[i] ? rgba(0.17f, 0.18f, 0.21f) : rgba(0.12f, 0.125f, 0.145f);
    boxS(tx, ty, tw, th, 8 * u, bg);
    if (sel) boxS(tx + 10 * u, ty + th - 4 * u, tw - 20 * u, 3 * u, 1.5f * u, TAB_COL[i]);
    textFit(tx + tw * 0.5f, ty + 10 * u, vis[i] ? names[i] : "? ? ?", 14 * u, tw - 10 * u, vis[i] ? (sel ? TAB_COL[i] : C_DIM) : C_FAINT, 1, 0.05f);
    // badge: something affordable in that tab
    bool any = false;
    if (i == TAB_AP) for (int k = 0; k < A_N; k++) any |= apVisible(G, k) && G.ap[k] < AP[k].max && G.gloss >= apCost(G, k);
    if (i == TAB_CAT && vis[i]) for (int k = 0; k < C_N; k++) any |= G.cat[k] < CAT[k].max && G.pearls >= catCost(G, k);
    if (i == TAB_FO && vis[i]) { any = essenceGain(G) >= 1; for (int k = 0; k < F_N; k++) any |= foUnlocked(G, k) && G.fo[k] < FO[k].max && G.essence >= foCost(G, k); }
    if (i == TAB_STAR && vis[i]) for (int k = 0; k < N_N; k++) any |= G.con[k] < CON[k].max && G.starPts >= conCost(G, k);
    if (any && !sel) discS(tx + tw - 9 * u, ty + 9 * u, 3.5f * u, TAB_COL[i], 3 * u);
  }
  if (!vis[ui.tab]) ui.tab = TAB_AP;

  float footH = 104 * u;
  float ly0 = ty + th + 14 * u, ly1 = L.H - footH - 24 * u;
  float rowH = 82 * u, cardH = 74 * u;
  int vrows = listRows(ly0, ly1, rowH);
  bool overList = m.x >= x0 && m.y >= ly0 && m.y < ly1;
  int& sc = ui.scroll[ui.tab];
  if (overList && m.wheel != 0) sc -= (int)(m.wheel > 0 ? 1 : -1);

  if (ui.tab == TAB_AP) {
    int ids[A_N], n = 0;
    for (int i = 0; i < A_N; i++) if (apVisible(G, i)) ids[n++] = i;
    bool teaser = false;
    for (int i = 0; i < A_N; i++) if (apUnlocked(G, i) && !apVisible(G, i)) teaser = true;
    int total = n + (teaser ? 1 : 0);
    sc = std::max(0, std::min(sc, total - vrows));
    for (int r = 0; r < vrows && sc + r < total; r++) {
      float y = ly0 + r * rowH;
      int idx = sc + r;
      if (idx >= n) {
        boxS(cx, y, cw - 10 * u, cardH, 9 * u, rgba(0.11f, 0.115f, 0.135f));
        text(cx + 16 * u, y + 14 * u, "? ? ?", 19 * u, C_FAINT);
        text(cx + 16 * u, y + 40 * u, "More apparatus appears as your gloss grows.", 13.5f * u, C_FAINT);
        continue;
      }
      int i = ids[idx];
      char lv[32], d[160];
      snprintf(lv, 32, AP[i].max >= 999 ? "lv %d" : "%d / %d", G.ap[i], AP[i].max);
      upDesc(G, TAB_AP, i, d, 160);
      double c = apCost(G, i);
      bool maxed = G.ap[i] >= AP[i].max;
      if (shopCard(i, cx, y, cw - 10 * u, cardH, AP[i].name, lv, d, c, 0, G.gloss >= c, maxed, G.gloss, C_GLOSS, m, dt)) {
        int bought = 0;
        if (m.shift) { while (buyAp(G, i) && bought < 1000) bought++; }
        else if (buyAp(G, i)) bought = 1;
        if (bought) ui.cardFlash[i] = 1;
      }
    }
    scrollBar(x0 + w - 10 * u, ly0, ly1 - 8 * u, sc, vrows, total);
  } else if (ui.tab == TAB_CAT) {
    int total = C_N;
    sc = std::max(0, std::min(sc, total - vrows));
    for (int r = 0; r < vrows && sc + r < total; r++) {
      float y = ly0 + r * rowH;
      int i = sc + r;
      char d[160], lv[32];
      upDesc(G, TAB_CAT, i, d, 160);
      double c = catCost(G, i);
      bool maxed = G.cat[i] >= CAT[i].max;
      if (CAT[i].max > 1) snprintf(lv, 32, "lv %d", G.cat[i]); else snprintf(lv, 32, "%s", maxed ? "owned" : "");
      if (shopCard(20 + i, cx, y, cw - 10 * u, cardH, CAT[i].name, lv, d, c, 1, G.pearls >= c, maxed, G.pearls, C_PEARL, m, dt)) {
        int bought = 0;
        if (m.shift) { while (buyCat(G, i) && bought < 1000) bought++; }
        else if (buyCat(G, i)) bought = 1;
        if (bought) ui.cardFlash[20 + i] = 1;
      }
    }
    scrollBar(x0 + w - 10 * u, ly0, ly1 - 8 * u, sc, vrows, total);
  } else if (ui.tab == TAB_FO) {
    // the distill card
    float dh = 150 * u, dy = ly0;
    boxS(cx, dy, cw - 10 * u, dh, 10 * u, rgba(0.15f, 0.12f, 0.2f));
    double e = essenceGain(G);
    text(cx + 16 * u, dy + 12 * u, "DISTILL", 22 * u, C_ESS, 0, 0.06f);
    textWrap(cx + 16 * u, dy + 42 * u, "Boil the dish down. Gloss, apparatus, pearls and catalysts are lost. Essence is forever: each one is +10% gloss.",
             13.5f * u, cw - 190 * u, C_DIM, 1.3f);
    float bw = 150 * u, bh = 64 * u, bx = cx + cw - 10 * u - bw - 14 * u, by = dy + 16 * u;
    bool can = e >= 1 && !G.ending;
    bool hov = m.x >= bx && m.x < bx + bw && m.y >= by && m.y < by + bh;
    Col bc = can ? (ui.distillArm > 0 ? rgba(1.0f, 0.55f, 0.75f) : C_ESS) : rgba(0.22f, 0.2f, 0.26f);
    if (hov && can) bc = mixc(bc, rgba(1, 1, 1), 0.15f);
    boxS(bx, by, bw, bh, 12 * u, bc);
    if (can) {
      snprintf(buf, 200, "+%s", F(e));
      iconEss(bx + 22 * u, by + 22 * u, 9 * u, C_INKD);
      text(bx + 36 * u, by + 8 * u, buf, 24 * u, C_INKD, 0, 0.05f);
      text(bx + bw * 0.5f, by + 40 * u, ui.distillArm > 0 ? (G.trial >= 0 && G.runGloss < G.trialGoal ? "fails the trial!" : "click to confirm") : "distill now", 14 * u, C_INKD, 1);
      if (hov && m.lPressed) {
        if (ui.distillArm > 0) { ui.distillArm = 0; distill(G); g_parts.clear(); g_pops.clear(); }
        else { ui.distillArm = 3; sfx(pent(6), pent(6), 0.1f, 0.06f, W_TRI); }
      }
    } else {
      text(bx + bw * 0.5f, by + 14 * u, "not yet", 16 * u, C_FAINT, 1);
      text(bx + bw * 0.5f, by + 36 * u, "needs 10B", 14 * u, C_FAINT, 1);
    }
    if (G.trial >= 0)
      snprintf(buf, 200, "Trial %s: %s of %s gloss.%s", TRIAL[G.trial].name, F(G.runGloss), F(G.trialGoal),
               G.runGloss >= G.trialGoal ? "  Goal met: distill to win it." : "  Distilling now would fail it.");
    else snprintf(buf, 200, "This run: %s gloss.  Next essence at %s.", F(G.runGloss), F(nextEssenceAt(G.runGloss)));
    textFit(cx + 16 * u, dy + dh - 46 * u, buf, 14 * u, cw - 40 * u, C_TEXT);
    snprintf(buf, 200, "Essence %s to spend  |  %s earned in all: +%s%% gloss  |  distilled %d times",
             F(G.essence), F(G.essenceTotal), F(G.essenceTotal * 10), G.distills);
    textFit(cx + 16 * u, dy + dh - 24 * u, buf, 13 * u, cw - 40 * u, C_DIM);

    float fy0 = dy + dh + 10 * u;
    int fv = listRows(fy0, ly1, rowH);
    int ids[F_N], n = 0;
    for (int i = 0; i < F_N; i++) if (foUnlocked(G, i)) ids[n++] = i;
    int nt = trialsVisible(G) ? T_N : 0;
    int total = n + nt;
    sc = std::max(0, std::min(sc, total - fv));
    for (int r = 0; r < fv && sc + r < total; r++) {
      float y = fy0 + r * rowH;
      if (sc + r >= n) { trialCard(sc + r - n, cx, y, cw - 10 * u, cardH, m, e); continue; }
      int i = ids[sc + r];
      char d[160], lv[32];
      upDesc(G, TAB_FO, i, d, 160);
      double c = foCost(G, i);
      bool maxed = G.fo[i] >= FO[i].max;
      if (FO[i].max > 1) snprintf(lv, 32, "%d / %d", G.fo[i], FO[i].max); else snprintf(lv, 32, "%s", maxed ? "known" : "");
      if (shopCard(40 + i, cx, y, cw - 10 * u, cardH, FO[i].name, lv, d, c, 2, G.essence >= c, maxed, G.essence, C_ESS, m, dt)) {
        int bought = 0;
        if (m.shift) { while (buyFo(G, i) && bought < 1000) bought++; }
        else if (buyFo(G, i)) bought = 1;
        if (bought) ui.cardFlash[40 + i] = 1;
      }
    }
    scrollBar(x0 + w - 10 * u, fy0, ly1 - 8 * u, sc, fv, total);
  } else if (ui.tab == TAB_STAR) {
    // the constellation
    float dh = 96 * u, dy = ly0;
    boxS(cx, dy, cw - 10 * u, dh, 10 * u, rgba(0.17f, 0.14f, 0.10f));
    iconStar(cx + 30 * u, dy + 30 * u, 13 * u, C_STAR);
    snprintf(buf, 200, "%d", G.starPts);
    text(cx + 52 * u, dy + 12 * u, buf, 30 * u, C_STAR, 0, 0.05f);
    text(cx + 60 * u + textW(buf, 30 * u), dy + 24 * u, G.starPts == 1 ? "star point" : "star points", 15 * u, C_DIM);
    snprintf(buf, 200, "Every cluster gathered gives %d star points and x5 gloss. The constellation is never lost.", STARS_PER_CLUSTER);
    textWrap(cx + 16 * u, dy + 52 * u, buf, 13.5f * u, cw - 40 * u, C_DIM, 1.3f);
    float fy0 = dy + dh + 10 * u;
    int fv = listRows(fy0, ly1, rowH);
    int total = N_N;
    sc = std::max(0, std::min(sc, total - fv));
    for (int r = 0; r < fv && sc + r < total; r++) {
      float y = fy0 + r * rowH;
      int i = sc + r;
      char d[160], lv[32];
      upDesc(G, TAB_STAR, i, d, 160);
      double c = conCost(G, i);
      bool maxed = G.con[i] >= CON[i].max;
      if (CON[i].max > 1) snprintf(lv, 32, "%d / %d", G.con[i], CON[i].max); else snprintf(lv, 32, "%s", maxed ? "owned" : "");
      if (shopCard(50 + i, cx, y, cw - 10 * u, cardH, CON[i].name, lv, d, c, 3, G.starPts >= c, maxed, G.starPts, C_STAR, m, dt)) {
        if (buyCon(G, i)) ui.cardFlash[50 + i] = 1;
      }
    }
    scrollBar(x0 + w - 10 * u, fy0, ly1 - 8 * u, sc, fv, total);
  } else {
    // notes: stats and observations
    float y = ly0;
    char t[32];
    auto stat = [&](const char* k, const char* v) {
      text(cx + 4 * u, y, k, 14.5f * u, C_DIM);
      text(cx + cw - 14 * u, y, v, 14.5f * u, C_TEXT, 2);
      y += 21 * u;
    };
    fmtTime(G.playTime, t, 32); stat("Time in the lab", t);
    fmtTime(G.runTime, t, 32); stat("This run", t);
    stat("Gloss, all time", F(G.lifeGloss));
    stat("Drops dripped (by hand)", (std::string(F(G.totalDrips)) + "  (" + F(G.manualDrips) + ")").c_str());
    stat("Merges  /  twins  /  gilded", (std::string(F(G.merges)) + "  /  " + F(G.twins) + "  /  " + F(G.golds)).c_str());
    stat("Blooms", F(G.blooms));
    snprintf(buf, 200, "%d", G.bestCombo); stat("Longest chain", buf);
    stat("Motes caught", F(G.motes));
    snprintf(buf, 200, "%d", G.distills); stat("Distillations", buf);
    snprintf(buf, 200, "x%s", F(valueMult(G, false), true)); stat("Gloss multiplier", buf);
    y += 8 * u;
    snprintf(buf, 200, "OBSERVATIONS  %d / %d   (+%d%% gloss)", obsCount(G), O_N, obsCount(G) * 3);
    text(cx + 4 * u, y, buf, 15 * u, C_NOTE, 0, 0.05f);
    y += 26 * u;
    float colW = (cw - 10 * u) * 0.5f;
    float oy0 = y;
    for (int i = 0; i < O_N; i++) {
      int col = i % 2, row = i / 2;
      float ox = cx + col * colW, oy = oy0 + row * 23 * u;
      if (oy > L.H - footH - 50 * u) break;
      bool got = (G.obs >> i) & 1;
      discS(ox + 9 * u, oy + 8 * u, 5 * u, got ? C_NOTE : rgba(0.25f, 0.25f, 0.28f));
      bool hov = m.x >= ox && m.x < ox + colW && m.y >= oy && m.y < oy + 22 * u;
      text(ox + 22 * u, oy, hov ? OBS_DESC[i] : OBS_NAME[i], 13.5f * u, got ? C_TEXT : C_FAINT);
    }
    // wipe save
    float bw = 150 * u, bh = 26 * u, bx = cx + cw - bw - 10 * u, by = L.H - footH - 24 * u - bh - 6 * u;
    bool hov = m.x >= bx && m.x < bx + bw && m.y >= by && m.y < by + bh;
    boxS(bx, by, bw, bh, 8 * u, ui.wipeArm > 0 ? rgba(0.6f, 0.15f, 0.12f) : hov ? rgba(0.2f, 0.16f, 0.16f) : rgba(0.13f, 0.12f, 0.13f));
    text(bx + bw * 0.5f, by + 5 * u, ui.wipeArm > 0 ? "click again to wipe" : "erase save", 13 * u, ui.wipeArm > 0 ? C_TEXT : C_FAINT, 1);
    if (hov && m.lPressed) {
      if (ui.wipeArm > 0) {
        ui.wipeArm = 0;
        uint32_t seed = G.rng.s;
        G = Game(); G.rng.s = seed;
        g_parts.clear(); g_pops.clear(); g_rings.clear();
        ui.titleFade = 1; ui.tab = TAB_AP;
        toast(C_TEXT, "A clean dish.");
      } else ui.wipeArm = 3;
    }
  }
  drawFooter(cx, L.H - footH - 14 * u, cw - 10 * u, footH);
  if (!m.l) ui.holdId = -1;
}

// ---------------------------------------------------------------- title and finale
static void drawTitle() {
  if (ui.titleFade <= 0) return;
  float a = smooth01(ui.titleFade);
  float u = L.u;
  text(L.cx, L.cy - 70 * u, "GLOBULAR", 92 * u, withA(rgba(0.12f, 0.16f, 0.32f), a), 1, 0.06f);
  text(L.cx, L.cy + 30 * u, "an incremental in a petri dish", 22 * u, withA(rgba(0.25f, 0.28f, 0.4f), a), 1);
  float b = 0.5f + 0.5f * sinf(ui.t * 3);
  text(L.cx, L.cy + 74 * u, "hold the left mouse button in the dish", 18 * u, withA(rgba(0.2f, 0.25f, 0.45f), a * (0.5f + 0.5f * b)), 1);
}

static void makeStars() {
  g_stars.clear();
  Rng r; r.s = 777;
  for (int i = 0; i < 2600; i++) {
    float x = std::max(1e-4f, r.f());
    float rr = 1.0f / sqrtf(powf(x, -2.0f / 3.0f) - 1.0f + 1e-4f);  // Plummer sphere
    rr = std::min(rr, 6.0f);
    Star s;
    s.r = rr; s.a = r.f() * TAU; s.b = r.r(-1, 1);
    s.mag = powf(r.f(), 3.0f);
    s.hue = r.f();
    s.delay = std::min(1.0f, rr / 3.0f) * 0.6f + r.f() * 0.4f;
    g_stars.push_back(s);
  }
}

static float endingFade() { return G.ending ? smooth01((G.endingT - 3.0f) / 6.0f) : 0.0f; }

static void drawFinale(const Mouse& m) {
  if (!G.ending) return;
  if (g_stars.empty()) makeStars();
  float T = G.endingT, u = L.u;
  float e = endingFade();
  float cx = L.W * 0.5f, cy = L.H * 0.46f;
  float scale = std::min(L.W, L.H) * 0.085f;
  float rot = T * 0.03f;
  float grow = smooth01((T - 4.0f) / 7.0f);
  for (auto& s : g_stars) {
    float vis = smooth01((T - 4.0f - s.delay * 6.0f) / 1.5f);
    if (vis <= 0) continue;
    float a = s.a + rot / std::max(0.3f, s.r);
    float rr = s.r * scale * (0.3f + 0.7f * grow);
    float x = cx + cosf(a) * rr, y = cy + sinf(a) * rr * 0.92f + s.b * 0.0f;
    Col c = s.hue < 0.6f ? rgba(1.0f, 0.93f, 0.8f) : s.hue < 0.85f ? rgba(1.0f, 0.78f, 0.55f) : rgba(0.75f, 0.85f, 1.0f);
    float sz = (0.7f + 2.2f * s.mag) * u;
    discS(x, y, sz, withA(c, vis * (0.5f + 0.5f * s.mag)), (1 + 4 * s.mag) * u, true);
  }
  softS(cx, cy, scale * 2.2f * grow, rgba(1.0f, 0.85f, 0.6f, 0.35f * grow));
  float ta = smooth01((T - 9.0f) / 2.0f);
  if (ta > 0) {
    text(cx, L.H * 0.74f, "GLOBULAR", 70 * u, rgba(1.0f, 0.92f, 0.82f, ta), 1, 0.06f);
    float sa = smooth01((T - 11.0f) / 2.0f);
    text(cx, L.H * 0.74f + 84 * u, "Every drop you ever spilled, gathered into a hundred thousand suns.", 20 * u, rgba(0.85f, 0.82f, 0.9f, sa), 1);
    float st = smooth01((T - 13.0f) / 2.0f);
    char buf[200], t[32];
    fmtTime(G.playTime, t, 32);
    snprintf(buf, 200, "%s in the lab   |   %s drops   |   %s blooms   |   %d distillations", t, F(G.totalDrips), F(G.blooms), G.distills);
    text(cx, L.H * 0.74f + 118 * u, buf, 15 * u, rgba(0.7f, 0.7f, 0.78f, st), 1);
    if (T > 16) {
      float b = 0.5f + 0.5f * sinf(T * 3);
      text(cx, L.H * 0.74f + 150 * u, "click to begin again: the dish remembers (gloss x5 and star points for every cluster)", 15 * u, rgba(1, 0.85f, 0.6f, 0.5f + 0.4f * b), 1);
      if (m.lPressed) {
        finishEnding(G); g_stars.clear();
        toast(rgba(1, 0.8f, 0.5f), "A new dish. Gloss x5, forever, and %d star points for the constellation.", STARS_PER_CLUSTER);
        ui.tab = TAB_STAR;
      }
    }
  }
  (void)e;
}

// ---------------------------------------------------------------- cursor
static void drawCursor(const Mouse& m, bool inDish) {
  ui.hideCursor = inDish && !G.ending;
  if (!ui.hideCursor) return;
  float u = L.u;
  if (m.r) {
    float R = 170 * L.k;
    for (int i = 0; i < 12; i++) { float a = ui.t * 2 + i * TAU / 12; arcS(m.x, m.y, R, a, a + 0.25f, 1.5f * u, rgba(0.1f, 0.14f, 0.25f, 0.35f)); }
  } else if (G.cat[C_MAGNET]) {
    ringS(m.x, m.y, 190 * L.k, 1.0f * u, rgba(0.1f, 0.14f, 0.25f, 0.12f));
  }
  bool overMote = false;
  if (G.mote.on) { float dx = m.x - sx(G.mote.x), dy = m.y - sy(G.mote.y); overMote = dx * dx + dy * dy < (75 * L.k) * (75 * L.k); }
  Col c = overMote ? rgba(1, 0.85f, 0.4f, 0.95f) : rgba(0.08f, 0.1f, 0.18f, 0.75f);
  ringS(m.x, m.y, (overMote ? 14 : 9) * u, 1.6f * u, c);
  discS(m.x, m.y, 2 * u, c);
}

// ---------------------------------------------------------------- one frame
static void buildPost(PostPC& pc, float time) {
  pc.a[0] = L.W; pc.a[1] = L.H; pc.a[2] = time; pc.a[3] = L.u;
  pc.b[0] = L.cx; pc.b[1] = L.cy; pc.b[2] = L.D; pc.b[3] = powf(1.0f - 1.0f / (BLOB_K * BLOB_K), 3.0f);
  pc.c[0] = L.cx; pc.c[1] = L.cy; pc.c[2] = coreRadius(G) * L.k; pc.c[3] = coreOn(G) ? 1.0f : 0.0f;
  float fin = 0;
  if (G.ending) fin = std::max(0.0f, 0.35f * (1 - fabsf(G.endingT - 3.0f) / 0.6f));
  pc.d[0] = endingFade(); pc.d[1] = std::max(ui.flash * 0.5f, fin); pc.d[2] = G.frenzyT > 0 ? std::min(1.0f, G.frenzyT) * 0.8f : 0; pc.d[3] = 0;
}

static void frame(float dt, Mouse& m, PostPC& pc) {
  ui.t += dt;
  if (ui.savedT > 0) ui.savedT -= dt;
  bool overPanel = m.x >= L.px;
  float dxm = m.x - L.cx, dym = m.y - L.cy;
  bool inDish = !overPanel && dxm * dxm + dym * dym < L.D * L.D && m.x >= 0;
  // cursor velocity in dish units
  if (ui.lastMx >= 0 && dt > 0) {
    float vx = (m.x - ui.lastMx) / dt / L.k, vy = (m.y - ui.lastMy) / dt / L.k;
    float k = 1 - expf(-dt * 25);
    ui.mvx += (vx - ui.mvx) * k; ui.mvy += (vy - ui.mvy) * k;
  }
  ui.lastMx = m.x; ui.lastMy = m.y;
  if (m.lPressed) ui.lInDish = inDish && !G.ending;  // the click that ends the finale must not start dripping
  if (!m.l) ui.lInDish = false;

  Input in;
  in.inDish = inDish && !G.ending;
  in.mx = (m.x - L.cx) / L.k; in.my = (m.y - L.cy) / L.k;
  in.mvx = clampf(ui.mvx, -4000, 4000); in.mvy = clampf(ui.mvy, -4000, 4000);
  in.lmb = m.l && ui.lInDish; in.lmbPressed = m.lPressed && inDish; in.rmb = m.r && inDish;

  // fixed-step simulation (at most ~0.1 s per frame)
  static float acc = 0;
  acc += std::min(dt, 0.1f);
  const float H = 1.0f / 60.0f;
  // a click on a frame with no sim step (high refresh rates) must wait for the next step, not vanish
  static bool pendPress = false;
  if (in.lmbPressed) pendPress = true;
  if (!in.inDish) pendPress = false;
  while (acc >= H) {
    acc -= H;
    Input si = in;
    si.lmbPressed = pendPress;
    pendPress = false;
    step(G, si, H);
    handleEvents();
    G.ev.clear();
  }
  g_padTarget = G.totalDrips > 0 ? 0.9f : 0.45f;
  g_swell = G.ending ? clampf(G.endingT / 8.0f, 0, 1) * clampf((22 - G.endingT) / 6.0f, 0, 1) : 0.0f;
  updateEffects(dt);

  VB.clear(); VO.clear();
  drawBlobs();
  float fade = 1 - endingFade();
  if (fade > 0.01f) {
    drawPipettes();
    drawCore();
    drawRod();
    drawMote();
    drawEffects();
    drawTitle();
  }
  drawFinale(m);
  if (fade > 0.01f) {
    drawHud(m);
    drawPanel(m, dt);
    drawToasts();
    drawCursor(m, inDish);
  } else ui.hideCursor = false;
  // purchases and distilling happen in the panel, after the sim steps: give their events sound and toasts now
  handleEvents();
  G.ev.clear();
  buildPost(pc, ui.t);
}

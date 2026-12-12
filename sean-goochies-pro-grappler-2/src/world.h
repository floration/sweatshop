// world.h - tuning parameters, upgrades/extras, world objects, rails, the career levels and their meshes.
#pragma once
#include "engine.h"

// ---------------------------------------------------------------- debug parameters
struct Param { const char* name; float v, def, mn, mx, step; const char* fmt; };
enum { P_SPEED, P_PUSH, P_ACCEL, P_TURN, P_BRAKE, P_ROLLFRIC, P_JUMP, P_GRAV, P_AIRSTEER, P_SPINMULT, P_LOCK, P_HOP, P_GFRIC, P_RAILGRAV,
       P_WALLTIME, P_WALLGRAV, P_VENT, P_RAMPBOOST, P_BALANCE, P_FOGNEAR, P_FOGFAR, P_FOV, P_AFFINE, P_JITTER, P_DITHER, P_COUNT };
static Param prm[P_COUNT] = {
    { "move speed",      9.0f,  9.0f, 0.5f, 40.0f, 0.5f,  "%.1f m/s" },
    { "push speed (W)", 13.0f, 13.0f, 0.5f, 60.0f, 0.5f,  "%.1f m/s" },
    { "accel time",      2.0f,  2.0f, 0.05f, 6.0f, 0.05f, "%.2f s" },
    { "turn speed",    110.0f, 110.0f, 10.0f, 720.0f, 5.0f, "%.0f deg/s" },
    { "brake to stop",   0.5f,  0.5f, 0.05f, 5.0f, 0.05f, "%.2f s" },
    { "roll friction",   1.5f,  1.5f, 0.0f, 20.0f, 0.1f,  "%.1f m/s2" },
    { "jump height",     1.2f,  1.2f, 0.1f, 8.0f, 0.05f,  "%.2f m" },
    { "gravity",        22.0f, 22.0f, 2.0f, 80.0f, 0.5f,  "%.1f m/s2" },
    { "air steer",       0.05f, 0.05f, 0.0f, 1.0f, 0.05f, "%.2f" },
    { "air spin (Q/E)",  3.0f,  3.0f, 0.5f, 10.0f, 0.25f, "x%.2f" },
    { "grind lock range",0.5f,  0.5f, 0.2f, 6.0f, 0.1f,   "%.1f m" },
    { "grind hop height",1.2f,  1.2f, 0.1f, 6.0f, 0.05f,  "%.2f m" },
    { "grind friction",  0.0f,  0.0f, 0.0f, 10.0f, 0.1f,  "%.1f m/s2" },
    { "rail gravity",    0.5f,  0.5f, 0.0f, 2.0f, 0.05f,  "x%.2f" },
    { "wallride time",   6.0f,  6.0f, 0.1f, 20.0f, 0.1f,  "%.1f s" },
    { "wallride gravity",0.25f, 0.25f, 0.0f, 1.0f, 0.05f, "x%.2f" },
    { "vent height",     9.0f,  9.0f, 0.5f, 40.0f, 0.5f,  "%.1f m" },
    { "ramp boost",      1.8f,  1.8f, 1.0f, 5.0f, 0.1f,   "x%.1f" },
    { "balance wobble",  1.0f,  1.0f, 0.0f, 4.0f, 0.1f,   "x%.1f" },
    { "fog start",       0.0f,  0.0f, 0.0f, 200.0f, 0.5f, "%.1f m" },
    { "fog distance",   60.0f, 60.0f, 2.0f, 200.0f, 0.5f, "%.1f m" },
    { "fov",            80.0f, 80.0f, 30.0f, 130.0f, 1.0f, "%.0f deg" },
    { "affine warp",     1.0f,  1.0f, 0.0f, 1.0f, 0.05f,  "%.2f" },
    { "vertex snap",     1.0f,  1.0f, 0.0f, 4.0f, 1.0f,   "%.0f px" },
    { "dither",          1.0f,  1.0f, 0.0f, 1.0f, 1.0f,   "%.0f" },
};
// gameplay reads the effective values: debug value x skate shop upgrades x extras
static float g_eff[P_COUNT];
#define PV(i) g_eff[i]
static char g_cfgPath[MAX_PATH];
static void saveCfg() {
    FILE* f = fopen(g_cfgPath, "w"); if (!f) return;
    for (int i = 0; i < P_COUNT; i++) fprintf(f, "%s=%g\n", prm[i].name, prm[i].v);
    fclose(f);
}
static void loadCfg() {
    FILE* f = fopen(g_cfgPath, "r"); if (!f) return; char line[256];
    while (fgets(line, sizeof line, f)) {
        char* eq = strchr(line, '='); if (!eq) continue; *eq = 0;
        for (int i = 0; i < P_COUNT; i++) if (!strcmp(line, prm[i].name)) prm[i].v = clampf((float)atof(eq + 1), prm[i].mn, prm[i].mx);
    }
    fclose(f);
}

// ---------------------------------------------------------------- skate shop upgrades and extras
enum { U_SPEED, U_ACCEL, U_JUMP, U_SPIN, U_BALANCE, U_COUNT };
static const char* upName[U_COUNT] = { "SPEED", "ACCEL", "JUMP", "SPIN", "BALANCE" };
static const char* upDesc[U_COUNT] = { "+6% roll and push speed", "get up to speed 12% faster", "+8% jump and hop height", "+6% turn and air spin", "steadier grinds and manuals" };
static const int UP_MAX = 5;
static int upCost(int lvl) { return 400 + 350 * lvl; }
enum { X_MOON, X_TURBO, X_BALANCE, X_ENDLESS, X_NOFOG, X_MAXPSX, X_COUNT };
static const char* extraName[X_COUNT] = { "MOON GRAVITY", "TURBO", "PERFECT BALANCE", "ENDLESS WALLRIDE", "NO FOG", "MAX PSX" };
static const char* extraDesc[X_COUNT] = { "gravity x0.4", "speed x1.5", "never fall off grinds or manuals", "wallrides never end", "fog pushed way back", "extra wobble and warp" };
static int g_up[U_COUNT]; static bool g_extra[X_COUNT];
static void computeEff() {
    for (int i = 0; i < P_COUNT; i++) g_eff[i] = prm[i].v;
    float s = 1 + 0.06f * g_up[U_SPEED]; g_eff[P_SPEED] *= s; g_eff[P_PUSH] *= s;
    g_eff[P_ACCEL] *= 1 - 0.12f * g_up[U_ACCEL];
    float o = 1 + 0.08f * g_up[U_JUMP]; g_eff[P_JUMP] *= o; g_eff[P_HOP] *= o;
    float t = 1 + 0.06f * g_up[U_SPIN]; g_eff[P_TURN] *= t; g_eff[P_SPINMULT] *= t;
    g_eff[P_BALANCE] *= 1 - 0.13f * g_up[U_BALANCE]; g_eff[P_LOCK] *= 1 + 0.06f * g_up[U_BALANCE];
    if (g_extra[X_MOON]) g_eff[P_GRAV] *= 0.4f;
    if (g_extra[X_TURBO]) { g_eff[P_SPEED] *= 1.5f; g_eff[P_PUSH] *= 1.5f; }
    if (g_extra[X_BALANCE]) { g_eff[P_LOCK] *= 2.0f; g_eff[P_BALANCE] = 0; }
    if (g_extra[X_ENDLESS]) { g_eff[P_WALLTIME] = 9999; g_eff[P_WALLGRAV] = 0; }
    if (g_extra[X_NOFOG]) { g_eff[P_FOGNEAR] = 60; g_eff[P_FOGFAR] = 140; }
    if (g_extra[X_MAXPSX]) { g_eff[P_JITTER] = std::max(g_eff[P_JITTER], 2.0f); g_eff[P_AFFINE] = 1; }
    g_fx[1] = g_eff[P_AFFINE]; g_fx[2] = g_eff[P_JITTER]; g_fx[3] = g_eff[P_DITHER];
}

// ---------------------------------------------------------------- world objects
// Boxes: 0 ledge (metal coping), 1 straight rail, 2 hazard box, 3 building, 4 high wall, 5 air vent, 6 kicker ramp (rises along +ax)
enum { K_LEDGE, K_RAIL, K_BOX, K_BUILDING, K_WALL, K_VENT, K_RAMP };
struct Obj { float cx, cz, y1, hl, hw, ang; int kind; int id; float tr, tg, tb; };
// Grindable polylines. Box top edges and straight rails become 2-point rails each frame; loops/coasters/sky rails are long ones.
enum { R_LEDGE, R_RAIL, R_BOX, R_ROOF, R_WALLTOP, R_LOOP, R_COASTER, R_SKY, R_CURVY };
static const char* railName[] = { "50-50", "RAIL GRIND", "BOX GRIND", "ROOF GRIND", "WALL GRIND", "LOOP GRIND", "COASTER GRIND", "SKY RAIL", "S-RAIL" };
struct Rail { std::vector<V3> p; std::vector<float> cum; float len; bool closed, posts; int id, kind; V3 tint; };
static void finishRail(Rail& r) {
    size_t n = r.p.size(), segs = r.closed ? n : n - 1; r.cum.assign(segs + 1, 0);
    for (size_t i = 0; i < segs; i++) r.cum[i + 1] = r.cum[i] + len(r.p[(i + 1) % n] - r.p[i]);
    r.len = r.cum[segs];
}
static void evalRail(const Rail& r, float s, V3& pos, V3& tan) {
    size_t n = r.p.size(), segs = r.closed ? n : n - 1;
    if (r.closed) { s = fmodf(s, r.len); if (s < 0) s += r.len; } else s = clampf(s, 0, r.len);
    size_t i = 0; while (i + 1 < segs && r.cum[i + 1] < s) i++;
    V3 a = r.p[i], b = r.p[(i + 1) % n]; float sl = r.cum[i + 1] - r.cum[i], u = sl > 1e-5f ? (s - r.cum[i]) / sl : 0;
    pos = a + (b - a) * u; tan = norm(b - a);
}
static void axes(const Obj& o, V3& ax, V3& az) { ax = v3(cosf(o.ang), 0, sinf(o.ang)); az = v3(-sinf(o.ang), 0, cosf(o.ang)); }
static bool solidBox(int k) { return k == K_LEDGE || k == K_BOX || k == K_BUILDING || k == K_WALL; }

// ---------------------------------------------------------------- career levels
enum { G_SCORE, G_COMBO, G_SPIN, G_GRIND, G_WALL, G_SKATE };
struct Goal { int type; float v; int cash; const char* label; };
struct Level {
    const char* name; const char* sub; float mapX, mapZ; int need; V3 tint; V3 spawn; float spawnYaw; Goal goals[5];
    std::vector<Obj> objs; std::vector<Rail> rails; V3 letters[5]; V3 center; int seed; int nextRailId;
};
static const int NLEV = 5, TESTLV = NLEV;   // career levels, then the test level (main menu > TEST LEVEL)
static Level g_lv[NLEV + 1];
static int g_cur = 0;
static Level* g_build;
static const float CELL = 24.0f;

static void addObj(int kind, float x, float z, float h, float hl, float hw, float angDeg, float tr = 1, float tg = 1, float tb = 1) {
    Obj o = { x, z, h, hl, hw, angDeg * PI / 180.0f, kind, (int)g_build->objs.size() + 1, tr, tg, tb }; g_build->objs.push_back(o);
}
static Rail makeRail(int kind, bool closed, bool posts, int id) {
    Rail r; r.kind = kind; r.closed = closed; r.posts = posts; r.id = id; r.len = 0;
    r.tint = kind == R_LOOP ? v3(0.6f, 0.8f, 1.0f) : kind == R_COASTER ? v3(1.0f, 0.5f, 0.45f) : kind == R_SKY ? v3(1.0f, 0.9f, 0.5f) : v3(0.7f, 1.0f, 0.7f);
    return r;
}
static Rail loopRail(int id, float cx, float cz, float rx, float rz, float y, float wobble) {
    Rail r = makeRail(R_LOOP, true, true, id);
    for (int i = 0; i < 40; i++) { float a = i * 2 * PI / 40; r.p.push_back(v3(cx + rx * cosf(a), y + wobble * sinf(a * 3), cz + rz * sinf(a))); }
    finishRail(r); return r;
}
static Rail skyRail(int id, V3 a, V3 b) {
    Rail r = makeRail(R_SKY, false, false, id);
    for (int i = 0; i <= 12; i++) { float t = i / 12.0f; V3 p = a + (b - a) * t; p.y -= sinf(t * PI) * 0.6f; r.p.push_back(p); }   // a little sag
    finishRail(r); return r;
}
static void addRail(const Rail& r) { g_build->rails.push_back(r); }
static int nextId() { return g_build->nextRailId--; }

static void buildPlaza() {
    addObj(K_LEDGE,   3.0f, 14.0f, 0.50f, 6.0f, 0.30f, 90);
    addObj(K_LEDGE,  -3.5f, 16.0f, 0.40f, 7.0f, 0.35f, 90, 1.0f, 0.55f, 0.5f);
    addObj(K_RAIL,    0.0f, 34.0f, 0.70f, 7.0f, 0.04f, 70);
    addObj(K_BOX,    10.0f, 30.0f, 0.60f, 2.0f, 2.0f, 0);
    addObj(K_RAIL,    0.0f, 48.0f, 0.85f, 10.0f, 0.04f, 0);
    addObj(K_BOX,   -11.0f, 26.0f, 0.90f, 3.0f, 3.0f, 15);
    addObj(K_LEDGE,  12.0f, 12.0f, 1.00f, 5.0f, 0.40f, 60, 0.6f, 0.75f, 1.0f);
    addObj(K_LEDGE,  -8.0f, 44.0f, 0.55f, 9.0f, 0.30f, 135);
    addObj(K_LEDGE,   0.0f, -10.0f, 0.30f, 8.0f, 0.25f, 0, 1.0f, 0.9f, 0.45f);
    addObj(K_RAIL,  -14.0f, 6.0f, 0.60f, 8.0f, 0.04f, 90);
    addObj(K_LEDGE,  20.0f, 30.0f, 0.45f, 10.0f, 0.30f, 90);
    addObj(K_RAIL,   23.0f, 30.0f, 0.65f, 10.0f, 0.04f, 90);
    addObj(K_RAMP,    0.0f, 26.0f, 1.00f, 2.0f, 1.5f, 90);
    addObj(K_RAMP,   32.0f, -4.0f, 1.10f, 2.0f, 1.5f, 90);
    addObj(K_RAMP,  -15.0f, -25.0f, 1.20f, 2.5f, 1.5f, 0);
    addObj(K_RAMP,    6.0f, -13.0f, 1.00f, 2.0f, 1.5f, -90);
    addObj(K_WALL,   34.0f, 20.0f, 4.5f, 18.0f, 0.3f, 90, 0.95f, 0.9f, 0.85f);
    addObj(K_WALL,  -30.0f, -20.0f, 4.0f, 14.0f, 0.3f, 30);
    addObj(K_WALL,   20.0f, 62.0f, 5.0f, 10.0f, 0.3f, 0, 0.85f, 0.85f, 1.0f);
    addObj(K_BUILDING, -48.0f, 30.0f, 6.0f, 5.0f, 5.0f, 0, 0.9f, 0.85f, 0.8f);
    addObj(K_BUILDING, -48.0f, 52.0f, 7.5f, 5.0f, 5.0f, 0, 0.75f, 0.8f, 0.95f);
    addObj(K_BUILDING, -68.0f, 42.0f, 5.0f, 4.0f, 6.0f, 0, 0.95f, 0.8f, 0.75f);
    addObj(K_BUILDING,  40.0f, 50.0f, 14.0f, 6.0f, 8.0f, 0, 0.8f, 0.8f, 0.8f);
    addObj(K_VENT,   12.0f, 40.0f, 0.06f, 1.0f, 1.0f, 0);
    addObj(K_VENT,  -36.0f, 30.0f, 0.06f, 1.0f, 1.0f, 0);
    addObj(K_VENT,  -48.0f, 64.0f, 0.06f, 1.0f, 1.0f, 0);
    addObj(K_VENT,   -6.0f, 4.0f, 0.06f, 1.0f, 1.0f, 0);
    addRail(loopRail(nextId(), -26, 12, 7, 7, 0.75f, 0.0f));
    addRail(loopRail(nextId(), 26, -12, 11, 6, 0.7f, 0.25f));
    { Rail r = makeRail(R_COASTER, false, true, nextId());
      for (int i = 0; i <= 220; i++) { float t = i * 0.5f; float s = sinf(PI * t / 27.5f); r.p.push_back(v3(6 + 9 * sinf(t / 18.0f), 0.7f + 3.2f * s * s, -18 - t)); }
      finishRail(r); addRail(r); }
    { Rail r = makeRail(R_CURVY, false, true, nextId());
      for (int i = 0; i <= 60; i++) { float t = i * 0.5f; r.p.push_back(v3(-8 + 5 * sinf(t / 5.0f), 0.7f + 0.25f * sinf(t / 3.0f), 56 + t)); }
      finishRail(r); addRail(r); }
    addRail(skyRail(nextId(), v3(-48, 6.6f, 34), v3(-48, 8.1f, 48)));
    addRail(skyRail(nextId(), v3(-52, 8.1f, 50), v3(-65, 5.6f, 45)));
    addRail(skyRail(nextId(), v3(-64, 5.6f, 38), v3(-52, 6.6f, 30)));
}
static void buildRooftops() {
    Rng r = { 9001 };
    float cxs[4] = { -27, -9, 9, 27 }, czs[4] = { 12, 30, 48, 66 }, H[4][4], HL[4][4], HW[4][4];
    for (int i = 0; i < 4; i++) for (int j = 0; j < 4; j++) {
        HL[i][j] = r.r(5, 6.5f); HW[i][j] = r.r(5, 6.5f); H[i][j] = r.r(4, 10.5f);
        addObj(K_BUILDING, cxs[i], czs[j], H[i][j], HL[i][j], HW[i][j], 0, r.r(0.7f, 1), r.r(0.7f, 1), r.r(0.7f, 1));
    }
    for (int j = 0; j < 4; j++) for (int i = 0; i < 3; i++) {   // sky rails across the alleys
        float z = czs[j] + r.r(-2, 2);
        addRail(skyRail(nextId(), v3(cxs[i] + HL[i][j] - 1, H[i][j] + 0.6f, z), v3(cxs[i + 1] - HL[i + 1][j] + 1, H[i + 1][j] + 0.6f, z)));
    }
    for (int i = 1; i < 4; i += 2) for (int j = 0; j < 3; j++) {
        float x = cxs[i] + r.r(-2, 2);
        addRail(skyRail(nextId(), v3(x, H[i][j] + 0.6f, czs[j] + HW[i][j] - 1), v3(x, H[i][j + 1] + 0.6f, czs[j + 1] - HW[i][j + 1] + 1)));
    }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) addObj(K_VENT, -18.0f + i * 18, 21.0f + j * 18, 0.06f, 1, 1, 0);
    for (int i = 0; i < 4; i += 2) { float zf = czs[0] - HW[i][0]; addObj(K_RAMP, cxs[i], zf - 6, H[i][0], 6, 2, 90); }   // long ramps onto roofs
    addObj(K_LEDGE, 0, 2, 0.5f, 6, 0.3f, 0); addObj(K_RAIL, -18, 10, 0.7f, 6, 0.04f, 90); addObj(K_RAIL, 18, 10, 0.7f, 6, 0.04f, 90);
    addObj(K_LEDGE, 0, 40, 0.45f, 5, 0.3f, 90); addObj(K_BOX, -18, 39, 0.6f, 1.5f, 1.5f, 0);
}
static void buildCoasters() {
    { Rail r = makeRail(R_COASTER, false, true, nextId());
      for (int i = 0; i <= 240; i++) { float t = i * 0.5f; float s = sinf(PI * t / 30.0f); r.p.push_back(v3(-12 + 6 * sinf(t / 15.0f), 0.7f + 3.5f * s * s, 10 + t)); }
      finishRail(r); addRail(r); }
    { Rail r = makeRail(R_COASTER, true, true, nextId());   // closed three-hump ring
      for (int i = 0; i < 96; i++) { float a = i * 2 * PI / 96; float s = sinf(1.5f * a); r.p.push_back(v3(20 + 16 * cosf(a), 1.2f + 2.8f * s * s, 50 + 16 * sinf(a))); }
      finishRail(r); addRail(r); }
    { Rail r = makeRail(R_COASTER, false, true, nextId());   // helix, two turns up to 8m
      for (int i = 0; i <= 80; i++) { float a = i * 4 * PI / 80; r.p.push_back(v3(-30 + 9 * cosf(a), 0.8f + 7.2f * i / 80.0f, 60 + 9 * sinf(a))); }
      finishRail(r); addRail(r); }
    addRail(loopRail(nextId(), 10, 15, 6, 6, 0.8f, 0.2f));
    addRail(loopRail(nextId(), -35, 25, 5, 7, 0.7f, 0.0f));
    addObj(K_RAMP, -12, 3, 1.0f, 2, 1.5f, 90); addObj(K_RAMP, 20, 30, 1.2f, 2, 1.5f, 90); addObj(K_RAMP, -21, 54, 1.0f, 2, 1.5f, 90);
    addObj(K_VENT, -14, 60, 0.06f, 1, 1, 0); addObj(K_VENT, 20, 50, 0.06f, 1, 1, 0); addObj(K_VENT, 4, 30, 0.06f, 1, 1, 0);
    addObj(K_LEDGE, 6, 6, 0.5f, 6, 0.3f, 90, 1, 0.55f, 0.5f); addObj(K_LEDGE, -4, 40, 0.6f, 7, 0.3f, 20); addObj(K_BOX, 32, 20, 0.7f, 2.5f, 2.5f, 10);
    addObj(K_WALL, 42, 50, 4.5f, 16, 0.3f, 90); addObj(K_BUILDING, -48, 40, 7, 6, 6, 0, 0.9f, 0.8f, 0.7f);
}
static void buildWallCity() {
    Rng r = { 777 };
    for (int gx = -3; gx <= 3; gx++) for (int gz = 0; gz <= 5; gz++) {
        if (r.f() > 0.55f) continue;
        float c = r.r(0.75f, 1.0f);
        addObj(K_WALL, gx * 14 + r.r(-2, 2), gz * 14 + 10.0f, r.r(3, 6), r.r(5, 9), 0.3f, r.f() < 0.5f ? 0.0f : 90.0f, c, c * r.r(0.85f, 1), c * r.r(0.8f, 1));
    }
    for (int i = 0; i < 8; i++) addObj(K_RAMP, r.r(-40, 40), r.r(5, 80), r.r(1.0f, 1.4f), 2, 1.5f, (float)((int)(r.f() * 4) * 90));
    for (int i = 0; i < 6; i++) addObj(K_VENT, r.r(-40, 40), r.r(5, 80), 0.06f, 1, 1, 0);
    for (int i = 0; i < 8; i++) addObj(K_RAIL, r.r(-40, 40), r.r(5, 80), r.r(0.5f, 0.9f), r.r(4, 8), 0.04f, r.r(0, 180));
    addRail(loopRail(nextId(), -25, 30, 6, 6, 0.8f, 0.0f));
    addRail(loopRail(nextId(), 25, 55, 7, 5, 0.9f, 0.3f));
    addRail(loopRail(nextId(), 0, 75, 8, 8, 1.0f, 0.4f));
    for (int k = 0; k < 2; k++) {
        Rail rl = makeRail(R_CURVY, false, true, nextId()); float x0 = k ? 30.0f : -30.0f;
        for (int i = 0; i <= 60; i++) { float t = i * 0.5f; rl.p.push_back(v3(x0 + 4 * sinf(t / 4.0f), 0.7f, 5 + t * 2)); }
        finishRail(rl); addRail(rl);
    }
}
static void buildTheLoop() {
    V3 c = v3(0, 0, 40);
    float rr[5] = { 8, 14, 20, 26, 32 }, yy[5] = { 0.8f, 3, 6, 9, 0.9f }, wob[5] = { 0, 0.3f, 0, 0.5f, 0.2f };
    for (int k = 0; k < 5; k++) addRail(loopRail(nextId(), c.x, c.z, rr[k], rr[k], yy[k], wob[k]));
    addObj(K_BUILDING, c.x, c.z, 12, 4, 4, 45, 0.8f, 0.8f, 0.9f);
    for (int k = 0; k < 3; k++) for (int j = 0; j < 3; j++) {   // radial sky rails up the rings
        float a = k * 1.3f + j * 2 * PI / 3;
        addRail(skyRail(nextId(), v3(c.x + cosf(a) * rr[k], yy[k] + 0.3f, c.z + sinf(a) * rr[k]), v3(c.x + cosf(a) * rr[k + 1], yy[k + 1] + 0.3f, c.z + sinf(a) * rr[k + 1])));
    }
    for (int k = 0; k < 4; k++) for (int j = 0; j < 4; j++) { float a = j * PI / 2 + k * 0.4f, r = 11.0f + k * 6; addObj(K_VENT, c.x + cosf(a) * r, c.z + sinf(a) * r, 0.06f, 1, 1, 0); }
    for (int j = 0; j < 6; j++) { float a = j * PI / 3 + 0.2f, r = 37; addObj(K_RAMP, c.x + cosf(a) * r, c.z + sinf(a) * r, 1.2f, 2, 1.5f, atan2f(-sinf(a), -cosf(a)) * 180 / PI); }
    addObj(K_LEDGE, 0, 2, 0.5f, 6, 0.3f, 0, 1, 0.9f, 0.45f);
}

static void initLevels() {
    struct Meta { const char* name; const char* sub; float mx, mz; int need; V3 tint; V3 spawn; int seed; Goal g[5]; };
    static const Meta meta[NLEV] = {
        { "CONCRETE PLAZA", "SOUTH VOID",   -28, 12, 0,  { 0.9f, 0.9f, 0.8f }, { 0, 0, 0 }, 77,
          { { G_SCORE, 10000, 300, "HIGH SCORE 10,000" }, { G_SCORE, 30000, 500, "PRO SCORE 30,000" }, { G_SKATE, 0, 500, "COLLECT S-K-A-T-E" }, { G_SPIN, 360, 300, "LAND A 360" }, { G_GRIND, 15, 300, "GRIND 15M IN ONE GO" } } },
        { "ROOFTOPS", "UPTOWN",             -8, 18, 3,  { 0.6f, 0.8f, 1.0f }, { 0, 0, -6 }, 1234,
          { { G_SCORE, 15000, 300, "HIGH SCORE 15,000" }, { G_SCORE, 40000, 500, "PRO SCORE 40,000" }, { G_SKATE, 0, 500, "COLLECT S-K-A-T-E" }, { G_COMBO, 6, 400, "HIT A x6 COMBO" }, { G_WALL, 1.0f, 400, "WALLRIDE FOR 1 SECOND" } } },
        { "COASTER YARD", "THE FAIRGROUND",  4, 2, 7,   { 1.0f, 0.5f, 0.45f }, { 0, 0, 0 }, 4321,
          { { G_SCORE, 20000, 400, "HIGH SCORE 20,000" }, { G_SCORE, 60000, 600, "PRO SCORE 60,000" }, { G_SKATE, 0, 500, "COLLECT S-K-A-T-E" }, { G_GRIND, 60, 500, "GRIND 60M IN ONE GO" }, { G_SPIN, 720, 500, "LAND A 720" } } },
        { "WALL CITY", "THE MAZE",          -18, -4, 11, { 0.85f, 0.45f, 0.35f }, { 0, 0, -10 }, 999,
          { { G_SCORE, 25000, 400, "HIGH SCORE 25,000" }, { G_SCORE, 80000, 700, "SICK SCORE 80,000" }, { G_SKATE, 0, 500, "COLLECT S-K-A-T-E" }, { G_COMBO, 10, 600, "HIT A x10 COMBO" }, { G_WALL, 2.0f, 600, "WALLRIDE FOR 2 SECONDS" } } },
        { "THE LOOP", "END OF THE LINE",     -2, -16, 16, { 0.7f, 1.0f, 0.6f }, { 0, 0, 0 }, 31337,
          { { G_SCORE, 40000, 600, "HIGH SCORE 40,000" }, { G_SCORE, 150000, 1000, "SICK SCORE 150,000" }, { G_SKATE, 0, 600, "COLLECT S-K-A-T-E" }, { G_SPIN, 1080, 800, "LAND A 1080" }, { G_COMBO, 15, 800, "HIT A x15 COMBO" } } },
    };
    void (*builders[NLEV])() = { buildPlaza, buildRooftops, buildCoasters, buildWallCity, buildTheLoop };
    for (int i = 0; i < NLEV; i++) {
        Level& L = g_lv[i]; const Meta& m = meta[i];
        L.name = m.name; L.sub = m.sub; L.mapX = m.mx; L.mapZ = m.mz; L.need = m.need; L.tint = m.tint; L.spawn = m.spawn; L.spawnYaw = 0; L.seed = m.seed;
        for (int k = 0; k < 5; k++) L.goals[k] = m.g[k];
        L.nextRailId = -2; g_build = &L; builders[i]();
        // S-K-A-T-E letters sit on five different rails, about a metre above them
        for (int k = 0; k < 5; k++) {
            const Rail& rl = L.rails[(k * L.rails.size()) / 5 % L.rails.size()]; V3 p, t;
            evalRail(rl, rl.len * (rl.closed ? 0.15f + 0.17f * k : 0.35f + 0.08f * k), p, t); L.letters[k] = p + v3(0, 1.0f, 0);
        }
        V3 c = v3(0, 0, 0); for (auto& o : L.objs) c = c + v3(o.cx, 0, o.cz); L.center = L.objs.empty() ? L.spawn : c * (1.0f / L.objs.size());
    }
    // test level: empty plane (no random filler), a few things to skate, and the floating checker cube (drawn in main)
    Level& T = g_lv[TESTLV]; T.name = "TEST LEVEL"; T.sub = "UV CHECKER CUBE"; T.need = 0; T.tint = v3(1, 1, 1); T.spawn = v3(0, 0, -8); T.spawnYaw = 0; T.seed = 0;
    for (int k = 0; k < 5; k++) { T.goals[k] = { G_SCORE, 0, 0, "" }; T.letters[k] = v3(0, -100, 0); }
    T.nextRailId = -2; g_build = &T;
    addObj(K_LEDGE, -6, 8, 0.5f, 6, 0.3f, 90); addObj(K_RAIL, 6, 8, 0.7f, 6, 0.04f, 90);
    addObj(K_RAMP, 0, -2, 1.0f, 2, 1.5f, 90); addObj(K_VENT, 0, 18, 0.06f, 1, 1, 0);
    addObj(K_WALL, -14, 10, 4, 10, 0.3f, 90); addRail(loopRail(nextId(), 0, 8, 12, 12, 0.8f, 0));
    T.center = v3(0, 0, 8);
}
// the test cube: a checkerboard cube floating at c, tilted and spinning; each face is one quad (no subdivision)
// so affine warping shows in full, and its vertex lighting follows the rotating normals
static void testCubeMesh(V3 c, float half, float t) {
    auto rot = [](V3 v, V3 k, float a) { k = norm(k); return v * cosf(a) + cross(k, v) * sinf(a) + k * (dot(k, v) * (1 - cosf(a))); };
    V3 ex = v3(1, 0, 0), ey = v3(0, 1, 0), ez = v3(0, 0, 1);
    V3 tilt = v3(1, 0, 1); float ta = 0.62f;                                  // fixed rotation (stands on a corner-ish)
    V3 spin = v3(0.2f, 1, 0.35f); float sa = t * 0.8f;                         // plus a constant spin
    auto R = [&](V3 v) { return rot(rot(v, tilt, ta), spin, sa); };
    ex = R(ex); ey = R(ey); ez = R(ez);
    V3 n[6] = { ex, ex * -1, ey, ey * -1, ez, ez * -1 }, a[6] = { ez * -1, ez, ex, ex, ex * -1, ex }, b[6] = { ey, ey, ez * -1, ez, ey, ey };
    float keep = g_quadMax; g_quadMax = 1000;
    for (int i = 0; i < 6; i++) quad(c + n[i] * half - a[i] * half - b[i] * half, a[i] * (2 * half), b[i] * (2 * half), 1.0f / (2 * half), T_CHECKER, v3(1, 1, 1), faceShade(n[i]) * 1.15f, 1.0f);
    g_quadMax = keep;
}

static void cellGen(int cx, int cz, std::vector<Obj>& out, std::vector<Rail>& rails) {
    if (abs(cx) <= 3 && abs(cz) <= 3) return;   // the hand-made area
    if (g_lv[g_cur].seed == 0) return;           // test level: nothing random
    Rng r = { hash3(cx, cz, g_lv[g_cur].seed) | 1 }; r.next(); r.next();
    int n = 1 + (int)(r.f() * 2.6f);
    for (int k = 0; k < n; k++) {
        Obj o = {}; o.id = (int)(hash3(cx, cz, k) & 0x0fffffff) + 1000; o.tr = o.tg = o.tb = 1;
        o.cx = cx * CELL + r.r(-8, 8); o.cz = cz * CELL + r.r(-8, 8); o.ang = r.r(0, PI);
        int rid = -(int)(hash3(cx, cz, k + 100) & 0x3fffffff) - 1000;
        float t = r.f();
        if (t < 0.22f) { o.kind = K_LEDGE; o.hl = r.r(2.5f, 8); o.hw = r.r(0.22f, 0.5f); o.y1 = r.r(0.3f, 0.9f);
            float c = r.f(); if (c < 0.2f) { o.tg = 0.55f; o.tb = 0.5f; } else if (c < 0.3f) { o.tb = 0.45f; o.tg = 0.9f; } else if (c < 0.4f) { o.tr = 0.6f; o.tg = 0.75f; } }
        else if (t < 0.34f) { o.kind = K_RAIL; o.hl = r.r(3, 9); o.hw = 0.04f; o.y1 = r.r(0.45f, 1.0f); }
        else if (t < 0.42f) { o.kind = K_BOX; o.hl = r.r(1.5f, 4); o.hw = r.r(1.5f, 4); o.y1 = r.r(0.4f, 1.2f); }
        else if (t < 0.58f) { o.kind = K_BUILDING; o.hl = r.r(3.5f, 7); o.hw = r.r(3.5f, 7); o.y1 = r.r(5, 16); o.tr = r.r(0.7f, 1); o.tg = r.r(0.7f, 1); o.tb = r.r(0.7f, 1); }
        else if (t < 0.66f) { o.kind = K_WALL; o.hl = r.r(6, 13); o.hw = 0.3f; o.y1 = r.r(3, 5); }
        else if (t < 0.76f) { o.kind = K_RAMP; o.hl = r.r(1.5f, 2.5f); o.hw = r.r(1, 2); o.y1 = r.r(0.7f, 1.4f); }
        else if (t < 0.83f) { o.kind = K_VENT; o.hl = o.hw = 1; o.y1 = 0.06f; }
        else if (t < 0.93f) {   // two buildings with a rail between their roofs
            V3 ax = v3(cosf(o.ang), 0, sinf(o.ang)); float h1 = r.r(4, 9), h2 = r.r(4, 9), s1 = r.r(3.5f, 5), s2 = r.r(3.5f, 5); V3 c = v3(o.cx, 0, o.cz);
            Obj a = o; a.kind = K_BUILDING; a.hl = s1; a.hw = r.r(3.5f, 5); a.y1 = h1; a.cx = c.x - ax.x * (6 + s1); a.cz = c.z - ax.z * (6 + s1); a.tr = r.r(0.7f, 1); a.tb = r.r(0.7f, 1); out.push_back(a);
            Obj b = o; b.kind = K_BUILDING; b.hl = s2; b.hw = r.r(3.5f, 5); b.y1 = h2; b.cx = c.x + ax.x * (6 + s2); b.cz = c.z + ax.z * (6 + s2); b.id += 500000; b.tg = r.r(0.7f, 1); out.push_back(b);
            rails.push_back(skyRail(rid, c - ax * 7.5f + v3(0, h1 + 0.6f, 0), c + ax * 7.5f + v3(0, h2 + 0.6f, 0)));
            continue;
        }
        else { rails.push_back(loopRail(rid, o.cx, o.cz, r.r(4, 8), r.r(4, 8), r.r(0.6f, 1.0f), r.f() < 0.5f ? 0 : r.r(0.1f, 0.5f))); continue; }
        out.push_back(o);
    }
}
static void gather(float x, float z, int radius, std::vector<Obj>& out, std::vector<Rail>& rails) {
    out = g_lv[g_cur].objs; rails = g_lv[g_cur].rails;
    int cx = (int)floorf(x / CELL + 0.5f), cz = (int)floorf(z / CELL + 0.5f);
    for (int j = -radius; j <= radius; j++) for (int i = -radius; i <= radius; i++) cellGen(cx + i, cz + j, out, rails);
}
static void edgesOf(const Obj& o, std::vector<Rail>& out) {
    V3 ax, az; axes(o, ax, az); V3 c = v3(o.cx, o.y1, o.cz);
    auto add = [&](V3 a, V3 b, int id, int kind) { Rail r; r.p = { a, b }; r.closed = false; r.posts = false; r.id = id; r.kind = kind; r.tint = v3(1, 1, 1); finishRail(r); out.push_back(r); };
    if (o.kind == K_RAIL) { add(c - ax * o.hl, c + ax * o.hl, o.id * 8, R_RAIL); return; }
    if (!solidBox(o.kind)) return;
    int kind = o.kind == K_LEDGE ? R_LEDGE : o.kind == K_BOX ? R_BOX : o.kind == K_BUILDING ? R_ROOF : R_WALLTOP;
    V3 p[4] = { c - ax * o.hl - az * o.hw, c + ax * o.hl - az * o.hw, c + ax * o.hl + az * o.hw, c - ax * o.hl + az * o.hw };
    for (int i = 0; i < 4; i++) add(p[i], p[(i + 1) & 3], o.id * 8 + i, kind);
}

// ---------------------------------------------------------------- world meshes
static void objMesh(const Obj& o, int highlightId, float time) {
    V3 ax, az; axes(o, ax, az); V3 c = v3(o.cx, 0, o.cz), tint = v3(o.tr, o.tg, o.tb), metal = v3(1, 1, 1);
    bool hl = highlightId >= 0 && highlightId / 8 == o.id; float glow = 1.0f + (hl ? 0.6f + 0.3f * sinf(time * 18) : 0);
    switch (o.kind) {
    case K_LEDGE:
        box(c, ax, az, o.hl, o.hw, 0, o.y1, T_LEDGETOP, T_LEDGESIDE, tint, 1.0f, 0.55f);
        for (int s = -1; s <= 1; s += 2) {   // metal coping along the long edges
            float g = (hl && highlightId % 8 == (s < 0 ? 0 : 2)) ? glow : 1.0f;
            box(c + az * (s * (o.hw - 0.03f)), ax, az, o.hl + 0.005f, 0.035f, o.y1 - 0.06f, o.y1 + 0.012f, T_METAL, T_METAL, metal * g, 1.0f, 0.8f);
        }
        break;
    case K_RAIL: {
        box(c, ax, az, o.hl, o.hw, o.y1 - 0.07f, o.y1, T_METAL, T_METAL, metal * (hl ? glow : 1.0f), 1.0f, 0.7f);
        int posts = std::max(2, (int)ceilf(o.hl * 2 / 3.0f) + 1);
        for (int i = 0; i < posts; i++) { float t = -o.hl + 0.2f + (2 * o.hl - 0.4f) * i / (posts - 1); box(c + ax * t, ax, az, 0.035f, 0.035f, 0, o.y1 - 0.07f, T_METAL, T_METAL, v3(0.7f, 0.7f, 0.75f), 1.0f, 0.5f); }
    } break;
    case K_BOX: box(c, ax, az, o.hl, o.hw, 0, o.y1, T_LEDGETOP, T_HAZARD, tint * (hl ? std::min(glow, 1.3f) : 1.0f), 1.0f, 0.6f); break;
    case K_BUILDING: box(c, ax, az, o.hl, o.hw, 0, o.y1, T_GROUND, T_WINDOWS, tint * (hl ? std::min(glow, 1.3f) : 1.0f), 0.25f, 0.7f); break;
    case K_WALL: box(c, ax, az, o.hl, o.hw, 0, o.y1, T_LEDGETOP, T_BRICK, tint * (hl ? std::min(glow, 1.3f) : 1.0f), 0.5f, 0.6f); break;
    case K_VENT: {
        float pulse = 0.85f + 0.15f * sinf(time * 9 + o.cx);
        box(c, ax, az, o.hl, o.hw, 0, o.y1, T_GRATE, T_METAL, v3(0.8f, 0.95f, 1.1f) * pulse, 0.5f / o.hl, 1.0f);
        // hazard frame as four strips around the grate (never under it, so nothing overlaps)
        const float fw = 0.15f, fh = 0.035f;
        for (int s = -1; s <= 1; s += 2) {
            box(c + az * (s * (o.hw + fw * 0.5f)), ax, az, o.hl + fw, fw * 0.5f, 0, fh, T_HAZARD, T_HAZARD, v3(1, 1, 1), 1.0f, 1.0f);
            box(c + ax * (s * (o.hl + fw * 0.5f)), ax, az, fw * 0.5f, o.hw, 0, fh, T_HAZARD, T_HAZARD, v3(1, 1, 1), 1.0f, 1.0f);
        }
    } break;
    case K_RAMP: {
        V3 up = v3(0, 1, 0), b0 = c - ax * o.hl, b1 = c + ax * o.hl;
        quad(b0 - az * o.hw, ax * (2 * o.hl) + up * o.y1, az * (2 * o.hw), 1.0f, T_LEDGETOP, tint, 0.5f, 1.0f);
        quad(b1 - az * o.hw, az * (2 * o.hw), up * o.y1, 1.0f, T_HAZARD, tint, faceShade(ax), 0.6f);
        for (int s = -1; s <= 1; s += 2) { V3 sd = az * (s * o.hw); tri(b0 + sd, b1 + sd, b1 + sd + up * o.y1, T_LEDGESIDE, tint * faceShade(az * (float)s), 1.0f); }
        bar(b1 - az * o.hw + up * (o.y1 + 0.02f), b1 + az * o.hw + up * (o.y1 + 0.02f), 0.04f, T_METAL, v3(1, 1, 1));
    } break;
    }
}
static void railMesh(const Rail& r, int highlightId, float time) {
    bool hl = r.id == highlightId; V3 tint = r.tint * (hl ? 1.5f + 0.3f * sinf(time * 18) : 1.0f);
    size_t n = r.p.size(), segs = r.closed ? n : n - 1;
    for (size_t i = 0; i < segs; i++) bar(r.p[i], r.p[(i + 1) % n], 0.04f, T_METAL, tint);
    if (!r.posts) return;
    for (float s = 0.3f; s < r.len; s += 3.0f) {
        V3 p, t; evalRail(r, s, p, t); if (p.y < 0.25f) continue;
        box(v3(p.x, 0, p.z), v3(1, 0, 0), v3(0, 0, 1), 0.035f, 0.035f, 0, p.y - 0.08f, T_METAL, T_METAL, v3(0.65f, 0.65f, 0.7f), 1.0f, 0.5f);
    }
}
static void groundMesh(V3 cam, float radius) {
    const float ts = 2.0f; int R = (int)(radius / ts) + 2; int gx = (int)floorf(cam.x / ts), gz = (int)floorf(cam.z / ts);
    for (int dz = -R; dz <= R; dz++) for (int dx = -R; dx <= R; dx++) {
        if (dx * dx + dz * dz > (R + 1) * (R + 1)) continue;
        int ix = gx + dx, iz = gz + dz; float x0 = ix * ts, z0 = iz * ts;
        auto tintAt = [&](int a, int b) { float k = 0.5f * (0.78f + 0.22f * hashf(a, b, 3)); return v3(k, k * 0.99f, k * 0.97f); };
        V3 c00 = tintAt(ix, iz), c10 = tintAt(ix + 1, iz), c11 = tintAt(ix + 1, iz + 1), c01 = tintAt(ix, iz + 1);
        V3 p00 = v3(x0, 0, z0), p10 = v3(x0 + ts, 0, z0), p11 = v3(x0 + ts, 0, z0 + ts), p01 = v3(x0, 0, z0 + ts);
        wvtx(p00, 0, 0, 0, c00); wvtx(p10, 1, 0, 0, c10); wvtx(p11, 1, 1, 0, c11);
        wvtx(p00, 0, 0, 0, c00); wvtx(p11, 1, 1, 0, c11); wvtx(p01, 0, 1, 0, c01);
    }
}
// a letter built out of little cubes from the HUD font, for the floating S-K-A-T-E pickups
static void voxelLetter(char ch, V3 c, float yaw, float px, V3 col) {
    V3 ax = v3(cosf(yaw), 0, sinf(yaw)), az = v3(-sinf(yaw), 0, cosf(yaw));
    int gx = (ch & 15) * fontCW, gy = (ch >> 4) * fontCH;
    for (int y = 0; y < fontCH; y++) for (int x = 0; x < fontCW; x++) {
        if (!g_fontBits[(gy + y) * g_fontW + gx + x]) continue;
        V3 p = c + ax * ((x - fontCW * 0.5f + 0.5f) * px); float py = c.y + (fontCH * 0.5f - y - 0.5f) * px;
        box(v3(p.x, 0, p.z), ax, az, px * 0.5f, px * 0.5f, py - px * 0.5f, py + px * 0.5f, T_FLAT, T_FLAT, col, 1.0f, 1.0f);
    }
}

// ---------------------------------------------------------------- level select models
// a chunky CRT TV on little legs, facing -z (towards the map camera) at yaw 0
static void tvMesh(V3 base, float yaw, float s, bool locked, V3 screenTint, float time, int seed) {
    V3 ax = v3(cosf(yaw), 0, sinf(yaw)), az = v3(-sinf(yaw), 0, cosf(yaw)), up = v3(0, 1, 0);
    auto P = [&](float lx, float ly, float lz) { return base + ax * (lx * s) + az * (lz * s) + up * (ly * s); };
    auto B = [&](float lx, float lz, float hl, float hw, float y0, float y1, int lay, V3 col) { box(P(lx, 0, lz), ax, az, hl * s, hw * s, base.y + y0 * s, base.y + y1 * s, lay, lay, col, 0.5f, 0.8f); };
    V3 body = locked ? v3(0.45f, 0.45f, 0.47f) : v3(0.75f, 0.5f, 0.3f), dark = v3(0.12f, 0.12f, 0.13f);
    // Built so no two faces are near each other in depth: the screen sits in a deep opening of the front frame,
    // with the back of the cabinet a full unit behind it (vertex jitter would make anything flush flicker).
    int lay = locked ? T_METAL : T_LEDGESIDE;
    B(0, 0.9f, 3.0f, 1.2f, 0.4f, 4.8f, lay, body);                                   // cabinet back half (front face at z -0.3)
    B(0, -0.9f, 3.0f, 0.6f, 0.4f, 1.0f, lay, body); B(0, -0.9f, 3.0f, 0.6f, 4.4f, 4.8f, lay, body);   // front frame: bottom, top
    B(-2.8f, -0.9f, 0.2f, 0.6f, 1.0f, 4.4f, lay, body); B(2.2f, -0.9f, 0.8f, 0.6f, 1.0f, 4.4f, lay, body);   // left, right control panel
    B(0, 2.6f, 2.0f, 0.5f, 1.2f, 4.0f, T_FLAT, body * 0.8f);                         // tube housing
    for (int i = 0; i < 4; i++) B((i & 1) ? 2.4f : -2.4f, (i & 2) ? 1.6f : -1.0f, 0.2f, 0.2f, 0, 0.4f, T_FLAT, dark);
    B(2.2f, -1.9f, 0.35f, 0.4f, 3.4f, 4.1f, T_FLAT, v3(0.2f, 0.2f, 0.2f)); B(2.2f, -1.9f, 0.35f, 0.4f, 2.3f, 3.0f, T_FLAT, v3(0.2f, 0.2f, 0.2f));   // knobs
    bar(P(0, 4.8f, 0.8f), P(-2.0f, 7.4f, 1.2f), 0.06f * s, T_METAL, v3(0.9f, 0.9f, 0.9f));                                   // rabbit ears
    bar(P(0, 4.8f, 0.8f), P(2.2f, 7.2f, 1.0f), 0.06f * s, T_METAL, v3(0.9f, 0.9f, 0.9f));
    // the screen: static for locked levels, rolling colour bars for open ones
    if (locked) { g_uo = hashf((int)(time * 30), seed, 1) * 7; g_vo = hashf((int)(time * 30), seed, 2) * 7; }
    else { g_uo = 0; g_vo = fmodf(time * 0.15f + seed * 0.3f, 1.0f); }
    float fl = locked ? 0.42f + 0.12f * hashf((int)(time * 20), seed, 3) : 0.55f;
    quad(P(-2.6f, 1.0f, -1.2f), ax * (4.0f * s), up * (3.4f * s), 1.0f / (4.0f * s), locked ? T_STATIC : T_BARS, locked ? v3(1, 1, 1) : screenTint * 1.2f + v3(0.3f, 0.3f, 0.3f), fl * 2, 1.0f);
    g_uo = g_vo = 0;
}
static void shopMesh(V3 base, float yaw, float s) {
    V3 ax = v3(cosf(yaw), 0, sinf(yaw)), az = v3(-sinf(yaw), 0, cosf(yaw)), up = v3(0, 1, 0);
    auto P = [&](float lx, float ly, float lz) { return base + ax * (lx * s) + az * (lz * s) + up * (ly * s); };
    box(P(0, 0, 0), ax, az, 3 * s, 2.5f * s, base.y, base.y + 4 * s, T_LEDGETOP, T_BRICK, v3(1, 0.9f, 0.85f), 0.5f, 0.7f);
    quad(P(-3.2f, 3.4f, -2.5f), ax * (6.4f * s), up * (0.5f * s) + az * (-1.4f * s), 0.5f, T_HAZARD, v3(1.0f, 0.35f, 0.3f), 0.55f, 1.0f);   // awning
    box(P(0, 0, -2.6f), ax, az, 2.6f * s, 0.12f * s, base.y + 4.2f * s, base.y + 5.6f * s, T_FLAT, T_FLAT, v3(0.85f, 0.15f, 0.12f), 1, 1);   // sign
    // door and shop window stick well out of the wall so jittered vertices can't make them flicker into it
    box(P(-1.4f, 0, -2.8f), ax, az, 0.8f * s, 0.3f * s, base.y, base.y + 2.6f * s, T_FLAT, T_FLAT, v3(0.1f, 0.1f, 0.12f), 1, 1);           // door
    box(P(1.2f, 0, -2.8f), ax, az, 1.2f * s, 0.3f * s, base.y + 1.0f * s, base.y + 2.8f * s, T_FLAT, T_WINDOWS, v3(1, 1, 1), 0.4f, 1);    // window
    box(P(0, 0, 0.6f), ax, az, 2.4f * s, 0.7f * s, base.y + 4.5f * s, base.y + 4.7f * s, T_FLAT, T_FLAT, v3(0.9f, 0.8f, 0.2f), 1, 1);   // giant deck on the roof
    for (int i = 0; i < 4; i++) box(P((i & 1) ? 1.6f : -1.6f, 0, (i & 2) ? 1.0f : 0.2f), ax, az, 0.25f * s, 0.15f * s, base.y + 4.0f * s, base.y + 4.5f * s, T_FLAT, T_FLAT, v3(0.95f, 0.95f, 0.9f), 1, 1);
}
static void backSignMesh(V3 base, float yaw, float s) {
    V3 ax = v3(cosf(yaw), 0, sinf(yaw)), az = v3(-sinf(yaw), 0, cosf(yaw)), up = v3(0, 1, 0);
    auto P = [&](float lx, float ly, float lz) { return base + ax * (lx * s) + az * (lz * s) + up * (ly * s); };
    box(P(0, 0, 0), ax, az, 0.12f * s, 0.12f * s, base.y, base.y + 5.5f * s, T_METAL, T_METAL, v3(0.8f, 0.8f, 0.8f), 1, 0.6f);
    std::vector<V3> outer, inner;
    for (int k = 0; k < 8; k++) { float a = (22.5f + 45 * k) * PI / 180; outer.push_back(P(cosf(a) * 2.2f, 5.8f + sinf(a) * 2.2f, -0.15f)); inner.push_back(P(cosf(a) * 1.9f, 5.8f + sinf(a) * 1.9f, -0.8f)); }
    fan(P(0, 5.8f, -0.15f), outer, v3(0.95f, 0.95f, 0.95f));
    fan(P(0, 5.8f, -0.8f), inner, v3(0.8f, 0.08f, 0.06f));
}
static void ringMesh(V3 c, float r1, float r2, V3 col) {
    for (int k = 0; k < 24; k++) {
        float a0 = k * 2 * PI / 24, a1 = (k + 1) * 2 * PI / 24;
        flatQuad(c + v3(cosf(a0) * r1, 0, sinf(a0) * r1), c + v3(cosf(a0) * r2, 0, sinf(a0) * r2), c + v3(cosf(a1) * r2, 0, sinf(a1) * r2), c + v3(cosf(a1) * r1, 0, sinf(a1) * r1), col);
    }
}
// the dark city map under the level select (roads, parks, water), built once
static std::vector<WV> g_mapMesh;
static void buildMapMesh() {
    std::vector<WV> keep; keep.swap(g_wv);
    Rng r = { 5150 };
    auto coast = [](float z) { return 34 + 6 * sinf(z * 0.13f) + 3 * sinf(z * 0.31f + 1); };
    flatQuad(v3(-80, 0, -50), v3(80, 0, -50), v3(80, 0, 50), v3(-80, 0, 50), v3(0.13f, 0.13f, 0.14f));
    for (float z = -50; z < 50; z += 2.5f) flatQuad(v3(coast(z), 0.01f, z), v3(80, 0.01f, z), v3(80, 0.01f, z + 2.5f), v3(coast(z + 2.5f), 0.01f, z + 2.5f), v3(0.02f, 0.02f, 0.03f));
    for (int i = 0; i < 46; i++) {   // parks
        V3 c = v3(r.r(-75, 40), 0.02f, r.r(-48, 48)); if (c.x > coast(c.z) - 2) continue; float rad = r.r(1.2f, 5);
        std::vector<V3> ring; for (int k = 0; k < 9; k++) { float a = k * 2 * PI / 9, rr = rad * r.r(0.6f, 1.2f); ring.push_back(c + v3(cosf(a) * rr, 0, sinf(a) * rr * 0.8f)); }
        fan(c, ring, v3(0.22f, 0.5f, 0.45f));
    }
    for (int i = 0; i < 30; i++) {   // roads: wandering strips, a few big ones
        bool major = i < 6; float w = major ? 0.45f : r.r(0.15f, 0.3f); V3 col = major ? v3(0.5f, 0.5f, 0.52f) : v3(0.32f, 0.32f, 0.34f);
        V3 p = v3(r.r(-78, 40), major ? 0.035f : 0.03f, r.r(-48, 48)); float a = r.r(0, 2 * PI);
        for (int s = 0; s < 40; s++) {
            a += r.r(-0.35f, 0.35f); V3 q = p + v3(cosf(a), 0, sinf(a)) * 3.0f;
            if (q.x > coast(q.z) || fabsf(q.z) > 52 || q.x < -82) break;
            V3 d = norm(q - p), sd = v3(-d.z, 0, d.x) * w;
            flatQuad(p - sd, q - sd, q + sd, p + sd, col); p = q;
        }
    }
    for (int i = 0; i < 70; i++) {   // little grey blocks
        V3 c = v3(r.r(-78, 40), 0.045f, r.r(-48, 48)); if (c.x > coast(c.z) - 1) continue; float s = r.r(0.4f, 1.0f);
        flatQuad(c + v3(-s, 0, -s * 0.6f), c + v3(s, 0, -s * 0.6f), c + v3(s, 0, s * 0.6f), c + v3(-s, 0, s * 0.6f), v3(0.4f, 0.4f, 0.42f));
    }
    g_mapMesh.swap(g_wv); g_wv.swap(keep);
}

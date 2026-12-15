// levels.h - the twelve benches. Each has a build function and a known solution (used by the self-test, which checks
// every bench is unsolved at the start and solved by its solution). Sensors that must catch a specific colour or a
// refracted beam are placed by tracing the solution itself, so the geometry always agrees with the optics.
#pragma once
#include "world.h"

static int addo(World& w, const Obj& o) { w.objs.push_back(o); return (int)w.objs.size() - 1; }
static Obj mkLamp(float x, float y, float angDeg, int type, float wOrSpread, float bright, float lam = 0) {
    Obj o; o.kind = K_LAMP; o.pos = P(x, y); o.ang = angDeg * DEG; o.lampType = type; if (type == L_CONE) o.spread = wOrSpread * DEG; else o.a = type == L_LASER ? 0.14f : wOrSpread; o.bright = bright; o.lam = lam; return o;
}
static Obj mkSensor(float x, float y, int need, float thr, int flags = 0) { Obj o; o.kind = K_SENSOR; o.pos = P(x, y); o.need = need; o.thr = thr; o.flags = flags; o.pr = 0.4f; return o; }
static Obj mkWall(float x0, float y0, float x1, float y1) { Obj o; o.kind = K_RECT; o.mat = MT_WALL; o.pos = P((x0 + x1) * 0.5f, (y0 + y1) * 0.5f); o.a = x1 - x0; o.b = y1 - y0; return o; }
static Obj mkRect(float cx, float cy, float w, float h, float angDeg, int mat) { Obj o; o.kind = K_RECT; o.mat = mat; o.pos = P(cx, cy); o.a = w; o.b = h; o.ang = angDeg * DEG; return o; }
static Obj mkLens(float x, float y, float angDeg, float D, float T, float sign = 1) { Obj o; o.kind = K_LENS; o.mat = MT_GLASS; o.pos = P(x, y); o.ang = angDeg * DEG; o.a = D; o.b = T; o.c = sign; return o; }
static Obj mkPrism(float x, float y, float angDeg, float side, int mat = MT_FLINT) { Obj o; o.kind = K_PRISM; o.mat = mat; o.pos = P(x, y); o.ang = angDeg * DEG; o.a = side; return o; }
static Obj mkTank(float cx, float bottom, float w, float h, float level, int liquid) { Obj o; o.kind = K_TANK; o.mat = liquid; o.liquid = liquid; o.pos = P(cx, bottom); o.a = w; o.b = h; o.level = level; o.lmin = 0.3f; o.lmax = h - 0.3f; return o; }
static Obj mkIce(float cx, float bottom, float w, float h, float thr) { Obj o; o.kind = K_ICE; o.mat = MT_ICE; o.pos = P(cx, bottom); o.a = w; o.b = h; o.thr = thr; return o; }
static Obj mkCandle(float cx, float bottom, float h, float thr) { Obj o; o.kind = K_CANDLE; o.mat = MT_WALL; o.pos = P(cx, bottom); o.a = h; o.thr = thr; return o; }
static Obj mkFilter(float x, float y, float lo, float hi) { Obj o = mkRect(x, y, 0.22f, 1.7f, 0, MT_FILTER); o.lo = lo; o.hi = hi; return o; }
static Obj mv(Obj o, float x0, float y0, float x1, float y1, bool rot) { o.flags |= F_MOVE | (rot ? F_ROT : 0); o.bmin = P(x0, y0); o.bmax = P(x1, y1); return o; }
static Obj rt(Obj o) { o.flags |= F_ROT; return o; }

static float probeLux(World& w, int oi) {
    w.build(); View v = { 0, 0, 1, 0, false }; std::vector<c3> pv; w.traceAll(v, nullptr, pv); int p = w.objs[oi].probe; if (p < 0) return 0; c3 c = pv[p]; return (c.r + c.g + c.b) / 3;
}
// tries positions along a line (and optionally angles) for object oi, keeps the one that lights probe object target best
static void bestPlace(World& w, int oi, v2 a, v2 b, int steps, int target, float ang0 = 0, float ang1 = 0, int asteps = 1) {
    float best = -1; v2 bp = w.objs[oi].pos; float ba = w.objs[oi].ang;
    for (int i = 0; i <= steps; i++) for (int k = 0; k < asteps; k++) {
        w.objs[oi].pos = lerpv(a, b, steps ? (float)i / steps : 0); w.objs[oi].ang = (asteps > 1 ? lerpf(ang0, ang1, (float)k / (asteps - 1)) : ang0) * DEG;
        float l = probeLux(w, target); if (l > best) { best = l; bp = w.objs[oi].pos; ba = w.objs[oi].ang; }
    }
    w.objs[oi].pos = bp; w.objs[oi].ang = ba;
}
static int findKind(World& w, int kind, int nth = 0) { for (int i = 0; i < (int)w.objs.size(); i++) if (w.objs[i].kind == kind && nth-- == 0) return i; return -1; }
static int findFlag(World& w, int kind, int flag, int nth = 0) { for (int i = 0; i < (int)w.objs.size(); i++) if (w.objs[i].kind == kind && (w.objs[i].flags & flag) && nth-- == 0) return i; return -1; }
static v2 landY(World& w, v2 o, float angDeg, float lam, float y) { w.build(); std::vector<v2> p = w.path(o, dirOf(angDeg * DEG), lam); v2 r = p.back(); crossY(p, y, r); return r; }

// ---------------------------------------------------------------- 1
static void B_first(World& w) {
    addo(w, mkLamp(0.6f, 4, 0, L_BEAM, 1.2f, 1.2f));
    addo(w, mv(mkRect(8, 12, 2.4f, 0.16f, 0, MT_MIRROR), 2, 2, 30, 16, true));
    addo(w, mkSensor(24, 14, NEED_ANY, 0.6f));
    addo(w, mkWall(14, 8, 16, 18));
}
static int S_first(World& w, int) { int m = findKind(w, K_RECT); w.objs[m].pos = P(24, 4); w.objs[m].ang = 45 * DEG; return 0; }

// ---------------------------------------------------------------- 2
static void B_burn(World& w) {
    addo(w, mkLamp(0.6f, 9, 0, L_BEAM, 5, 0.45f));
    addo(w, mv(mkLens(8, 9, 0, 5.6f, 1.1f), 4, 9, 23, 9, false));
    addo(w, mkSensor(27, 9, NEED_ANY, 2.2f));
    addo(w, mkWall(0, 0, 32, 5.6f)); addo(w, mkWall(0, 12.4f, 32, 18));
}
static int S_burn(World& w, int) { bestPlace(w, findKind(w, K_LENS), P(10, 9), P(23, 9), 130, findKind(w, K_SENSOR)); return 0; }

// ---------------------------------------------------------------- 3
static void B_spectrum(World& w) {
    addo(w, mkLamp(0.6f, 5, 0, L_BEAM, 0.35f, 6));
    int pi = addo(w, rt(mkPrism(9, 5, 0, 2.6f)));
    addo(w, mkWall(0, 0, 32, 3.4f)); addo(w, mkWall(0, 3.4f, 5, 4.6f)); addo(w, mkWall(0, 5.4f, 5, 6.6f));
    w.objs[pi].ang = 24.6f * DEG;
    v2 r = landY(w, P(0.6f, 5), 0, 660, 14), b = landY(w, P(0.6f, 5), 0, 440, 14);
    w.objs[pi].ang = 0;
    addo(w, mkSensor(r.x, r.y, NEED_RED, 0.12f)); addo(w, mkSensor(b.x, b.y, NEED_BLUE, 0.12f));
}
static int S_spectrum(World& w, int) { w.objs[findKind(w, K_PRISM)].ang = 24.6f * DEG; return 0; }

// ---------------------------------------------------------------- 4
static void B_stained(World& w) {
    addo(w, mkLamp(0.6f, 3, 20, L_BEAM, 0.8f, 1.4f)); addo(w, mkLamp(0.6f, 15, -20, L_BEAM, 0.8f, 1.4f)); addo(w, mkLamp(31.4f, 14, 180, L_BEAM, 0.8f, 1.4f));
    addo(w, mv(mkFilter(6, 16.6f, 600, 700), 1, 1, 31, 17, true)); addo(w, mv(mkFilter(8, 16.6f, 495, 570), 1, 1, 31, 17, true));
    addo(w, mv(mkFilter(10, 16.6f, 400, 490), 1, 1, 31, 17, true)); addo(w, mv(mkFilter(12, 16.6f, 515, 700), 1, 1, 31, 17, true));
    addo(w, mkSensor(17.08f, 9, NEED_MAGENTA, 0.15f)); addo(w, mkSensor(25, 14, NEED_GREEN, 0.15f));
}
static int S_stained(World& w, int) {
    w.objs[findKind(w, K_RECT, 0)].pos = P(6, 4.97f); w.objs[findKind(w, K_RECT, 2)].pos = P(6, 13.03f); w.objs[findKind(w, K_RECT, 1)].pos = P(28, 14); return 0;
}

// ---------------------------------------------------------------- 5
static void B_deep(World& w) {
    addo(w, mkWall(12.5f, 16.5f, 27.5f, 18)); addo(w, mkWall(0, 17.2f, 32, 18));
    Obj t = mkTank(20, 16.5f, 14, 6.5f, 1.0f, MT_WATER); t.flags |= F_LEVEL; t.lmin = 0.4f; t.lmax = 6.0f; t.wind = 0.25f; int ti = addo(w, t);
    addo(w, mkLamp(5, 1, 50, L_BEAM, 0.6f, 2)); addo(w, mkLamp(31, 6, 145, L_BEAM, 0.6f, 2));
    w.objs[ti].level = 4.2f; v2 a = landY(w, P(5, 1), 50, 550, 16.1f), b = landY(w, P(31, 6), 145, 550, 16.1f); w.objs[ti].level = 1.0f;
    addo(w, mkSensor(a.x, a.y, NEED_ANY, 0.7f)); addo(w, mkSensor(b.x, b.y, NEED_ANY, 0.7f));
}
static int S_deep(World& w, int) { w.objs[findKind(w, K_TANK)].level = 4.2f; return 0; }

// ---------------------------------------------------------------- 6
static void B_candle(World& w) {
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkLamp(8, 0.5f, 90, L_BEAM, 4.4f, 0.7f));
    addo(w, mv(mkLens(3, 7, 90, 4.8f, 1.0f), 3, 3, 13, 9, false));
    addo(w, mkCandle(8, 16.8f, 1.6f, 3.0f));
    addo(w, mkWall(14, 9.5f, 26, 10.2f)); addo(w, mkWall(14, 10.2f, 14.6f, 13.5f)); addo(w, mkWall(25.4f, 10.2f, 26, 16.8f));
    addo(w, mkSensor(22, 15.3f, NEED_ANY, 0.08f));
}
static int S_candle(World& w, int) { bestPlace(w, findKind(w, K_LENS), P(8, 3), P(8, 9), 60, findKind(w, K_CANDLE), 90); return 0; }

// ---------------------------------------------------------------- 7
static void B_thaw(World& w) {
    addo(w, mkWall(0, 16.5f, 32, 18));
    addo(w, mkLamp(22, 0.5f, 90, L_BEAM, 3.0f, 0.7f));
    addo(w, mkWall(11.5f, 9, 14.5f, 9.6f));
    int ti = addo(w, mkTank(12, 16.5f, 6, 5, 0, MT_WATER));
    Obj ic = mkIce(13, 9, 2.4f, 1.8f, 1.4f); ic.link = ti; ic.waterPerMelt = 3.2f; addo(w, ic);
    addo(w, mkLamp(1, 5, 40, L_LASER, 0, 6, 532));
    addo(w, mv(mkRect(28, 13, 2.6f, 0.16f, 0, MT_MIRROR), 15, 2, 30, 15, true));
    addo(w, mv(mkLens(18, 14, 0, 3.6f, 0.9f), 15, 2, 30, 15, true));
    w.objs[ti].level = 3.2f; v2 g = landY(w, P(1, 5), 40, 532, 16.1f); w.objs[ti].level = 0;
    addo(w, mkSensor(g.x, g.y, NEED_GREEN, 0.3f));
}
static int S_thaw(World& w, int) {
    int m = findKind(w, K_RECT, 2); w.objs[m].pos = P(22, 8.1f); w.objs[m].ang = -45 * DEG;
    bestPlace(w, findKind(w, K_LENS), P(15, 8.1f), P(21, 8.1f), 60, findKind(w, K_ICE)); return 0;
}

// ---------------------------------------------------------------- 8
static void B_pipe(World& w) {
    Obj l = mkLamp(1.5f, 9, 0, L_BEAM, 0.45f, 5); l.flags |= F_MOVE | F_ROT; l.bmin = P(1.5f, 2); l.bmax = P(1.5f, 17); l.amin = -70 * DEG; l.amax = 70 * DEG; addo(w, l);
    Obj f; f.kind = K_FIBER; f.mat = MT_GLASS; f.b = 0.3f;
    f.path = { P(6, 15.5f), P(8, 13.5f), P(11, 12.5f), P(13.5f, 10), P(15, 6.5f), P(17, 3.8f), P(21, 3), P(25, 3.5f), P(28, 4) }; addo(w, f);
    addo(w, mkWall(19, 0, 19.6f, 2.8f)); addo(w, mkWall(19, 4.0f, 19.6f, 18));
    addo(w, mkWall(26.6f, 0, 32, 1.0f)); addo(w, mkWall(26.6f, 1.0f, 27.2f, 3.4f)); addo(w, mkWall(26.6f, 4.6f, 27.2f, 8)); addo(w, mkWall(26.6f, 8, 32, 8.6f));
    addo(w, mkSensor(29.5f, 4, NEED_ANY, 0.5f));
}
static int S_pipe(World& w, int) { bestPlace(w, 0, P(1.5f, 11), P(1.5f, 17), 24, findKind(w, K_SENSOR), -50, 10, 31); return 0; }

// ---------------------------------------------------------------- 9
static void B_shimmer(World& w) {
    addo(w, mkLamp(0.6f, 4, 10, L_BEAM, 2.4f, 1.0f));
    addo(w, mkWall(0, 16.5f, 32, 18));
    Obj t = mkTank(22, 16.5f, 12, 4.5f, 3.0f, MT_WATER); t.flags |= F_STIR; addo(w, t);
    addo(w, mv(mkRect(8, 13, 3.0f, 0.16f, 0, MT_MIRROR), 3, 2, 30, 12, true));
    Obj s = mkSensor(22, 15.8f, NEED_ANY, 0.25f, F_SHIMMER); s.pr = 0.35f; addo(w, s);
}
static int S_shimmer(World& w, int) { bestPlace(w, findKind(w, K_RECT, 1), P(22, 7.77f), P(22, 7.77f), 0, findKind(w, K_SENSOR), 35, 65, 31); return 0; }

// ---------------------------------------------------------------- 10
static void B_split(World& w) {
    addo(w, mkLamp(0.6f, 9, 0, L_BEAM, 0.5f, 3));
    addo(w, mv(mkRect(5, 15.5f, 2.0f, 0.1f, 0, MT_SPLIT), 2, 2, 30, 16, true));
    addo(w, mv(mkRect(9, 15.5f, 2.0f, 0.16f, 0, MT_MIRROR), 2, 2, 30, 16, true));
    addo(w, mkSensor(25, 3, NEED_ANY, 0.8f)); addo(w, mkSensor(12, 15, NEED_ANY, 0.8f));
    addo(w, mkWall(18, 11, 32, 18)); addo(w, mkWall(0, 0, 9, 6));
}
static int S_split(World& w, int) {
    int s = findKind(w, K_RECT, 0), m = findKind(w, K_RECT, 1); w.objs[s].pos = P(12, 9); w.objs[s].ang = 45 * DEG; w.objs[m].pos = P(25, 9); w.objs[m].ang = -45 * DEG; return 0;
}

// ---------------------------------------------------------------- 11
static void B_gate(World& w) {
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkLamp(6, 0.5f, 90, L_BEAM, 4, 0.6f));
    int k = addo(w, mkSensor(6, 12, NEED_ANY, 2.5f, F_NOGOAL));
    addo(w, mv(mkLens(12, 5, 0, 4.4f, 1.0f), 2, 2, 20, 12, true));
    addo(w, mkLamp(31.4f, 15, 180, L_LASER, 0, 6, 640));
    Obj sh = mkRect(26, 15, 3, 0.5f, 90, MT_WALL); sh.kind = K_SHUTTER; sh.link = k; addo(w, sh);
    addo(w, mv(mkRect(18, 9, 2.0f, 0.16f, 0, MT_MIRROR), 2, 2, 30, 16, true));
    addo(w, mkWall(10, 0, 32, 2.5f)); addo(w, mkWall(20, 2.5f, 21, 13.2f));
    addo(w, mkSensor(14, 4, NEED_RED, 0.5f));
}
static int S_gate(World& w, int st) {
    if (st == 0) { bestPlace(w, findKind(w, K_LENS), P(6, 2), P(6, 9), 70, findKind(w, K_SENSOR, 0), 90); return 1; }
    int m = findKind(w, K_RECT, 1); w.objs[m].pos = P(14, 15); w.objs[m].ang = 45 * DEG; return 0;
}

// ---------------------------------------------------------------- 12
static void B_finale(World& w) {
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkLamp(0.6f, 2.5f, 0, L_BEAM, 0.3f, 7));
    int pi = addo(w, rt(mkPrism(6, 2.5f, 0, 2.2f)));
    addo(w, mkLamp(26, 0.5f, 90, L_BEAM, 4.4f, 0.75f));
    addo(w, mkWall(23.4f, 9, 25.8f, 9.6f));
    int ti = addo(w, mkTank(23, 16.8f, 4, 4, 0, MT_WATER));
    Obj ic = mkIce(24.6f, 9, 1.8f, 1.6f, 1.4f); ic.link = ti; ic.waterPerMelt = 2.4f; addo(w, ic);
    addo(w, mkCandle(27.2f, 16.8f, 1.4f, 3.0f));
    addo(w, mkWall(25.85f, 13, 26.15f, 16.8f));
    addo(w, mkWall(28.8f, 11, 32, 11.6f)); addo(w, mkWall(28.8f, 11.6f, 29.4f, 13.6f));
    addo(w, mkLamp(14, 8, 40, L_LASER, 0, 6, 532));
    addo(w, mv(mkLens(21, 4, 0, 3.6f, 0.6f), 19, 1, 30, 9.5f, true));
    w.objs[pi].ang = 24.6f * DEG; v2 r = landY(w, P(0.6f, 2.5f), 0, 660, 16.3f), b = landY(w, P(0.6f, 2.5f), 0, 440, 16.3f); w.objs[pi].ang = 0;
    w.objs[ti].level = 2.4f; v2 g = landY(w, P(14, 8), 40, 532, 16.4f); w.objs[ti].level = 0;
    addo(w, mkSensor(r.x, r.y, NEED_RED, 0.1f)); addo(w, mkSensor(b.x, b.y, NEED_BLUE, 0.1f)); addo(w, mkSensor(g.x, g.y, NEED_GREEN, 0.3f));
    addo(w, mkSensor(31, 15.8f, NEED_ANY, 0.12f));
}
static int S_finale(World& w, int st) {
    int L = findKind(w, K_LENS);
    if (st == 0) { w.objs[findKind(w, K_PRISM)].ang = 24.6f * DEG; bestPlace(w, L, P(24.6f, 1), P(24.6f, 5), 40, findKind(w, K_ICE), 90); return 1; }
    bestPlace(w, L, P(27.2f, 5), P(27.2f, 9.5f), 45, findKind(w, K_CANDLE), 90); return 0;
}

// ---------------------------------------------------------------- the title screen's bench
static void B_title(World& w) {
    addo(w, mkLamp(19.2f, 0.2f, 90, L_BEAM, 25.6f, 0.3f));
    Obj t = mkTank(16, 18, 32, 18, 9.5f, MT_WATER); t.wind = 2.6f; addo(w, t);
    addo(w, mkLamp(0.4f, 2.2f, 0, L_BEAM, 0.3f, 5)); addo(w, mkPrism(4.6f, 2.2f, 24.6f, 1.8f));
}

typedef void (*BuildFn)(World&);
typedef int (*SolveFn)(World&, int);
struct LevelDef { const char* name; const char* hint; BuildFn build; SolveFn solve; };
static const LevelDef LEVELS[] = {
    { "FIRST LIGHT", "DRAG THE MIRROR INTO THE BEAM. RIGHT-DRAG, THE WHEEL OR Q/E TURN IT.", B_first, S_first },
    { "BURNING GLASS", "A LENS GATHERS A WIDE, WEAK BEAM INTO ONE BRIGHT POINT. SLIDE IT ALONG ITS RAIL.", B_burn, S_burn },
    { "SPECTRUM", "FLINT GLASS BENDS BLUE MORE THAN RED. TURN THE PRISM UNTIL EACH EYE SEES ITS COLOR.", B_spectrum, S_spectrum },
    { "STAINED GLASS", "A FILTER KEEPS ONLY ITS OWN COLOR. RED AND BLUE MAKE MAGENTA.", B_stained, S_stained },
    { "DEEP WATER", "DRAG THE WATERLINE. LIGHT BENDS WHERE IT ENTERS THE WATER.", B_deep, S_deep },
    { "CANDLELIGHT", "FOCUS THE SUN ON THE WICK. A LIT CANDLE SHINES WHERE THE SUN CANNOT.", B_candle, S_candle },
    { "THAW", "ICE IS GLASS THAT MELTS. BRING THE SUN TO IT, AND THE WATER WILL CATCH THE LASER.", B_thaw, S_thaw },
    { "LIGHT PIPE", "GLASS HOLDS LIGHT BY TOTAL INTERNAL REFLECTION. SLIDE AND AIM THE LAMP INTO THE FIBER.", B_pipe, S_pipe },
    { "SHIMMER", "THE FISH ONLY WAKES TO DANCING LIGHT. LIGHT THE POND, THEN CLICK THE WATER TO STIR IT.", B_shimmer, S_shimmer },
    { "HALF-SILVER", "A HALF-SILVERED PANE PASSES HALF THE LIGHT AND REFLECTS THE REST.", B_split, S_split },
    { "GATEKEEPER", "THE DIAMOND EYE OPENS THE GATE. WAKE IT FIRST, THEN SEND THE LASER HOME.", B_gate, S_gate },
    { "CAUSTICA", "EVERYTHING YOU HAVE LEARNED. ONE LENS, USED MORE THAN ONCE.", B_finale, S_finale },
};
static const int NUM_LEVELS = sizeof LEVELS / sizeof LEVELS[0];

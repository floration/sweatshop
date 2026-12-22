// levels.h - benches 1 to 29 (30 to 65 are in levels2.h) and the chapter list. Each has a build function and a known solution (used by the self-test, which checks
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

// ================================================================ helpers for the later chapters
static Obj mkArc(float x, float y, float angDeg, float R, float half) { Obj o; o.kind = K_ARC; o.mat = MT_MIRROR; o.pos = P(x, y); o.ang = angDeg * DEG; o.a = R; o.b = half; return o; }
static Obj mkCrystal(float x, float y, bool ruby) { Obj o; o.kind = K_FLUOR; o.mat = MT_FLUOR; o.pos = P(x, y); o.a = 0.7f; if (ruby) { o.emitLam = 640; o.absorbBelow = 580; } return o; }
static Obj mkGrin(float x, float y, float angDeg, float L, float H) { Obj o; o.kind = K_GRIN; o.mat = MT_SUGAR; o.pos = P(x, y); o.ang = angDeg * DEG; o.a = L; o.b = H; return o; }
static Obj mkSand(float cx, float bottom, float hw, float h, float ballR, float thr) { Obj o; o.kind = K_SAND; o.mat = MT_WALL; o.pos = P(cx, bottom); o.a = hw; o.b = h; o.c = ballR; o.thr = thr; return o; }
static Obj mkRope(float x, float y, float L, int hang, float fallTo, float thr) { Obj o; o.kind = K_ROPE; o.mat = MT_WALL; o.pos = P(x, y); o.a = L; o.hang = hang; o.fallTo = fallTo; o.thr = thr; return o; }
// the angle a flat mirror needs to turn a ray travelling din into dout
static float mirrorAng(v2 din, v2 dout) { v2 n = norm(dout - din), u = perp(n); return atan2f(u.y, u.x); }
// lets every lumina crystal reach the glow it would settle at, so thresholds can be measured
static void settle(World& w) {
    for (int k = 0; k < 10; k++) { w.build(); View v = { 0, 0, 1, 0, false }; std::vector<c3> pv; std::vector<float> ab; w.traceAll(v, nullptr, pv, 0, &ab);
        for (int i = 0; i < (int)w.objs.size(); i++) if (w.objs[i].kind == K_FLUOR) w.objs[i].glow = glowTarget(ab[i]); }
}
static void unglow(World& w) { for (auto& o : w.objs) o.glow = 0; }
// sets an eye's threshold to a fraction of what it sees in the current (solved) arrangement
static void calib(World& w, int si, float frac) { settle(w); w.objs[si].thr = probeLux(w, si) * frac; unglow(w); }
// where two parallel rays meet after leg `seg` of their paths (a focus)
static v2 focusOf(World& w, v2 o1, v2 o2, float angDeg, float lam, int seg) {
    w.build(); std::vector<v2> a = w.path(o1, dirOf(angDeg * DEG), lam), b = w.path(o2, dirOf(angDeg * DEG), lam);
    if ((int)a.size() < seg + 2 || (int)b.size() < seg + 2) return a.back();
    v2 p1 = a[seg], d1 = a[seg + 1] - a[seg], p2 = b[seg], d2 = b[seg + 1] - b[seg]; float den = cross(d1, d2); if (fabsf(den) < 1e-9f) return a[seg + 1];
    return p1 + d1 * (cross(p2 - p1, d2) / den);
}
static bool crossYLast(const std::vector<v2>& p, float y, v2& out) {
    bool f = false; for (size_t i = 0; i + 1 < p.size(); i++) { float a = p[i].y - y, b = p[i + 1].y - y; if ((a <= 0) != (b <= 0)) { out = lerpv(p[i], p[i + 1], a / (a - b)); f = true; } }
    return f;
}

// ================================================================ II. WORKSHOP
// ---------------------------------------------------------------- W1
static void B_maze(World& w) {
    addo(w, mkLamp(0.6f, 2, 0, L_LASER, 0, 6, 640));
    addo(w, mkWall(10, 0, 10.6f, 12)); addo(w, mkWall(18, 13, 18.6f, 18)); addo(w, mkWall(24, 0, 24.6f, 8));
    for (int k = 0; k < 3; k++) addo(w, mv(mkRect(21 + k * 3.0f, 16.9f, 1.6f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 17, true));
    addo(w, mkSensor(28, 3, NEED_RED, 0.4f)); addo(w, mkSensor(8, 2, NEED_ANY, 0.2f, F_DARK));
}
static int S_maze(World& w, int) {
    const v2 p[3] = { P(5, 2), P(5, 12.5f), P(28, 12.5f) }; const float a[3] = { 45, 45, -45 };
    for (int k = 0; k < 3; k++) { int m = findFlag(w, K_RECT, F_MOVE, k); w.objs[m].pos = p[k]; w.objs[m].ang = a[k] * DEG; } return 0;
}

// ---------------------------------------------------------------- W2
static void B_furnace(World& w) {
    addo(w, mkLamp(0.6f, 8.5f, 0, L_BEAM, 5, 0.5f));
    Obj a = mkArc(27, 12, 0, 10, 0.36f); a.flags |= F_MOVE | F_ROT; a.bmin = P(27, 4); a.bmax = P(27, 13); a.amin = -40 * DEG; a.amax = 40 * DEG; int ai = addo(w, a);
    w.objs[ai].pos = P(27, 8.5f); w.objs[ai].ang = 22 * DEG;
    v2 f = focusOf(w, P(0.6f, 7.3f), P(0.6f, 9.7f), 0, 550, 1);
    int s = addo(w, mkSensor(f.x, f.y, NEED_ANY, 1)); addo(w, mkWall(f.x - 1.4f, f.y - 2.3f, f.x + 1.4f, f.y - 1.7f));
    calib(w, s, 0.45f); w.objs[ai].pos = P(27, 12); w.objs[ai].ang = 0;
}
static int S_furnace(World& w, int) { int a = findKind(w, K_ARC); w.objs[a].pos = P(27, 8.5f); w.objs[a].ang = 22 * DEG; return 0; }

// ---------------------------------------------------------------- W3
static void B_spread(World& w) {
    addo(w, mkLamp(0.6f, 9, 0, L_BEAM, 0.8f, 4));
    int L = addo(w, mv(mkLens(22, 9, 0, 3.0f, 0.5f, -1), 3, 9, 26, 9, false));
    int g = addo(w, mkSensor(29, 9, NEED_ANY, 1, F_GENTLE)), e = addo(w, mkSensor(29, 12, NEED_ANY, 1));
    addo(w, mkWall(0, 0, 32, 3)); addo(w, mkWall(0, 15.5f, 32, 18));
    w.objs[L].pos = P(8, 9); float lg = probeLux(w, g), le = probeLux(w, e);
    w.objs[g].thr = lg * 0.6f; w.objs[g].thrHi = lg * 1.6f; w.objs[e].thr = le * 0.55f; w.objs[L].pos = P(22, 9);
}
static int S_spread(World& w, int) { w.objs[findKind(w, K_LENS)].pos = P(8, 9); return 0; }

// ---------------------------------------------------------------- W4
static void B_oil(World& w) {
    addo(w, mkWall(0, 16.5f, 32, 18));
    Obj t = mkTank(18, 16.5f, 16, 6, 1.5f, MT_WATER); t.flags |= F_LEVEL | F_SWAP; t.lmin = 0.4f; t.lmax = 5.6f; int ti = addo(w, t);
    addo(w, mkLamp(3, 1, 40, L_BEAM, 0.8f, 2.5f));
    w.objs[ti].liquid = w.objs[ti].mat = MT_OIL; w.objs[ti].level = 4.5f; v2 p = landY(w, P(3, 1), 40, 560, 16.1f);
    int s = addo(w, mkSensor(p.x, p.y, NEED_YELLOW, 1)); calib(w, s, 0.45f);
    w.objs[ti].liquid = w.objs[ti].mat = MT_WATER; w.objs[ti].level = 1.5f;
}
static int S_oil(World& w, int) { int t = findKind(w, K_TANK); w.objs[t].liquid = w.objs[t].mat = MT_OIL; w.objs[t].level = 4.5f; return 0; }

// ---------------------------------------------------------------- W5
static void B_keyhole(World& w) {
    addo(w, mkWall(0, 17.2f, 32, 18));
    addo(w, mkLamp(4, 0.5f, 90, L_BEAM, 2.0f, 1.4f));
    addo(w, mkWall(19, 13, 22.5f, 13.6f)); addo(w, mkWall(23.5f, 13, 32, 13.6f)); addo(w, mkWall(19, 13.6f, 19.6f, 17.2f));
    addo(w, mkCandle(23, 17.2f, 1.4f, 3.0f));
    addo(w, mv(mkRect(10, 16.6f, 3.0f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 16.6f, true));
    addo(w, mv(mkRect(14, 16.6f, 3.0f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 16.6f, true));
    addo(w, mv(mkLens(17, 16.2f, 90, 3.0f, 0.45f), 1, 1, 31, 16.2f, true));
    addo(w, mkSensor(28, 15.6f, NEED_ANY, 0.08f));
}
static int S_keyhole(World& w, int) {
    int m0 = findFlag(w, K_RECT, F_MOVE, 0), m1 = findFlag(w, K_RECT, F_MOVE, 1);
    w.objs[m0].pos = P(4, 6); w.objs[m0].ang = 45 * DEG; w.objs[m1].pos = P(23, 6); w.objs[m1].ang = 45 * DEG;
    bestPlace(w, findKind(w, K_LENS), P(23, 7.5f), P(23, 12), 90, findKind(w, K_CANDLE), 90); return 0;
}

// ---------------------------------------------------------------- W6
static void B_undertow(World& w) {
    Obj t = mkTank(16, 18, 32, 9, 5.0f, MT_WATER); t.flags |= F_LEVEL; t.lmin = 1.2f; t.lmax = 8.4f; int ti = addo(w, t);
    addo(w, mkLamp(1.4f, 17.3f, -30, L_LASER, 0, 6, 640));
    Obj g = mkLamp(30.6f, 17.3f, -155, L_LASER, 0, 6, 532); g.flags |= F_ROT; g.amin = -170 * DEG; g.amax = -110 * DEG; int gi = addo(w, g);
    w.build(); std::vector<v2> pr = w.path(P(1.4f, 17.3f), dirOf(-30 * DEG), 640), pg = w.path(P(30.6f, 17.3f), dirOf(-155 * DEG), 532);
    v2 er = pr.back(), eg = pg.back(); crossYLast(pr, 17.0f, er); crossYLast(pg, 17.0f, eg);
    w.objs[ti].level = 2.0f; w.objs[gi].ang = -118 * DEG; w.build(); std::vector<v2> pd = w.path(P(30.6f, 17.3f), dirOf(-118 * DEG), 532);
    v2 ed = pd.back(); crossY(pd, 4.0f, ed);
    addo(w, mkSensor(er.x, er.y, NEED_RED, 0.3f)); addo(w, mkSensor(eg.x, eg.y, NEED_GREEN, 0.3f)); addo(w, mkSensor(ed.x, ed.y, NEED_ANY, 0.15f, F_DARK));
}
static int S_undertow(World& w, int) { w.objs[findKind(w, K_TANK)].level = 5.0f; w.objs[findFlag(w, K_LAMP, F_ROT)].ang = -155 * DEG; return 0; }

// ---------------------------------------------------------------- W7
static v2 g_recP; static float g_recA;
static void B_recombine(World& w) {
    addo(w, mkLamp(0.6f, 5, 0, L_BEAM, 0.35f, 6));
    addo(w, mkWall(0, 0, 32, 3.4f)); addo(w, mkWall(0, 3.4f, 5, 4.6f)); addo(w, mkWall(0, 5.4f, 5, 6.6f));
    int p1 = addo(w, mkPrism(9, 5, 24.6f, 2.6f));
    int p2 = addo(w, mv(mkPrism(22, 15.6f, 0, 2.6f), 2, 4, 30, 16, true));
    w.objs[p2].pos = P(-50, -50); w.build(); std::vector<v2> p = w.path(P(0.6f, 5), P(1, 0), 550);
    v2 X1 = p[2], d = norm(p[3] - p[2]), X2 = X1 + d * 1.8f; g_recP = X1 + X2 - w.objs[p1].pos; g_recA = (24.6f + 60) * DEG;
    w.objs[p2].pos = g_recP; w.objs[p2].ang = g_recA; w.build(); std::vector<v2> q = w.path(P(0.6f, 5), P(1, 0), 550); v2 e = q.back(); crossX(q, 29, e);
    Obj se = mkSensor(e.x, e.y, NEED_WHITE, 1); se.pr = 0.55f; int s = addo(w, se); calib(w, s, 0.45f);
    w.objs[p2].pos = P(22, 15.6f); w.objs[p2].ang = 0;
}
static int S_recombine(World& w, int) { int p = findFlag(w, K_PRISM, F_MOVE); w.objs[p].pos = g_recP; w.objs[p].ang = g_recA; return 0; }

// ---------------------------------------------------------------- W8
static v2 g_foldM; static float g_foldA;
static void B_fold(World& w) {
    addo(w, mkLamp(0.6f, 3, 0, L_BEAM, 0.3f, 7));
    int pi = addo(w, rt(mkPrism(4.5f, 3, 0, 2.2f)));
    int mi = addo(w, mv(mkRect(10, 16.7f, 3.0f, 0.16f, 0, MT_MIRROR), 1, 4, 31, 17, true));
    w.objs[pi].ang = 24.6f * DEG; w.objs[mi].pos = P(-50, -50); w.build();
    std::vector<v2> p = w.path(P(0.6f, 3), P(1, 0), 560); v2 h = p.back(); crossY(p, 15.2f, h);
    v2 din = norm(p[3] - p[2]); g_foldM = h; g_foldA = mirrorAng(din, norm(P(28, 3.2f) - h));
    w.objs[mi].pos = g_foldM; w.objs[mi].ang = g_foldA; w.build();
    std::vector<v2> pr = w.path(P(0.6f, 3), P(1, 0), 650), pc = w.path(P(0.6f, 3), P(1, 0), 490);
    v2 er = pr.back(), ec = pc.back(), gr, gc; crossYLast(pr, 3.2f, er); crossYLast(pc, 3.2f, ec);
    if (crossYLast(pr, 7.0f, gr) && crossYLast(pc, 7.0f, gc)) { float l = tmin(gr.x, gc.x) - 0.8f, r = tmax(gr.x, gc.x) + 0.8f; addo(w, mkWall(17, 6.7f, l, 7.3f)); addo(w, mkWall(r, 6.7f, 32, 7.3f)); }
    Obj a = mkSensor(er.x, er.y, NEED_RED, 1); a.pr = 0.3f; int sr = addo(w, a); Obj b = mkSensor(ec.x, ec.y, NEED_CYAN, 1); b.pr = 0.3f; int sc = addo(w, b);
    calib(w, sr, 0.45f); calib(w, sc, 0.45f);
    w.objs[pi].ang = 0; w.objs[mi].pos = P(10, 16.7f); w.objs[mi].ang = 0;
}
static int S_fold(World& w, int) { w.objs[findKind(w, K_PRISM)].ang = 24.6f * DEG; int m = findFlag(w, K_RECT, F_MOVE); w.objs[m].pos = g_foldM; w.objs[m].ang = g_foldA; return 0; }

// ---------------------------------------------------------------- W9
static void B_frost(World& w) {
    addo(w, mkLamp(0.6f, 15.5f, 0, L_LASER, 0, 25, 532));
    addo(w, mkWall(0, 11.4f, 4.5f, 12)); addo(w, mkWall(7.5f, 11.4f, 32, 12));
    int m = addo(w, mv(mkRect(20, 16.9f, 1.6f, 0.16f, 0, MT_MIRROR), 1, 12.6f, 31, 17.2f, true));
    int f = addo(w, mv(mkRect(24, 16.9f, 2.4f, 0.2f, 0, MT_FROST), 1, 1, 31, 17.2f, true));
    int e0 = addo(w, mkSensor(2, 2.5f, NEED_GREEN, 1)), e1 = addo(w, mkSensor(9.5f, 2, NEED_GREEN, 1)), e2 = addo(w, mkSensor(11, 3, NEED_GREEN, 1));
    w.objs[m].pos = P(6, 15.5f); w.objs[m].ang = -45 * DEG; w.objs[f].pos = P(6, 9.5f);
    calib(w, e0, 0.45f); calib(w, e1, 0.45f); calib(w, e2, 0.45f);
    w.objs[m].pos = P(20, 16.9f); w.objs[m].ang = 0; w.objs[f].pos = P(24, 16.9f);
}
static int S_frost(World& w, int) {
    int m = findFlag(w, K_RECT, F_MOVE, 0), f = findFlag(w, K_RECT, F_MOVE, 1); w.objs[m].pos = P(6, 15.5f); w.objs[m].ang = -45 * DEG; w.objs[f].pos = P(6, 9.5f); w.objs[f].ang = 0; return 0;
}

// ================================================================ III. ALCHEMY
// ---------------------------------------------------------------- A1
static void B_lumina(World& w) {
    addo(w, mkLamp(0.6f, 3, 0, L_LASER, 0, 6, 450));
    addo(w, mkWall(14, 0, 14.6f, 9));
    addo(w, mkCrystal(8, 13, false));
    addo(w, mkWall(20, 6, 32, 6.6f)); addo(w, mkWall(20, 6.6f, 20.6f, 11.6f)); addo(w, mkWall(20, 14.4f, 20.6f, 18));
    int m = addo(w, mv(mkRect(16, 16.9f, 2.0f, 0.16f, 0, MT_MIRROR), 1, 1, 19, 17, true));
    int e = addo(w, mkSensor(27, 13, NEED_GREEN, 1));
    w.objs[m].pos = P(8, 3); w.objs[m].ang = 45 * DEG; calib(w, e, 0.45f); w.objs[m].pos = P(16, 16.9f); w.objs[m].ang = 0;
}
static int S_lumina(World& w, int) { int m = findFlag(w, K_RECT, F_MOVE); w.objs[m].pos = P(8, 3); w.objs[m].ang = 45 * DEG; return 0; }

// ---------------------------------------------------------------- A2
static void B_ruby(World& w) {
    addo(w, mkLamp(0.6f, 6, 0, L_LASER, 0, 6, 450));
    addo(w, mkWall(20, 7.2f, 32, 7.8f)); addo(w, mkWall(20, 0, 20.6f, 2.6f)); addo(w, mkWall(20, 4.6f, 20.6f, 7.2f));
    addo(w, mkWall(14, 2.6f, 20, 3.0f)); addo(w, mkWall(14, 4.2f, 20, 4.6f));
    int g = addo(w, mv(mkCrystal(8, 16.4f, false), 1, 1, 19, 17, false)), r = addo(w, mv(mkCrystal(11, 16.4f, true), 1, 1, 19, 17, false));
    int e = addo(w, mkSensor(27, 3.6f, NEED_RED, 1));
    w.objs[g].pos = P(12, 6); w.objs[r].pos = P(12.6f, 3.6f); calib(w, e, 0.45f); w.objs[g].pos = P(8, 16.4f); w.objs[r].pos = P(11, 16.4f);
}
static int S_ruby(World& w, int) { w.objs[findKind(w, K_FLUOR, 0)].pos = P(12, 6); w.objs[findKind(w, K_FLUOR, 1)].pos = P(12.6f, 3.6f); return 0; }

// ---------------------------------------------------------------- A3
static void B_snap(World& w) {
    addo(w, mkLamp(0.6f, 9, 0, L_BEAM, 4, 0.5f));
    int L = addo(w, mkLens(13, 4.2f, 0, 4.4f, 1.0f));
    addo(w, mkRope(13, 0, 2.0f, L, 9, 0.8f));
    addo(w, mkWall(24, 3, 24.6f, 18));
    Obj lz = mkLamp(31.4f, 16, 180, L_LASER, 0, 6, 640); lz.flags |= F_ROT; addo(w, lz);
    addo(w, mv(mkRect(28, 16.9f, 2.0f, 0.16f, 0, MT_MIRROR), 25, 0.5f, 31, 17, true));
    w.objs[L].pos.y = 9; v2 f = focusOf(w, P(0.6f, 8), P(0.6f, 10), 0, 550, 2);
    int e = addo(w, mkSensor(f.x, f.y, NEED_ANY, 1)); calib(w, e, 0.45f); w.objs[L].pos.y = 4.2f;
}
static int S_snap(World& w, int) {
    int m = findFlag(w, K_RECT, F_MOVE), l = findFlag(w, K_LAMP, F_ROT); v2 mp = P(28, 1.0f), din = norm(mp - w.objs[l].pos);
    w.objs[m].pos = mp; w.objs[m].ang = mirrorAng(din, P(-1, 0)); w.objs[l].ang = atan2f(din.y, din.x); return 0;
}

// ---------------------------------------------------------------- A4
static void B_glass(World& w) {
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkLamp(14, 0.5f, 90, L_BEAM, 4, 0.6f));
    addo(w, mkWall(12.4f, 12, 15.6f, 12.6f));
    int si = addo(w, mkSand(14, 12, 1.3f, 0.9f, 1.2f, 2.8f));
    addo(w, mkLamp(12.1f, 10.8f, 0, L_CONE, 36, 2.0f));
    addo(w, mkWall(18, 9.6f, 30, 10.2f)); addo(w, mkWall(18, 11.4f, 30, 12.0f));
    addo(w, mv(mkLens(5, 14.5f, 90, 4.0f, 0.9f), 2, 2, 30, 9, true));
    int e = addo(w, mkSensor(29, 10.8f, NEED_ANY, 1));
    Obj keep = w.objs[si]; meltSand(w.objs[si]); calib(w, e, 0.4f); w.objs[si] = keep;
}
static int S_glass(World& w, int) { bestPlace(w, findKind(w, K_LENS), P(14, 3), P(14, 9), 90, findKind(w, K_SAND), 90); return 0; }

// ---------------------------------------------------------------- A5
static void B_mirage(World& w) {
    addo(w, mkLamp(0.6f, 9, 0, L_LASER, 0, 6, 640));
    addo(w, mkLamp(31.4f, 6, 180, L_LASER, 0, 6, 532));
    int a = addo(w, mv(mkGrin(6, 15.8f, 0, 7, 4), 1, 1, 31, 15.8f, true)), b = addo(w, mv(mkGrin(15, 15.8f, 0, 7, 4), 1, 1, 31, 15.8f, true));
    w.objs[a].pos = P(8, 9); w.objs[b].pos = P(24, 6); w.objs[b].ang = PI; w.build();
    std::vector<v2> pr = w.path(P(0.6f, 9), P(1, 0), 640), pg = w.path(P(31.4f, 6), P(-1, 0), 532);
    v2 er = pr.back(), eg = pg.back(); crossY(pr, 15.5f, er); crossY(pg, 1.8f, eg);
    addo(w, mkSensor(er.x, er.y, NEED_RED, 0.3f)); addo(w, mkSensor(eg.x, eg.y, NEED_GREEN, 0.3f));
    w.objs[a].pos = P(6, 15.8f); w.objs[b].pos = P(15, 15.8f); w.objs[b].ang = 0;
}
static int S_mirage(World& w, int) { int a = findKind(w, K_GRIN, 0), b = findKind(w, K_GRIN, 1); w.objs[a].pos = P(8, 9); w.objs[a].ang = 0; w.objs[b].pos = P(24, 6); w.objs[b].ang = PI; return 0; }

// ---------------------------------------------------------------- A6
static void B_relay(World& w) {
    addo(w, mkLamp(0.6f, 4, 0, L_LASER, 0, 6, 640));
    addo(w, mkLamp(0.6f, 15, 0, L_LASER, 0, 6, 532));
    addo(w, mkWall(3, 10.6f, 10, 11.2f)); addo(w, mkWall(3, 12.8f, 10, 13.4f)); addo(w, mkWall(2.4f, 10.6f, 3, 13.4f));
    Obj ry = mkSensor(6, 12, NEED_RED, 0.25f, F_NOGOAL); int R = addo(w, ry);
    Obj m = mkRect(22, 15, 2.0f, 0.16f, -10, MT_MIRROR); m.flags |= F_RELAY; m.link = R; m.baseAng = -10 * DEG; m.flipAng = -45 * DEG; addo(w, m);
    addo(w, mkSensor(22, 8, NEED_GREEN, 0.25f)); addo(w, mkSensor(30, 4, NEED_RED, 0.25f));
    addo(w, mv(mkRect(26, 16.9f, 2.0f, 0.1f, 0, MT_SPLIT), 1, 1, 31, 17, true));
    addo(w, mv(mkRect(29, 16.9f, 2.0f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 17, true));
}
static int S_relay(World& w, int) {
    int s = findFlag(w, K_RECT, F_MOVE, 0), m = findFlag(w, K_RECT, F_MOVE, 1); w.objs[s].pos = P(14, 4); w.objs[s].ang = 45 * DEG; w.objs[m].pos = P(14, 12); w.objs[m].ang = -45 * DEG; return 0;
}

// ---------------------------------------------------------------- A7
static void B_light(World& w) {
    Obj l = mkLamp(16, 16, -90, L_BEAM, 0.5f, 3); l.baseAng = -90 * DEG; l.sweepAmp = 40 * DEG; l.sweepPer = 6; addo(w, l);
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkWall(5, 3.5f, 5.6f, 9)); addo(w, mkWall(26.4f, 3.5f, 27, 9));
    addo(w, mkSensor(16, 3, NEED_ANY, 0.4f, F_LATCH)); addo(w, mkSensor(3, 5, NEED_ANY, 0.4f, F_LATCH)); addo(w, mkSensor(29, 5, NEED_ANY, 0.4f, F_LATCH));
    addo(w, mv(mkRect(9, 16.5f, 1.6f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 16.5f, true)); addo(w, mv(mkRect(23, 16.5f, 1.6f, 0.16f, 0, MT_MIRROR), 1, 1, 31, 16.5f, true));
}
static int S_light(World& w, int) {
    v2 L = P(16, 16); const v2 mp[2] = { P(6, 1.8f), P(26, 1.8f) }, ep[2] = { P(3, 5), P(29, 5) };
    for (int k = 0; k < 2; k++) { int m = findFlag(w, K_RECT, F_MOVE, k); w.objs[m].pos = mp[k]; w.objs[m].ang = mirrorAng(norm(mp[k] - L), norm(ep[k] - mp[k])); }
    return 0;
}

// ---------------------------------------------------------------- A8
static void B_opus(World& w) {
    addo(w, mkWall(0, 16.8f, 32, 18));
    addo(w, mkLamp(16, 0.5f, 90, L_BEAM, 8, 0.75f));
    addo(w, mkWall(11.6f, 12, 14.4f, 12.6f));
    int si = addo(w, mkSand(13, 12, 1.1f, 0.8f, 1.0f, 2.0f));
    addo(w, mkCandle(19, 16.8f, 1.4f, 3.0f));
    addo(w, mkWall(21.4f, 11.4f, 32, 12)); addo(w, mkWall(21.4f, 12, 22, 14.4f));
    addo(w, mkSensor(28, 15.8f, NEED_ANY, 0.08f));
    addo(w, mkLamp(0.6f, 11.6f, 0, L_LASER, 0, 6, 450));
    addo(w, mv(mkLens(4, 8, 90, 4.0f, 0.9f), 2, 2, 24, 10.5f, true));
    Obj keep = w.objs[si]; meltSand(w.objs[si]); w.build(); std::vector<v2> p = w.path(P(0.6f, 11.6f), P(1, 0), 450); v2 q = p.back(); crossY(p, 4.0f, q);
    addo(w, mkCrystal(q.x, q.y, false)); v2 ep = P(tmin(q.x + 1.8f, 31.2f), q.y - 1.6f); int e = addo(w, mkSensor(ep.x, ep.y, NEED_GREEN, 1));
    calib(w, e, 0.45f); w.objs[si] = keep;
}
static int S_opus(World& w, int st) {
    int L = findKind(w, K_LENS);
    if (st == 0) { bestPlace(w, L, P(13, 3), P(13, 10), 70, findKind(w, K_SAND), 90); return 1; }
    bestPlace(w, L, P(19, 4), P(19, 10.5f), 65, findKind(w, K_CANDLE), 90); return 0;
}

// ---------------------------------------------------------------- the sandbox: an empty bench
static void B_sandbox(World& w) {
    addo(w, mkWall(0, 17.2f, 32, 18));
    Obj l = mkLamp(1.2f, 9, 0, L_BEAM, 1.2f, 1.5f); l.flags |= F_MOVE | F_ROT; l.bmin = P(0.5f, 0.5f); l.bmax = P(31.5f, 17); addo(w, l);
}

#include "levels2.h"

typedef void (*BuildFn)(World&);
typedef int (*SolveFn)(World&, int);
struct LevelDef { const char* name; const char* hint; BuildFn build; SolveFn solve; int chapter; };
static const int NUM_CHAPTERS = 7;
static const char* CHAPTER_NAME[NUM_CHAPTERS] = { "APPRENTICE", "WORKSHOP", "ALCHEMY", "TIDES", "SPECTRA", "CLOCKWORK", "MASTERWORK" };
static const char* CHAPTER_NUM[NUM_CHAPTERS] = { "I", "II", "III", "IV", "V", "VI", "VII" };
static const char* CHAPTER_BLURB[NUM_CHAPTERS] = { "TWELVE BENCHES TO LEARN THE GLASS.", "HARDER BENCHES: CURVED MIRRORS, OIL, FROST, AND LIGHT TRAPPED UNDER WATER.",
    "STRANGE MATTER: GLOWING CRYSTALS, BURNING ROPE, SAND THAT TURNS TO GLASS, BENT AIR AND EYES THAT THROW SWITCHES.",
    "WATER, OIL, ICE AND AIR. UNDER THE SURFACE, LENSES FORGET WHICH WAY ROUND THEY ARE.", "COLOR TAKEN APART AND PUT BACK TOGETHER.",
    "GATES, ROPES, SPINNING MIRRORS AND ONE THING SETTING OFF THE NEXT.", "THE LONG ONES. EVERYTHING YOU KNOW, SEVERAL AT A TIME." };
static const LevelDef LEVELS[] = {
    { "FIRST LIGHT", "DRAG THE MIRROR INTO THE BEAM. RIGHT-DRAG, THE WHEEL OR Q/E TURN IT.", B_first, S_first, 0 },
    { "BURNING GLASS", "A LENS GATHERS A WIDE, WEAK BEAM INTO ONE BRIGHT POINT. SLIDE IT ALONG ITS RAIL.", B_burn, S_burn, 0 },
    { "SPECTRUM", "FLINT GLASS BENDS BLUE MORE THAN RED. TURN THE PRISM UNTIL EACH EYE SEES ITS COLOR.", B_spectrum, S_spectrum, 0 },
    { "STAINED GLASS", "A FILTER KEEPS ONLY ITS OWN COLOR. RED AND BLUE MAKE MAGENTA.", B_stained, S_stained, 0 },
    { "DEEP WATER", "DRAG THE WATERLINE. LIGHT BENDS WHERE IT ENTERS THE WATER.", B_deep, S_deep, 0 },
    { "CANDLELIGHT", "FOCUS THE SUN ON THE WICK. A LIT CANDLE SHINES WHERE THE SUN CANNOT.", B_candle, S_candle, 0 },
    { "THAW", "ICE IS GLASS THAT MELTS. BRING THE SUN TO IT, AND THE WATER WILL CATCH THE LASER.", B_thaw, S_thaw, 0 },
    { "LIGHT PIPE", "GLASS HOLDS LIGHT BY TOTAL INTERNAL REFLECTION. SLIDE AND AIM THE LAMP INTO THE FIBER.", B_pipe, S_pipe, 0 },
    { "SHIMMER", "THE FISH ONLY WAKES TO DANCING LIGHT. LIGHT THE POND, THEN CLICK THE WATER TO STIR IT.", B_shimmer, S_shimmer, 0 },
    { "HALF-SILVER", "A HALF-SILVERED PANE PASSES HALF THE LIGHT AND REFLECTS THE REST.", B_split, S_split, 0 },
    { "GATEKEEPER", "THE DIAMOND EYE OPENS THE GATE. WAKE IT FIRST, THEN SEND THE LASER HOME.", B_gate, S_gate, 0 },
    { "CAUSTICA", "EVERYTHING YOU HAVE LEARNED. ONE LENS, USED MORE THAN ONCE.", B_finale, S_finale, 0 },

    { "MIRROR MAZE", "THREE MIRRORS, ONE LASER. THE CROSSED EYE MUST STAY ASLEEP.", B_maze, S_maze, 1 },
    { "SOLAR FURNACE", "A CURVED MIRROR IS A LENS THAT BOUNCES. SLIDE AND TILT IT TO FEED THE FURNACE.", B_furnace, S_furnace, 1 },
    { "SPREAD THIN", "THE GENTLE EYE HATES GLARE. A HOLLOW LENS SPREADS THE BEAM OUT.", B_spread, S_spread, 1 },
    { "OIL SLICK", "CLICK UNDER THE TANK TO CHANGE THE LIQUID. OIL DRINKS BLUE LIGHT AND BENDS HARDER.", B_oil, S_oil, 1 },
    { "KEYHOLE", "THE CANDLE IS LOCKED AWAY. BRING THE SUN ROUND AND FOCUS IT THROUGH THE KEYHOLE.", B_keyhole, S_keyhole, 1 },
    { "UNDERTOW", "UNDER WATER, A SHALLOW RAY CANNOT LEAVE. IT BOUNCES OFF THE SURFACE FROM BELOW.", B_undertow, S_undertow, 1 },
    { "RECOMBINE", "A SECOND PRISM, TURNED THE OTHER WAY, GATHERS THE RAINBOW BACK INTO WHITE.", B_recombine, S_recombine, 1 },
    { "FOLDED RAINBOW", "THE SPECTRUM NEEDS ROOM TO SPREAD. FOLD IT WITH THE MIRROR UP THROUGH THE SLOT.", B_fold, S_fold, 1 },
    { "FROSTED", "FROSTED GLASS SCATTERS A LASER INTO A SOFT FAN. THREE EYES, ONE BEAM.", B_frost, S_frost, 1 },

    { "LUMINA", "THE CRYSTAL DRINKS BLUE LIGHT AND GLOWS GREEN IN EVERY DIRECTION.", B_lumina, S_lumina, 2 },
    { "RUBY LADDER", "RUBY DRINKS GREEN AND GLOWS RED. CLIMB THE LADDER: BLUE, GREEN, RED.", B_ruby, S_ruby, 2 },
    { "SNAP", "BURN THROUGH THE ROPE AND THE LENS WILL FALL INTO THE SUN.", B_snap, S_snap, 2 },
    { "GLASSBLOWER", "HOT ENOUGH SAND BECOMES GLASS. A GLASS BALL IS A VERY STRONG LENS.", B_glass, S_glass, 2 },
    { "MIRAGE", "MIRAGE GLASS IS DENSER ON ONE SIDE, SO LIGHT CURVES INSIDE IT. TURN IT OVER TO CURVE THE OTHER WAY.", B_mirage, S_mirage, 2 },
    { "RELAY", "WHILE THE DIAMOND EYE SEES RED, THE SWITCH MIRROR TURNS.", B_relay, S_relay, 2 },
    { "LIGHTHOUSE", "THE LAMP SWEEPS BY ITSELF. A LATCH EYE STAYS OPEN ONCE IT HAS SEEN LIGHT.", B_light, S_light, 2 },
    { "MAGNUM OPUS", "ONE LENS. MAKE GLASS, LIGHT THE CANDLE, WAKE THE CRYSTAL.", B_opus, S_opus, 2 },

    { "BUBBLE", "A BUBBLE IN WATER IS A LENS TURNED INSIDE OUT. IT PUSHES LIGHT APART.", B_bubble, S_auto, 3 },
    { "SIDESTEP", "A TILTED BLOCK OF GLASS DOES NOT TURN A BEAM. IT SHIFTS IT SIDEWAYS.", B_sidestep, S_auto, 3 },
    { "DEEP FOCUS", "THE LENS IS FIXED AND THE EYE IS TOO DEEP. WATER PUSHES A FOCUS FARTHER AWAY.", B_deepfocus, S_auto, 3 },
    { "UPSIDE DOWN", "TWO LENSES MADE OF AIR. UNDER WATER, THE WRONG SHAPE IS THE RIGHT ONE.", B_upside, S_auto, 3 },
    { "TWO TANKS", "OIL DRINKS BLUE AND WATER LETS IT PASS. EACH EYE WANTS A DIFFERENT TANK.", B_twotanks, S_auto, 3 },
    { "OVER THE WALL", "THE WALL STOPS SHORT OF THE SURFACE. SO CAN THE LIGHT.", B_overwall, S_auto, 3 },
    { "TWO FISH", "BOTH FISH MUST DANCE AT ONCE. SHARE THE LIGHT, THEN KEEP STIRRING.", B_twofish, S_auto, 3 },
    { "GLACIER", "TWO BLOCKS OF ICE, ONE TANK. THE LASER NEEDS ALL OF THE WATER.", B_glacier, S_auto, 3 },
    { "TIDE TABLE", "FILL THE TANK TO BEND THE LASER ONTO THE CRYSTAL, THEN LET ITS GLOW OUT.", B_tidetable, S_auto, 3 },

    { "THE SLIT", "TURN THE PRISM UNTIL ONLY GREEN SLIPS THROUGH THE GAP.", B_slit, S_auto, 4 },
    { "DUET", "A HALF-SILVERED PANE CAN ALSO LAY ONE BEAM ON TOP OF ANOTHER.", B_duet, S_auto, 4 },
    { "TRIAD", "RED, GREEN AND BLUE ON ONE LINE MAKE WHITE.", B_triad, S_auto, 4 },
    { "OVERLAP", "THERE IS NO GREEN FILTER. TWO FILTERS TOGETHER PASS ONLY WHAT THEY SHARE.", B_overlap, S_auto, 4 },
    { "GATHERING", "A LENS CAN CATCH A WHOLE RAINBOW AND BRING IT BACK TO ONE WHITE POINT.", B_gathering, S_auto, 4 },
    { "TWO BIRDS", "THE CRYSTAL KEEPS THE BLUE. WHAT IS LEFT OF WHITE, WITHOUT ITS BLUE?", B_twobirds, S_auto, 4 },
    { "BLUE HARVEST", "ONLY THE BLUE EDGE OF THE RAINBOW FEEDS THE CRYSTAL. LEAVE THE RED ALONE.", B_harvest, S_auto, 4 },
    { "TITHE", "TAKE HALF THE WHITE BEFORE THE PRISM SPENDS IT.", B_tithe, S_auto, 4 },
    { "ALLOY", "RED LASERS PASS THROUGH LUMINA. SO MIX THE RED WITH THE GLOW.", B_alloy, S_auto, 4 },

    { "PINWHEEL", "FEED THE TURNING MIRROR THROUGH THE SLOT, THEN CATCH ITS LIGHT ON THE WAY ROUND.", B_pinwheel, S_auto, 5 },
    { "CURTAIN", "THE CROSSED EYE CANNOT SLEEP IN THE SUN. SOMETHING HEAVY HANGS NEARBY.", B_curtain, S_auto, 5 },
    { "DOUBLE DROP", "TWO ROPES HOLD THE LENS AND THE MIRROR. ONE LASER CAN BURN THEM BOTH.", B_doubledrop, S_auto, 5 },
    { "HOLD THE DOOR", "THIS GATE CLOSES AGAIN WHEN ITS EYE GOES DARK. KEEP SOME LIGHT ON IT.", B_holddoor, S_auto, 5 },
    { "COMBINATION", "EACH KEY OPENS THE WAY TO THE NEXT. ONE MIRROR MUST DO ALL OF IT.", B_combination, S_auto, 5 },
    { "BLACKOUT", "THIS KEY WORKS IN THE DARK. THE SCREEN CAN BE MOVED.", B_blackout, S_auto, 5 },
    { "METRONOME", "THE LAMP SWINGS. A LENS ONE FOCUS AWAY TURNS SWINGING INTO SLIDING.", B_metronome, S_auto, 5 },
    { "LAMPLIGHTER", "THE KEY HIDES FROM THE SUN, BUT NOT FROM A CANDLE.", B_lamplighter, S_auto, 5 },
    { "CONTRAPTION", "ROPE, LENS, CANDLE, KEY, MIRROR. YOU ONLY HAVE TO START IT.", B_contraption, S_auto, 5 },

    { "DIMMER", "GENTLE EYES. EACH HALF-SILVERED PANE CUTS A BEAM IN HALF.", B_dimmer, S_auto, 6 },
    { "TWO PIPES", "ONE LAMP, TWO GLASS FIBERS.", B_twopipes, S_auto, 6 },
    { "PINHOLES", "LIGHT SPREADS, SO GATHER IT, PASS THE PINHOLE, AND GATHER IT AGAIN.", B_pinholes, S_auto, 6 },
    { "TELESCOPE", "A BIG LENS AND A SMALL ONE, SPACED JUST RIGHT, MAKE A WIDE BEAM NARROW AND KEEP IT STRAIGHT.", B_telescope, S_auto, 6 },
    { "OVER THE DUNES", "ONE MIRROR CANNOT CLIMB THE DUNE AND COME DOWN AGAIN. BEND THE AIR FIRST.", B_dunes, S_auto, 6 },
    { "TWIN KILN", "TWO PILES OF SAND, TWO GLASS BALLS. THE LASER THREADS THEM BOTH.", B_twinkiln, S_auto, 6 },
    { "DEEP LANTERN", "THE CRYSTAL LIES UNDER OIL, AND OIL DRINKS BLUE.", B_lantern, S_auto, 6 },
    { "LABYRINTH", "FIVE MIRRORS.", B_labyrinth, S_auto, 6 },
    { "GRAND CAUSTICA", "ONE SUN, ONE LENS, THREE FIRES TO LIGHT. THE BLUE, THE RED AND THE DARK ROOM ALL WAIT.", B_grand, S_auto, 6 },
};
static const int NUM_LEVELS = sizeof LEVELS / sizeof LEVELS[0];

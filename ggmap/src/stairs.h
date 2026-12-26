// stairs.h - live stairs: a box with settings and one textured step, and the brushes that follow from it
#pragma once
#include "tex.h"

enum { SP_TREAD, SP_RISER, SP_SIDE, SP_FSIDE, SP_BACK, SP_WALL, SP_COUNT, SP_HIDDEN = -1 };
static const char* const SPN[SP_COUNT] = { "Tread", "Riser", "Side", "Filler", "Back", "Walls" };
enum { SU_TRI, SU_SOLID, SU_SLAB, SU_OPEN, SU_COUNT };
static const char* const SUN[SU_COUNT] = { "Triangles + filler", "Solid blocks", "Sloped slab", "Open steps" };
enum { SC_STRAIGHT, SC_LEFT, SC_RIGHT, SC_COUNT };
static const char* const SCN[SC_COUNT] = { "Straight", "90 degrees left", "90 degrees right" };
struct StairOpt { bool byHeight = true; int count = 8; double rise = 16; bool shortFirst = false, topTread = true, whole = true; int under = SU_TRI; double thick = 16, border = 0, rail = 16; bool lock = false; int curve = SC_STRAIGHT; double width = 64, deep = 16; int ell = 0; };   // ell: a landing and the same stairs again on top, 1 to the left, 2 to the right. lock: count steps of a fixed size, the box follows from them. width: of curved stairs. deep: of locked curved steps, along their middle
struct StairPart { FaceTex t; bool fitU = false, fitV = false; double repU = 1, repV = 1, stepU = 0, stepV = 0; };   // t is measured from the nose of the step (sides: from the whole staircase), so every step gets the same picture
struct StairPiece { int kind, step, side = 0, flight = 0; };   // kind 0: a step, 1: the filler below, 2: a side wall, 3: the landing of an L. side: which wall, for curves. flight 1: the upper half of an L
struct StairNode { int from = -1; double x = 0, y = 0, z = 0, w = 64, land = 0; int fill = 0; };   // of designed stairs: a landing, in the axes of the stairs, and the flight that leads to it. land: smallest depth. fill: 0 as it fits, 1 down to the ground, 2 open below
struct NetFlight { bool ok = false, flat = false, touch = false, hang = false, bad = false, cross = false; int lo = 0, hi = 0, N = 0, T = 1; double L = 0, W = 0, H = 0, z = 0, r = 0, t = 1, rem = 0, room = 1e9; V3 O, R, S, q[4]; };   // touch: no length, its landings meet. q: seen from above
struct NetLand { double t = 0, room = 1e9; bool bad = false, hang = false, cross = false; std::vector<V3> p; std::vector<int> e; };   // e: which flight ends on that edge
struct Stair {
    std::vector<StairNode> net;   // not empty: designed stairs, see stairnet.h
    V3 O, R{ 1, 0, 0 }, S{ 0, 1, 0 }, U{ 0, 0, 1 }; double L = 0, W = 0, H = 0;   // low front corner, then run, across (to the left), up. Curves start along the run too
    StairOpt o; bool sheet = true; StairPart part[SP_COUNT]; std::vector<BrushP> made; std::vector<StairPiece> kinds; bool dirty = true;   // made: the brushes as they were last built, to notice edits
};
struct StairPlan { int N = 1, T = 1; double r = 1, first = 1, t = 1, rem = 0, bw = 0; bool tri = true, curve = false, level = false; std::vector<V3> ring[4]; std::vector<NetFlight> fl; std::vector<NetLand> la; };
static void netPlan(const Stair& s, StairPlan& p); static int netPartOf(const Stair& s, const StairPlan& p, StairPiece k, V3 nw); static V3 netNl(const Stair& s, const StairPlan& p, StairPiece k, V3 nw); static Mat netFrame(const Stair& s, const StairPlan& p, int part, StairPiece k); static int netEdge(const Stair& s, int i, V3 nw);
static void netPieces(const Stair& s, const StairPlan& p, const std::function<void(Brush&, StairPiece)>& keep); static bool netResize(Stair& s, int k, double d); static void netBox(Stair& s); static void netDone(Stair& s, bool byRise); static void netSlope(Stair& s, bool on); static void netScale(Stair& s, V3 f);
// ring: corners of a curve seen from above, right to left: wall, steps, wall. z is the way walked so far

static bool wholeD(double v) { return fabs(v - floor(v + .5)) < 1e-6; }
static bool axisV(V3 v) { for (int i = 0; i < 3; i++) if (fabs(fabs(v[i]) - 1) < 1e-9) return true; return false; }

// ---- curves: a quarter turn around a corner of the box ----
static double stairWide(const Stair& s) { return s.o.curve ? std::max(1., std::min(s.o.width, std::min(s.L, s.W))) : s.W; }
static double stairEntry(const Stair& s) { return s.o.curve == SC_RIGHT ? s.W - stairWide(s) : 0; }   // where the first step begins, across
static double stairArc(const Stair& s, double grow = 0) {   // length along the middle of the steps, if the box was that much bigger
    double L = s.L + grow, W = s.W + grow, w = std::max(1., std::min(s.o.width, std::min(L, W))), a = L - w / 2, b = W - w / 2, r = 0; const int n = 64; for (int i = 0; i < n; i++) { double q = (i + .5) / n * DPI / 2; r += hypot(a * cos(q), b * sin(q)); } return r * DPI / 2 / n;
}
static bool stairOnGrid(const Stair& s) { return s.o.whole && axisV(s.R) && axisV(s.U) && wholeD(s.L) && wholeD(s.W); }
static double stairGrow(const Stair& s, double arc) {   // how much bigger the box has to be for that length
    double lo = 1 - std::min(s.L, s.W), hi = std::max(1., arc); if (fabs(stairArc(s) - arc) < 1e-6) return 0; if (stairArc(s, lo) >= arc) return lo; for (int i = 0; i < 30 && stairArc(s, hi) < arc; i++) hi *= 2;
    for (int i = 0; i < 60; i++) { double m = (lo + hi) / 2; (stairArc(s, m) < arc ? lo : hi) = m; } return stairOnGrid(s) ? floor(hi + .5) : hi;
}
static V3 ringPt(const StairPlan& p, StairPiece k, int c) { int j = k.kind == 2 ? k.side * 2 : 1; V3 v = p.ring[c > 1 ? j + 1 : j][k.step + (c == 1 || c == 2)]; v.z = 0; return v; }   // corners of a piece: 0 front right, 1 back right, 2 back left, 3 front left
static void stairRings(const Stair& s, StairPlan& p) {
    double w = stairWide(s), ds[4] = { 0, p.bw, w - p.bw, w }; for (int pass = stairOnGrid(s) ? 0 : 1; pass < 2; pass++) {   // on whole units first, if the steps survive that
        for (int j = 0; j < 4; j++) {
            double d = ds[s.o.curve == SC_LEFT ? j : 3 - j], a = std::max(0., s.L - d), b = std::max(0., s.W - d); auto& r = p.ring[j]; r.clear();
            for (int i = 0; i <= p.T; i++) { double q = DPI / 2 * i / p.T, sn = i == p.T ? 1 : sin(q), cs = i == p.T ? 0 : cos(q); V3 v(a * sn, s.o.curve == SC_LEFT ? s.W - b * cs : b * cs, 0); if (!pass) v = snapV(v, 1); if (i) { V3 u = r.back(); v.z = u.z + hypot(v.x - u.x, v.y - u.y); } r.push_back(v); }
        }
        bool ok = true; for (int kind = 0; kind < (p.bw > 0 ? 3 : 1) && ok; kind++) for (int i = 0; i < p.T && ok; i++) { StairPiece k{ kind ? 2 : 0, i, kind == 2 }; V3 q[4]; for (int c = 0; c < 4; c++) q[c] = ringPt(p, k, c); ok = len(q[3] - q[0]) > .5 && len(q[2] - q[1]) > .5 && newell({ q[0], q[1], q[2], q[3] }).z > .5; for (int c = 0; c < 4; c++) ok &= cross(q[(c + 1) % 4] - q[c], q[(c + 2) % 4] - q[(c + 1) % 4]).z > -1e-9; } if (ok) break;
    }
}

static StairPlan stairPlan(const Stair& s) {
    StairPlan p; const StairOpt& o = s.o; p.tri = o.under == SU_TRI; if (!s.net.empty()) { netPlan(s, p); return p; } p.curve = o.curve != SC_STRAIGHT; p.bw = std::min(std::max(0., o.border), stairWide(s) * .45); double rise = std::max(1., o.rise);
    p.N = std::max(1, std::min(256, o.byHeight && !o.lock ? (int)std::min(1e6, ceil(s.H / rise - 1e-6)) : o.count)); bool grid = o.whole && !o.lock && axisV(s.R) && axisV(s.U), sf = o.byHeight && !o.lock && o.shortFirst && !p.tri && p.N > 1 && s.H > rise * (p.N - 1);
    if (grid && o.byHeight && !sf && wholeD(s.H) && !wholeD(s.H / p.N)) for (int n = p.N + 1; n <= std::min(256, p.N + std::max(2, p.N / 2)); n++) if (wholeD(s.H / n)) { p.N = n; break; }   // a few more steps, if that gives them a whole height
    p.T = o.topTread ? p.N : std::max(1, p.N - 1); p.r = sf ? rise : s.H / p.N; p.first = sf ? s.H - rise * (p.N - 1) : p.r; p.t = s.L / p.T;
    if (p.curve) { p.t = o.lock ? std::max(.01, o.deep) : stairArc(s) / p.T; stairRings(s, p); return p; }
    if (grid && wholeD(s.L) && !wholeD(p.t)) { double f = floor(s.L / p.T + 1e-6), re = s.L - f * p.T; if (f >= 1 && re < f) { p.t = f; p.rem = re; } }   // what is left over goes to the last tread
    return p;
}

// ---- the box ----
static V3 stairN(const Stair& s, int k) { V3 a = k < 2 ? s.R : k < 4 ? s.S : s.U; return k & 1 ? a : -a; }   // sides: 0 front, 1 back, 2 right, 3 left, 4 bottom, 5 top
static double stairLen(const Stair& s, int k) { return k < 2 ? s.L : k < 4 ? s.W : s.H; }
static V3 stairMid(const Stair& s, int k) { return s.O + s.R * (s.L * .5) + s.S * (s.W * .5) + s.U * (s.H * .5) + stairN(s, k) * (stairLen(s, k) * .5); }
static Plane stairSide(const Stair& s, int k) { Plane p; p.n = stairN(s, k); p.d = dot(p.n, stairMid(s, k)); return p; }
// Locked angle: every step keeps its height and depth, so the box only grows and shrinks by whole steps, along the slope
static void stairFit(Stair& s, double rise, double deep) {   // the first step stays where it is
    int T = s.o.topTread ? s.o.count : std::max(1, s.o.count - 1); s.H = cleanD(s.o.count * rise); s.dirty = true; if (!s.o.curve) { s.L = cleanD(T * deep); return; }
    s.o.deep = deep; double g = stairGrow(s, T * deep), w = s.W; s.L = cleanD(s.L + g); s.W = cleanD(s.W + g); if (s.o.curve == SC_RIGHT) s.O = s.O + s.S * (w - s.W);
}
static void stairLock(Stair& s) { s.o.lock = false; StairPlan p = stairPlan(s); s.o.lock = true; s.o.count = p.N; stairFit(s, p.r, p.t); }
static void stairUnlock(Stair& s) { int n = s.o.count; double r = s.H / n; s.o.lock = false; s.dirty = true; if (stairPlan(s).N != n) s.o.rise = r; if (stairPlan(s).N != n) s.o.byHeight = false; }   // looks the same at first
static void stairReshape(Stair& s, int curve) {   // same width, same start, about the same length
    double w = stairWide(s), run = s.o.curve ? stairArc(s) : s.L, e = stairEntry(s), g = s.o.whole ? 1 : 0; for (double q : { 8., 16. }) if (fabs(s.L - snapTo(s.L, q)) + fabs(s.W - snapTo(s.W, q)) < 1e-6) g = q; int old = s.o.curve; s.o.curve = curve; s.dirty = true;
    if (!old) { s.o.width = w; s.L = s.W = std::max(w, snapTo(2 * run / DPI + w / 2, g)); } else if (!curve) { s.W = w; s.L = std::max(1., snapTo(run, g)); } s.O = s.O + s.S * (e - stairEntry(s));
}
static void stairSetOpt(Stair& s, const StairOpt& o, double rise, double deep) {
    if (!s.net.empty()) { bool on = o.lock, had = s.o.lock; s.o = o; s.o.curve = s.o.ell = 0; s.o.lock = had; s.dirty = true; if (on && !had) { s.o.lock = true; s.o.rise = std::max(1., rise); s.o.deep = std::max(1., deep); netDone(s, true); } else if (on != had) netSlope(s, on); else if (on) { for (auto& n : s.net) n.z *= rise / o.rise; s.o.rise = rise; s.o.deep = deep; netDone(s, true); } else netBox(s); return; }
    bool was = s.o.lock; int old = s.o.curve; if (o.curve != old) stairReshape(s, o.curve); double w = o.curve != old ? s.o.width : o.width; s.o = o; s.o.width = w; s.dirty = true; if (o.lock && !was) stairLock(s); else if (was && !o.lock) stairUnlock(s); else if (o.lock) stairFit(s, rise, deep);
}
static bool stairSteps(const Stair& s, int k) { return s.net.empty() && s.o.lock && (s.o.curve || k < 2 || k > 3); }
static int stairMore(const Stair& s, int k, double d) {   // how many steps a pull by d adds
    StairPlan p = stairPlan(s); double n; int lo = s.o.topTread ? 1 : 2; if (s.o.curve) { double m = 1 - std::min(s.L, s.W); lo = std::max(lo, (int)ceil(stairArc(s, m) / p.t - 1e-6) + p.N - p.T); n = k < 4 ? floor(stairArc(s, std::max(d, m)) / p.t + .5) - p.T : floor(d / p.r + .5); } else n = floor(d / (k < 2 ? p.t : p.r) + .5);
    lo = std::min(p.N, lo); return (int)std::max((double)(lo - p.N), std::min((double)(256 - p.N), n));
}
static double stairSnap(const Stair& s, int k, double d) { StairPlan p = stairPlan(s); int n = stairMore(s, k, d); return !n ? 0 : s.o.curve && k < 4 ? stairGrow(s, (p.T + n) * p.t) : n * (k < 2 ? p.t : p.r); }
static V3 stairEnd(const Stair& s) { return s.O + s.R * s.L + s.S * (s.o.curve == SC_LEFT ? s.W : 0) + s.U * s.H; }   // a corner of the last step
static bool stairResize(Stair& s, int k, double d) {
    if (!s.net.empty()) return netResize(s, k, d);
    if (stairSteps(s, k)) { int n = stairMore(s, k, d); if (!n) return false; StairPlan p = stairPlan(s); V3 end = stairEnd(s); s.o.count = p.N + n; stairFit(s, p.r, p.t); if (k == 0 || k == 4 || k == (s.o.curve == SC_RIGHT ? 3 : 2)) s.O = s.O + end - stairEnd(s); return true; }   // the other end stays where it is
    double& e = k < 2 ? s.L : k < 4 ? s.W : s.H; if (e + d < 1) return false; e += d; if (!(k & 1)) s.O = s.O + stairN(s, k) * d; s.dirty = true; return true;
}
static void stairFix(Stair& s) { if (dot(cross(s.R, s.S), s.U) < 0) { s.O = s.O + s.S * s.W; s.S = -s.S; if (s.o.curve) s.o.curve = SC_LEFT + SC_RIGHT - s.o.curve; if (s.o.ell) s.o.ell = 3 - s.o.ell; for (auto& n : s.net) n.y = cleanD(s.W - n.y); } }   // right-handed, so textures are never mirrored
static void stairMove(Stair& s, const Mat& m) {
    double a = s.L * s.W, c = s.o.curve ? stairArc(s) : 1; const V3 old(s.L, s.W, s.H); s.O = m.pt(s.O); V3 r = m.dir(s.R) * s.L, q = m.dir(s.S) * s.W, u = m.dir(s.U) * s.H; s.R = norm(r); s.S = norm(q); s.U = norm(u); s.L = cleanD(len(r)); s.W = cleanD(len(q)); s.H = cleanD(len(u)); if (!s.net.empty()) { V3 f(s.L / old.x, s.W / old.y, s.H / old.z); if (fabs(f.x - 1) + fabs(f.y - 1) + fabs(f.z - 1) > 1e-3) { netScale(s, f); for (auto& n : s.net) { n.w *= sqrt(f.x * f.y); n.land *= sqrt(f.x * f.y); } netBox(s); } } stairFix(s); s.dirty = true;
    if (s.o.curve && fabs(s.L * s.W / a - 1) > 1e-6) { s.o.width *= sqrt(s.L * s.W / a); s.o.deep *= stairArc(s) / c; }
}
static V3 stairLocal(const Stair& s, V3 n) { return V3(dot(n, s.R), dot(n, s.S), dot(n, s.U)); }
static int stairEll(const Stair& s) { return s.o.curve ? 0 : s.o.ell; }
struct StairAxes { V3 O, R, S; };
static StairAxes stairAxes(const Stair& s, int flight) {   // the upper half of an L starts behind the landing, which is as deep as the stairs are wide
    if (!flight || !stairEll(s)) return { s.O, s.R, s.S }; if (s.o.ell == 1) return { s.O + s.R * (s.L + s.W) + s.S * s.W + s.U * s.H, s.S, -s.R }; return { s.O + s.R * s.L + s.U * s.H, -s.S, s.R };
}
static StairPiece facing(const Stair& s, StairPiece k, V3 nw) { if (!s.net.empty()) { if (k.kind == 3) k.step = std::max(0, netEdge(s, k.flight, nw)); return k; } if (k.kind == 3 && dot(nw, s.R) > .99) k.flight = 1; return k; }   // the far side of the landing goes on along the upper half

// ---- one step's textures, for all steps ----
static int caulkMat() { return std::max(0, matFind("tools/nodraw")); }
static V3 stairNl(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {   // which way a side looks, in the axes of the stairs. For curves: as if they were straight. Zero: a cut inside a wall
    if (!s.net.empty()) return netNl(s, p, k, nw); StairAxes ax = stairAxes(s, facing(s, k, nw).flight); V3 n(dot(nw, ax.R), dot(nw, ax.S), dot(nw, s.U)), r; if (!p.curve) return n; if (fabs(n.z) > 1 - 1e-9) return V3(0, 0, n.z > 0 ? 1 : -1); if (fabs(n.z) > 1e-7) return k.kind == 0 ? V3(.7, 0, -.7) : V3(-.7, 0, .7);
    static const int E[4][2] = { { 3, 0 }, { 1, 2 }, { 0, 1 }, { 2, 3 } }; static const V3 D[4] = { V3(-1, 0, 0), V3(1, 0, 0), V3(0, -1, 0), V3(0, 1, 0) }; double best = 1 - 1e-6; for (int i = 0; i < 4; i++) { V3 e = ringPt(p, k, E[i][1]) - ringPt(p, k, E[i][0]); if (len(e) < 1e-6) continue; double d = dot(norm(V3(e.y, -e.x, 0)), n); if (d > best + 1e-9) { best = d; r = D[i]; } } return r;
}
static int partOf(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {
    if (!s.net.empty()) return netPartOf(s, p, k, nw); V3 n = stairNl(s, p, k, nw); if (p.curve) { bool end = n.x < -.99 ? k.step == 0 : k.step == p.T - 1; if (len(n) < .5) return SP_HIDDEN; if (fabs(n.x) > .99) { if (k.kind == 2) return end ? SP_WALL : SP_HIDDEN; if (k.kind == 1 && (n.x < 0 || !end)) return SP_HIDDEN; if (k.kind == 0 && p.tri && n.x > 0) return end ? SP_BACK : SP_HIDDEN; } }
    if (stairEll(s)) {
        bool full = p.tri || s.o.under == SU_SOLID;   // reaches the ground
        if (k.kind == 3) { V3 q = stairLocal(s, nw); if (q.z > .9) return SP_TREAD; if (q.z < -.9) return SP_BACK; if (q.x < -.99) return p.T < p.N ? SP_RISER : SP_HIDDEN; bool in = (s.o.ell == 1 ? q.y : -q.y) > .99; double rail = std::max(0., s.o.rail) + 1e-6; if (p.bw > 0 && (in ? full && p.first - p.r + rail < 0 : p.T < p.N && rail < p.r)) return SP_SIDE; /* a low wall leaves a bit of it in sight */ if (in ? full : p.bw > 0) return SP_HIDDEN; return p.tri ? SP_FSIDE : SP_SIDE; }
        if (k.kind == 1 && (n.x < -.99 || (n.x > .99 && !k.flight))) return SP_HIDDEN; if (k.kind == 0 && !k.flight && n.x > .99 && k.step == p.T - 1 && (full || p.T == p.N)) return SP_HIDDEN;
    }
    if (fabs(n.y) > .99) return k.kind == 0 ? SP_SIDE : k.kind == 1 ? SP_FSIDE : SP_WALL; if (k.kind == 2) return SP_WALL; if (n.z > .5 && fabs(n.x) < 1e-6) return SP_TREAD; if (k.kind == 1) return n.z > 1e-9 ? SP_HIDDEN : SP_BACK;
    if (n.x < -.99) return SP_RISER; if (p.tri || (s.o.under == SU_SOLID && n.x > .99 && k.step < p.T - 1)) return SP_HIDDEN; return SP_BACK;
}
static int lastStep(const Stair& s, const StairPlan& p, StairPiece k) { return s.net.empty() ? p.T - 1 : k.step; }   // whose tread the flat end of a filler belongs to
static bool partAuto(int part, V3 n) { return part == SP_BACK || ((part == SP_WALL || part == SP_SIDE || part == SP_FSIDE) && fabs(n.y) <= .99); }   // surfaces that only take the texture and its size
static V3 partN(int part) { return part == SP_TREAD ? V3(0, 0, 1) : part == SP_RISER ? V3(-1, 0, 0) : part == SP_BACK ? V3(1, 0, 0) : V3(0, -1, 0); }
static Mat partFrame(const Stair& s, const StairPlan& p, int part, StairPiece k, bool left) {
    if (!s.net.empty()) return netFrame(s, p, part, k); const StairAxes ax = stairAxes(s, k.flight); Mat m; m.x = ax.R; m.y = ax.S; m.z = s.U; m.t = ax.O; bool nose = part == SP_TREAD || part == SP_RISER, own = nose || (part == SP_SIDE && !s.sheet && k.kind != 3); if (own) m.t = m.t + s.U * (k.kind == 3 ? s.H : p.first + p.r * k.step);
    if (!p.curve) { if (own) m.t = m.t + ax.S * p.bw + ax.R * (k.kind == 3 ? s.L : p.t * k.step); else if (k.flight && stairEll(s)) m.t = m.t - s.U * s.H - ax.R * (left == (s.o.ell == 2) ? s.L + 2 * s.W : s.L); return m; }   // sheets run on around the corner
    auto dir = [&](V3 v) { return s.R * v.x + s.S * v.y; };
    if (nose) { V3 a = ringPt(p, k, 0); m.y = norm(dir(ringPt(p, k, 3) - a)); m.x = cross(m.y, m.z); m.t = m.t + dir(a); return m; }
    int a = left ? 3 : 0, b = left ? 2 : 1; if (len(ringPt(p, k, b) - ringPt(p, k, a)) < 1e-6) { left = !left; a = 3 - a; b = 3 - b; } V3 v = ringPt(p, k, a); m.x = norm(dir(ringPt(p, k, b) - v)); m.y = cross(m.z, m.x); m.t = m.t + dir(v); if (!own) m.t = m.t - m.x * p.ring[(k.kind == 2 ? k.side * 2 : 1) + left][k.step].z; return m;   // sheets run on around the curve
}
static FaceTex partTex(const Stair& s, const StairPlan& p, StairPiece k, V3 nw, int part) {
    k = facing(s, k, nw); V3 n = stairNl(s, p, k, nw); bool hid = part == SP_HIDDEN, own = hid || partAuto(part, n); Mat m = partFrame(s, p, hid ? SP_BACK : part, k, !own && n.y > .99); V3 nf(dot(nw, m.x), dot(nw, m.y), dot(nw, m.z));
    FaceTex t; if (hid) { t.mat = caulkMat(); faceProject(t, nf, 1); transformTex(t, inverse(m)); return t; } const StairPart& q = s.part[part]; t = q.t;
    if (own) { double a = len(t.U), b = len(t.V); faceProject(t, nf, 1); t.U = t.U * a; t.V = t.V * b; } else { if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } t.uo += q.stepU * k.step; t.vo += q.stepV * k.step; } transformTex(t, inverse(m)); return t;
}
static FaceTex partPull(const Stair& s, const StairPlan& p, StairPiece k, V3 nw, int part, FaceTex t) { k = facing(s, k, nw); V3 n = stairNl(s, p, k, nw); transformTex(t, partFrame(s, p, part, k, n.y > .99)); const StairPart& q = s.part[part]; t.uo -= q.stepU * k.step; t.vo -= q.stepV * k.step; if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } return t; }   // the way back
static void partReset(StairPart& q, int part, int mat, double scale) {
    int keep = (int)q.t.contents; q = StairPart(); q.t.contents = (u32)keep; q.t.mat = mat; double d = 1 / scale; q.t.U = part == SP_TREAD || part == SP_RISER ? V3(0, -d, 0) : V3(d, 0, 0); q.t.V = part == SP_TREAD ? V3(-d, 0, 0) : V3(0, 0, -d); if (part == SP_BACK) q.t.U = V3(0, d, 0);
}
static void stairTextures(Stair& s, int mat, double scale) { bool tri = s.o.under == SU_TRI; for (int i = 0; i < SP_COUNT; i++) partReset(s.part[i], i, tri && (i == SP_FSIDE || i == SP_BACK) ? caulkMat() : mat, scale); }

// ---- the brushes ----
static void stairPieces(const Stair& s, std::vector<Brush>& out, std::vector<StairPiece>& ks) {
    out.clear(); ks.clear(); const StairPlan p = stairPlan(s);
    auto keep = [&](Brush& q, StairPiece k) {
        if (volume(q) < 1e-3) return;
        for (auto& f : q.f) {
            int part = partOf(s, p, k, f.p.n); StairPiece fk = k; if (k.kind == 1 && part == SP_TREAD) fk.step = lastStep(s, p, k); f.t = partTex(s, p, fk, f.p.n, part); if (part == SP_HIDDEN || partAuto(part, stairNl(s, p, k, f.p.n))) continue;
            const StairPart& c = s.part[part]; if (!c.fitU && !c.fitV) continue; UVBox b;
            if (!s.net.empty()) { fk = facing(s, fk, f.p.n); const Mat m = partFrame(s, p, part, fk, false); const double base = part == SP_RISER ? dot(m.t, s.U) - p.fl[k.kind == 3 ? std::max(1, fk.step) : k.flight].r : -1e30; if (k.kind == 3 && part == SP_TREAD) for (int i = 0; i < 4; i++) { V3 v = m.t + m.x * (i & 1 ? p.t : 0) + m.y * (i & 2 ? s.net[std::max(1, k.flight)].w - 2 * p.bw : 0); b.add(f.t.u(v), f.t.v(v)); } else for (int i : f.idx) { V3 v = q.v[i]; double z = dot(v, s.U); if (z < base) v = v + s.U * (base - z); b.add(f.t.u(v), f.t.v(v)); } }
            else { double low = part != SP_RISER ? -1e30 : k.kind == 3 ? s.H - p.r : p.first + p.r * k.step - (k.step ? p.r : p.first); const V3 on = stairAxes(s, k.flight).O;
            if (k.kind == 3 && part == SP_TREAD) for (int i = 0; i < 4; i++) { V3 v = s.O + s.R * (s.L + (i & 1) * p.t) + s.S * (i & 2 ? s.W - p.bw : p.bw) + s.U * s.H; b.add(f.t.u(v), f.t.v(v)); }   // a landing repeats what fits on a tread
            else for (int i : f.idx) { V3 v = q.v[i]; double z = dot(v - on, s.U); if (z < low) v = v + s.U * (low - z); b.add(f.t.u(v), f.t.v(v)); }   // of a riser only the part that shows counts
            } const Material& m = g_mats[f.t.mat]; if (c.fitU && b.w() > 1e-9) { double g = m.w * c.repU / b.w(); f.t.U = f.t.U * g; f.t.uo = (f.t.uo - b.u0) * g; } if (c.fitV && b.h() > 1e-9) { double g = m.h * c.repV / b.h(); f.t.V = f.t.V * g; f.t.vo = (f.t.vo - b.v0) * g; }
        } out.push_back(q); ks.push_back(k);
    };
    auto bottom = [&](double top, double lo = 0) { return s.o.under <= SU_SOLID ? lo : s.o.under == SU_SLAB ? std::max(lo, top - p.r - s.o.thick) : std::max(lo, top - s.o.thick); };

    if (!s.net.empty()) { netPieces(s, p, [&](Brush& q, StairPiece k) { keep(q, k); }); return; }
    if (p.curve) {   // every step is a slice of the ring. Its slanted underside goes through the front edge and the corner at the back that is farther away, so all of it stays flat
        auto put = [&](V3 v, double z) { return s.O + s.R * v.x + s.S * v.y + s.U * z; };
        auto column = [&](std::vector<V3> o, double z0, double z1, const Plane* top, bool above, StairPiece k) { for (V3& v : o) v = put(v, z0); Brush q, c; if (z1 - z0 < 1e-6 || !prismBrush(o, s.U * (z1 - z0), FaceTex(), 1, q)) return; if (top) { Plane t = *top; if (above) { t.n = -t.n; t.d = -t.d; } if (!(splitBrush(q, t, FaceTex(), &c, nullptr) & 1)) return; q = c; } keep(q, k); };
        auto slope = [&](V3 a, V3 b, V3 c) { Plane t; t.n = norm(cross(b - a, c - a)); if (dot(t.n, s.U) < 0) t.n = -t.n; t.d = dot(t.n, a); return t; };
        for (int kind = 0; kind < (p.tri ? 2 : 1); kind++) for (int i = 0; i < p.T; i++) {
            StairPiece k{ kind, i }; std::vector<V3> q; for (int c = 0; c < 4; c++) q.push_back(ringPt(p, k, c)); double top = p.first + p.r * i; if (!p.tri) { column(q, bottom(top), top, nullptr, false, k); continue; }
            V3 e = norm(q[3] - q[0]); double d1 = fabs(cross(e, q[1] - q[0]).z), d2 = fabs(cross(e, q[2] - q[0]).z); Plane t = slope(put(q[0], top - p.r), put(q[3], top - p.r), put(d1 >= d2 ? q[1] : q[2], top)); column(q, kind ? 0 : top - p.r, top, &t, !kind, k);
        }
        if (p.bw > 0) for (int side = 0; side < 2; side++) for (int i = 0; i < p.T; i++) {   // two triangles per step, so the top has no jumps
            StairPiece k{ 2, i, side }; V3 q[4]; for (int c = 0; c < 4; c++) q[c] = ringPt(p, k, c); double z0 = p.first - p.r + std::max(0., s.o.rail) + p.r * i, z1 = z0 + p.r;
            for (int h = 0; h < 2; h++) { V3 a = h ? q[2] : q[0], b = q[1], c = q[3]; if (z1 < 1e-6 || len(cross(b - a, c - a)) < 1e-3) continue; Plane t = slope(put(a, h ? z1 : z0), put(b, z1), put(c, z0)); std::vector<V3> o = { a, b, c }; if (h) std::swap(o[1], o[2]); column(o, 0, z1, &t, false, k); }
        }
        return;
    }

    const int ell = stairEll(s); const double rail = std::max(0., s.o.rail), k = p.r / p.t, z0 = p.first - p.r + rail, z1 = z0 + k * (s.L - p.rem);
    for (int fl = 0; fl < (ell ? 2 : 1); fl++) {   // the upper half of an L is the same again, but it reaches down to the same ground
    const StairAxes ax = stairAxes(s, fl); const double lo = fl ? -s.H : 0; V3 b0 = ax.O + ax.S * p.bw, w = ax.S * (s.W - 2 * p.bw); auto at = [&](double x, double z) { return b0 + ax.R * x + s.U * z; };
    auto add = [&](const std::vector<V3>& o, V3 dir, int kind, int step) { Brush q; if (prismBrush(o, dir, FaceTex(), 1, q)) keep(q, StairPiece{ kind, step, 0, fl }); };
    for (int i = 0; i < p.T; i++) {
        double x0 = p.t * i, x1 = i == p.T - 1 && !p.tri ? s.L : p.t * (i + 1), top = p.first + p.r * i; if (p.tri) { add({ at(x0, top - p.r), at(x1, top), at(x0, top) }, w, 0, i); continue; }
        double bot = bottom(top, lo); add({ at(x0, bot), at(x1, bot), at(x1, top), at(x0, top) }, w, 0, i);
    }
    if (p.tri) { double h = p.r * p.T, x = p.t * p.T; std::vector<V3> o = { at(0, lo), at(s.L, lo), at(s.L, h) }; if (p.rem > 1e-6) o.push_back(at(x, h)); if (fl) o.push_back(at(0, 0)); add(o, w, 1, 0); }
    if (p.bw > 0) {   // the walls run parallel to the steps, the rail height counts from the line through their inner corners: one step height is flush with the front edges
        double x0 = z0 < lo ? (lo - z0) / k : 0;
        if (z1 > lo + 1e-6) for (int i = 0; i < 2; i++) { V3 a = i ? ax.O + ax.S * (s.W - p.bw) : ax.O; std::vector<V3> o = { a + ax.R * x0 + s.U * lo, a + ax.R * s.L + s.U * lo, a + ax.R * s.L + s.U * z1 }; if (p.rem > 1e-6) o.push_back(a + ax.R * (s.L - p.rem) + s.U * z1); if (z0 > lo + 1e-6) o.push_back(a + s.U * z0); add(o, ax.S * p.bw, 2, i); }
    }
    }
    if (!ell) return;

    // the landing, and with side walls the two walls around its outer corner and a post on the inner one
    auto box = [&](const StairAxes& ax, double xa, double xb, double ya, double yb, double za, double zb, StairPiece k) { if (xb - xa < 1e-6 || yb - ya < 1e-6 || zb - za < 1e-6) return; V3 o = ax.O + ax.S * ya; Brush q; if (prismBrush({ o + ax.R * xa + s.U * za, o + ax.R * xb + s.U * za, o + ax.R * xb + s.U * zb, o + ax.R * xa + s.U * zb }, ax.S * (yb - ya), FaceTex(), 1, q)) keep(q, k); };
    const StairAxes a0 = stairAxes(s, 0), a1 = stairAxes(s, 1); const bool left = ell == 1; const double hw = s.H + rail, bw = p.bw; box(a0, s.L, s.L + s.W - bw, left ? bw : 0, left ? s.W : s.W - bw, bottom(s.H), s.H, { 3, p.T }); if (bw <= 0) return;
    { double run = (hw - z1) / k, end = s.L + s.W; V3 a = s.O + s.S * (left ? 0 : s.W - bw); auto pt = [&](double x, double z) { return a + s.R * x + s.U * z; }; std::vector<V3> o = { pt(s.L, 0), pt(end, 0) }; if (run > 1e-6 && run < s.W - 1e-6) { o.push_back(pt(end, hw)); o.push_back(pt(s.L + run, hw)); } else o.push_back(pt(end, std::min(hw, z1 + k * s.W))); if (z1 > 1e-6) o.push_back(pt(s.L, z1)); Brush q; if (prismBrush(o, s.S * bw, FaceTex(), 1, q)) keep(q, { 2, left ? 0 : 1 }); }   // goes on rising if the landing is itself a step up
    box(a1, bw - s.W, 0, left ? 0 : s.W - bw, left ? bw : s.W, -s.H, rail, { 2, left ? 0 : 1, 0, 1 }); box(a1, -bw, 0, left ? s.W - bw : 0, left ? s.W : bw, 0, rail, { 2, left ? 1 : 0, 0, 1 });
}
#include "stairnet.h"

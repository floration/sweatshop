// stairs.h - live stairs: a box with settings and one textured step, and the brushes that follow from it
#pragma once
#include "tex.h"

enum { SP_TREAD, SP_RISER, SP_SIDE, SP_FSIDE, SP_BACK, SP_WALL, SP_COUNT, SP_HIDDEN = -1 };
static const char* const SPN[SP_COUNT] = { "Tread", "Riser", "Side", "Filler", "Back", "Walls" };
enum { SU_TRI, SU_SOLID, SU_SLAB, SU_OPEN, SU_COUNT };
static const char* const SUN[SU_COUNT] = { "Triangles + filler", "Solid blocks", "Sloped slab", "Open steps" };
enum { SC_STRAIGHT, SC_LEFT, SC_RIGHT, SC_COUNT };
static const char* const SCN[SC_COUNT] = { "Straight", "90 degrees left", "90 degrees right" };
struct StairOpt { bool byHeight = true; int count = 8; double rise = 16; bool shortFirst = false, topTread = true, whole = true; int under = SU_TRI; double thick = 16, border = 0, rail = 16; bool lock = false; int curve = SC_STRAIGHT; double width = 64, deep = 16; };   // lock: count steps of a fixed size, the box follows from them. width: of curved stairs. deep: of locked curved steps, along their middle
struct StairPart { FaceTex t; bool fitU = false, fitV = false; double repU = 1, repV = 1, stepU = 0, stepV = 0; };   // t is measured from the nose of the step (sides: from the whole staircase), so every step gets the same picture
struct StairPiece { int kind, step, side = 0; };   // kind 0: a step, 1: the filler below, 2: a side wall. side: which wall, for curves
struct Stair {
    V3 O, R{ 1, 0, 0 }, S{ 0, 1, 0 }, U{ 0, 0, 1 }; double L = 0, W = 0, H = 0;   // low front corner, then run, across (to the left), up. Curves start along the run too
    StairOpt o; bool sheet = true; StairPart part[SP_COUNT]; std::vector<BrushP> made; std::vector<StairPiece> kinds; bool dirty = true;   // made: the brushes as they were last built, to notice edits
};
struct StairPlan { int N = 1, T = 1; double r = 1, first = 1, t = 1, rem = 0, bw = 0; bool tri = true, curve = false; std::vector<V3> ring[4]; };   // ring: corners of a curve seen from above, right to left: wall, steps, wall. z is the way walked so far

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
    StairPlan p; const StairOpt& o = s.o; p.tri = o.under == SU_TRI; p.curve = o.curve != SC_STRAIGHT; p.bw = std::min(std::max(0., o.border), stairWide(s) * .45); double rise = std::max(1., o.rise);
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
    bool was = s.o.lock; int old = s.o.curve; if (o.curve != old) stairReshape(s, o.curve); double w = o.curve != old ? s.o.width : o.width; s.o = o; s.o.width = w; s.dirty = true; if (o.lock && !was) stairLock(s); else if (was && !o.lock) stairUnlock(s); else if (o.lock) stairFit(s, rise, deep);
}
static bool stairSteps(const Stair& s, int k) { return s.o.lock && (s.o.curve || k < 2 || k > 3); }
static int stairMore(const Stair& s, int k, double d) {   // how many steps a pull by d adds
    StairPlan p = stairPlan(s); double n; int lo = s.o.topTread ? 1 : 2; if (s.o.curve) { double m = 1 - std::min(s.L, s.W); lo = std::max(lo, (int)ceil(stairArc(s, m) / p.t - 1e-6) + p.N - p.T); n = k < 4 ? floor(stairArc(s, std::max(d, m)) / p.t + .5) - p.T : floor(d / p.r + .5); } else n = floor(d / (k < 2 ? p.t : p.r) + .5);
    lo = std::min(p.N, lo); return (int)std::max((double)(lo - p.N), std::min((double)(256 - p.N), n));
}
static double stairSnap(const Stair& s, int k, double d) { StairPlan p = stairPlan(s); int n = stairMore(s, k, d); return !n ? 0 : s.o.curve && k < 4 ? stairGrow(s, (p.T + n) * p.t) : n * (k < 2 ? p.t : p.r); }
static V3 stairEnd(const Stair& s) { return s.O + s.R * s.L + s.S * (s.o.curve == SC_LEFT ? s.W : 0) + s.U * s.H; }   // a corner of the last step
static bool stairResize(Stair& s, int k, double d) {
    if (stairSteps(s, k)) { int n = stairMore(s, k, d); if (!n) return false; StairPlan p = stairPlan(s); V3 end = stairEnd(s); s.o.count = p.N + n; stairFit(s, p.r, p.t); if (k == 0 || k == 4 || k == (s.o.curve == SC_RIGHT ? 3 : 2)) s.O = s.O + end - stairEnd(s); return true; }   // the other end stays where it is
    double& e = k < 2 ? s.L : k < 4 ? s.W : s.H; if (e + d < 1) return false; e += d; if (!(k & 1)) s.O = s.O + stairN(s, k) * d; s.dirty = true; return true;
}
static void stairFix(Stair& s) { if (dot(cross(s.R, s.S), s.U) < 0) { s.O = s.O + s.S * s.W; s.S = -s.S; if (s.o.curve) s.o.curve = SC_LEFT + SC_RIGHT - s.o.curve; } }   // right-handed, so textures are never mirrored
static void stairMove(Stair& s, const Mat& m) {
    double a = s.L * s.W, c = s.o.curve ? stairArc(s) : 1; s.O = m.pt(s.O); V3 r = m.dir(s.R) * s.L, q = m.dir(s.S) * s.W, u = m.dir(s.U) * s.H; s.R = norm(r); s.S = norm(q); s.U = norm(u); s.L = cleanD(len(r)); s.W = cleanD(len(q)); s.H = cleanD(len(u)); stairFix(s); s.dirty = true;
    if (s.o.curve && fabs(s.L * s.W / a - 1) > 1e-6) { s.o.width *= sqrt(s.L * s.W / a); s.o.deep *= stairArc(s) / c; }
}
static V3 stairLocal(const Stair& s, V3 n) { return V3(dot(n, s.R), dot(n, s.S), dot(n, s.U)); }

// ---- one step's textures, for all steps ----
static int caulkMat() { return std::max(0, matFind("tools/nodraw")); }
static V3 stairNl(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {   // which way a side looks, in the axes of the stairs. For curves: as if they were straight. Zero: a cut inside a wall
    V3 n = stairLocal(s, nw), r; if (!p.curve) return n; if (fabs(n.z) > 1 - 1e-9) return V3(0, 0, n.z > 0 ? 1 : -1); if (fabs(n.z) > 1e-7) return k.kind == 0 ? V3(.7, 0, -.7) : V3(-.7, 0, .7);
    static const int E[4][2] = { { 3, 0 }, { 1, 2 }, { 0, 1 }, { 2, 3 } }; static const V3 D[4] = { V3(-1, 0, 0), V3(1, 0, 0), V3(0, -1, 0), V3(0, 1, 0) }; double best = 1 - 1e-6; for (int i = 0; i < 4; i++) { V3 e = ringPt(p, k, E[i][1]) - ringPt(p, k, E[i][0]); if (len(e) < 1e-6) continue; double d = dot(norm(V3(e.y, -e.x, 0)), n); if (d > best + 1e-9) { best = d; r = D[i]; } } return r;
}
static int partOf(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {
    V3 n = stairNl(s, p, k, nw); if (p.curve) { bool end = n.x < -.99 ? k.step == 0 : k.step == p.T - 1; if (len(n) < .5) return SP_HIDDEN; if (fabs(n.x) > .99) { if (k.kind == 2) return end ? SP_WALL : SP_HIDDEN; if (k.kind == 1 && (n.x < 0 || !end)) return SP_HIDDEN; if (k.kind == 0 && p.tri && n.x > 0) return end ? SP_BACK : SP_HIDDEN; } }
    if (fabs(n.y) > .99) return k.kind == 0 ? SP_SIDE : k.kind == 1 ? SP_FSIDE : SP_WALL; if (k.kind == 2) return SP_WALL; if (n.z > .5 && fabs(n.x) < 1e-6) return SP_TREAD; if (k.kind == 1) return n.z > 1e-9 ? SP_HIDDEN : SP_BACK;
    if (n.x < -.99) return SP_RISER; if (p.tri || (s.o.under == SU_SOLID && n.x > .99 && k.step < p.T - 1)) return SP_HIDDEN; return SP_BACK;
}
static bool partAuto(int part, V3 n) { return part == SP_BACK || (part == SP_WALL && fabs(n.y) <= .99); }   // surfaces that only take the texture and its size
static V3 partN(int part) { return part == SP_TREAD ? V3(0, 0, 1) : part == SP_RISER ? V3(-1, 0, 0) : part == SP_BACK ? V3(1, 0, 0) : V3(0, -1, 0); }
static Mat partFrame(const Stair& s, const StairPlan& p, int part, StairPiece k, bool left) {
    Mat m; m.x = s.R; m.y = s.S; m.z = s.U; m.t = s.O; bool nose = part == SP_TREAD || part == SP_RISER, own = nose || (part == SP_SIDE && !s.sheet); if (own) m.t = m.t + s.U * (p.first + p.r * k.step);
    if (!p.curve) { if (own) m.t = m.t + s.S * p.bw + s.R * (p.t * k.step); return m; } auto dir = [&](V3 v) { return s.R * v.x + s.S * v.y; };
    if (nose) { V3 a = ringPt(p, k, 0); m.y = norm(dir(ringPt(p, k, 3) - a)); m.x = cross(m.y, m.z); m.t = m.t + dir(a); return m; }
    int a = left ? 3 : 0, b = left ? 2 : 1; if (len(ringPt(p, k, b) - ringPt(p, k, a)) < 1e-6) { left = !left; a = 3 - a; b = 3 - b; } V3 v = ringPt(p, k, a); m.x = norm(dir(ringPt(p, k, b) - v)); m.y = cross(m.z, m.x); m.t = m.t + dir(v); if (!own) m.t = m.t - m.x * p.ring[(k.kind == 2 ? k.side * 2 : 1) + left][k.step].z; return m;   // sheets run on around the curve
}
static FaceTex partTex(const Stair& s, const StairPlan& p, StairPiece k, V3 nw, int part) {
    V3 n = stairNl(s, p, k, nw); bool hid = part == SP_HIDDEN, own = hid || partAuto(part, n); Mat m = partFrame(s, p, hid ? SP_BACK : part, k, !own && n.y > .99); V3 nf(dot(nw, m.x), dot(nw, m.y), dot(nw, m.z));
    FaceTex t; if (hid) { t.mat = caulkMat(); faceProject(t, nf, 1); transformTex(t, inverse(m)); return t; } const StairPart& q = s.part[part]; t = q.t;
    if (own) { double a = len(t.U), b = len(t.V); faceProject(t, nf, 1); t.U = t.U * a; t.V = t.V * b; } else { if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } t.uo += q.stepU * k.step; t.vo += q.stepV * k.step; } transformTex(t, inverse(m)); return t;
}
static FaceTex partPull(const Stair& s, const StairPlan& p, StairPiece k, V3 nw, int part, FaceTex t) { V3 n = stairNl(s, p, k, nw); transformTex(t, partFrame(s, p, part, k, n.y > .99)); const StairPart& q = s.part[part]; t.uo -= q.stepU * k.step; t.vo -= q.stepV * k.step; if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } return t; }   // the way back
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
            int part = partOf(s, p, k, f.p.n); StairPiece fk = k; if (k.kind == 1 && part == SP_TREAD) fk.step = p.T - 1; f.t = partTex(s, p, fk, f.p.n, part); if (part == SP_HIDDEN || partAuto(part, stairNl(s, p, k, f.p.n))) continue;
            const StairPart& c = s.part[part]; if (!c.fitU && !c.fitV) continue; UVBox b; double low = part == SP_RISER ? p.first + p.r * k.step - (k.step ? p.r : p.first) : -1e30; for (int i : f.idx) { V3 v = q.v[i]; double z = dot(v - s.O, s.U); if (z < low) v = v + s.U * (low - z); b.add(f.t.u(v), f.t.v(v)); }   // of a riser only the part that shows counts
            const Material& m = g_mats[f.t.mat]; if (c.fitU && b.w() > 1e-9) { double g = m.w * c.repU / b.w(); f.t.U = f.t.U * g; f.t.uo = (f.t.uo - b.u0) * g; } if (c.fitV && b.h() > 1e-9) { double g = m.h * c.repV / b.h(); f.t.V = f.t.V * g; f.t.vo = (f.t.vo - b.v0) * g; }
        } out.push_back(q); ks.push_back(k);
    };
    auto bottom = [&](double top) { return s.o.under == SU_SOLID ? 0 : s.o.under == SU_SLAB ? std::max(0., top - p.r - s.o.thick) : std::max(0., top - s.o.thick); };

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

    V3 b0 = s.O + s.S * p.bw, w = s.S * (s.W - 2 * p.bw); auto at = [&](double x, double z) { return b0 + s.R * x + s.U * z; };
    auto add = [&](const std::vector<V3>& o, V3 dir, int kind, int step) { Brush q; if (prismBrush(o, dir, FaceTex(), 1, q)) keep(q, StairPiece{ kind, step }); };
    for (int i = 0; i < p.T; i++) {
        double x0 = p.t * i, x1 = i == p.T - 1 && !p.tri ? s.L : p.t * (i + 1), top = p.first + p.r * i; if (p.tri) { add({ at(x0, top - p.r), at(x1, top), at(x0, top) }, w, 0, i); continue; }
        double bot = bottom(top); add({ at(x0, bot), at(x1, bot), at(x1, top), at(x0, top) }, w, 0, i);
    }
    if (p.tri) { double h = p.r * p.T, x = p.t * p.T; std::vector<V3> o = { at(0, 0), at(s.L, 0), at(s.L, h) }; if (p.rem > 1e-6) o.push_back(at(x, h)); add(o, w, 1, 0); }
    if (p.bw > 0) {   // the walls run parallel to the steps, the rail height counts from the line through their inner corners: one step height is flush with the front edges
        double k = p.r / p.t, z0 = p.first - p.r + std::max(0., s.o.rail), x0 = z0 < 0 ? -z0 / k : 0, x1 = s.L - p.rem, z1 = z0 + k * x1;
        if (z1 > 1e-6) for (int i = 0; i < 2; i++) { V3 a = i ? s.O + s.S * (s.W - p.bw) : s.O; std::vector<V3> o = { a + s.R * x0, a + s.R * s.L, a + s.R * s.L + s.U * z1 }; if (p.rem > 1e-6) o.push_back(a + s.R * x1 + s.U * z1); if (z0 > 1e-6) o.push_back(a + s.U * z0); add(o, s.S * p.bw, 2, i); }
    }
}

// stairs.h - live stairs: a box with settings and one textured step, and the brushes that follow from it
#pragma once
#include "tex.h"

enum { SP_TREAD, SP_RISER, SP_SIDE, SP_FSIDE, SP_BACK, SP_WALL, SP_COUNT, SP_HIDDEN = -1 };
static const char* const SPN[SP_COUNT] = { "Tread", "Riser", "Side", "Filler", "Back", "Walls" };
enum { SU_TRI, SU_SOLID, SU_SLAB, SU_OPEN, SU_COUNT };
static const char* const SUN[SU_COUNT] = { "Triangles + filler", "Solid blocks", "Sloped slab", "Open steps" };
struct StairOpt { bool byHeight = true; int count = 8; double rise = 16; bool shortFirst = false, topTread = true, whole = true; int under = SU_TRI; double thick = 16, border = 0, rail = 16; bool lock = false; };   // lock: count steps of a fixed size, the box follows from them
struct StairPart { FaceTex t; bool fitU = false, fitV = false; double repU = 1, repV = 1, stepU = 0, stepV = 0; };   // t is measured from the nose of the step (sides: from the whole staircase), so every step gets the same picture
struct StairPiece { int kind, step; };   // kind 0: a step, 1: the filler below, 2: a side wall
struct Stair {
    V3 O, R{ 1, 0, 0 }, S{ 0, 1, 0 }, U{ 0, 0, 1 }; double L = 0, W = 0, H = 0;   // low front corner, then run, across, up
    StairOpt o; bool sheet = true; StairPart part[SP_COUNT]; std::vector<BrushP> made; std::vector<StairPiece> kinds; bool dirty = true;   // made: the brushes as they were last built, to notice edits
};
struct StairPlan { int N = 1, T = 1; double r = 1, first = 1, t = 1, rem = 0, bw = 0; bool tri = true; };

static bool wholeD(double v) { return fabs(v - floor(v + .5)) < 1e-6; }
static bool axisV(V3 v) { for (int i = 0; i < 3; i++) if (fabs(fabs(v[i]) - 1) < 1e-9) return true; return false; }
static StairPlan stairPlan(const Stair& s) {
    StairPlan p; const StairOpt& o = s.o; p.tri = o.under == SU_TRI; p.bw = std::min(std::max(0., o.border), s.W * .45); double rise = std::max(1., o.rise);
    p.N = std::max(1, std::min(256, o.byHeight && !o.lock ? (int)std::min(1e6, ceil(s.H / rise - 1e-6)) : o.count)); bool grid = o.whole && !o.lock && axisV(s.R) && axisV(s.U), sf = o.byHeight && !o.lock && o.shortFirst && !p.tri && p.N > 1 && s.H > rise * (p.N - 1);
    if (grid && o.byHeight && !sf && wholeD(s.H) && !wholeD(s.H / p.N)) for (int n = p.N + 1; n <= std::min(256, p.N + std::max(2, p.N / 2)); n++) if (wholeD(s.H / n)) { p.N = n; break; }   // a few more steps, if that gives them a whole height
    p.T = o.topTread ? p.N : std::max(1, p.N - 1); p.r = sf ? rise : s.H / p.N; p.first = sf ? s.H - rise * (p.N - 1) : p.r; p.t = s.L / p.T;
    if (grid && wholeD(s.L) && !wholeD(p.t)) { double f = floor(s.L / p.T + 1e-6), re = s.L - f * p.T; if (f >= 1 && re < f) { p.t = f; p.rem = re; } }   // what is left over goes to the last tread
    return p;
}

// ---- the box ----
static V3 stairN(const Stair& s, int k) { V3 a = k < 2 ? s.R : k < 4 ? s.S : s.U; return k & 1 ? a : -a; }   // sides: 0 front, 1 back, 2 right, 3 left, 4 bottom, 5 top
static double stairLen(const Stair& s, int k) { return k < 2 ? s.L : k < 4 ? s.W : s.H; }
static V3 stairMid(const Stair& s, int k) { return s.O + s.R * (s.L * .5) + s.S * (s.W * .5) + s.U * (s.H * .5) + stairN(s, k) * (stairLen(s, k) * .5); }
static Plane stairSide(const Stair& s, int k) { Plane p; p.n = stairN(s, k); p.d = dot(p.n, stairMid(s, k)); return p; }
// Locked angle: every step keeps its height and depth, so the box only grows and shrinks by whole steps, along the slope
static void stairFit(Stair& s, double rise, double deep) { s.H = cleanD(s.o.count * rise); s.L = cleanD((s.o.topTread ? s.o.count : std::max(1, s.o.count - 1)) * deep); s.dirty = true; }
static void stairLock(Stair& s) { s.o.lock = false; StairPlan p = stairPlan(s); s.o.lock = true; s.o.count = p.N; stairFit(s, p.r, p.t); }
static void stairUnlock(Stair& s) { int n = s.o.count; double r = s.H / n; s.o.lock = false; s.dirty = true; if (stairPlan(s).N != n) s.o.rise = r; if (stairPlan(s).N != n) s.o.byHeight = false; }   // looks the same at first
static void stairSetOpt(Stair& s, const StairOpt& o, double rise, double deep) { bool was = s.o.lock; s.o = o; s.dirty = true; if (o.lock && !was) stairLock(s); else if (was && !o.lock) stairUnlock(s); else if (o.lock) stairFit(s, rise, deep); }
static bool stairSteps(const Stair& s, int k) { return s.o.lock && (k < 2 || k > 3); }
static int stairMore(const Stair& s, int k, double d) { StairPlan p = stairPlan(s); double n = floor(d / (k < 2 ? p.t : p.r) + .5); int lo = std::min(p.N, s.o.topTread ? 1 : 2); return (int)std::max((double)(lo - p.N), std::min((double)(256 - p.N), n)); }   // how many steps a pull by d adds
static double stairSnap(const Stair& s, int k, double d) { StairPlan p = stairPlan(s); return stairMore(s, k, d) * (k < 2 ? p.t : p.r); }
static bool stairResize(Stair& s, int k, double d) {
    if (stairSteps(s, k)) { int n = stairMore(s, k, d); if (!n) return false; StairPlan p = stairPlan(s); double l = s.L, h = s.H; s.o.count = p.N + n; stairFit(s, p.r, p.t); if (!(k & 1)) s.O = s.O + s.R * (l - s.L) + s.U * (h - s.H); return true; }   // the other end stays where it is
    double& e = k < 2 ? s.L : k < 4 ? s.W : s.H; if (e + d < 1) return false; e += d; if (!(k & 1)) s.O = s.O + stairN(s, k) * d; s.dirty = true; return true;
}
static void stairFix(Stair& s) { if (dot(cross(s.R, s.S), s.U) < 0) { s.O = s.O + s.S * s.W; s.S = -s.S; } }   // right-handed, so textures are never mirrored
static void stairMove(Stair& s, const Mat& m) { s.O = m.pt(s.O); V3 r = m.dir(s.R) * s.L, q = m.dir(s.S) * s.W, u = m.dir(s.U) * s.H; s.R = norm(r); s.S = norm(q); s.U = norm(u); s.L = cleanD(len(r)); s.W = cleanD(len(q)); s.H = cleanD(len(u)); stairFix(s); s.dirty = true; }
static V3 stairLocal(const Stair& s, V3 n) { return V3(dot(n, s.R), dot(n, s.S), dot(n, s.U)); }

// ---- one step's textures, for all steps ----
static int caulkMat() { return std::max(0, matFind("tools/nodraw")); }
static int partOf(const Stair& s, const StairPlan& p, StairPiece k, V3 n) {   // n in the axes of the stairs
    if (fabs(n.y) > .99) return k.kind == 0 ? SP_SIDE : k.kind == 1 ? SP_FSIDE : SP_WALL; if (k.kind == 2) return SP_WALL; if (n.z > .5 && fabs(n.x) < 1e-6) return SP_TREAD; if (k.kind == 1) return n.z > 1e-9 ? SP_HIDDEN : SP_BACK;
    if (n.x < -.99) return SP_RISER; if (p.tri || (s.o.under == SU_SOLID && n.x > .99 && k.step < p.T - 1)) return SP_HIDDEN; return SP_BACK;
}
static bool partAuto(int part, V3 n) { return part == SP_BACK || (part == SP_WALL && fabs(n.y) <= .99); }   // surfaces that only take the texture and its size
static V3 partN(int part) { return part == SP_TREAD ? V3(0, 0, 1) : part == SP_RISER ? V3(-1, 0, 0) : part == SP_BACK ? V3(1, 0, 0) : V3(0, -1, 0); }
static Mat partFrame(const Stair& s, const StairPlan& p, int part, int step) { Mat m; m.x = s.R; m.y = s.S; m.z = s.U; m.t = s.O; if (part == SP_TREAD || part == SP_RISER || (part == SP_SIDE && !s.sheet)) m.t = m.t + s.S * p.bw + s.R * (p.t * step) + s.U * (p.first + p.r * step); return m; }
static FaceTex partTex(const Stair& s, const StairPlan& p, StairPiece k, V3 n, int part) {
    FaceTex t; if (part == SP_HIDDEN) { t.mat = caulkMat(); faceProject(t, n, 1); transformTex(t, inverse(partFrame(s, p, SP_BACK, 0))); return t; } const StairPart& q = s.part[part]; t = q.t;
    if (partAuto(part, n)) { double a = len(t.U), b = len(t.V); faceProject(t, n, 1); t.U = t.U * a; t.V = t.V * b; } else { if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } t.uo += q.stepU * k.step; t.vo += q.stepV * k.step; } transformTex(t, inverse(partFrame(s, p, part, k.step))); return t;
}
static FaceTex partPull(const Stair& s, const StairPlan& p, StairPiece k, V3 n, int part, FaceTex t) { transformTex(t, partFrame(s, p, part, k.step)); const StairPart& q = s.part[part]; t.uo -= q.stepU * k.step; t.vo -= q.stepV * k.step; if (n.y > .99) { t.U = -t.U; t.uo = -t.uo; } return t; }   // the way back
static void partReset(StairPart& q, int part, int mat, double scale) {
    int keep = (int)q.t.contents; q = StairPart(); q.t.contents = (u32)keep; q.t.mat = mat; double d = 1 / scale; q.t.U = part == SP_TREAD || part == SP_RISER ? V3(0, -d, 0) : V3(d, 0, 0); q.t.V = part == SP_TREAD ? V3(-d, 0, 0) : V3(0, 0, -d); if (part == SP_BACK) q.t.U = V3(0, d, 0);
}
static void stairTextures(Stair& s, int mat, double scale) { bool tri = s.o.under == SU_TRI; for (int i = 0; i < SP_COUNT; i++) partReset(s.part[i], i, tri && (i == SP_FSIDE || i == SP_BACK) ? caulkMat() : mat, scale); }

// ---- the brushes ----
static void stairPieces(const Stair& s, std::vector<Brush>& out, std::vector<StairPiece>& ks) {
    out.clear(); ks.clear(); const StairPlan p = stairPlan(s); V3 b0 = s.O + s.S * p.bw, w = s.S * (s.W - 2 * p.bw); auto at = [&](double x, double z) { return b0 + s.R * x + s.U * z; };
    auto add = [&](const std::vector<V3>& o, V3 dir, int kind, int step) {
        Brush q; if (!prismBrush(o, dir, FaceTex(), 1, q) || volume(q) < 1e-3) return; StairPiece k{ kind, step };
        for (auto& f : q.f) {
            V3 n = stairLocal(s, f.p.n); int part = partOf(s, p, k, n); StairPiece fk = k; if (kind == 1 && part == SP_TREAD) fk.step = p.T - 1; f.t = partTex(s, p, fk, n, part); if (part == SP_HIDDEN || partAuto(part, n)) continue;
            const StairPart& c = s.part[part]; if (!c.fitU && !c.fitV) continue; UVBox b; double low = part == SP_RISER ? p.first + p.r * step - (step ? p.r : p.first) : -1e30; for (int i : f.idx) { V3 v = q.v[i]; double z = dot(v - s.O, s.U); if (z < low) v = v + s.U * (low - z); b.add(f.t.u(v), f.t.v(v)); }   // of a riser only the part that shows counts
            const Material& m = g_mats[f.t.mat]; if (c.fitU && b.w() > 1e-9) { double g = m.w * c.repU / b.w(); f.t.U = f.t.U * g; f.t.uo = (f.t.uo - b.u0) * g; } if (c.fitV && b.h() > 1e-9) { double g = m.h * c.repV / b.h(); f.t.V = f.t.V * g; f.t.vo = (f.t.vo - b.v0) * g; }
        } out.push_back(q); ks.push_back(k);
    };
    for (int i = 0; i < p.T; i++) {
        double x0 = p.t * i, x1 = i == p.T - 1 && !p.tri ? s.L : p.t * (i + 1), top = p.first + p.r * i; if (p.tri) { add({ at(x0, top - p.r), at(x1, top), at(x0, top) }, w, 0, i); continue; }
        double bot = s.o.under == SU_SOLID ? 0 : s.o.under == SU_SLAB ? std::max(0., top - p.r - s.o.thick) : std::max(0., top - s.o.thick); add({ at(x0, bot), at(x1, bot), at(x1, top), at(x0, top) }, w, 0, i);
    }
    if (p.tri) { double h = p.r * p.T, x = p.t * p.T; std::vector<V3> o = { at(0, 0), at(s.L, 0), at(s.L, h) }; if (p.rem > 1e-6) o.push_back(at(x, h)); add(o, w, 1, 0); }
    if (p.bw > 0) {   // the walls run parallel to the steps, the rail height counts from the line through their inner corners: one step height is flush with the front edges
        double k = p.r / p.t, z0 = p.first - p.r + std::max(0., s.o.rail), x0 = z0 < 0 ? -z0 / k : 0, x1 = s.L - p.rem, z1 = z0 + k * x1;
        if (z1 > 1e-6) for (int i = 0; i < 2; i++) { V3 a = i ? s.O + s.S * (s.W - p.bw) : s.O; std::vector<V3> o = { a + s.R * x0, a + s.R * s.L, a + s.R * s.L + s.U * z1 }; if (p.rem > 1e-6) o.push_back(a + s.R * x1 + s.U * z1); if (z0 > 1e-6) o.push_back(a + s.U * z0); add(o, s.S * p.bw, 2, i); }
    }
}

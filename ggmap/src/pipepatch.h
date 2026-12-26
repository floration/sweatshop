// pipepatch.h - live pipes as curved patches (quadratic Bezier surfaces, the ones Quake 3 and Doom 3 have): tubes, elbows, blended connectors, holes where a thin pipe leaves a thick one, and drawing them
#pragma once
#include "pipes.h"

typedef std::vector<Patch> Patches;

// ---- a patch as a surface: s runs along its width, t along its height, one unit per curve. The front is where ds x dt points ----
struct PatchP { V3 p, ds, dt, n; double u = 0, v = 0; };
static PatchP patchAt(const Patch& q, double s, double t) {
    const int i = std::max(0, std::min((int)s, (q.w - 1) / 2 - 1)), j = std::max(0, std::min((int)t, (q.h - 1) / 2 - 1)); double a[3], b[3], da[3], db[3]; auto base = [](double x, double* f, double* d) { f[0] = (1 - x) * (1 - x); f[1] = 2 * x * (1 - x); f[2] = x * x; d[0] = 2 * x - 2; d[1] = 2 - 4 * x; d[2] = 2 * x; }; base(s - i, a, da); base(t - j, b, db);
    PatchP r; for (int k = 0; k < 3; k++) for (int m = 0; m < 3; m++) { const PatchV& c = q.at(i * 2 + k, j * 2 + m); const double f = a[k] * b[m]; r.p = r.p + c.p * f; r.u += c.u * f; r.v += c.v * f; r.ds = r.ds + c.p * (da[k] * b[m]); r.dt = r.dt + c.p * (a[k] * db[m]); } return r;
}
static V3 patchNormal(const Patch& q, double s, double t) {   // at corners where an edge has no length or two edges run along each other: from a little further in
    const double cs = std::min(floor(s), (q.w - 1) / 2 - 1.) + .5, ct = std::min(floor(t), (q.h - 1) / 2 - 1.) + .5; for (double k : { 0., .02, .06, .15, .4, .7 }) { PatchP a = patchAt(q, s + (cs - s) * k, t + (ct - t) * k); V3 n = cross(a.ds, a.dt); if (len(n) > .02 * len(a.ds) * len(a.dt) + 1e-9) return norm(n); } return V3(0, 0, 1);
}
static bool patchStraight(const Patch& q, bool alongW) { if (alongW) { for (int i = 1; i < q.w; i += 2) for (int j = 0; j < q.h; j++) if (len(q.at(i, j).p * 2 - q.at(i - 1, j).p - q.at(i + 1, j).p) > .02) return false; } else for (int i = 0; i < q.w; i++) for (int j = 1; j < q.h; j += 2) if (len(q.at(i, j).p * 2 - q.at(i, j - 1).p - q.at(i, j + 1).p) > .02) return false; return true; }
static void patchTris(const Patch& q, std::vector<PatchP>& out) {   // three corners per triangle, counterclockwise from the front
    const int a = patchStraight(q, true) ? 1 : q.fine, b = patchStraight(q, false) ? 1 : q.fine, W = (q.w - 1) / 2 * a, H = (q.h - 1) / 2 * b; std::vector<PatchP> g; g.reserve((size_t)(W + 1) * (H + 1)); for (int i = 0; i <= W; i++) for (int j = 0; j <= H; j++) { const double s = (double)i / a, t = (double)j / b; PatchP p = patchAt(q, s, t); p.n = patchNormal(q, s, t); g.push_back(p); }
    for (int i = 0; i < W; i++) for (int j = 0; j < H; j++) { const size_t k = (size_t)i * (H + 1) + j, c[4] = { k, k + H + 1, k + H + 2, k + 1 }; for (int x : { 0, 1, 2, 0, 2, 3 }) out.push_back(g[c[x]]); }
}
static void patchLines(const Patch& q, const std::function<void(V3, V3)>& fn) {   // where its curves join
    const bool a = patchStraight(q, true), b = patchStraight(q, false); for (int i = 0; i < q.w; i += 2) { const int n = (q.h - 1) / 2 * (b ? 1 : q.fine); V3 l; for (int k = 0; k <= n; k++) { V3 p = patchAt(q, i / 2, (double)k * ((q.h - 1) / 2) / n).p; if (k) fn(l, p); l = p; } } for (int j = 0; j < q.h; j += 2) { const int n = (q.w - 1) / 2 * (a ? 1 : q.fine); V3 l; for (int k = 0; k <= n; k++) { V3 p = patchAt(q, (double)k * ((q.w - 1) / 2) / n, j / 2).p; if (k) fn(l, p); l = p; } }
}
static void patchFlip(Patch& q) { for (int i = 0; i < q.w / 2; i++) for (int j = 0; j < q.h; j++) std::swap(q.c[i * q.h + j], q.c[(q.w - 1 - i) * q.h + j]); }

// ---- the round outline: A curves around, radius 1 where they join ----
static void ringSub(int A, double a, double b, V3 o[3]) {   // the piece between two angles, which must lie on the same curve
    const double al = 2 * DPI / A; const int k = (int)floor((a + b) * .5 / al + 1e-9); auto dir = [](double q) { return V3(unitD(cos(q)), unitD(sin(q)), 0); }; const V3 p0 = dir(k * al), p2 = dir((k + 1) * al), m = V3(cos((k + .5) * al), sin((k + .5) * al), 0) * (1 / cos(al / 2)), p1(unitD(m.x), unitD(m.y), 0);
    auto at = [&](double th) { const double f = th - k * al; if (f < 1e-7) return 0.; if (f > al - 1e-7) return 1.; const double sn = sin(th), cs = cos(th), c0 = p0.x * sn - p0.y * cs, c1 = p1.x * sn - p1.y * cs, c2 = p2.x * sn - p2.y * cs; return c0 / ((c0 - c1) + sqrt(std::max(0., (c1 - c0) * (c1 - c0) - (c0 - 2 * c1 + c2) * c0))); }; const double s = at(a), t = at(b);
    auto bl = [&](double x, double y) { return p0 * ((1 - x) * (1 - y)) + p1 * (x * (1 - y) + y * (1 - x)) + p2 * (x * y); }; o[0] = bl(s, s); o[1] = bl(s, t); o[2] = bl(t, t);
}
static double ringR(int A, double th) { V3 o[3]; ringSub(A, th, th, o); return len(o[0]); }
static double wrapA(double a) { a = fmod(a, 2 * DPI); return a < 0 ? a + 2 * DPI : a; }

struct PatchEnd { double lo = 0, d = 0, R = 0, cone = 0; };   // one end of a segment. d: from the joint to where the bend or connector starts, R: its radius there, cone: how long it takes to get to its own
struct PatchArm { int s = 0, e = 0, ch = 0, sg = 1; V3 u, e1, e2; double r = 0; std::map<int, double> sp; };   // a pipe at a connector, going out along u. e1, e2: of its outline. sg: -1 when that runs the other way. sp: where the outline is divided
struct PatchFace { V3 n; std::vector<int> v; };   // of the solid that has the pipes as corners. v: counterclockwise from outside
struct PatchHole { int arm = 0; double ph = 0, lo = 0, hi = 0, a0 = 0, a1 = 0, b0 = 0, b1 = 0; };   // the part of a thick pipe around a thin one: angles around it, and the same on the outlines at both ends
struct PatchHub { int kind = 0; double R = 0, more = 0; std::vector<PatchArm> A; std::vector<PatchFace> F; int a = 0, b = 0; V3 X, Y, Z; std::vector<PatchHole> H; };   // 1: blended into each other. 2: a and b go straight through, the others leave through holes
struct PatchArc { int arm = -1; double th = 0, dl = 0; };   // a part of an outline. No arm: a straight line
struct PatchRow { V3 c, X, Y; };
struct PatchEdge { V3 p[5], t; };

struct PatchMaker {
    Pipe q; const int A; PipePlan pl; std::vector<char> bad; std::vector<PatchEnd> E; std::vector<PatchHub> H; std::vector<std::vector<double>> K; std::vector<int> ch, sg, loops; std::vector<double> twist; Patches out; int seg = -1, joint = -1;
    PatchMaker(const Pipe& p) : q(p), A(p.o.arcs == 8 ? 8 : 4) { q.pat = nullptr; q.made.clear(); }

    // ---- how much room everything gets ----
    V3 along(int s) const { return sg[s] > 0 ? pipeDir(q, q.s[s].a, q.s[s].b) : pipeDir(q, q.s[s].b, q.s[s].a); }
    static double thOf(const PatchArm& a, V3 v) { return atan2(dot(v, a.e2), dot(v, a.e1)); }
    double mainR(const PatchHub& h, double x, double ph) const {   // of the thick pipe, 1 where its curves join
        const V3 v = h.Y * cos(ph) + h.Z * sin(ph); const PatchArm &a = h.A[h.a], &b = h.A[h.b]; const double da = E[a.s * 2 + a.e].d, db = E[b.s * 2 + b.e].d, t = da + db > 1e-6 ? std::max(0., std::min(1., (x + db) / (da + db))) : .5; return ringR(A, thOf(a, v)) * t + ringR(A, thOf(b, v)) * (1 - t);
    }
    double hit(const PatchHub& h, const PatchArm& b, V3 o, double R) const {   // how far along the thin pipe the line at o comes out of the thick one
        const V3 op = o - h.X * dot(o, h.X), wp = b.u - h.X * dot(b.u, h.X); const double w2 = dot(wp, wp); double lo = -dot(op, wp) / w2, hi = lo + 2.5 * R / sqrt(w2); for (int i = 0; i < 46; i++) { const double m = (lo + hi) * .5; const V3 p = o + b.u * m, v = p - h.X * dot(p, h.X); (len(v) > R * mainR(h, dot(p, h.X), atan2(dot(v, h.Z), dot(v, h.Y))) ? hi : lo) = m; } return (lo + hi) * .5;
    }
    bool through(PatchHub& h, double& want) {
        const int n = (int)h.A.size(); int a = -1, b = -1; double R = 0; for (int i = 0; i < n; i++) for (int k = i + 1; k < n; k++) if (dot(h.A[i].u, h.A[k].u) < -.99999 && std::max(h.A[i].r, h.A[k].r) > R) { a = i; b = k; R = std::max(h.A[i].r, h.A[k].r); } if (a < 0) return false; h.a = a; h.b = b; h.R = R; h.X = h.A[a].u; h.Y = h.A[a].e1; h.Z = cross(h.X, h.Y); h.H.clear();
        for (int i = 0; i < n; i++) if (i != a && i != b) { const PatchArm& w = h.A[i]; const V3 p = w.u - h.X * dot(w.u, h.X); if (w.r > R * .8 || len(p) < .35) return false; PatchHole k; k.arm = i; k.ph = atan2(dot(p, h.Z), dot(p, h.Y)); h.H.push_back(k); } std::sort(h.H.begin(), h.H.end(), [](const PatchHole& x, const PatchHole& y) { return x.ph < y.ph; });
        const size_t m = h.H.size(); for (size_t i = 0; i < m; i++) { PatchHole& k = h.H[i]; const double nx = m > 1 ? wrapA(h.H[(i + 1) % m].ph - k.ph) : 2 * DPI, pv = m > 1 ? wrapA(k.ph - h.H[(i + m - 1) % m].ph) : 2 * DPI; k.lo = k.ph - std::min(DPI / 2, pv / 2); k.hi = k.ph + std::min(DPI / 2, nx / 2); if (std::min(k.hi - k.ph, k.ph - k.lo) < asin(std::min(1., 1.07 * h.A[k.arm].r / R)) + .12) return false; }
        double x0 = 0, x1 = 0, big = 0; for (auto& k : h.H) { const PatchArm& w = h.A[k.arm]; double far_ = 0; for (int i = 0; i < 32; i++) { V3 o[3]; const double th = i * DPI / 16; ringSub(A, th, th, o); const V3 v = (w.e1 * o[0].x + w.e2 * o[0].y) * w.r; const double t = hit(h, w, v, R), x = dot(v + w.u * t, h.X); x0 = std::min(x0, x); x1 = std::max(x1, x); far_ = std::max(far_, t); } E[w.s * 2 + w.e].lo = far_ + .1 * w.r; big = std::max(big, w.r); }
        for (int i : { a, b }) { PatchEnd& e = E[h.A[i].s * 2 + h.A[i].e]; e.lo = std::max(.1 * R, (i == a ? x1 : -x0) + .15 * big); e.R = R; e.cone = R - h.A[i].r; } want = big * .5; h.kind = 2; return true;
    }
    bool blend(PatchHub& h, double& want) {   // everything gets as thick as the thickest one, then they melt together
        h.R = 0; for (auto& a : h.A) h.R = std::max(h.R, a.r); std::vector<PipeArm> f; for (auto& a : h.A) { PipeArm k; k.u = a.u; k.e1 = a.e1; k.e2 = a.e2; k.r = h.R; f.push_back(k); } if (!pipeFit(q, f)) return false; for (size_t i = 0; i < f.size(); i++) { PatchEnd& e = E[h.A[i].s * 2 + h.A[i].e]; e.lo = f[i].d + .1 * h.R; e.R = h.R; e.cone = h.R - h.A[i].r; } want = (q.o.bend - 1) * h.R; h.kind = 1; return faces(h);
    }
    bool faces(PatchHub& h) {
        const int n = (int)h.A.size(); h.F.clear(); if (n == 2) return true;
        for (int i = 0; i < n; i++) for (int j = i + 1; j < n; j++) for (int k = j + 1; k < n; k++) for (int side = 0; side < 2; side++) {
            V3 m = cross(h.A[j].u - h.A[i].u, h.A[k].u - h.A[i].u); if (len(m) < 1e-6) continue; m = norm(side ? -m : m); const double d = dot(m, h.A[i].u); PatchFace f; f.n = m; bool out_ = true; for (int x = 0; x < n; x++) { const double y = dot(m, h.A[x].u) - d; if (y > 1e-5) out_ = false; else if (y > -1e-5) f.v.push_back(x); } if (!out_) continue; for (auto& g : h.F) if (dot(g.n, m) > 1 - 1e-7) out_ = false; if (!out_) continue;
            V3 c; for (int x : f.v) c = c + h.A[x].u * (1. / f.v.size()); const V3 e = norm(h.A[f.v[0]].u - c), g = cross(m, e); std::sort(f.v.begin(), f.v.end(), [&](int x, int y) { const V3 p = h.A[x].u - c, r = h.A[y].u - c; return wrapA(atan2(dot(p, g), dot(p, e)) + 1e-6) < wrapA(atan2(dot(r, g), dot(r, e)) + 1e-6); }); for (int x : f.v) if (len(cross(m, h.A[x].u)) < 1e-3) return false; h.F.push_back(f);
        } return h.F.size() > 1;
    }
    void plan() {
        const size_t nj = q.j.size(), ns = q.s.size(); pl.plain.assign(nj, 0); bad.assign(nj, 0);
        for (size_t round = 0; round <= nj; round++) {   // whatever has no room ends flat at the joint, like with brushes
            q.o.sides = A; pipeChains(q, pl); q.o.sides = 8; loops.clear(); for (size_t c = 0; c < pl.ch.size(); c++) { PipeChain& k = pl.ch[c]; const int j = k.j[0]; if (!k.closed && k.s.size() > 2 && k.j.back() == j && pl.hub[j] && pl.at[j].size() == 2) { k.closed = true; pl.hub[j] = 0; loops.push_back((int)c); } } pipeBends(q, pl); E.assign(ns * 2, PatchEnd()); H.assign(nj, PatchHub()); ch.assign(ns, -1); sg.assign(ns, 1); for (size_t i = 0; i < ns; i++) E[i * 2].R = E[i * 2 + 1].R = q.s[i].r; for (size_t c = 0; c < pl.ch.size(); c++) for (size_t i = 0; i < pl.ch[c].s.size(); i++) { const int s = pl.ch[c].s[i]; ch[s] = (int)c; sg[s] = q.s[s].a == pl.ch[c].j[i] ? 1 : -1; }
            bool again = false; std::vector<double> want(nj, 0); auto drop = [&](int j) { bad[j] = 1; if (!pl.plain[j]) { pl.plain[j] = 1; again = true; } };
            for (int j = 0; j < (int)nj; j++) { PipeBend& b = pl.bend[j]; if (b.on) { want[j] = b.flat ? 0 : b.want - b.lo; for (int s : pl.at[j]) { PatchEnd& e = E[s * 2 + (q.s[s].a == j ? 0 : 1)]; e.lo = b.flat ? 0 : b.lo; e.R = b.R; e.cone = b.R - q.s[s].r; } } else if (pl.hub[j]) { PatchHub& h = H[j]; for (int s : pl.at[j]) { PatchArm a; a.s = s; a.e = q.s[s].a == j ? 0 : 1; a.ch = ch[s]; a.u = pipeDir(q, j, pipeOther(q, s, j)); const V3 d = along(s); a.sg = dot(d, a.u) > 0 ? 1 : -1; a.e1 = pl.e1[s]; a.e2 = cross(d, a.e1); a.r = q.s[s].r; h.A.push_back(a); } if (!(h.A.size() > 2 && through(h, want[j]))) { for (auto& a : h.A) { E[a.s * 2 + a.e] = PatchEnd(); E[a.s * 2 + a.e].R = a.r; } if (!blend(h, want[j])) { h.kind = 0; drop(j); } } } }
            std::vector<double> left(ns, 0); for (size_t s = 0; s < ns; s++) { if (ch[s] < 0) continue; const double x = E[s * 2].lo + E[s * 2].cone, y = E[s * 2 + 1].lo + E[s * 2 + 1].cone; left[s] = pipeLen(q, (int)s) - x - y; if (left[s] < -1e-6) { if (x > 0) drop(q.s[s].a); if (y > 0) drop(q.s[s].b); } } if (again) continue;
            for (int j = 0; j < (int)nj; j++) { if (!pl.bend[j].on && !H[j].kind) continue; double more = want[j]; for (int s : pl.at[j]) more = std::min(more, std::max(0., left[s]) * (want[pipeOther(q, s, j)] > 0 ? .5 : 1)); if (!loops.empty()) more *= .9; /* leaves something straight for the twist */ for (int s : pl.at[j]) { PatchEnd& e = E[s * 2 + (q.s[s].a == j ? 0 : 1)]; e.d = e.lo + more; } PipeBend& b = pl.bend[j]; if (b.on && !b.flat) { b.T = b.lo + more; b.B = b.T / tan(b.phi / 2); } } break;
        }
        twist.assign(ns, 0); for (int ci : loops) {   // a crooked loop: after one round the outline is turned a little. Every straight piece takes its share of that, so the ends meet without dividing it up
            const PipeChain& c = pl.ch[ci]; const int n = (int)c.s.size(); auto dir = [&](int i) { return pipeDir(q, c.j[i], c.j[i + 1]); }; auto straight = [&](int s) { return std::max(0., pipeLen(q, s) - E[s * 2].d - E[s * 2].cone - E[s * 2 + 1].d - E[s * 2 + 1].cone); }; double all = 0; for (int s : c.s) all += straight(s); if (all < 1e-3) continue;
            V3 e = pl.e1[c.s[0]]; for (int i = 0; i < n; i++) e = pipeCarry(dir(i), dir((i + 1) % n), e); const V3 u = dir(0), e0 = pl.e1[c.s[0]]; const double g = atan2(dot(cross(e0, e), u), dot(e0, e)), st = 2 * DPI / A, off = g - floor(g / st + .5) * st; e = e0; for (int i = 0; i < n; i++) { const int s = c.s[i]; pl.e1[s] = e; twist[s] = -off * straight(s) / all; e = pipeCarry(dir(i), dir((i + 1) % n), rotAxis(dir(i), twist[s]).dir(e)); }
        }
    }

    // ---- where the outlines are divided, the same on both sides of every seam ----
    double knot(int c, double th) { th = wrapA(th); for (double k : K[c]) { double d = fabs(k - th); d = std::min(d, 2 * DPI - d); if (d < .035) return k; } K[c].push_back(th); return th; }
    void split(const PatchHub& h, const PatchArc& a, const PatchArc& b, std::vector<double>& ta, std::vector<double>& tb) const {   // columns for a surface between two parts of outlines
        auto in = [&](const PatchArc& x) { std::vector<double> w; if (x.arm >= 0) for (double k : K[h.A[x.arm].ch]) { double f = wrapA((k - x.th) * (x.dl < 0 ? -1 : 1)) / fabs(x.dl); if (f > .004 && f < .996) w.push_back(f); } std::sort(w.begin(), w.end()); return w; }; const auto wa = in(a), wb = in(b);
        std::vector<std::pair<double, double>> m = { { 0, 0 } }, r; std::vector<char> ua(wa.size(), 0), ub(wb.size(), 0); for (size_t i = 0, k = 0; i < wa.size() && k < wb.size();) { if (fabs(wa[i] - wb[k]) < .03) { m.push_back({ wa[i], wb[k] }); ua[i++] = 1; ub[k++] = 1; } else if (wa[i] < wb[k]) i++; else k++; } m.push_back({ 1, 1 }); r = m;
        for (size_t i = 0; i < wa.size(); i++) if (!ua[i]) { size_t k = 0; while (m[k + 1].first < wa[i]) k++; r.push_back({ wa[i], m[k].second + (m[k + 1].second - m[k].second) * (wa[i] - m[k].first) / (m[k + 1].first - m[k].first) }); } for (size_t i = 0; i < wb.size(); i++) if (!ub[i]) { size_t k = 0; while (m[k + 1].second < wb[i]) k++; r.push_back({ m[k].first + (m[k + 1].first - m[k].first) * (wb[i] - m[k].second) / (m[k + 1].second - m[k].second), wb[i] }); }
        std::sort(r.begin(), r.end()); ta.clear(); tb.clear(); for (auto& x : r) { ta.push_back(a.th + a.dl * x.first); tb.push_back(b.th + b.dl * x.second); }
    }
    static double turn(double from, double to, int dir) { double d = wrapA((to - from) * dir); return (d < 1e-6 ? 2 * DPI : d) * dir; }
    int across(const PatchHub& h, int i, int n) const { for (size_t f = 0; f < h.F.size(); f++) for (size_t k = 0; k < h.F[f].v.size(); k++) if (h.F[f].v[k] == i && h.F[f].v[(k + 1) % h.F[f].v.size()] == n) return (int)f; return -1; }
    void strips(const PatchHub& h, const std::function<void(int, int, PatchArc, PatchArc)>& fn) const {   // between every two pipes that are neighbors
        if (h.A.size() == 2) { const PatchArm &a = h.A[0], &b = h.A[1]; PatchArc x, y; x.arm = 0; x.th = a.sp.at(0); x.dl = 2 * DPI * a.sg; y.arm = 1; y.th = b.sp.at(0); y.dl = -2 * DPI * b.sg; fn(0, 1, x, y); return; }
        for (size_t f = 0; f < h.F.size(); f++) for (size_t k = 0; k < h.F[f].v.size(); k++) { const int i = h.F[f].v[k], n = h.F[f].v[(k + 1) % h.F[f].v.size()]; if (i > n) continue; const int g = across(h, n, i); if (g < 0) continue; const PatchArm &a = h.A[i], &b = h.A[n]; PatchArc x, y; x.arm = i; x.th = a.sp.at(g); x.dl = turn(a.sp.at(g), a.sp.at((int)f), a.sg); y.arm = n; y.th = b.sp.at(g); y.dl = -turn(b.sp.at((int)f), b.sp.at(g), b.sg); fn(i, n, x, y); }
    }
    void sides(const PatchHub& h, const PatchHole& k, const std::function<void(int, PatchArc, PatchArc)>& fn) const {   // the four sides of a hole: outside, then around the thin pipe
        const PatchArm& w = h.A[k.arm]; for (int i = 0; i < 4; i++) { PatchArc o, n; const double t0 = w.sp.at(i), t1 = w.sp.at((i + 1) % 4); double d = wrapA(t1 - t0); if (d > DPI) d -= 2 * DPI; n.arm = k.arm; n.th = t0; n.dl = d; if (i == 0) { o.arm = h.a; o.th = k.a0; o.dl = turn(k.a0, k.a1, h.A[h.a].sg); } if (i == 2) { o.arm = h.b; o.th = k.b1; o.dl = -turn(k.b0, k.b1, -h.A[h.b].sg); } fn(i, o, n); }
    }
    void knots() {
        K.assign(pl.ch.size(), {}); for (auto& k : K) for (int i = 0; i < A; i++) k.push_back(i * 2 * DPI / A);
        for (auto& h : H) {
            if (h.kind == 1 && h.A.size() == 2) { V3 n = cross(h.A[0].u, h.A[1].u); n = len(n) > 1e-4 ? norm(n) : h.A[0].e1; for (auto& a : h.A) a.sp[0] = knot(a.ch, thOf(a, n)); }
            else if (h.kind == 1) { for (size_t f = 0; f < h.F.size(); f++) for (int i : h.F[f].v) h.A[i].sp[(int)f] = knot(h.A[i].ch, thOf(h.A[i], h.F[f].n)); }
            else if (h.kind == 2) for (auto& k : h.H) { auto v = [&](double p) { return h.Y * cos(p) + h.Z * sin(p); }; PatchArm &a = h.A[h.a], &b = h.A[h.b], &w = h.A[k.arm]; k.a0 = knot(a.ch, thOf(a, v(k.lo))); k.a1 = knot(a.ch, thOf(a, v(k.hi))); k.b0 = knot(b.ch, thOf(b, v(k.lo))); k.b1 = knot(b.ch, thOf(b, v(k.hi))); const V3 T = v(k.ph + DPI / 2), L = norm(h.X - w.u * dot(h.X, w.u)); int i = 0; for (V3 c : { L - T, L + T, -L + T, -L - T }) w.sp[i++] = knot(w.ch, thOf(w, c)); }
        }
        std::vector<std::pair<int, double>> more; for (auto& h : H) { std::vector<double> ta, tb; auto grow = [&](const PatchArc& a, const PatchArc& b) { split(h, a, b, ta, tb); for (double t : ta) if (a.arm >= 0) more.push_back({ h.A[a.arm].ch, t }); for (double t : tb) if (b.arm >= 0) more.push_back({ h.A[b.arm].ch, t }); }; if (h.kind == 1) strips(h, [&](int, int, PatchArc a, PatchArc b) { grow(a, b); }); if (h.kind == 2) for (auto& k : h.H) sides(h, k, [&](int, PatchArc a, PatchArc b) { grow(a, b); }); }
        for (auto& m : more) if (K[m.first].size() < 16) knot(m.first, m.second);   /* only after all of them were asked: a pipe that comes back to the same connector would add to its own divisions again and again */
        for (auto& k : K) std::sort(k.begin(), k.end());
    }

    // ---- textures and output ----
    void put(Patch& p, int part, const V3* face = nullptr) {   // face: the front has to be on this side
        const PipeTex& x = q.t[part]; const Material& m = g_mats[x.mat]; p.mat = x.mat; p.part = part; p.contents = x.contents; p.flags = x.flags; p.value = x.value; p.seg = seg; p.joint = joint; p.fine = A == 8 ? 4 : 6; const double u0 = floor(p.c[0].u / m.w), v0 = floor(p.c[0].v / m.h); for (auto& c : p.c) { c.p = V3(cleanD(c.p.x), cleanD(c.p.y), cleanD(c.p.z)); c.u = c.u / m.w - u0; c.v = c.v / m.h - v0; } if (face && dot(patchNormal(p, (p.w - 1) * .25, (p.h - 1) * .25), *face) < 0) patchFlip(p); out.push_back(p);
    }
    void wrap(PatchV& c, int part, double th, double r, double l) const {   // around and along a pipe
        const PipeTex& x = q.t[part]; const Material& m = g_mats[x.mat]; const double round_ = 2 * DPI * r, W = x.turn ? m.h : m.w; double ka = x.turn ? x.sv : x.su, kl = x.turn ? x.su : x.sv; if (x.seam) { const double n = std::max(1., floor(round_ * ka / W + .5)) * W / round_; kl *= n / ka; ka = n; } const double a = (part == PP_IN ? 1 : -1) * th * r * ka, b = l * kl; c.u = (x.turn ? b : a) + x.ou; c.v = (x.turn ? -a : b) + x.ov;
    }
    void lay(PatchV& c, int part, V3 n, V3 mid) const { const PipeTex& x = q.t[part]; const Material& m = g_mats[x.mat]; V3 a, b; faceAxes(n, a, b); const V3 d = c.p - mid; if (x.turn && part != PP_END) { c.u = dot(d, b) * x.su; c.v = -dot(d, a) * x.sv; } else { c.u = dot(d, a) * x.su; c.v = dot(d, b) * x.sv; } c.u += m.w * .5 + x.ou; c.v += m.h * .5 + x.ov; }
    static Patch blank(int w, int h) { Patch p; p.w = w; p.h = h; p.c.resize((size_t)w * h); return p; }

    void band(const PatchRow* r, int c, int part, const std::function<void(PatchV&, double, int)>& tex, const V3* face = nullptr) {   // all the way around, between two outlines, r: three rows of control points
        std::vector<double> k = K[c]; k.push_back(k[0] + 2 * DPI); const int n = (int)k.size() - 1; for (int a = 0; a < n; a += 8) { const int m = std::min(8, n - a); Patch p = blank(m * 2 + 1, 3); for (int i = 0; i < m; i++) { V3 o[3]; ringSub(A, k[a + i], k[a + i + 1], o); for (int x = 0; x < 3; x++) for (int y = 0; y < 3; y++) { PatchV& v = p.c[(i * 2 + x) * 3 + y]; v.p = r[y].c + r[y].X * o[x].x + r[y].Y * o[x].y; tex(v, k[a + i] + (k[a + i + 1] - k[a + i]) * x * .5, y); } } if (part == PP_IN && !face) patchFlip(p); put(p, part, face); }
    }
    static PatchRow mid(const PatchRow& a, const PatchRow& b) { return { (a.c + b.c) * .5, (a.X + b.X) * .5, (a.Y + b.Y) * .5 }; }
    void tube(const PatchRow& a, const PatchRow& b, const PatchRow& m, int c, int part, double r, double l0, double l1) { const PatchRow x[3] = { a, m, b }; band(x, c, part, [&](PatchV& v, double th, int y) { wrap(v, part, th, r, l0 + (l1 - l0) * y * .5); }); }
    void disc(const PatchRow& r, int c, int part, V3 n) {
        if (K[c].size() == 4) { Patch p = blank(3, 3); static const int at[4][3] = { { 0, 3, 6 }, { 6, 7, 8 }, { 8, 5, 2 }, { 2, 1, 0 } }; for (int i = 0; i < 4; i++) { V3 o[3]; ringSub(A, K[c][i], i < 3 ? K[c][i + 1] : K[c][0] + 2 * DPI, o); for (int k = 0; k < 3; k++) p.c[at[i][k]].p = r.c + r.X * o[k].x + r.Y * o[k].y; } p.c[4].p = r.c; for (auto& v : p.c) lay(v, part, n, r.c); put(p, part, &n); return; }
        const PatchRow z = { r.c, V3(), V3() }, x[3] = { r, mid(r, z), z }; band(x, c, part, [&](PatchV& v, double, int) { lay(v, part, n, r.c); }, &n);
    }
    void rim(const PatchRow& a, const PatchRow& b, int c, int part, V3 n) { const PatchRow x[3] = { a, mid(a, b), b }; band(x, c, part, [&](PatchV& v, double, int) { lay(v, part, n, a.c); }, &n); }

    // ---- pipes and their turns ----
    void chain(int ci) {
        const PipeChain& c = pl.ch[ci]; const int n = (int)c.s.size(); const bool hol = q.o.hollow; double base = 0;
        for (int i = 0; i < n; i++) {
            const int s = c.s[i], ja = c.j[i], jb = c.j[i + 1]; const double r = q.s[s].r, l = pipeLen(q, s), h = q.o.collar, cw = std::max(1., 2 * h); const V3 o = q.j[ja], a = pipeDir(q, ja, jb), e1 = pl.e1[s], e2 = cross(a, e1); const PatchEnd &x = E[s * 2 + (q.s[s].a == ja ? 0 : 1)], &y = E[s * 2 + (q.s[s].a == ja ? 1 : 0)];
            const bool f0 = i == 0 && !c.closed && !H[ja].kind, f1 = i == n - 1 && !c.closed && !H[jb].kind; const double s0 = x.d + x.cone, s1 = l - y.d - y.cone, tws = twist[s]; auto row = [&](double t, double rr) { PatchRow k = { o + a * t, e1 * rr, e2 * rr }; if (tws != 0 && t > s0) { const Mat m = rotAxis(a, tws * std::min(1., (t - s0) / std::max(1e-9, s1 - s0))); k.X = m.dir(k.X); k.Y = m.dir(k.Y); } return k; };
            auto piece = [&](double t0, double t1, double r0, double r1, int part) { if (t1 - t0 < 1e-4) return; const PatchRow u = row(t0, r0), v = row(t1, r1); tube(u, v, mid(u, v), ci, part, std::max(r0, r1), base + t0, base + t1); }; auto both = [&](double t0, double t1, double r0, double r1) { piece(t0, t1, r0, r1, PP_OUT); if (hol) piece(t0, t1, pipeInner(q, r0), pipeInner(q, r1), PP_IN); };
            seg = -1; joint = ja; both(x.d, s0, x.R, r); seg = s; joint = -1; const bool ring = h > 0 && s1 - s0 >= 3 * cw; const double R = ring ? r + h : r, in = pipeInner(q, r), tw = std::min(std::max(.5, q.o.wall), (s1 - s0) / 3); const bool lid = hol && q.o.closed;
            if (ring) { piece(s0, s0 + cw, R, R, PP_OUT); piece(s0 + cw, s1 - cw, r, r, PP_OUT); piece(s1 - cw, s1, R, R, PP_OUT); rim(row(s0 + cw, R), row(s0 + cw, r), ci, PP_OUT, a); rim(row(s1 - cw, R), row(s1 - cw, r), ci, PP_OUT, -a); if (!f0) rim(row(s0, R), row(s0, r), ci, PP_OUT, -a); if (!f1) rim(row(s1, R), row(s1, r), ci, PP_OUT, a); } else piece(s0, s1, r, r, PP_OUT);
            if (hol) piece(s0 + (f0 && lid ? tw : 0), s1 - (f1 && lid ? tw : 0), in, in, PP_IN);
            for (int e = 0; e < 2; e++) if (e ? f1 : f0) { const double t = e ? s1 : s0; const V3 m = e ? a : -a; if (hol && !lid) rim(row(t, R), row(t, in), ci, PP_END, m); else disc(row(t, R), ci, PP_END, m); if (lid) disc(row(e ? t - tw : t + tw, in), ci, PP_IN, -m); }
            seg = -1; joint = jb; both(s1, l - y.d, r, y.R); base += l; const PipeBend& b = pl.bend[jb]; if ((i == n - 1 && !c.closed) || !b.on || b.flat) continue;
            const V3 v = pipeDir(q, jb, c.j[i + 1 < n ? i + 2 : 1]), w = norm(cross(a, v)); const int nb = std::max(1, (int)ceil(b.phi / (b.phi > DPI / 2 + .02 ? DPI / (A == 8 ? 6 : 4) : 2 * DPI / A) - 1e-3)); /* steep turns get more */ const double g = b.phi / nb, tn = tan(g / 2); const Mat M1 = rotAxis(w, g); for (int part = 0; part < (hol ? 2 : 1); part++) { const double rr = part ? pipeInner(q, b.R) : b.R; PatchRow k = row(l - b.T, rr); V3 d = a; double at = base - b.T; for (int m = 0; m < nb; m++) { const V3 in_ = cross(w, d), d2 = M1.dir(d); const PatchRow md = { k.c + d * (b.B * tn), k.X - d * (dot(k.X, in_) * tn), k.Y - d * (dot(k.Y, in_) * tn) }, e = { k.c + (d + d2) * (b.B * tn), M1.dir(k.X), M1.dir(k.Y) }; tube(k, e, md, ci, part ? PP_IN : PP_OUT, b.R, at, at + b.B * g); k = e; d = d2; at += b.B * g; } } base += b.B * b.phi - 2 * b.T;
        }
    }

    // ---- connectors ----
    static void meet(V3 a, V3 u, V3 b, V3 v, V3& ca, V3& cb, double deep = .5) {   // leaves a along -u and gets to b along v. deep: how far it follows them towards the joint
        const V3 w = a - b; const double c = dot(u, v), k = 1 - c * c, l = len(w); double s, t; const double half = sqrt(std::max(0., (1 - c) / 2)); /* sine of half the angle between them */ const double s0 = l / (2 * std::max(.05, half)); if (k < .003) s = t = l * .5; else { const double p = dot(w, u), r = dot(w, v); s = (p - c * r) / k; t = (c * p - r) / k; } s = std::max(.35 * s0, std::min(1.6 * s0, s)); t = std::max(.35 * s0, std::min(1.6 * s0, t)); ca = a - u * (s * deep); cb = b - v * (t * deep);
    }
    double folded(size_t from) const {   // how much of the patches since then lies the wrong way around
        double r = 0; std::vector<PatchP> t; for (size_t k = from; k < out.size(); k++) { t.clear(); patchTris(out[k], t); for (size_t i = 0; i + 2 < t.size(); i += 3) { const V3 n = cross(t[i + 1].p - t[i].p, t[i + 2].p - t[i].p); if (len(n) > .3 && dot(norm(n), norm(t[i].n + t[i + 1].n + t[i + 2].n)) < .3) r += len(n); } } return r;
    }
    void melt(int j) {   // a pipe right between two others can make the usual shape fold over. Then the way around it goes deeper, and the middle gets flatter
        static const double T[][3] = { { 0, 1, 0 }, { .15, 1, 0 }, { .3, 1, 0 }, { .4, 1, 0 }, { 0, .5, 0 }, { .15, .5, 0 }, { .3, .5, 0 }, { .4, .5, 0 }, { 0, 0, 0 }, { .2, 0, 0 }, { .4, 0, 0 }, { .15, 1, -.12 }, { .3, .5, -.12 }, { .4, 0, -.12 }, { 0, .5, -.2 }, { .4, .5, -.2 }, { 0, 0, .2 }, { .2, 0, .2 }, { .07, .8, 0 }, { .22, .25, 0 }, { .3, 1, .1 }, { .4, .25, .1 }, { .1, 0, -.06 }, { .5, 0, 0 }, { .5, .5, -.06 }, { .1, .3, .1 }, { 0, .2, .3 }, { .25, .1, -.3 } }; const size_t n0 = out.size(); double least = 1e30; Patches best;
        for (auto& t : T) { out.resize(n0); meltTry(j, t[0], t[1], t[2]); const double f = folded(n0); if (f <= 0) return; if (f < least - 1e-6) { least = f; best.assign(out.begin() + n0, out.end()); } if (H[j].A.size() < 3) return; } out.resize(n0); out.insert(out.end(), best.begin(), best.end());
    }
    void meltTry(int j, double around, double soft, double all) {   // around: how much deeper between two pipes that have another one in the middle. soft: 1 goes on smoothly into the corners. all: deeper everywhere
        const PatchHub& h = H[j]; const V3 c = q.j[j]; for (int part = 0; part < (q.o.hollow ? 2 : 1); part++) {
            const double R = part ? pipeInner(q, h.R) : h.R; std::map<std::pair<int, int>, PatchEdge> ed_; auto at = [&](const PatchArm& a, V3 o) { return c + a.u * E[a.s * 2 + a.e].d + (a.e1 * o.x + a.e2 * o.y) * R; };
            strips(h, [&](int i, int n, PatchArc x, PatchArc y) {
                const PatchArm &a = h.A[i], &b = h.A[n]; double deep = .5 + all; if (around > 0) { const V3 s = a.u + b.u; double in_ = 0; if (len(s) > .05) { const V3 mid_ = norm(s); const double c0 = dot(a.u, mid_); for (int k = 0; k < (int)h.A.size(); k++) if (k != i && k != n) in_ = std::max(in_, (dot(h.A[k].u, mid_) - c0) / std::max(1e-3, 1 - c0)); } deep += around * std::min(1., 2 * in_); } std::vector<double> ta, tb; split(h, x, y, ta, tb); const int m = (int)ta.size() - 1; std::vector<std::array<V3, 5>> g(m * 2 + 1); std::vector<double> th(m * 2 + 1);
                for (int k = 0; k < m; k++) { V3 o[3], p[3]; if (x.dl > 0) ringSub(A, ta[k], ta[k + 1], o); else { ringSub(A, ta[k + 1], ta[k], o); std::swap(o[0], o[2]); } if (y.dl > 0) ringSub(A, tb[k], tb[k + 1], p); else { ringSub(A, tb[k + 1], tb[k], p); std::swap(p[0], p[2]); } for (int z = 0; z < 3; z++) { auto& l = g[k * 2 + z]; l[0] = at(a, o[z]); l[4] = at(b, p[z]); meet(l[0], a.u, l[4], b.u, l[1], l[3], deep); l[2] = (l[1] + l[3]) * .5; th[k * 2 + z] = ta[k] + (ta[k + 1] - ta[k]) * z * .5; } }
                for (int f = 0; f < m; f += 8) { const int w = std::min(8, m - f) * 2 + 1; Patch p = blank(w, 5); for (int k = 0; k < w; k++) { const auto& l = g[f * 2 + k]; double run = 0; for (int z = 0; z < 5; z++) { if (z) run += len(l[z] - l[z - 1]); PatchV& v = p.c[k * 5 + 4 - z]; v.p = l[z]; wrap(v, part ? PP_IN : PP_OUT, th[f * 2 + k], h.R, -a.sg * run); } } if (part) patchFlip(p); put(p, part ? PP_IN : PP_OUT); }
                PatchEdge e; const auto &l = g.back(), &k = g[g.size() - 2], &l0 = g[0], &k0 = g[1]; for (int z = 0; z < 5; z++) e.p[z] = l[z]; e.t = l[2] - k[2]; ed_[{ i, n }] = e; for (int z = 0; z < 5; z++) e.p[z] = l0[4 - z]; e.t = l0[2] - k0[2]; ed_[{ n, i }] = e;
            });
            for (auto& f : h.F) {   // what is left between three or more of those: one patch per corner around a middle
                const int m = (int)f.v.size(); std::vector<PatchEdge> e; for (int k = 0; k < m; k++) e.push_back(ed_[{ f.v[k], f.v[(k + 1) % m] }]); V3 g, C; for (auto& x : e) g = g + x.p[2] * (1. / m); std::vector<V3> in; for (auto& x : e) { const V3 d = g - x.p[2], hz = d - f.n * dot(d, f.n), t = x.t - f.n * dot(x.t, f.n); V3 k = (x.p[2] + g) * .5; if (dot(t, t) > 1e-8) { const double L = dot(hz, t) / dot(t, t); k = x.p[2] + x.t * (.5 * std::max(0., L)) + (hz - t * std::max(0., L)) * .5; } k = (x.p[2] + g) * .5 + (k - (x.p[2] + g) * .5) * soft; in.push_back(k); C = C + k * (1. / m); }
                for (int k = 0; k < m; k++) { const PatchEdge &x = e[k], &y = e[(k + m - 1) % m]; Patch p = blank(3, 3); V3 v[9] = { x.p[0], y.p[3], y.p[2], x.p[1], V3(), in[(k + m - 1) % m], x.p[2], in[k], C }; v[4] = (v[1] + v[3] + v[5] + v[7]) * .5 - (v[0] + v[2] + v[6] + v[8]) * .25; for (int z = 0; z < 9; z++) { p.c[z].p = v[z]; lay(p.c[z], part ? PP_IN : PP_OUT, f.n, c); } if (part) patchFlip(p); put(p, part ? PP_IN : PP_OUT); }
            }
        }
    }
    void holes(int j) {
        const PatchHub& h = H[j]; const V3 c = q.j[j]; const PatchArm &a = h.A[h.a], &b = h.A[h.b]; const double da = E[a.s * 2 + a.e].d, db = E[b.s * 2 + b.e].d;
        for (int part = 0; part < (q.o.hollow ? 2 : 1); part++) {
            const int pt_ = part ? PP_IN : PP_OUT; const double R = part ? pipeInner(q, h.R) : h.R, tR = h.R; auto ringA = [&](V3 o) { return a.u * da + (a.e1 * o.x + a.e2 * o.y) * R; }; auto ringB = [&](V3 o) { return b.u * db + (b.e1 * o.x + b.e2 * o.y) * R; };
            auto piece = [&](double t0, double t1, V3* o) { if (t1 > t0) ringSub(A, t0, t1, o); else { ringSub(A, t1, t0, o); std::swap(o[0], o[2]); } }; auto angle = [&](V3 p) { return atan2(dot(p, h.Z), dot(p, h.Y)); }; auto near_ = [](double x, double to) { return to + remainder(x - to, 2 * DPI); }; auto S = [&](double x, double ph) { return h.X * x + (h.Y * cos(ph) + h.Z * sin(ph)) * (R * mainR(h, x, ph)); };
            const double t0 = thOf(a, h.Y); auto tex = [&](PatchV& v, double ph, double x) { wrap(v, pt_, t0 + a.sg * ph, tR, a.sg * x); };
            auto cut = [&](const PatchArm& w, double r, double th0, double th1, V3* s) { V3 o[3]; piece(th0, th1, o); for (V3& v : o) v = (w.e1 * v.x + w.e2 * v.y) * r; const double x = hit(h, w, o[0], R), z = hit(h, w, o[2], R), y = hit(h, w, (o[0] + o[1] * 2 + o[2]) * .25, R); s[0] = o[0] + w.u * x; s[1] = o[1] + w.u * (2 * y - (x + z) * .5); s[2] = o[2] + w.u * z; };   // where the thin pipe goes through
            for (auto& k : h.H) {
                const PatchArm& w = h.A[k.arm]; const double r = part ? pipeInner(q, w.r) : w.r, dw = E[w.s * 2 + w.e].d; V3 crn[4]; { V3 o[3]; ringSub(A, k.a0, k.a0, o); crn[0] = ringA(o[0]); ringSub(A, k.a1, k.a1, o); crn[1] = ringA(o[0]); ringSub(A, k.b1, k.b1, o); crn[2] = ringB(o[0]); ringSub(A, k.b0, k.b0, o); crn[3] = ringB(o[0]); }
                sides(h, k, [&](int side, PatchArc x, PatchArc y) {
                    std::vector<double> ta, tb; split(h, x, y, ta, tb); const int m = (int)ta.size() - 1; if (x.arm < 0) { ta.clear(); for (double t : tb) ta.push_back((t - y.th) / y.dl); }
                    for (int f = 0; f < m; f += 8) {
                        const int n = std::min(8, m - f); Patch p = blank(n * 2 + 1, 3); V3 out_; for (int i = 0; i < n; i++) {
                            V3 o[3], s[3], g[3]; if (x.arm < 0) { o[0] = crn[side] + (crn[(side + 1) % 4] - crn[side]) * ta[f + i]; o[2] = crn[side] + (crn[(side + 1) % 4] - crn[side]) * ta[f + i + 1]; o[1] = (o[0] + o[2]) * .5; } else { piece(ta[f + i], ta[f + i + 1], o); for (V3& v : o) v = side ? ringB(v) : ringA(v); } cut(w, r, tb[f + i], tb[f + i + 1], s);
                            auto on = [&](V3 u, V3 v) { return S((dot(u, h.X) + dot(v, h.X)) * .5, (near_(angle(u), k.ph) + near_(angle(v), k.ph)) * .5); }; g[0] = on(o[0], s[0]) * 2 - (o[0] + s[0]) * .5; g[2] = on(o[2], s[2]) * 2 - (o[2] + s[2]) * .5; const V3 om = (o[0] + o[1] * 2 + o[2]) * .25, sm = (s[0] + s[1] * 2 + s[2]) * .25, M0 = on(om, sm); g[1] = M0 * 4 - (o[0] + o[2] + s[0] + s[2]) * .25 - (o[1] + s[1] + g[0] + g[2]) * .5; out_ = M0 - h.X * dot(M0, h.X);
                            for (int z = 0; z < 3; z++) { PatchV* v = &p.c[(i * 2 + z) * 3]; const V3 l[3] = { o[z], g[z], s[z] }; for (int t = 0; t < 3; t++) { v[t].p = l[t] + c; tex(v[t], near_(angle(l[t]), k.ph), dot(l[t], h.X)); } }
                        } if (part) out_ = -out_; put(p, pt_, &out_);
                    }
                });
                std::vector<double> kn = K[w.ch]; kn.push_back(kn[0] + 2 * DPI); const int m = (int)kn.size() - 1; for (int f = 0; f < m; f += 8) { const int n = std::min(8, m - f); Patch p = blank(n * 2 + 1, 3); for (int i = 0; i < n; i++) { V3 s[3], o[3]; cut(w, r, kn[f + i], kn[f + i + 1], s); ringSub(A, kn[f + i], kn[f + i + 1], o); for (int z = 0; z < 3; z++) { const V3 e = w.u * dw + (w.e1 * o[z].x + w.e2 * o[z].y) * r, l[3] = { s[z], (s[z] + e) * .5, e }; for (int t = 0; t < 3; t++) { PatchV& v = p.c[(i * 2 + z) * 3 + t]; v.p = l[t] + c; wrap(v, pt_, kn[f + i] + (kn[f + i + 1] - kn[f + i]) * z * .5, w.r, w.sg * dot(l[t], w.u)); } } } if ((w.sg < 0) != (part > 0)) patchFlip(p); put(p, pt_); }
            }
            for (size_t i = 0; i < h.H.size(); i++) {   // the rest of the thick pipe between the holes
                const PatchHole &k = h.H[i], &n = h.H[(i + 1) % h.H.size()]; const double gap = h.H.size() > 1 ? wrapA(n.lo - k.hi) : 2 * DPI - (k.hi - k.lo); if (gap < .036 || gap > 2 * DPI - .036) continue; PatchArc x, y; x.arm = h.a; x.th = k.a1; x.dl = turn(k.a1, n.a0, a.sg); y.arm = h.b; y.th = k.b1; y.dl = turn(k.b1, n.b0, -b.sg); std::vector<double> ta, tb; split(h, x, y, ta, tb); const int m = (int)ta.size() - 1;
                for (int f = 0; f < m; f += 8) { const int w = std::min(8, m - f); Patch p = blank(w * 2 + 1, 3); V3 out_; for (int g = 0; g < w; g++) { V3 o[3], s[3]; piece(ta[f + g], ta[f + g + 1], o); piece(tb[f + g], tb[f + g + 1], s); for (int z = 0; z < 3; z++) { const V3 l0 = ringA(o[z]), l2 = ringB(s[z]), l[3] = { l0, (l0 + l2) * .5, l2 }; const double th = ta[f + g] + (ta[f + g + 1] - ta[f + g]) * z * .5; for (int t = 0; t < 3; t++) { PatchV& v = p.c[(g * 2 + z) * 3 + t]; v.p = l[t] + c; wrap(v, pt_, th, tR, a.sg * dot(l[t], h.X)); } } } { const V3 v = patchAt(p, w * .5, .5).p - c; out_ = v - h.X * dot(v, h.X); } if (part) out_ = -out_; put(p, pt_, &out_); }
            }
        }
    }
    void run() { for (auto& t : q.t) loadMat(t.mat); plan(); knots(); for (size_t c = 0; c < pl.ch.size(); c++) chain((int)c); seg = -1; for (size_t j = 0; j < H.size(); j++) { joint = (int)j; if (H[j].kind == 1) melt((int)j); if (H[j].kind == 2) holes((int)j); } }
};
static Patches pipePatches(const Pipe& p, std::vector<char>& bad) { PatchMaker m(p); m.run(); bad.resize(p.j.size(), 0); for (size_t i = 0; i < m.bad.size(); i++) bad[i] |= m.bad[i]; return std::move(m.out); }

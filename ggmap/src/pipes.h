// pipes.h - live pipes: joints (the boxes) and segments between them, each with its own radius, and the brushes that follow from it
#pragma once
#include "stairs.h"

enum { PP_OUT, PP_IN, PP_END, PP_COUNT, PP_HID = PP_COUNT };
static const char* const PPN[PP_COUNT] = { "Outside", "Inside", "Ends" };
struct PipeSeg { int a = 0, b = 0; double r = 16; };
struct PipeOpt { int sides = 12; bool hollow = false; double wall = 4; bool closed = false; double bend = 2; int cuts = 3; double collar = 0; bool patch = false; int arcs = 4; };   // patch: curved surfaces instead of brushes, arcs of them around. bend: how wide turns are, in radii. cuts: miters of a 90 degree turn. collar: how far the rings at the joints stick out
struct PipeTex { int mat = 0; u32 contents = 0, flags = 0; int value = 0; double su = 2, sv = 2, ou = 0, ov = 0; bool turn = false, seam = true; };   // su, sv: texels per unit, U runs around. seam: stretched a little so that it repeats a whole number of times around
struct PipeBit { int seg = -1, joint = -1; std::vector<u8> part; };   // what a brush belongs to, and what each of its sides is
struct PatchV { V3 p; double u = 0, v = 0; };
struct Patch { int w = 0, h = 0, mat = 0, part = 0, seg = -1, joint = -1, value = 0, fine = 6; u32 contents = 0, flags = 0; std::vector<PatchV> c; const PatchV& at(int i, int k) const { return c[(size_t)i * h + k]; } };   // a curved surface: w x h control points, column by column, u and v in whole pictures. fine: into how many flat pieces a curve is drawn
struct Pipe { std::vector<V3> j; std::vector<PipeSeg> s; PipeOpt o; PipeTex t[PP_COUNT]; std::vector<BrushP> made; std::vector<PipeBit> bits; std::vector<char> bad; bool dirty = true; std::shared_ptr<std::vector<Patch>> pat; std::vector<double> seam; };   // seam: only while building, by joint: half the length of the piece where a loop closes. bad: joints without enough room. pat: the curved version. Its brushes stay in the map too: for picking, walking into, and games without curves

struct PipeBend { bool on = false, flat = true; double phi = 0, T = 0, B = 0, R = 0, lo = 0, want = 0; int n = 1; };   // T: from the joint to where the turn starts, B: radius of the turn
struct PipeChain { std::vector<int> j, s; bool closed = false; };
struct PipePlan { std::vector<std::vector<int>> at; std::vector<char> plain, hub; std::vector<V3> e1; std::vector<PipeBend> bend; std::vector<double> d; std::vector<PipeChain> ch; std::vector<std::vector<Brush>> fit; };   // d: where a segment starts at a fitting, [2 * segment + end]
struct PipeArm { int s = 0, e = 0; V3 u, e1, e2; double r = 0, d = 0; };
struct PipeSec { V3 o, a, e1, n0, n1; double s0 = 0, s1 = 0, r0 = 0, r1 = 0, w0 = 0, w1 = 0, v = 0; int seg = -1, joint = -1; int p0 = PP_HID, p1 = PP_HID; };   // a straight piece around the line o + a * s, cut at both ends. w: radius of the hole

static double pipeInner(const Pipe& p, double r) { return p.o.hollow ? std::max(r * .15, r - std::max(.5, p.o.wall)) : 0; }
static double pipeCorner(const Pipe& p) { return 1 / cos(DPI / p.o.sides); }
static double unitD(double v) { double r = floor(v + .5); return fabs(v - r) < 1e-12 ? r : v; }
static V3 pipeRound(V3 e1, V3 e2, double q) { return e1 * unitD(cos(q)) + e2 * unitD(sin(q)); }
static V3 pipeSideN(const Pipe& p, V3 e1, V3 e2, int k) { return pipeRound(e1, e2, k * 2 * DPI / p.o.sides); }
static V3 pipeEdge(const Pipe& p, V3 e1, V3 e2, int k) { return pipeRound(e1, e2, (k + .5) * 2 * DPI / p.o.sides) * pipeCorner(p); }   // for radius 1. Radius is measured to the flat sides
static V3 pipeCarry(V3 a, V3 b, V3 v) {   // turns v along with a direction that goes from a to b
    V3 w = cross(a, b); double l = len(w); if (l > 1e-9) v = rotAxis(w, atan2(l, dot(a, b))).dir(v); v = norm(v - b * dot(v, b)); return V3(unitD(v.x), unitD(v.y), unitD(v.z));
}
static V3 pipeBase(V3 a) { return fabs(a.z) > .9999 ? norm(V3(1, 0, 0) - a * a.x) : norm(cross(V3(0, 0, 1), a)); }
static V3 pipeDir(const Pipe& p, int from, int to) { V3 d = norm(p.j[to] - p.j[from]); return V3(unitD(d.x), unitD(d.y), unitD(d.z)); }
static double pipeLen(const Pipe& p, int s) { return len(p.j[p.s[s].b] - p.j[p.s[s].a]); }
static int pipeOther(const Pipe& p, int s, int j) { return p.s[s].a == j ? p.s[s].b : p.s[s].a; }

// ---- textures ----
static void pipeTexBase(FaceTex& t, const PipeTex& x) { t.mat = x.mat; t.contents = x.contents; t.flags = x.flags; t.fixed = false; loadMat(x.mat); }
static void pipeFlat(const Pipe& p, Face& f, int part, V3 c) {   // ends and fittings: lies straight on the side
    FaceTex t; if (part == PP_HID) { t.mat = caulkMat(); boxProject(t, f.p.n, 1); } else { const PipeTex& x = p.t[part]; pipeTexBase(t, x); V3 a, b; faceAxes(f.p.n, a, b); if (x.turn && part != PP_END) { t.U = b * x.su; t.V = a * -x.sv; } else { t.U = a * x.su; t.V = b * x.sv; } t.uo = g_mats[x.mat].w * .5 - dot(t.U, c) + x.ou; t.vo = g_mats[x.mat].h * .5 - dot(t.V, c) + x.ov; } t.value = part; f.t = t;
}
static void pipeWrap(const Pipe& p, Face& f, int part, const PipeSec& q, V3 nk, int k, double r0, double r1) {   // around and along the pipe
    const PipeTex& x = p.t[part]; FaceTex t; pipeTexBase(t, x); const int N = p.o.sides; const double r = (r0 + r1) * .5, wf = 2 * r * tan(DPI / N), W = x.turn ? g_mats[x.mat].h : g_mats[x.mat].w, side = part == PP_IN ? -1 : 1;
    double ka = x.turn ? x.sv : x.su, kl = x.turn ? x.su : x.sv; if (x.seam) { double rep = std::max(1., floor(N * wf * ka / W + .5)), n = rep * W / (N * wf); kl *= n / ka; ka = n; }
    double s0 = q.s0 - r0 * dot(q.n0, nk) / dot(q.n0, q.a), s1 = q.s1 - r1 * dot(q.n1, nk) / dot(q.n1, q.a); V3 a = q.o + q.a * s0 + nk * r0, b = q.o + q.a * s1 + nk * r1, L = b - a; double l = len(L), run = q.s1 - q.s0; if (l < 1e-6 || dot(L, q.a) <= 0) { L = q.a; l = run; } else L = L * (1 / l);
    V3 U = cross(nk * side, q.a) * ka, V = L * (kl * std::max(.25, std::min(4., run / l))); double uo = -side * k * wf * ka - dot(U, a), vo = q.v * kl - dot(V, a); if (x.turn) { t.U = V; t.uo = vo + x.ou; t.V = -U; t.vo = -uo + x.ov; } else { t.U = U; t.uo = uo + x.ou; t.V = V; t.vo = vo + x.ov; } t.value = part; f.t = t;
}

// ---- brushes ----
typedef std::vector<std::pair<Brush, PipeBit>> PipeOut;
static bool pipePut(const Pipe& p, Brush& b, int seg, int joint, PipeOut& out) {   // the part of a side travels in its value until the brush is built
    if (!buildBrush(b) || volume(b) < 1e-3) return false; PipeBit k; k.seg = seg; k.joint = joint; for (auto& f : b.f) { int c = std::max(0, std::min((int)PP_HID, f.t.value)); k.part.push_back((u8)c); f.t.value = c == PP_HID ? 0 : p.t[c].value; } out.push_back({ b, k }); return true;
}
static void pipeSection(const Pipe& p, const PipeSec& q, PipeOut& out) {
    const V3 e2 = cross(q.a, q.e1), c0 = q.o + q.a * q.s0, c1 = q.o + q.a * q.s1; const int N = p.o.sides; auto cut = [&](Brush& b) { Face f; f.p.n = q.n0; f.p.d = dot(f.p.n, c0); pipeFlat(p, f, q.p0, c0); b.f.push_back(f); f.p.n = q.n1; f.p.d = dot(f.p.n, c1); pipeFlat(p, f, q.p1, c1); b.f.push_back(f); };
    auto wall = [&](int k, bool in) { V3 nk = pipeSideN(p, q.e1, e2, k); double r0 = in ? q.w0 : q.r0, r1 = in ? q.w1 : q.r1; Face f; f.p.n = fabs(r0 - r1) < 1e-9 ? nk : norm(nk * (q.s1 - q.s0) + q.a * (r0 - r1)); f.p.d = dot(f.p.n, c0 + nk * r0); if (in) { f.p.n = -f.p.n; f.p.d = -f.p.d; } pipeWrap(p, f, in ? PP_IN : PP_OUT, q, nk, k, r0, r1); return f; };
    if (q.w0 <= 0 || q.w1 <= 0) { Brush b; cut(b); for (int k = 0; k < N; k++) b.f.push_back(wall(k, false)); pipePut(p, b, q.seg, q.joint, out); return; }
    for (int k = 0; k < N; k++) { Brush b; cut(b); b.f.push_back(wall(k, false)); b.f.push_back(wall(k, true)); for (int s = 0; s < 2; s++) { double g = (k + (s ? .5 : -.5)) * 2 * DPI / N; Face f; f.p.n = pipeRound(q.e1, e2, g + (s ? DPI / 2 : -DPI / 2)); f.p.d = dot(f.p.n, q.o); pipeFlat(p, f, PP_HID, c0); b.f.push_back(f); } pipePut(p, b, q.seg, q.joint, out); }
}

// ---- fittings where three or more pipes meet: the hull around the ends of all of them ----
static bool pipeFit(const Pipe& p, std::vector<PipeArm>& A) {   // finds how far from the joint each pipe has to end so that its end lies flat on that hull
    const size_t n = A.size(); const int N = p.o.sides; if (n * N > 400) return false; std::vector<std::vector<double>> c(n, std::vector<double>(n)), sup = c; double big = 1;
    for (size_t i = 0; i < n; i++) for (size_t k = 0; k < n; k++) if (i != k) { c[i][k] = dot(A[i].u, A[k].u); if (c[i][k] > .9998) return false; double m = 0; for (int e = 0; e < N; e++) m = std::max(m, dot(pipeEdge(p, A[k].e1, A[k].e2, e), A[i].u) * (A[k].r + p.o.collar)); sup[i][k] = m; big = std::max(big, A[k].r); }
    for (auto& a : A) a.d = 1; bool ok = false; for (int it = 0; it < 3000 && !ok; it++) { ok = true; for (size_t i = 0; i < n; i++) { double v = 1; for (size_t k = 0; k < n; k++) if (k != i) v = std::max(v, A[k].d * c[i][k] + sup[i][k]); if (v > big * 200) return false; if (fabs(v - A[i].d) > 1e-7) ok = false; A[i].d = v; } } if (!ok) return false; for (auto& a : A) a.d = cleanD(a.d); return true;
}
static bool pipeHub(const Pipe& p, V3 c, int joint, const std::vector<PipeArm>& A, PipeOut& out) {
    Brush O; const int N = p.o.sides; auto hull = [&](bool in, Brush& b) { std::vector<V3> v; for (auto& a : A) for (int e = 0; e < N; e++) v.push_back(c + a.u * a.d + pipeEdge(p, a.e1, a.e2, e) * (in ? pipeInner(p, a.r) : a.r)); return hullBrush(v, nullptr, FaceTex(), 1, b); };
    auto opening = [&](const Face& f) { for (size_t i = 0; i < A.size(); i++) if (dot(f.p.n, A[i].u) > 1 - 1e-7 && fabs(f.p.d - dot(A[i].u, c) - A[i].d) < .03) return (int)i; return -1; }; const double ring = N * tan(DPI / N);
    auto sealed = [&](const Brush& b, bool in) { size_t n = 0; for (auto& f : b.f) { int i = opening(f); if (i < 0) continue; double r = in ? pipeInner(p, A[i].r) : A[i].r, a = ring * r * r; const double x = faceArea(b, f); if (x > a * .99 - .1 && (!in || x < a * 1.01 + .1)) n++; } return n == A.size(); };
    auto covered = [&](const Face& f) { int i = opening(f); return i >= 0 && faceArea(O, f) < ring * A[i].r * A[i].r + .1; };   // not when a thin pipe stands on the wide side of a thick one, or a corner of another pipe sticks out next to it
    if (!hull(false, O) || !sealed(O, false)) return false; for (auto& f : O.f) pipeFlat(p, f, covered(f) ? PP_HID : PP_OUT, c); if (!p.o.hollow) return pipePut(p, O, -1, joint, out);
    Brush I; if (!hull(true, I) || !sealed(I, true)) return false; const V3 m = centerOf(I.v); size_t n0 = out.size(); double want = volume(O) - volume(I), got = 0;
    for (auto& f : I.f) {   // one piece of wall behind every side of the hole, cut along the lines from the middle through its edges
        if (opening(f) >= 0) continue; Brush b; Face g; g.p.n = -f.p.n; g.p.d = -f.p.d; pipeFlat(p, g, PP_IN, c); b.f.push_back(g); const V3 fc = faceCenter(I, f); bool ok = true;
        for (size_t i = 0; i < f.idx.size(); i++) { V3 n = cross(I.v[f.idx[i]] - m, I.v[f.idx[(i + 1) % f.idx.size()]] - m); if (len(n) < 1e-9) { ok = false; break; } n = norm(n); if (dot(n, fc - m) > 0) n = -n; Face h; h.p.n = n; h.p.d = dot(n, m); pipeFlat(p, h, PP_HID, c); b.f.push_back(h); } if (!ok) continue; b.f.insert(b.f.end(), O.f.begin(), O.f.end()); if (pipePut(p, b, -1, joint, out)) got += volume(out.back().first);
    }
    if (fabs(got - want) < want * .01 + 1) return true; out.resize(n0); return false;
}

// ---- the plan: which joints turn, which split, and how much room they get ----
static void pipeChains(const Pipe& p, PipePlan& q) {
    const int nj = (int)p.j.size(), ns = (int)p.s.size(); q.at.assign(nj, {}); q.hub.assign(nj, 0); q.e1.assign(ns, V3(1, 0, 0)); q.ch.clear(); std::vector<char> done(ns, 0); for (int s = 0; s < ns; s++) if (pipeLen(p, s) > .5) { q.at[p.s[s].a].push_back(s); q.at[p.s[s].b].push_back(s); } else done[s] = 1;
    auto seam = [&](int j) { return j < (int)p.seam.size() && p.seam[j] > 0; }; auto stop = [&](int j) { return q.plain[j] || q.at[j].size() != 2 || seam(j); }; for (int j = 0; j < nj; j++) q.hub[j] = !q.plain[j] && (q.at[j].size() > 2 || seam(j));
    auto walk = [&](int j, int s) { PipeChain c; c.j = { j }; for (;;) { done[s] = 1; c.s.push_back(s); j = pipeOther(p, s, j); c.j.push_back(j); if (stop(j) || j == c.j[0]) break; int n = q.at[j][0] == s ? q.at[j][1] : q.at[j][0]; if (done[n]) break; s = n; } return c; };
    auto frames = [&](const PipeChain& c) { const int n = (int)c.s.size(); std::vector<V3> u; int k = 0; for (int i = 0; i < n; i++) u.push_back(pipeDir(p, c.j[i], c.j[i + 1])); bool ax = false; for (int i = 0; i < n; i++) if (axisV(u[i])) { k = i; ax = true; break; } if (!ax) for (int i = 1; i < n; i++) if (pipeLen(p, c.s[i]) > pipeLen(p, c.s[k])) k = i; q.e1[c.s[k]] = pipeBase(u[k]); for (int i = k + 1; i < n; i++) q.e1[c.s[i]] = pipeCarry(u[i - 1], u[i], q.e1[c.s[i - 1]]); for (int i = k; i-- > 0;) q.e1[c.s[i]] = pipeCarry(u[i + 1], u[i], q.e1[c.s[i + 1]]); };
    for (int j = 0; j < nj; j++) if (stop(j)) for (int s : q.at[j]) if (!done[s]) { q.ch.push_back(walk(j, s)); frames(q.ch.back()); }
    for (int s = 0; s < ns; s++) if (!done[s]) {   // a loop without splits: either the sides line up again after one round, or one joint gets a fitting
        PipeChain c = walk(p.s[s].a, s); frames(c); V3 u0 = pipeDir(p, c.j[0], c.j[1]), u1 = pipeDir(p, c.j[c.j.size() - 2], c.j.back()), a = q.e1[c.s[0]], b = pipeCarry(u1, u0, q.e1[c.s.back()]); double g = atan2(dot(cross(a, b), u0), dot(a, b)), st = 2 * DPI / p.o.sides; c.closed = fabs(g - floor(g / st + .5) * st) < 1e-6; if (!c.closed) q.hub[c.j[0]] = 1; q.ch.push_back(c);
    }
}
static double pipeCone(double a, double b) { return fabs(a - b); }
static void pipeBends(const Pipe& p, PipePlan& q) {
    q.bend.assign(p.j.size(), PipeBend()); for (size_t j = 0; j < p.j.size(); j++) {
        if (q.plain[j] || q.hub[j] || q.at[j].size() != 2) continue; PipeBend& b = q.bend[j]; const int s0 = q.at[j][0], s1 = q.at[j][1]; V3 u = -pipeDir(p, (int)j, pipeOther(p, s0, (int)j)), v = pipeDir(p, (int)j, pipeOther(p, s1, (int)j)); b.on = true; b.R = std::max(p.s[s0].r, p.s[s1].r); b.phi = atan2(len(cross(u, v)), dot(u, v)); b.flat = b.phi < 1e-6; if (b.flat) continue;
        b.n = std::max(1, (int)floor(p.o.cuts * b.phi / (DPI / 2) + .5)); if (b.phi > DPI / 2 + .02) b.n = std::max(b.n, (int)ceil(b.phi / (DPI / 4) - 1e-3)); /* a steep turn in one or two cuts is a spike or a flat wedge */ double t = tan(b.phi / 2), B = (b.R + p.o.collar) * pipeCorner(p) * 1.02; b.lo = B * t; b.want = std::max(B, p.o.bend * b.R) * t;
    }
}
static PipePlan pipePlan(const Pipe& p, std::vector<char>& bad, PipeOut* fit = nullptr) {
    PipePlan q; const size_t nj = p.j.size(), ns = p.s.size(); q.plain.assign(nj, 0); bad.assign(nj, 0);
    for (size_t round = 0; round <= nj; round++) {   // whatever has no room ends flat at the joint instead, that always works
        pipeChains(p, q); pipeBends(p, q); q.d.assign(ns * 2, 0); bool again = false; auto drop = [&](int j) { bad[j] = 1; if (!q.plain[j]) { q.plain[j] = 1; again = true; } }; if (fit) fit->clear();
        for (size_t j = 0; j < nj; j++) if (q.hub[j]) { std::vector<PipeArm> A; for (int s : q.at[j]) { PipeArm a; a.s = s; a.e = p.s[s].a == (int)j ? 0 : 1; a.u = pipeDir(p, (int)j, pipeOther(p, s, (int)j)); a.e1 = q.e1[s]; a.e2 = cross(a.u, a.e1); a.r = p.s[s].r; A.push_back(a); } PipeOut tmp; if (!pipeFit(p, A)) { drop((int)j); continue; } if (j < p.seam.size() && p.seam[j] > 0) for (auto& a : A) a.d = p.seam[j]; for (auto& a : A) q.d[a.s * 2 + a.e] = a.d; if (fit && !pipeHub(p, p.j[j], (int)j, A, *fit)) drop((int)j); }
        auto end = [&](int s, int e, bool lo) { int j = e ? p.s[s].b : p.s[s].a; const PipeBend& b = q.bend[j]; return b.on ? (lo ? b.lo : b.T) + (p.s[s].r < b.R - 1e-9 ? pipeCone(b.R, p.s[s].r) : 0) : q.d[s * 2 + e]; }; std::vector<double> left(ns, 0);
        for (size_t s = 0; s < ns; s++) { double l = pipeLen(p, (int)s); if (l <= .5) continue; left[s] = l - end((int)s, 0, true) - end((int)s, 1, true); if (left[s] < -1e-6) { drop(p.s[s].a); drop(p.s[s].b); } } if (again) continue;
        for (size_t j = 0; j < nj; j++) { PipeBend& b = q.bend[j]; if (!b.on || b.flat) continue; double more = b.want - b.lo; for (int s : q.at[j]) { const PipeBend& o = q.bend[pipeOther(p, s, (int)j)]; more = std::min(more, std::max(0., left[s]) * (o.on && !o.flat ? .5 : 1)); } b.T = b.lo + more; b.B = b.T / tan(b.phi / 2); } break;
    } return q;
}

static int pipeSplit(Pipe& p, int s, V3 at);
static std::vector<int> pipeSeams(Pipe& p) {   // a loop whose sides do not line up after one round is closed in the middle of its longest straight piece, so that all its corners are real bends. Returns which segment each added one was a part of
    std::vector<int> from; p.seam.assign(p.j.size(), 0); PipePlan q; q.plain.assign(p.j.size(), 0); pipeChains(p, q); std::vector<PipeChain> L; for (auto& c : q.ch) if (!c.closed && c.s.size() > 2 && c.j[0] == c.j.back() && q.hub[c.j[0]] && q.at[c.j[0]].size() == 2) { q.hub[c.j[0]] = 0; L.push_back(c); } if (L.empty()) return from; pipeBends(p, q);
    for (auto& c : L) {
        int best = -1; double room = 4, at = 0; for (int s : c.s) { const PipeBend &x = q.bend[p.s[s].a], &y = q.bend[p.s[s].b]; const double a = x.lo + pipeCone(x.R, p.s[s].r), b = pipeLen(p, s) - y.lo - pipeCone(y.R, p.s[s].r); if (b - a > room) { best = s; room = b - a; at = (a + b) / 2; } } if (best < 0) continue;
        const V3 a = p.j[p.s[best].a], b = p.j[p.s[best].b]; const double r = p.s[best].r; const int j = pipeSplit(p, best, a + norm(b - a) * at); p.seam.resize(p.j.size(), 0); p.seam[j] = std::max(1., std::min(r, room * .25)); from.push_back(best);
    } return from;
}
static void pipePieces(const Pipe& src, std::vector<Brush>& out, std::vector<PipeBit>& bits, std::vector<char>& bad) {
    Pipe p = src; p.made.clear(); p.pat = nullptr; const int nj0 = (int)p.j.size(), ns0 = (int)p.s.size(); const std::vector<int> from = pipeSeams(p);
    PipeOut fit; const PipePlan q = pipePlan(p, bad, &fit); bad.resize(nj0); PipeOut all; const double h = p.o.collar, cw = std::max(1., 2 * h);
    for (auto& c : q.ch) {
        std::vector<PipeSec> L; const int n = (int)c.s.size(); auto add = [&](PipeSec k) { if (k.s1 - k.s0 < .01) return; L.push_back(k); };
        for (int i = 0; i < n; i++) {
            const int s = c.s[i], ja = c.j[i], jb = c.j[i + 1]; const double r = p.s[s].r, l = pipeLen(p, s); const V3 a = pipeDir(p, ja, jb), e1 = q.e1[s]; const bool first = i == 0 && !c.closed, last = i == n - 1 && !c.closed;
            PipeSec k; k.o = p.j[ja]; k.a = a; k.e1 = e1; double s0 = 0, t0 = 0, s1 = l, t1 = l; V3 n0 = -a, n1 = a; std::vector<PipeSec> tail; auto cone = [&](double x, double y, double ra, double rb, int j) { PipeSec z = k; z.s0 = x; z.s1 = y; z.r0 = ra; z.r1 = rb; z.w0 = pipeInner(p, ra); z.w1 = pipeInner(p, rb); z.n0 = -a; z.n1 = a; z.joint = j; return z; };
            if (first) s0 = t0 = q.hub[ja] ? q.d[s * 2 + (p.s[s].a == ja ? 0 : 1)] : 0;
            else {   // comes out of a turn
                const PipeBend& b = q.bend[ja]; if (!b.flat) { V3 u = pipeDir(p, c.j[i ? i - 1 : n - 1], ja), w = cross(u, a); t0 = b.T; s0 = b.T - b.B * tan(b.phi / 2 / b.n); n0 = -norm(a + rotAxis(w, -b.phi / b.n).dir(a)); }
                if (r < b.R - 1e-9) { if (!b.flat) { PipeSec z = cone(s0, t0, b.R, b.R, ja); z.n0 = n0; add(z); } double y = t0 + pipeCone(b.R, r); add(cone(t0, y, b.R, r, ja)); s0 = t0 = y; n0 = -a; }
            }
            if (last) s1 = t1 = l - (q.hub[jb] ? q.d[s * 2 + (p.s[s].a == jb ? 0 : 1)] : 0);
            else {   // goes into one
                const PipeBend& b = q.bend[jb]; const V3 v = pipeDir(p, jb, c.j[i + 1 < n ? i + 2 : 1]); double sq = 0, st = 0, cl = r < b.R - 1e-9 ? pipeCone(b.R, r) : 0; V3 nm = a; if (!b.flat) { st = b.T; sq = b.T - b.B * tan(b.phi / 2 / b.n); nm = norm(a + rotAxis(cross(a, v), b.phi / b.n).dir(a)); }
                s1 = l - (cl > 0 ? st + cl : sq); t1 = l - st - cl; n1 = cl > 0 ? a : nm; if (cl > 0) { tail.push_back(cone(l - st - cl, l - st, r, b.R, jb)); if (!b.flat) { PipeSec z = cone(l - st, l - sq, b.R, b.R, jb); z.n1 = nm; tail.push_back(z); } }
                if (!b.flat) { V3 at = k.o + a * (l - sq), w = cross(a, v), d0 = a; const double g = b.phi / b.n, step = 2 * b.B * tan(g / 2); for (int m = 1; m < b.n; m++) { Mat R = rotAxis(w, g * m); V3 d = R.dir(a), d2 = rotAxis(w, g * (m + 1)).dir(a); PipeSec z; z.o = at; z.a = d; z.e1 = R.dir(e1); z.s0 = 0; z.s1 = step; z.r0 = z.r1 = b.R; z.w0 = z.w1 = pipeInner(p, b.R); z.n0 = -norm(d0 + d); z.n1 = norm(d + d2); z.joint = jb; tail.push_back(z); at = at + d * step; d0 = d; } }
            }
            {   // the straight part, with rings and closed ends
                const bool ca = first && !q.hub[ja] && p.o.hollow && p.o.closed, cb = last && !q.hub[jb] && p.o.hollow && p.o.closed, ring = h > 0 && t1 - t0 >= 3 * cw; const double tw = std::min(std::max(.5, p.o.wall), (t1 - t0) / 3), in = pipeInner(p, r); std::vector<double> x = { s0, s1 }; if (ring) for (double v : { t0, t0 + cw, t1 - cw, t1 }) x.push_back(v); if (ca) x.push_back(t0 + tw); if (cb) x.push_back(t1 - tw); std::sort(x.begin(), x.end()); std::vector<double> y; for (double v : x) if (y.empty() || v - y.back() > .02) y.push_back(v); y.back() = s1;
                for (size_t m = 0; m + 1 < y.size(); m++) { PipeSec z = k; const double at = (y[m] + y[m + 1]) / 2; z.s0 = y[m]; z.s1 = y[m + 1]; z.r0 = z.r1 = ring && at > t0 && at < t1 && ((at < t0 + cw && !p.seam[ja]) || (at > t1 - cw && !p.seam[jb])) ? r + h : r; z.w0 = z.w1 = (ca && at < t0 + tw) || (cb && at > t1 - tw) ? 0 : in; z.n0 = m ? -a : n0; z.n1 = m + 2 < y.size() ? a : n1; z.seg = s; add(z); }
            }
            for (auto& z : tail) add(z);
        }
        if (L.empty()) continue; double v = 0; for (auto& z : L) { z.v = v; v += z.s1 - z.s0; } auto side = [&](double r, double w, double r2, double w2) { return r > r2 + .001 ? (int)PP_OUT : w + .001 < w2 ? (int)PP_IN : (int)PP_HID; };
        for (size_t i = 0; i < L.size(); i++) { PipeSec& z = L[i]; if (i + 1 < L.size() || c.closed) { PipeSec& w = L[(i + 1) % L.size()]; z.p1 = side(z.r1, z.w1, w.r0, w.w0); w.p0 = side(w.r0, w.w0, z.r1, z.w1); } }
        if (!c.closed) { auto tip = [&](int j, int s, double r, double w) { return q.hub[j] ? side(r, w, p.s[s].r, pipeInner(p, p.s[s].r)) : (int)PP_END; }; L[0].p0 = tip(c.j[0], c.s[0], L[0].r0, L[0].w0); L.back().p1 = tip(c.j.back(), c.s.back(), L.back().r1, L.back().w1); } for (auto& z : L) pipeSection(p, z, all);
    }
    all.insert(all.end(), fit.begin(), fit.end()); for (auto& k : all) { PipeBit& b = k.second; if (b.joint >= nj0) { b.seg = from[b.joint - nj0]; b.joint = -1; } else if (b.seg >= ns0) b.seg = from[b.seg - ns0]; out.push_back(k.first); bits.push_back(k.second); }
}

// ---- changing them ----
static int pipeFind(const Pipe& p, V3 at) { for (size_t i = 0; i < p.j.size(); i++) if (len(p.j[i] - at) < .5) return (int)i; return -1; }
static int pipeAdd(Pipe& p, V3 at) { int k = pipeFind(p, at); if (k < 0) { k = (int)p.j.size(); p.j.push_back(at); } p.dirty = true; return k; }
static bool pipeLinked(const Pipe& p, int a, int b) { for (auto& s : p.s) if ((s.a == a && s.b == b) || (s.a == b && s.b == a)) return true; return false; }
static bool pipeLink(Pipe& p, int a, int b, double r) { if (a == b || pipeLinked(p, a, b) || len(p.j[a] - p.j[b]) < 1) return false; PipeSeg s; s.a = a; s.b = b; s.r = std::max(1., r); p.s.push_back(s); p.dirty = true; return true; }
static bool pipeRoute(Pipe& p, int a, int b, double r, bool square) {   // square: only along the axes, the longest way first and up or down last
    if (!square) return pipeLink(p, a, b, r); V3 at = p.j[a], d = p.j[b] - at; int o[3] = { 0, 1, 2 }; if (fabs(d.y) > fabs(d.x)) std::swap(o[0], o[1]); bool any = false; int c = a; for (int i = 0; i < 3; i++) { if (fabs(d[o[i]]) < .5) continue; at[o[i]] = p.j[b][o[i]]; int k = len(at - p.j[b]) < .5 ? b : pipeAdd(p, at); any |= pipeLink(p, c, k, r); c = k; } if (c != b) any |= pipeLink(p, c, b, r); return any;
}
static int pipeSplit(Pipe& p, int s, V3 at) { V3 a = p.j[p.s[s].a], b = p.j[p.s[s].b]; if (len(at - a) < 1) return p.s[s].a; if (len(at - b) < 1) return p.s[s].b; int k = (int)p.j.size(); p.j.push_back(at); PipeSeg n = p.s[s]; n.a = k; p.s[s].b = k; p.s.push_back(n); p.dirty = true; return k; }
static void pipeTidy(Pipe& p) {   // drops joints nothing is connected to, segments without length and doubles
    std::vector<PipeSeg> s; for (auto& q : p.s) { bool dup = q.a == q.b; for (auto& w : s) dup |= (w.a == q.a && w.b == q.b) || (w.a == q.b && w.b == q.a); if (!dup) s.push_back(q); } p.s = s; std::vector<int> to(p.j.size(), -1); for (auto& q : p.s) to[q.a] = to[q.b] = 0; std::vector<V3> j; for (size_t i = 0; i < p.j.size(); i++) if (to[i] == 0) { to[i] = (int)j.size(); j.push_back(p.j[i]); } p.j = j; for (auto& q : p.s) { q.a = to[q.a]; q.b = to[q.b]; } p.dirty = true;
}
static void pipeWeld(Pipe& p) { for (size_t i = 0; i < p.j.size(); i++) for (size_t k = i + 1; k < p.j.size(); k++) if (len(p.j[i] - p.j[k]) < .5) for (auto& s : p.s) { if (s.a == (int)k) s.a = (int)i; if (s.b == (int)k) s.b = (int)i; } pipeTidy(p); }
static void pipeDropSeg(Pipe& p, int s) { p.s.erase(p.s.begin() + s); pipeTidy(p); }
static void pipeDropJoint(Pipe& p, int j) { std::vector<PipeSeg> k; std::vector<PipeSeg> m; for (auto& s : p.s) (s.a == j || s.b == j ? m : k).push_back(s); p.s = k; if (m.size() == 2) pipeLink(p, m[0].a == j ? m[0].b : m[0].a, m[1].a == j ? m[1].b : m[1].a, std::max(m[0].r, m[1].r)); pipeTidy(p); }   // in the middle of a pipe: goes on straight
static int pipeDegree(const Pipe& p, int j) { int n = 0; for (auto& s : p.s) n += s.a == j || s.b == j; return n; }
static double pipeBig(const Pipe& p, int j) { double r = 0; for (auto& s : p.s) if (s.a == j || s.b == j) r = std::max(r, s.r); return r > 0 ? r : 8; }
static void pipeMove(Pipe& p, const Mat& m) { for (V3& v : p.j) v = m.pt(v); double k = cbrt(fabs(det(m))); if (fabs(k - 1) > 1e-6) for (auto& s : p.s) s.r *= k; p.dirty = true; }
static void pipeTextures(Pipe& p, int mat, double scale) { for (auto& t : p.t) { t = PipeTex(); t.mat = mat; t.su = t.sv = 1 / scale; } }
static void pipeSane(PipeOpt& o) { auto in = [](double v, double a, double b, double d) { return v >= a && v <= b ? v : d; }; o.sides = std::max(3, std::min(32, o.sides)); o.wall = in(o.wall, .5, 4096, 4); o.bend = in(o.bend, 1, 64, 2); o.cuts = std::max(1, std::min(16, o.cuts)); o.collar = in(o.collar, 0, 256, 0); o.arcs = o.arcs >= 6 ? 8 : 4; }

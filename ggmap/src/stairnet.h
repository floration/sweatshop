// stairnet.h - designed stairs: landings (nodes) and the flights between them, seen from above. Included by stairs.h
#pragma once

static const int NETMAX = 64;
static V3 netDir(const Stair& s, int a, int b) { V3 d(s.net[b].x - s.net[a].x, s.net[b].y - s.net[a].y, 0); double l = len(d); if (l < 1e-6) return V3(1, 0, 0); d = d * (1 / l); if (fabs(d.x) < 1e-7) d = V3(0, d.y > 0 ? 1 : -1, 0); if (fabs(d.y) < 1e-7) d = V3(d.x > 0 ? 1 : -1, 0, 0); return d; }
static double netDist(const Stair& s, int a, int b) { return hypot(s.net[b].x - s.net[a].x, s.net[b].y - s.net[a].y); }
static std::vector<int> netAt(const Stair& s, int i) { std::vector<int> r; if (i > 0) r.push_back(i); for (size_t k = 1; k < s.net.size(); k++) if (s.net[k].from == i) r.push_back((int)k); return r; }   // flights that touch a node. A flight has the number of the node it leads to
static int netOther(const Stair& s, int f, int i) { return f == i ? s.net[i].from : f; }
static std::vector<char> netAfter(const Stair& s, int i) { std::vector<char> r(s.net.size(), 0); r[i] = 1; for (size_t k = i + 1; k < s.net.size(); k++) if (r[s.net[k].from]) r[k] = 1; return r; }   // parents always come before their children

// How far from the node its flights end: just far enough that none of them run into each other
static double netReach(const Stair& s, int i, bool* bad = nullptr) {
    auto a = netAt(s, i); double t = std::max(0., s.net[i].land / 2); const double lim = cos(15 * DPI / 180);
    for (size_t k = 0; k < a.size(); k++) for (size_t j = k + 1; j < a.size(); j++) { V3 d = netDir(s, i, netOther(s, a[k], i)), e = netDir(s, i, netOther(s, a[j], i)); double c = dot(d, e), sn = fabs(cross(d, e).z); if (c > lim) { if (bad) *bad = true; c = lim; sn = sin(15 * DPI / 180); } t = std::max(t, sn * std::max(s.net[a[k]].w, s.net[a[j]].w) / 2 / (1 - c)); }
    return t < 1e-6 ? 0 : cleanD(t);
}
static double netRun(const Stair& s, int i) { return netDist(s, s.net[i].from, i) - netReach(s, i) - netReach(s, s.net[i].from); }
static std::vector<double> netRuns(const Stair& s) { std::vector<double> r(s.net.size(), 0); for (size_t i = 1; i < r.size(); i++) r[i] = netRun(s, (int)i); return r; }

// The landing: every flight ends on one of its edges, outer corners are squared off
static void netLandPoly(const Stair& s, int i, NetLand& q) {
    auto at = netAt(s, i); q.t = netReach(s, i, &q.bad); q.p.clear(); q.e.clear(); if (q.t <= 1e-6 || at.empty()) return; V3 c(s.net[i].x, s.net[i].y, 0); struct E { int f; V3 d, a, b; double w; }; std::vector<E> es;
    for (int f : at) { E e; e.f = f; e.d = netDir(s, i, netOther(s, f, i)); e.w = s.net[f].w; V3 pr(-e.d.y, e.d.x, 0); e.a = c + e.d * q.t - pr * (e.w / 2); e.b = c + e.d * q.t + pr * (e.w / 2); es.push_back(e); } auto put = [&](V3 v, int code) { q.p.push_back(v); q.e.push_back(code); };
    if (es.size() == 1) { E& e = es[0]; V3 k = e.d * (2 * q.t); put(e.a, e.f); put(e.b, -1); put(e.b - k, -2); put(e.a - k, -1); return; }   // -1: a side, -2: where people get off
    std::sort(es.begin(), es.end(), [](const E& a, const E& b) { return atan2(a.d.y, a.d.x) < atan2(b.d.y, b.d.x); });
    for (size_t k = 0; k < es.size(); k++) {
        const E &a = es[k], &b = es[(k + 1) % es.size()]; put(a.a, a.f); if (len(a.b - b.a) < 1e-3) continue; put(a.b, -1); double den = cross(a.d, b.d).z, g = atan2(den, dot(a.d, b.d)); if (g <= 0) g += 2 * DPI; if (g < DPI + 1e-4 || fabs(den) < 1e-9) continue;
        V3 m = b.a - a.b; double u = -cross(m, b.d).z / den, v = cross(a.d, m).z / den, la = std::max(a.w, q.t + a.w / 2) + 1e-3, lb = std::max(b.w, q.t + b.w / 2) + 1e-3; if (u < 1e-6 || v < 1e-6) continue; if (u <= la && v <= lb) put(a.b - a.d * u, -1); else { put(a.b - a.d * std::min(u, la), -1); put(b.a - b.d * std::min(v, lb), -1); }
    }
}
static double netDepth(const Stair& s, const StairPlan& p) { return p.tri || s.o.under == SU_OPEN ? s.o.thick : p.r + s.o.thick; }   // of what has nothing under it
static void netPlan(const Stair& s, StairPlan& p) {
    const StairOpt& o = s.o; const int n = (int)s.net.size(); p.fl.assign(n, NetFlight()); p.la.assign(n, NetLand()); double wmin = 1e9; for (int i = 1; i < n; i++) wmin = std::min(wmin, s.net[i].w); p.bw = std::min(std::max(0., o.border), wmin * .45); for (int i = 0; i < n; i++) netLandPoly(s, i, p.la[i]); bool first = true;
    for (int i = 1; i < n; i++) {
        NetFlight& f = p.fl[i]; int a = s.net[i].from; bool up = s.net[i].z >= s.net[a].z; f.lo = up ? a : i; f.hi = up ? i : a; f.W = s.net[i].w; f.z = s.net[f.lo].z; f.H = cleanD(s.net[f.hi].z - f.z); f.L = cleanD(netDist(s, a, i) - p.la[a].t - p.la[i].t); V3 d = netDir(s, f.lo, f.hi), pr(-d.y, d.x, 0), c = V3(s.net[f.lo].x, s.net[f.lo].y, 0) + d * p.la[f.lo].t;
        f.q[0] = c - pr * (f.W / 2); f.q[1] = f.q[0] + d * f.L; f.q[2] = f.q[1] + pr * f.W; f.q[3] = f.q[0] + pr * f.W; f.R = s.R * d.x + s.S * d.y; f.S = s.R * pr.x + s.S * pr.y; f.O = s.O + s.R * f.q[0].x + s.S * f.q[0].y + s.U * f.z;
        f.flat = f.H < 1e-6; f.touch = f.flat && fabs(f.L) < .01; f.ok = f.flat ? f.L > .01 : f.L >= 1; f.bad = !f.ok && !f.touch; if (f.flat) { f.N = 0; f.T = 1; f.t = std::max(1., f.L); continue; }
        const double rise = std::max(1., o.rise); f.N = o.lock ? (int)floor(f.H / rise + .5) : o.byHeight ? (int)std::min(1e6, ceil(f.H / rise - 1e-6)) : o.count; f.N = std::max(1, std::min(256, f.N)); if (o.whole && o.byHeight && !o.lock && wholeD(f.H) && !wholeD(f.H / f.N)) for (int k = f.N + 1; k <= std::min(256, f.N + std::max(2, f.N / 2)); k++) if (wholeD(f.H / k)) { f.N = k; break; }
        f.T = o.topTread ? f.N : std::max(1, f.N - 1); f.r = f.H / f.N; f.t = std::max(.01, f.L) / f.T; if (o.whole && !o.lock && wholeD(f.L) && !wholeD(f.t)) { double w = floor(f.L / f.T + 1e-6), re = f.L - w * f.T; if (w >= 1 && re < w) { f.t = w; f.rem = re; } } if (first && f.ok) { first = false; p.N = f.N; p.T = f.T; p.r = p.first = f.r; p.t = f.t; }
    }
    if (first) { p.r = p.first = std::max(1., o.rise); p.t = std::max(1., o.deep); }
    p.level = n > 1; for (auto& k : s.net) p.level &= fabs(k.z - s.net[0].z) < 1e-6;   // nothing goes up at all: a walkway, as thick as set, with its top where the stairs start
    // what lies above something else keeps the space below it free
    struct El { std::vector<V3> q; V3 o, d; double z, k; int node; bool land; V3 a, b; }; std::vector<El> es; for (int i = 0; i < n; i++) {
        if (i && p.fl[i].ok) { NetFlight& f = p.fl[i]; El e; e.q = { f.q[0], f.q[1], f.q[2], f.q[3] }; e.o = f.q[0]; e.d = norm(f.q[1] - f.q[0]); e.z = f.z; e.k = f.H / f.L; e.node = i; e.land = false; es.push_back(e); }
        if (p.la[i].p.size() > 2) { El e; e.q = p.la[i].p; e.o = e.q[0]; e.z = s.net[i].z; e.k = 0; e.node = i; e.land = true; es.push_back(e); }
        if (s.net[i].fill == 2 || p.level) p.fl[i].hang = p.la[i].hang = true;
    }
    for (El& e : es) { e.a = V3(1e30, 1e30, 0); e.b = -e.a; for (V3 v : e.q) { e.a = vmin(e.a, v); e.b = vmax(e.b, v); } } const double dep = netDepth(s, p);
    for (size_t i = 0; i < es.size(); i++) for (size_t j = i + 1; j < es.size(); j++) {
        El &a = es[i], &b = es[j]; if (a.a.x > b.b.x - .01 || b.a.x > a.b.x - .01 || a.a.y > b.b.y - .01 || b.a.y > a.b.y - .01) continue; std::vector<V3> w = a.q; for (size_t k = 0; k < b.q.size() && w.size() > 2; k++) { V3 e = norm(b.q[(k + 1) % b.q.size()] - b.q[k]); Plane c; c.n = V3(e.y, -e.x, 0); c.d = dot(c.n, b.q[k]); clipWinding(w, c, 1e-6); } if (w.size() < 3 || fabs(newell(w).z) < .02) continue;
        auto h = [](const El& e, V3 v) { return e.z + dot(v - e.o, e.d) * e.k; }; V3 c = centerOf(w); El &hi = h(a, c) >= h(b, c) ? a : b, &lo = &hi == &a ? b : a; double room = 1e9; for (V3 v : w) room = std::min(room, h(hi, v) - dep - h(lo, v) - (lo.k > 0 ? p.r : 0) - (p.bw > 0 ? std::max(0., s.o.rail) : 0));
        bool full = s.net[hi.node].fill == 1; double& r = hi.land ? p.la[hi.node].room : p.fl[hi.node].room; r = std::min(r, room); if (full || room < -1e-6) (hi.land ? p.la[hi.node].cross : p.fl[hi.node].cross) = true; if (!full) (hi.land ? p.la[hi.node].hang : p.fl[hi.node].hang) = true;
    }
}

// ---- textures ----
static int netEdge(const Stair& s, int i, V3 nw) { for (int f : netAt(s, i)) { V3 d = netDir(s, i, netOther(s, f, i)); if (dot(s.R * d.x + s.S * d.y, nw) > 1 - 1e-7) return f; } return -1; }
static bool netFull(const Stair& s, const StairPlan& p, bool hang) { return (p.tri || s.o.under == SU_SOLID) && !hang; }   // reaches the ground
static V3 netNl(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {
    double z = dot(nw, s.U); if (k.kind == 3 || (k.kind == 2 && k.side > 1)) { if (fabs(z) > .9) return V3(0, 0, z > 0 ? 1 : -1); return k.kind == 3 && netEdge(s, k.flight, nw) >= 0 ? V3(-1, 0, 0) : V3(.7, .7, 0); } const NetFlight& f = p.fl[k.flight]; return V3(dot(nw, f.R), dot(nw, f.S), z);
}
static bool netHid(const Stair& s, const StairPlan& p, int f, int node) {   // something solid stands against that end of the flight
    if (!p.la[node].p.empty()) return netFull(s, p, p.la[node].hang); auto a = netAt(s, node); if (a.size() != 2) return false; int o = a[0] == f ? a[1] : a[0]; const NetFlight& g = p.fl[o]; return g.ok && netFull(s, p, g.hang) && g.W >= p.fl[f].W - 1e-6 && !(g.hi == node && g.T < g.N);
}
static int netPartOf(const Stair& s, const StairPlan& p, StairPiece k, V3 nw) {
    if (k.kind == 2) return SP_WALL; const int under = p.tri ? SP_SIDE : SP_BACK; V3 n = netNl(s, p, k, nw);
    if (k.kind == 3) {
        const NetLand& q = p.la[k.flight]; bool full = netFull(s, p, q.hang); if (n.z > .5) return SP_TREAD; if (n.z < -.5) return full ? SP_BACK : under; int f = netEdge(s, k.flight, nw);
        if (f >= 0) { const NetFlight& g = p.fl[f]; if (g.ok && !g.flat && g.hi == k.flight && g.T < g.N) return SP_RISER; bool wide = false; for (size_t j = 0; j < q.p.size(); j++) if (q.e[j] == f) { V3 a = q.p[j], d = netDir(s, k.flight, netOther(s, f, k.flight)); for (size_t i = 0; i < q.p.size(); i++) if (q.e[i] != f) wide |= fabs(dot(q.p[i] - a, d)) < .01 && fabs(dot(q.p[(i + 1) % q.p.size()] - a, d)) < .01; } if (full && wide) return p.bw > 0 ? SP_WALL : p.tri ? SP_FSIDE : SP_SIDE; /* sticks out next to the flight */ return full && (g.touch ? !p.la[netOther(s, f, k.flight)].p.empty() && netFull(s, p, p.la[netOther(s, f, k.flight)].hang) : g.ok && netFull(s, p, g.hang)) ? SP_HIDDEN : under; }
        auto a = netAt(s, k.flight); if (a.size() == 1) { V3 d = netDir(s, k.flight, netOther(s, a[0], k.flight)); if (dot(s.R * d.x + s.S * d.y, nw) < -1 + 1e-7) return full ? SP_BACK : under; } return p.bw > 0 ? SP_WALL : full && p.tri ? SP_FSIDE : SP_SIDE;
    }
    const NetFlight& f = p.fl[k.flight]; const bool full = netFull(s, p, f.hang); if (fabs(n.y) > .99) return k.kind == 1 && full && p.tri ? SP_FSIDE : SP_SIDE; if (n.z > .5 && fabs(n.x) < 1e-6) return SP_TREAD;
    if (k.kind == 1) { if (n.z > 1e-9) return SP_HIDDEN; if (n.z < -1e-9) return full ? SP_BACK : under; return !full ? under : netHid(s, p, k.flight, n.x < 0 ? f.lo : f.hi) ? SP_HIDDEN : SP_BACK; }
    if (n.x < -.99) return SP_RISER; if (p.tri) return SP_HIDDEN; return full && n.x > .99 && (k.step < f.T - 1 || netHid(s, p, k.flight, f.hi)) ? SP_HIDDEN : SP_BACK;
}
static Mat netFrame(const Stair& s, const StairPlan& p, int part, StairPiece k) {
    int j = k.flight > 0 ? k.flight : 1; double x = 0, z = 0, st = k.step; bool nose = part == SP_TREAD || part == SP_RISER, own = nose || (part == SP_SIDE && !s.sheet && k.kind == 0); if (k.kind == 3 && part == SP_RISER) { j = std::max(1, k.step); st = p.fl[j].T; } else if (k.kind == 3) { auto a = netAt(s, k.flight); if (!a.empty()) j = a[0]; st = 0; }
    const NetFlight& f = p.fl[j]; if (k.kind == 3 && part == SP_TREAD) { x = f.hi == k.flight ? f.L : 0; z = s.net[k.flight].z - f.z; } else if (own) { x = f.t * st; z = f.r * (st + 1); if (f.flat) x = z = 0; } else z = -f.z; Mat m; m.x = f.R; m.y = f.S; m.z = s.U; m.t = f.O + f.R * x + s.U * z; if (own) m.t = m.t + f.S * p.bw; return m;
}

// ---- the brushes ----
static void netPieces(const Stair& s, const StairPlan& p, const std::function<void(Brush&, StairPiece)>& keep) {
    const double rail = std::max(0., s.o.rail), bw = p.bw; const bool fills = p.tri || s.o.under == SU_SOLID;
    for (size_t i = 1; i < s.net.size(); i++) {
        const NetFlight& f = p.fl[i]; if (!f.ok) continue; const double lo = -f.z, h = f.r * f.T, x = f.t * f.T, dep = netDepth(s, p); const bool full = netFull(s, p, f.hang); V3 b0 = f.O + f.S * bw, w = f.S * (f.W - 2 * bw); Plane ground; ground.n = -s.U; ground.d = -dot(s.U, f.O + s.U * lo);
        auto add = [&](std::vector<V3> o, V3 from, V3 dir, StairPiece k) { for (V3& v : o) v = from + f.R * v.x + s.U * v.z; if (!p.level) clipWinding(o, ground, 1e-6); Brush q; if (o.size() > 2 && prismBrush(o, dir, FaceTex(), 1, q)) keep(q, k); }; auto P = [](double a, double b) { return V3(a, 0, b); };
        if (f.flat) add({ P(0, full ? lo : -dep), P(f.L, full ? lo : -dep), P(f.L, 0), P(0, 0) }, b0, w, { 1, 0, 0, (int)i });
        else {
            for (int k = 0; k < f.T; k++) { double x0 = f.t * k, x1 = k == f.T - 1 && !p.tri ? f.L : f.t * (k + 1), top = f.r * (k + 1); if (p.tri) { add({ P(x0, top - f.r), P(x1, top), P(x0, top) }, b0, w, { 0, k, 0, (int)i }); continue; } double bot = full ? lo : s.o.under == SU_OPEN ? top - s.o.thick : top - f.r - s.o.thick; add({ P(x0, bot), P(x1, bot), P(x1, top), P(x0, top) }, b0, w, { 0, k, 0, (int)i }); }
            if (p.tri) { std::vector<V3> o; if (full) { o = { P(0, lo), P(f.L, lo), P(f.L, h) }; if (f.rem > 1e-6) o.push_back(P(x, h)); if (lo < -1e-6) o.push_back(P(0, 0)); } else { o = { P(0, -dep), P(f.L, h - dep), P(f.L, h) }; if (f.rem > 1e-6) o.push_back(P(x, h)); o.push_back(P(0, 0)); } add(o, b0, w, { 1, f.T - 1, 0, (int)i }); }
        }
        if (bw > 0) for (int k = 0; k < 2; k++) { V3 a = f.O + (k ? f.S * (f.W - bw) : V3()); std::vector<V3> o; if (f.hang) o = { P(0, -dep), P(f.L, h - dep) }; else o = { P(0, lo), P(f.L, lo) }; o.push_back(P(f.L, h + rail)); if (f.rem > 1e-6) o.push_back(P(x, h + rail)); if (f.hang ? rail + dep > 1e-6 : rail - lo > 1e-6) o.push_back(P(0, rail)); add(o, a, f.S * bw, { 2, k, k, (int)i }); }
    }
    for (size_t i = 0; i < s.net.size(); i++) {
        const NetLand& q = p.la[i]; const size_t n = q.p.size(); if (n < 3) continue; const double z = s.net[i].z; const bool full = netFull(s, p, q.hang); double bot = full ? 0 : std::max(p.level ? -1e9 : 0., z - netDepth(s, p));
        std::vector<Brush> walls; auto prism = [&](std::vector<V3> o, double z0, double z1, StairPiece k) { std::vector<V3> c; for (V3 v : o) if (c.empty() || len(v - c.back()) > 1e-3) c.push_back(v); while (c.size() > 1 && len(c[0] - c.back()) < 1e-3) c.pop_back(); for (size_t a = 0; a < c.size() && c.size() > 3 && !polyConvex(c, V3(0, 0, 1)); ) { V3 u = c[(a + c.size() - 1) % c.size()], w = c[(a + 1) % c.size()] - u; double d = cross(w, c[a] - u).z / std::max(1e-9, len(w)); if (d > -1e-4 && d < .02) { c.erase(c.begin() + a); a = 0; } else a++; } /* a corner on a straight side that rounding pushed inwards */ if (c.size() < 3 || z1 - z0 < 1e-6 || newell(c).z < 1e-3 || !polyConvex(c, V3(0, 0, 1))) return; for (V3& v : c) v = s.O + s.R * v.x + s.S * v.y + s.U * z0; Brush b; if (prismBrush(c, s.U * (z1 - z0), FaceTex(), 1, b)) { std::vector<Brush> parts = { b }; if (k.kind == 2) { for (auto& d : walls) { std::vector<Brush> r; for (auto& a : parts) subtractBrush(a, d, r); parts.swap(r); } walls.push_back(b); } for (auto& a : parts) keep(a, k); } };   // walls that would run into each other in a tight corner
        prism(q.p, bot, z, { 3, 0, 0, (int)i }); if (bw <= 0) continue; auto dir = [&](size_t k) { return norm(q.p[(k + 1) % n] - q.p[k % n]); }; auto in = [](V3 e) { return V3(-e.y, e.x, 0); };
        auto wall = [&](const std::vector<V3>& o, int side) { StairPiece k{ 2, 0, 2 + side, (int)i }; prism(o, z, z + rail, k); if (!fills && !q.hang) prism(o, 0, bot, k); };
        for (size_t k = 0; k < n; k++) {
            size_t pv = (k + n - 1) % n, nx = (k + 1) % n; V3 A = q.p[k], B = q.p[nx], e = dir(k), m = in(e);
            if (q.e[k] == -1) {   // a wall along the open side, joined to its neighbors
                std::vector<V3> o = { A, B }; V3 en = dir(nx); double c = -dot(e, en); if (q.e[nx] == -1) o.push_back(B + (m + in(en)) * (bw / (1 + dot(m, in(en))))); else if (c <= 1e-6) { o.push_back(B + en * bw); o.push_back(B + m * bw); } else o.push_back(B + en * (bw / sqrt(std::max(1e-6, 1 - c * c))));
                V3 ep = dir(pv); c = -dot(ep, e); if (q.e[pv] == -1) o.push_back(A + (m + in(ep)) * (bw / (1 + dot(m, in(ep))))); else if (c <= 1e-6) { o.push_back(A + m * bw); o.push_back(A - ep * bw); } else o.push_back(A - ep * (bw / sqrt(std::max(1e-6, 1 - c * c)))); wall(o, (int)k);
            }
            if (q.e[k] >= 0 && q.e[pv] >= 0) { V3 b = -dir(pv); double c = dot(e, b); std::vector<V3> o = { A, A + e * bw }; if (c > -.51) o.push_back(A + (e + b) * (bw / (1 + c))); o.push_back(A + b * bw); wall(o, (int)k); }   // a post where two flights meet
        }
    }
}

// ---- changing them ----
static void netBox(Stair& s) {   // the box around all of it, starting at zero
    StairPlan p = stairPlan(s); V3 a(1e30, 1e30, 1e30), b = -a; auto put = [&](V3 v, double z) { v.z = z; a = vmin(a, v); b = vmax(b, v); }; for (size_t i = 0; i < s.net.size(); i++) { put(V3(s.net[i].x, s.net[i].y, 0), s.net[i].z); for (V3 v : p.la[i].p) put(v, s.net[i].z); if (i && p.fl[i].ok) for (V3 v : p.fl[i].q) put(v, s.net[i].z); }
    a = V3(cleanD(a.x), cleanD(a.y), cleanD(a.z)); for (auto& n : s.net) { n.x = cleanD(n.x - a.x); n.y = cleanD(n.y - a.y); n.z = cleanD(n.z - a.z); } s.O = s.O + s.R * a.x + s.S * a.y + s.U * a.z; s.L = std::max(1., cleanD(b.x - a.x)); s.W = std::max(1., cleanD(b.y - a.y)); s.H = std::max(1., cleanD(b.z - a.z)); s.dirty = true;
}
static void netLay(Stair& s, const std::vector<double>& runs) {   // same directions, but these lengths
    std::vector<V3> d(s.net.size()); std::vector<double> t(s.net.size()); for (size_t i = 0; i < d.size(); i++) { if (i) d[i] = netDir(s, s.net[i].from, (int)i); t[i] = netReach(s, (int)i); } for (size_t i = 1; i < d.size(); i++) { StairNode &n = s.net[i], &a = s.net[n.from]; double l = std::max(.01, runs[i] + t[i] + t[n.from]); n.x = cleanD(a.x + d[i].x * l); n.y = cleanD(a.y + d[i].y * l); }
}
static void netFit(Stair& s, bool byRise) {   // one slope for all: only whole steps of the same size
    auto runs = netRuns(s); std::vector<double> z; for (auto& n : s.net) z.push_back(n.z); const double r = std::max(1., s.o.rise), t = std::max(1., s.o.deep); const int less = s.o.topTread ? 0 : 1;
    for (size_t i = 1; i < s.net.size(); i++) { int a = s.net[i].from; double dz = z[i] - z[a]; if (fabs(dz) < r / 2) { s.net[i].z = s.net[a].z; continue; } int n = (int)std::max(1. + less, std::min(256., floor((byRise ? fabs(dz) / r : runs[i] / t + less) + .5))); runs[i] = (n - less) * t; s.net[i].z = cleanD(s.net[a].z + (dz > 0 ? n : -n) * r); } netLay(s, runs);
}
static void netDone(Stair& s, bool byRise = false) { if (s.o.lock) netFit(s, byRise); netBox(s); }
static void netSlope(Stair& s, bool on) { if (on && !s.o.lock) { StairPlan p = stairPlan(s); s.o.rise = p.r; s.o.deep = std::max(1., p.t); } s.o.lock = on; netDone(s, true); }
static double netHead(const Stair& s, int i) { V3 d = netDir(s, s.net[i].from, i); return atan2(d.y, d.x); }
static double netWrap(double a) { while (a > DPI + 1e-9) a -= 2 * DPI; while (a <= -DPI + 1e-9) a += 2 * DPI; return a; }
static double netBase(const Stair& s, int i) { if (i > 0) return netHead(s, i); auto a = netAt(s, 0); return a.empty() ? 0 : netHead(s, a[0]); }   // straight on, from a node
static double netTurn(const Stair& s, int i) { int a = s.net[i].from; return netWrap(netHead(s, i) - (a > 0 ? netHead(s, a) : 0)) * 180 / DPI; }   // to the left, seen from the flight before
static void netSpin(Stair& s, int i, double by, bool follow) { StairNode o = s.net[s.net[i].from]; auto k = netAfter(s, i); double c = cos(by), sn = sin(by); for (size_t j = i; j < s.net.size(); j++) if (follow ? k[j] : (int)j == i) { double x = s.net[j].x - o.x, y = s.net[j].y - o.y; s.net[j].x = o.x + x * c - y * sn; s.net[j].y = o.y + x * sn + y * c; } }
static void netSetTurn(Stair& s, int i, double deg, bool follow) { auto r = netRuns(s); netSpin(s, i, netWrap((deg - netTurn(s, i)) * DPI / 180), follow); if (follow) netLay(s, r); }
static void netShift(Stair& s, int i, double x, double y, double z, bool follow) { auto k = netAfter(s, i); for (size_t j = 0; j < s.net.size(); j++) if (follow ? k[j] : (int)j == i) { s.net[j].x += x; s.net[j].y += y; s.net[j].z += z; } }
static void netSetRun(Stair& s, int i, double run, bool follow) { V3 d = netDir(s, s.net[i].from, i) * (run - netRun(s, i)); netShift(s, i, d.x, d.y, 0, follow); }
static void netSetWidth(Stair& s, int i, double w) { auto r = netRuns(s); for (size_t j = 1; j < s.net.size(); j++) if (i <= 0 || (int)j == i) s.net[j].w = w; netLay(s, r); }   // 0: all of them
static std::vector<int> netKids(const Stair& s, int i) { std::vector<int> r; for (int f : netAt(s, i)) if (f != i) r.push_back(f); double b = netBase(s, i); std::sort(r.begin(), r.end(), [&](int p, int q) { return netWrap(netHead(s, p) - b) > netWrap(netHead(s, q) - b); }); return r; }   // left to right
static void netFan(Stair& s, int i, double deg) {   // spreads the flights that go on from a node evenly
    auto k = netKids(s, i); int n = (int)k.size(); if (n < 2) return; auto r = netRuns(s); double b = i ? netBase(s, i) : 0; if (!i) { for (int f : k) b += netWrap(netHead(s, f) - netHead(s, k[0])) / n; b += netHead(s, k[0]); } for (int j = 0; j < n; j++) { double a = b + (deg - 2 * deg * j / (n - 1)) * DPI / 180; netSpin(s, k[j], netWrap(a - netHead(s, k[j])), true); } netLay(s, r);
}
static double netFanOf(const Stair& s, int i) { auto k = netKids(s, i); double b = netBase(s, i); return k.size() < 2 ? 0 : (netWrap(netHead(s, k[0]) - b) - netWrap(netHead(s, k.back()) - b)) * 90 / DPI; }   // half of the whole spread
static int netAdd(Stair& s, int from, double head, double run, double dz, double w) {
    if ((int)s.net.size() >= NETMAX) return -1; auto r = netRuns(s); StairNode n; n.from = from; n.x = s.net[from].x + cos(head) * 64; n.y = s.net[from].y + sin(head) * 64; n.z = s.net[from].z + dz; n.w = w; s.net.push_back(n); r.push_back(run); netLay(s, r); return (int)s.net.size() - 1;
}
static bool netFree(const Stair& s, int i, double head) { for (int f : netAt(s, i)) { V3 d = netDir(s, i, netOther(s, f, i)); if (dot(d, V3(cos(head), sin(head), 0)) > cos(40 * DPI / 180)) return false; } return true; }
static void netLike(const Stair& s, int i, double& run, double& dz, double& w) {   // a new flight looks like the one before
    run = 128; dz = 64; w = 64; int j = i; if (!j) { auto a = netAt(s, 0); if (!a.empty()) j = a[0]; } if (j > 0) w = s.net[j].w; while (j > 0) { double h = s.net[j].z - s.net[s.net[j].from].z; if (fabs(h) > 1e-6) { run = std::max(8., netRun(s, j)); dz = h; return; } j = s.net[j].from; } for (size_t k = 1; k < s.net.size(); k++) { double h = s.net[k].z - s.net[s.net[k].from].z; if (fabs(h) > 1e-6) { run = std::max(8., netRun(s, (int)k)); dz = h; return; } }
}
static void netWay(Stair& s, int i, int dir, bool follow) {   // makes a flight go up (1), down (-1) or level (0). Same height, or as many steps as fit on its length
    const double a = s.net[s.net[i].from].z, old = s.net[i].z - a; double h = fabs(old); if (dir && h < 1e-6) { double run, dz, w; netLike(s, i, run, dz, w); h = s.o.lock ? std::max(1., floor(netRun(s, i) / std::max(1., s.o.deep) + .5) + (s.o.topTread ? 0 : 1)) * s.o.rise : fabs(dz); } netShift(s, i, 0, 0, dir * h - old, follow);
}
static void netWayAll(Stair& s, int dir) { std::vector<double> h; for (auto& n : s.net) h.push_back(n.from < 0 ? 0 : fabs(n.z - s.net[n.from].z)); for (size_t i = 1; i < h.size(); i++) s.net[i].z = s.net[s.net[i].from].z + dir * h[i]; }
static void netSplit(Stair& s, int i, int n, int dir = 0) {   // as many ways on as asked for, the ones that are there stay. dir: up or down, 0 like the flight before
    double run, dz, w; netLike(s, i, run, dz, w); if (dir) dz = dir * fabs(dz); double b = netBase(s, i); static const double A[3] = { DPI / 2, -DPI / 2, 0 }; for (int j = 0; j < 3 && (int)netKids(s, i).size() < n; j++) if (netFree(s, i, b + A[j])) netAdd(s, i, b + A[j], run, dz, w); if (i > 0 && (int)netKids(s, i).size() == n) netFan(s, i, 90);
}
static int netBack(Stair& s, int i, bool right, int dir = 0) {   // a landing twice as wide, and back beside the flight before
    double run, dz, w, b = netBase(s, i), a = right ? -DPI / 2 : DPI / 2; netLike(s, i, run, dz, w); if (dir) dz = dir * fabs(dz); int j = netAdd(s, i, b + a, 0, 0, w); return j < 0 ? -1 : netAdd(s, j, b + 2 * a, run, dz, w);
}
static bool netDrop(Stair& s, int i) {   // takes away a node and all that follows
    auto k = netAfter(s, i); int n = 0; for (char c : k) n += !c; if (i <= 0 || n < 2) return false; auto runs = netRuns(s); std::vector<int> to(k.size(), -1); std::vector<StairNode> r; std::vector<double> rr; for (size_t j = 0; j < k.size(); j++) if (!k[j]) { to[j] = (int)r.size(); r.push_back(s.net[j]); rr.push_back(runs[j]); if (j) r.back().from = to[s.net[j].from]; } s.net = r; netLay(s, rr); return true;
}
static void netScale(Stair& s, V3 f) { for (auto& n : s.net) { n.x = cleanD(n.x * f.x); n.y = cleanD(n.y * f.y); n.z = cleanD(n.z * f.z); } s.dirty = true; }
static bool netResize(Stair& s, int k, double d) {   // the box: stretches what is inside, the other end stays
    double lo = 1e30, hi = -1e30; const int a = k / 2; auto at = [&](StairNode& n) -> double& { return a == 0 ? n.x : a == 1 ? n.y : n.z; }; for (auto& n : s.net) { lo = std::min(lo, at(n)); hi = std::max(hi, at(n)); } double g = hi - lo + d; if (hi - lo < 1e-6 || g < 1) return false; V3 end = stairMid(s, k ^ 1); for (auto& n : s.net) { double v = lo + (at(n) - lo) * g / (hi - lo); at(n) = s.o.whole ? floor(v + .5) : cleanD(v); } netDone(s, a == 2); V3 ax = stairN(s, k); s.O = s.O + ax * dot(end - stairMid(s, k ^ 1), ax); return true;
}
static void netFrom(Stair& s) {   // the usual stairs as landings and flights
    if (!s.net.empty()) return; StairPlan p = stairPlan(s); auto node = [&](int from, double x, double y, double z, double w) { StairNode n; n.from = from; n.x = x; n.y = y; n.z = z; n.w = w; s.net.push_back(n); }; const double w = stairWide(s), e = stairEntry(s) + w / 2;
    if (s.o.curve) { bool l = s.o.curve == SC_LEFT; double x = std::max(s.L, w + 32) - w / 2, y = std::max(s.W, w + 32); node(-1, 0, e, 0, w); node(0, x, e, cleanD(p.r * (p.N / 2)), w); node(1, x, l ? e - w / 2 + y : e + w / 2 - y, s.H, w); }
    else { node(-1, 0, e, 0, w); int l = s.o.ell; node(0, l ? s.L + w / 2 : s.L, e, s.H, w); if (l) node(1, s.L + w / 2, l == 1 ? w + s.L : -s.L, 2 * s.H, w); } if (s.o.lock) { s.o.rise = p.r; s.o.deep = p.t; } s.o.curve = SC_STRAIGHT; s.o.ell = 0; netDone(s, true);
}
static const char* const NETN[] = { "One flight", "L turn", "Turn back", "Split in two", "Split in three", "Split in a Y", "Split and go on", "Square tower" }; static const int NETNN = 8;
static void netPreset(Stair& s, int kind) {   // starts over, from the same place and with the same first flight
    double run, dz, w; netLike(s, 0, run, dz, w); double b = netBase(s, 0); StairNode o = s.net[0]; o.land = 0; o.fill = 0; s.net = { o }; int a = netAdd(s, 0, b, run, dz, w); const double q = DPI / 2;
    if (kind == 1) netAdd(s, a, b + q, run, dz, w); if (kind == 2) netBack(s, a, false); if (kind == 3) netSplit(s, a, 2); if (kind == 4) netSplit(s, a, 3); if (kind == 5) { netSplit(s, a, 2); netFan(s, a, 45); }
    if (kind == 6) for (int k = -1; k < 2; k += 2) { int c = netAdd(s, a, b + q * k, w / 2, 0, w); netAdd(s, c, b, run, dz, w); } if (kind == 7) for (int k = 1; k < 7; k++) a = netAdd(s, a, b + q * k, run, dz, w); netDone(s, true);
}

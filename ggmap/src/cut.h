// cut.h - holes with clean pieces around them. The brush is first cut along a tight box around the hole, only the small block inside
// that box is then cut to the shape of the hole: a fan in every corner, and convex parts where the outline has a dent
#pragma once

struct CutShape { std::vector<Brush> parts; Poly out; V3 n; };   // parts: the convex solids to take away. out: their common outline seen along n, empty if it has to be found

static FaceTex cutTex(const CutShape& c, V3 m) {   // for a new surface that faces along m: what the cutter has on that side
    const Face* f = nullptr; double best = -9; for (auto& b : c.parts) for (auto& q : b.f) { double d = -dot(q.p.n, m); if (d > best) { best = d; f = &q; } } FaceTex t = f->t; if (best < .9999) keepTexOnPlane(t, m, f->p); return t;
}
static bool cutKeep(Brush& r, const CutShape& c, const Plane& p) { Brush k; if (!(splitBrush(r, p, cutTex(c, p.n), &k, nullptr) & 1)) return false; r = k; return true; }   // keeps the inside

// The outline of a single solid that is a prism: two parallel ends, everything else stands upright on them
static bool cutOutline(const Brush& c, const Brush& a, Poly& w, V3& n) {
    double best = -1; for (size_t i = 0; i < c.f.size(); i++) {
        V3 m = c.f[i].p.n; int ends = 0, sides = 0; for (auto& f : c.f) { double d = dot(f.p.n, m); if (d < -1 + 1e-7) ends++; else if (fabs(d) < 1e-6) sides++; } if (ends != 1 || sides + 2 != (int)c.f.size()) continue;
        double s = sides * .01; for (int k = 0; k < 3; k++) if (fabs(fabs(m[k]) - 1) < 1e-6) s += 2; for (auto& f : a.f) if (fabs(dot(f.p.n, m)) > 1 - 1e-6) { s += 1; break; } if (s > best) { best = s; n = m; w = winding(c, c.f[i]); }
    } return best >= 0;
}
static bool hasSide(const Brush& a, V3 u) { for (auto& f : a.f) if (fabs(dot(f.p.n, u)) > 1 - 1e-6) return true; return false; }
static void cutAxes(const Brush& a, V3 n, V3& u, V3& v) {   // the box follows the grid, or the brush when that is turned
    int k = -1; for (int i = 0; i < 3; i++) if (fabs(fabs(n[i]) - 1) < 1e-6) k = i; V3 wu; if (k >= 0) { wu[(k + 1) % 3] = 1; V3 wv; wv[(k + 2) % 3] = 1; if (hasSide(a, wu) || hasSide(a, wv)) { u = wu; v = cross(n, u); return; } }
    double best = 0; for (auto& f : a.f) if (fabs(dot(f.p.n, n)) < 1e-6) { double s = faceArea(a, f); if (s > best) { best = s; u = f.p.n; } } if (best <= 0) { if (k >= 0) u = wu; else { V3 t; faceAxes(n, u, t); } } v = cross(n, u);
}

struct P2 { double x, y; };
static double area2(const std::vector<P2>& p) { double s = 0; for (size_t i = 0; i < p.size(); i++) { P2 a = p[i], b = p[(i + 1) % p.size()]; s += a.x * b.y - a.y * b.x; } return s / 2; }
static double turn2(P2 a, P2 b, P2 c) { return (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x); }
static void tidy2(std::vector<P2>& p) {   // no doubles, no points in the middle of a straight side
    for (bool again = true; again && p.size() > 2;) { again = false; for (size_t i = 0; i < p.size(); i++) { size_t n = p.size(); P2 a = p[(i + n - 1) % n], b = p[i], c = p[(i + 1) % n]; double l = hypot(c.x - a.x, c.y - a.y); if (hypot(b.x - a.x, b.y - a.y) > 1e-3 && fabs(turn2(a, b, c)) > 1e-4 * std::max(1e-3, l)) continue; p.erase(p.begin() + i); again = true; break; } }
}
static void clip2(std::vector<P2>& p, bool y, double lim, double sg) { std::vector<P2> r; for (size_t i = 0; i < p.size(); i++) { P2 a = p[i], b = p[(i + 1) % p.size()]; double da = sg * ((y ? a.y : a.x) - lim), db = sg * ((y ? b.y : b.x) - lim); if (da <= 0) r.push_back(a); if ((da < 0 && db > 0) || (da > 0 && db < 0)) { double t = da / (da - db); r.push_back({ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t }); } } p = r; }
static bool cutPieces2(const std::vector<P2>& p, double x0, double y0, double x1, double y1, std::vector<std::vector<P2>>& out) {   // the box minus the outline, which touches all four sides of it
    const double w = x1 - x0, h = y1 - y0, all = 2 * (w + h), e = 1e-4; auto along = [&](P2 q) { return fabs(q.y - y0) < e && q.x < x1 - e ? q.x - x0 : fabs(q.x - x1) < e && q.y < y1 - e ? w + q.y - y0 : fabs(q.y - y1) < e && q.x > x0 + e ? w + h + x1 - q.x : fabs(q.x - x0) < e ? 2 * w + h + y1 - q.y : -1; };   // the way around the box to a point on its rim, -1 for the others
    const P2 C[4] = { { x1, y0 }, { x1, y1 }, { x0, y1 }, { x0, y0 } }; const double at[4] = { w, w + h, 2 * w + h, all }; const size_t n = p.size(); std::vector<size_t> rim; for (size_t i = 0; i < n; i++) if (along(p[i]) >= 0) rim.push_back(i); if (rim.size() < 2) return false;
    for (size_t k = 0; k < rim.size(); k++) {   // between two places where the outline touches the rim lies one open piece: along the rim, and back along the outline
        size_t a = rim[k], b = rim[(k + 1) % rim.size()]; double s = along(p[a]), t = along(p[b]); if (t < s) t += all; std::vector<P2> q = { p[a] }; for (int r = 0; r < 2; r++) for (int i = 0; i < 4; i++) { double c = at[i] + r * all; if (c > s + e && c < t - e) q.push_back(C[i]); } for (size_t i = b; i != a; i = (i + n - 1) % n) q.push_back(p[i]);
        tidy2(q); if (q.size() < 3 || fabs(area2(q)) < 1e-3) continue; if (area2(q) < 0) return false; Poly z; for (P2 v : q) z.push_back(V3(v.x, v.y, 0)); auto parts = convexParts(z); if (parts.empty()) return false; for (auto& c : parts) { std::vector<P2> r; for (V3 v : c) r.push_back({ v.x, v.y }); out.push_back(r); }
    } return true;
}

static bool boxOut(const Brush& a, const CutShape& c, const Plane* s, const int* order, std::vector<Brush>& out, Brush& in) {   // s: the six sides of the box
    in = a; for (int k = 0; k < 3; k++) for (int j = 0; j < 2; j++) { const Plane& p = s[order[k] * 2 + j]; Brush b, f; int r = splitBrush(in, p, cutTex(c, p.n * -1), &b, &f); if (r & 2) out.push_back(f); if (!(r & 1)) return false; in = b; } return true;
}
static int g_cutPlain = 0;   // how often the clean way did not work out and the simple one was used, for the self test
static bool cleanCut(const Brush& a, const CutShape& c, std::vector<Brush>& out) {
    CutShape s; double gone = 0; for (auto& b : c.parts) { Brush i; if (overlaps(a, b) && intersectBrush(a, b, i)) { s.parts.push_back(b); gone += volume(i); } } if (s.parts.empty()) { out.push_back(a); return false; }
    auto plain = [&] { g_cutPlain++; std::vector<Brush> r = { a }; for (auto& b : s.parts) { std::vector<Brush> n; for (auto& q : r) subtractBrush(q, b, n); r.swap(n); } out.insert(out.end(), r.begin(), r.end()); return true; };
    s.out = c.out; s.n = c.n; bool prism = s.out.size() > 2 || (c.parts.size() == 1 && cutOutline(c.parts[0], a, s.out, s.n)); if (!prism) s.n = V3(0, 0, 1);
    V3 u, v; cutAxes(a, s.n, u, v); std::vector<P2> p; if (prism) { for (V3 q : s.out) p.push_back({ cleanD(dot(q, u)), cleanD(dot(q, v)) }); if (area2(p) < 0) std::reverse(p.begin(), p.end()); tidy2(p); if (p.size() < 3) prism = false; }
    // the box: as big as the hole, but not bigger than the brush
    double lo[3], hi[3]; const V3 ax[3] = { u, v, s.n }; for (int k = 0; k < 3; k++) { double a0 = 1e30, a1 = -1e30; lo[k] = 1e30; hi[k] = -1e30; for (V3 q : a.v) { double d = dot(q, ax[k]); a0 = std::min(a0, d); a1 = std::max(a1, d); } for (auto& b : s.parts) for (V3 q : b.v) { double d = dot(q, ax[k]); lo[k] = std::min(lo[k], d); hi[k] = std::max(hi[k], d); } lo[k] = cleanD(std::max(lo[k], a0)); hi[k] = cleanD(std::min(hi[k], a1)); }
    if (prism) { bool convex = true; for (size_t i = 0; i < p.size(); i++) convex &= turn2(p[i], p[(i + 1) % p.size()], p[(i + 2) % p.size()]) > 0; if (convex) { for (int k = 0; k < 2; k++) { clip2(p, k != 0, hi[k], 1); clip2(p, k != 0, lo[k], -1); } tidy2(p); if (p.size() < 3) return plain(); } for (int k = 0; k < 2; k++) { lo[k] = 1e30; hi[k] = -1e30; for (P2 q : p) { double d = k ? q.y : q.x; lo[k] = std::min(lo[k], d); hi[k] = std::max(hi[k], d); } } }
    Plane side[6]; for (int k = 0; k < 3; k++) { side[k * 2].n = -ax[k]; side[k * 2].d = -lo[k]; side[k * 2 + 1].n = ax[k]; side[k * 2 + 1].d = hi[k]; }
    // of all the ways to take the box out, the one with the least surface: long simple pieces, and a small one behind a hole that does not go through
    static const int ORD[6][3] = { { 0, 1, 2 }, { 1, 0, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } }; std::vector<Brush> res; Brush in; double best = 1e300; for (auto& o : ORD) { std::vector<Brush> r; Brush i; if (!boxOut(a, s, side, o, r, i)) return plain(); double e = 0; for (auto& b : r) for (auto& f : b.f) e += faceArea(b, f); if (e < best * (1 - 1e-9)) { best = e; res = r; in = i; } }
    // the small block
    std::vector<std::vector<P2>> ps; if (prism && !cutPieces2(p, lo[0], lo[1], hi[0], hi[1], ps)) prism = false;
    if (prism) { for (auto& q : ps) { Brush r = in; bool ok = true; for (size_t i = 0; i < q.size() && ok; i++) { P2 g = q[i], h = q[(i + 1) % q.size()]; double x = h.y - g.y, y = g.x - h.x, l = hypot(x, y); if (l < 1e-6) continue; Plane e; e.n = u * (x / l) + v * (y / l); e.d = (x * (g.x + h.x) + y * (g.y + h.y)) / l / 2; ok = cutKeep(r, s, e); } if (ok && volume(r) > 1e-2) res.push_back(r); } }
    else { std::vector<Brush> r = { in }; for (auto& b : s.parts) { std::vector<Brush> n; for (auto& q : r) subtractBrush(q, b, n); r.swap(n); } res.insert(res.end(), r.begin(), r.end()); }
    double sum = gone; for (auto& b : res) sum += volume(b); const double full = volume(a); if (fabs(sum - full) > std::max(2., full * 1e-4)) return plain(); out.insert(out.end(), res.begin(), res.end()); return true;   // nothing may get lost
}

// geo.h - convex brushes in doubles: planes, windings, hulls, cutting, texture mappings that unfold around edges
#pragma once
#include "base.h"

struct V3 { double x = 0, y = 0, z = 0; V3() {} V3(double a, double b, double c) : x(a), y(b), z(c) {} double& operator[](int i) { return i == 0 ? x : i == 1 ? y : z; } double operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; } };
static inline V3 operator+(V3 a, V3 b) { return V3(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline V3 operator-(V3 a, V3 b) { return V3(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline V3 operator-(V3 a) { return V3(-a.x, -a.y, -a.z); }
static inline V3 operator*(V3 a, double s) { return V3(a.x * s, a.y * s, a.z * s); }
static inline double dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline V3 cross(V3 a, V3 b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
static inline double len(V3 a) { return sqrt(dot(a, a)); }
static inline V3 norm(V3 a) { double l = len(a); return l > 0 ? a * (1 / l) : a; }
static inline V3 vmin(V3 a, V3 b) { return V3(std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)); }
static inline V3 vmax(V3 a, V3 b) { return V3(std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)); }
static inline double snapTo(double v, double g) { return g > 0 ? floor(v / g + .5) * g : v; }
static inline V3 snapV(V3 v, double g) { return V3(snapTo(v.x, g), snapTo(v.y, g), snapTo(v.z, g)); }
static const double DPI = 3.14159265358979323846;

struct Plane { V3 n; double d = 0; double at(V3 p) const { return dot(n, p) - d; } };   // inside: at(p) <= 0

struct Mat { V3 x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 }, t; V3 dir(V3 v) const { return x * v.x + y * v.y + z * v.z; } V3 pt(V3 v) const { return dir(v) + t; } };   // columns
static Mat mul(const Mat& a, const Mat& b) { Mat r; r.x = a.dir(b.x); r.y = a.dir(b.y); r.z = a.dir(b.z); r.t = a.pt(b.t); return r; }
static double det(const Mat& m) { return dot(m.x, cross(m.y, m.z)); }
static Mat inverse(const Mat& m) {
    double d = det(m); if (fabs(d) < 1e-12) return Mat(); V3 a = cross(m.y, m.z) * (1 / d), b = cross(m.z, m.x) * (1 / d), c = cross(m.x, m.y) * (1 / d);
    Mat r; r.x = V3(a.x, b.x, c.x); r.y = V3(a.y, b.y, c.y); r.z = V3(a.z, b.z, c.z); r.t = -r.dir(m.t); return r;
}
static Mat rotAxis(V3 a, double ang) {
    a = norm(a); double c = cos(ang), s = sin(ang); auto R = [&](V3 v) { return v * c + cross(a, v) * s + a * (dot(a, v) * (1 - c)); }; Mat m; m.x = R(V3(1, 0, 0)); m.y = R(V3(0, 1, 0)); m.z = R(V3(0, 0, 1));
    for (int i = 0; i < 3; i++) for (V3* v : { &m.x, &m.y, &m.z }) { double r = floor((*v)[i] + .5); if (fabs((*v)[i] - r) < 1e-12) (*v)[i] = r; } return m;
}
static Mat about(const Mat& m, V3 c) { Mat r = m; r.t = c - m.dir(c) + m.t; return r; }
static Mat moveMat(V3 t) { Mat m; m.t = t; return m; }

// Texture mapping: texel position = dot(axis, point) + offset. Covers everything every map format can say.
struct FaceTex { int mat = 0; V3 U, V; double uo = 0, vo = 0; u32 contents = 0, flags = 0; int value = 0; bool fixed = false; double u(V3 p) const { return dot(U, p) + uo; } double v(V3 p) const { return dot(V, p) + vo; } };
struct Face { Plane p; FaceTex t; std::vector<int> idx; bool sel = false; };   // idx: counterclockwise seen from outside
struct Brush { std::vector<V3> v; std::vector<Face> f; int ent = 0, group = 0; bool sel = false, hidden = false; V3 mn, mx; int id = 0; };   // id: only for the AI connector, see ai.h
typedef std::shared_ptr<Brush> BrushP;
static void copyMapTo(FaceTex& t, const FaceTex& s) { t.U = s.U; t.V = s.V; t.uo = s.uo; t.vo = s.vo; }

static V3 anyPerp(V3 n) { V3 a = fabs(n.z) < .9 ? V3(0, 0, 1) : V3(1, 0, 0); return norm(cross(a, n)); }
static V3 newell(const std::vector<V3>& w) { V3 n; for (size_t i = 0; i < w.size(); i++) { V3 a = w[i], b = w[(i + 1) % w.size()]; n = n + cross(a, b); } return n * .5; }
static double cleanD(double v) { double r = floor(v * 8 + .5) / 8; return fabs(v - r) < 2e-4 ? r : v; }   // removes rounding dust so grid points stay grid points
static void clipWinding(std::vector<V3>& w, const Plane& p, double eps) {   // keeps the inside
    std::vector<V3> o; size_t n = w.size(); if (!n) return; std::vector<double> d(n); bool any = false; for (size_t i = 0; i < n; i++) { d[i] = p.at(w[i]); if (d[i] > eps) any = true; } if (!any) return;
    for (size_t i = 0; i < n; i++) { size_t j = (i + 1) % n; if (d[i] <= eps) o.push_back(w[i]); if ((d[i] > eps && d[j] < -eps) || (d[i] < -eps && d[j] > eps)) o.push_back(w[i] + (w[j] - w[i]) * (d[i] / (d[i] - d[j]))); } w.swap(o);
}
static void bounds(Brush& b) { b.mn = V3(1e30, 1e30, 1e30); b.mx = V3(-1e30, -1e30, -1e30); for (V3 p : b.v) { b.mn = vmin(b.mn, p); b.mx = vmax(b.mx, p); } }
// Builds corners and windings from the planes. Planes that do not touch the solid are dropped. False when nothing is left.
static bool buildBrush(Brush& b) {
    b.v.clear(); std::vector<Face> keep;
    for (size_t i = 0; i < b.f.size(); i++) { double l = len(b.f[i].p.n); if (l < 1e-9) { b.f.erase(b.f.begin() + i--); continue; } b.f[i].p.n = b.f[i].p.n * (1 / l); b.f[i].p.d /= l; }
    for (size_t i = 0; i < b.f.size(); i++) for (size_t j = i + 1; j < b.f.size(); j++) if (dot(b.f[i].p.n, b.f[j].p.n) > 1 - 1e-9 && fabs(b.f[i].p.d - b.f[j].p.d) < .002) { b.f.erase(b.f.begin() + j--); }
    for (size_t i = 0; i < b.f.size(); i++) {
        Face& f = b.f[i]; V3 s = anyPerp(f.p.n), t = cross(f.p.n, s), c = f.p.n * f.p.d; const double R = 262144; std::vector<V3> w = { c - s * R - t * R, c + s * R - t * R, c + s * R + t * R, c - s * R + t * R };
        for (size_t j = 0; j < b.f.size() && w.size() >= 3; j++) if (j != i) clipWinding(w, b.f[j].p, 1e-5);
        if (w.size() < 3) continue; f.idx.clear();
        for (V3 p : w) { p = V3(cleanD(p.x), cleanD(p.y), cleanD(p.z)); if (fabs(p.x) > 200000 || fabs(p.y) > 200000 || fabs(p.z) > 200000) return false; int k = -1; for (size_t q = 0; q < b.v.size(); q++) if (len(b.v[q] - p) < .01) { k = (int)q; break; } if (k < 0) { k = (int)b.v.size(); b.v.push_back(p); } if (f.idx.empty() || (f.idx.back() != k && f.idx[0] != k)) f.idx.push_back(k); }
        if (f.idx.size() >= 3) keep.push_back(f);
    }
    b.f.swap(keep); if (b.f.size() < 4 || b.v.size() < 4) return false; std::vector<int> use(b.v.size(), 0); for (auto& f : b.f) for (int i : f.idx) use[i] = 1; int n = 0; for (size_t i = 0; i < use.size(); i++) if (use[i]) { b.v[n] = b.v[i]; use[i] = n++; } b.v.resize(n); for (auto& f : b.f) for (int& i : f.idx) i = use[i]; bounds(b); return true;
}
static std::vector<V3> winding(const Brush& b, const Face& f) { std::vector<V3> w; for (int i : f.idx) w.push_back(b.v[i]); return w; }
static V3 centerOf(const std::vector<V3>& w) { V3 c; for (V3 p : w) c = c + p; return w.empty() ? c : c * (1.0 / w.size()); }
static V3 faceCenter(const Brush& b, const Face& f) { return centerOf(winding(b, f)); }
static double faceArea(const Brush& b, const Face& f) { return len(newell(winding(b, f))); }
static double volume(const Brush& b) { double v = 0; for (auto& f : b.f) v += dot(newell(winding(b, f)), b.v[f.idx[0]]); return v / 3; }

// ---- texture mapping helpers ----
static void boxAxes(V3 n, V3& s, V3& t) {   // nearest world axis, the way Quake tools do it
    static const V3 B[6][3] = { { { 0, 0, 1 }, { 1, 0, 0 }, { 0, -1, 0 } }, { { 0, 0, -1 }, { 1, 0, 0 }, { 0, -1, 0 } }, { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 } }, { { -1, 0, 0 }, { 0, 1, 0 }, { 0, 0, -1 } }, { { 0, 1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } }, { { 0, -1, 0 }, { 1, 0, 0 }, { 0, 0, -1 } } };
    int k = 0; double best = 0; for (int i = 0; i < 6; i++) { double d = dot(n, B[i][0]); if (d > best + 1e-7) { best = d; k = i; } } s = B[k][1]; t = B[k][2];
}
static void boxProject(FaceTex& t, V3 n, double scale) { boxAxes(n, t.U, t.V); if (dot(cross(t.U, t.V), n) > 0) t.U = -t.U; t.U = t.U * (1 / scale); t.V = t.V * (1 / scale); t.uo = t.vo = 0; }
static void faceAxes(V3 n, V3& s, V3& t) {   // lies in the face, reads upright from outside
    s = fabs(n.z) > .999 ? V3(1, 0, 0) : cross(V3(0, 0, 1), n); s = norm(s - n * dot(n, s)); t = norm(cross(s, n));
}
static void faceProject(FaceTex& t, V3 n, double scale) { faceAxes(n, t.U, t.V); t.U = t.U * (1 / scale); t.V = t.V * (1 / scale); t.uo = t.vo = 0; }
static void flatten(FaceTex& t, const Plane& p) { double a = dot(t.U, p.n), b = dot(t.V, p.n); t.U = t.U - p.n * a; t.uo += a * p.d; t.V = t.V - p.n * b; t.vo += b * p.d; }   // same picture, axes in the plane
static void transformTex(FaceTex& t, const Mat& inv) { V3 U(dot(t.U, inv.x), dot(t.U, inv.y), dot(t.U, inv.z)), V(dot(t.V, inv.x), dot(t.V, inv.y), dot(t.V, inv.z)); t.uo += dot(t.U, inv.t); t.vo += dot(t.V, inv.t); t.U = U; t.V = V; }
// Carries a mapping from one plane to another as if the paper was folded over the line where the two planes meet
static FaceTex wrapTex(FaceTex s, const Plane& a, const Plane& b) {
    flatten(s, a); double c = dot(a.n, b.n); if (c > 1 - 1e-9) return s; V3 ax = cross(a.n, b.n); V3 on;
    if (len(ax) < 1e-6) { ax = fabs(a.n.z) < .9 ? V3(0, 0, 1) : V3(1, 0, 0); ax = norm(ax - a.n * dot(a.n, ax)); on = a.n * ((a.d - b.d) * .5); Mat m = about(rotAxis(ax, DPI), on); transformTex(s, inverse(m)); return s; }
    double l2 = dot(ax, ax); on = (cross(b.n, ax) * a.d + cross(ax, a.n) * b.d) * (1 / l2); Mat m = about(rotAxis(ax, atan2(sqrt(l2), c)), on); transformTex(s, inverse(m)); return s;
}
static void keepTexOnPlane(FaceTex& t, V3 n, const Plane& old) { V3 a = norm(cross(t.U, t.V)); if (fabs(dot(a, n)) < .35) { Plane q; q.n = n; q.d = old.d; t = wrapTex(t, old, q); } }
static bool badTex(const Brush& b, const Face& f) { V3 c = cross(f.t.U - f.p.n * dot(f.t.U, f.p.n), f.t.V - f.p.n * dot(f.t.V, f.p.n)); (void)b; return !(len(c) > 1e-9) || !(len(c) < 1e9); }
struct UVBox { double u0 = 1e30, v0 = 1e30, u1 = -1e30, v1 = -1e30; void add(double u, double v) { u0 = std::min(u0, u); u1 = std::max(u1, u); v0 = std::min(v0, v); v1 = std::max(v1, v); } double w() const { return u1 - u0; } double h() const { return v1 - v0; } };
static UVBox uvBox(const Brush& b, const Face& f) { UVBox r; for (int i : f.idx) r.add(f.t.u(b.v[i]), f.t.v(b.v[i])); return r; }

// ---- brush operations ----
static bool transformBrush(Brush& b, const Mat& m, bool lock) {
    Mat inv = inverse(m); for (auto& f : b.f) { V3 on = m.pt(b.v[f.idx[0]]), n(dot(f.p.n, inv.x), dot(f.p.n, inv.y), dot(f.p.n, inv.z)); Plane old = f.p; f.p.n = norm(n); f.p.d = dot(f.p.n, on); if (lock) transformTex(f.t, inv); else keepTexOnPlane(f.t, f.p.n, old); } return buildBrush(b);
}
static bool moveBrush(Brush& b, V3 t, bool lock) { for (auto& f : b.f) { f.p.d += dot(f.p.n, t); if (lock) { f.t.uo -= dot(f.t.U, t); f.t.vo -= dot(f.t.V, t); } } for (auto& p : b.v) p = p + t; bounds(b); return true; }
static int bestFace(const Brush& b, V3 n) { int k = 0; double best = -9; for (size_t i = 0; i < b.f.size(); i++) { double d = dot(b.f[i].p.n, n); if (d > best) { best = d; k = (int)i; } } return k; }
// Smallest convex solid around a set of points. Faces inherit their texture from the closest face of like (may be null).
static bool hullBrush(std::vector<V3> pts, const Brush* like, const FaceTex& def, double scale, Brush& out) {
    std::vector<V3> p; for (V3 q : pts) { bool dup = false; for (V3 r : p) if (len(q - r) < .02) { dup = true; break; } if (!dup) p.push_back(q); } size_t n = p.size(); if (n < 4 || n > 400) return false; std::vector<Face> fs;
    for (size_t i = 0; i < n; i++) for (size_t j = i + 1; j < n; j++) for (size_t k = j + 1; k < n; k++) {
        V3 c = cross(p[j] - p[i], p[k] - p[i]); double l = len(c); if (l < 1e-4) continue; c = c * (1 / l); double d = dot(c, p[i]); bool pos = false, neg = false; for (size_t q = 0; q < n && !(pos && neg); q++) { double e = dot(c, p[q]) - d; if (e > .004) pos = true; else if (e < -.004) neg = true; }
        if (pos == neg) continue; if (pos) { c = -c; d = -d; } bool dup = false; for (auto& f : fs) if (dot(f.p.n, c) > 1 - 1e-7 && fabs(f.p.d - d) < .02) { dup = true; break; } if (dup) continue;
        Face f; f.p.n = c; f.p.d = d; if (like && !like->f.empty()) { int bf = bestFace(*like, c); f.t = like->f[bf].t; f.sel = like->f[bf].sel; if (dot(like->f[bf].p.n, c) < .9999) keepTexOnPlane(f.t, c, like->f[bf].p); } else { f.t = def; boxProject(f.t, c, scale); } fs.push_back(f);
    }
    Brush r = like ? *like : Brush(); r.f = fs; if (!buildBrush(r)) return false; out = r; return true;
}
static double brushDrift(const Brush& b) {   // how far corners move when only the planes are left of it, as in a map file. A side too thin to keep leaves a brush that is not quite closed
    Brush t = b; if (!buildBrush(t) || volume(t) <= 0) return 1e9; double r = 0; for (int s = 0; s < 2; s++) for (V3 p : (s ? t : b).v) { double d = 1e30; for (V3 q : (s ? b : t).v) d = std::min(d, len(p - q)); r = std::max(r, d); } return r;
}
static bool firmBrush(Brush& b) {   // closes such a brush around the corners it has. False: nothing worth keeping
    const double d = brushDrift(b); if (d < .04) return true; Brush h; if (hullBrush(b.v, &b, FaceTex(), 1, h) && volume(h) > .02) { const double e = brushDrift(h); if (e < d) { b = h; return e < 1e8; } } return d < 1e8;
}
// Cuts b by a plane. back gets the inside, front the outside; the cut takes the texture cap.
static int splitBrush(const Brush& b, const Plane& p, const FaceTex& cap, Brush* back, Brush* front) {   // 1: all inside, 2: all outside, 3: both
    double lo = 1e30, hi = -1e30; for (V3 q : b.v) { double d = p.at(q); lo = std::min(lo, d); hi = std::max(hi, d); } if (hi < .02) { if (back) *back = b; return 1; } if (lo > -.02) { if (front) *front = b; return 2; }
    int r = 0; for (int s = 0; s < 2; s++) { Brush* o = s ? front : back; Brush c = b; Face f; f.p = p; if (s) { f.p.n = -p.n; f.p.d = -p.d; } f.t = cap; c.f.push_back(f); if (buildBrush(c)) { r |= s ? 2 : 1; if (o) *o = c; } } return r;
}
static bool intersectBrush(const Brush& a, const Brush& b, Brush& out) { Brush r = a; for (auto& f : b.f) { Brush k; if (!(splitBrush(r, f.p, f.t, &k, nullptr) & 1)) return false; r = k; } out = r; return volume(r) > 1e-3; }
static bool overlaps(const Brush& a, const Brush& b) { for (int i = 0; i < 3; i++) if (a.mn[i] >= b.mx[i] - .02 || b.mn[i] >= a.mx[i] - .02) return false; Brush t; return intersectBrush(a, b, t); }
// a minus b as convex pieces. New surfaces take the texture of b's faces, facing the other way.
static bool subtractBrush(const Brush& a, const Brush& b, std::vector<Brush>& out) {
    if (!overlaps(a, b)) { out.push_back(a); return false; } Brush r = a; for (auto& f : b.f) { Brush k, fr; int s = splitBrush(r, f.p, f.t, &k, &fr); if (s & 2) out.push_back(fr); if (!(s & 1)) return true; r = k; } return true;
}
static Brush boxBrush(V3 a, V3 b, const FaceTex& t, double scale) { V3 mn = vmin(a, b), mx = vmax(a, b); Brush r; for (int i = 0; i < 3; i++) for (int s = 0; s < 2; s++) { Face f; f.p.n = V3(); f.p.n[i] = s ? 1 : -1; f.p.d = s ? mx[i] : -mn[i]; f.t = t; boxProject(f.t, f.p.n, scale); r.f.push_back(f); } buildBrush(r); return r; }
// Extrudes a convex outline from its own plane along dir
static bool prismBrush(const std::vector<V3>& w, V3 dir, const FaceTex& t, double scale, Brush& out) {
    if (w.size() < 3) return false; V3 n = newell(w); if (len(n) < 1e-4 || fabs(dot(norm(n), dir)) < 1e-4) return false; n = norm(n); std::vector<V3> p = w; if (dot(n, dir) > 0) { std::reverse(p.begin(), p.end()); n = -n; } Brush b; auto add = [&](V3 m, V3 on) { Face f; f.p.n = norm(m); f.p.d = dot(f.p.n, on); f.t = t; boxProject(f.t, f.p.n, scale); b.f.push_back(f); };
    add(n, p[0]); add(-n, p[0] + dir); for (size_t i = 0; i < p.size(); i++) { V3 a = p[i], c = p[(i + 1) % p.size()]; if (len(c - a) < 1e-4) continue; add(cross(dir, c - a), a); } if (!buildBrush(b)) return false; out = b; return true;
}
// Shell around a brush. thick > 0: walls lie outside the brush (a room), < 0: inside it. Faces marked in skip stay open.
static std::vector<Brush> hollow(const Brush& b, double thick, const std::vector<bool>* skip = nullptr) {
    Brush in = b, outb = b; if (thick > 0) { for (auto& f : outb.f) f.p.d += thick; if (skip) for (size_t i = 0; i < outb.f.size(); i++) if ((*skip)[i]) outb.f[i].p.d -= thick; if (!buildBrush(outb)) return {}; } else { for (auto& f : in.f) f.p.d += thick; if (skip) for (size_t i = 0; i < in.f.size(); i++) if ((*skip)[i]) in.f[i].p.d -= thick; if (!buildBrush(in)) return {}; }
    std::vector<Brush> r; Brush rest = outb; for (auto& f : in.f) { Brush k, fr; FaceTex t = f.t; int s = splitBrush(rest, f.p, t, &k, &fr); if (s & 2) r.push_back(fr); if (!(s & 1)) break; rest = k; } return r;
}
static bool rayBrush(const Brush& b, V3 o, V3 d, double& t, int& face) {   // enters from outside only, like a culled back face
    double t0 = -1e30, t1 = 1e30; int k = -1; for (size_t i = 0; i < b.f.size(); i++) { double a = dot(b.f[i].p.n, d), e = b.f[i].p.at(o); if (fabs(a) < 1e-12) { if (e > 0) return false; continue; } double h = -e / a; if (a < 0) { if (h > t0) { t0 = h; k = (int)i; } } else t1 = std::min(t1, h); if (t0 > t1) return false; } if (k < 0 || t0 < 1e-4) return false; t = t0; face = k; return true;
}

// ---- concave outlines (prism tools) ----
typedef std::vector<V3> Poly;
static double crossN(V3 a, V3 b, V3 c, V3 n) { return dot(cross(b - a, c - b), n); }
static bool polyConvex(const Poly& p, V3 n) { for (size_t i = 0; i < p.size(); i++) if (crossN(p[i], p[(i + 1) % p.size()], p[(i + 2) % p.size()], n) < -1e-6) return false; return true; }
static bool segHit(V3 a, V3 b, V3 c, V3 d, V3 n) { double s = dot(cross(b - a, c - a), n), t = dot(cross(b - a, d - a), n), u = dot(cross(d - c, a - c), n), v = dot(cross(d - c, b - c), n); return s * t < -1e-9 && u * v < -1e-9; }
static bool polySimple(const Poly& p, V3 n) { size_t k = p.size(); for (size_t i = 0; i < k; i++) for (size_t j = i + 1; j < k; j++) if (segHit(p[i], p[(i + 1) % k], p[j], p[(j + 1) % k], n)) return false; return true; }
static std::vector<Poly> convexParts(Poly p) {   // ear clipping, then triangles are glued back together while they stay convex
    std::vector<Poly> r; if (p.size() < 3) return r; V3 n = norm(newell(p)); if (polyConvex(p, n)) { r.push_back(p); return r; } if (!polySimple(p, n)) return r; int guard = 0;
    while (p.size() > 3 && guard++ < 2000) { bool cut = false; for (size_t i = 0; i < p.size(); i++) { size_t k = p.size(); V3 a = p[(i + k - 1) % k], b = p[i], c = p[(i + 1) % k]; double cr = crossN(a, b, c, n); if (fabs(cr) < 1e-7) { p.erase(p.begin() + i); cut = true; break; } if (cr < 0) continue; bool in = false; for (size_t j = 0; j < k && !in; j++) { V3 q = p[j]; if (len(q - a) < 1e-6 || len(q - b) < 1e-6 || len(q - c) < 1e-6) continue; if (crossN(a, b, q, n) >= -1e-9 && crossN(b, c, q, n) >= -1e-9 && crossN(c, a, q, n) >= -1e-9) in = true; } if (in) continue; r.push_back({ a, b, c }); p.erase(p.begin() + i); cut = true; break; } if (!cut) break; } if (p.size() == 3) r.push_back(p);
    for (bool again = true; again;) { again = false; for (size_t a = 0; a < r.size() && !again; a++) for (size_t b = a + 1; b < r.size() && !again; b++) for (size_t i = 0; i < r[a].size() && !again; i++) for (size_t j = 0; j < r[b].size() && !again; j++) {
        Poly &A = r[a], &B = r[b]; size_t na = A.size(), nb = B.size(); if (len(A[i] - B[(j + 1) % nb]) > 1e-6 || len(A[(i + 1) % na] - B[j]) > 1e-6) continue; Poly m; for (size_t k = 1; k <= na; k++) m.push_back(A[(i + k) % na]); for (size_t k = 2; k < nb; k++) m.push_back(B[(j + k) % nb]); if (!polyConvex(m, n)) continue; A = m; r.erase(r.begin() + b); again = true; } } return r;
}

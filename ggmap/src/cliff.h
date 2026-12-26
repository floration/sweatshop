// cliff.h - live cliffs: cubes and bends that melt into one outline, with rock cut into their sides. Every triangle is one brush, nothing leaves the cubes
#pragma once
#include "pipes.h"

enum { CK_LAYERS, CK_BLOCKS, CK_COLUMNS, CK_SLATE, CK_WORN, CK_CRAG, CK_GULLY, CK_COUNT };   // .ggmap files store these numbers: only add at the end
enum { CS_BOX, CS_ROUND, CS_ANGLE, CS_INNER, CS_COUNT };   // shapes of a cube seen from above. All but the first keep one corner solid and bend from one side to the other
enum { CT_FLAT, CT_WORN, CT_ROUGH, CT_COUNT };   // tops
enum { CP_ROCK, CP_TOP, CP_FLAT, CP_UNDER, CP_COUNT, CP_HID = CP_COUNT };   // what a side of a brush is. CP_HID: inside the rock or standing on the ground
static const char* const CPN[CP_COUNT] = { "Rock", "Top", "Flat", "Under" };
static const char* const CSN[CS_COUNT] = { "Cube", "Round", "Angled", "Inner" };
static const char* const CTN[CT_COUNT] = { "Flat", "Worn", "Rough" };
struct CliffCube { V3 c, h; double yaw = 0; int shape = CS_BOX, turn = -1, flat = 0; };   // middle and half sizes. turn: the solid corner of a bend, -1 finds it by the neighbors. flat: a bit for every side that gets no rock, sides are 0 -y, 1 +x, 2 +y, 3 -x
struct CliffOpt { int kind = CK_LAYERS; double qw = 32, qh = 32, depth = 24, size = 48, rough = .2, lean = .15; int seed = 1, top = CT_FLAT; double topAmp = 8; bool loose = true, ledge = false; };   // qw, qh: size of the quads. depth: how far the rock may go in. ledge: ground texture on flat steps
struct CliffPreset { const char* name; int kind; double depth, size, rough, lean; int top; double topAmp; bool loose; const char* tip; };
static const CliffPreset CLIFFS[] = {
    { "Layered sandstone", CK_LAYERS, 28, 48, .15, .15, CT_WORN, 6, false, "Beds of different hardness on top of each other" },
    { "Granite blocks", CK_BLOCKS, 32, 80, .1, .05, CT_WORN, 8, true, "Big broken blocks with cracks between them" },
    { "Basalt columns", CK_COLUMNS, 40, 72, .03, 0, CT_WORN, 8, false, "Upright columns that broke off at different heights" },
    { "Jagged slate", CK_SLATE, 32, 56, .25, .1, CT_ROUGH, 14, true, "Tilted sheets with sharp edges" },
    { "Worn limestone", CK_WORN, 28, 110, .15, .1, CT_WORN, 8, true, "Soft and round, washed out by water" },
    { "Alpine crag", CK_CRAG, 48, 130, .35, .25, CT_ROUGH, 24, true, "Wild ridges and deep notches" },
    { "Canyon gullies", CK_GULLY, 56, 120, .12, .2, CT_WORN, 12, true, "Water has cut furrows from the top down" } };
static const int CLIFFN = (int)(sizeof CLIFFS / sizeof CLIFFS[0]);
struct CliffBit { std::vector<int> part; };
struct Cliff { Mat F; std::vector<CliffCube> q; CliffOpt o; PipeTex t[CP_COUNT]; std::vector<BrushP> made; std::vector<CliffBit> bits; bool dirty = true, tight = false; };   // F: from the axes of the cliff into the map. tight: too many quads, so they were made bigger

static void cliffPreset(CliffOpt& o, int i) { const CliffPreset& p = CLIFFS[i]; o.kind = p.kind; o.depth = p.depth; o.size = p.size; o.rough = p.rough; o.lean = p.lean; o.top = p.top; o.topAmp = p.topAmp; o.loose = p.loose; }
static int cliffIs(const CliffOpt& o) { for (int i = 0; i < CLIFFN; i++) if (CLIFFS[i].kind == o.kind) return i; return 0; }
static void cliffSane(CliffOpt& o) {
    auto in = [](double& v, double a, double b, double d) { if (!(v >= a && v <= b)) v = v > b ? b : v < a ? a : d; }; o.kind = std::max(0, std::min(CK_COUNT - 1, o.kind)); o.top = std::max(0, std::min(CT_COUNT - 1, o.top)); in(o.qw, 4, 1024, 32); in(o.qh, 4, 1024, 32); in(o.depth, 0, 1024, 24); in(o.size, 4, 4096, 48); in(o.rough, 0, 1, .2); in(o.lean, 0, 1, 0); in(o.topAmp, 0, 512, 8);
}
static void cliffTextures(Cliff& c, int mat, double scale) { for (auto& t : c.t) { t = PipeTex(); t.mat = mat; t.su = t.sv = 1 / scale; } c.t[CP_FLAT].mat = std::max(0, matFind("tools/nodraw")); }
static void cliffMove(Cliff& c, const Mat& m) {
    c.F = mul(m, c.F); const double k = cbrt(fabs(det(m))); if (fabs(k - 1) > 1e-6) { for (V3* v : { &c.F.x, &c.F.y, &c.F.z }) *v = *v * (1 / k); for (auto& q : c.q) { q.c = q.c * k; q.h = q.h * k; } for (double* v : { &c.o.qw, &c.o.qh, &c.o.depth, &c.o.size, &c.o.topAmp }) *v *= k; cliffSane(c.o); } c.dirty = true;
}
static V3 cliffAxis(const CliffCube& q, int i) { const double a = q.yaw * DPI / 180; double s = sin(a), c = cos(a); for (double* v : { &s, &c }) if (fabs(*v - floor(*v + .5)) < 1e-12) *v = floor(*v + .5); return i == 0 ? V3(c, s, 0) : i == 1 ? V3(-s, c, 0) : V3(0, 0, 1); }
static V3 cliffSideN(const CliffCube& q, int s) { return s == 0 ? -cliffAxis(q, 1) : s == 1 ? cliffAxis(q, 0) : s == 2 ? cliffAxis(q, 1) : s == 3 ? -cliffAxis(q, 0) : V3(0, 0, s == 4 ? -1 : 1); }   // 4 is the bottom, 5 the top
static double cliffHalf(const CliffCube& q, int s) { return s > 3 ? q.h.z : s & 1 ? q.h.x : q.h.y; }
static V3 cliffMid(const CliffCube& q, int s) { return q.c + cliffSideN(q, s) * cliffHalf(q, s); }
static V3 cliffCorner(const CliffCube& q, int k) { k &= 3; return q.c + cliffAxis(q, 0) * (k == 1 || k == 2 ? q.h.x : -q.h.x) + cliffAxis(q, 1) * (k > 1 ? q.h.y : -q.h.y); }   // going around, at half height
static double cliffFar(const CliffCube& q, V3 p) { const V3 d = p - q.c; V3 e(fabs(dot(d, cliffAxis(q, 0))) - q.h.x, fabs(dot(d, cliffAxis(q, 1))) - q.h.y, fabs(d.z) - q.h.z); const double in = std::max(e.x, std::max(e.y, e.z)); if (in <= 0) return in; for (int i = 0; i < 3; i++) e[i] = std::max(0., e[i]); return len(e); }   // distance to a cube, below zero inside
static bool cliffTouch(const CliffCube& a, const CliffCube& b) {   // they meet or overlap along more than an edge
    if (std::min(a.c.z + a.h.z, b.c.z + b.h.z) - std::max(a.c.z - a.h.z, b.c.z - b.h.z) < -.05) return false; for (const CliffCube* q : { &a, &b }) for (int i = 0; i < 2; i++) { const V3 n = cliffAxis(*q, i); double ra = fabs(dot(cliffAxis(a, 0), n)) * a.h.x + fabs(dot(cliffAxis(a, 1), n)) * a.h.y, rb = fabs(dot(cliffAxis(b, 0), n)) * b.h.x + fabs(dot(cliffAxis(b, 1), n)) * b.h.y; if (fabs(dot(a.c - b.c, n)) > ra + rb + .05) return false; } return true;
}

// ---- what the rock looks like: how far it goes in at a place, 0 to 1 ----
static double cHash(int x, int y, int z, int s) { u32 h = (u32)x * 374761393u + (u32)y * 668265263u + (u32)z * 2246822519u + (u32)s * 3266489917u; h = (h ^ h >> 13) * 1274126177u; h = (h ^ h >> 16) * 2654435761u; h ^= h >> 15; return (h & 0xFFFFFF) / 16777215.; }
static double cNoise(V3 p, int s) {
    const double fx = floor(p.x), fy = floor(p.y), fz = floor(p.z); const int x = (int)fx, y = (int)fy, z = (int)fz; auto e = [](double t) { return t * t * (3 - 2 * t); }; const double u = e(p.x - fx), v = e(p.y - fy), w = e(p.z - fz); double r = 0; for (int i = 0; i < 8; i++) r += cHash(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2), s) * (i & 1 ? u : 1 - u) * (i >> 1 & 1 ? v : 1 - v) * (i >> 2 ? w : 1 - w); return r;
}
static double cFbm(V3 p, int s, int n = 4) { double r = 0, a = 1, t = 0; for (int i = 0; i < n; i++) { r += cNoise(p, s + i * 17) * a; t += a; a *= .5; p = p * 2.03 + V3(7.1, 3.7, 1.3); } return r / t; }
static double cRidge(V3 p, int s, int n = 4) { double r = 0, a = 1, t = 0; for (int i = 0; i < n; i++) { r += (1 - fabs(2 * cNoise(p, s + i * 17) - 1)) * a; t += a; a *= .5; p = p * 2.07 + V3(4.3, 9.1, 2.9); } return r / t; }
struct CCell { double d1 = 1e9, d2 = 1e9; V3 to; int x = 0, y = 0, z = 0; };
static CCell cCells(V3 p, int s, double loose, bool flat) {   // the nearest of many scattered points, and how much farther the next one is
    CCell r; const int x = (int)floor(p.x), y = (int)floor(p.y), z = flat ? 0 : (int)floor(p.z); for (int k = flat ? 0 : -1; k <= (flat ? 0 : 1); k++) for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { const int a = x + i, b = y + j, c = z + k; V3 q(a + .5 + (cHash(a, b, c, s) - .5) * loose, b + .5 + (cHash(a, b, c, s + 1) - .5) * loose, flat ? 0 : c + .5 + (cHash(a, b, c, s + 2) - .5) * loose); V3 v = p - q; if (flat) { v.z = 0; } const double d = len(v); if (d < r.d1) { r.d2 = r.d1; r.d1 = d; r.to = v; r.x = a; r.y = b; r.z = c; } else r.d2 = std::min(r.d2, d); } return r;
}
static double cliffIn(const CliffOpt& o, V3 p, double up) {   // up: 0 at the foot, 1 at the top
    const int s = o.seed * 101; const V3 q = p * (1 / o.size); double r = 0; auto saw = [](double t) { return t - floor(t); }; auto soft = [](double a, double b, double x) { x = std::max(0., std::min(1., (x - a) / (b - a))); return x * x * (3 - 2 * x); };
    switch (o.kind) {
    case CK_LAYERS: { double z = q.z + .5 * cFbm(V3(q.x * .15, q.y * .15, 0), s, 2); const int i = (int)floor(z); const double f = z - i, hard = cHash(i, 0, 0, s + 3); r = .6 * hard + .35 * cFbm(V3(q.x * .45, q.y * .45, i * 3.7), s + 5, 3) + .2 * pow(fabs(2 * f - 1), 5); r -= .08; break; }
    case CK_BLOCKS: { V3 w(q.x, q.y, q.z * 1.35); w = w + V3(cNoise(q * .6, s + 40), cNoise(q * .6, s + 41), cNoise(q * .6, s + 42)) * .5; const CCell c = cCells(w, s, .8, false); const double t = cHash(c.x, c.y, c.z, s + 7); const V3 tilt(cHash(c.x, c.y, c.z, s + 8) - .5, cHash(c.x, c.y, c.z, s + 9) - .5, cHash(c.x, c.y, c.z, s + 10) - .5); r = .1 + .62 * t + .55 * dot(tilt, c.to) + .3 * (1 - soft(0, .16, c.d2 - c.d1)); break; }
    case CK_COLUMNS: { const CCell c = cCells(q, s, .45, true); const double t = cHash(c.x, c.y, 0, s + 7), z = q.z * .3 + t * 5; const int k = (int)floor(z); r = .5 * t + .22 * cHash(c.x, c.y, k, s + 11) + .3 * c.d1 * c.d1 + .45 * (1 - soft(0, .3, c.d2 - c.d1)); break; }
    case CK_SLATE: { const V3 g = q + V3(1, 1, 1) * (.55 * cFbm(q * .5, s, 2)); const double a = g.x * .55 + g.y * .38 + g.z * 1.15, b = g.x * -.7 + g.y * .75 + g.z * .3; const int i = (int)floor(a); r = .5 * saw(a) + .32 * cHash(i, (int)floor(b * .7 + cHash(i, 1, 0, s)), 0, s + 3) + .2 * cRidge(q * .8, s + 5, 2); break; }
    case CK_WORN: { const double a = cFbm(q, s, 3), b = cRidge(V3(q.x * 2.2, q.y * 2.2, q.z * .5), s + 9, 2); r = soft(.22, .8, a) * .85 + .22 * b * b - .05; break; }
    case CK_CRAG: { const V3 w = q + V3(cNoise(q * 1.3, s + 1), cNoise(q * 1.3, s + 2), cNoise(q * 1.3, s + 3)) * .6; r = 1.5 * (1 - cRidge(w, s, 4)) + .25 * (cFbm(q * .5, s + 20, 2) - .3); break; }
    default: { const double z = q.z * .12, a = cRidge(V3(q.x + .4 * cNoise(q * .7, s + 4), q.y + .4 * cNoise(q * .7, s + 5), z), s, 2), b = cFbm(V3(q.x * .5, q.y * .5, z * 2), s + 6, 2); r = soft(.52, .84, a) * (.5 + .5 * up) + .25 * b - .05; break; }
    }
    r += (cFbm(p * (3.1 / o.size), s + 60, 2) - .5) * 1.3 * o.rough; r = r * (1 - o.lean * .8) + o.lean * up; return std::max(0., std::min(1., r));
}

// ---- the outline from above: all cubes of one height in one, with the sides between them gone ----
static double cr2(V3 a, V3 b) { return a.x * b.y - a.y * b.x; }
struct CSide { V3 p; bool flat = false, curve = false; }; typedef std::vector<CSide> CLoop;   // p: where the side starts, the rock is on its left
static bool cInside(const CLoop& l, V3 p) { bool in = false; for (size_t i = 0, n = l.size(); i < n; i++) { const V3 a = l[i].p, b = l[(i + 1) % n].p; if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + (b.x - a.x) * (p.y - a.y) / (b.y - a.y)) in = !in; } return in; }
static bool cInside(const std::vector<CLoop>& ls, V3 p) { bool in = false; for (auto& l : ls) in ^= cInside(l, p); return in; }
static double cFar(V3 p, V3 a, V3 b) { const V3 d = b - a; const double t = std::max(0., std::min(1., ((p.x - a.x) * d.x + (p.y - a.y) * d.y) / std::max(1e-12, d.x * d.x + d.y * d.y))); return hypot(p.x - a.x - d.x * t, p.y - a.y - d.y * t); }
static int cliffTurn(const Cliff& c, int k) {   // the solid corner of a bend: where its neighbors are
    const CliffCube& q = c.q[k]; if (q.turn >= 0) return q.turn & 3; double best = -1; int r = 0; double w[4]; for (int s = 0; s < 4; s++) { w[s] = 0; const V3 a = cliffCorner(q, s), b = cliffCorner(q, s + 1), n = cliffSideN(q, s) * .5; for (int i = 0; i < 9; i++) { const V3 p = a + (b - a) * ((i + .5) / 9) + n; bool hit = false; for (size_t j = 0; j < c.q.size() && !hit; j++) if ((int)j != k && std::min(c.q[j].c.z + c.q[j].h.z, q.c.z + q.h.z) - std::max(c.q[j].c.z - c.q[j].h.z, q.c.z - q.h.z) > .1) hit = cliffFar(c.q[j], V3(p.x, p.y, c.q[j].c.z)) < 0; w[s] += hit; } }
    for (int t = 0; t < 4; t++) { const double v = w[t] + w[(t + 3) & 3] + .5 * std::min(w[t], w[(t + 3) & 3]); if (v > best + 1e-9) { best = v; r = t; } } return r;
}
static CLoop cliffFoot(const Cliff& c, int k) {   // one cube from above
    const CliffCube& q = c.q[k]; CLoop l; auto add = [&](V3 p, bool flat, bool curve) { CSide s; s.p = V3(floor(p.x * 64 + .5) / 64, floor(p.y * 64 + .5) / 64, 0); s.flat = flat; s.curve = curve; l.push_back(s); }; if (q.shape == CS_BOX) { for (int i = 0; i < 4; i++) add(cliffCorner(q, i), q.flat >> i & 1, false); return l; }
    const int t = cliffTurn(c, k), t3 = (t + 3) & 3; const V3 O = cliffCorner(q, t), A = cliffCorner(q, t + 1), B = cliffCorner(q, t + 2), C = cliffCorner(q, t + 3); add(O, q.flat >> t & 1, false); if (q.shape == CS_ANGLE) { add(A, false, false); add(C, q.flat >> t3 & 1, false); return l; }
    const V3 m = q.shape == CS_ROUND ? O : B, x = A - m, y = C - m; const int n = std::max(2, std::min(24, (int)floor((len(x) + len(y)) * .25 * DPI / c.o.qw + .5))); for (int i = 0; i < n; i++) { const double a = i * DPI / 2 / n; add(m + x * cos(a) + y * sin(a), false, true); } add(C, q.flat >> t3 & 1, false); return l;
}
static std::vector<CLoop> cliffUnion(const std::vector<CLoop>& fs) {
    std::vector<V3> pool; auto id = [&](V3 p) { for (size_t i = 0; i < pool.size(); i++) if (hypot(pool[i].x - p.x, pool[i].y - p.y) < .06) return (int)i; pool.push_back(p); return (int)pool.size() - 1; }; struct E { int a, b, f; bool flat, curve; }; std::vector<E> es, sub;
    for (size_t f = 0; f < fs.size(); f++) for (size_t i = 0; i < fs[f].size(); i++) { const CSide& s = fs[f][i]; const int a = id(s.p), b = id(fs[f][(i + 1) % fs[f].size()].p); if (a != b) es.push_back({ a, b, (int)f, s.flat, s.curve }); }
    for (size_t i = 0; i < es.size(); i++) for (size_t j = i + 1; j < es.size(); j++) { if (es[i].f == es[j].f) continue; const V3 a = pool[es[i].a], u = pool[es[i].b] - a, c = pool[es[j].a], v = pool[es[j].b] - c; const double d = cr2(u, v); if (fabs(d) < 1e-6 * hypot(u.x, u.y) * hypot(v.x, v.y)) continue; const double s = cr2(c - a, v) / d, t = cr2(c - a, u) / d; if (s > 0 && s < 1 && t > 0 && t < 1) id(a + u * s); }
    for (auto& e : es) { const V3 a = pool[e.a], b = pool[e.b]; std::vector<std::pair<double, int>> on; for (size_t i = 0; i < pool.size(); i++) if ((int)i != e.a && (int)i != e.b && cFar(pool[i], a, b) < .06) on.push_back({ dot(pool[i] - a, b - a), (int)i }); std::sort(on.begin(), on.end()); on.push_back({ 0, e.b }); int l = e.a; for (auto& o : on) { if (o.second != l) sub.push_back({ l, o.second, e.f, e.flat, e.curve }); l = o.second; } }
    std::vector<E> keep; for (auto& e : sub) { const V3 a = pool[e.a], b = pool[e.b], d = norm(b - a), m = (a + b) * .5 + V3(d.y, -d.x, 0) * .1; bool hid = false; for (size_t f = 0; f < fs.size() && !hid; f++) hid = (int)f != e.f && cInside(fs[f], m); if (hid) continue; bool dup = false; for (auto& k : keep) if (k.a == e.a && k.b == e.b) { k.flat |= e.flat; dup = true; } if (!dup) keep.push_back(e); }
    for (size_t i = 0; i < keep.size(); i++) for (size_t j = i + 1; j < keep.size(); j++) if (keep[i].a == keep[j].b && keep[i].b == keep[j].a) { keep.erase(keep.begin() + j); keep.erase(keep.begin() + i--); break; }
    std::vector<CLoop> r; std::vector<char> used(keep.size(), 0); for (size_t s = 0; s < keep.size(); s++) {
        if (used[s]) continue; CLoop l; int e = (int)s; while (e >= 0 && !used[e]) { used[e] = 1; CSide q; q.p = pool[keep[e].a]; q.flat = keep[e].flat; q.curve = keep[e].curve; l.push_back(q); const V3 d = pool[keep[e].b] - pool[keep[e].a]; int n = -1; double best = -9; for (size_t k = 0; k < keep.size(); k++) if (!used[k] && keep[k].a == keep[e].b) { const V3 g = pool[keep[k].b] - pool[keep[k].a]; const double w = atan2(cr2(d, g), d.x * g.x + d.y * g.y); if (w > best) { best = w; n = (int)k; } } if (keep[e].b == keep[s].a) { /* closed, unless the outline only touches itself here */ const V3 g = pool[keep[s].b] - pool[keep[s].a]; if (atan2(cr2(d, g), d.x * g.x + d.y * g.y) >= best) break; } e = n; }
        for (bool again = true; again && l.size() > 3;) { again = false; for (size_t i = 0; i < l.size() && !again; i++) { const size_t n = l.size(), p = (i + n - 1) % n; const V3 a = l[p].p, b = l[i].p, d = l[(i + 1) % n].p; if (l[p].flat == l[i].flat && cFar(b, a, d) < .03 && dot(b - a, d - b) > 0) { l[p].curve = l[p].curve && l[i].curve; l.erase(l.begin() + i); again = true; } } }
        if (l.size() > 2) r.push_back(l);
    } return r;
}
static bool cCross(V3 a, V3 b, V3 c, V3 d) { const double s = cr2(b - a, c - a), t = cr2(b - a, d - a), u = cr2(d - c, a - c), v = cr2(d - c, b - c); return s * t < -1e-9 && u * v < -1e-9; }
struct CCol { V3 P, Q; double u = 0; };   // a line up the wall: P on the cube, Q as deep as the rock is cut, u: how far along the outline
struct CWall { size_t l, i; V3 d, n; std::vector<CCol> c; bool f0, f1, wrap; };
struct CSlab { double z0 = 0, z1 = 0; std::vector<CLoop> l; std::vector<std::vector<V3>> in, ring; std::vector<CLoop> core, low, high, rim; std::vector<CWall> w; };   // low, high, rim: the real outline of the rock at the bottom, at the top, and where the shape of the top begins. in: every corner moved inwards, as deep as the rock is cut. core: the same as loops
static void cliffInset(CSlab& s, double D) {
    struct R { size_t l, i; }; auto E = [&](size_t l, size_t i, V3& a, V3& b) { const CLoop& k = s.l[l]; a = k[i % k.size()].p; b = k[(i + 1) % k.size()].p; }; std::vector<std::vector<double>> dep(s.l.size()), f(s.l.size());
    for (size_t l = 0; l < s.l.size(); l++) for (size_t i = 0, n = s.l[l].size(); i < n; i++) {   // thin walls get less
        f[l].push_back(1); if (s.l[l][i].flat) { dep[l].push_back(0); continue; } V3 a, b; E(l, i, a, b); const V3 u = norm(b - a), in(-u.y, u.x, 0); double d = D; for (int k = 0; k < 5; k++) { const V3 p = a + (b - a) * (.1 + .2 * k); for (size_t m = 0; m < s.l.size(); m++) for (size_t j = 0, c = s.l[m].size(); j < c; j++) { if (m == l && (j == i || (j + 1) % c == i || (i + 1) % n == j)) continue; V3 g, h; E(m, j, g, h); const V3 e = h - g; const double q = cr2(in, e); if (fabs(q) < 1e-9) continue; const double t = cr2(g - p, e) / q, w = cr2(g - p, in) / q; if (t > .01 && w >= -.001 && w <= 1.001) d = std::min(d, t * (s.l[m][j].flat ? .8 : .42)); } } dep[l].push_back(d);
    }
    auto place = [&] { s.in.assign(s.l.size(), {}); for (size_t l = 0; l < s.l.size(); l++) for (size_t i = 0, n = s.l[l].size(); i < n; i++) {
        const size_t p = (i + n - 1) % n; V3 a, b, c, e; E(l, p, a, b); E(l, i, c, e); const V3 u = norm(b - a), v = norm(e - c), nu(-u.y, u.x, 0), nv(-v.y, v.x, 0); const double du = dep[l][p], dv = dep[l][i], k = cr2(nu, nv); V3 q; if (fabs(k) < .05) { const V3 m = norm(nu + nv); q = dot(nu, nv) > 0 ? m * std::min(du, dv) : V3(); } else { q = V3((du * nv.y - dv * nu.y) / k, (nu.x * dv - nv.x * du) / k, 0); if (fabs(k) < .3 && dot(nu, nv) > 0 && std::min(du, dv) > 0) q = norm(nu + nv) * (std::min(du, dv) / std::max(.5, dot(norm(nu + nv), nu))); } const double most = 2.2 * std::max(du, dv), L = len(q); if (L > most && L > 0) q = q * (most / L); s.in[l].push_back(b + q * f[l][i]); } };
    for (int go = 0; go < 40; go++) {   // no room: less deep there, until nothing crosses
        place(); std::vector<R> bad; if (go == 39) { for (auto& k : f) for (double& v : k) v = 0; place(); break; } for (size_t l = 0; l < s.l.size(); l++) for (size_t i = 0, n = s.l[l].size(); i < n; i++) { V3 a, b; E(l, i, a, b); const V3 p = s.in[l][i], q = s.in[l][(i + 1) % n]; if (dot(q - p, b - a) < .12 * dot(b - a, b - a)) { bad.push_back({ l, i }); bad.push_back({ l, (i + 1) % n }); } }
        for (size_t l = 0; l < s.l.size(); l++) for (size_t i = 0, n = s.l[l].size(); i < n; i++) for (size_t m = 0; m < s.l.size(); m++) for (size_t j = 0, c = s.l[m].size(); j < c; j++) { const V3 p = s.in[l][i], q = s.in[l][(i + 1) % n], g = s.in[m][j], h = s.in[m][(j + 1) % c]; V3 a, b; E(m, j, a, b); if ((m > l || (m == l && j > i)) && cCross(p, q, g, h)) for (R r : { R{ l, i }, R{ l, (i + 1) % n }, R{ m, j }, R{ m, (j + 1) % c } }) bad.push_back(r); if (!(m == l && (j == i || (j + 1) % c == i)) && cCross(s.l[l][i].p, p, a, b)) bad.push_back({ l, i }); }
        if (bad.empty()) break; std::set<std::pair<size_t, size_t>> once; for (R r : bad) once.insert({ r.l, r.i }); for (auto& r : once) { double& v = f[r.first][r.second]; v = v > .03 ? v * .72 : 0; }
    }
    s.core.clear(); for (size_t l = 0; l < s.l.size(); l++) { CLoop k = s.l[l]; for (size_t i = 0; i < k.size(); i++) k[i].p = s.in[l][i]; s.core.push_back(k); }
}
static std::vector<Poly> cliffParts(const std::vector<CLoop>& ls) {   // cuts outlines with holes into convex pieces: strips from corner to corner, glued together again where they stay convex
    std::vector<double> xs; for (auto& l : ls) for (auto& s : l) xs.push_back(s.p.x); std::sort(xs.begin(), xs.end()); std::vector<double> x; for (double v : xs) if (x.empty() || v - x.back() > .02) x.push_back(v); std::vector<Poly> r;
    for (size_t k = 0; k + 1 < x.size(); k++) { const double x0 = x[k], x1 = x[k + 1], m = (x0 + x1) * .5; struct Y { double m, a, b; }; std::vector<Y> y; for (auto& l : ls) for (size_t i = 0; i < l.size(); i++) { const V3 a = l[i].p, b = l[(i + 1) % l.size()].p; if ((a.x > m) == (b.x > m)) continue; auto at = [&](double t) { if (fabs(t - a.x) < .021) return a.y; if (fabs(t - b.x) < .021) return b.y; return a.y + (b.y - a.y) * (t - a.x) / (b.x - a.x); }; y.push_back({ a.y + (b.y - a.y) * (m - a.x) / (b.x - a.x), at(x0), at(x1) }); } std::sort(y.begin(), y.end(), [](const Y& a, const Y& b) { return a.m < b.m; });
        for (size_t i = 0; i + 1 < y.size(); i += 2) { Poly p; for (V3 v : { V3(x0, y[i].a, 0), V3(x1, y[i].b, 0), V3(x1, y[i + 1].b, 0), V3(x0, y[i + 1].a, 0) }) if (p.empty() || (len(p.back() - v) > .02 && len(p[0] - v) > .02)) p.push_back(v); if (p.size() > 2 && newell(p).z > .05) r.push_back(p); } }
    auto glue = [](const Poly& A, const Poly& B, Poly& o) { const size_t na = A.size(), nb = B.size(); for (size_t i = 0; i < na; i++) for (size_t j = 0; j < nb; j++) { if (len(A[i] - B[(j + 1) % nb]) > 1e-4 || len(A[(i + 1) % na] - B[j]) > 1e-4) continue; Poly m, c; for (size_t k = 1; k <= na; k++) m.push_back(A[(i + k) % na]); for (size_t k = 2; k < nb; k++) m.push_back(B[(j + k) % nb]); for (size_t k = 0; k < m.size(); k++) { const V3 a = m[(k + m.size() - 1) % m.size()], b = m[k], d = m[(k + 1) % m.size()]; const double s = cr2(norm(b - a), norm(d - b)); if (s < -1e-6) return false; if (s > 1e-6) c.push_back(b); } o = c; return c.size() > 2; } return false; };
    for (bool again = true; again;) { again = false; for (size_t a = 0; a < r.size() && !again; a++) for (size_t b = a + 1; b < r.size() && !again; b++) { Poly o; if (glue(r[a], r[b], o) || glue(r[b], r[a], o)) { r[a] = o; r.erase(r.begin() + b); again = true; } } } return r;
}
static bool cliffMesh(const std::vector<std::vector<V3>>& ring, const std::vector<CLoop>& core, double step, int seed, std::vector<V3>& v, std::vector<std::array<int, 3>>& tri) {   // triangles over an outline that keep all of its points. False if that does not work out
    v.clear(); tri.clear(); std::vector<std::pair<int, int>> rim; for (auto& r : ring) { const int a = (int)v.size(), n = (int)r.size(); for (int i = 0; i < n; i++) { v.push_back(r[i]); rim.push_back({ a + i, a + (i + 1) % n }); } } if (v.size() < 3) return false; V3 lo(1e30, 1e30, 0), hi(-1e30, -1e30, 0); for (V3 p : v) { lo = vmin(lo, p); hi = vmax(hi, p); } if ((hi.x - lo.x) * (hi.y - lo.y) / (step * step) > 6000) return false;
    const size_t nr = v.size(); for (int j = (int)floor(lo.y / step); j <= hi.y / step; j++) for (int i = (int)floor(lo.x / step); i <= hi.x / step; i++) { V3 p((i + (j & 1) * .5 + (cHash(i, j, 1, seed) - .5) * .4) * step, (j + (cHash(i, j, 2, seed) - .5) * .4) * step, 0); if (!cInside(core, p)) continue; bool near_ = false; for (auto& e : rim) near_ |= cFar(p, v[e.first], v[e.second]) < step * .55; if (!near_) v.push_back(p); } (void)nr;
    const int n = (int)v.size(); const double R = std::max(hi.x - lo.x, hi.y - lo.y) * 50 + 1000; const V3 m = (lo + hi) * .5; v.push_back(m + V3(-R, -R, 0)); v.push_back(m + V3(R, -R, 0)); v.push_back(m + V3(0, R, 0)); struct T { int a, b, c; double x, y, r; }; auto make = [&](int a, int b, int c) { const V3 p = v[a], q = v[b] - p, s = v[c] - p; const double d = 2 * cr2(q, s), Q = q.x * q.x + q.y * q.y, S = s.x * s.x + s.y * s.y, x = (s.y * Q - q.y * S) / d, y = (q.x * S - s.x * Q) / d; return T{ a, b, c, p.x + x, p.y + y, x * x + y * y }; }; std::vector<T> ts = { make(n, n + 1, n + 2) };
    for (int i = 0; i < n; i++) { std::map<std::pair<int, int>, int> e; std::vector<T> k; for (auto& t : ts) { const double dx = v[i].x - t.x, dy = v[i].y - t.y; if (dx * dx + dy * dy < t.r * (1 - 1e-9)) { for (auto p : { std::make_pair(t.a, t.b), std::make_pair(t.b, t.c), std::make_pair(t.c, t.a) }) e[p]++; } else k.push_back(t); } for (auto& p : e) if (!e.count({ p.first.second, p.first.first })) { if (fabs(cr2(v[p.first.second] - v[p.first.first], v[i] - v[p.first.first])) < 1e-6) continue; k.push_back(make(p.first.first, p.first.second, i)); } ts.swap(k); }
    v.resize(n); std::map<std::pair<int, int>, int> e; double area = 0, want = 0; for (auto& l : core) for (size_t i = 0; i < l.size(); i++) want += cr2(l[i].p, l[(i + 1) % l.size()].p) * .5; for (auto& t : ts) { if (t.a >= n || t.b >= n || t.c >= n) continue; const V3 c = (v[t.a] + v[t.b] + v[t.c]) * (1 / 3.); const double A = cr2(v[t.b] - v[t.a], v[t.c] - v[t.a]) * .5; if (!cInside(core, c)) continue; if (A < .02) continue; area += A; tri.push_back({ t.a, t.b, t.c }); e[{ t.a, t.b }]++; e[{ t.b, t.c }]++; e[{ t.c, t.a }]++; }
    for (auto& r : rim) if (!e.count(r)) return false; return fabs(area - want) < .5 + want * 1e-4;
}

// ---- brushes ----
struct CliffMk {   // collects the planes of one brush in the axes of the cliff
    const Cliff& c; std::vector<Brush>& bs; std::vector<CliffBit>& ks; V3 in; Brush b;
    void begin(V3 inside) { b = Brush(); in = inside; }
    static FaceTex lay(const PipeTex& x, V3 U, V3 V, double uo, double vo) { FaceTex t; t.mat = x.mat; t.contents = x.contents; t.flags = x.flags; if (x.turn) { t.U = V * x.su; t.uo = vo * x.su + x.ou; t.V = -U * x.sv; t.vo = -uo * x.sv + x.ov; } else { t.U = U * x.su; t.uo = uo * x.su + x.ou; t.V = V * x.sv; t.vo = vo * x.sv + x.ov; } return t; }
    FaceTex tex(int part, V3 n) const {   // from above, or along the wall
        static const PipeTex none; if (part == CP_HID) { PipeTex h = none; h.mat = std::max(0, matFind("tools/nodraw")); h.su = h.sv = 1; V3 s, t; faceAxes(n, s, t); return lay(h, s, t, 0, 0); } const PipeTex& x = c.t[part]; if (fabs(n.z) > .75) return lay(x, V3(1, 0, 0), V3(0, n.z > 0 ? -1 : 1, 0), 0, 0); V3 s = norm(V3(-n.y, n.x, 0)); return lay(x, s, V3(0, 0, -1), 0, 0);
    }
    V3 way(V3 n, V3 on) const { n = norm(n); return dot(n, in - on) > 0 ? -n : n; }
    void plane(V3 n, V3 on, int part, const FaceTex* t = nullptr) {
        if (len(n) < 1e-9) return; n = way(n, on); Face f; f.t = t ? *t : tex(part, n); f.t.U = c.F.dir(f.t.U); f.t.V = c.F.dir(f.t.V); f.t.uo -= dot(f.t.U, c.F.t); f.t.vo -= dot(f.t.V, c.F.t); f.p.n = norm(c.F.dir(n)); f.p.d = dot(f.p.n, c.F.pt(on)); f.t.value = part; b.f.push_back(f);
    }
    bool end() {
        if (!buildBrush(b) || volume(b) < .02) return false; CliffBit k; for (auto& f : b.f) { const int p = f.t.value; k.part.push_back(p); f.t.value = p < CP_COUNT ? c.t[p].value : 0; if (badTex(b, f)) { const int m = f.t.mat, v = f.t.value; const u32 fl = f.t.flags, co = f.t.contents; faceProject(f.t, f.p.n, 1); f.t.mat = m; f.t.value = v; f.t.flags = fl; f.t.contents = co; } } bs.push_back(b); ks.push_back(k); return true;
    }
};
static V3 cAt(V3 p, double z) { return V3(p.x, p.y, z); }
static void cliffPieces(Cliff& c, std::vector<Brush>& bs, std::vector<CliffBit>& ks) {
    bs.clear(); ks.clear(); c.tight = false; if (c.q.empty()) return; CliffOpt o = c.o; std::vector<double> zs; double lo = 1e30, hi = -1e30; auto r64 = [](double v) { return floor(v * 64 + .5) / 64; }; for (auto& q : c.q) for (double z : { r64(q.c.z - q.h.z), r64(q.c.z + q.h.z) }) { zs.push_back(z); lo = std::min(lo, z); hi = std::max(hi, z); } std::sort(zs.begin(), zs.end()); std::vector<double> z; for (double v : zs) if (z.empty() || v - z.back() > .1) z.push_back(v);
    std::vector<CSlab> sl; const double margin = std::max(4., o.depth * .25), D = o.depth + margin, most = o.depth / D; std::vector<CLoop> foot; double quads = 0; for (size_t i = 0; i < c.q.size(); i++) foot.push_back(cliffFoot(c, (int)i));
    for (size_t k = 0; k + 1 < z.size(); k++) { CSlab s; s.z0 = z[k]; s.z1 = z[k + 1]; const double m = (s.z0 + s.z1) * .5; std::vector<CLoop> f; for (size_t i = 0; i < c.q.size(); i++) if (fabs(c.q[i].c.z - m) < c.q[i].h.z) f.push_back(foot[i]); s.l = cliffUnion(f); cliffInset(s, D); for (auto& l : s.l) for (size_t i = 0; i < l.size(); i++) if (!l[i].flat) quads += len(l[(i + 1) % l.size()].p - l[i].p) / o.qw * std::max(1., (s.z1 - s.z0) / o.qh); sl.push_back(s); }
    if (quads > 5000) { const double k = sqrt(quads / 5000); o.qw *= k; o.qh *= k; c.tight = true; }   // more than anybody can use, and too slow to drag around
    auto in01 = [&](V3 p) { return cliffIn(o, p, hi > lo ? (p.z - lo) / (hi - lo) : 0); }; CliffMk mk{ c, bs, ks }; const double qw = o.qw;

    auto capOf = [&](const CSlab& s) { return o.top == CT_FLAT ? 0 : std::min(o.topAmp + 4, (s.z1 - s.z0) * .5); };
    for (auto& s : sl) {   // the walls: where the lines up run, and how they lead into the rock
        std::vector<CWall>& walls = s.w; std::vector<std::vector<V3>>& ring = s.ring; ring.resize(s.l.size());
        for (size_t l = 0; l < s.l.size(); l++) {
            const CLoop& L = s.l[l]; const size_t n = L.size(); size_t s0 = 0; auto bend = [&](size_t i) { const V3 a = norm(L[i].p - L[(i + n - 1) % n].p), b = norm(L[(i + 1) % n].p - L[i].p); return fabs(atan2(cr2(a, b), dot(a, b))) * 180 / DPI; }; for (size_t i = 0; i < n; i++) if (bend(i) > 35 || L[i].flat) { s0 = i; break; } double u = 0; CLoop out[3];
            for (size_t g = 0; g < n; g++) {
                const size_t i = (s0 + g) % n, j = (i + 1) % n; const V3 P0 = L[i].p, P1 = L[j].p, Q0 = s.in[l][i], Q1 = s.in[l][j], d = norm(P1 - P0); const double len_ = len(P1 - P0); const bool soft0 = g && bend(i) <= 35 && !L[(i + n - 1) % n].flat; if (!soft0) u = dot(P0, d);
                CWall w; w.l = l; w.i = i; w.d = d; w.n = V3(d.y, -d.x, 0); w.f0 = L[(i + n - 1) % n].flat; w.f1 = L[j].flat; w.wrap = soft0 || bend(j) <= 35; const double a = dot(Q0 - P0, d), b = -dot(Q1 - P1, d), base = dot(P0, d); std::vector<double> t = { 0 }; if (!(L[i].curve && len_ < 1.6 * qw)) for (double x = (floor(base / qw) + 1) * qw - base; x < len_ - .35 * qw; x += qw) if (x > .35 * qw) t.push_back(x); t.push_back(len_);
                auto zone = [&](double e) { return fabs(e) < 1e-6 ? 0 : e > 0 ? e * 1.25 + .5 : -e * .7; }; double z0 = 0, z1 = len_; if (zone(a) > 0) { z0 = len_; for (double x : t) if (x > 0 && x >= zone(a)) { z0 = x; break; } } if (zone(b) > 0) { z1 = 0; for (size_t k = t.size(); k-- > 0;) if (t[k] < len_ && len_ - t[k] >= zone(b)) { z1 = t[k]; break; } } const bool all = z0 > z1 + 1e-9;
                for (double x : t) { double y = x; if (all) y = a + x / len_ * (len_ - a - b); else if (x < z0) y = a + x / z0 * (z0 - a); else if (x > z1) y = len_ - b - (len_ - x) / (len_ - z1) * (len_ - z1 - b); CCol k; k.P = P0 + d * x; k.Q = Q0 + (Q1 - Q0) * ((y - a) / std::max(1e-9, len_ - a - b)); if (x == 0) k.Q = Q0; if (x == len_) { k.P = P1; k.Q = Q1; } k.u = u + x; w.c.push_back(k); }
                u += len_; for (size_t k = 0; k + 1 < w.c.size(); k++) { ring[l].push_back(L[i].flat ? Q0 + (Q1 - Q0) * (w.c[k].u - w.c[0].u) * (1 / len_) : w.c[k].Q); for (int e = 0; e < 3; e++) { CSide q; q.p = w.c[k].P; if (L[i].flat && k) continue; q.p = q.p + (w.c[k].Q - q.p) * (most * in01(cAt(q.p, e == 0 ? s.z0 : e == 1 ? s.z1 : s.z1 - capOf(s)))); out[e].push_back(q); } } if (!L[i].flat) walls.push_back(w);
            } s.low.push_back(out[0]); s.high.push_back(out[1]); s.rim.push_back(out[2]);
        }
    }

    for (size_t si = 0; si < sl.size(); si++) {
        CSlab& s = sl[si]; const CSlab *over = si + 1 < sl.size() ? &sl[si + 1] : nullptr, *under = si ? &sl[si - 1] : nullptr; auto hides = [](const std::vector<CLoop>& q, const Poly& p) {
            const V3 c = centerOf(p); Poly g; for (V3 v : p) { g.push_back(v + (c - v) * .01); if (!cInside(q, g.back())) return false; } if (!cInside(q, c)) return false;
            for (auto& l : q) for (size_t i = 0; i < l.size(); i++) { const V3 a = l[i].p, b = l[(i + 1) % l.size()].p; for (size_t k = 0; k < g.size(); k++) { const V3 x = g[k], y = g[(k + 1) % g.size()]; if ((cr2(b - a, x - a) > 0) != (cr2(b - a, y - a) > 0) && (cr2(y - x, a - x) > 0) != (cr2(y - x, b - x) > 0)) return false; } } return true;   // no notch of the outline may reach into it
        };   // a side that lies on the rock of the next height all over
        auto topPart = [&](const Poly& p) { return over && hides(over->low, p) ? CP_HID : CP_TOP; }; auto lowPart = [&](const Poly& p) { return !under || s.z0 <= lo + .01 || (hides(under->high, p) && hides(under->rim, p)) ? CP_HID : CP_UNDER; };
        // the shape of the top: how far it is below the cubes. Nothing under what stands on it
        const double T = capOf(s), amp = T > 0 ? T * o.topAmp / (o.topAmp + 4) : 0, zb = s.z1 - T; auto down = [&](V3 p, bool rim) { if (amp <= 0) return 0.; double w = 1; if (over && !over->l.empty()) { if (cInside(over->l, p)) return 0.; double d = 1e30; for (auto& l : over->l) for (size_t i = 0; i < l.size(); i++) d = std::min(d, cFar(p, l[i].p, l[(i + 1) % l.size()].p)); w = std::max(0., std::min(1., (d - 1.3 * qw) / qw)); } const V3 q(p.x, p.y, s.z1); const double n = cFbm(q * (1.6 / o.size), o.seed * 101 + 77, 3), h = o.top == CT_WORN ? (rim ? .25 + .75 * std::max(0., std::min(1., (n - .2) * 1.6)) : 0) : std::max(0., std::min(1., (n - .18) * 1.55)) + (rim ? .15 : 0); return amp * w * std::min(1., h); };

        const std::vector<CWall>& walls = s.w; const std::vector<std::vector<V3>>& ring = s.ring; const int nr = std::max(1, (int)floor((s.z1 - s.z0) / o.qh + .5)); bool cap = false;

        for (int pass = 0; pass < 2; pass++) for (auto& w : walls) {   // first only a look whether the top has a shape at all
            const int nc = (int)w.c.size(); if (!pass) { for (auto& k : w.c) cap |= down(k.P, true) > .05; continue; } const double z1 = cap ? zb : s.z1; std::vector<V3> v((size_t)nc * (nr + 1)); auto same = [&](int a, int b) { return len(w.c[a].Q - w.c[a].P - (w.c[b].Q - w.c[b].P)) < 1e-7; };
            for (int k = 0; k < nc; k++) for (int r = 0; r <= nr; r++) { const CCol& e = w.c[k]; const double dz = (z1 - s.z0) / nr; V3 p = cAt(e.P, r == nr ? z1 : s.z0 + dz * r); if (o.loose && r && r < nr && k && k + 1 < nc && same(k, k - 1) && same(k, k + 1)) { const double g = .56 * std::min(w.c[k + 1].u - e.u, e.u - w.c[k - 1].u); const int hx = (int)floor(p.x + .5), hy = (int)floor(p.y + .5), hz = (int)floor(p.z + .5); p = p + w.d * ((cHash(hx, hy, hz, o.seed + 500) - .5) * g); p.z += (cHash(hx, hy, hz, o.seed + 501) - .5) * .56 * dz; } v[(size_t)k * (nr + 1) + r] = p + (e.Q - e.P) * (most * in01(p)); }
            auto V = [&](int k, int r) { return v[(size_t)k * (nr + 1) + r]; };
            auto paint = [&](V3 n, const V3* p, const double* u) {   // along the wall, from above on steps, across where it looks sideways
                const int part = o.ledge && n.z > .72 ? CP_TOP : CP_ROCK; const PipeTex& x = c.t[part]; const double a = fabs(n.z), b = fabs(dot(n, w.n)); if (a > .75 || (a > .5 && b < .35)) return CliffMk::lay(x, V3(1, 0, 0), V3(0, n.z > 0 ? -1 : 1, 0), 0, 0); if (b < .35) return CliffMk::lay(x, w.n * (dot(n, w.d) > 0 ? -1 : 1), V3(0, 0, -1), 0, 0);
                if (w.wrap && p) { const V3 e1 = p[1] - p[0], e2 = p[2] - p[0]; const double A = dot(e1, e1), B = dot(e1, e2), C = dot(e2, e2), det_ = A * C - B * B, a1 = u[1] - u[0], a2 = u[2] - u[0]; if (det_ > 1e-3) { const V3 U = e1 * ((a1 * C - a2 * B) / det_) + e2 * ((a2 * A - a1 * B) / det_); if (len(U) < 4) return CliffMk::lay(x, U, V3(0, 0, -1), u[0] - dot(U, p[0]), 0); } } return CliffMk::lay(x, w.d, V3(0, 0, -1), w.c[0].u - dot(w.c[0].P, w.d), 0);
            };
            for (int k = 0; k + 1 < nc; k++) {
                const CCol &A = w.c[k], &B = w.c[k + 1]; const V3 da = A.Q - A.P, db = B.Q - B.P; if (len(da) < .05 && len(db) < .05) continue; const V3 bk(-(B.Q.y - A.Q.y), B.Q.x - A.Q.x, 0); const Poly fl = { cAt(V(k, 0), 0), cAt(V(k + 1, 0), 0), cAt(B.Q, 0), cAt(A.Q, 0) }, tp = { cAt(V(k, nr), 0), cAt(V(k + 1, nr), 0), cAt(B.Q, 0), cAt(A.Q, 0) }; const bool fan = len(da - db) > 1e-7; const int e0 = !k && w.f0 ? CP_FLAT : CP_HID, e1 = k + 2 == nc && w.f1 ? CP_FLAT : CP_HID;
                for (int r = 0; r < nr; r++) {
                    const V3 p[4] = { V(k, r), V(k + 1, r), V(k + 1, r + 1), V(k, r + 1) }; const double pu[4] = { A.u, B.u, B.u, A.u }; const V3 inner = cAt((A.Q + B.Q) * .5, (p[0].z + p[2].z) * .5), flat = cross(p[1] - p[0], p[3] - p[0]); const bool one = !w.wrap && fabs(dot(norm(flat), p[2] - p[0])) < .002; const bool turn = len(p[2] - p[0]) > len(p[3] - p[1]);   // the shorter way across
                    for (int t = 0; t < (one ? 1 : 2); t++) {
                        int ix[3]; if (turn) { ix[0] = t ? 1 : 0; ix[1] = t ? 2 : 1; ix[2] = 3; } else { ix[0] = 0; ix[1] = t ? 2 : 1; ix[2] = t ? 3 : 2; } const V3 h[3] = { p[ix[0]], p[ix[1]], p[ix[2]] }; const double hu[3] = { pu[ix[0]], pu[ix[1]], pu[ix[2]] }; const V3 mid = one ? (p[0] + p[1] + p[2] + p[3]) * .25 : (h[0] + h[1] + h[2]) * (1 / 3.); auto has = [&](int a) { return one || ix[0] == a || ix[1] == a || ix[2] == a; }; mk.begin(mid + (da + db) * .01); V3 sn = cross(h[1] - h[0], h[2] - h[0]); if (len(sn) < 1e-6) continue; sn = norm(sn); if (dot(sn, da + db) > 0) sn = -sn; FaceTex ft = paint(sn, h, hu);
                        { const int part = o.ledge && sn.z > .72 ? CP_TOP : CP_ROCK; const V3 keep = mk.in; mk.in = h[0] - sn; mk.plane(sn, h[0], part, &ft); mk.in = keep; } auto side = [&](int a, int b, V3 dir, int part) { if ((fan || (has(a) && has(b))) && len(dir) > 1e-6) mk.plane(fabs(p[a].z - p[b].z) < 1e-9 ? V3(0, 0, 1) : cross(p[b] - p[a], dir), p[a], part); };   // where the lines into the rock spread out, both halves need all four
                        side(0, 1, da + db, r ? CP_HID : lowPart(fl)); side(3, 2, da + db, r + 1 < nr || cap ? CP_HID : topPart(tp)); side(0, 3, da, e0); side(1, 2, db, e1); if (!one) mk.plane(cross(turn ? p[3] - p[1] : p[2] - p[0], da + db), turn ? p[1] : p[0], CP_HID); { const V3 keep = mk.in; mk.in = cAt(A.P + B.P, 0) * .5; const V3 q0 = cAt(A.Q, 0); if (len(bk) > 1e-6) { V3 n = norm(bk); if (dot(n, da + db) < 0) n = -n; mk.in = q0 - n; mk.plane(n, q0, CP_HID); } mk.in = keep; } mk.end();
                    } (void)inner;
                }
                if (!cap) continue; const V3 a = cAt(V(k, nr), 0), b = cAt(V(k + 1, nr), 0); const double ha = down(A.P, true), hb = down(B.P, true); auto inH = [&](V3 q) { return o.top == CT_WORN ? 0 : down(q, false); }; const V3 t4[4] = { cAt(a, s.z1 - ha), cAt(b, s.z1 - hb), cAt(B.Q, s.z1 - inH(B.Q)), cAt(A.Q, s.z1 - inH(A.Q)) };
                for (int t = 0; t < 2; t++) {   // the edge of the top
                    const V3 q[3] = { t4[0], t4[t ? 2 : 1], t4[t ? 3 : 2] }; const Poly g = { cAt(q[0], 0), cAt(q[1], 0), cAt(q[2], 0) }; if (newell(g).z < .05) continue; V3 n = norm(cross(q[1] - q[0], q[2] - q[0])); mk.begin(cAt(centerOf(g), zb + .01)); mk.plane(n, q[0], over && hides(over->low, g) ? CP_HID : n.z > .5 ? CP_TOP : CP_ROCK); mk.plane(V3(0, 0, -1), V3(0, 0, zb), CP_HID); for (int e = 0; e < 3; e++) { const V3 x = g[e], y = g[(e + 1) % 3]; const int part = !t && e == 0 ? CP_ROCK : !t && e == 1 ? e1 : t && e == 2 ? e0 : CP_HID; const V3 en(y.y - x.y, x.x - y.x, 0); if (part == CP_ROCK) { FaceTex ft = CliffMk::lay(c.t[CP_ROCK], w.d, V3(0, 0, -1), w.c[0].u - dot(w.c[0].P, w.d), 0); mk.plane(en, x, part, &ft); } else mk.plane(en, x, part); } mk.end();
                }
            }
        }

        // the middle
        auto rimPart = [&](V3 a, V3 b) { const V3 m = (a + b) * .5, d = norm(b - a); for (auto& l : s.core) for (size_t i = 0; i < l.size(); i++) if (l[i].flat) { const V3 x = l[i].p, y = l[(i + 1) % l.size()].p; if (cFar(m, x, y) < .02 && fabs(cr2(d, norm(y - x))) < .01) return (int)CP_FLAT; } return (int)CP_HID; };
        auto column = [&](const Poly& p, double z0, double z1, bool low, int top, const V3* h) { mk.begin(cAt(centerOf(p), z0 + .01)); mk.plane(V3(0, 0, -1), V3(0, 0, z0), low ? lowPart(p) : (int)CP_HID); if (h) { const V3 n = norm(cross(h[1] - h[0], h[2] - h[0])); mk.plane(n, h[0], top); } else mk.plane(V3(0, 0, 1), V3(0, 0, z1), top); for (size_t i = 0; i < p.size(); i++) { const V3 a = p[i], b = p[(i + 1) % p.size()]; mk.plane(V3(b.y - a.y, a.x - b.x, 0), a, rimPart(a, b)); } mk.end(); };
        std::vector<V3> mv; std::vector<std::array<int, 3>> tri; bool any = false; const bool mesh = cap && o.top == CT_ROUGH && cliffMesh(ring, s.core, qw, o.seed, mv, tri); std::vector<double> mh; if (mesh) for (V3 p : mv) { mh.push_back(down(p, false)); any |= mh.back() > .01; } if (cap && o.top == CT_ROUGH && !mesh) LOG("cliff: the top could not be meshed, %d corners", (int)ring.size());
        for (auto& p : cliffParts(s.core)) column(p, s.z0, mesh ? zb : s.z1, true, mesh ? (int)CP_HID : topPart(p), nullptr); if (mesh) for (auto& t : tri) { const Poly p = { mv[t[0]], mv[t[1]], mv[t[2]] }; const V3 h[3] = { cAt(p[0], s.z1 - mh[t[0]]), cAt(p[1], s.z1 - mh[t[1]]), cAt(p[2], s.z1 - mh[t[2]]) }; column(p, zb, s.z1, false, topPart(p), h); }
    }
}
static std::string cliffSays(const Cliff& c) { int b = 0, i = 0; for (auto& q : c.q) (q.shape ? i : b)++; std::string s = std::to_string(b) + (b == 1 ? " cube" : " cubes"); if (i) s += ", " + std::to_string(i) + (i == 1 ? " bend" : " bends"); return s; }
static int cliffTris(const Cliff& c) { int n = 0; for (size_t i = 0; i < c.made.size() && i < c.bits.size(); i++) for (size_t k = 0; k < c.bits[i].part.size() && k < c.made[i]->f.size(); k++) if (c.bits[i].part[k] < CP_COUNT) n += (int)c.made[i]->f[k].idx.size() - 2; return n; }

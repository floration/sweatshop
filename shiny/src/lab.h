// lab.h - the cut lab: a generator that turns an outline, a crown, a pavilion and a few angles into a real faceted solid,
// and a place to look at it in any material and any light. Nothing here costs money or touches the save.
#pragma once
#include "stations.h"
#include "freecut.h"

// ---------------------------------------------------------------- the generator
enum { OL_ROUND, OL_PEAR, OL_MARQ, OL_CUSH, OL_RECT, OL_OCT, OL_TRI, OL_HEX, OL_KITE, NOUT };
static const char* OL_NAME[NOUT] = { "Round", "Pear", "Marquise", "Cushion", "Square", "Octagon", "Triangle", "Hexagon", "Kite" };
enum { FS_BRIL, FS_STEP, FS_SINGLE, FS_CHECK, FS_DOME, NFS };   // as a pavilion the last one is a flat back
static const char* CR_NAME[NFS] = { "Brilliant", "Step", "Single", "Checkerboard", "Rose dome" };
static const char* PV_NAME[NFS] = { "Brilliant", "Step", "Single", "Checkerboard", "Flat back" };
struct CutSpec { int outline, crown, pav, n, rows; float ratio, ca, pa, table, girdle; int free; Pocket pk; };   // pk: a hollow inside, see pocket.h. angles in degrees from the girdle; table and girdle as a share of the width. free: 0, or which free cut (g_free, counted from 1); then the two angles bend it and the rest is ignored
struct LabStone { Stone s; std::vector<Poly> P; vec3 mid; float w, zlo, zhi; int sides, rows; float g[4] = { 0, 0, 0, 0 }; Hole h; };   // w: half the width. g: its grooves, see freecut.h. h: its hollow, if any

struct Outline {   // the stone seen from above, as points; facets are laid against it by asking how far it reaches in a direction
    std::vector<vec2> p; std::vector<float> nu; bool curved;
    float h(float az) const { float c = cosf(az), s = sinf(az), m = -9; for (const vec2& q : p) m = tmax(m, q.x * c + q.y * s); return m; }
    void sub(std::vector<float>& o, int m, float off) const { o.clear(); size_t K = nu.size(); for (size_t k = 0; k < K; k++) { float a = nu[k], b = k + 1 < K ? nu[k + 1] : nu[0] + TAU; for (int j = 0; j < m; j++) o.push_back(a + (b - a) * (j + off) / m); } }   // m directions between each pair of sides
};
static Outline makeOutline(int kind, float L) {
    Outline o; o.curved = true; auto add = [&](float x, float y) { o.p.push_back(V2(x, y)); }; const int S = 120;
    if (kind == OL_ROUND) for (int i = 0; i < S; i++) add(L * cosf(i * TAU / S), sinf(i * TAU / S));
    if (kind == OL_CUSH) for (int i = 0; i < S; i++) { float c = cosf(i * TAU / S), s = sinf(i * TAU / S); add(L * (c < 0 ? -1 : 1) * powf(fabsf(c), .62f), (s < 0 ? -1 : 1) * powf(fabsf(s), .62f)); }
    if (kind == OL_MARQ || kind == OL_PEAR) { float T = kind == OL_MARQ ? tmax(L, 1.45f) : tmax(2 * L - 1, 1.35f), r = (1 + T * T) * .5f; for (int i = 0; i <= 40; i++) { float x = T * i / 40, y = sqrtf(tmax(0.f, r * r - x * x)) - (r - 1); add(x, y); add(x, -y); if (kind == OL_MARQ) { add(-x, y); add(-x, -y); } else { float a = PI * .5f * (1 + 2.f * i / 40); add(cosf(a), sinf(a)); } } }
    if (kind == OL_TRI) { for (int k = 0; k < 3; k++) { float a = k * TAU / 3, c = cosf(a), s = sinf(a); for (int i = 0; i <= 20; i++) { float t = i / 10.f - 1, u = t * 1.0825f, v = .625f + .19f * (1 - t * t); add((c * v - s * u) * L, s * v + c * u); } o.nu.push_back(atan2f(s, c / L)); } }
    if (kind == OL_RECT) { o.curved = false; add(L, -1); add(L, 1); add(-L, 1); add(-L, -1); }
    if (kind == OL_OCT) { o.curved = false; const float c = .42f; add(L, -1 + c); add(L, 1 - c); add(L - c, 1); add(c - L, 1); add(-L, 1 - c); add(-L, c - 1); add(c - L, -1); add(L - c, -1); }
    if (kind == OL_HEX) { o.curved = false; for (int i = 0; i < 6; i++) add(1.1547f * L * cosf(i * PI / 3), 1.1547f * sinf(i * PI / 3)); }
    if (kind == OL_KITE) { o.curved = false; add(1.25f * L, 0); add(-.25f * L, 1); add(-.85f * L, 0); add(-.25f * L, -1); }
    if (!o.curved) for (size_t i = 0; i < o.p.size(); i++) { vec2 a = o.p[i], b = o.p[(i + 1) % o.p.size()]; o.nu.push_back(atan2f(a.x - b.x, b.y - a.y)); }
    if (o.nu.empty()) o.nu.push_back(0); for (float& a : o.nu) { a = fmodf(a + TAU * 2, TAU); if (a > TAU - 1e-4f) a = 0; } std::sort(o.nu.begin(), o.nu.end());
    // same area whatever the shape, so stones compare fairly on a wall
    float R = 0, area = 0; const int Q = 180; std::vector<vec2> hull; for (int i = 0; i < Q; i++) { float a = i * TAU / Q; vec2 best = o.p[0]; float m = -9; for (const vec2& q : o.p) { float d = q.x * cosf(a) + q.y * sinf(a); if (d > m) { m = d; best = q; } } hull.push_back(best); R = tmax(R, m); }
    for (int i = 0; i < Q; i++) { vec2 a = hull[i], b = hull[(i + 1) % Q]; area += (a.x * b.y - a.y * b.x) * .5f; } float k = tmin(1 / sqrtf(tmax(area, .1f) / PI), 1.35f / R); for (vec2& q : o.p) { q.x *= k; q.y *= k; } return o;
}
static const float FREE_CA = 34, FREE_PA = 41;   // where the two angle sliders stand for an unbent free cut
static LabStone buildSolid(const CutSpec& c, int mat) {
    if (c.free > 0 && c.free <= (int)g_free.size()) { LabStone L; const FreeCut& f = g_free[c.free - 1]; float k = 1; bool ok = freeStone(f, mat, c.ca - FREE_CA, c.pa - FREE_PA, L.s, L.P, k); for (int i = 1; i <= 20 && !ok; i++) ok = freeStone(f, mat, (c.ca - FREE_CA) * (1 - i / 20.f), (c.pa - FREE_PA) * (1 - i / 20.f), L.s, L.P, k);   // bent too far to be a stone: stop at the last one that is
        memcpy(L.g, f.g, sizeof L.g); prune(L.s); buildPolys(L.s, L.P); L.sides = f.sym; L.rows = 1; L.w = 9; vec3 lo = V(9, 9, 9), hi = V(-9, -9, -9); for (int i = 0; i < 24; i++) { float a = i * PI / 12, m = -9; for (auto& p : L.P) for (vec3 v : p.p) m = tmax(m, v.x * cosf(a) + v.y * sinf(a)); L.w = tmin(L.w, m); } for (auto& p : L.P) for (vec3 v : p.p) { lo = V(tmin(lo.x, v.x), tmin(lo.y, v.y), tmin(lo.z, v.z)); hi = V(tmax(hi.x, v.x), tmax(hi.y, v.y), tmax(hi.z, v.z)); } L.mid = (lo + hi) * .5f; L.zlo = lo.z; L.zhi = hi.z; return L; }
    LabStone out; Outline o = makeOutline(c.outline, c.ratio); int K = (int)o.nu.size(), m = clampi((c.n + K / 2) / K, 1, 12), rows = clampi(c.rows, 1, 5); bool dense = true; struct Pl { vec3 n; float d; }; std::vector<Pl> pl; std::vector<float> az, mains; float w = 9;
    o.sub(mains, tmax(m, 8 / K), 0); for (float a : mains) w = tmin(w, o.h(a)); auto T = [](float deg) { return tanf(deg * PI / 180); }; const float g = tmax(.004f, c.girdle * w);
    while (true) {   // the renderer takes 96 facets: if a design asks for more, thin it out until it fits
        pl.clear(); auto add = [&](int side, float ang, float a, float rho, float z) { Facet f = { a, rho, z }; Pl q = { facetN(side, ang, a), facetD(side, ang, f) }; for (const Pl& e : pl) if (dot(e.n, q.n) > .999999f && fabsf(e.d - q.d) < 1e-3f) return; pl.push_back(q); };   // never the same facet twice
        o.sub(az, o.curved ? 2 * m * ((16 + 2 * m * K - 1) / (2 * m * K)) : 1, o.curved ? .5f : 0); for (float a : az) add(0, 90, a, o.h(a), 0);
        int m2 = dense ? 2 * m : m; const float tw = (1 - c.table) * w; float ztab = g;
        for (int side = -1; side <= 1; side += 2) {
            const int st = side < 0 ? c.pav : c.crown; const float A = side < 0 ? c.pa : c.ca;
            if (st == FS_BRIL || st == FS_SINGLE) {
                // on a long stone the pavilion facets at the ends lie flatter so they still meet near the middle: that is where bow ties come from
                auto slope = [&](float h) { return side < 0 ? T(A) * powf(w / h, .6f) : T(A); }; auto deg = [](float t) { return atanf(t) * 180 / PI; }; o.sub(az, m, 0); for (float a : az) { float h = o.h(a); add(side, deg(slope(h)), a, h, g); }
                if (st == FS_BRIL) { float f = side < 0 ? .25f : c.table + (1 - c.table) * .45f; std::vector<float> M = az; o.sub(az, 2 * m, .5f); for (size_t i = 0; i < az.size(); i++) {   // halves: tilted so each meets the ridge between two mains a set way in
                    size_t j = i / 2; float a0 = M[j], a1 = j + 1 < M.size() ? M[j + 1] : M[0] + TAU, dl = a1 - a0, am = i & 1 ? a1 : a0, hm = o.h(am), hh = o.h(az[i]) * .985f, r = f * o.h((a0 + a1) * .5f); float den = hh - r * cosf(dl * .25f), k = den > .02f ? (hm - r * cosf(dl * .5f)) / den : 1.5f; add(side, deg(slope(hm) * clampf(k, 1.015f, 1.6f)), az[i], hh, g); } }
                ztab = g + tw * T(A);
            }
            if (st == FS_STEP) { o.sub(az, m, 0); float z = g, span = side < 0 ? w : tw; for (int j = 0; j < rows; j++) { float a = side < 0 ? lerpf(tmin(74.f, A + 8 * (rows - 1)), A, rows > 1 ? j / (rows - 1.f) : 1) : clampf(A + 8 * ((rows - 1) * .5f - j), 6, 70), in = span * j / rows; for (float q : az) add(side, a, q, o.h(q) - in, z); z += span / rows * T(a); } ztab = z; }
            if (st == FS_CHECK) { float z = g, span = side < 0 ? w : tw; for (int j = 0; j < rows; j++) { float t = rows > 1 ? j / (rows - 1.f) : 1, a = side < 0 ? tmin(74.f, lerpf(A + 13, A, t)) : clampf(lerpf(A + 9, A - 11, t), 6, 70), in = span * j / rows; o.sub(az, m2, j & 1 ? .5f : 0); for (float q : az) add(side, a, q, o.h(q) - in, z); z += span / rows * T(a); } ztab = z; }
            if (st == FS_DOME && side < 0) add(-1, 0, 0, 0, g + .03f);
            if (st == FS_DOME && side > 0) { static const float ST[4] = { 0, .28f, .66f, 1 }, AN[3] = { 1.45f, .85f, .36f }; float z = g; for (int j = 0; j < 3; j++) { float a = tmin(72.f, A * AN[j]); o.sub(az, j ? m : m2, j & 1 ? .5f : 0); for (float q : az) add(1, a, q, o.h(q) - ST[j] * w, z); z += (ST[j + 1] - ST[j]) * w * T(a); } }
        }
        if (c.crown != FS_DOME) add(1, 0, 0, 0, ztab);
        size_t want = pl.size() + (c.crown == FS_BRIL ? m * K : 0); if (want > (size_t)MAXPL) { if (dense && (c.crown == FS_CHECK || c.pav == FS_CHECK || c.crown == FS_DOME)) dense = false; else if (rows > 1 && (c.crown == FS_STEP || c.crown == FS_CHECK || c.pav == FS_STEP || c.pav == FS_CHECK)) rows--; else if (m > 1) m--; else break; continue; }
        if (c.crown == FS_BRIL) {   // stars: shave the corners of the table, wherever they landed
            Stone t = {}; for (auto& q : pl) addPlane(t, q.n, q.d, 0); const int id = t.n - 1; std::vector<vec3> tp; vec3 n = plN(t, id), ct = n * t.pl[id][3]; tp = { ct + V(5, 5, 0), ct + V(-5, 5, 0), ct + V(-5, -5, 0), ct + V(5, -5, 0) }; for (int j = 0; j < id && tp.size() > 2; j++) clipPoly(tp, plN(t, j), t.pl[j][3] + 1e-6f);
            if (tp.size() > 2) { o.sub(az, m, .5f); for (float a : az) { float s = -9; for (vec3 v : tp) s = tmax(s, v.x * cosf(a) + v.y * sinf(a)); add(1, c.ca * .65f, a, s * .945f, ztab); } }
        }
        break;
    }
    out.s = Stone(); out.s.species = mat; for (auto& q : pl) addPlane(out.s, q.n, q.d, 0); prune(out.s); buildPolys(out.s, out.P); out.w = w; out.sides = m * K; out.rows = rows;
    vec3 lo = V(9, 9, 9), hi = V(-9, -9, -9); for (auto& p : out.P) for (vec3 v : p.p) { lo = V(tmin(lo.x, v.x), tmin(lo.y, v.y), tmin(lo.z, v.z)); hi = V(tmax(hi.x, v.x), tmax(hi.y, v.y), tmax(hi.z, v.z)); } out.mid = (lo + hi) * .5f; out.zlo = lo.z; out.zhi = hi.z; return out;
}
static LabStone buildCut(const CutSpec& c, int mat) { LabStone L = buildSolid(c, mat); L.h = makeHole(L.s, c.pk); return L; }

// ---------------------------------------------------------------- the simulator: rays straight down through the table
static bool bend(vec3 I, vec3 N, float e, vec3& o) { float c = -dot(N, I), k = 1 - e * e * (1 - c * c); if (k < 0) return false; o = I * e + N * (e * c - sqrtf(k)); return true; }
static float reflected(float ci, float ct, float n) { float a = (n * ci - ct) / (n * ci + ct), b = (ci - n * ct) / (ci + n * ct); return .5f * (a * a + b * b); }   // Fresnel: the share a facet keeps in, from the two cosines
struct RayPath { std::vector<vec3> p; vec3 out; float up; bool hit, window; };   // up: how much of it left through the top; out: where the strongest upward part went
static int nearFacet(const Stone& s, vec3 p, vec3 d, float& t) { t = 1e9f; int h = -1; for (int i = 0; i < s.n; i++) { float dn = dot(plN(s, i), d); if (dn > 1e-6f) { float q = tmax(0.f, (s.pl[i][3] - dot(plN(s, i), p)) / dn); if (q < t) { t = q; h = i; } } } return h; }
static void hollowPath(const Stone& s, const Hole& H, vec3 p, vec3 d, float n, const float* g, float lam, RayPath& r) {   // for the diagram: only the stronger way at each wall, until it first gets out
    bool in = false; const float nm = lam * 1000; for (int i = 0; i < 40; i++) { float t, x, x1; vec3 m, o; auto flip = [&](vec3 N) { d = d - N * (2 * dot(d, N)); };
        if (in) { holeWall(H, p, d, true, t, m); p += d * t; r.p.push_back(p); if (!snell(d, m * -1.f, H.ng / n, o)) flip(m); else { d = o; in = false; } continue; }
        int h = nearFacet(s, p, d, t); if (h < 0) return; if (H.kind == PK_GRID) { if (holeSpan(H, p, d, x, x1)) { vec3 hn; float mu = holeGrid(H, d * n, nm, hn); if (mu * (x1 - x) > .7f) { p += d * (x + tmin(.7f / mu, x1 - x)); r.p.push_back(p); flip(hn); continue; } } }
        else if (holeWall(H, p, d, false, x, m) && x < t) { p += d * x; r.p.push_back(p); if (H.kind == PK_GAP) { if (holeFilm(dot(d, m), fabsf(n), H.ng, H.nm, nm) > .5f) flip(m); } else if (!snell(d, m * -1.f, n / H.ng, o) || stays(dot(d, m), dot(o, m), n / H.ng) > .5f) flip(m); else { d = o; in = true; } continue; }
        p += d * t; r.p.push_back(p); vec3 N = plN(s, h); if (passFacet(d, N * -1.f, n, groove(g, N) * lam, o)) { r.p.push_back(p + o * .26f); r.out = o; return; } flip(N); }
}
static RayPath traceStone(const Stone& s, vec3 p, vec3 d, float n, bool keep = false, const float* g = 0, float lam = .589f, const Hole* H = 0) {   // lam: wavelength in microns, which only grooves care about
    RayPath r; r.up = 0; r.hit = r.window = false; r.out = V(0, 0, 0); float t0 = -1e9f, t1 = 1e9f, best = 0; int in = -1; for (int i = 0; i < s.n; i++) { vec3 N = plN(s, i); float dn = dot(N, d), q = s.pl[i][3] - dot(N, p); if (fabsf(dn) < 1e-7f) { if (q < 0) return r; continue; } float t = q / dn; if (dn < 0) { if (t > t0) { t0 = t; in = i; } } else t1 = tmin(t1, t); }
    if (in < 0 || t0 > t1) return r; vec3 o; if (keep) r.p.push_back(p); p += d * t0; if (!passFacet(d, plN(s, in), 1 / n, groove(g, plN(s, in)) * (lam / n), o)) return r; r.hit = true; d = o; float a = 1; if (keep) r.p.push_back(p);
    if (H && H->kind) { if (keep) { hollowPath(s, *H, p, d, n, g, lam, r); return r; } float thru = 0; hollowGo(*H, p, d, 1, .02f, 0, lam, [&](vec3 q, vec3 e, float& t) { return nearFacet(s, q, e, t); }, [&](int i) { return plN(s, i); }, [&](int i) { return groove(g, plN(s, i)) * lam; }, [&](vec3) { return n; }, [&](vec3 w, float e, int b) { if (w.z > .15f) { r.up += e; if (e > best) { best = e; r.out = w; } } else if (b == 0) thru += e; }); r.window = thru > .4f; return r; }
    for (int b = 0; b < 24 && a > .02f; b++) { float t = 1e9f; int h = -1; for (int i = 0; i < s.n; i++) { float dn = dot(plN(s, i), d); if (dn > 1e-6f) { float q = tmax(0.f, (s.pl[i][3] - dot(plN(s, i), p)) / dn); if (q < t) { t = q; h = i; } } } if (h < 0) break; p += d * t; vec3 N = plN(s, h); if (keep) r.p.push_back(p);
        if (passFacet(d, -N, n, groove(g, N) * lam, o)) { float R = reflected(fabsf(dot(d, N)), fabsf(dot(o, N)), fabsf(n)), e = a * (1 - R); if (o.z > .15f) { r.up += e; if (e > best) { best = e; r.out = o; } } else if (b == 0) r.window = true; if (keep) { r.p.push_back(p + o * .26f); r.out = o; return r; } a *= R; } d = d - N * (2 * dot(d, N)); }
    return r;
}
struct LabStat { float ret, win, fire, carat, depth, crit; int facets; };
static float stoneVolume(const LabStone& L) { float v = 0; for (auto& p : L.P) v += polyArea(p) * L.s.pl[p.id][3] / 3; return v; }
static LabStat measureStone(const LabStone& L, int G = 22, bool fire = true) {
    LabStat r = { 0, 0, 0, 0, 0, 0, (int)L.P.size() }; const Species& g = GEMS[L.s.species]; int cnt = 0, fc = 0; for (int y = 0; y < G; y++) for (int x = 0; x < G; x++) { vec3 d = norm(V(.05f, .03f, -1)), p = V(((x + .5f) / G * 2 - 1) * 1.4f, ((y + .5f) / G * 2 - 1) * 1.4f, 0) - d * 4; RayPath a = traceStone(L.s, p, d, g.n, false, L.g, .589f, &L.h); if (!a.hit) continue; cnt++; r.ret += a.up; r.win += a.window;
        if (fire) { RayPath q = traceStone(L.s, p, d, g.n - g.disp * .5f, false, L.g, .6867f, &L.h), b = traceStone(L.s, p, d, g.n + g.disp * .5f, false, L.g, .4308f, &L.h); if (q.up > .3f && b.up > .3f) { r.fire += tmin(25.f, acosf(clampf(dot(q.out, b.out), -1, 1)) * 180 / PI); fc++; } } }
    if (cnt) { r.ret = r.ret / cnt * 100; r.win = r.win / cnt * 100; } if (fc) r.fire /= fc; r.crit = fabsf(g.n) > 1 ? asinf(1 / fabsf(g.n)) * 180 / PI : 90; if (opaque(L.s.species)) r.ret = r.win = r.fire = 0; r.depth = (L.zhi - L.zlo) / (2 * L.w) * 100; float k = 3.25f / L.w; r.carat = tmax(0.f, stoneVolume(L) - L.h.vol) * k * k * k * DENSITY[L.s.species] / 200; return r;
}

// ---------------------------------------------------------------- cuts to start from
struct Preset { const char* name; CutSpec c; const char* fact; };   // the pavilion angle here is an offset from what suits the material
static const Preset PRE[] = {
    { "Round brilliant", { OL_ROUND, FS_BRIL, FS_BRIL, 8, 1, 1, 34, 0, .56f, .035f }, "Fifty-seven facets, tuned for a century to throw light back." },
    { "Old mine",        { OL_CUSH, FS_BRIL, FS_BRIL, 8, 1, 1, 41, 2, .42f, .03f }, "High crown, small table. Cut by eye for candlelight." },
    { "Rose cut",        { OL_ROUND, FS_DOME, FS_DOME, 6, 1, 1, 34, 0, .5f, .03f }, "Flat back, domed top. You look into it, not at it." },
    { "Single cut",      { OL_ROUND, FS_SINGLE, FS_SINGLE, 8, 1, 1, 35, 0, .58f, .035f }, "Eight and eight. What tiny diamonds get." },
    { "Oval",            { OL_ROUND, FS_BRIL, FS_BRIL, 8, 1, 1.4f, 35, 1, .56f, .035f }, "A stretched round. Watch for the bow tie." },
    { "Pear",            { OL_PEAR, FS_BRIL, FS_BRIL, 8, 1, 1.45f, 35, 1, .56f, .035f }, "Half oval, half marquise. Point toward the hand, always." },
    { "Marquise",        { OL_MARQ, FS_BRIL, FS_BRIL, 8, 1, 1.9f, 35, 1, .55f, .035f }, "Looks biggest for its weight." },
    { "Cushion",         { OL_CUSH, FS_BRIL, FS_BRIL, 8, 1, 1.12f, 35, 0, .57f, .035f }, "A pillow with facets on." },
    { "Princess",        { OL_RECT, FS_BRIL, FS_BRIL, 8, 1, 1, 33, 1, .66f, .025f }, "A square brilliant. Mind the corners." },
    { "Radiant",         { OL_OCT, FS_BRIL, FS_BRIL, 8, 1, 1.25f, 34, 0, .62f, .03f }, "Emerald outline, brilliant insides." },
    { "Emerald cut",     { OL_OCT, FS_STEP, FS_STEP, 8, 3, 1.4f, 34, 0, .58f, .03f }, "A hall of mirrors. Hides nothing." },
    { "Asscher",         { OL_OCT, FS_STEP, FS_STEP, 8, 3, 1, 38, 2, .46f, .03f }, "Square steps, high crown, 1902." },
    { "Baguette",        { OL_RECT, FS_STEP, FS_STEP, 4, 2, 2.1f, 32, 0, .62f, .03f }, "The small stones beside the big one." },
    { "Trilliant",       { OL_TRI, FS_BRIL, FS_BRIL, 6, 1, 1, 32, -1, .62f, .03f }, "Three sides, loud." },
    { "Portuguese",      { OL_ROUND, FS_CHECK, FS_CHECK, 8, 3, 1, 33, -1, .40f, .03f }, "Rows and rows of little lozenges." },
    { "Checkerboard",    { OL_CUSH, FS_CHECK, FS_STEP, 8, 3, 1.15f, 26, 1, .26f, .035f }, "A quilted top over stepped sides." },
    { "Mixed cut",       { OL_ROUND, FS_BRIL, FS_STEP, 8, 3, 1.25f, 36, 0, .55f, .035f }, "Brilliant above, steps below. Most sapphires wear this." },
    { "Kite",            { OL_KITE, FS_STEP, FS_BRIL, 8, 2, 1.1f, 32, 1, .55f, .03f }, "Four sides, two of them longer." },
    { "Wildfire",        { OL_ROUND, FS_BRIL, FS_BRIL, 8, 1, 1, FREE_CA, 0, .56f, .035f, 1 }, "Made for synthetic rutile by a search, not a person. Grooves as fine as a wave of light fan the colors out. Nobody could really cut it." },
};
static const int NPRE = sizeof PRE / sizeof PRE[0], WILD = 18;   // WILD: where Wildfire is
static float cutValue(const CutSpec& c, int mat, int G) { LabStat q = measureStone(buildCut(c, mat), G, false); return q.ret - .5f * q.win; }
static CutSpec presetFor(int i, int mat) {   // a preset is recut for each material, as a cutter would: the usual angle unless another nearby is clearly better
    static signed char off[NPRE][NMAT]; static bool known[NPRE][NMAT]; CutSpec c = PRE[i].c; c.pa += GEMS[mat].pav; if (c.free && GEMS[mat].disp == .280f) return c;   // rutile, of any color, is what the free cut was made for
    if (!known[i][mat]) { static const int TRY[10] = { 0, -4, -2, 2, 4, 6, 8, -6, -9, -12 }; float best = -999; for (int k = 0; k < 10; k++) { CutSpec t = c; t.pa += TRY[k]; float v = cutValue(t, mat, 14) - 1.5f * abs(TRY[k]); if (v > best) { best = v; off[i][mat] = (signed char)TRY[k]; } } known[i][mat] = true; }
    c.pa += off[i][mat]; return c;
}

// ---------------------------------------------------------------- the room
enum { LM_ONE, LM_CUTS, LM_MATS, LM_TABLE };
enum { TV_ALL, TV_IN, TV_OUT, TV_WIPE };   // the table view: everything, only the light coming in, only what the stone does with it, or a line to drag between the first two
static struct Lab { int tview; float laz, lel, wipe; bool init, dirty, turn, drag; int from, mode, pre, mat, light, slide, view, page; CutSpec c; LabStone st; LabStat q; float spin, tip, tipT, zoom, zoomT; int seek; CutSpec best, keep; float bestV, rays, calm, patience; } LB;
static std::vector<LabStone> g_wall; static std::vector<LabStat> g_wallQ; static int g_wallKey = -1;
static const int NLIGHT = 5, SHELF = 32; static const char* LIGHTS[NLIGHT] = { "Workshop", "Daylight", "Candles", "Light map", "Black light" }; static const int NSHELF = 3; static const char* SHELVES[NSHELF] = { "Stones", "Curiosities", "Lab grown" }; static int g_shelf;   // which 32 materials are on show; the last shelf may hold fewer
static CutSpec withPocket(CutSpec c) { const bool own = LB.pre >= 0 && PRE[LB.pre].c.pk.kind; if (!own && !c.pk.kind) c.pk = LB.c.pk; return c; }   // your pocket goes along into the next cut, unless either cut has one of its own
static void takeCut(int i, int mat) { LB.c = withPocket(presetFor(i, mat)); LB.pre = i; LB.dirty = true; }
static int shelfCount() { return tmin(SHELF, NMAT - g_shelf * SHELF); }
static_assert(NMAT > SHELF * (NSHELF - 1) && NMAT <= SHELF * NSHELF, "materials must fit the shelves");
static float seekValue(const CutSpec& c, int mat) { return cutValue(c, mat, 18); }
static const int SEEK_A = 14 * 7, SEEK_B = 5 * 5;
static bool seekStep(CutSpec& best, float& bestV, const CutSpec& from, int mat, int i) {   // one try of the search for the best angles: a coarse sweep, then a close look round the winner. False when finished
    static CutSpec mid; if (i == 0) { best = from; bestV = seekValue(from, mat); } if (i == SEEK_A) mid = best; if (i >= SEEK_A + SEEK_B) return false; CutSpec c = i < SEEK_A ? from : mid; if (i < SEEK_A) { c.pa = 30 + (i % 14) * 2.f; c.ca = 22 + (i / 14) * 4.f; } else { int k = i - SEEK_A; c.pa += (k % 5 - 2) * .7f; c.ca += (k / 5 - 2) * 1.2f; } float v = seekValue(c, mat); if (v > bestV) { bestV = v; best = c; } return true;
}
static void labOpen(int from) { LB.from = from; if (!LB.init) { LB.init = true; LB.mat = 12; LB.pre = 0; LB.c = presetFor(0, 12); LB.turn = true; LB.tip = LB.tipT = -.35f; LB.zoom = LB.zoomT = 1; LB.seek = -1; LB.laz = 2.5f; LB.lel = 46; LB.wipe = .5f; } LB.slide = -1; LB.drag = false; LB.dirty = true; }
static bool slider(int id, float x, float y, float w, const char* label, const char* val, float& v, float lo, float hi, float step) {
    U.textf(x, y, 11, 0, DIM, "%s", label); U.textf(x + w, y, 12, 2, CREAM, "%s", val); float by = y + 25; if (I.x >= x - 6 && I.x < x + w + 6 && I.y >= y + 12 && I.y < y + 38) { g_uiHot = true; if (I.lh) LB.slide = id; } bool on = LB.slide == id; float t = clampf((v - lo) / (hi - lo), 0, 1); U.box(x, by - 2.5f, w, 5, 2.5f, C(0, 0, 0, .5f)); U.box(x, by - 2.5f, tmax(5.f, w * t), 5, 2.5f, fade(BRASS, .8f)); U.disc(x + w * t, by, on ? 9.f : 7.5f, on ? CREAM : BRASS);
    if (!on) return false; float n = lo + (hi - lo) * clampf((I.x - x) / w, 0, 1); n = clampf(floorf(n / step + .5f) * step, lo, hi); if (fabsf(n - v) < step * .25f) return false; v = n; return true;
}
static void drawLab(const LabStone& s, const X3& m, float size) {   // the stone, and the grooves of each facet beside its plane
    size_t at = F.gems.size(); drawStoneP(F, s.s, s.P, m, size); if (s.h.kind) { const Hole& h = s.h; F.gems[at].fx[3] = (float)h.kind; auto put = [&](vec3 v, float w) { for (float x : { v.x, v.y, v.z, w }) F.planes.push_back(x); }; put(h.c, h.r); put(V((float)h.n, h.nm, (float)h.fill), h.ng); put(h.ax, 0); put(h.e1, 0); for (int i = 0; i < h.n; i++) { put(V(h.pl[i][0], h.pl[i][1], h.pl[i][2]), h.pl[i][3]); put(V(0, 0, 0), 0); } }
    if (s.g[0] == 0 && s.g[2] == 0) return; float* p = &F.planes[(size_t)F.gems[at].info[1] * 8]; for (int i = 0; i < s.s.n; i++) { vec3 g = groove(s.g, plN(s.s, i)); p[i * 8 + 5] = g.x; p[i * 8 + 6] = g.y; p[i * 8 + 7] = g.z; }
}
static void labStone(const LabStone& s, float px, float py, float size, float spin, float tip) {   // a stone facing the viewer at a place on the screen, then turned
    float k = len(F.cam) * F.ty / 450; vec3 pos = F.r * ((px - U.W / 2) * k) + F.u * ((450 - py) * k), z = norm(F.cam - pos), x = norm(cross(F.u, z)), y = cross(z, x); X3 B = { x, y, z, V(0, 0, 0) }, m = xmul(B, xmul(xrx(tip), xrz(spin))); m.p = pos - m.dir(s.mid) * size;
    size_t at = F.gems.size(); drawLab(s, m, size); if (LB.light == 3) { GemInst& g = F.gems[at]; g.ab[0] = g.ab[1] = g.ab[2] = 0; g.info[2] = 0; if (!opaque(s.s.species)) g.fx[0] = 0; }   // the light map ignores the color of the stone
}
static void tableStone(const LabStone& s, float size, float spin, float tip) {   // the stone hanging over the squared paper, its top toward the ceiling and a little toward you
    float far2 = 0; for (auto& p : s.P) for (vec3 v : p.p) far2 = tmax(far2, len(v - s.mid)); size *= tmin(1.f, 1.15f / tmax(far2, .1f)); X3 B = { V(1, 0, 0), V(0, 0, -1), V(0, 1, 0), V(0, 0, 0) }, m = xmul(B, xmul(xrx(-tip), xrz(spin))); m.p = V(0, .10f + size * tmin(far2, 1.15f), 0) - m.dir(s.mid) * size; drawLab(s, m, size);
}
static vec3 lampDir() { float e = LB.lel * PI / 180; return V(cosf(e) * cosf(LB.laz), sinf(e), cosf(e) * sinf(LB.laz)); }
static Col spectral(float nm) { float r = 0, g = 0, b = 0; if (nm < 440) { r = (440 - nm) / 60; b = 1; } else if (nm < 490) { g = (nm - 440) / 50; b = 1; } else if (nm < 510) { g = 1; b = (510 - nm) / 20; } else if (nm < 580) { r = (nm - 510) / 70; g = 1; } else if (nm < 645) { r = 1; g = (645 - nm) / 65; } else r = 1; float k = nm < 420 ? .45f + .55f * (nm - 380) / 40 : nm > 690 ? .45f + .55f * (740 - nm) / 50 : 1; return C(tmin(1.f, r * k + .10f), tmin(1.f, g * k + .10f), tmin(1.f, b * k + .10f)); }
static float g_budX, g_budY; static bool g_bud;
static void labBudget() {   // what the photons have been doing, counted as they go: the light that hits the stone, and where each part of it ends up
    const float x = g_budX, w = 254, h = 62; float y = g_budY; double in = 0, sum[Renderer::TROWS] = {}, top = 0; for (int r = 0; r < Renderer::TROWS; r++) for (int b = 0; b < Renderer::TBINS; b++) { sum[r] += R.tally[r][b]; if (r == 0 || r == 5) top = tmax(top, R.tally[r][b]); } in = sum[0];
    for (int g = 0; g < 2; g++) { U.textf(x, y, 11, 0, DIM, g ? "Light landing around it" : "Light coming in"); y += 18; U.box(x, y, w, h, 4, C(0, 0, 0, .35f)); if (in > 0) for (int b = 0; b < Renderer::TBINS; b++) { float v = (float)(R.tally[g ? 5 : 0][b] / top) * (h - 5), bw = w / Renderer::TBINS; if (v > .4f) U.box(x + b * bw + 1, y + h - 1 - v, bw - 1.4f, v, 1, spectral(380 + (b + .5f) * 11.25f)); } y += h + 9; }
    static const char* N[4] = { "Lands on things nearby", "Goes off into the room", "Soaks into the stone", "Only glanced off it" }; const Col CL[4] = { CREAM, C(.50f, .66f, .74f), RUST, DIM }; float bx = x; U.box(x, y, w, 9, 3, C(0, 0, 0, .35f)); if (in > 0) for (int i = 0; i < 3; i++) { float bw = (float)(sum[i + 1] / in) * w; if (bw > .5f) U.box(bx, y, bw, 9, 1, CL[i]); bx += bw; } y += 18;
    for (int i = 0; i < 4; i++) { if (i < 3) U.box(x, y + 1, 9, 9, 2, CL[i]); U.textf(x + 16, y, 11.5f, 0, i < 3 ? CREAM : DIM, "%s", N[i]); if (in > 0) U.textf(x + w, y, 12.5f, 2, i < 3 ? CREAM : DIM, "%.0f%%", sum[i + 1] / in * 100); y += 21; }
}
static void tableView(float mx) {
    static const char* VN[4] = { "Everything", "Light coming in", "Stone's light", "Compare" }; for (int i = 0; i < 4; i++) if (button(mx - 260 + i * 132, 92, 124, 32, VN[i], true, LB.tview == i)) LB.tview = i;
    // a little plan of the table to push the lamp around on: the middle is straight overhead, the rim is low
    const float cx = mx - 424, cy = 626, r = 46; float d = sqrtf((I.x - cx) * (I.x - cx) + (I.y - cy) * (I.y - cy)); if (d < r + 10) { g_uiHot = true; if (I.lh) LB.slide = 20; } if (LB.slide == 20) { if (d > 2) LB.laz = atan2f(I.y - cy, I.x - cx); LB.lel = 82 - 60 * tmin(d / r, 1.f); }
    U.disc(cx, cy, r + 7, C(.03f, .045f, .043f, .85f)); U.ring(cx, cy, r + 7, 1.2f, fade(BRASS, .7f)); U.box(cx - 5, cy - 5, 10, 10, 3, fade(CREAM, .6f)); const float k = (82 - LB.lel) / 60 * r, lx = cx + cosf(LB.laz) * k, ly = cy + sinf(LB.laz) * k; U.line(lx, ly, cx, cy, 1.4f, fade(WARN, .7f)); U.disc(lx, ly, 14, fade(WARN, .25f)); U.disc(lx, ly, LB.slide == 20 ? 9.f : 7.5f, WARN); U.box(cx - 60, cy + r + 11, 120, 21, 6, C(.03f, .045f, .043f, .85f)); U.textf(cx, cy + r + 16, 11, 1, CREAM, "Drag the lamp");
    if (LB.tview == TV_WIPE) { const float half = mx - 340; float sx = mx + (LB.wipe * 2 - 1) * half; if (fabsf(I.x - sx) < 14 && I.y > 134 && I.y < 700) { g_uiHot = true; if (I.lh) LB.slide = 21; } if (LB.slide == 21) { LB.wipe = clampf((I.x - mx) / half * .5f + .5f, .04f, .96f); sx = mx + (LB.wipe * 2 - 1) * half; } U.line(sx, 140, sx, 700, 2, CREAM); U.disc(sx, 420, 12, CREAM); U.tri(V2(sx - 8, 420), V2(sx - 2, 415), V2(sx - 2, 425), INK); U.tri(V2(sx + 8, 420), V2(sx + 2, 415), V2(sx + 2, 425), INK);
        for (int i = 0; i < 2; i++) { const char* t = i ? "With the stone" : "Light coming in"; float tw = Ui::width(t, 12) + 18, tx = i ? sx + 8 : sx - 8 - tw; U.box(tx, 138, tw, 24, 6, C(.03f, .045f, .043f, .85f)); U.textf(tx + 9, 144, 12, 0, CREAM, "%s", t); } F.split = sx * U.s; }
    F.lamp = lampDir(); F.lampDist = LB.light == 1 ? 60.f : 12.f; F.view = LB.tview == TV_WIPE ? TV_ALL : LB.tview;
}
static void wire(const LabStone& s, float cx, float cy, float k, int view) {   // 0 crown from above, 1 pavilion from below, 2 from the side
    Col c = C(.93f, .88f, .76f, .75f); for (auto& p : s.P) { vec3 n = plN(s.s, p.id); if (view == 0 ? n.z < .01f : view == 1 ? n.z > -.01f : n.y > .01f) continue; for (size_t i = 0; i < p.p.size(); i++) { vec3 a = p.p[i] - s.mid, b = p.p[(i + 1) % p.p.size()] - s.mid; if (view == 2) U.line(cx + a.x * k, cy - a.z * k, cx + b.x * k, cy - b.z * k, 1.1f, c); else { float f = view ? -1.f : 1.f; U.line(cx + a.x * k * f, cy - a.y * k, cx + b.x * k * f, cy - b.y * k, 1.1f, c); } } }
    const Hole& h = s.h; if (!h.kind) return; const Col ic = C(.45f, .74f, .86f, .95f); auto at = [&](vec3 v) { v = v - s.mid; return view == 2 ? V2(cx + v.x * k, cy - v.z * k) : V2(cx + v.x * k * (view ? -1.f : 1.f), cy - v.y * k); }; auto seg = [&](vec3 a, vec3 b) { vec2 p = at(a), q = at(b); U.line(p.x, p.y, q.x, q.y, 1.2f, ic); }; const vec3 e2 = cross(h.ax, h.e1);
    if (h.kind == PK_BUBBLE || h.kind == PK_GRID) { vec2 p = at(h.c); U.ring(p.x, p.y, h.r * k, 1.3f, ic); if (h.kind == PK_GRID) for (int y = -3; y <= 3; y++) for (int x = -3; x <= 3; x++) if (x * x + y * y < 12) U.disc(p.x + x * h.r * k * .26f, p.y + y * h.r * k * .26f, 1.1f, ic); }
    if (h.kind == PK_GAP) for (int i = 0; i < 28; i++) { auto e = [&](int j) { float a = j * TAU / 28; return h.c + (h.e1 * cosf(a) + e2 * sinf(a)) * h.r; }; seg(e(i), e(i + 1)); }
    if (h.kind == PK_FACET) { const int N = h.n / 2; const float R = h.r / cosf(PI / N), a0 = atan2f(-h.e1.x, h.e1.y); for (int i = 0; i < N; i++) { auto e = [&](int j) { float a = a0 + (j + .5f) * TAU / N; return h.c + V(cosf(a), sinf(a), 0) * R; }; seg(e(i), e(i + 1)); if (view != 1) seg(e(i), h.c + V(0, 0, h.top)); if (view) seg(e(i), h.c - V(0, 0, h.bot)); } }
}
static void lightPath(const LabStone& s, float cx, float cy, float k) {   // three rays straight down: green comes back to you, red falls out
    static const float X[3] = { -.62f, -.22f, .42f }; for (int i = 0; i < 3; i++) { RayPath r = traceStone(s.s, V(X[i] * s.w, .013f, s.zhi + .55f), V(0, 0, -1), GEMS[s.s.species].n, true, s.g, .589f, &s.h); if (r.p.size() < 3) continue; Col c = r.out.z > .15f ? GOOD : BAD; for (size_t j = 0; j + 1 < r.p.size(); j++) { vec3 a = r.p[j] - s.mid, b = r.p[j + 1] - s.mid; U.line(cx + a.x * k, cy - a.z * k, cx + b.x * k, cy - b.z * k, 1.7f, c); } }
}
static void surprise() {
    CutSpec c = {}; c.outline = rndi(NOUT); c.crown = rndi(NFS); c.pav = rndi(10) == 0 ? FS_DOME : rndi(4); c.n = 5 + rndi(6); if (c.outline == OL_MARQ || c.outline == OL_CUSH) c.n = 8 + 2 * rndi(2); c.rows = 2 + rndi(3); c.ratio = rndi(2) ? 1.f : 1 + rndi(16) * .05f; c.ca = (float)(24 + rndi(19)); c.pa = GEMS[LB.mat].pav + (float)(rndi(9) - 3); c.table = .30f + rndi(9) * .05f; c.girdle = .02f + rndi(4) * .01f; c.pk = LB.c.pk; LB.c = c; LB.pre = -1; LB.seek = -1; LB.dirty = true;
}
static void labPanelInside() {   // the other page of the left panel: a hollow in the stone
    static const char* ABOUT[NPK] = { "A solid stone. Put something in it, or rather nothing.", "A round bubble. From inside the stone its wall is a mirror for any light that comes in at a slant.", "A hollow with flat walls: a second stone made of nothing, reflecting from the inside.", "Two walls far closer together than a hair is thick. Some colors fit the gap and cross it, others are sent back, like a soap film.", "Billions of tiny holes in rows, the way opal is built. Each set of rows mirrors one pure color, and which one depends on the tilt." };
    static const char* GAS[NGAS] = { "Nothing at all in it: light goes at full speed.", "Air bends light so little that it looks the same as vacuum.", "Neon with current through it, red-orange.", "Argon with current through it, violet.", "Xenon with current through it, pale blue." };
    float x = 34, w = 264, y = 62; int d; CutSpec& c = LB.c; Pocket& k = c.pk; bool ch = false; char b[48]; if ((d = stepper(x, y, w, "INSIDE THE STONE", PK_NAME[k.kind]))) { const int f = k.fill; k = pocketOf((k.kind + d + NPK) % NPK); k.fill = f; if (k.kind == PK_GAP || k.kind == PK_GRID) k.fill = tmin(f, (int)GAS_AIR); if (!k.kind) k = Pocket(); ch = true; } y += 60;
    const bool thin = k.kind == PK_GAP || k.kind == PK_GRID; if (k.kind) { const int n = thin ? 2 : NGAS; if ((d = stepper(x, y, w, "FILLED WITH", GAS_NAME[k.fill]))) { k.fill = (k.fill + d + n) % n; ch = true; } y += 64;
        snprintf(b, sizeof b, "%d%% of what fits", (int)(k.size * 100 + .5f)); ch |= slider(30, x, y, w, "Size", b, k.size, .05f, 1, .01f); y += 42; snprintf(b, sizeof b, "%+d%%", (int)floorf(k.z * 100 + .5f)); ch |= slider(31, x, y, w, "Height in the stone", b, k.z, -1, 1, .02f); y += 42; }
    if (k.kind == PK_FACET) { float f = (float)k.sides; snprintf(b, sizeof b, "%d", k.sides); if (slider(32, x, y, w, "Sides", b, f, 3, 12, 1)) { k.sides = (int)f; ch = true; } y += 42; snprintf(b, sizeof b, "%.0f^", k.up); ch |= slider(33, x, y, w, "Upper slope", b, k.up, 4, 80, 1); y += 42; snprintf(b, sizeof b, "%.0f^", k.dn); ch |= slider(34, x, y, w, "Lower slope", b, k.dn, 4, 80, 1); y += 42; }
    if (thin) { snprintf(b, sizeof b, "%.0f nm", k.nm); ch |= slider(35, x, y, w, k.kind == PK_GAP ? "Gap" : "From hole to hole", b, k.nm, k.kind == PK_GAP ? 10.f : 80.f, k.kind == PK_GAP ? 1500.f : 320.f, k.kind == PK_GAP ? 10.f : 2.f); y += 42; snprintf(b, sizeof b, "%.0f^", k.tilt); ch |= slider(36, x, y, w, "Tilt", b, k.tilt, 0, 85, 1); y += 42; }
    if (k.kind > PK_BUBBLE) { snprintf(b, sizeof b, "%.0f^", k.twist); ch |= slider(37, x, y, w, "Twist", b, k.twist, 0, 180, 1); y += 42; } y += 8;
    y = U.para(x, y, w, ABOUT[k.kind], 12, 19, CREAM) + 10; if (k.kind) y = U.para(x, y, w, GAS[k.fill], 12, 19, CREAM) + 10; if (opaque(LB.mat)) y = U.para(x, y, w, "No light gets into this material, so you will not see it.", 12, 19, WARN) + 10; else if (k.kind && !LB.st.h.kind) U.para(x, y, w, "There is no room for it at this height.", 12, 19, WARN);
    if (k.kind && button(x, 832, w, 36, "Make it solid again")) { k = Pocket(); ch = true; } if (ch) { if (LB.pre >= 0 && PRE[LB.pre].c.pk.kind) LB.pre = -1; LB.dirty = true; LB.seek = -1; }
}
static void labPanelCut() {
    float x = 34, w = 264, y = 56; int d; U.panel(16, 16, 300, 868); for (int i = 0; i < 2; i++) if (button(x + i * 135, 27, 129, 25, i ? "Inside" : "Outside", true, LB.page == i)) LB.page = i; if (LB.page) { labPanelInside(); return; } CutSpec& c = LB.c; bool mine = false;
    if ((d = stepper(x, y, w, "START FROM", LB.pre < 0 ? "Your own" : PRE[LB.pre].name))) { takeCut(LB.pre < 0 ? (d > 0 ? 0 : NPRE - 1) : (LB.pre + d + NPRE) % NPRE, LB.mat); LB.seek = -1; } y += 56;
    if ((d = stepper(x, y, w, "OUTLINE", c.outline == OL_ROUND && c.ratio > 1.02f ? "Oval" : c.outline == OL_RECT && c.ratio > 1.02f ? "Rectangle" : OL_NAME[c.outline]))) { c.outline = (c.outline + d + NOUT) % NOUT; mine = true; } y += 56;
    const bool fr = c.free != 0; if ((d = stepper(x, y, w, "CROWN, THE TOP", fr ? "Grooved" : CR_NAME[c.crown]))) { c.crown = (c.crown + d + NFS) % NFS; mine = true; } y += 56; if ((d = stepper(x, y, w, "PAVILION, UNDERNEATH", fr ? "Grooved" : PV_NAME[c.pav]))) { c.pav = (c.pav + d + NFS) % NFS; mine = true; } y += 64;
    char b[32]; float f = (float)c.n; snprintf(b, sizeof b, "%d", LB.st.sides); if (slider(0, x, y, w, "Sides", b, f, 3, 12, 1)) { c.n = (int)f; mine = true; } y += 42; f = (float)c.rows; bool rowed = c.crown == FS_STEP || c.crown == FS_CHECK || c.pav == FS_STEP || c.pav == FS_CHECK; if (rowed) snprintf(b, sizeof b, "%d", LB.st.rows); else snprintf(b, sizeof b, "steps only"); if (slider(1, x, y, w, "Rows", b, f, 1, 5, 1)) { c.rows = (int)f; mine = true; } y += 42;
    snprintf(b, sizeof b, "%.2f", c.ratio); mine |= slider(2, x, y, w, "Length", b, c.ratio, 1, 2.2f, .05f); y += 42; if (fr) snprintf(b, sizeof b, "none"); else snprintf(b, sizeof b, "%d%%", (int)(c.table * 100 + .5f)); mine |= slider(3, x, y, w, "Table size", b, c.table, .2f, .85f, .01f); y += 42; bool bent = false; snprintf(b, sizeof b, "%.1f^", c.ca); bent |= slider(4, x, y, w, "Crown angle", b, c.ca, 10, 55, .5f); y += 42;
    snprintf(b, sizeof b, "%.1f^", c.pa); bent |= slider(5, x, y, w, "Pavilion angle", b, c.pa, 25, 60, .5f); y += 42; if (fr) snprintf(b, sizeof b, "none"); else snprintf(b, sizeof b, "%.1f%%", c.girdle * 100); mine |= slider(6, x, y, w, "Girdle", b, c.girdle, .005f, .15f, .005f); y += 48; if (mine) c.free = 0; if (mine || bent) { /* a free cut can be bent by its two angles; touch anything else and it becomes an ordinary cut */ LB.pre = -1; LB.dirty = true; LB.seek = -1; }
    if (button(x, y, w, 40, LB.seek >= 0 ? "Searching..." : "Find the best angles", LB.seek < 0 && !opaque(LB.mat))) { LB.seek = 0; LB.keep = c; } y += 48; if (button(x, y, w, 40, "Surprise me", true, true)) surprise(); y += 54;
    if (LB.pre >= 0) U.para(x, y, w, PRE[LB.pre].fact, 12, 19, CREAM); else if (c.free) U.para(x, y, w, "Wildfire, with its angles changed. Grooves and all.", 12, 19, CREAM); else { snprintf(b, sizeof b, "%s", CR_NAME[c.crown]); char t[160]; snprintf(t, sizeof t, "%s top over a %s, %d facets.", b, c.pav == FS_DOME ? "flat back" : (std::string(PV_NAME[c.pav]) + " pavilion").c_str(), LB.q.facets); U.para(x, y, w, t, 12, 19, CREAM); }
}
static void labPanelStone() {
    float X = U.W - 306, x = X + 18, w = 254, y = 60; U.panel(X, 16, 290, 868); U.title(X + 145, 32, "The stone", 18); int show = LB.mat; const float cell = w / 8; for (int k = 0; k < NSHELF; k++) if (button(x + k * (w + 5) / NSHELF, y, (w + 5) / NSHELF - 5, 26, SHELVES[k], true, g_shelf == k)) g_shelf = k; y += 32; for (int k = 0; k < shelfCount(); k++) { const int i = g_shelf * SHELF + k; float cx = x + (k % 8 + .5f) * cell, cy = y + (k / 8 + .5f) * cell; bool in = fabsf(I.x - cx) < cell / 2 && fabsf(I.y - cy) < cell / 2; vec3 t = GEMS[i].tint; if (in) { g_uiHot = true; show = i; if (I.lh) { LB.mat = i; LB.dirty = true; LB.seek = -1; A.play(S_CLICK, .3f); } } if (i == LB.mat) U.ring(cx, cy, 15, 2, CREAM); U.disc(cx, cy, in ? 12.f : 10.5f, C(t.x, t.y, t.z)); const MatFx& fx = fxOf(i); if (fx.kind >= FX_CHANGE && fx.kind <= FX_PLEO) U.disc(cx + 3.5f, cy + 3.5f, 5, C(fx.c2.x, fx.c2.y, fx.c2.z)); U.disc(cx - 3, cy - 3, 2.6f, C(1, 1, 1, .65f)); }
    y += 4 * cell + 8; const Species& g = GEMS[show]; U.textf(x, y, 17, 0, BRASS, "%s", g.name); y += 27; U.para(x, y, w, g.fact, 12, 18, CREAM); y += 58; const LabStat& q = LB.q; const Species& m = GEMS[LB.mat];
    auto row = [&](const char* a, Col c, const char* f, float v) { char b[40]; snprintf(b, sizeof b, f, v); U.textf(x, y, 12, 0, DIM, "%s", a); U.textf(x + w, y, 13, 2, c, "%s", b); y += 24; };
    if (opaque(LB.mat)) { static const char* N[5] = { "Light returned", "See straight through", "Colors spread by", "Bends light, n", "Traps light past" }; for (int i = 0; i < 5; i++) row(N[i], DIM, i ? "-" : "none gets in", 0); }
    else { row("Light returned", q.ret >= 75 ? GOOD : q.ret >= 45 ? WARN : BAD, "%.0f%%", q.ret); row("See straight through", q.win <= 10 ? GOOD : q.win <= 35 ? WARN : BAD, "%.0f%%", q.win); row("Colors spread by", CREAM, "%.1f^", q.fire); const float sp = fxOf(LB.mat).split; if (sp != 0) { char two[40]; snprintf(two, sizeof two, "%.2f, %.2f", m.n, m.n + sp); row("Bends light twice", CREAM, two, 0); } else row("Bends light, n", CREAM, "%.3f", m.n); row("Traps light past", CREAM, fabsf(m.n) > 1 ? "%.1f^" : "never", q.crit); } row("Facets, with the girdle", CREAM, "%.0f", (float)q.facets); row("Depth to width", CREAM, "%.0f%%", q.depth); row("Weight, 6.5 mm wide", CREAM, "%.2f ct", q.carat);
    y += 8; U.line(x, y, x + w, y, 1, fade(BRASS, .4f)); y += 16; if (LB.mode == LM_TABLE) { g_budX = x; g_budY = y - 4; g_bud = true; labBudget(); return; } const LabStone& s = LB.st; float ext = 0; for (auto& p : s.P) for (vec3 v : p.p) ext = tmax(ext, tmax(fabsf(v.x - s.mid.x), fabsf(v.y - s.mid.y))); float k = 56 / tmax(ext, .1f); wire(s, x + 62, y + 58, k, 0); wire(s, x + w - 62, y + 58, k, 1); U.textf(x + 62, y + 122, 10, 1, DIM, "Top"); U.textf(x + w - 62, y + 122, 10, 1, DIM, "Bottom"); y += 146;
    float hs = tmin(196 / tmax(ext * 2, .1f), 112 / tmax(s.zhi - s.zlo, .1f)), cy = y + 107; wire(s, x + w / 2, cy, hs, 2); if (!opaque(LB.mat)) lightPath(s, x + w / 2, cy, hs); U.textf(x + w / 2, 862, 10, 1, DIM, opaque(LB.mat) ? "Light stops at the surface." : "Green comes back. Red leaks out.");
}
static void labScreen() {
    g_bud = false; const bool tab = LB.mode == LM_TABLE; if (tab && LB.light == 3) LB.light = 0; F.light = LB.light; if (tab) setCam(V(0, 5.0f, 7.2f), V(0, .42f, -.15f), 2 * atanf(tanf(16 * PI / 180) / clampf(LB.zoom, .8f, 3.2f)) * 180 / PI); else setCam(V(0, 4.6f, 4.6f), V(0, 0, 0), 28); if (!I.l) { LB.slide = -1; LB.drag = false; } const float mx = U.W / 2; const bool one = LB.mode == LM_ONE || tab; const float half = mx - 330;
    if (LB.seek >= 0) { for (int i = 0; i < (LB.keep.pk.kind ? 2 : 5); i++) if (!seekStep(LB.best, LB.bestV, LB.keep, LB.mat, LB.seek++)) { LB.seek = -1; break; } if (LB.pre < 0 || LB.best.pa != LB.c.pa || LB.best.ca != LB.c.ca) { LB.c = LB.best; LB.pre = LB.pre >= 0 && LB.best.pa == LB.keep.pa && LB.best.ca == LB.keep.ca ? LB.pre : -1; LB.dirty = true; } }
    if (LB.dirty) { LB.st = buildCut(LB.c, LB.mat); LB.q = measureStone(LB.st); LB.dirty = false; g_wallKey = -1; }
    // turning it over
    bool stage = one ? fabsf(I.x - mx) < half && I.y < 730 : I.y > 100 && I.y < 770; if (I.lh && stage && one && !g_uiPress && LB.slide < 0) LB.drag = true; if (LB.drag) { LB.spin += I.dx * .008f; LB.tipT += I.dy * .008f; LB.tip = LB.tipT; } if (stage && I.wh && one) LB.zoomT = clampf(LB.zoomT * powf(1.12f, (float)I.wh), .45f, 3.2f); LB.zoom = damp(LB.zoom, LB.zoomT, 10, DT); LB.tip = damp(LB.tip, LB.tipT, 6, DT); if (fabsf(LB.zoom - LB.zoomT) < 1e-3f) LB.zoom = LB.zoomT; if (fabsf(LB.tip - LB.tipT) < 1e-3f) LB.tip = LB.tipT; if (LB.turn && !LB.drag) LB.spin += DT * .22f; float rock = LB.turn && !LB.drag ? .16f * sinf(GT * .8f) : 0;
    if (one) { float far2 = 0; if (tab) tableStone(LB.st, .62f, LB.spin, LB.tip + rock); else { for (auto& p : LB.st.P) for (vec3 v : p.p) far2 = tmax(far2, len(v - LB.st.mid)); labStone(LB.st, mx, 400, LB.zoom * tmin(1.f, 1.03f / tmax(far2, .1f)), LB.spin, LB.tip + rock); }
        if (LB.light != 3) {   // the traced stone: as many rays as this graphics card can keep up with, and more by the frame while it holds still
            const float most = (F.gemRays <= 1 ? 16.f : F.gemRays <= 3 ? 40.f : 96.f) * tmin(1.f, 810000.f / ((float)R.H * R.H)); 
            LB.calm -= DT; if (DT > .024f) { LB.rays *= .8f; LB.patience = clampf(LB.patience * 2, 1, 30); LB.calm = LB.patience; } else if (LB.calm <= 0) LB.rays *= 1.03f;   // after a slow frame, wait longer and longer before asking for more
            LB.rays = clampf(LB.rays, 4, tmax(4.f, most)); F.real = (int)LB.rays; F.gem.clear(); if (tab) { F.photons = F.real * 16384; tableView(mx); }
            if (LB.turn || LB.drag) U.textf(mx, 722, 11, 1, DIM, "Stop it turning and the light keeps getting finer."); else if (R.accRays > 0) U.textf(mx, 722, 11, 1, DIM, "%d light rays through every point", (int)R.accRays); }
        labPanelCut(); labPanelStone(); U.title(mx, 26, "Cut lab", 26); static const char* HOLLOWED[NPK] = { "", ", with a bubble in it", ", with a faceted hole in it", ", with a thin gap in it", ", with a tiny grid in it" }; U.textf(mx, 64, 13, 1, CREAM, "%s in %s%s", LB.pre < 0 ? "Your own cut" : PRE[LB.pre].name, GEMS[LB.mat].name, HOLLOWED[LB.st.h.kind]); }
    else {
        const bool cuts = LB.mode == LM_CUTS; if (!cuts) for (int k = 0; k < NSHELF; k++) if (button(mx + 200 + k * 138, 57, 130, 30, SHELVES[k], true, g_shelf == k)) g_shelf = k; int n = cuts ? NPRE : shelfCount(), cols = cuts ? 7 : 8, rows = (n + cols - 1) / cols; const int first = cuts ? 0 : g_shelf * SHELF, key = cuts ? 1000 + LB.mat : 1 + g_shelf; if (key != g_wallKey) { g_wallKey = key; g_wall.clear(); g_wallQ.clear(); for (int i = 0; i < n; i++) { LabStone s; if (cuts) s = buildCut(withPocket(presetFor(i, LB.mat)), LB.mat); else { s = LB.st; s.s.species = first + i; } g_wallQ.push_back(measureStone(s, 22, false)); g_wall.push_back(s); } }
        U.title(mx, 14, cuts ? "Every cut" : "Every material", 22); int d; if (cuts) { if ((d = stepper(mx - 170, 38, 340, "", GEMS[LB.mat].name))) { LB.mat = (LB.mat + d + NMAT) % NMAT; g_shelf = LB.mat / SHELF; LB.dirty = true; } } else if ((d = stepper(mx - 170, 38, 340, "", LB.pre < 0 ? "Your own cut" : PRE[LB.pre].name))) takeCut(LB.pre < 0 ? 0 : (LB.pre + d + NPRE) % NPRE, LB.mat);
        float gw = tmin(U.W - 40, 1560.f), x0 = mx - gw / 2, cw = gw / cols, ch = 664.f / rows, sz = tmin(cw / 2.75f, (ch - 34) / 2.62f) * len(F.cam) * F.ty / 450; for (int i = 0; i < n && i < (int)g_wall.size(); i++) { float x = x0 + (i % cols) * cw, y = 98 + (i / cols) * ch; bool in = I.x >= x && I.x < x + cw && I.y >= y && I.y < y + ch; if (in) { g_uiHot = true; U.frame(x + 4, y + 2, cw - 8, ch - 4, 10, 1.4f, fade(BRASS, .8f)); if (I.lh) { if (cuts) takeCut(i, LB.mat); else LB.mat = first + i; LB.mode = LM_ONE; LB.dirty = true; LB.seek = -1; A.play(S_CLICK, .3f); } }
            labStone(g_wall[i], x + cw / 2, y + (ch - 30) / 2 + 4, in ? sz * 1.08f : sz, LB.spin, -.35f + rock); const char* nm = cuts ? PRE[i].name : GEMS[first + i].name; float fs = 12.5f; if (opaque(g_wall[i].s.species)) { U.textf(x + cw / 2, y + ch - 23, fs, 1, CREAM, "%s", nm); continue; } while (Ui::width(nm, fs) > cw - 58 && fs > 8) fs -= .5f; float tw = Ui::width(nm, fs) + 38, tx = x + cw / 2 - tw / 2; U.textf(tx, y + ch - 23, fs, 0, CREAM, "%s", nm); U.textf(tx + tw, y + ch - 22, 11, 2, scoreCol(g_wallQ[i].ret + 5), "%.0f%%", g_wallQ[i].ret); }
    }
    // the switches along the bottom
    float bw = 124, g = 8, x = mx - (bw * 4 + g * 3) / 2; if (one) { if (button(x, 742, bw, 34, "Face up")) { LB.tipT = 0; } if (button(x + bw + g, 742, bw, 34, "From the side")) LB.tipT = -PI / 2; if (button(x + 2 * (bw + g), 742, bw, 34, "Underneath")) LB.tipT = PI; if (button(x + 3 * (bw + g), 742, bw, 34, LB.turn ? "Stop turning" : "Keep turning")) LB.turn = !LB.turn; }
    const float lw = (bw * 4 + g * 3 - g * (NLIGHT - 1)) / NLIGHT; for (int i = 0; i < NLIGHT; i++) if (button(x + i * (lw + g), 786, lw, 34, LIGHTS[i], !tab || i != 3, LB.light == i)) LB.light = i;
    static const char* MN[4] = { "One stone", "On the table", "Every cut", "Every material" }; static const int MM[4] = { LM_ONE, LM_TABLE, LM_CUTS, LM_MATS }; for (int i = 0; i < 4; i++) if (button(x + i * (lw + g), 830, lw, 40, MN[i], MM[i] != LM_TABLE || g_quiet || R.canTable, LB.mode == MM[i])) { LB.mode = MM[i]; LB.seek = -1; g_wallKey = -1; } if (button(x + 4 * (lw + g), 830, lw, 40, "Leave") || g_hit[VK_ESCAPE]) { g_hit[VK_ESCAPE] = false; LB.seek = -1; go(LB.from); }
    if (LB.light == 3) U.textf(mx, one ? 724 : 80, 11, 1, DIM, "Red: strong light from above. Green: low light. Blue: your own reflection. Black: leaks.");
}

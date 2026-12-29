// poly.h - materials and convex pieces. Everything breakable is a set of convex polyhedra; cracks are planes that really cut them.
#pragma once
#include "base.h"

enum MatId {
    M_GLASS, M_PAPER, M_CERAMIC, M_TERRA, M_SOIL, M_LEAF, M_WOOD, M_LACQUER, M_PLASTIC, M_PAINT, M_STEEL, M_RUBBER, M_BRICK, M_CONCRETE, M_PLASTER,
    M_SHINGLE, M_SIDING, M_FABRIC, M_ALU, M_PCB, M_CRT, M_FLOOR, M_LIGHT, M_ASPHALT, M_GRASS, M_SKIN, M_FOLIAGE, M_BARK, M_CORRUG, M_BLOCK, M_MELON, M_WATER, M_IRON, M_FRUIT, M_COUNT
};
enum { SHARP = 1, HARD = 2 };
static float bevelOf(int m) { switch (m) { case M_GLASS: case M_WATER: case M_PAPER: case M_LEAF: case M_CRT: return 0; case M_PAINT: return .0045f; case M_CERAMIC: return .0050f; case M_PLASTIC: return .0035f; case M_STEEL: case M_ALU: return .0018f; case M_FABRIC: case M_RUBBER: return .0060f; case M_CONCRETE: case M_BLOCK: return .0060f; default: return .0026f; } }   // how round the edges of a new thing are, in meters
// crack: how far a crack runs per cube root of a joule (0 = does not crack). dent: same for bending. minE: joules it shrugs off.
// joint: joules per square centimetre to pull a glued/nailed/bolted seam apart. wave: speed of sound along a plate, damp: how dead it rings.
struct Mat { const char* name; float rho, crack, minE, frag, aniso, dent, fric, rest, joint, wave, damp; int sites; };
static const Mat MT[M_COUNT] = {
    { "glass",    2500, .170f,  1.2f, .035f, 1,    0,     .35f, .12f, 1.2f, 5300, .0011f, 34 },
    { "paper",     800, .170f,  1.2f, .05f,  1,    0,     .6f,  0,    .05f, 700,  .2f,    34 },
    { "ceramic",  2400, .120f,  1.0f, .045f, 1,    0,     .45f, .10f, 1.5f, 4800, .0035f, 26 },
    { "terra",    1900, .110f,  1.5f, .05f,  1,    0,     .6f,  .05f, 1.0f, 3200, .012f,  22 },
    { "soil",     1300, .070f,  2,    .03f,  1,    0,     .8f,  0,    .02f, 250,  .4f,    14 },
    { "leaf",      500, 0,      1,    .05f,  1,    0,     .7f,  0,    .02f, 300,  .4f,    0 },
    { "wood",      620, .027f,  14,   .07f,  .16f, 0,     .5f,  .08f, .55f, 3600, .022f,  12 },
    { "lacquer",   700, .025f,  16,   .08f,  .20f, 0,     .45f, .08f, .7f,  3500, .018f,  12 },
    { "plastic",  1100, .034f,  8,    .06f,  1,    0,     .4f,  .12f, .6f,  1700, .040f,  14 },
    { "sheet",    7800, 0,      6,    .1f,   1,    .020f, .35f, .06f, 2.0f, 5100, .004f,  0 },
    { "steel",    7800, 0,      40,   .1f,   1,    .008f, .35f, .08f, 5.0f, 5100, .0016f, 0 },
    { "rubber",   1150, 0,      200,  .1f,   1,    .004f, .9f,  .45f, 5.0f, 200,  .3f,    0 },
    { "brick",    1900, .019f,  18,   .05f,  1,    0,     .65f, .04f, .30f, 3000, .025f,  10 },
    { "concrete", 2300, .013f,  60,   .10f,  1,    0,     .7f,  .03f, 1.6f, 3300, .03f,   12 },
    { "drywall",   750, .036f,  6,    .12f,  1,    0,     .6f,  .02f, .16f, 1500, .08f,   10 },
    { "shingle",  1100, .030f,  12,   .12f,  1,    0,     .8f,  .02f, .22f, 900,  .12f,   8 },
    { "siding",    700, .027f,  12,   .09f,  .2f,  0,     .5f,  .06f, .30f, 3300, .03f,   10 },
    { "fabric",    160, 0,      30,   .1f,   1,    .02f,  .8f,  0,    .3f,  120,  .6f,    0 },
    { "aluminum", 2700, 0,      1.5f, .1f,   1,    .012f, .35f, .15f, .15f, 5000, .003f,  0 },
    { "pcb",      1800, .040f,  5,    .05f,  1,    0,     .4f,  .1f,  .3f,  2600, .03f,   10 },
    { "crt",      2700, .110f,  9,    .05f,  1,    0,     .35f, .08f, 1.2f, 5000, .0018f, 34 },
    { "floor",     700, .026f,  15,   .08f,  .16f, 0,     .45f, .08f, .5f,  3600, .02f,   12 },
    { "light",    1200, .140f,  2,    .03f,  1,    0,     .35f, .1f,  .6f,  4500, .004f,  18 },
    { "asphalt",  2300, 0,      1e9f, .1f,   1,    0,     .8f,  .02f, 9,    2500, .06f,   0 },
    { "grass",    1300, 0,      1e9f, .1f,   1,    0,     .9f,  0,    9,    200,  .5f,    0 },
    { "skin",     1000, 0,      1e9f, .1f,   1,    0,     .8f,  0,    9,    200,  .5f,    0 },
    { "foliage",   400, 0,      1e9f, .1f,   1,    0,     .8f,  0,    9,    200,  .5f,    0 },
    { "bark",      700, 0,      1e9f, .1f,   1,    0,     .8f,  0,    9,    2500, .05f,   0 },
    { "corrugate",7800, 0,      1e9f, .1f,   1,    0,     .4f,  .05f, 9,    5100, .006f,  0 },
    { "block",    2100, 0,      1e9f, .1f,   1,    0,     .7f,  .03f, 9,    3000, .04f,   0 },
    { "melon",     950, .130f,  4,    .05f,  1,    0,     .5f,  .04f, .20f, 260,  .3f,    16 },
    { "water",    1000, 0,      1e9f, .1f,   1,    0,     .3f,  0,    .05f, 200, .5f,    0 },
    { "cast iron",7200, .0085f, 90,   .08f,  1,    0,     .4f,  .06f, 2.2f, 4600, .0035f, 9 },
    { "fruit",     930, .110f,  2.5f, .05f,  1,    0,     .6f,  .05f, .22f, 300,  .28f,   12 },
};
// What a sharp edge spends on a square centimeter of cut, in joules. 0: passes through (water), negative: it shatters instead, 1e9: the blade stops.
static float cutCost(int m) {
    switch (m) {
    case M_MELON: return .10f; case M_FRUIT: return .15f; case M_PAPER: case M_LEAF: return .2f; case M_FABRIC: return .7f; case M_SOIL: return .8f; case M_WATER: return 0;
    case M_PLASTIC: case M_PLASTER: return 2.f; case M_RUBBER: case M_PCB: return 3.f; case M_ALU: return 4.f; case M_WOOD: case M_LACQUER: case M_FLOOR: case M_SIDING: return 4.5f; case M_SHINGLE: return 5.f; case M_PAINT: return 26.f; case M_STEEL: return 60.f;
    case M_GLASS: case M_CERAMIC: case M_CRT: case M_LIGHT: case M_TERRA: return -1; default: return 1e9f; }
}
static inline bool metal(int m) { return m == M_PAINT || m == M_STEEL || m == M_ALU || m == M_IRON; }

struct Face { u16 s; u8 n, inside; vec3 nrm; float d; };
struct Bond { int o; float str, cap, flow, area; vec3 p, n; };
struct Piece {
    std::vector<vec3> v, cn; std::vector<u8> ix; std::vector<Face> f; std::vector<Bond> bonds;
    vec3 lo, hi, com; float vol = 0; mat3 I; int body = -1, item = -1, part = 0, group = 0;
    u8 mat = 0, grain = 0, rnd = 0; bool live = false, anchored = false; float wear = 0; u32 col = 0xffffffff;
    int vb = -1, vn = 0; float u = 0, bev = 0, cold = 0;   // bev: how far its outer edges are rounded when drawn. cold: 0 to 1, how much frost the freeze sprayer has left on it
    void clear() { cold = 0; v.clear(); cn.clear(); ix.clear(); f.clear(); bonds.clear(); vb = -1; vn = 0; wear = 0; anchored = false; body = item = -1; u = 0; }
    float ext() const { return maxc(hi - lo); }
};

// Frozen through, anything cracks the way glass does. What is more brittle than that already keeps its own ways.
static const Mat ICE = { "frozen", 1000, .155f, 2.f, .05f, 1, 0, .2f, .05f, .5f, 5200, .0015f, 30 };
static const float FROZEN = .7f;
static inline bool icy(const Piece& p) { return p.cold >= FROZEN; }
static inline bool iceRules(const Piece& p) { return p.cold >= FROZEN && p.mat != M_WATER && MT[p.mat].crack < ICE.crack; }
static inline const Mat& ruleOf(const Piece& p) { return iceRules(p) ? ICE : MT[p.mat]; }
static inline int ringOf(const Piece& p) { return iceRules(p) ? (int)M_GLASS : (int)p.mat; }   // what it sounds like and how it takes a blade

static void refresh(Piece& p) {   // planes, bounds, volume, centre of mass and inertia (unit density)
    p.lo = V(1e9f, 1e9f, 1e9f); p.hi = -p.lo; for (vec3 a : p.v) { p.lo = vmin(p.lo, a); p.hi = vmax(p.hi, a); }
    vec3 o = (p.lo + p.hi) * .5f; float vol = 0; vec3 c = V(0, 0, 0); mat3 C = M3(c, c, c);
    for (Face& f : p.f) {
        vec3 n = V(0, 0, 0), m = V(0, 0, 0);
        for (int i = 0; i < f.n; i++) { vec3 a = p.v[p.ix[f.s + i]] - o, b = p.v[p.ix[f.s + (i + 1) % f.n]] - o; n += cross(a, b); m += a; }
        f.nrm = norm(n); f.d = dot(f.nrm, m * (1.f / f.n) + o);
        vec3 a = p.v[p.ix[f.s]] - o;
        for (int i = 1; i + 1 < f.n; i++) {
            vec3 b = p.v[p.ix[f.s + i]] - o, d = p.v[p.ix[f.s + i + 1]] - o; float k = dot(a, cross(b, d)); vec3 s = a + b + d;
            vol += k / 6; c += s * (k / 24); C = C + (outer(a, a) + outer(b, b) + outer(d, d) + outer(s, s)) * (k / 120);
        }
    }
    if (vol < 1e-12f) vol = 1e-12f;
    c = c * (1 / vol); C = C + outer(c, c) * -vol;
    // slivers and bent sheets can come out of the sums with an impossible spread (even a negative one, which makes them speed up when touched): use their box instead
    vec3 e = p.hi - p.lo, h = e * .5f; bool bad = fabsf(c.x) > h.x || fabsf(c.y) > h.y || fabsf(c.z) > h.z; for (int i = 0; i < 3; i++) { float d = C.r[i][i], q = C.r[(i + 1) % 3][(i + 1) % 3], o2 = C.r[i][(i + 1) % 3]; if (!(d >= vol * e[i] * e[i] * .002f) || !(d <= vol * e[i] * e[i] * .26f) || !(o2 * o2 <= d * q)) bad = true; }
    if (!(dot(C.r[0], cross(C.r[1], C.r[2])) >= 0)) bad = true;
    if (bad) { c = V(0, 0, 0); C = ident() * 0.f; for (int i = 0; i < 3; i++) C.r[i][i] = vol * e[i] * e[i] / 12; }
    float t =C.r[0].x + C.r[1].y + C.r[2].z;
    p.I = ident() * t + C * -1.f; p.vol = vol; p.com = c + o;
}

// Keeps the part of `in` with n.x <= d. 0: nothing left, 1: cut, 2: untouched (out is not written).
static int clipPiece(const Piece& in, vec3 n, float d, Piece& out) {
    const float E = 2e-5f; int N = (int)in.v.size(); float ds[256]; bool any = false, keep = false;
    for (int i = 0; i < N; i++) { ds[i] = dot(n, in.v[i]) - d; if (ds[i] > E) any = true; if (ds[i] < -E) keep = true; }
    if (!any) return 2;
    if (!keep) return 0;
    out.v.clear(); out.cn.clear(); out.ix.clear(); out.f.clear();
    int map[256]; std::vector<int> cap; for (int i = 0; i < N; i++) { map[i] = -1; if (ds[i] <= E) { map[i] = (int)out.v.size(); out.v.push_back(in.v[i]); if (ds[i] >= -E) cap.push_back(map[i]); } }
    struct Cut { int a, b, v; }; Cut cuts[256]; int nc = 0;
    for (const Face& f : in.f) {
        Face g = f; g.s = (u16)out.ix.size(); int last = -1;
        auto push = [&](int v, vec3 cn) { if (v == last) return; out.ix.push_back((u8)v); out.cn.push_back(cn); last = v; };
        for (int i = 0; i < f.n; i++) {
            int ia = f.s + i, ib = f.s + (i + 1) % f.n, a = in.ix[ia], b = in.ix[ib];
            if (map[a] >= 0) push(map[a], in.cn[ia]);
            if ((ds[a] < -E && ds[b] > E) || (ds[a] > E && ds[b] < -E)) {
                float t = ds[a] / (ds[a] - ds[b]); int lo = tmin(a, b), hi = tmax(a, b), k = 0; while (k < nc && !(cuts[k].a == lo && cuts[k].b == hi)) k++;
                if (k == nc) { if (nc >= 250 || out.v.size() >= 250) return 2; float q = ds[lo] / (ds[lo] - ds[hi]); cuts[nc].a = lo; cuts[nc].b = hi; cuts[nc].v = (int)out.v.size(); nc++; out.v.push_back(mix(in.v[lo], in.v[hi], q)); cap.push_back(cuts[k].v); }
                push(cuts[k].v, norm(mix(in.cn[ia], in.cn[ib], t)));
            }
        }
        int cnt = (int)out.ix.size() - g.s; if (cnt > 1 && out.ix[g.s] == out.ix.back()) { out.ix.pop_back(); out.cn.pop_back(); cnt--; }
        if (cnt < 3) { out.ix.resize(g.s); out.cn.resize(g.s); } else { g.n = (u8)cnt; out.f.push_back(g); }
    }
    if (cap.size() >= 3) {
        vec3 c = V(0, 0, 0); for (int i : cap) c += out.v[i]; c = c * (1.f / cap.size()); vec3 a = anyPerp(n), b = cross(n, a);
        std::vector<std::pair<float, int>> s; for (int i : cap) { vec3 r = out.v[i] - c; s.push_back({ atan2f(dot(r, b), dot(r, a)), i }); } std::sort(s.begin(), s.end());
        Face g; g.s = (u16)out.ix.size(); g.n = 0; g.inside = 1; g.nrm = n; g.d = d;
        for (size_t i = 0; i < s.size(); i++) { if (g.n && len2(out.v[s[i].second] - out.v[out.ix.back()]) < 1e-10f) continue; out.ix.push_back((u8)s[i].second); out.cn.push_back(n); g.n++; }
        if (g.n >= 3) out.f.push_back(g); else { out.ix.resize(g.s); out.cn.resize(g.s); }
    }
    if (out.f.size() < 4 || out.v.size() < 4) return 0;
    out.mat = in.mat; out.grain = in.grain; out.rnd = in.rnd; out.col = in.col; out.item = in.item; out.part = in.part; out.group = in.group; out.wear = in.wear; out.bev = in.bev; out.cold = in.cold;
    refresh(out); return out.vol < 1e-10f ? 0 : 1;
}

// Shared area of two pieces that touch face to face (same local frame).
static float touchArea(const Piece& a, const Piece& b, vec3& p, vec3& n, float tol = .003f) {
    vec3 lo = vmax(a.lo, b.lo) - V(tol, tol, tol), hi = vmin(a.hi, b.hi) + V(tol, tol, tol); if (lo.x > hi.x || lo.y > hi.y || lo.z > hi.z) return 0;
    float best = 0;
    for (const Face& f : a.f) {
        vec3 c = V(0, 0, 0);
        for (const Face& g : b.f) {
            if (dot(f.nrm, g.nrm) > -.96f) continue;
            c = b.v[b.ix[g.s]]; if (fabsf(dot(f.nrm, c) - f.d) > tol * 1.5f) continue;
            vec3 q[2][40]; int m = tmin((int)g.n, 24); for (int i = 0; i < m; i++) q[0][i] = b.v[b.ix[g.s + i]]; int cur = 0;
            for (int e = 0; e < f.n && m >= 3; e++) {
                vec3 e0 = a.v[a.ix[f.s + e]], e1 = a.v[a.ix[f.s + (e + 1) % f.n]], sn = cross(e1 - e0, f.nrm); float sd = dot(sn, e0); int k = 0;
                for (int i = 0; i < m && k < 38; i++) { vec3 x = q[cur][i], y = q[cur][(i + 1) % m]; float dx = dot(sn, x) - sd, dy = dot(sn, y) - sd; if (dx <= 0) q[1 - cur][k++] = x; if ((dx < 0) != (dy < 0) && dx != dy) q[1 - cur][k++] = mix(x, y, dx / (dx - dy)); }
                m = k; cur = 1 - cur;
            }
            if (m < 3) continue;
            vec3 s = V(0, 0, 0), ce = s; for (int i = 0; i < m; i++) { ce += q[cur][i]; if (i > 1) s += cross(q[cur][i - 1] - q[cur][0], q[cur][i] - q[cur][0]); }
            float ar = len(s) * .5f; if (ar > best) { best = ar; p = ce * (1.f / m); n = f.nrm; }
        }
    }
    return best;
}
static float overlapArea(const Piece& a, const Piece& b, vec3& p, vec3& n) {   // for hand-placed parts that sink into each other
    const float t = .004f; vec3 lo = vmax(a.lo, b.lo) - V(t, t, t), hi = vmin(a.hi, b.hi) + V(t, t, t), d = hi - lo; if (d.x <= 0 || d.y <= 0 || d.z <= 0) return 0;
    // the overlap centre has to be near both solids
    p = (lo + hi) * .5f; const Piece* q[2] = { &a, &b }; for (const Piece* k : q) for (const Face& f : k->f) if (dot(f.nrm, p) - f.d > .02f) return 0;
    int s = d.x < d.y ? (d.x < d.z ? 0 : 2) : (d.y < d.z ? 1 : 2); n = V(0, 0, 0); n[s] = 1; if (dot(n, b.com - a.com) < 0) n = -n;
    return d[(s + 1) % 3] * d[(s + 2) % 3];
}

static const int MAXP = 26000;
static std::vector<Piece> PC;
static std::vector<int> g_freeP, g_goneP;   // gone: slots whose vertices the renderer still has to release
static void initPieces() { PC.resize(MAXP); for (int i = MAXP - 1; i >= 0; i--) g_freeP.push_back(i); }
static int allocPiece() { if (g_freeP.empty()) return -1; int i = g_freeP.back(); g_freeP.pop_back(); PC[i].clear(); PC[i].live = true; return i; }
static void addBond(int a, int b, float str, float area, vec3 p, vec3 n) { Bond x = { b, str, 1e30f, 0, area, p, n }; PC[a].bonds.push_back(x); x.o = a; x.n = -n; PC[b].bonds.push_back(x); }
static void dropBond(int a, int b) { auto cut = [](int i, int o) { auto& v = PC[i].bonds; for (size_t k = 0; k < v.size(); k++) if (v[k].o == o) { v[k] = v.back(); v.pop_back(); return; } }; cut(a, b); cut(b, a); }
static void freePiece(int i) {
    Piece& p = PC[i]; if (!p.live) return;
    while (!p.bonds.empty()) dropBond(i, p.bonds.back().o);
    p.live = false; p.body = -1; if (p.vb >= 0) g_goneP.push_back(i); else g_freeP.push_back(i);
}
static float bondStrength(const Piece& a, const Piece& b, float area) {
    float cm2 = area * 1e4f, j = tmin(MT[a.mat].joint, MT[b.mat].joint); bool same = a.part == b.part && a.mat == b.mat;
    return cm2 * j * (same ? (metal(a.mat) ? 14.f : 5.f) : 1.f);
}
static bool tryBond(int a, int b, bool authored) {
    vec3 p, n; float ar = touchArea(PC[a], PC[b], p, n); if (ar < 1e-7f && authored) ar = overlapArea(PC[a], PC[b], p, n);
    if (ar < 1e-7f) return false;
    addBond(a, b, bondStrength(PC[a], PC[b], ar), ar, p, n); return true;
}

// Splits the pieces of one part into Voronoi cells. S stretches space so wood splits along its grain.
struct Cell { Piece p; int cell, src; };
static void voronoi(const std::vector<int>& src, const std::vector<vec3>& sites, vec3 S, std::vector<Cell>& out) {
    vec3 S2 = S * S; int n = (int)sites.size(); std::vector<std::pair<float, int>> ord(n); Piece tmp[2];
    for (int id : src) {
        const Piece& p = PC[id]; vec3 c = (p.lo + p.hi) * .5f; float r = len((p.hi - p.lo) * S) * .5f, dmin = 1e9f;
        for (int i = 0; i < n; i++) { float d = len((c - sites[i]) * S); ord[i] = { d, i }; dmin = tmin(dmin, d); } std::sort(ord.begin(), ord.end());
        for (int a = 0; a < n; a++) {
            if (ord[a].first - r > dmin + r) break;
            int i = ord[a].second; const Piece* cur = &p; int w = 0; bool dead = false;
            for (int b = 0; b < n && !dead; b++) {
                if (a == b) continue;
                if (ord[b].first - r > ord[a].first + r) break;
                vec3 sj = sites[ord[b].second], nn = S2 * (sj - sites[i]); float l = len(nn); if (l < 1e-9f) continue; nn = nn * (1 / l);
                int k = clipPiece(*cur, nn, dot(nn, (sj + sites[i]) * .5f), tmp[w]); if (k == 0) dead = true; else if (k == 1) { cur = &tmp[w]; w = 1 - w; }
            }
            if (dead) continue;
            Cell ce; ce.p = *cur; ce.p.bonds.clear(); ce.p.vb = -1; ce.p.vn = 0; ce.cell = i; ce.src = id; out.push_back(std::move(ce));
        }
    }
}

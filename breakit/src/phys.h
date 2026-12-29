// phys.h - rigid bodies made of bonded convex pieces: collision, a sub-stepped soft-contact solver, sleeping, ray casts,
// and what happens when something is hit too hard (cracks, dents, seams letting go, load paths failing).
#pragma once
#include "poly.h"

// ---------------------------------------------------------------- what the rest of the game listens to
struct Sfx { int kind; vec3 p; float e; int mat; float size, extra; int item = -1; };   // kind 0: knock, 1: crack, 2: dent, 3: seam
static std::vector<Sfx> g_sfx;
struct DustReq { vec3 p, d; int mat; float amt, spread; u32 col; };
static std::vector<DustReq> g_dust;
struct ChipReq { vec3 p, v; int mat; u32 col; float s; };
static std::vector<ChipReq> g_chipReq;
struct ItemState { int type = -1; bool live = false; float area = 0, broken = 0, paid = 0, mass = 0, yaw = 0; vec3 at; vec3 lastHit; int hits = 0; float age = 0; bool wrecked = false; int spill = 0; float jet = -1, jetT = 0; std::vector<std::pair<int, int>> water; int fed = 0; bool touched = false; float base = 0; bool iced = false, chewed = false; float share = 1, chainT = 0, chainPay = 0; int chain = 0; };   // iced: some of it was frozen. chewed: it went into the shredder. share: how much of its worth it pays. chain: dominoes fallen one after another   // fed: which machine brought it, 1 pitched, 2 on the belt. What breaks before you touch it (base) pays nothing   // water: pieces of it and how many neighbours hold each
static std::vector<ItemState> IT;

struct Node { vec3 lo, hi; int l, n; };   // n > 0: leaf holding n pieces from l; n == 0: children at l and l + 1
struct Body {
    bool used = false, fixed = false, asleep = false, solidOnly = false, held = false; vec3 x, v, w, v0, w0, lc, lo, hi, llo, lhi; quat q; mat3 R, iL, iW; float m = 0, im = 0, rad = 0, still = 0, fric = .5f, rest = .1f, age = 0; int item = -1, hull = -1;
    std::vector<int> pc; std::vector<Node> bvh; std::vector<int> ord; bool stress = false; float stressT = 0; float grip = 1; bool vehicle = false, hide = false; float broke = 0; int serial = 0;
    vec3 drive = { 0, 0, 0 }; int ghost = 0; bool tipped = false, chewed = false, nimble = false; float chewT = 0;   // nimble: a domino, whose slow start must not be mistaken for standing still. tipped: a domino that has fallen. chewed: came out of the shredder. chewT: how long the rollers have been at it. ghost -1: riding the lift, touches nothing that is bolted down. drive: how fast its surface moves (a conveyor belt). ghost: the machine it is just coming out of and does not touch
    Xf xf() const { return X(R, x - R * lc); }
    vec3 velAt(vec3 p) const { return v + cross(w, p - x); }
};
static const int MAXB = 5200;
static std::vector<Body> BD; static std::vector<int> g_freeB; static int g_live = 0, g_serial = 0;
static void initBodies() { BD.resize(MAXB); for (int i = MAXB - 1; i >= 1; i--) g_freeB.push_back(i); Body& g = BD[0]; g.used = true; g.fixed = true; g.x = g.v = g.w = V(0, 0, 0); g.R = ident(); g.q = Q(0, 0, 0, 1); g.lc = V(0, 0, 0); g.lo = g.hi = V(0, -1e6f, 0); g.fric = .8f; g.rest = .05f; }
static int allocBody() { if (g_freeB.empty()) return -1; int i = g_freeB.back(); g_freeB.pop_back(); BD[i] = Body(); Body& b = BD[i]; b.used = true; b.x = b.v = b.w = b.v0 = b.w0 = b.lc = V(0, 0, 0); b.q = Q(0, 0, 0, 1); b.R = ident(); b.serial = ++g_serial; g_live++; return i; }
static void freeBody(int i) { Body& b = BD[i]; if (!b.used || i == 0) return; for (int p : b.pc) freePiece(p); if (b.hull >= 0) freePiece(b.hull); b = Body(); g_freeB.push_back(i); g_live--; }

static void updAabb(Body& b) {
    vec3 c = (b.llo + b.lhi) * .5f, e = (b.lhi - b.llo) * .5f, wc = b.xf() * c; vec3 h = V(dot(vabs(b.R.r[0]), e), dot(vabs(b.R.r[1]), e), dot(vabs(b.R.r[2]), e));
    b.lo = wc - h; b.hi = wc + h;
}
static void updRot(Body& b) { b.q = qnorm(b.q); b.R = qmat(b.q); if (b.im > 0) b.iW = b.R * b.iL * transpose(b.R); }

static int buildNode(Body& b, int s, int n) {
    int id = (int)b.bvh.size(); b.bvh.push_back(Node()); vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo, cl = lo, ch = hi;
    for (int i = s; i < s + n; i++) { const Piece& p = PC[b.ord[i]]; lo = vmin(lo, p.lo); hi = vmax(hi, p.hi); vec3 c = (p.lo + p.hi) * .5f; cl = vmin(cl, c); ch = vmax(ch, c); }
    Node nd; nd.lo = lo; nd.hi = hi; nd.l = s; nd.n = n;
    if (n > 3) {
        vec3 d = ch - cl; int ax = d.x > d.y ? (d.x > d.z ? 0 : 2) : (d.y > d.z ? 1 : 2); int m = n / 2;
        std::nth_element(b.ord.begin() + s, b.ord.begin() + s + m, b.ord.begin() + s + n, [&](int p, int q) { return PC[p].lo[ax] + PC[p].hi[ax] < PC[q].lo[ax] + PC[q].hi[ax]; });
        int l = buildNode(b, s, m), r = buildNode(b, s + m, n - m); nd.l = l; nd.n = -r;
    }
    b.bvh[id] = nd; return id;
}
template<class F> static void query(const Body& b, vec3 lo, vec3 hi, F f) {
    if (b.bvh.empty()) return; int st[64], sp = 0; st[sp++] = 0;
    while (sp) {
        const Node& n = b.bvh[st[--sp]]; if (n.lo.x > hi.x || n.hi.x < lo.x || n.lo.y > hi.y || n.hi.y < lo.y || n.lo.z > hi.z || n.hi.z < lo.z) continue;
        if (n.n > 0) { for (int i = n.l; i < n.l + n.n; i++) { const Piece& p = PC[b.ord[i]]; if (p.lo.x <= hi.x && p.hi.x >= lo.x && p.lo.y <= hi.y && p.hi.y >= lo.y && p.lo.z <= hi.z && p.hi.z >= lo.z) f(b.ord[i]); } }
        else if (sp < 62) { st[sp++] = n.l; st[sp++] = -n.n; }
    }
}

static Piece makeBox(vec3 lo, vec3 hi) {
    Piece p; for (int i = 0; i < 8; i++) p.v.push_back(V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z));
    static const u8 F[6][4] = { { 0, 4, 6, 2 }, { 1, 3, 7, 5 }, { 0, 1, 5, 4 }, { 2, 6, 7, 3 }, { 0, 2, 3, 1 }, { 4, 5, 7, 6 } };
    for (int i = 0; i < 6; i++) { Face f; f.s = (u16)p.ix.size(); f.n = 4; f.inside = 0; for (int k = 0; k < 4; k++) p.ix.push_back(F[i][k]); p.f.push_back(f); }
    p.cn.resize(p.ix.size()); refresh(p); for (Face& f : p.f) for (int k = 0; k < f.n; k++) p.cn[f.s + k] = f.nrm; return p;
}

// Recomputes everything derived from the piece list. Keeps the body where it is in the world.
static void rebuild(int bi) {
    Body& b = BD[bi]; float m = 0; vec3 c = V(0, 0, 0); b.llo = V(1e9f, 1e9f, 1e9f); b.lhi = -b.llo; float fr = 0, re = 0; bool anch = false;
    for (int id : b.pc) { Piece& p = PC[id]; p.body = bi; float k = p.vol * MT[p.mat].rho; m += k; c += p.com * k; b.llo = vmin(b.llo, p.lo); b.lhi = vmax(b.lhi, p.hi); fr += MT[p.mat].fric * k; re += MT[p.mat].rest * k; anch |= p.anchored; }
    m = tmax(m, 1e-4f); c = c * (1 / m); vec3 nx = b.xf() * c; b.v += cross(b.w, nx - b.x); b.x = nx; b.lc = c; b.m = m; b.fric = fr / m; b.rest = re / m;
    mat3 I = ident() * 0.f; for (int id : b.pc) { Piece& p = PC[id]; float r = MT[p.mat].rho; vec3 d = p.com - c; I = I + p.I * r + (ident() * dot(d, d) + outer(d, d) * -1.f) * (p.vol * r); }
    b.fixed = anch; if (anch) { b.im = 0; b.v = b.w = V(0, 0, 0); b.iL = b.iW = ident() * 0.f; }
    else { b.im = 1 / m; float e = len2(b.lhi - b.llo) * m * .035f + 1e-8f; for (int i = 0; i < 3; i++) I.r[i][i] += e; b.iL = inverse(I); }
    updRot(b); updAabb(b); b.rad = len(b.lhi - b.llo) * .5f; b.ord = b.pc; b.bvh.clear(); if (!b.pc.empty()) buildNode(b, 0, (int)b.ord.size());
    b.solidOnly = !anch && m < .03f && maxc(b.lhi - b.llo) < .12f; b.asleep = false; b.still = 0; if (b.hull >= 0) { freePiece(b.hull); b.hull = -1; }
    if (!anch && b.pc.size() > 1 && maxc(b.lhi - b.llo) < .30f) { int h = allocPiece(); if (h >= 0) { Piece q = makeBox(b.llo, b.lhi); if (b.nimble) { int big = b.pc[0]; float all = 0; for (int id : b.pc) { all += PC[id].vol; if (PC[id].vol > PC[big].vol) big = id; } if (PC[big].vol > all * .8f) { q = PC[big]; q.bonds.clear(); q.vb = -1; q.vn = 0; q.anchored = false; q.item = -1; } } /* a domino stands turned, so a box along the axes would reach its neighbors */ q.live = true; q.body = bi; q.mat = PC[b.pc[0]].mat; PC[h] = q; b.hull = h; } }
}
static void wake(Body& b) { b.asleep = false; b.still = 0; }
static void wakeBox(vec3 lo, vec3 hi) { for (Body& b : BD) if (b.used && b.asleep && b.lo.x < hi.x && b.hi.x > lo.x && b.lo.y < hi.y && b.hi.y > lo.y && b.lo.z < hi.z && b.hi.z > lo.z) wake(b); }

// ---------------------------------------------------------------- ray casts
static float g_rayMin = 0;   // rays pass through loose things lighter than this (kg)
struct Ray { bool hit; float t; int body, piece; vec3 p, n; };
static bool rayPiece(const Piece& p, vec3 o, vec3 d, float tmaxv, float& t, vec3& n) {
    float a = 0, b = tmaxv; vec3 nn = V(0, 0, 0); for (const Face& f : p.f) { float dn = dot(f.nrm, d), s = f.d - dot(f.nrm, o); if (fabsf(dn) < 1e-9f) { if (s < 0) return false; continue; } float q = s / dn; if (dn < 0) { if (q > a) { a = q; nn = f.nrm; } } else b = tmin(b, q); if (a > b) return false; }
    if (len2(nn) < .5f) return false;
    t = a; n = nn; return true;
}
static Ray rayWorld(vec3 o, vec3 d, float maxT, int skip = -1, bool ground = true) {
    Ray r; r.hit = false; r.t = maxT; r.body = r.piece = -1; r.n = V(0, 1, 0);
    if (ground && d.y < -1e-6f && -o.y / d.y < r.t && o.y > 0) { r.hit = true; r.t = -o.y / d.y; r.body = 0; }
    vec3 id = V(1 / (fabsf(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (fabsf(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (fabsf(d.z) < 1e-9f ? 1e-9f : d.z));
    auto slab = [&](vec3 lo, vec3 hi, vec3 oo, vec3 ii) { float a = 0, b = r.t; for (int k = 0; k < 3; k++) { float p = (lo[k] - oo[k]) * ii[k], q = (hi[k] - oo[k]) * ii[k]; if (p > q) std::swap(p, q); a = tmax(a, p); b = tmin(b, q); } return a <= b; };
    for (int i = 1; i < MAXB; i++) {
        Body& b = BD[i]; if (!b.used || i == skip || b.bvh.empty() || (!b.fixed && b.m < g_rayMin) || !slab(b.lo, b.hi, o, id)) continue;
        Xf T = b.xf(); vec3 lo = inv(T, o), ld = tmul(b.R, d), li = V(1 / (fabsf(ld.x) < 1e-9f ? 1e-9f : ld.x), 1 / (fabsf(ld.y) < 1e-9f ? 1e-9f : ld.y), 1 / (fabsf(ld.z) < 1e-9f ? 1e-9f : ld.z));
        int st[64], sp = 0; st[sp++] = 0;
        while (sp) {
            const Node& n = b.bvh[st[--sp]]; if (!slab(n.lo, n.hi, lo, li)) continue;
            if (n.n > 0) { for (int k = n.l; k < n.l + n.n; k++) { float t; vec3 nn; if (rayPiece(PC[b.ord[k]], lo, ld, r.t, t, nn) && t < r.t) { r.hit = true; r.t = t; r.body = i; r.piece = b.ord[k]; r.n = b.R * nn; } } }
            else if (sp < 62) { st[sp++] = n.l; st[sp++] = -n.n; }
        }
    }
    r.p = o + d * r.t; return r;
}

// ---------------------------------------------------------------- narrow phase
struct CPt { vec3 p, ra, rb; float sep, jn, j1, j2, mn, m1, m2, rvn, jt; };
struct Con { int a, b, pa, pb, np; vec3 n, t1, t2; float fr, rest, d1, d2; CPt c[4]; };   // d1, d2: how fast the surfaces run past each other by themselves
static const float MARGIN = .008f;

static void reduce(vec3* p, float* s, int& n, vec3 nrm) {   // keep four points that span the patch
    if (n <= 4) return;
    vec3 o[4]; float os[4]; int k = 0; auto take = [&](int i) { o[k] = p[i]; os[k] = s[i]; k++; s[i] = 1e9f; };
    int b = 0; for (int i = 1; i < n; i++) if (s[i] < s[b]) b = i; take(b);
    b = -1; float best = -1; for (int i = 0; i < n; i++) if (s[i] < 1e8f && len2(p[i] - o[0]) > best) { best = len2(p[i] - o[0]); b = i; } take(b);
    vec3 e = cross(o[1] - o[0], nrm); int b1 = -1, b2 = -1; float m1 = 1e-7f, m2 = -1e-7f;
    for (int i = 0; i < n; i++) if (s[i] < 1e8f) { float q = dot(p[i] - o[0], e); if (q > m1) { m1 = q; b1 = i; } if (q < m2) { m2 = q; b2 = i; } }
    if (b1 >= 0) take(b1); if (b2 >= 0) take(b2);
    n = k; for (int i = 0; i < k; i++) { p[i] = o[i]; s[i] = os[i]; }
}
// Convex against convex by face axes and polygon clipping, in a's frame. Returns the contact count; n points from a to b (world).
static int convex(const Piece& A, const Xf& Ta, const Piece& B, const Xf& Tb, vec3& n, vec3* out, float* sep) {
    int nb = tmin((int)B.v.size(), 320), na = tmin((int)A.v.size(), 320); vec3 bv[320], av[320];   /* a melon has over a hundred corners: any left out sink into the floor */ mat3 R = transpose(Ta.R) * Tb.R; vec3 t = inv(Ta, Tb.t);
    for (int i = 0; i < nb; i++) bv[i] = R * B.v[i] + t;
    float bestA = -1e9f, bestB = -1e9f; int fa = -1, fb = -1;
    for (size_t i = 0; i < A.f.size(); i++) { const Face& f = A.f[i]; float m = 1e9f; for (int k = 0; k < nb; k++) m = tmin(m, dot(f.nrm, bv[k])); m -= f.d; if (m > MARGIN) return 0; if (m > bestA) { bestA = m; fa = (int)i; } }
    mat3 Rt = transpose(R); vec3 t2 = tmul(R, -t); for (int i = 0; i < na; i++) av[i] = Rt * A.v[i] + t2;
    for (size_t i = 0; i < B.f.size(); i++) { const Face& f = B.f[i]; float m = 1e9f; for (int k = 0; k < na; k++) m = tmin(m, dot(f.nrm, av[k])); m -= f.d; if (m > MARGIN) return 0; if (m > bestB) { bestB = m; fb = (int)i; } }
    if (fa < 0 || fb < 0) return 0;
    bool flip = bestB > bestA + .0005f; const Piece& P = flip ? B : A; const Piece& I = flip ? A : B; const vec3* iv = flip ? av : bv; const mat3& Q = flip ? Rt : R; const Face& f = P.f[flip ? fb : fa];
    int in = 0; float md = 1e9f; for (size_t i = 0; i < I.f.size(); i++) { float d = dot(Q * I.f[i].nrm, f.nrm); if (d < md) { md = d; in = (int)i; } }
    vec3 poly[2][48]; const Face& g = I.f[in]; int m = tmin((int)g.n, 32), cur = 0; for (int i = 0; i < m; i++) poly[0][i] = iv[I.ix[g.s + i]];
    for (int e = 0; e < f.n && m > 0; e++) {
        vec3 e0 = P.v[P.ix[f.s + e]], e1 = P.v[P.ix[f.s + (e + 1) % f.n]], sn = cross(e1 - e0, f.nrm); float sd = dot(sn, e0); int k = 0;
        for (int i = 0; i < m && k < 46; i++) { vec3 x = poly[cur][i], y = poly[cur][(i + 1) % m]; float dx = dot(sn, x) - sd, dy = dot(sn, y) - sd; if (dx <= 0) poly[1 - cur][k++] = x; if ((dx < 0) != (dy < 0) && dx != dy) poly[1 - cur][k++] = mix(x, y, dx / (dx - dy)); }
        m = k; cur = 1 - cur;
    }
    vec3 pt[48]; float ps[48]; int c = 0; for (int i = 0; i < m; i++) { float s = dot(f.nrm, poly[cur][i]) - f.d; if (s < MARGIN) { pt[c] = poly[cur][i] - f.nrm * (s * .5f); ps[c++] = s; } }
    if (!c) return 0; reduce(pt, ps, c, f.nrm); const Xf& T = flip ? Tb : Ta; n = T.R * f.nrm; if (flip) n = -n;
    for (int i = 0; i < c; i++) { out[i] = T * pt[i]; sep[i] = ps[i]; } return c;
}

struct Phys {
    std::vector<Con> con; std::vector<std::vector<Con>> tl; struct Warm { u64 key; int i; }; std::vector<Warm> warm; std::vector<Con> old; std::vector<std::pair<int, int>> pairs; std::vector<int> act; std::vector<int> sorted;
    struct SB { vec3 v, w, dx, dt, pv, pw; float im; mat3 iW; float top, own, rise; mat3 G; };   // top: the fastest this body has any right to move after the step, spin included; G: inertia per kilo
    static float pace(const SB& s) { return sqrtf(tmax(0.f, len2(s.v) + dot(s.w, s.G * s.w))); }
    static void cap(SB& s) { float m = sqrtf(tmax(s.top * s.top, tmax(0.f, s.own * s.own - 19.62f * s.rise)) + .012f), a = pace(s); /* falling earns speed, rising costs it */ if (!(a < 1e5f) || !(len2(s.w) < 1e10f)) { s.v = s.w = V(0, 0, 0); return; } if (a > m) { s.v *= m / a; s.w *= m / a; } float b = len(s.w); if (b > 45) s.w *= 45 / b; } std::vector<SB> sb; std::vector<int> si;
    struct Hit { int body, serial; vec3 p, d; float E; int by; }; std::vector<Hit> hits;
    int nContacts = 0, nStep = 0; float msC = 0, msS = 0;
    void init() { tl.resize(g_pool.workers()); si.resize(MAXB); }

    static void addCon(std::vector<Con>& o, int a, int b, int pa, int pb, vec3 n, vec3* p, float* s, int np) {
        Con c; c.a = a; c.b = b; c.pa = pa; c.pb = pb; c.np = np; c.n = n; c.t1 = anyPerp(n); c.t2 = cross(n, c.t1); const Body& A = BD[a]; const Body& B = BD[b]; c.d1 = dot(B.drive - A.drive, c.t1); c.d2 = dot(B.drive - A.drive, c.t2);
        c.fr = sqrtf(A.fric * B.fric) * A.grip * B.grip; c.rest = tmax(A.rest, B.rest); for (int i = 0; i < np; i++) { CPt& q = c.c[i]; q = CPt(); q.p = p[i]; q.sep = s[i]; q.jn = q.j1 = q.j2 = q.jt = 0; q.ra = p[i] - A.x; q.rb = p[i] - B.x; } o.push_back(c);
    }
    static void ground(std::vector<Con>& o, int bi) {
        const Body& b = BD[bi]; if (b.lo.y > MARGIN) return; Xf T = b.xf(); vec3 row = b.R.r[1]; struct Pt { vec3 p; float s; }; Pt pts[256]; int n = 0;
        auto piece = [&](int id) { const Piece& p = PC[id]; for (vec3 v : p.v) { float y = dot(row, v) + T.t.y; if (y < MARGIN) { if (n == 256) { int w = 0; for (int i = 1; i < 256; i++) if (pts[i].s > pts[w].s) w = i; if (pts[w].s > y) { pts[w].p = T * v; pts[w].s = y; } } else { pts[n].p = T * v; pts[n++].s = y; } } } };
        if (b.pc.size() <= 6) for (int id : b.pc) piece(id);
        else for (int id : b.pc) { const Piece& p = PC[id]; vec3 c = (p.lo + p.hi) * .5f, e = (p.hi - p.lo) * .5f; if (dot(row, c) + T.t.y - dot(vabs(row), e) < MARGIN) piece(id); }
        if (!n) return;
        // up to eight points: the deepest, and the farthest out in seven directions
        vec3 c = V(0, 0, 0); for (int i = 0; i < n; i++) c += pts[i].p; c = c * (1.f / n); int pick[8], k = 0; auto add = [&](int i) { for (int j = 0; j < k; j++) if (pick[j] == i || len2(pts[pick[j]].p - pts[i].p) < 1e-6f) return; pick[k++] = i; };
        int d = 0; for (int i = 1; i < n; i++) if (pts[i].s < pts[d].s) d = i; add(d); int want = b.pc.size() > 6 || b.rad > .4f ? 7 : 3; for (int a = 0; a < want; a++) { float t = a * TAU / want + .3f, cx = cosf(t), cz = sinf(t), bst = -1e9f; int bi2 = 0; for (int i = 0; i < n; i++) { float q = (pts[i].p.x - c.x) * cx + (pts[i].p.z - c.z) * cz - pts[i].s * 2; if (q > bst) { bst = q; bi2 = i; } } add(bi2); }
        for (int s = 0; s < k; s += 4) { vec3 p[4]; float sp[4]; int m = tmin(4, k - s); for (int i = 0; i < m; i++) { p[i] = pts[pick[s + i]].p; sp[i] = pts[pick[s + i]].s; p[i].y -= sp[i] * .5f; } addCon(o, 0, bi, s, 0, V(0, 1, 0), p, sp, m); }
    }
    static void pair(std::vector<Con>& o, int a, int b) {
        if (BD[a].pc.size() > BD[b].pc.size()) std::swap(a, b);
        const Body& A = BD[a]; const Body& B = BD[b]; Xf Ta = A.xf(), Tb = B.xf(); Xf AtoB = X(transpose(B.R) * A.R, inv(Tb, Ta.t)); int cnt = 0, lim = (A.vehicle || B.vehicle) ? 90 : tmin(A.rad, B.rad) < .22f ? 3 : tmin(A.rad, B.rad) < .8f ? 6 : 16; vec3 e0 = V(MARGIN, MARGIN, MARGIN);
        vec3 blo = B.lo - e0, bhi = B.hi + e0; int nA = A.hull >= 0 ? 1 : (int)A.pc.size(); if (nA == 1 && A.hull >= 0) lim = tmax(lim, 36); if ((A.fixed && A.item < 0) || (B.fixed && B.item < 0)) lim = tmax(lim, 40);   // lying on the belt is lying on the ground: three leaves of a pineapple must not use up all of it. A pot on a burner touches every link of the coil: three of them would tip it
        for (int i = 0; i < nA && cnt < lim; i++) {
            int pa = A.hull >= 0 ? A.hull : A.pc[i]; const Piece& p = PC[pa]; vec3 c = (p.lo + p.hi) * .5f, e = (p.hi - p.lo) * .5f;
            if (nA > 1) { vec3 wc = Ta * c, h = V(dot(vabs(A.R.r[0]), e), dot(vabs(A.R.r[1]), e), dot(vabs(A.R.r[2]), e)); if (wc.x - h.x > bhi.x || wc.x + h.x < blo.x || wc.y - h.y > bhi.y || wc.y + h.y < blo.y || wc.z - h.z > bhi.z || wc.z + h.z < blo.z) continue; }
            vec3 lc = AtoB * c, h = V(dot(vabs(AtoB.R.r[0]), e), dot(vabs(AtoB.R.r[1]), e), dot(vabs(AtoB.R.r[2]), e)) + e0;
            auto test = [&](int pb) { if (cnt >= lim) return; vec3 n, pt[4]; float s[4]; int k = convex(p, Ta, PC[pb], Tb, n, pt, s); if (k) { addCon(o, a, b, pa, pb, n, pt, s, k); cnt++; } };
            if (B.hull >= 0) test(B.hull); else query(B, lc - h, lc + h, test);
        }
    }
    static u64 key(const Con& c) { return ((u64)(u32)(c.a ? c.pa + 16 : c.pa) << 32) ^ ((u64)(c.a ? c.pb : c.b + 100000)); }

    void collide() {
        old.swap(con); con.clear(); warm.clear(); for (size_t i = 0; i < old.size(); i++) warm.push_back({ key(old[i]), (int)i }); std::sort(warm.begin(), warm.end(), [](const Warm& a, const Warm& b) { return a.key < b.key; });
        sorted.clear(); for (int i = 1; i < MAXB; i++) if (BD[i].used) sorted.push_back(i); std::sort(sorted.begin(), sorted.end(), [](int a, int b) { return BD[a].lo.x < BD[b].lo.x; });
        pairs.clear(); std::vector<int> run; for (int i : sorted) {
            Body& b = BD[i]; bool mv = !b.fixed && !b.asleep; if (mv) pairs.push_back({ 0, i }); size_t k = 0;
            for (size_t j = 0; j < run.size(); j++) { Body& c = BD[run[j]]; if (c.hi.x < b.lo.x) continue; run[k++] = run[j]; if ((!mv && (c.fixed || c.asleep)) || c.lo.z > b.hi.z || c.hi.z < b.lo.z || c.lo.y > b.hi.y || c.hi.y < b.lo.y) continue; if (b.solidOnly && c.solidOnly) continue; if ((b.ghost && b.ghost == run[j]) || (c.ghost && c.ghost == i) || (b.ghost < 0 && c.fixed && c.item < 0) || (c.ghost < 0 && b.fixed && b.item < 0)) continue; pairs.push_back({ run[j], i }); }
            run.resize(k); run.push_back(i);
        }
        for (auto& v : tl) v.clear(); int chunk = 24, nc = ((int)pairs.size() + chunk - 1) / chunk;
        g_pool.parallelFor(nc, [&](int c, int w) { for (int i = c * chunk; i < tmin((int)pairs.size(), (c + 1) * chunk); i++) if (pairs[i].first == 0) ground(tl[w], pairs[i].second); else pair(tl[w], pairs[i].first, pairs[i].second); });
        struct Ref { u64 k, k2; const Con* c; }; static std::vector<Ref> ref; ref.clear(); for (auto& v : tl) for (const Con& c : v) ref.push_back({ ((u64)(u32)c.a << 32) | (u32)c.b, ((u64)(u32)c.pa << 32) | (u32)c.pb, &c });
        std::sort(ref.begin(), ref.end(), [](const Ref& a, const Ref& b) { return a.k != b.k ? a.k < b.k : a.k2 < b.k2; }); con.reserve(ref.size()); for (const Ref& q : ref) con.push_back(*q.c);
        for (Con& c : con) {   // carry impulses over from the last frame, wake sleepers that get pushed
            u64 k = key(c); auto it = std::lower_bound(warm.begin(), warm.end(), k, [](const Warm& a, u64 q) { return a.key < q; });
            for (; it != warm.end() && it->key == k; ++it) { const Con& o = old[it->i]; if (dot(o.n, c.n) < .9f) continue; int used = 0; for (int i = 0; i < c.np; i++) { int j = -1; float bd = 4e-4f; for (int q = 0; q < o.np; q++) { float d = len2(o.c[q].p - c.c[i].p); if (!(used >> q & 1) && d < bd) { bd = d; j = q; } } if (j < 0) continue; used |= 1 << j; c.c[i].jn = o.c[j].jn; vec3 t = o.t1 * o.c[j].j1 + o.t2 * o.c[j].j2; c.c[i].j1 = dot(t, c.t1); c.c[i].j2 = dot(t, c.t2); } }
            Body &A = BD[c.a], &B = BD[c.b]; if (A.asleep != B.asleep) { Body& s = A.asleep ? A : B; Body& m = A.asleep ? B : A; if (!m.fixed && len(m.velAt(c.c[0].p)) * tmin(1.f, m.m * 4 / tmax(s.m, 1e-4f)) > (s.nimble && m.nimble ? .03f : .34f)) wake(s); }
        }
    }
    void step(float dt) {
        LARGE_INTEGER q0, q1, q2; QueryPerformanceCounter(&q0); collide(); QueryPerformanceCounter(&q1); const int SUB = con.size() > 6000 ? 2 : con.size() > 3200 ? 3 : 4; float h = dt / SUB; act.clear(); act.push_back(0); si[0] = 0;
        for (int i = 1; i < MAXB; i++) { Body& b = BD[i]; if (!b.used) continue; b.v0 = b.v; b.w0 = b.w; if (b.fixed || b.asleep) { si[i] = 0; } else { si[i] = (int)act.size(); act.push_back(i); } }
        sb.resize(act.size()); SB z; z.v = z.w = z.pv = z.pw = z.dx = z.dt = V(0, 0, 0); z.im = z.top = z.own = z.rise = 0; z.iW = z.G = ident() * 0.f; sb[0] = z;
        for (size_t i = 1; i < act.size(); i++) { Body& b = BD[act[i]]; SB& s = sb[i]; s.v = b.v; s.w = b.w; s.dx = s.dt = V(0, 0, 0); s.im = b.im; s.iW = b.iW; s.G = inverse(b.iW) * b.im; s.own = pace(s); s.top = s.rise = 0; }
        // a contact can pass speed on but never make it: nobody leaves a step faster than the fastest thing that touched them
        for (Con& c : con) { const Body &A = BD[c.a], &B = BD[c.b]; if (A.fixed && len2(A.drive) > 0) sb[si[c.b]].top = tmax(sb[si[c.b]].top, len(A.drive)); if (B.fixed && len2(B.drive) > 0) sb[si[c.a]].top = tmax(sb[si[c.a]].top, len(B.drive)); if (!si[c.a] || !si[c.b]) continue; SB &a = sb[si[c.a]], &b = sb[si[c.b]];
            a.top = tmax(a.top, b.own); b.top = tmax(b.top, a.own); }
        for (Con& c : con) {
            const SB &A = sb[si[c.a]], &B = sb[si[c.b]];
            for (int i = 0; i < c.np; i++) { CPt& p = c.c[i]; auto em = [&](vec3 d) { vec3 a = cross(p.ra, d), b = cross(p.rb, d); float k = A.im + B.im + dot(a, A.iW * a) + dot(b, B.iW * b); return k > 0 ? 1 / k : 0.f; }; p.mn = em(c.n); p.m1 = em(c.t1); p.m2 = em(c.t2); p.rvn = dot(c.n, B.v + cross(B.w, p.rb) - A.v - cross(A.w, p.ra)); p.jt = 0; }
        }
        float hz = 60, hzS = 60; auto soft = [&](float f, float& bias, float& ms, float& is) { float z2 = 10, om = TAU * f, a1 = 2 * z2 + h * om, a2 = h * om * a1, a3 = 1 / (1 + a2); bias = om / a1; ms = a2 * a3; is = a3; }; float b0, m0, i0, b1, m1, i1; soft(hz * .5f, b0, m0, i0); soft(hzS, b1, m1, i1);
        for (int s = 0; s < SUB; s++) {
            for (size_t i = 1; i < sb.size(); i++) { sb[i].pv = sb[i].pw = V(0, 0, 0); sb[i].v.y -= 9.81f * h; sb[i].w *= 1 / (1 + h * .15f); }
            for (Con& c : con) { SB &A = sb[si[c.a]], &B = sb[si[c.b]]; for (int i = 0; i < c.np; i++) { CPt& p = c.c[i]; vec3 J = c.n * p.jn + c.t1 * p.j1 + c.t2 * p.j2; A.v -= J * A.im; A.w -= A.iW * cross(p.ra, J); B.v += J * B.im; B.w += B.iW * cross(p.rb, J); } }
            // last step's push on a crumb that was wedged under something heavy must not fire it off once the weight is gone
            for (size_t i = 1; i < sb.size(); i++) cap(sb[i]);
            solve(h, true, b0, m0, i0, b1, m1, i1);
            for (size_t i = 1; i < sb.size(); i++) { SB& q = sb[i]; cap(q); float a = len(q.pv), b = len(q.pw); if (!(a < 1e5f) || !(b < 1e5f)) q.pv = q.pw = V(0, 0, 0); else { if (a > 2.5f) q.pv *= 2.5f / a; if (b > 12) q.pw *= 12 / b; } q.rise += q.v.y * h; q.dx += (q.v + q.pv) * h; q.dt += (q.w + q.pw) * h; }
            solve(h, false, b0, m0, i0, b1, m1, i1);
        }
        for (Con& c : con) { SB &A = sb[si[c.a]], &B = sb[si[c.b]]; if (c.rest < .01f) continue; for (int i = 0; i < c.np; i++) { CPt& p = c.c[i]; if (p.rvn > -1.f || p.jt == 0) continue; float vn = dot(c.n, B.v + cross(B.w, p.rb) - A.v - cross(A.w, p.ra)), j = -p.mn * (vn + c.rest * p.rvn), nj = tmax(p.jn + j, 0.f); j = nj - p.jn; p.jn = nj; vec3 J = c.n * j; A.v -= J * A.im; A.w -= A.iW * cross(p.ra, J); B.v += J * B.im; B.w += B.iW * cross(p.rb, J); } }
        for (size_t i = 1; i < act.size(); i++) {
            Body& b = BD[act[i]]; SB& s = sb[i]; cap(s); float sp = len(s.v); if (sp > 60) s.v *= 60 / sp; if (!(len2(s.dx) < 9) || !(len2(s.dt) < 9)) s.dx = s.dt = V(0, 0, 0);
            b.v = s.v; b.w = s.w; b.x += s.dx; float a = len(s.dt); if (a > 1e-9f) b.q = qaxis(s.dt * (1 / a), a) * b.q; updRot(b); updAabb(b); b.age += dt; if (b.lo.y < -.25f) { b.x.y -= b.lo.y; b.v.y = tmax(b.v.y, 0.f); updAabb(b); }
            float e = len2(b.v) + len2(b.w) * b.rad * b.rad; float calm = b.vehicle || b.held ? .006f : b.nimble ? .0006f : .006f + clampf(b.age - 1.f, 0, 3) * .035f; if (e < calm) { b.still += dt; b.v *= .94f; b.w *= .90f; if (b.still > .35f &&!b.vehicle && !b.held) { b.asleep = true; b.v = b.w = V(0, 0, 0); } } else b.still = 0;
        }
        nContacts = (int)con.size(); QueryPerformanceCounter(&q2); LARGE_INTEGER qf; QueryPerformanceFrequency(&qf); msC += (q1.QuadPart - q0.QuadPart) * 1000.f / qf.QuadPart; msS += (q2.QuadPart - q1.QuadPart) * 1000.f / qf.QuadPart; nStep++; harvest();
    }
    void solve(float h, bool bias, float b0, float m0, float i0, float b1, float m1, float i1) {
        for (Con& c : con) {
            SB &A = sb[si[c.a]], &B = sb[si[c.b]]; if (A.im == 0 && B.im == 0) continue; bool st = A.im == 0 || B.im == 0;
            for (int i = 0; i < c.np; i++) {
                CPt& p = c.c[i]; vec3 dv = B.v + cross(B.w, p.rb) - A.v - cross(A.w, p.ra);
                float mx = c.fr * p.jn, j1 = clampf(p.j1 - p.m1 * (dot(dv, c.t1) + c.d1), -mx, mx), j2 = clampf(p.j2 - p.m2 * (dot(dv, c.t2) + c.d2), -mx, mx); vec3 J = c.t1 * (j1 - p.j1) + c.t2 * (j2 - p.j2); p.j1 = j1; p.j2 = j2;
                A.v -= J * A.im; A.w -= A.iW * cross(p.ra, J); B.v += J * B.im; B.w += B.iW * cross(p.rb, J);
            }
            for (int i = 0; i < c.np; i++) {
                CPt& p = c.c[i]; float s = p.sep + dot(c.n, B.dx + cross(B.dt, p.rb) - A.dx - cross(A.dt, p.ra)), bs = s > 0 ? s / h : 0;
                // overlap is undone with a push that only moves things and is forgotten right after: it never turns into speed
                if (bias && s < 0) { float pj = -p.mn * (st ? m1 : m0) * (dot(c.n, B.pv + cross(B.pw, p.rb) - A.pv - cross(A.pw, p.ra)) + tmax((st ? b1 : b0) * s, -2.5f)); if (pj > 0) { vec3 J = c.n * pj; A.pv -= J * A.im; A.pw -= A.iW * cross(p.ra, J); B.pv += J * B.im; B.pw += B.iW * cross(p.rb, J); } }
                float vn = dot(c.n, B.v + cross(B.w, p.rb) - A.v - cross(A.w, p.ra)), j = -p.mn * (vn + bs), nj = tmax(p.jn + j, 0.f); j = nj - p.jn; p.jn = nj; p.jt = tmax(p.jt, nj);
                vec3 J = c.n * j; A.v -= J * A.im; A.w -= A.iW * cross(p.ra, J); B.v += J * B.im; B.w += B.iW * cross(p.rb, J);
            }
        }
    }
    void harvest() {   // hard contacts become knocks you hear and hits that can break things
        hits.clear(); static int tick = 0; tick++;
        if (tick % 5 == 0) for (const Con& c : con) if (c.a && (BD[c.a].vehicle || BD[c.b].vehicle)) {   // tonnes of tank standing on something: it gives a little, over and over
            int o = BD[c.a].vehicle ? c.b : c.a; if (BD[o].item < 0) continue; float j = 0; vec3 p = c.c[0].p; for (int k = 0; k < c.np; k++) if (c.c[k].jt > j) { j = c.c[k].jt; p = c.c[k].p; } float F = j * 240; if (F > 25000 && hits.size() < 6) hits.push_back({ o, BD[o].serial, p, BD[c.a].vehicle ? c.n : -c.n, tmin(F * .010f, 9000.f), 0 });
        }
        size_t i = 0; while (i < con.size()) {
            size_t j = i; float best = 0; const CPt* bp = 0; const Con* bc = 0; for (; j < con.size() && con[j].a == con[i].a && con[j].b == con[i].b; j++) for (int k = 0; k < con[j].np; k++) { const CPt& p = con[j].c[k]; if (p.jt <= 0 || p.rvn > -.3f) continue; float e = .5f * p.mn * p.rvn * p.rvn; if (e > best) { best = e; bp = &p; bc = &con[j]; } }
            if (bp) {
                const Body &A = BD[bc->a], &B = BD[bc->b]; float E = best * tmin(4.f, 1.f + .5f * (j - i)); int ma = bc->a ? ringOf(PC[bc->pa]) : (int)M_ASPHALT, mb = ringOf(bc->a ? PC[bc->pb] : PC[B.pc[0]]);
                if (E > .00003f && g_sfx.size() < 200) { if (bc->a && A.item != -1) g_sfx.push_back({ 0, bp->p, E, ma, A.rad, (float)B.m }); g_sfx.push_back({ 0, bp->p, E, mb, B.rad, (float)A.m }); }
                // pieces settling onto the ground or each other just knock; it takes a real fall to break them further
                if (!A.vehicle && !B.vehicle && (!bc->a || A.item == B.item || (A.fixed && A.item < 0) || (B.fixed && B.item < 0))) E *= clampf((-bp->rvn - 2.f) / 4.f, 0, 1) * (bc->a ? .5f : 1.f);
                if (E > .8f && bp->rvn < -.8f) { if (bc->a && A.item >= 0) hits.push_back({ bc->a, A.serial, bp->p, -bc->n, E, bc->b }); if (B.item >= 0) hits.push_back({ bc->b, B.serial, bp->p, bc->n, E, bc->a }); }
            }
            i = j;
        }
        std::sort(hits.begin(), hits.end(), [](const Hit& a, const Hit& b) { return a.E > b.E; });
    }
};
static Phys PH;

// ---------------------------------------------------------------- breaking
static float g_lastArea;   // surface torn open by the last smash
static int g_afterBy = 0, g_afterItem = -1; static float g_afterM = 0, g_afterV = 0, g_afterAge = 0; static vec3 g_afterAt = { 0, 0, 0 };   // for the self-test: the hardest thing that ran into something
static float g_after[4], g_afterE; static int g_afterN[4]; static bool g_byItself = false;   // g_byItself: the solver is breaking things, not you. The rest is for the self-test: what broke without a tool (ground, own pieces, other things, load)
static float surfArea(const Piece& p) { float s = 0; for (const Face& f : p.f) { vec3 n = V(0, 0, 0); for (int i = 1; i + 1 < f.n; i++) n += cross(p.v[p.ix[f.s + i]] - p.v[p.ix[f.s]], p.v[p.ix[f.s + i + 1]] - p.v[p.ix[f.s]]); s += len(n) * .5f; } return s; }
static float boxDist(const Piece& p, vec3 q) { vec3 d = vmax(vmax(p.lo - q, q - p.hi), V(0, 0, 0)); return len(d); }

static void dentPiece(Piece& p, vec3 c, vec3 d, float R, float depth) {
    auto D = [&](vec3 x) { float r = len(x - c) / R; if (r >= 1) return 0.f; float k = 1 - r * r; return depth * k * k * (.55f + .9f * vnoise(x * (5.f / tmax(R, .08f)) + d * 7.f)); };
    bool any = false; std::vector<vec3> nv = p.v; for (vec3& v : nv) { float k = D(v); if (k > 1e-5f) any = true; v += d * k; } if (!any) return;
    for (size_t i = 0; i < p.ix.size(); i++) { vec3 x = p.v[p.ix[i]]; const float e = .004f; float g0 = D(x); if (g0 <= 0) continue; vec3 g = V(D(x + V(e, 0, 0)) - g0, D(x + V(0, e, 0)) - g0, D(x + V(0, 0, e)) - g0) * (1 / e); vec3 n = p.cn[i]; float dn = dot(d, n), k = 1 + dot(g, d); n = n - g * (dn / (fabsf(k) < .3f ? .3f : k)); p.cn[i] = norm(n); }
    p.v = nv; refresh(p); p.wear = tmin(1.f, p.wear + depth * 14 * tmax(0.f, 1 - boxDist(p, c) / R)); if (p.vb >= 0) p.vn = -p.vn;   // negative count: geometry changed, upload again
}

static int g_stamp = 0; static std::vector<int> g_mark;
// Finds what is still held together after bonds changed; loose groups become bodies of their own.
static void splitBody(int bi, std::vector<int>* born) {
    if (g_mark.empty()) g_mark.assign(MAXP, 0);
    int base = ++g_stamp; std::vector<std::vector<int>> comp; std::vector<int> st; { Body& B = BD[bi]; for (int id : B.pc) PC[id].body = bi; }
    for (int id : BD[bi].pc) {
        if (g_mark[id] == base) continue; comp.push_back({}); auto& c = comp.back(); st.assign(1, id); g_mark[id] = base;
        while (!st.empty()) { int k = st.back(); st.pop_back(); c.push_back(k); for (Bond& b : PC[k].bonds) if (g_mark[b.o] != base) { g_mark[b.o] = base; st.push_back(b.o); } }
    }
    if (comp.empty()) { freeBody(bi); return; }
    size_t keep = 0; float bv = -1; for (size_t i = 0; i < comp.size(); i++) { float v = 0; for (int id : comp[i]) v += PC[id].vol * MT[PC[id].mat].rho + (PC[id].anchored ? 1e5f : 0); if (v > bv) { bv = v; keep = i; } }
    Body src = Body(); { Body& B = BD[bi]; src.x = B.x; src.v = B.v; src.w = B.w; src.q = B.q; src.R = B.R; src.lc = B.lc; src.item = B.item; src.tipped = B.tipped; src.chewed = B.chewed; src.ghost = B.ghost; }
    BD[bi].pc = comp[keep]; rebuild(bi); if (born) born->push_back(bi);
    for (size_t i = 0; i < comp.size(); i++) {
        if (i == keep) continue; float v = 0; vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; bool anch = false; for (int id : comp[i]) { v += PC[id].vol; lo = vmin(lo, PC[id].lo); hi = vmax(hi, PC[id].hi); anch |= PC[id].anchored; }
        Xf T = src.xf(); int nb = -1; bool small = v < 1.6e-7f || (!anch && ((g_live > 700 && v < 2e-6f) || (g_live > 1100 && v < 2.5e-5f) || (g_live > 1600 && v < 2e-4f) || (g_live > 2200 && v < 8e-4f))); if (!small) nb = allocBody();
        if (nb < 0) { for (int id : comp[i]) { Piece& p = PC[id]; if (g_chipReq.size() < 700) g_chipReq.push_back({ T * p.com, src.velAt(T * p.com), p.mat, p.col, clampf(cbrtf(p.vol), .003f, .03f) }); freePiece(id); } continue; }
        Body& N = BD[nb]; N.item = src.item; N.tipped = src.tipped; N.chewed = src.chewed; N.ghost = src.ghost; N.x = src.x; N.q = src.q; N.R = src.R; N.lc = src.lc; N.v = src.v; N.w = src.w; N.pc = comp[i]; rebuild(nb); if (born) born->push_back(nb);
    }
}

// The heart of the game. E joules arrive at p (world) travelling along d; J is the push in newton seconds.
static void smash(int bi, vec3 Pw, vec3 dw, float E, float J, float jitter = .35f) {
    g_lastArea = 0; Body& B = BD[bi]; if (!B.used || bi == 0) return;
    if (B.item < 0) { if (!B.fixed) { wake(B); vec3 j = dw * J; B.v += j * B.im; B.w += B.iW * cross(Pw - B.x, j); } return; }
    int item0 = B.item; ItemState& it = IT[B.item]; it.lastHit = Pw; it.hits++; if (!g_byItself) it.touched = true; Xf T = B.xf(); vec3 p = inv(T, Pw), d = tmul(B.R, dw); float ce = cbrtf(E), reach = tmin(ce * .17f, 5.f) + .02f; bool wasFixed = B.fixed; vec3 v0 = B.v; (void)v0;
    std::vector<int> near; query(B, p - V(reach, reach, reach), p + V(reach, reach, reach), [&](int id) { if (boxDist(PC[id], p) < reach) near.push_back(id); });
    std::sort(near.begin(), near.end(), [](int a, int b) { return PC[a].part != PC[b].part ? PC[a].part < PC[b].part : a < b; });
    float area = 0, crackSize = 0; int crackMat = -1; float crackE = 0; bool changed = false;
    // 1. cracks. Pieces of one part share crack planes, so a crack runs on through the whole bottle.
    struct Grp { size_t a, b; float R, D; int mat; bool ice; }; std::vector<Grp> gr;
    for (size_t a = 0; a < near.size();) {
        size_t b = a; float kf = 0, D = 1e9f, me = 0; int m = 0; bool ice = false; while (b < near.size() && PC[near[b]].part == PC[near[a]].part) { const Piece& q = PC[near[b]]; const Mat& mq = ruleOf(q); if (mq.crack > kf) { kf = mq.crack; m = ringOf(q); me = mq.minE; ice = iceRules(q); } D = tmin(D, boxDist(q, p)); b++; }
        if (kf > 0 && E > me) { float R = kf * ce - D * .8f; if (R > .006f) gr.push_back({ a, b, R, D, m, ice }); } a = b;
    }
    if (gr.size() > 36) { std::sort(gr.begin(), gr.end(), [](const Grp& a, const Grp& b) { return a.D / a.R < b.D / b.R; }); gr.resize(36); }
    float few = clampf(14.f / tmax((size_t)1, gr.size()), .3f, 1.f); if (g_live > 2600) few *= .5f;
    std::vector<int> pcs = B.pc; std::vector<char> dead; std::vector<Cell> cells; std::vector<vec3> sites; std::vector<int> src; bool full = g_freeP.size() < 3000;
    for (Grp& g : gr) {
        if (full) break; src.clear(); vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo; for (size_t i = g.a; i < g.b; i++) { const Piece& q = PC[near[i]]; if (boxDist(q, p) < g.R && (!g.ice || iceRules(q))) { src.push_back(near[i]); lo = vmin(lo, q.lo); hi = vmax(hi, q.hi); } }
        if (src.empty()) continue; const Mat& mt = g.ice ? ICE : MT[g.mat]; vec3 S = V(1, 1, 1), sz = hi - lo; if (PC[src[0]].grain < 3) S[PC[src[0]].grain] = mt.aniso; float ext = maxc(sz * S), mid = sz.x + sz.y + sz.z - maxc(sz) - tmin(sz.x, tmin(sz.y, sz.z));
        float span = tmin(ext, 2 * g.R), can = tmax(1.f, span / mt.frag) * tmax(1.f, tmin(mid, 2 * g.R) / mt.frag); int N = (int)tmin(mt.sites * few, can * 1.1f + rnd()); if (N < 2) { if (ext > mt.frag * .6f && rnd() < .6f) N = 2; else continue; }
        sites.clear(); std::vector<float> cum; float tot = 0; for (int id : src) { tot += PC[id].vol; cum.push_back(tot); } float r0 = g.R * .3f;
        for (int tries = 0; tries < N * 14 && (int)sites.size() < N; tries++) {
            size_t k = std::lower_bound(cum.begin(), cum.end(), rnd() * tot) - cum.begin(); const Piece& q = PC[src[tmin(k, src.size() - 1)]]; vec3 s = V(0, 0, 0); float ws = 0; for (int i = 0; i < 4; i++) { float w = rnd(); s += q.v[rndi((int)q.v.size())] * w; ws += w; } s = s * (1 / tmax(ws, 1e-6f)); float dd = len(s - p) / r0;
            if (rnd() < 1 / (1 + dd * dd) + .04f) sites.push_back(s);
        }
        if (sites.size() < 2) continue; cells.clear(); voronoi(src, sites, S, cells); if (cells.size() <= src.size()) continue;
        // swap the old pieces for the new ones and glue back what the crack did not reach
        std::sort(cells.begin(), cells.end(), [](const Cell& a, const Cell& b) { return a.src < b.src; }); struct Sub { int id, cell, src; bool loose; }; std::vector<Sub> sub; std::vector<std::pair<int, int>> links; bool ok = true; float before = 0, after = 0;
        for (Cell& c : cells) { int id = allocPiece(); if (id < 0) { ok = false; break; } c.p.live = true; c.p.body = bi; c.p.anchored = PC[c.src].anchored && c.p.lo.y < PC[c.src].lo.y + .03f; PC[id] = c.p; after += surfArea(c.p); sub.push_back({ id, c.cell, c.src, len(c.p.com - p) < g.R * .72f }); }
        if (!ok) { for (Sub& s : sub) freePiece(s.id); continue; }
        for (int id : src) before += surfArea(PC[id]); area += tmax(0.f, after - before) * .5f; crackMat = g.D <= .02f || crackMat < 0 ? g.mat : crackMat; crackE = tmax(crackE, E); crackSize = tmax(crackSize, ext); changed = true;
        for (size_t i = 0; i < sub.size(); i++) for (size_t j = i + 1; j < sub.size(); j++) { if (sub[i].cell != sub[j].cell && (sub[i].loose || sub[j].loose)) continue; if (sub[i].src != sub[j].src) { bool ad = false; for (Bond& b : PC[sub[i].src].bonds) if (b.o == sub[j].src) { ad = true; break; } if (!ad) continue; } tryBond(sub[i].id, sub[j].id, false); }
        for (int id : src) for (size_t k = 0; k < PC[id].bonds.size(); k++) { int o = PC[id].bonds[k].o; if (std::find(src.begin(), src.end(), o) == src.end()) links.push_back({ id, o }); }
        for (auto& l : links) {
            float str = 0, ar = 0, cap = 1e30f; vec3 bp = V(0, 0, 0), bn = bp; for (Bond& b : PC[l.first].bonds) if (b.o == l.second) { str = b.str; ar = b.area; cap = b.cap; bp = b.p; bn = b.n; } int got = 0; float gotA = 0;
            for (Sub& s : sub) { if (s.src != l.first) continue; vec3 q, n; float a = touchArea(PC[s.id], PC[l.second], q, n); if (a > 1e-7f) { bool same = PC[s.id].part == PC[l.second].part; if (s.loose && !same && rnd() < .75f) continue; addBond(s.id, l.second, str * a / tmax(ar, a), a, q, n); PC[s.id].bonds.back().cap = cap * a / tmax(ar, a); PC[l.second].bonds.back().cap = PC[s.id].bonds.back().cap; got++; gotA += a; } }
            if (!got && gotA == 0) { float bd = .12f; int bs = -1; for (Sub& s : sub) if (s.src == l.first && !s.loose) { float q = boxDist(PC[s.id], bp); if (q < bd) { bd = q; bs = s.id; } } if (bs >= 0) { addBond(bs, l.second, str * .6f, ar * .6f, bp, bn); PC[bs].bonds.back().cap = cap * .6f; PC[l.second].bonds.back().cap = cap * .6f; } }
        }
        for (int id : src) { PC[id].body = -2; } for (Sub& s : sub) pcs.push_back(s.id);
        for (int id : src) { size_t k = std::find(pcs.begin(), pcs.end(), id) - pcs.begin(); pcs[k] = pcs.back(); pcs.pop_back(); freePiece(id); }
        for (size_t i = g.a; i < g.b; i++) if (std::find(src.begin(), src.end(), near[i]) != src.end()) near[i] = -1;
        float dm = 0; for (Sub& s : sub) dm += PC[s.id].vol * MT[PC[s.id].mat].rho; if (g_dust.size() < 60) g_dust.push_back({ Pw, dw, g.mat, tmin(1.f, area * 3 + g.R * .5f), g.R, PC[sub[0].id].col });
    }
    // 2. dents in anything ductile
    float dentE = 0; int dentMat = -1; for (int id : near) { if (id < 0) continue; Piece& q = PC[id]; if (q.body == -2 || !q.live || icy(q)) continue; const Mat& mt = MT[q.mat]; if (mt.dent <= 0 || E < mt.minE) continue; float depth = tmin(mt.dent * .36f * ce, .30f), R = tmin(depth * 3.2f + .05f, 1.3f); if (boxDist(q, p) > R) continue; float w0 = q.wear; dentPiece(q, p, d, R, depth); area += (q.wear - w0) * tmin(R * R, surfArea(q) * .5f) * .6f; dentE = E; if (metal(q.mat)) dentMat = q.mat; changed = true; }
    // 3. seams
    float seam = 0; int seamMat = -1; float rho = .10f + .030f * ce; std::vector<std::pair<int, int>> cut; std::vector<int> probe; float rb = tmin(rho * 4, 7.f); { std::vector<char> seen; }
    for (int id : pcs) { Piece& q = PC[id]; if (boxDist(q, p) > rb) continue; for (Bond& b : q.bonds) { if (b.o < id) continue; float r = len(b.p - p), Eb = E * .32f * expf(-r / rho); if (Eb > b.str * (.8f + .4f * rnd()) * (icy(q) || icy(PC[b.o]) ? .25f : 1.f)) { cut.push_back({ id, b.o }); seam += b.area * (q.mat == M_PAPER ? .04f : 1.f); seamMat = q.mat; } } }
    for (auto& c : cut) dropBond(c.first, c.second); area += seam * .8f; if (!cut.empty()) changed = true;
    // 4. new bodies, and the push
    if (changed) {
        B.pc = pcs; std::vector<int> born; if (wasFixed) { B.stress = true; } splitBody(bi, &born); float mass = 0; for (int k : born) if (!BD[k].fixed) { float r = len(BD[k].x - Pw); mass += BD[k].m * expf(-r / (rho * 1.5f)); } float burst = crackMat >= 0 ? tmin(3.5f, sqrtf(2 * E * .03f / tmax(mass, .02f))) : 0;
        for (int k : born) { Body& N = BD[k]; if (N.fixed) continue; float r = len(N.x - Pw), w = expf(-r / (rho * 1.5f)); vec3 out = norm(N.x - Pw + rndDir() * .02f); vec3 dv = dw * tmin(J * w / tmax(mass, .02f), 26.f) + (out + rndDir() * jitter) * (burst * w * rnd(.4f, 1.2f)); if (born.size() == 1) { vec3 j = dw * J; N.v += j * N.im; N.w += N.iW * cross(Pw - N.x, j); } else { N.v += dv; N.w += rndDir() * (len(dv) * rnd(0, 1.2f) / tmax(N.rad, .05f) * .5f); } }
        vec3 e = V(1, 1, 1) * (rho + .3f); wakeBox(Pw - e, Pw + e);
    } else if (!B.fixed) { wake(B); vec3 j = dw * J; float mv = J * B.im; if (mv > 14) j = j * (14 / mv); B.v += j * B.im; B.w += B.iW * cross(Pw - B.x, j); float s = len(B.w); if (s > 18) B.w *= 18 / s; }
    if (g_sfx.size() < 260) { if (crackMat >= 0) g_sfx.push_back({ 1, Pw, crackE, crackMat, crackSize, area, item0 }); if (dentMat >= 0) g_sfx.push_back({ 2, Pw, dentE, dentMat, .5f, area, item0 }); if (seam > 0 && crackMat < 0 && dentMat < 0) g_sfx.push_back({ 3, Pw, E, seamMat, seam, area, item0 }); }
    it.broken += area; g_lastArea = area;
}

static void explode(vec3 c, float E, float R) {
    struct T { int b, serial; float d; vec3 p; }; std::vector<T> t; vec3 e = V(R, R, R); wakeBox(c - e, c + e);
    for (int i = 1; i < MAXB; i++) {
        Body& b = BD[i]; if (!b.used || b.lo.x > c.x + R || b.hi.x < c.x - R || b.lo.y > c.y + R || b.hi.y < c.y - R || b.lo.z > c.z + R || b.hi.z < c.z - R) continue;
        Xf X0 = b.xf(); vec3 q = inv(X0, c); float bd = R; vec3 bp = q; query(b, q - e, q + e, [&](int id) { const Piece& p = PC[id]; vec3 k = vmin(vmax(q, p.lo), p.hi); float d = len(k - q); if (d < bd) { bd = d; bp = mix(k, p.com, .1f); } }); if (bd < R) t.push_back({ i, b.serial, bd, X0 * bp });
    }
    std::sort(t.begin(), t.end(), [](const T& a, const T& b) { return a.d < b.d; }); int n = 0;
    for (T& k : t) { Body& b = BD[k.b]; if (!b.used || b.serial != k.serial) continue; float f = 1 / (1 + k.d * k.d * 1.6f), Eb = E * f * f; vec3 dir = norm(k.p - c + V(0, .35f, 0) * tmax(k.d, .3f)); float a = b.rad * b.rad * 2; float J = tmin(cbrtf(E * E) * .05f * f * tmin(a, 3.f), b.m * 22 * f); if (n++ < 40 && b.item >= 0) smash(k.b, k.p, dir, Eb, J, .6f); else if (!b.fixed) { wake(b); b.v += dir * (J * b.im); b.w += rndDir() * (4 * f); } }
}

// Slices a body along a plane. The saw cuts the pieces within r of c; the sword hands over the list of pieces it got through.
static float sliceBody(int bi, vec3 c, vec3 n, float r, const std::vector<int>* only = 0, std::vector<int>* born = 0) {
    Body& B = BD[bi]; if (!B.used || B.item < 0) return 0; Xf T = B.xf(); vec3 lc = inv(T, c), ln = tmul(B.R, n); float d = dot(ln, lc), area = 0; std::vector<int> hit, near; if (only) hit = *only; else query(B, lc - V(r, r, r), lc + V(r, r, r), [&](int id) { if (boxDist(PC[id], lc) < r) hit.push_back(id); }); bool ch = false; int mat = -1; Piece tmp;
    for (int id : hit) {
        if (PC[id].mat == M_WATER) continue; if (g_freeP.size() < 500) break; int k = clipPiece(PC[id], ln, d, tmp); if (k != 1) continue; Piece a = tmp; if (clipPiece(PC[id], -ln, -d, tmp) != 1) continue; Piece b = tmp; if (tmin(a.vol, b.vol) < 1e-8f) continue; int ia = allocPiece(), ib = allocPiece(); if (ia < 0 || ib < 0) break;
        a.live = b.live = true; a.body = b.body = bi; float lo = PC[id].lo.y + .03f; a.anchored = PC[id].anchored && a.lo.y < lo; b.anchored = PC[id].anchored && b.lo.y < lo; area += surfArea(a) + surfArea(b) - surfArea(PC[id]); a.bonds.clear(); b.bonds.clear(); a.vb = b.vb = -1; PC[ia] = a; PC[ib] = b; mat = a.mat;
        auto bonds = PC[id].bonds; for (Bond& o : bonds) { int s[2] = { ia, ib }; bool got = false; for (int q : s) { vec3 p, nn; float ar = touchArea(PC[q], PC[o.o], p, nn); if (ar < 1e-7f) continue; vec3 oc = PC[o.o].com; if ((dot(ln, oc) - d) * (dot(ln, PC[q].com) - d) < 0 && fabsf(dot(ln, o.n)) > .9f) continue; addBond(q, o.o, o.str * tmin(1.f, ar / o.area), ar, p, nn); PC[q].bonds.back().cap = o.cap; PC[o.o].bonds.back().cap = o.cap; got = true; } if (!got) { int q = dot(ln, o.p) < d ? ia : ib; addBond(q, o.o, o.str, o.area, o.p, o.n); PC[q].bonds.back().cap = o.cap; PC[o.o].bonds.back().cap = o.cap; } }
        size_t k2 = std::find(B.pc.begin(), B.pc.end(), id) - B.pc.begin(); B.pc[k2] = ia; B.pc.push_back(ib); freePiece(id); ch = true; near.push_back(ia); near.push_back(ib);
    }
    if (!only) { near.clear(); for (int id : B.pc) if (boxDist(PC[id], lc) < r) near.push_back(id); } float rs = only ? 1e9f : r * 1.1f;
    // seams that lie in the cut
    std::vector<std::pair<int, int>> cut; for (int id : near) for (Bond& b : PC[id].bonds) if ((only || b.o > id) && (dot(ln, PC[id].com) - d) * (dot(ln, PC[b.o].com) - d) < 0 && len(b.p - lc) < rs && (!only || fabsf(dot(ln, b.p) - d) < .02f)) cut.push_back({ id, b.o }); for (auto& x : cut) dropBond(x.first, x.second);
    if (ch || !cut.empty()) { bool fx = B.fixed; int item = B.item; if (fx) B.stress = true; splitBody(bi, born); IT[item].broken += area * .5f; IT[item].lastHit = c; IT[item].hits++; IT[item].touched = true; } (void)mat; return area;
}

// A sword stroke: the blade sweeps the plane through o with normal n, moving along `edge` in front of f. What it meets is taken in the
// order it gets there; every square centimeter costs energy by material, and when there is none left the blade is stuck.
struct Slash { float area = 0, spent = 0; bool stopped = false; vec3 stop, first; int stopMat = -1, stopBody = 0, firstMat = -1, cuts = 0, wires = 0; bool metalCut = false; u32 col = 0xffffffff; struct Hit { int body, serial, mat; vec3 p; }; std::vector<Hit> brittle; };
static std::vector<std::string>* g_slashLog = 0;   // self-test: why a piece in the plane was left alone
static void slashNote(const char* why, const Piece& p, float a0, float a1, float x, float y) { if (!g_slashLog || g_slashLog->size() > 40) return; char b[200]; snprintf(b, sizeof b, "%s: %s %.4f..%.4f, %d corners %d faces, %.4f %.4f", why, MT[p.mat].name, a0, a1, (int)p.v.size(), (int)p.f.size(), x, y); g_slashLog->push_back(b); }
static Slash slashWorld(vec3 o, vec3 f, vec3 n, vec3 edge, float reach, float E) {
    struct C { float s; int body, piece, mat; float cost; vec3 p; }; std::vector<C> c; Slash S; Piece tmp; const float W = .80f;   // half the arc, as a tangent
    for (int i = 1; i < MAXB; i++) {
        Body& b = BD[i]; if (!b.used || b.item < 0 || b.held) continue; vec3 q = vmax(vmax(b.lo - o, o - b.hi), V(0, 0, 0)); if (len2(q) > reach * reach) continue;
        Xf T = b.xf(); vec3 lo = inv(T, o), ln = tmul(b.R, n), lf = tmul(b.R, f), le = tmul(b.R, edge), h = V(reach, reach, reach); float d = dot(ln, lo);
        query(b, lo - h, lo + h, [&](int id) {
            const Piece& p = PC[id]; float a0 = 1e9f, a1 = -1e9f; for (vec3 v : p.v) { float k = dot(ln, v) - d; a0 = tmin(a0, k); a1 = tmax(a1, k); } if (a0 > -1e-4f || a1 < 1e-4f) return;
            int cr = clipPiece(p, ln, d, tmp); if (cr != 1) { slashNote("clip", p, a0, a1, (float)cr, 0); return; } const Face* cf = 0; for (const Face& x : tmp.f) if (dot(x.nrm, ln) > .99f && fabsf(dot(ln, tmp.v[tmp.ix[x.s]]) - d) < 1e-4f) cf = &x; if (!cf || cf->n < 3) { float bn = -1, bd = 0; for (const Face& x : tmp.f) if (dot(x.nrm, ln) > bn) { bn = dot(x.nrm, ln); bd = x.d - d; } slashNote("no face", p, a0, a1, bn, bd); return; }
            { float ck = dot(ln, tmp.com) - d; if (ck > 0 || ck < a0) slashNote("center outside", p, a0, a1, ck, tmp.vol * 1e6f); }
            vec3 m = V(0, 0, 0), s = m; vec3 v0 = tmp.v[tmp.ix[cf->s]]; float near_ = 1e9f; vec3 np = v0; for (int k = 0; k < cf->n; k++) { vec3 v = tmp.v[tmp.ix[cf->s + k]]; m += v; if (k > 1) s += cross(tmp.v[tmp.ix[cf->s + k - 1]] - v0, v - v0); } m = m * (1.f / cf->n);
            for (int k = 0; k <= cf->n; k++) { vec3 v = k < cf->n ? mix(tmp.v[tmp.ix[cf->s + k]], m, .25f) : m; vec3 z = v - lo; float fw = dot(z, lf), sd = fabsf(dot(z, le)), l = len(z); if (fw < .05f || sd > fw * W || l > reach) continue; if (l < near_) { near_ = l; np = v; } }
            if (near_ > 1e8f) { slashNote("out of the arc", p, a0, a1, dot(m - lo, lf), dot(m - lo, le)); return; } float ar = len(s) * .5f * 1e4f, k = cutCost(ringOf(p)); vec3 z = np - lo; c.push_back({ dot(z, le) / len(z) + len(z) * .15f, i, id, ringOf(p), k >= 1e8f ? k : k < 0 ? 14.f : ar * k, T * np });
        });
    }
    std::sort(c.begin(), c.end(), [](const C& a, const C& b) { return a.s < b.s; }); std::vector<std::pair<int, std::vector<int>>> by;
    for (C& x : c) {
        if (S.firstMat < 0 && x.mat != M_WATER) { S.firstMat = x.mat; S.first = x.p; S.col = PC[x.piece].col; } if (x.cost > E - S.spent) { S.stopped = true; S.stop = x.p; S.stopMat = x.mat; S.stopBody = x.body; break; } S.spent += x.cost;
        if (cutCost(x.mat) < 0) { bool dup = S.brittle.size() > 7; for (auto& h : S.brittle) if (h.body == x.body && len(h.p - x.p) < .25f) dup = true; if (!dup) S.brittle.push_back({ x.body, BD[x.body].serial, x.mat, x.p }); continue; }
        S.cuts++; if (metal(x.mat)) { if (x.cost < 4 && x.mat == M_STEEL) S.wires++; else S.metalCut = true; } auto k = by.begin(); while (k != by.end() && k->first != x.body) ++k; if (k == by.end()) { by.push_back({ x.body, {} }); k = by.end() - 1; } k->second.push_back(x.piece);
    }
    for (auto& g : by) {
        std::vector<int> born; S.area += sliceBody(g.first, o, n, reach, &g.second, &born); if (born.size() < 2 && !born.empty() && BD[born[0]].used && !BD[born[0]].fixed) { Body& b = BD[born[0]]; wake(b); b.v += edge * tmin(.9f, 7 * b.im); continue; }
        for (int k : born) { Body& b = BD[k]; if (!b.used || b.fixed) continue; wake(b); float sd = dot(n, b.x - o) > 0 ? 1.f : -1.f, m = tmin(1.f, 5 * b.im); b.v += n * (sd * .45f * m) + edge * (.55f * m); }   // the halves come apart, the upper one slides off
    }
    vec3 r = V(reach, reach, reach); wakeBox(o - r, o + r); return S;
}

// Load paths: weight flows through the bonds to the ground like current through resistors. Bonds that carry too much let go.
static void solveLoads(int bi, bool calibrate) {
    Body& B = BD[bi]; int n = (int)B.pc.size(); if (n < 4) return; static std::vector<int> idx; if (idx.empty()) idx.assign(MAXP, -1); for (int i = 0; i < n; i++) idx[B.pc[i]] = i;
    struct E { int a, b; float c; }; std::vector<E> ed; std::vector<float> dg(n, 0), w(n), u(n), r(n), z(n), p(n), q(n); auto cond = [](const Bond& b, float j) { return b.area * 1e4f * j * (.35f + .65f * fabsf(b.n.y)) + .01f; };
    for (int i = 0; i < n; i++) { Piece& P = PC[B.pc[i]]; w[i] = P.vol * MT[P.mat].rho * 9.81f; u[i] = calibrate ? 0 : P.u; if (P.anchored) dg[i] += 4000; for (Bond& b : P.bonds) if (b.o > B.pc[i]) { float c = cond(b, tmin(MT[P.mat].joint, MT[PC[b.o].mat].joint)); ed.push_back({ i, idx[b.o], c }); dg[i] += c; dg[idx[b.o]] += c; } }
    auto mul = [&](std::vector<float>& x, std::vector<float>& y) { for (int i = 0; i < n; i++) y[i] = dg[i] * x[i]; for (E& e : ed) { y[e.a] -= e.c * x[e.b]; y[e.b] -= e.c * x[e.a]; } };
    mul(u, q); double rz = 0, w2 = 0; for (int i = 0; i < n; i++) { r[i] = w[i] - q[i]; z[i] = r[i] / dg[i]; p[i] = z[i]; rz += r[i] * z[i]; w2 += w[i] * w[i] / dg[i]; }
    for (int k = 0; k < (calibrate ? 900 : 260) && rz > w2 * 1e-7; k++) { mul(p, q); double pq = 0; for (int i = 0; i < n; i++) pq += p[i] * q[i]; if (pq <= 0) break; float a = (float)(rz / pq); double nz = 0; for (int i = 0; i < n; i++) { u[i] += a * p[i]; r[i] -= a * q[i]; z[i] = r[i] / dg[i]; nz += r[i] * z[i]; } float be = (float)(nz / rz); rz = nz; for (int i = 0; i < n; i++) p[i] = z[i] + be * p[i]; }
    for (int i = 0; i < n; i++) PC[B.pc[i]].u = u[i];
    struct O { float k; int a, b; vec3 p; }; std::vector<O> over; for (int i = 0; i < n; i++) { Piece& P = PC[B.pc[i]]; for (Bond& b : P.bonds) { float j = tmin(MT[P.mat].joint, MT[PC[b.o].mat].joint), f = fabsf(cond(b, j) * (u[i] - u[idx[b.o]])); b.flow = f; if (calibrate) b.cap = f * 2.6f + b.area * 1e4f * 9 * j; else if (b.o > B.pc[i] && f > b.cap) over.push_back({ f / b.cap, B.pc[i], b.o, b.p }); } }
    if (calibrate) return;
    if (over.empty()) { B.stress = false; return; }
    std::sort(over.begin(), over.end(), [](const O& a, const O& b) { return a.k > b.k; }); if (over.size() > 14) over.resize(14); Xf T = B.xf(); int item = B.item;
    for (O& o : over) { vec3 wp = T * o.p; if (g_sfx.size() < 200) g_sfx.push_back({ 3, wp, 60, PC[o.a].mat, .05f, .05f }); if (g_dust.size() < 60) g_dust.push_back({ wp, V(0, -1, 0), PC[o.a].mat, .12f, .3f, PC[o.a].col }); dropBond(o.a, o.b); if (item >= 0) { IT[item].broken += .02f; g_after[3] += .02f; g_afterN[3]++; } }
    B.stressT = .06f; splitBody(bi, 0);
}
static void physStep(float dt) {
    PH.step(dt); int n = 0;
    for (auto& h : PH.hits) {
        if (n >= 10) break; Body& b = BD[h.body]; if (!b.used || b.serial != h.serial || b.held) continue; float by = 0; vec3 v0 = V(0, 0, 0); bool hv = h.by && BD[h.by].used && !BD[h.by].fixed; if (hv) { by = BD[h.by].m; v0 = BD[h.by].v0; }
        if (b.item >= 0 && IT[b.item].age < .7f && (!h.by || BD[h.by].item == b.item || (BD[h.by].fixed && BD[h.by].item < 0 && !BD[h.by].vehicle))) continue;   // still being set down
        // quick test: could this hit do anything at all?
        float need = 1e9f; if (b.pc.size() > 40) need = 5; else for (int id : b.pc) need = tmin(need, ruleOf(PC[id]).minE); if (h.E < need) continue;
        int item = b.item, why = !h.by ? 0 : BD[h.by].item == item ? 1 : 2; float bm = b.m; bool fx = b.fixed; if (item >= 0 && h.by && BD[h.by].used && (BD[h.by].vehicle || (BD[h.by].item >= 0 && BD[h.by].item != item && IT[BD[h.by].item].touched && !IT[BD[h.by].item].chewed))) IT[item].touched = true;   // you sent that one
        if (why == 2 && h.E > g_afterE) { const Body& o = BD[h.by]; g_afterBy = h.by; g_afterM = o.m; g_afterV = len(o.v0); g_afterItem = o.item; g_afterAt = o.x; g_afterAge = o.age; }
        g_byItself = true; smash(h.body, h.p, h.d, h.E, 0); g_byItself = false; n++; g_after[why] += g_lastArea; g_afterN[why]++; g_afterE = tmax(g_afterE, h.E);
        if (hv && g_lastArea > .0005f && by > bm * (fx ? 0 : .2f) && BD[h.by].used && BD[h.by].serial) { Body& s = BD[h.by]; float k = s.vehicle ? .93f : clampf(.25f + g_lastArea, 0, .6f); s.v = mix(s.v, v0, k); if (s.vehicle) s.w = mix(s.w, s.w0, .5f); }
    }
    for (int i = 1; i < MAXB; i++) { Body& b = BD[i]; if (b.used && b.fixed && b.stress && b.item >= 0) { b.stressT -= dt; if (b.stressT <= 0) { b.stressT = .06f; solveLoads(i, false); } } }
}

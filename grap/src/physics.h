// physics.h - rigid boxes and spheres. SAT box-box with face clipping, persistent 4-point manifolds,
// sequential impulses with warm starting (normal and friction), split-impulse position correction so overlaps are pushed
// apart without adding energy, speculative contacts sized by closing speed so nothing tunnels, island sleeping.
#pragma once
#include "base.h"
#include <unordered_map>

enum Shape { SH_BOX, SH_SPHERE };

struct Body {
    vec3 p, v, w; quat q; vec3 he; float r; int shape;
    float invM; vec3 invIl; float fric, rest;
    bool alive, asleep, touched; float sleepT;
    int kind, tag; float fuse, hitImp, soundCd, flash; int lastHitBy;
    vec3 vb, wb;   // bias velocities: used to push overlaps apart, then thrown away
    m3 R;
    bool dyn() const { return invM > 0 && !asleep; }
    float reach() const { return shape == SH_SPHERE ? r : len(he); }
};

struct Contact { vec3 p, n; float depth; vec3 la, ptv; float Pn, Pt1, Pt2, Pb; vec3 rA, rB, t1, t2; float mn, mt1, mt2, target, btarget, vn0; bool fresh; };
struct Manifold { int a, b, n; Contact c[4]; float fric, rest; };
struct CP { vec3 p, n; float d; };
struct Impact { vec3 p; float speed; int a, b; };

static const float SPEC = 0.02f, SLOP = 0.004f;

static void clipPoly(const vec3* in, int n, vec3* out, int& m, vec3 pn, float off) {   // keep dot(x,pn) <= off
    m = 0; for (int i = 0; i < n; i++) { vec3 a = in[i], b = in[(i + 1) % n]; float da = dot(a, pn) - off, db = dot(b, pn) - off;
        if (da <= 0) out[m++] = a; if ((da < 0) != (db < 0) && fabsf(da - db) > 1e-9f) out[m++] = a + (b - a) * (da / (da - db)); }
}

static int reduce4(CP* c, int n, vec3 nrm) {
    if (n <= 4) return n; int i0 = 0; for (int i = 1; i < n; i++) if (c[i].d > c[i0].d) i0 = i;
    int i1 = -1; float best = -1; for (int i = 0; i < n; i++) { float d = len2(c[i].p - c[i0].p); if (d > best) { best = d; i1 = i; } }
    int i2 = -1, i3 = -1; float hi = -1e9f, lo = 1e9f; for (int i = 0; i < n; i++) { if (i == i0 || i == i1) continue; float s = dot(cross(c[i1].p - c[i0].p, c[i].p - c[i0].p), nrm); if (s > hi) { hi = s; i2 = i; } if (s < lo) { lo = s; i3 = i; } }
    CP r[4]; int k = 0; r[k++] = c[i0]; r[k++] = c[i1]; if (i2 >= 0) r[k++] = c[i2]; if (i3 >= 0 && i3 != i2) r[k++] = c[i3]; for (int i = 0; i < k; i++) c[i] = r[i]; return k;
}

// normal points from A to B. Contacts are reported up to `mg` apart (negative depth = still a gap).
static int boxBox(const Body& A, const Body& B, CP* out, float mg) {
    vec3 d = B.p - A.p; const vec3* a = A.R.c; const vec3* b = B.R.c; float ea[3] = { A.he.x, A.he.y, A.he.z }, eb[3] = { B.he.x, B.he.y, B.he.z };
    float Ca[3][3]; for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) Ca[i][j] = fabsf(dot(a[i], b[j])) + 1e-6f;
    float sF[2] = { -1e9f, -1e9f }, sE = -1e9f; int axF[2] = { 0, 0 }, axE = -1; vec3 nF[2] = { V(0,1,0), V(0,1,0) }, nE = V(0, 1, 0);
    for (int i = 0; i < 3; i++) { float rb = eb[0] * Ca[i][0] + eb[1] * Ca[i][1] + eb[2] * Ca[i][2]; float dd = dot(d, a[i]); float s = fabsf(dd) - ea[i] - rb; if (s > mg) return 0; if (s > sF[0]) { sF[0] = s; axF[0] = i; nF[0] = dd < 0 ? -a[i] : a[i]; } }
    for (int j = 0; j < 3; j++) { float ra = ea[0] * Ca[0][j] + ea[1] * Ca[1][j] + ea[2] * Ca[2][j]; float dd = dot(d, b[j]); float s = fabsf(dd) - ra - eb[j]; if (s > mg) return 0; if (s > sF[1]) { sF[1] = s; axF[1] = j; nF[1] = dd < 0 ? -b[j] : b[j]; } }
    for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { vec3 L = cross(a[i], b[j]); float l = len(L); if (l < 1e-3f) continue; L = L * (1 / l);
        float ra = ea[0] * fabsf(dot(a[0], L)) + ea[1] * fabsf(dot(a[1], L)) + ea[2] * fabsf(dot(a[2], L)), rb = eb[0] * fabsf(dot(b[0], L)) + eb[1] * fabsf(dot(b[1], L)) + eb[2] * fabsf(dot(b[2], L));
        float dd = dot(d, L), s = fabsf(dd) - ra - rb; if (s > mg) return 0; if (s > sE) { sE = s; axE = i * 3 + j; nE = dd < 0 ? -L : L; } }
    // prefer faces over edges and A over B unless clearly worse: keeps the chosen feature steady from step to step
    int ref = 0; float sBest = sF[0]; if (sF[1] > sF[0] + 0.005f + fabsf(sF[0]) * 0.05f) { ref = 1; sBest = sF[1]; }
    if (axE >= 0 && sE > sBest + 0.01f + fabsf(sBest) * 0.05f) {   // edge against edge: one point between the two closest edges
        int i = axE / 3, j = axE % 3; vec3 n = nE; vec3 pa = A.p, pb = B.p;
        for (int k = 0; k < 3; k++) { if (k != i) pa += a[k] * (ea[k] * (dot(a[k], n) > 0 ? 1.0f : -1.0f)); if (k != j) pb += b[k] * (eb[k] * (dot(b[k], n) > 0 ? -1.0f : 1.0f)); }
        vec3 u = a[i], v = b[j], r = pa - pb; float bb = dot(u, v), c = dot(u, r), f = dot(v, r), den = 1 - bb * bb; float s = den > 1e-6f ? (bb * f - c) / den : 0; s = clampf(s, -ea[i], ea[i]); float t = clampf(bb * s + f, -eb[j], eb[j]); s = clampf(bb * t - c, -ea[i], ea[i]);
        vec3 qa = pa + u * s, qb = pb + v * t; out[0].p = (qa + qb) * 0.5f; out[0].n = n; out[0].d = -sE; return 1;
    }
    const Body& R_ = ref ? B : A; const Body& I_ = ref ? A : B; vec3 n = ref ? nF[1] : nF[0]; vec3 nRef = ref ? -n : n; int ri = ref ? axF[1] : axF[0];
    int k = 0; float mx = -1; for (int q = 0; q < 3; q++) { float dd = fabsf(dot(I_.R.c[q], nRef)); if (dd > mx) { mx = dd; k = q; } }   // incident face
    float ie[3] = { I_.he.x, I_.he.y, I_.he.z }, re[3] = { R_.he.x, R_.he.y, R_.he.z }; float sg = dot(I_.R.c[k], nRef) > 0 ? -1.0f : 1.0f; vec3 fc = I_.p + I_.R.c[k] * (ie[k] * sg);
    int k1 = (k + 1) % 3, k2 = (k + 2) % 3; vec3 u1 = I_.R.c[k1] * ie[k1], u2 = I_.R.c[k2] * ie[k2];
    vec3 poly[16] = { fc + u1 + u2, fc - u1 + u2, fc - u1 - u2, fc + u1 - u2 }, tmp[16]; int np = 4;
    int j1 = (ri + 1) % 3, j2 = (ri + 2) % 3; vec3 sa = R_.R.c[j1], sb = R_.R.c[j2]; float o1 = dot(R_.p, sa), o2 = dot(R_.p, sb);
    int m; clipPoly(poly, np, tmp, m, sa, o1 + re[j1]); clipPoly(tmp, m, poly, np, -sa, -o1 + re[j1]); clipPoly(poly, np, tmp, m, sb, o2 + re[j2]); clipPoly(tmp, m, poly, np, -sb, -o2 + re[j2]);
    vec3 rc = R_.p + nRef * re[ri]; int cnt = 0;
    for (int q = 0; q < np && cnt < 8; q++) { float sep = dot(poly[q] - rc, nRef); if (sep > mg) continue; out[cnt].p = poly[q] - nRef * (sep * 0.5f); out[cnt].n = n; out[cnt].d = -sep; cnt++; }
    return reduce4(out, cnt, n);
}

static int boxSphere(const Body& A, const Body& S, CP* out, float mg) {   // normal from box to sphere
    vec3 l = mulT(A.R, S.p - A.p); vec3 c = V(clampf(l.x, -A.he.x, A.he.x), clampf(l.y, -A.he.y, A.he.y), clampf(l.z, -A.he.z, A.he.z)); vec3 dl = l - c; float d2 = len2(dl);
    if (d2 > 1e-10f) { float d = sqrtf(d2); if (d > S.r + mg) return 0; out[0].n = mul(A.R, dl * (1 / d)); out[0].d = S.r - d; out[0].p = A.p + mul(A.R, c); return 1; }
    float he[3] = { A.he.x, A.he.y, A.he.z }, lv[3] = { l.x, l.y, l.z }; int ax = 0; float best = 1e9f; for (int i = 0; i < 3; i++) { float g = he[i] - fabsf(lv[i]); if (g < best) { best = g; ax = i; } }
    vec3 nl = V(0, 0, 0); (&nl.x)[ax] = lv[ax] < 0 ? -1.0f : 1.0f; out[0].n = mul(A.R, nl); out[0].d = S.r + best; out[0].p = S.p; return 1;
}

static int collide(const Body& A, const Body& B, CP* out, float mg) {
    if (A.shape == SH_BOX && B.shape == SH_BOX) return boxBox(A, B, out, mg);
    if (A.shape == SH_SPHERE && B.shape == SH_SPHERE) { vec3 d = B.p - A.p; float l = len(d); if (l > A.r + B.r + mg) return 0; out[0].n = l > 1e-6f ? d * (1 / l) : V(0, 1, 0); out[0].d = A.r + B.r - l; out[0].p = A.p + out[0].n * (A.r - out[0].d * 0.5f); return 1; }
    if (A.shape == SH_BOX) return boxSphere(A, B, out, mg);
    int n = boxSphere(B, A, out, mg); for (int i = 0; i < n; i++) out[i].n = -out[i].n; return n;
}

struct Phys {
    std::vector<Body> b; std::vector<Manifold> man, old; std::unordered_map<u32, int> prevIx; std::vector<Impact> impacts; std::vector<int> par; std::vector<float> isl;
    vec3 g = { 0, -9.81f, 0 }; int iters = 10; float killY = -16, sleepAfter = 0.6f; int steps = 0; float maxDepth = 0;

    void clear() { b.clear(); man.clear(); old.clear(); prevIx.clear(); impacts.clear(); }
    static Body makeBox(vec3 p, vec3 he, quat q, float density) {
        Body o; memset(&o, 0, sizeof o); o.p = p; o.q = q; o.he = he; o.shape = SH_BOX; o.alive = true; o.fric = 0.6f; o.rest = 0.1f; o.lastHitBy = -1; o.R = qmat(q);
        if (density <= 0) { o.invM = 0; o.invIl = V(0, 0, 0); return o; } float m = 8 * he.x * he.y * he.z * density; o.invM = 1 / m;
        vec3 s = he * 2; o.invIl = V(12 / (m * (s.y * s.y + s.z * s.z)), 12 / (m * (s.x * s.x + s.z * s.z)), 12 / (m * (s.x * s.x + s.y * s.y))); return o;
    }
    static Body makeSphere(vec3 p, float r, float mass) {
        Body o; memset(&o, 0, sizeof o); o.p = p; o.q = qident(); o.r = r; o.he = V(r, r, r); o.shape = SH_SPHERE; o.alive = true; o.fric = 0.5f; o.rest = 0.15f; o.lastHitBy = -1; o.R = qmat(o.q);
        o.invM = 1 / mass; float ii = 1 / (0.4f * mass * r * r); o.invIl = V(ii, ii, ii); return o;
    }
    int add(const Body& o) { b.push_back(o); return (int)b.size() - 1; }
    void wake(int i) { if (b[i].invM > 0 && b[i].asleep) { b[i].asleep = false; b[i].sleepT = 0; } }
    vec3 applyI(const Body& o, vec3 x) const { return mul(o.R, hmul(o.invIl, mulT(o.R, x))); }
    float em(const Body& o) const { return o.dyn() ? o.invM : 0; }
    float mass(const Body& o) const { return o.invM > 0 ? 1 / o.invM : 1e9f; }

    // J is the push a 1 kg body right at the centre would get (in m/s); heavier things move less, but not proportionally less, so iron still flies
    void explode(vec3 c, float R, float J, int by) {
        for (size_t i = 0; i < b.size(); i++) { Body& o = b[i]; if (!o.alive || o.invM == 0) continue; vec3 d = o.p - c; float l = len(d); if (l > R) continue; float f = J * (1 - l / R); vec3 dir = norm(d + V(0, 0.5f, 0));
            float dvm = f / sqrtf(tmax(1.0f, mass(o))); if (dvm > 22) dvm = 22; wake((int)i); o.v += dir * dvm; o.w += rndDir() * (dvm * 0.8f / tmax(0.25f, o.reach())); o.lastHitBy = by; o.hitImp = tmax(o.hitImp, dvm); }
    }

    void step(float dt) {
        steps++; int N = (int)b.size(); impacts.clear();
        for (int i = 0; i < N; i++) { Body& o = b[i]; if (!o.alive) continue; o.R = qmat(o.q); o.soundCd -= dt; o.touched = false; o.vb = o.wb = V(0, 0, 0); if (!o.dyn()) continue;
            o.v += g * dt; o.v = o.v * (1 / (1 + dt * 0.02f)); o.w = o.w * (1 / (1 + dt * (o.shape == SH_SPHERE ? 0.6f : 0.08f))); float s = len(o.v); if (s > 50) o.v = o.v * (50 / s); s = len(o.w); if (s > 30) o.w = o.w * (30 / s); }
        // ---- broad phase: sweep along x, boxes grown by how far each body can travel this step
        struct Box { float lo[3], hi[3]; int i; }; static std::vector<Box> bx; bx.clear();
        for (int i = 0; i < N; i++) { Body& o = b[i]; if (!o.alive) continue; vec3 e = o.shape == SH_SPHERE ? V(o.r, o.r, o.r) : vabs(o.R.c[0]) * o.he.x + vabs(o.R.c[1]) * o.he.y + vabs(o.R.c[2]) * o.he.z;
            float grow = SPEC + (o.dyn() ? (len(o.v) + len(o.w) * o.reach()) * dt : 0); Box q; q.i = i; q.lo[0] = o.p.x - e.x - grow; q.hi[0] = o.p.x + e.x + grow; q.lo[1] = o.p.y - e.y - grow; q.hi[1] = o.p.y + e.y + grow; q.lo[2] = o.p.z - e.z - grow; q.hi[2] = o.p.z + e.z + grow; bx.push_back(q); }
        std::sort(bx.begin(), bx.end(), [](const Box& a, const Box& c) { return a.lo[0] < c.lo[0]; });
        old.swap(man); man.clear(); std::unordered_map<u32, int> prevMap; prevMap.swap(prevIx); prevIx.clear();
        for (size_t x = 0; x < bx.size(); x++) for (size_t y = x + 1; y < bx.size() && bx[y].lo[0] <= bx[x].hi[0]; y++) {
            const Box& P = bx[x]; const Box& R = bx[y]; if (P.lo[1] > R.hi[1] || R.lo[1] > P.hi[1] || P.lo[2] > R.hi[2] || R.lo[2] > P.hi[2]) continue;
            int i = tmin(P.i, R.i), j = tmax(P.i, R.i); Body& A = b[i]; Body& B = b[j]; if (!A.dyn() && !B.dyn()) continue;
            float mg = SPEC + (len(B.v - A.v) + (A.dyn() ? len(A.w) * A.reach() : 0) + (B.dyn() ? len(B.w) * B.reach() : 0)) * dt; mg = tmin(mg, 1.5f);
            CP cp[8]; int n = collide(A, B, cp, mg); if (!n) continue; Manifold m; m.a = i; m.b = j; m.n = n; m.fric = sqrtf(A.fric * B.fric); m.rest = tmax(A.rest, B.rest);
            auto it = prevMap.find((u32)i << 16 | (u32)j); const Manifold* om = it != prevMap.end() ? &old[it->second] : 0;
            for (int k = 0; k < n; k++) { Contact& c = m.c[k]; c.p = cp[k].p; c.n = cp[k].n; c.depth = cp[k].d; c.la = mulT(A.R, c.p - A.p); c.Pn = c.Pb = 0; c.ptv = V(0, 0, 0); c.fresh = true;
                if (c.depth > -0.01f) { A.touched = B.touched = true; }
                if (om) for (int q = 0; q < om->n; q++) if (len2(om->c[q].la - c.la) < 0.0025f) { c.Pn = om->c[q].Pn; c.ptv = om->c[q].ptv; c.fresh = false; break; } }
            prevIx[(u32)i << 16 | (u32)j] = (int)man.size(); man.push_back(m);
        }
        // ---- islands: a resting pile sleeps as one, anything moving that touches it wakes all of it
        par.resize(N); isl.assign(N, 1e9f); for (int i = 0; i < N; i++) par[i] = i;
        auto find = [&](int x) { while (par[x] != x) { par[x] = par[par[x]]; x = par[x]; } return x; };
        for (size_t k = 0; k < man.size(); k++) { int a = man[k].a, c = man[k].b; if (b[a].invM > 0 && b[c].invM > 0) { a = find(a); c = find(c); if (a != c) par[a] = c; } }
        for (int i = 0; i < N; i++) { Body& o = b[i]; if (!o.alive || o.invM == 0) continue; if (!o.asleep) { if (len2(o.v) < 0.0036f && len2(o.w) < 0.012f) o.sleepT += dt; else o.sleepT = 0; } int r = find(i); isl[r] = tmin(isl[r], o.sleepT); }
        for (int i = 0; i < N; i++) { Body& o = b[i]; if (!o.alive || o.invM == 0) continue; bool sl = isl[find(i)] >= sleepAfter; if (sl && !o.asleep) { o.asleep = true; o.v = o.w = V(0, 0, 0); } else if (!sl && o.asleep) { o.asleep = false; o.sleepT = 0; } }
        // ---- prepare and warm start
        maxDepth = 0;
        for (size_t k = 0; k < man.size(); k++) { Manifold& m = man[k]; Body& A = b[m.a]; Body& B = b[m.b];   // approach speeds, before any warm start disturbs them
            for (int q = 0; q < m.n; q++) { Contact& c = m.c[q]; vec3 rA = c.p - A.p, rB = c.p - B.p; c.vn0 = dot(B.v + cross(B.w, rB) - A.v - cross(A.w, rA), c.n); } }
        for (size_t k = 0; k < man.size(); k++) { Manifold& m = man[k]; Body& A = b[m.a]; Body& B = b[m.b]; float ma = em(A), mb = em(B);
            for (int q = 0; q < m.n; q++) { Contact& c = m.c[q]; c.rA = c.p - A.p; c.rB = c.p - B.p; vec3 n = c.n; if (A.dyn() || B.dyn()) maxDepth = tmax(maxDepth, c.depth);
                c.t1 = fabsf(n.x) > 0.57f ? norm(V(n.y, -n.x, 0)) : norm(V(0, n.z, -n.y)); c.t2 = cross(n, c.t1); c.Pt1 = dot(c.ptv, c.t1); c.Pt2 = dot(c.ptv, c.t2);
                auto K = [&](vec3 d) { float k = ma + mb; if (A.dyn()) k += dot(d, cross(applyI(A, cross(c.rA, d)), c.rA)); if (B.dyn()) k += dot(d, cross(applyI(B, cross(c.rB, d)), c.rB)); return k > 1e-9f ? 1 / k : 0; };
                c.mn = K(n); c.mt1 = K(c.t1); c.mt2 = K(c.t2);
                c.target = c.depth < 0 ? c.depth / dt : 0;                                   // a gap may close this step, no faster
                if (c.vn0 < -1.0f && c.fresh && c.depth > -0.02f) c.target = tmax(c.target, -m.rest * c.vn0);   // bounce, only on a new touch
                c.btarget = tmin(0.25f / dt * tmax(c.depth - SLOP, 0.0f), 4.0f);            // overlap is fixed through the bias velocities only
                vec3 P = n * c.Pn + c.t1 * c.Pt1 + c.t2 * c.Pt2; if (A.dyn()) { A.v -= P * ma; A.w -= applyI(A, cross(c.rA, P)); } if (B.dyn()) { B.v += P * mb; B.w += applyI(B, cross(c.rB, P)); } } }
        // ---- solve
        for (int it = 0; it < iters; it++) for (size_t k = 0; k < man.size(); k++) { Manifold& m = man[k]; Body& A = b[m.a]; Body& B = b[m.b]; float ma = em(A), mb = em(B); bool da = A.dyn(), db = B.dyn();
            for (int q = 0; q < m.n; q++) { Contact& c = m.c[q];
                auto apply = [&](vec3 P) { if (da) { A.v -= P * ma; A.w -= applyI(A, cross(c.rA, P)); } if (db) { B.v += P * mb; B.w += applyI(B, cross(c.rB, P)); } };
                auto rel = [&]() { return B.v + cross(B.w, c.rB) - A.v - cross(A.w, c.rA); };
                float mf = m.fric * c.Pn; vec3 dv = rel();
                float p1 = clampf(c.Pt1 - dot(dv, c.t1) * c.mt1, -mf, mf), d1 = p1 - c.Pt1; c.Pt1 = p1; float p2 = clampf(c.Pt2 - dot(dv, c.t2) * c.mt2, -mf, mf), d2 = p2 - c.Pt2; c.Pt2 = p2;
                if (d1 != 0 || d2 != 0) { float pt = sqrtf(c.Pt1 * c.Pt1 + c.Pt2 * c.Pt2); if (pt > mf && pt > 0) { float s = mf / pt; float n1 = c.Pt1 * s, n2 = c.Pt2 * s; d1 += n1 - c.Pt1; d2 += n2 - c.Pt2; c.Pt1 = n1; c.Pt2 = n2; } apply(c.t1 * d1 + c.t2 * d2); }   // friction cone, not a square
                dv = rel(); float pn = tmax(c.Pn + (c.target - dot(dv, c.n)) * c.mn, 0.0f), dn = pn - c.Pn; c.Pn = pn; apply(c.n * dn);
                if (c.btarget > 0 || c.Pb > 0) { vec3 bv = B.vb + cross(B.wb, c.rB) - A.vb - cross(A.wb, c.rA); float pb = tmax(c.Pb + (c.btarget - dot(bv, c.n)) * c.mn, 0.0f), db_ = pb - c.Pb; c.Pb = pb; vec3 P = c.n * db_;
                    if (da) { A.vb -= P * ma; A.wb -= applyI(A, cross(c.rA, P)); } if (db) { B.vb += P * mb; B.wb += applyI(B, cross(c.rB, P)); } }
            } }
        // ---- impacts (sound, fuses) and remembering friction for next step
        for (size_t k = 0; k < man.size(); k++) { Manifold& m = man[k]; float best = 0; vec3 at = m.c[0].p; for (int q = 0; q < m.n; q++) { Contact& c = m.c[q]; c.ptv = c.t1 * c.Pt1 + c.t2 * c.Pt2; if (c.Pn > 0 && -c.vn0 > best) { best = -c.vn0; at = c.p; } }
            Body& A = b[m.a]; Body& B = b[m.b]; A.hitImp = tmax(A.hitImp, best); B.hitImp = tmax(B.hitImp, best);
            if (best > 1.6f && (A.soundCd <= 0 || B.soundCd <= 0)) { Impact e = { at, best, m.a, m.b }; impacts.push_back(e); A.soundCd = B.soundCd = 0.09f; }
            if (A.invM > 0 && B.invM > 0) { if (A.lastHitBy >= 0 && B.lastHitBy < 0 && len2(A.v) > 1) B.lastHitBy = A.lastHitBy; if (B.lastHitBy >= 0 && A.lastHitBy < 0 && len2(B.v) > 1) A.lastHitBy = B.lastHitBy; } }
        // ---- integrate: real velocity plus this step's bias, which is then forgotten
        for (int i = 0; i < N; i++) { Body& o = b[i]; if (!o.alive || !o.dyn()) continue; o.p += (o.v + o.vb) * dt; vec3 w = o.w + o.wb;
            quat dq = Q(w.x, w.y, w.z, 0); quat r = qmul(dq, o.q); float h = dt * 0.5f; o.q = qnorm(Q(o.q.x + r.x * h, o.q.y + r.y * h, o.q.z + r.z * h, o.q.w + r.w * h)); o.R = qmat(o.q);
            if (o.p.y < killY || fabsf(o.p.x) > 200 || fabsf(o.p.z) > 200) o.alive = false; }
    }
    bool settled(float vmax) const { for (size_t i = 0; i < b.size(); i++) { const Body& o = b[i]; if (o.alive && o.dyn() && (len2(o.v) > vmax * vmax || len2(o.w) > vmax * vmax * 4)) return false; } return true; }
};

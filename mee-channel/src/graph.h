// graph.h - what is joined to what, and what carries what. Part of CutTree (tree.h).
//
// The voxels are grouped into 26 x 26 columns of cells, 8 voxels tall. Inside every cell the wood is flood-filled, so a cell
// that a kerf runs through holds two separate nodes. Nodes that touch across a cell wall are linked. That gives the real
// connections of the whole trunk, whatever shape the cuts have, and a stroke only has to redo the cells it touched.
//
//  - Wood that no longer reaches the ground or the crown is cut out of the grid and handed over as a Piece, which falls.
//    So does wood that only hangs on by a thread too thin for it.
//  - Force runs along the fibers and leaks sideways into neighboring ones by shear. Solving that for the links says which wood
//    really carries the tree. A slab standing next to the notch is still wood, but nothing rests on it.
//  - Where the sideways force passes the shear strength, the wood splits along the grain.
#pragma once

struct UnionFind {
    std::vector<int> p; void reset(int n) { p.resize(n); for (int i = 0; i < n; i++) p[i] = i; }
    int root(int a) { while (p[a] != a) { p[a] = p[p[a]]; a = p[a]; } return a; }
    void join(int a, int b) { a = root(a); b = root(b); if (a != b) p[tmax(a, b)] = tmin(a, b); }
};

inline void CutTree::touch(const int* lo, const int* hi) { // voxel box, hi not included
    int a[3] = { tmax(0, lo[0] - 1), tmax(0, lo[1] - 1), tmax(0, lo[2] - 1) }, b[3] = { tmin(nx, hi[0] + 1) - 1, tmin(ny, hi[1] + 1) - 1, tmin(nz, hi[2] + 1) - 1 };
    if (b[0] < a[0] || b[1] < a[1] || b[2] < a[2]) return;
    int ca[3] = { a[0] * CN / nx, a[1] / LH, a[2] * CN / nz }, cb[3] = { b[0] * CN / nx, b[1] / LH, b[2] * CN / nz };
    for (int i = 0; i < 3; i++) { cLo[i] = tmin(cLo[i], ca[i]); cHi[i] = tmax(cHi[i], cb[i]); }
}
inline void CutTree::touchAll() { int lo[3] = { 0, 0, 0 }, hi[3] = { nx, ny, nz }; touch(lo, hi); }

// Side by side, fibers only hold on to each other if they touch over more than a single voxel
inline bool CutTree::beside(int x, int y, int z, int x2, int z2) const {
    if (g[id(x, y, z)] < 128 || g[id(x2, y, z2)] < 128) return false; const size_t c = (size_t)z * nx + x, c2 = (size_t)z2 * nx + x2; const int s = above(c, y); if (above(c2, y) != s) return false;
    if (y + 1 < ny && g[id(x, y + 1, z)] >= 128 && g[id(x2, y + 1, z2)] >= 128 && above(c, y + 1) == s && above(c2, y + 1) == s) return true;
    return y > 0 && g[id(x, y - 1, z)] >= 128 && g[id(x2, y - 1, z2)] >= 128 && above(c, y - 1) == s && above(c2, y - 1) == s;
}

inline void CutTree::labelCell(int cx, int cy, int cz) {
    Cell& C = cells[cellId(cx, cy, cz)]; C.n.clear(); int x0 = colLo(cx), x1 = colLo(cx + 1), z0 = colLo(cz), z1 = colLo(cz + 1), y0c = cy * LH, y1 = tmin(ny, y0c + LH); const bool split = !breakH.empty();
    bool all = true, none = true; for (int y = y0c; y < y1; y++) for (int z = z0; z < z1; z++) { const u8* q = &g[id(x0, y, z)]; for (int x = 0; x < x1 - x0; x++) { if (q[x] >= 128) none = false; else all = false; } }
    if (all && split) { int s = above((size_t)z0 * nx + x0, y0c); for (int z = z0; z < z1 && all; z++) for (int x = x0; x < x1; x++) if (above((size_t)z * nx + x, y0c) != s || above((size_t)z * nx + x, y1 - 1) != s) { all = false; break; } }
    for (int y = y0c; y < y1; y++) for (int z = z0; z < z1; z++) memset(&lab[id(x0, y, z)], all ? 1 : 0, x1 - x0); if (none) return;
    int count = 1; if (!all) {
        static thread_local std::vector<u32> st; count = 0;
        for (int y = y0c; y < y1; y++) for (int z = z0; z < z1; z++) for (int x = x0; x < x1; x++) {
            size_t i0 = id(x, y, z); if (g[i0] < 128 || lab[i0]) continue; if (count < 250) count++; u8 L = (u8)count; lab[i0] = L; st.push_back((u32)(x | y << 10 | z << 20));
            while (!st.empty()) {
                u32 q = st.back(); st.pop_back(); int a = q & 1023, b = q >> 10 & 1023, c = q >> 20; auto go = [&](int a2, int b2, int c2) { lab[id(a2, b2, c2)] = L; st.push_back((u32)(a2 | b2 << 10 | c2 << 20)); };
                if (a > x0 && !lab[id(a - 1, b, c)] && beside(a, b, c, a - 1, c)) go(a - 1, b, c); if (a < x1 - 1 && !lab[id(a + 1, b, c)] && beside(a, b, c, a + 1, c)) go(a + 1, b, c);
                if (c > z0 && !lab[id(a, b, c - 1)] && beside(a, b, c, a, c - 1)) go(a, b, c - 1); if (c < z1 - 1 && !lab[id(a, b, c + 1)] && beside(a, b, c, a, c + 1)) go(a, b, c + 1);
                size_t col = (size_t)c * nx + a; for (int s = -1; s <= 1; s += 2) { int b2 = b + s; if (b2 < y0c || b2 >= y1) continue; size_t j = id(a, b2, c); if (!lab[j] && g[j] >= 128 && above(col, b2) == above(col, b)) go(a, b2, c); }
            }
        }
    }
    C.n.assign(count, Node()); for (int y = y0c; y < y1; y++) for (int z = z0; z < z1; z++) { const u8* L = &lab[id(0, y, z)]; float Z = X((float)z); for (int x = x0; x < x1; x++) if (L[x]) { Lev& l = C.n[L[x] - 1].lv[y - y0c]; float xx = X((float)x); l.n++; l.x += xx; l.z += Z; l.xx += xx * xx; l.zz += Z * Z; l.xz += xx * Z; } }
    for (Node& n : C.n) { float sx = 0, sz = 0, lo = 1e9f, hi = 0; for (int y = 0; y < y1 - y0c; y++) { n.cnt += n.lv[y].n; sx += n.lv[y].x; sz += n.lv[y].z; lo = tmin(lo, n.lv[y].n); hi = tmax(hi, n.lv[y].n); } n.x = sx / n.cnt; n.z = sz / n.cnt; n.wide = hi * vx * vx; n.neck = lo > 0 ? lo * vx * vx : 1e9f; n.bot = cy == 0 && n.lv[0].n > 0; n.top = y1 == ny && n.lv[y1 - 1 - y0c].n > 0; float f = (Y((float)y0c) - y0) / (top - y0); n.v[0] = f; n.v[1] = f * n.x; n.v[2] = f * n.z; }
}
inline void CutTree::linkCell(int cx, int cy, int cz) { // links to the cells at +x, +y and +z
    Cell& C = cells[cellId(cx, cy, cz)]; C.l.clear(); if (C.n.empty()) return; int x0 = colLo(cx), x1 = colLo(cx + 1), z0 = colLo(cz), z1 = colLo(cz + 1), y0c = cy * LH, y1 = tmin(ny, y0c + LH);
    auto add = [&](u8 a, u8 b, u8 dir, float ar) { for (Link& l : C.l) if (l.a == a - 1 && l.b == b - 1 && l.dir == dir) { l.area += ar; return; } Link l = { (u8)(a - 1), (u8)(b - 1), dir, ar }; C.l.push_back(l); };
    if (cx + 1 < CN && !(C.crack & 1)) for (int y = y0c; y < y1; y++) for (int z = z0; z < z1; z++) if (beside(x1 - 1, y, z, x1, z)) add(lab[id(x1 - 1, y, z)], lab[id(x1, y, z)], 0, vx * vy);
    if (cz + 1 < CN && !(C.crack & 2)) for (int y = y0c; y < y1; y++) for (int x = x0; x < x1; x++) if (beside(x, y, z1 - 1, x, z1)) add(lab[id(x, y, z1 - 1)], lab[id(x, y, z1)], 2, vx * vy);
    if (y1 < ny) for (int z = z0; z < z1; z++) for (int x = x0; x < x1; x++) { u8 a = lab[id(x, y1 - 1, z)], b = lab[id(x, y1, z)]; if (a && b && above((size_t)z * nx + x, y1 - 1) == above((size_t)z * nx + x, y1)) add(a, b, 1, vx * vx); }
}

// Bring the graph up to date and take out everything that has nothing holding it. Returns the number of voxels in crumbs too small to be a piece
inline int CutTree::settleGraph(std::vector<int>* rel) {
    int crumbs = 0; for (int pass = 0; pass < 3; pass++) {
        if (cHi[0] >= cLo[0]) {
            for (int j = cLo[1]; j <= cHi[1]; j++) for (int k = cLo[2]; k <= cHi[2]; k++) for (int i = cLo[0]; i <= cHi[0]; i++) labelCell(i, j, k);
            for (int j = tmax(0, cLo[1] - 1); j <= cHi[1]; j++) for (int k = tmax(0, cLo[2] - 1); k <= cHi[2]; k++) for (int i = tmax(0, cLo[0] - 1); i <= cHi[0]; i++) linkCell(i, j, k);
            for (int i = 0; i < 3; i++) { cLo[i] = 1 << 28; cHi[i] = -1; }
        }
        first.resize(cells.size() + 1); int N = 0; for (size_t c = 0; c < cells.size(); c++) { first[c] = N; N += (int)cells[c].n.size(); } first[cells.size()] = N;
        const float strong = tmin(3e-4f, 0.03f * area0), voxM = vx * vx * vy * SPEC[d.sp].dens; static thread_local UnionFind uf; uf.reset(N); struct Weak { int a, b; float cap; }; std::vector<Weak> weak;
        const int step[3] = { 1, CN * CN, CN }; for (size_t c = 0; c < cells.size(); c++) for (const Link& l : cells[c].l) { int a = first[c] + l.a, b = first[c + step[l.dir]] + l.b; if (l.area >= strong) uf.join(a, b); else { Weak w = { a, b, l.area * (l.dir == 1 ? 0.5f * SPEC[d.sp].tens : 3.0f) * 1e6f }; weak.push_back(w); } }
        std::vector<u8> an(N, 0); std::vector<float> ms(N, 0.0f); auto sum = [&]() { std::fill(an.begin(), an.end(), (u8)0); std::fill(ms.begin(), ms.end(), 0.0f); for (size_t c = 0; c < cells.size(); c++) for (size_t i = 0; i < cells[c].n.size(); i++) { int r = uf.root(first[c] + (int)i); const Node& n = cells[c].n[i]; an[r] |= (n.top ? 1 : 0) | (n.bot ? 2 : 0); ms[r] += n.cnt * voxM; } }; sum();
        // thin threads: strong enough for what hangs on them, with every blow of the axe shaking it?
        for (int it = 0; it < 5 && !weak.empty(); it++) { bool ch = false; std::vector<float> cap(N, 0.0f); for (const Weak& w : weak) { int a = uf.root(w.a), b = uf.root(w.b); if (a == b) continue; if (an[a] && !an[b]) cap[b] += w.cap; if (an[b] && !an[a]) cap[a] += w.cap; }
            for (const Weak& w : weak) { int a = uf.root(w.a), b = uf.root(w.b); if (a == b) continue; bool jn = an[a] && an[b]; if (an[a] && !an[b]) jn = cap[b] > ms[b] * GRAV * 20; else if (an[b] && !an[a]) jn = cap[a] > ms[a] * GRAV * 20; if (jn) { uf.join(a, b); ch = true; } } if (!ch) break; sum(); }
        // whatever is left without ground or crown falls out
        std::vector<int> loose(N, -1); struct Got { int lo[3], hi[3]; float n; }; std::vector<Got> got; for (size_t c = 0; c < cells.size(); c++) for (size_t i = 0; i < cells[c].n.size(); i++) {
            int me = first[c] + (int)i, r = uf.root(me); Node& n = cells[c].n[i]; n.anch = an[r]; if (an[r]) continue; if (loose[r] < 0) { loose[r] = (int)got.size(); Got q = { { 1 << 28, 1 << 28, 1 << 28 }, { 0, 0, 0 }, 0 }; got.push_back(q); } Got& q = got[loose[r]]; q.n += n.cnt; int cx = (int)c % CN, cz = (int)c / CN % CN, cy = (int)c / CN / CN; int l3[3] = { colLo(cx), cy * LH, colLo(cz) }, h3[3] = { colLo(cx + 1), tmin(ny, cy * LH + LH), colLo(cz + 1) }; for (int k = 0; k < 3; k++) { q.lo[k] = tmin(q.lo[k], l3[k]); q.hi[k] = tmax(q.hi[k], h3[k]); } }
        if (got.empty()) return crumbs;
        for (size_t k = 0; k < got.size(); k++) {
            Got& q = got[k]; bool big = q.n >= 40 && q.n * vx * vx * vy > tmin(3e-5f, 0.02f * area0 * 0.1f) && pieces.size() < 24; Piece P; int w0 = q.hi[0] - q.lo[0], h = q.hi[1] - q.lo[1], w2 = q.hi[2] - q.lo[2]; for (int i = 0; i < 3; i++) { P.lo[i] = q.lo[i]; P.n[i] = i == 0 ? w0 : i == 1 ? h : w2; } if (big) P.g.assign((size_t)w0 * h * w2, 0); vec3 cm = V(0, 0, 0); int n = 0;
            for (int y = q.lo[1]; y < q.hi[1]; y++) for (int z = q.lo[2]; z < q.hi[2]; z++) for (int x = q.lo[0]; x < q.hi[0]; x++) { size_t i = id(x, y, z); if (!lab[i]) continue; int c = cellId(x * CN / nx, y / LH, z * CN / nz); if (loose[uf.root(first[c] + lab[i] - 1)] != (int)k) continue; if (big) P.g[((size_t)(y - q.lo[1]) * w2 + z - q.lo[2]) * w0 + x - q.lo[0]] = g[i]; cm += V(X((float)x), Y((float)y), X((float)z)); n++; g[i] = 0; if (!big && rel && n % 7 == 0) rel->push_back((int)i); }
            if (big) { P.com = cm * (1.0f / n); P.vol = n * vx * vx * vy; P.count = n; pieces.push_back(std::move(P)); } else crumbs += n; touch(q.lo, q.hi); for (int i = 0; i < 3; i++) { dirtyLo[i] = tmin(dirtyLo[i], tmax(0, q.lo[i] - 2)); dirtyHi[i] = tmax(dirtyHi[i], tmin(i == 1 ? ny : nx, q.hi[i] + 2)); } version++;
        }
    }
    return crumbs;
}

// How much each node carries. Returns true if wood split along the grain and it has to be looked at again
inline bool CutTree::solveLoad() {
    struct SL { int a, b; float k; int cell; u8 dir; float ar; }; static thread_local std::vector<SL> L; static thread_local std::vector<int> map; static thread_local std::vector<Node*> nd; static thread_local std::vector<float> diag, kt, x, r, p, q; L.clear(); nd.clear();
    const float hz = LH * vy, wd = nx * vx / CN; map.assign(first.back(), -1); for (size_t c = 0; c < cells.size(); c++) for (size_t i = 0; i < cells[c].n.size(); i++) { Node& n = cells[c].n[i]; n.eta = 0; if (n.anch == 3) { map[first[c] + i] = (int)nd.size(); nd.push_back(&n); } } const int M = (int)nd.size(); joined = M > 0; if (!M) return false;
    diag.assign(M, 0.0f); kt.assign(M, 0.0f); const int step[3] = { 1, CN * CN, CN }; for (size_t c = 0; c < cells.size(); c++) for (const Link& l : cells[c].l) { int a = map[first[c] + l.a], b = map[first[c + step[l.dir]] + l.b]; if (a < 0 || b < 0) continue; if (l.dir == 1 && hs >= 0 && (int)c / CN / CN == hs / LH && snapCol[c % (CN * CN)]) continue; /* torn at the hinge */ float ar = l.dir == 1 ? tmin(l.area, tmin(nd[a]->neck, nd[b]->neck)) : l.area, k = l.dir == 1 ? ar / hz : ar / (15 * wd); SL s = { a, b, k, (int)c, l.dir, l.area }; L.push_back(s); diag[a] += k; diag[b] += k; }
    for (int i = 0; i < M; i++) { const Node& n = *nd[i]; if (n.bot) diag[i] += n.lv[0].n * vx * vx / (0.5f * hz); if (n.top) { kt[i] = n.lv[(ny - 1) % LH].n * vx * vx / (0.5f * hz); diag[i] += kt[i]; } }
    // three ways to move the crown: up, and leaning along x and along z. Conjugate gradients on all of them at once, starting from the last answer
    x.resize(M * 3); r.assign(M * 3, 0.0f); p.assign(M * 3, 0.0f); q.assign(M * 3, 0.0f); for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) x[i * 3 + s] = nd[i]->v[s];
    auto mul = [&](const std::vector<float>& a, std::vector<float>& o) { for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) o[i * 3 + s] = diag[i] * a[i * 3 + s]; for (const SL& l : L) { const float* A = &a[l.a * 3], *B = &a[l.b * 3]; float* oa = &o[l.a * 3], *ob = &o[l.b * 3]; for (int s = 0; s < 3; s++) { oa[s] -= l.k * B[s]; ob[s] -= l.k * A[s]; } } };
    double rz[3] = {}, b2[3] = {}; mul(x, q); for (int i = 0; i < M; i++) { float f[3] = { 1, nd[i]->x, nd[i]->z }; for (int s = 0; s < 3; s++) { float b = kt[i] * f[s]; b2[s] += (double)b * b / diag[i]; float e = b - q[i * 3 + s]; r[i * 3 + s] = e; p[i * 3 + s] = e / diag[i]; rz[s] += (double)e * e / diag[i]; } }
    solveIts = 0; for (int it = 0; it < 500; it++) {
        if (rz[0] <= 1e-6 * b2[0] && rz[1] <= 1e-6 * b2[1] && rz[2] <= 1e-6 * b2[2]) break; solveIts++; mul(p, q); double pq[3] = {}; for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) pq[s] += (double)p[i * 3 + s] * q[i * 3 + s]; float al[3]; for (int s = 0; s < 3; s++) al[s] = pq[s] > 0 ? (float)(rz[s] / pq[s]) : 0;
        double nz2[3] = {}; for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) { int k = i * 3 + s; x[k] += al[s] * p[k]; r[k] -= al[s] * q[k]; nz2[s] += (double)r[k] * r[k] / diag[i]; } float be[3]; for (int s = 0; s < 3; s++) { be[s] = rz[s] > 0 ? (float)(nz2[s] / rz[s]) : 0; rz[s] = nz2[s]; } for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) p[i * 3 + s] = r[i * 3 + s] / diag[i] + be[s] * p[i * 3 + s];
    }
    for (int i = 0; i < M; i++) for (int s = 0; s < 3; s++) nd[i]->v[s] = x[i * 3 + s];
    // share of the full stress that passes through each node when the crown is pulled straight up
    std::vector<float> up(M, 0.0f), dn(M, 0.0f); for (const SL& l : L) if (l.dir == 1) { float f = l.k * (x[l.b * 3] - x[l.a * 3]); up[l.a] += f; dn[l.b] += f; } float Ht = ny * vy; for (int i = 0; i < M; i++) { Node& n = *nd[i]; if (n.top) up[i] = kt[i] * (1 - x[i * 3]); if (n.bot) dn[i] = n.lv[0].n * vx * vx / (0.5f * hz) * x[i * 3]; n.eta = clampf(tmin(up[i], dn[i]) / tmax(n.wide, 1e-9f) * Ht / 0.3f, 0, 1); }
    // the real load, and what it does sideways
    double K[3][3] = {}; for (int i = 0; i < M; i++) if (kt[i] > 0) { double f[3] = { 1, nd[i]->x, nd[i]->z }; for (int a = 0; a < 3; a++) for (int b = 0; b < 3; b++) K[a][b] += kt[i] * f[a] * (f[b] - x[i * 3 + b]); }
    double E = SPEC[d.sp].E * 1e9, W = mass * GRAV, F[3] = { -W / E, -W * comX / E, -W * comZ / E }; auto det = [](const double (&m)[3][3]) { return m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1]) - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0]) + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0]); }; double D = det(K), co[3]; if (fabs(D) < 1e-30) return false; for (int s = 0; s < 3; s++) { double m[3][3]; memcpy(m, K, sizeof m); for (int a = 0; a < 3; a++) m[a][s] = F[a]; co[s] = det(m) / D; }
    int n = 0; float tau = 0.13f * SPEC[d.sp].tens * 1e6f; shearMax = 0; for (const SL& l : L) if (l.dir != 1) { double dv = 0; for (int s = 0; s < 3; s++) dv += co[s] * (x[l.b * 3 + s] - x[l.a * 3 + s]); float t = (float)(fabs(dv) * E / 15 / wd) / tau; shearMax = tmax(shearMax, t); if (t > 1) { cells[l.cell].crack |= l.dir == 0 ? 1 : 2; n++; int cx = l.cell % CN, cz = l.cell / CN % CN, cy = l.cell / CN / CN; linkCell(cx, cy, cz); } }
    cracks += n; if (n) snapEv += 0.004f + 0.0004f * n; return n > 0;
}

// ---- the slice that comes closest to giving way becomes the hinge. Only wood that carries counts
inline int CutTree::analyze(std::vector<int>* rel) {
    const int bx0 = cLo[0], bx1 = cHi[0], bz0 = cLo[2], bz1 = cHi[2]; int crumbs = settleGraph(rel); if (state >= FREE) return crumbs;
    if (state == GOING) { // too late for sums: whatever got cut out of the hinge is gone
        /* where this cut went, a fiber only counts if it is whole a hand's width up and down */ const float q = half / CN * 0.6f; auto whole = [&](float x, float z, float r) { for (float y = -r; y <= r; y += vy * 0.8f) if (!solid(V(x, cutY + y, z))) return false; return true; };
        for (Bundle& b : bun) if (!b.dead && b.gap == 0) { const int ci = clampi((int)((b.x + half) / vx) * CN / nx, 0, CN - 1), ck = clampi((int)((b.z + half) / vx) * CN / nz, 0, CN - 1); const float r = ci >= bx0 && ci <= bx1 && ck >= bz0 && ck <= bz1 ? 0.09f : 0.0f; bool any = whole(b.x, b.z, r); for (int i = 0; i < 4 && !any; i++) any = whole(b.x + (i & 1 ? q : -q), b.z + (i & 2 ? q : -q), r); if (!any) b.dead = true; } return crumbs; }
    for (int i = 0; i < 12 && solveLoad(); i++) crumbs += settleGraph(rel);
    const Species& sp = SPEC[d.sp]; float W = mass * GRAV; int best = -1; float br = 0; int j0 = clampi((int)((0.05f - y0) / vy), 1, ny - 2); std::vector<float> A(ny, 0.0f); const double c2 = vx * vx; const float half1 = 0.5f * nx * vx / CN;
    if (!joined) { float least = 1e18f; for (int j = j0; j < ny - 2; j++) { float s = 0; const int cy = j / LH; for (int c = cy * CN * CN; c < (cy + 1) * CN * CN; c++) for (const Node& n : cells[c].n) s += n.lv[j % LH].n; if (s < least) { least = s; best = j; } } br = 1e9f; }
    else for (int j = j0; j < ny - 2; j++) {
        const int cy = j / LH, c0 = cy * CN * CN, m = j % LH; double a = 0, sx = 0, sz = 0, xx = 0, zz = 0, xz = 0; for (int c = 0; c < CN * CN; c++) { if (snapCol[c]) continue; for (const Node& n : cells[c0 + c].n) { double w = n.eta; if (w <= 0) continue; const Lev& l = n.lv[m]; a += w * l.n; sx += w * l.x; sz += w * l.z; xx += w * l.xx; zz += w * l.zz; xz += w * l.xz; } }
        if (a < 1) { br = 1e9f; best = j; A[j] = 0; break; } double cx = sx / a, cz = sz / a; xx = (xx - a * cx * cx) * c2 + a * c2 * c2 / 12; zz = (zz - a * cz * cz) * c2 + a * c2 * c2 / 12; xz = (xz - a * cx * cz) * c2; a *= c2; A[j] = (float)a;
        double Mx = W * (comX - cx), Mz = W * (comZ - cz), dt = xx * zz - xz * xz; if (dt < 1e-18) { br = 1e9f; best = j; break; } double gx = (Mx * zz - Mz * xz) / dt, gz = (Mz * xx - Mx * xz) / dt, gl = sqrt(gx * gx + gz * gz) + 1e-9, ux = gx / gl, uz = gz / gl, ext = 0;
        for (int c = 0; c < CN * CN; c++) { if (snapCol[c]) continue; for (const Node& n : cells[c0 + c].n) { const Lev& l = n.lv[m]; if (n.eta < 0.05f || l.n < 1) continue; double e = fabs((l.x / l.n - cx) * ux + (l.z / l.n - cz) * uz); ext = tmax(ext, e + tmin(half1, 0.5f * vx * sqrtf(l.n))); } }
        double sg = gl * ext, r = tmax((W / a + sg) / (sp.comp * 1e6), (sg - W / a) / (sp.tens * 1e6)); if (r > br) { br = (float)r; best = j; }
    }
    ratio = br; if (best < 0) best = clampi((int)((1.0f - y0) / vy), 1, ny - 2); setHinge(best); areaLeft = A[best] / tmax(area0, 1e-6f); return crumbs;
}

// The nearest place above or below where a column is cut through. False if it isn't
inline bool CutTree::gapNear(int i, int k, int j, int& a, int& b) const {
    int hit = -1; for (int s = 0; s < ny && hit < 0; s++) { if (j + s < ny && j + s > 0 && g[id(i, j + s, k)] < 128) hit = j + s; else if (j - s > 0 && g[id(i, j - s, k)] < 128) hit = j - s; if (j + s >= ny && j - s <= 0) break; } if (hit < 0) return false;
    a = b = hit; while (a > 0 && g[id(i, a - 1, k)] < 128) a--; while (b < ny - 1 && g[id(i, b + 1, k)] < 128) b++; return true;
}
inline const CutTree::Node* CutTree::nodeAt(int i, int j, int k) const { u8 l = lab[id(i, j, k)]; const Cell& c = cells[cellId(i * CN / nx, j / LH, k * CN / nz)]; return l && l <= c.n.size() ? &c.n[l - 1] : 0; }

inline void CutTree::setHinge(int j) {
    hs = j; cutY = Y((float)j); struct Bin { float a, x, z, gap, va, vx, vz; int dead, cnt; }; std::vector<Bin> b(CN * CN); memset(b.data(), 0, b.size() * sizeof(Bin)); hingeArea = 0;
    for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) {
        size_t c0 = (size_t)k * nx + i; if (colR[c0] > RatC(c0, j)) continue; float x = X((float)i), z = X((float)k); Bin& q = b[(size_t)(k * CN / nz) * CN + i * CN / nx]; float a = vx * vx; const Node* n = nodeAt(i, j, k); bool live = n && n->anch == 3 && n->eta > 0.2f, torn = snapped[c0] != 0; int g0, g1;
        if (live || (torn && g[id(i, j, k)] >= 128)) { q.a += a; q.x += x * a; q.z += z * a; q.cnt++; q.dead += torn; if (!torn) hingeArea += a; }
        else if (gapNear(i, k, j, g0, g1)) { q.va += a; q.vx += x * a; q.vz += z * a; q.gap += (g1 - g0 + 1) * vy * a; }
    }
    bun.clear(); for (const Bin& q : b) { if (q.a > 0) { Bundle o = { q.x / q.a, q.z / q.a, q.a, 0, q.dead * 2 > q.cnt, 0 }; bun.push_back(o); } if (q.va > 0) { Bundle o = { q.vx / q.va, q.vz / q.va, q.va, q.gap / q.va, true, 0 }; bun.push_back(o); } }
    for (const Wedge& w : wedges) if (fabsf(w.y - cutY) < 0.10f && !solid(V(w.x, w.y, w.z))) { Bundle o = { w.x, w.z, 0.0060f, -w.lift, true, 0 }; bun.push_back(o); }   // a wedge is something hard in the kerf that is thicker than it
    /* how much height shares the bending: a tall notch makes a long, supple hinge */ Lh = 0.035f + 0.14f * d.D; double I = 0; for (auto& q : bun) if (q.gap == 0) I += q.a * (q.x * q.x + q.z * q.z); damp = 2 * 0.07f * sqrtf((float)(SPEC[d.sp].E * 1e9 * tmax(I, 1e-9) * 0.5 / Lh) * J);
}

// Where each fiber finally parts: in the cut if there is one, else ragged, with longer splinters on the side that was pulled
inline void CutTree::makeBreak() {
    breakH.assign((size_t)nx * nz, cutY); float a = sqrtf(tx * tx + tz * tz) + 1e-6f; int jc = clampi((int)((cutY - Y(0)) / vy + 0.5f), 0, ny - 1), jlo = jc, jhi = jc;
    for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) {
        size_t c = (size_t)k * nx + i; float& b = breakH[c]; if (g[id(i, jc, k)] < 128) continue; const Node* n = nodeAt(i, jc, k); int g0, g1;
        if (n && (n->anch != 3 || n->eta <= 0.2f) && !snapped[c] && gapNear(i, k, jc, g0, g1)) { // standing next to the hinge, joined to one end only: it stays with that end
            if (n->anch == 2 && g1 < jc) { int j = jc; while (j < ny - 1 && g[id(i, j, k)] >= 128) j++; g0 = g1 = j; } else if (n->anch == 1 && g0 > jc) { int j = jc; while (j > 0 && g[id(i, j, k)] >= 128) j--; g0 = g1 = j; }
            b = Y(0.5f * (g0 + g1)); jlo = tmin(jlo, g0); jhi = tmax(jhi, g1); continue; }
        float x = X((float)i), z = X((float)k), t = -(tx * x + tz * z) / a / (d.D * 0.5f), w = powf(hashf(i / 2, k / 2, d.seed), 3) * 0.8f + 0.2f * hashf(i, k, d.seed + 1), s = (0.10f + 0.16f * clampf(t + 0.4f, 0, 1)) * d.D; b = cutY + (w - 0.12f) * tmin(s, 0.55f);
        /* a splinter can only stay on the side its fibers still reach: no wood across a gap */ int jb = clampi((int)((b - Y(0)) / vy + 0.5f), 0, ny - 1), st = jb > jc ? 1 : -1; for (int j = jc; j != jb; j += st) if (g[id(i, j, k)] < 128) { b = Y((float)j); break; } jlo = tmin(jlo, jb); jhi = tmax(jhi, jb);
    }
    int lo[3] = { 0, tmax(0, jlo - 2), 0 }, hi[3] = { nx, tmin(ny, jhi + 3), nz }; touch(lo, hi); version++; settleGraph(nullptr);   // wood that belongs to neither half drops out here
}

// ---- saws
// Wood along the blade: a straight line through the plane of the cut, s deep. Returns meters of wood on it, lo and hi: where it starts and ends
inline float CutTree::chordAt(vec3 P, vec3 dr, vec3 e, float s, float a0, float a1, float* lo, float* hi) const {
    vec3 o = P + dr * s; if (o.y >= top || o.y <= y0) return 0; float st = vx * 0.8f, l = 1e9f, h = -1e9f; int n = 0; for (float a = a0; a <= a1; a += st) if (solid(o + e * a)) { n++; l = tmin(l, a); h = tmax(h, a); } if (lo) *lo = l; if (hi) *hi = h; return n * st;
}
// Take out the slit the teeth went through, one voxel high, and see what still holds. Returns cubic meters that came loose
inline float CutTree::kerfCut(vec3 P, vec3 dr, vec3 e, float s0, float s1, float a0, float a1, std::vector<int>* rel) {
    const float th = vy * (fabsf(dr.y) < 0.01f ? 0.45f : 0.55f); vec3 n = cross(e, dr), mn = V(1e9f, 1e9f, 1e9f), mx = -mn;
    for (int c = 0; c < 4; c++) { vec3 q = P + dr * (c & 1 ? s1 : s0) + e * (c & 2 ? a1 : a0); mn = V(tmin(mn.x, q.x), tmin(mn.y, q.y), tmin(mn.z, q.z)); mx = V(tmax(mx.x, q.x), tmax(mx.y, q.y), tmax(mx.z, q.z)); }
    int lo[3] = { clampi(ifloor((mn.x + half) / vx) - 1, 0, nx - 1), clampi(ifloor((mn.y - y0) / vy) - 1, 0, ny - 1), clampi(ifloor((mn.z + half) / vx) - 1, 0, nz - 1) }, hi[3] = { clampi(ifloor((mx.x + half) / vx) + 2, 1, nx), clampi(ifloor((mx.y - y0) / vy) + 2, 1, ny), clampi(ifloor((mx.z + half) / vx) + 2, 1, nz) };
    for (int j = lo[1]; j < hi[1]; j++) for (int k = lo[2]; k < hi[2]; k++) for (int i = lo[0]; i < hi[0]; i++) {
        vec3 q = V(X((float)i), Y((float)j), X((float)k)) - P; if (fabsf(dot(q, n)) > th) continue; float s = dot(q, dr), a = dot(q, e); if (s > s1 + vx * 0.2f || s < s0 - vx || a < a0 - vx || a > a1 + vx) continue; g[id(i, j, k)] = 0;
    }
    for (int a = 0; a < 3; a++) { int m = a == 1 ? ny : nx; dirtyLo[a] = tmin(dirtyLo[a], tmax(0, lo[a] - 2)); dirtyHi[a] = tmax(dirtyHi[a], tmin(m, hi[a] + 2)); } version++; touch(lo, hi);
    size_t was = pieces.size(); float vol = analyze(rel) * vx * vx * vy; for (size_t i = was; i < pieces.size(); i++) vol += pieces[i].vol; return vol;
}
// How hard the wood on both sides of a cut presses together, newtons: that is what grabs a blade
inline float CutTree::pinch() const { float f = 0; for (const Bundle& b : bun) if (b.gap > 0 && b.s < 0) f -= b.s * SPEC[d.sp].comp * 1e6f * b.a; return f; }

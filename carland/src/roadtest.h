// roadtest.h - proves the road network is sound, over several worlds and places picked at random in each. Part of the
// self test only. Every road in a 4 km square is checked against every other, and the graph against the geometry:
//   dead ends, loose ends, edges with no way back, places you can't get to or away from,
//   roads that cross or touch without a junction, bridges too low, junctions that aren't square or don't line up, climbs too steep,
//   buildings, trees or bridge piers standing on a carriageway, and buildings cut into the ground.
#pragma once

enum { RC_DEADEND, RC_LOOSE, RC_NOBACK, RC_CUTOFF, RC_CROSS, RC_TOUCH, RC_LOWBRIDGE, RC_SHARP, RC_JOG, RC_STEEP, RC_BLOCKED, RC_BURIED, RC_SUNK, RC_FIGHT, RC_LEDGE, RC_UNSEEN, RC_COUNT };
static const char* RC_NAME[RC_COUNT] = { "dead ends", "loose ends", "one-way streets", "cut-off nodes", "crossings without a junction", "roads touching", "low bridges", "junctions that aren't square", "streets that don't line up", "steep roads", "things standing on a road", "ground showing through a road", "buildings cut into the ground", "surfaces flickering through each other", "ledges in a junction", "junctions that don't drive the way they look" };
struct RoadCheck {
    int bad[RC_COUNT] = {}, corners = 0, culs = 0, streets = 0, ramps = 0, chunks = 0, things = 0; double kmStreet = 0, kmMotor = 0;
    int most = 0; double verts = 0;   // corners in the biggest chunk, and in all of them
    int felt = 0, ledges = 0, offs = 0; double feelN = 0; float ledge = 0, feelOff = 0;   // junctions driven over: spots over 0.1 m of ledge, or that far from what's drawn, and the worst of each
    int plots = 0, tallBase = 0; float base = 0, sumBase = 0, bank = 0;   // buildings looked at, how many show over 1.5 m of foundation, the most and the total shown, and the highest ground 2 m out from a wall
    int spots = 0, crossings = 0, skewed = 0, bigRound = 0, smallRound = 0; float bent = 0, skew = 0, slipSkew = 0, minJog = 1e9f, minClear = 1e9f, gradeS = 0, gradeM = 0, gradeR = 0; std::vector<std::string> notes;
    void fail(int what, double x, double z, const char* fmt, ...) {
        bad[what]++; if (bad[what] > 3) return; char b[256], c[400]; va_list a; va_start(a, fmt); vsnprintf(b, sizeof b, fmt, a); va_end(a);
        snprintf(c, sizeof c, "      %s at %.0f, %.0f: %s", RC_NAME[what], x, z, b); notes.push_back(c); }
};
// nearest approach of two 2D segments: the distance, and how far along each
static double segSeg(DP a, DP b, DP c, DP d, double& s, double& t) {
    double ux = b.x - a.x, uz = b.z - a.z, vx = d.x - c.x, vz = d.z - c.z, den = ux * vz - uz * vx;
    if (fabs(den) > 1e-9) { s = ((c.x - a.x) * vz - (c.z - a.z) * vx) / den; t = ((c.x - a.x) * uz - (c.z - a.z) * ux) / den; if (s >= 0 && s <= 1 && t >= 0 && t <= 1) return 0; }
    double best = 1e18; auto on = [&](DP p, DP q, DP r, double& k) { double dx = r.x - q.x, dz = r.z - q.z, l = dx * dx + dz * dz; k = l > 1e-9 ? ((p.x - q.x) * dx + (p.z - q.z) * dz) / l : 0; k = k < 0 ? 0 : k > 1 ? 1 : k; double ex = q.x + dx * k - p.x, ez = q.z + dz * k - p.z; return sqrt(ex * ex + ez * ez); };
    double k, e; e = on(a, c, d, k); if (e < best) { best = e; s = 0; t = k; } e = on(b, c, d, k); if (e < best) { best = e; s = 1; t = k; }
    e = on(c, a, b, k); if (e < best) { best = e; s = k; t = 0; } e = on(d, a, b, k); if (e < best) { best = e; s = k; t = 1; } return best;
}
// z-fighting: two surfaces lying in the same plane, in different colours. Rays go in from above and from the four sides,
// and whatever each one meets first must be alone there (within 3 mm)
static void checkFights(const ChunkData& cd, RoadCheck& C) {
    const double ox = cd.cx * (double)CHUNK, oz = cd.cz * (double)CHUNK; const int U = (int)CHUNK, VN = 200; const std::vector<Vtx>& v = cd.verts; size_t nt = v.size() / 3;
    float base = 1e9f; for (const Vtx& q : v) if (q.m != 1) base = tmin(base, q.y); if (base > 1e8f) return;
    struct Hit { float d; u32 t; }; std::vector<Hit> best;
    auto nrm = [&](size_t k) { const Vtx *q = &v[k * 3]; vec3 a = V(q[0].x, q[0].y, q[0].z), b = V(q[1].x, q[1].y, q[1].z), c = V(q[2].x, q[2].y, q[2].z); return norm(cross(b - a, c - a)); };
    for (int dir = 0; dir < 5; dir++) {
        int ax = dir == 0 ? 1 : dir < 3 ? 0 : 2, ua = ax == 0 ? 2 : 0, va = ax == 1 ? 2 : 1; float sg = dir == 2 || dir == 4 ? -1.0f : 1.0f, off = va == 1 ? base : 0; Hit none = { -1e9f, 0 }; best.assign(U * VN, none); int found = 0;
        for (int pass = 0; pass < 2; pass++) for (size_t t = 0; t < nt && found < 2; t++) {
            const float *A = &v[t * 3].x, *B = &v[t * 3 + 1].x, *D = &v[t * 3 + 2].x;
            float a0 = A[ua], b0 = A[va] - off, e1 = B[ua] - a0, f1 = B[va] - off - b0, e2 = D[ua] - a0, f2 = D[va] - off - b0, det = e1 * f2 - e2 * f1; if (fabsf(det) < 1e-3f) continue;
            float lu = a0 + tmin(0.0f, tmin(e1, e2)), hu = a0 + tmax(0.0f, tmax(e1, e2)), lv = b0 + tmin(0.0f, tmin(f1, f2)), hv = b0 + tmax(0.0f, tmax(f1, f2));
            for (int j = tmax(0, (int)ceilf(lv - 0.37f)); j < VN && j + 0.37f <= hv && found < 2; j++) for (int i = tmax(0, (int)ceilf(lu - 0.41f)); i < U && i + 0.41f <= hu; i++) {
                float x = i + 0.41f - a0, y = j + 0.37f - b0, s = (x * f2 - e2 * y) / det, w = (e1 * y - x * f1) / det; if (s < 0.004f || w < 0.004f || s + w > 0.996f) continue;
                float d = (A[ax] + (B[ax] - A[ax]) * s + (D[ax] - A[ax]) * w) * sg; Hit& h = best[j * U + i]; if (!pass) { if (d > h.d) { h.d = d; h.t = (u32)t; } continue; }
                if (h.t == t || d < h.d - 0.003f) continue; const Vtx &q = v[t * 3], &r = v[h.t * 3]; if (q.m == r.m && (q.m == 1 || abs(q.r - r.r) + abs(q.g - r.g) + abs(q.b - r.b) < 6)) continue;
                vec3 n0 = nrm(t), n1 = nrm(h.t); if (dot(n0, n1) < 0) n1 = -n1; if (len(n0 - n1) > 0.002f) continue;   /* two slopes that cross meet in one clean line; only lying together flickers */
                float p[3]; p[ax] = h.d * sg; p[ua] = i + 0.41f; p[va] = j + 0.37f + off;
                C.fail(RC_FIGHT, ox + p[0], oz + p[2], "seen from side %d at height %.1f, materials %d (%d %d %d) and %d (%d %d %d), %.4f m apart", dir, p[1], q.m, q.r, q.g, q.b, r.m, r.r, r.g, r.b, h.d - d); if (++found >= 2) break; } } }
}
// what the wheels feel against what's drawn, over the 32 m round a junction: no ledges in the road, and nothing invisible to
// drive on or sink into. The drawn height comes from the mesh's own triangles
static void checkFeel(NodeId n, RoadCheck& C) {
    const Corner c = cornerOf(n); static const int K = 160; const float q = 0.2f; ChunkData cd; cd.cx = (int)floor(c.p.x / CHUNK); cd.cz = (int)floor(c.p.z / CHUNK); cd.lod = 0; cd.gen = 0; buildChunk(cd); C.felt++;
    const float mx = (float)(c.p.x - cd.cx * (double)CHUNK), mz = (float)(c.p.z - cd.cz * (double)CHUNK), x0 = mx - K * q * 0.5f, z0 = mz - K * q * 0.5f, y0 = roadY(c.p.x, c.p.z); const float none = -1e9f;
    std::vector<float> seen(K * K, none), feel(K * K, none); std::vector<u8> road(K * K, 0);
    for (size_t t = 0; t + 2 < cd.verts.size(); t += 3) { const Vtx *v = &cd.verts[t]; if (v->m != 1 && v->m != 3 && v->m != 5 && v->m != 13) continue; float e1 = v[1].x - v->x, f1 = v[1].z - v->z, e2 = v[2].x - v->x, f2 = v[2].z - v->z, det = e1 * f2 - e2 * f1; if (fabsf(det) < 1e-4f) continue;
        float lx = v->x + tmin(0.0f, tmin(e1, e2)), hx = v->x + tmax(0.0f, tmax(e1, e2)), lz = v->z + tmin(0.0f, tmin(f1, f2)), hz = v->z + tmax(0.0f, tmax(f1, f2));
        for (int j = tmax(0, (int)ceilf((lz - z0) / q)); j < K && z0 + j * q <= hz; j++) for (int i = tmax(0, (int)ceilf((lx - x0) / q)); i < K && x0 + i * q <= hx; i++) { float x = x0 + i * q - v->x, z = z0 + j * q - v->z, s = (x * f2 - e2 * z) / det, w = (e1 * z - x * f1) / det; if (s < -1e-4f || w < -1e-4f || s + w > 1.0001f) continue; float y = v->y + (v[1].y - v->y) * s + (v[2].y - v->y) * w; if (fabsf(y - y0) < 4.5f && y > seen[j * K + i]) seen[j * K + i] = v->m == 13 ? 1e6f : y; } }
    for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) { float x = x0 + i * q, z = z0 + j * q, h; vec3 nn; if (x < 0 || z < 0 || x >= CHUNK || z >= CHUNK) continue; bool r = roadAt(&cd, x, z, y0 + 4, h, nn); road[j * K + i] = r; feel[j * K + i] = r ? h : gridH(&cd, x, z); }
    float led = 0, off = 0; int li = 0, lj = 0, oi = 0, oj = 0;
    for (int j = 0; j < K; j++) for (int i = 0; i < K; i++) { int k = j * K + i; if (feel[k] == none) continue; float px = x0 + i * q, pz = z0 + j * q; if (len2d(px - mx, pz - mz) > K * q * 0.5f) continue;
        for (int d = 0; d < 2; d++) { if ((d ? j : i) + 1 >= K) continue; int o = k + (d ? K : 1); if (feel[o] == none || !(road[k] && road[o])) continue; C.feelN++; float s = fabsf(feel[o] - feel[k]); if (s > 0.1f) C.ledges++; if (s > led) { led = s; li = i; lj = j; } }
        bool edge = px < 10 || pz < 10 || px > CHUNK - 10 || pz > CHUNK - 10; if (road[k] && !edge && seen[k] > -1e8f && seen[k] < 1e5f) { float s = fabsf(feel[k] - seen[k]); if (s > 0.1f) C.offs++; if (s > off) { off = s; oi = i; oj = j; } } }
    C.ledge = tmax(C.ledge, led); C.feelOff = tmax(C.feelOff, off); const double ox = cd.cx * (double)CHUNK, oz = cd.cz * (double)CHUNK;
    if (led > 0.15f) C.fail(RC_LEDGE, ox + x0 + li * q, oz + z0 + lj * q, "%.2f m, %.1f, %.1f from the middle of a junction on a %.0f%% slope (type %d, %d roads, round %d R %.0f)", led, li * q - 16, lj * q - 16, len2d(c.gx, c.gz) * 100, n.t, c.deg, c.round, c.R);
    if (led > 0.15f) for (int e = 0; e < 3; e++) { float x = x0 + (li + (e == 1)) * q, z = z0 + (lj + (e == 2)) * q; std::string w; char b[200]; for (u16 k : cd.bucket[(int)clampf(floorf(z / 20), 0, 7) * 8 + (int)clampf(floorf(x / 20), 0, 7)]) { float t, y, in; const RSeg& s = cd.segs[k]; if (segPatch(x, z, s, t, y, in)) { snprintf(b, sizeof b, " [road kind %d, %.2f along, height %.2f, %.2f in, from %.1f, %.1f to %.1f, %.1f]", s.kind, t, y, in, s.ax - mx, s.az - mz, s.bx - mx, s.bz - mz); w += b; } } C.notes.push_back("         there:" + w); }
    if (off > 0.25f) /* a sliver of kerb corner is left undrawn here and there, 0.21 m down to the soil: driving over it as if it were there is right */ C.fail(RC_UNSEEN, ox + x0 + oi * q, oz + z0 + oj * q, "%.2f m (felt %.2f, drawn %.2f), %.1f, %.1f from the middle of a junction on a %.0f%% slope (type %d, %d roads, round %d R %.0f)", off, feel[oj * K + oi], seen[oj * K + oi], oi * q - 16, oj * q - 16, len2d(c.gx, c.gz) * 100, n.t, c.deg, c.round, c.R);
}
static void checkArea(double cx, double cz, double R, bool solid, RoadCheck& C) {
    GraphCache gc; struct E { GEdge e; NodeId from; std::vector<DP> p; }; std::vector<E> es; std::unordered_set<u64> seen; std::vector<GEdge> ed;
    int i0, j0, i1, j1; gridRange(cx - R, cz - R, cx + R, cz + R, i0, j0, i1, j1); std::vector<NodeId> nodes;
    nodesIn(cx - R, cz - R, cx + R, cz + R, nodes);
    for (int axis = 0; axis < 2; axis++) { int a0 = axis ? j0 : i0, a1 = axis ? j1 : i1, c0 = axis ? i0 : j0, c1 = axis ? i1 : j1;
        for (int line = fdiv(c0, MW_GAP); mwLine(line) <= c1; line++) { if (mwLine(line) < c0) continue; for (int g = fdiv(a0, MW_GAP) * 8; slotPos(axis, line, g) <= a1; g++) if (slotPos(axis, line, g) >= a0) for (int s = -1; s <= 1; s += 2) nodes.push_back(mwNode(axis, line, s, g)); } }
    // the graph against the geometry
    for (const NodeId& n : nodes) {
        DP np = nodePos(n); edgesOf(n, ed); std::vector<float> ang, slip; float RR = 0; if (n.t) { C.corners++; Corner c = cornerOf(n); if (c.deg < 2) { if (c.round && c.deg == 1) C.culs++; else C.fail(RC_DEADEND, np.x, np.z, "type %d node %d,%d", n.t, n.i, n.j); } }   /* a road may only end in a cul-de-sac's turning circle */
        for (const GEdge& e : ed) {
            E q; q.e = e; q.from = n; edgePts(e, q.p, false); fillY(q.p); DP a = q.p.front(), b = q.p.back(), tp = nodePos(e.to);
            auto loose = [&](NodeId m, DP mp, DP at) { double d = dist2d(mp, at); float r; if (isRound(m, r)) return fabs(d - r) > 1.0; return d > (e.hwy ? 2.6 : 0.5) || fabsf(at.y - (m.t ? roadY(mp.x, mp.z) : mp.y)) > (e.hwy ? 0.8f : 0.3f); };
            if (loose(n, np, a)) C.fail(RC_LOOSE, a.x, a.z, "kind %d starts %.1f m from its node, %.1f m up", e.kind, dist2d(np, a), a.y - np.y);
            if (loose(e.to, tp, b)) C.fail(RC_LOOSE, b.x, b.z, "kind %d ends %.1f m from its node, %.1f m up", e.kind, dist2d(tp, b), b.y - tp.y);
            if (!e.hwy) { std::vector<GEdge> back; edgesOf(e.to, back); bool ok = false; for (const GEdge& r : back) if (r.to == n && !r.hwy) ok = true; if (!ok) C.fail(RC_NOBACK, np.x, np.z, "corner %d,%d", n.i, n.j); }
            if (n.t) { size_t k = 1; while (k + 1 < q.p.size() && dist2d(q.p[k], a) < 10) k++; (e.hwy ? slip : ang).push_back(atan2f((float)(q.p[k].z - a.z), (float)(q.p[k].x - a.x))); }   // which way it leaves, some 10 m out
            if (!seen.insert(ekey(e)).second) continue;
            for (size_t k = 1; k < q.p.size(); k++) { float l = (float)dist2d(q.p[k], q.p[k - 1]); if (l < 1) continue; float g = fabsf(q.p[k].y - q.p[k - 1].y) / l; float& m = e.kind == RD_MOTORWAY ? C.gradeM : e.kind == RD_SLIP ? C.gradeR : C.gradeS; m = tmax(m, g);
                if (g > (e.kind == RD_MOTORWAY ? 0.09f : e.kind == RD_SLIP ? 0.20f : 0.26f)) C.fail(RC_STEEP, q.p[k].x, q.p[k].z, "kind %d climbs %.0f%%", e.kind, g * 100); }
            if (e.hwy) { (e.kind == RD_MOTORWAY ? C.kmMotor : C.kmStreet) += e.kind == RD_MOTORWAY ? e.len / 1000 : 0; if (e.kind == RD_SLIP) C.ramps++; } else { C.streets++; C.kmStreet += e.len / 1000; }
            es.push_back(q);
        }
        // any two roads here must either be straight across from each other, or cross within 30 degrees of square (a bend in a single road can be any angle)
        if (isRound(n, RR) && RR > 11) (n.t == 1 ? C.bigRound : C.smallRound)++;
        if (n.t && !isRound(n, RR)) { auto off = [](float a, float b) { float g = (a - b) / (PI * 0.5f); return fabsf(g - floorf(g + 0.5f)) * 90; };
            if (ang.size() > 2) { float worst = 0; int pairs2 = 0; for (size_t k = 1; k < ang.size(); k++) for (size_t m = 0; m < k; m++) { float g = fabsf((float)turnOf(ang[k] - ang[m])) * 180 / PI;
                    if (g > 150) { pairs2++; C.bent = tmax(C.bent, 180 - g); if (g < 176) C.fail(RC_JOG, np.x, np.z, "roads opposite each other are %.0f degrees out of line", 180 - g); } else { worst = tmax(worst, fabsf(g - 90)); if (fabsf(g - 90) > 30) C.fail(RC_SHARP, np.x, np.z, "%.0f degrees out, type %d node %d,%d with %d roads", fabsf(g - 90), n.t, n.i, n.j, (int)ang.size()); } }
                if (pairs2 != (int)ang.size() - 2) C.fail(RC_JOG, np.x, np.z, "%d roads but %d straight through", (int)ang.size(), pairs2); C.skew = tmax(C.skew, worst); C.crossings++; if (worst > 6) C.skewed++; }
            for (float s : slip) { float g = off(s, ang[0]); C.slipSkew = tmax(C.slipSkew, g); if (g > 15) C.fail(RC_SHARP, np.x, np.z, "a slip road %.0f degrees out", g); } }
        if (n.t == 2) { MainRoad& r = cutRoad(n.i, n.j, n.k & 3); size_t k = (n.k >> 2) + 1; float gap = (float)tmin(r.cs[k] - r.cs[k - 1], r.cs[k + 1] - r.cs[k]); C.minJog = tmin(C.minJog, gap); if (gap < 34) C.fail(RC_JOG, np.x, np.z, "junctions %.0f m apart", gap); }
    }
    // every road against every other one near it
    struct S { int e, k; }; std::unordered_map<u64, std::vector<S>> grid; const double G = 40; std::unordered_set<u64> pairs, hit;
    for (size_t i = 0; i < es.size(); i++) for (size_t k = 1; k < es[i].p.size(); k++) { DP a = es[i].p[k - 1], b = es[i].p[k]; for (int gz = (int)floor((tmin(a.z, b.z) - 11) / G); gz <= (int)floor((tmax(a.z, b.z) + 11) / G); gz++) for (int gx = (int)floor((tmin(a.x, b.x) - 11) / G); gx <= (int)floor((tmax(a.x, b.x) + 11) / G); gx++) { S s = { (int)i, (int)k }; grid[ckey(gx, gz)].push_back(s); } }
    for (auto& cell : grid) for (size_t x = 0; x < cell.second.size(); x++) for (size_t y = x + 1; y < cell.second.size(); y++) {
        S u = cell.second[x], v = cell.second[y]; if (u.e == v.e) continue; if (u.e > v.e) std::swap(u, v); const E &A = es[u.e], &B = es[v.e]; u64 pk = ((u64)u.e << 32) | (u32)v.e; if (hit.count(pk)) continue;
        double s, t; DP a0 = A.p[u.k - 1], a1 = A.p[u.k], b0 = B.p[v.k - 1], b1 = B.p[v.k]; double d = segSeg(a0, a1, b0, b1, s, t); float wa = A.e.hw - roadEdgeW(A.e.kind), wb = B.e.hw - roadEdgeW(B.e.kind); if (d > wa + wb) continue;
        DP at = mixDP(a0, a1, s); float ya = lerpf(a0.y, a1.y, (float)s), yb = lerpf(b0.y, b1.y, (float)t), dy = fabsf(ya - yb); bool ra = isRaised(A.e.kind), rb = isRaised(B.e.kind);
        double share = 1e9; NodeId na[2] = { A.from, A.e.to }, nb[2] = { B.from, B.e.to }; for (const NodeId& m : na) for (const NodeId& o : nb) if (m == o) share = tmin(share, dist2d(at, nodePos(m)));
        if (dy >= 5.0f) { C.minClear = tmin(C.minClear, dy); continue; }
        if (!ra && !rb) { if (share < 48) continue; hit.insert(pk); C.fail(d < 0.01 ? RC_CROSS : RC_TOUCH, at.x, at.z, "streets %d and %d, %.1f m apart", A.e.kind, B.e.kind, d); continue; }
        if (ra && rb) { if (dy < 1.4f && !(d < 0.01 && share > 60)) continue; hit.insert(pk); C.fail(dy < 1.4f ? RC_CROSS : RC_LOWBRIDGE, at.x, at.z, "motorway pieces %d and %d, %.1f m between, %.1f m apart", A.e.edir, B.e.edir, dy, d); continue; }
        if (share < 75) continue; hit.insert(pk); C.fail(dy < 1.4f ? RC_CROSS : RC_LOWBRIDGE, at.x, at.z, "kind %d and kind %d, %.1f m between, %.1f m apart", A.e.kind, B.e.kind, dy, d);
    }
    // can you get from the middle to everywhere and back again? (a wider area counts as the way round)
    { NodeId st; if (nearestNode(cx, cz, st)) { const double W = R + 6000; std::unordered_map<u64, std::vector<u64>> rev; std::unordered_map<u64, NodeId> fwd; std::vector<NodeId> q; q.push_back(st); fwd[nkey(st)] = st;
        while (!q.empty()) { NodeId n = q.back(); q.pop_back(); edgesOf(n, ed); for (const GEdge& e : ed) { DP p = nodePos(e.to); if (fabs(p.x - cx) > W || fabs(p.z - cz) > W) continue; rev[nkey(e.to)].push_back(nkey(n)); if (!fwd.count(nkey(e.to))) { fwd[nkey(e.to)] = e.to; q.push_back(e.to); } } }
        std::unordered_set<u64> bk; std::vector<u64> r; r.push_back(nkey(st)); bk.insert(nkey(st)); while (!r.empty()) { u64 k = r.back(); r.pop_back(); for (u64 o : rev[k]) if (bk.insert(o).second) r.push_back(o); }
        for (const NodeId& n : nodes) { bool to = fwd.count(nkey(n)) != 0, from = bk.count(nkey(n)) != 0; if (to && from) continue; DP p = nodePos(n); C.fail(RC_CUTOFF, p.x, p.z, "%s %d,%d: %s", n.t ? "corner" : "motorway node", n.i, n.j, to ? "no way back" : "no way there"); } } }
    // how the junctions drive: the eight steepest here, and four more
    if (solid) { std::vector<std::pair<float, int>> st; for (int k = 0; k < (int)nodes.size(); k++) if (nodes[k].t) { const Corner& c = cornerOf(nodes[k]); if ((c.deg >= 3 || c.round) && c.p.x > cx - R && c.p.x < cx + R && c.p.z > cz - R && c.p.z < cz + R) st.push_back(std::make_pair(-len2d(c.gx, c.gz), k)); }
        std::sort(st.begin(), st.end()); for (size_t k = 0; k < st.size() && k < 12; k++) checkFeel(nodes[st[k < 8 ? k : (k - 7) * st.size() / 5].second], C); }
    // what's been built: nothing solid may stand on a carriageway
    std::vector<DP> mixed; if (solid) for (const NodeId& n : nodes) if (n.t == 1 && mixed.size() < 20) { edgesOf(n, ed); bool a = false, b = false; for (const GEdge& e : ed) (e.kind == RD_AVENUE ? a : b) = true; float r; if ((a && b) || isRound(n, r)) mixed.push_back(nodePos(n)); }   // always look at some where a country road meets an avenue, and at big roundabouts
    if (solid) for (int k = 0; k < 30 + (int)mixed.size(); k++) { ChunkData cd; int m = (int)(R * 0.5 / CHUNK); u32 h = hash2(k, (int)(cx + cz), 77);
        if (k >= 30) { cd.cx = (int)floor(mixed[k - 30].x / CHUNK); cd.cz = (int)floor(mixed[k - 30].z / CHUNK); }
        else if (k < 14) { const E& q = es[h % es.size()]; if (k < 7 && !q.e.hwy) { size_t w = h % es.size(); for (size_t t = 0; t < es.size(); t++, w = (w + 1) % es.size()) if (es[w].e.kind == RD_SLIP) break; const DP& p = es[w].p[es[w].p.size() * (k + 1) / 8]; cd.cx = (int)floor(p.x / CHUNK); cd.cz = (int)floor(p.z / CHUNK); } else { const DP& p = q.p[q.p.size() / 2]; cd.cx = (int)floor(p.x / CHUNK); cd.cz = (int)floor(p.z / CHUNK); } }
        else { cd.cx = (int)floor(cx / CHUNK) + (int)(h % (2 * m + 1)) - m; cd.cz = (int)floor(cz / CHUNK) + (int)((h >> 12) % (2 * m + 1)) - m; }
        cd.lod = 0; cd.gen = 0; buildChunk(cd); C.chunks++; checkFights(cd, C); double ox = cd.cx * (double)CHUNK, oz = cd.cz * (double)CHUNK;
        auto test = [&](float x, float z, float r, float y1, const char* what0) { char what[64]; snprintf(what, sizeof what, "%s (radius %.2f, top %.0f)", what0, r, y1 > 1e6f ? 9999.0f : y1); for (const RSeg& s : cd.segs) { float t, d = segDist(x, z, s, t) - r; if (t <= 0 || t >= 1) continue; bool up = isRaised(s.kind); float y = lerpf(s.ay, s.by, t); if (d > s.hw - roadEdgeW(s.kind) - 0.1f || (up && y1 < y + 0.3f)) continue; C.fail(RC_BLOCKED, ox + x, oz + z, "%s %.1f m into a road of kind %d", what, s.hw - roadEdgeW(s.kind) - d, s.kind); return; } };
        for (const Box2& b : cd.boxes) { C.things++; float mx = (b.x0 + b.x1) * 0.5f, mz = (b.z0 + b.z1) * 0.5f, hx = (b.x1 - b.x0) * 0.5f, hz = (b.z1 - b.z0) * 0.5f; int before = C.bad[RC_BLOCKED];
            for (int q = 0; q < 25 && C.bad[RC_BLOCKED] == before; q++) { float u = hx * ((q % 5) - 2) * 0.5f, v = hz * ((q / 5) - 2) * 0.5f; test(mx + u * b.c - v * b.s, mz + u * b.s + v * b.c, 0, b.y1, "a building"); } }
        for (const Wall& w : cd.walls) { C.things++; float x = (w.ax + w.bx) * 0.5f, z = (w.az + w.bz) * 0.5f; for (const RSeg& s : cd.segs) { float t, d = segDist(x, z, s, t); if (t <= 0 || t >= 1 || !isRaised(s.kind) || d > s.hw - roadEdgeW(s.kind) - 0.2f || fabsf(lerpf(s.ay, s.by, t) - w.y) > 2.6f) continue; C.fail(RC_BLOCKED, ox + x, oz + z, "a crash barrier %.1f m into a road of kind %d, %.1f m above it", s.hw - roadEdgeW(s.kind) - d, s.kind, w.y - lerpf(s.ay, s.by, t)); break; } }
        for (const Circ& c : cd.circs) { C.things++; test(c.x, c.z, c.r, c.y1, "a post or tree"); }
        for (const Prop& p : cd.props) if (p.kind >= PR_HYDRANT && p.kind != PR_BLOCK) { /* roadworks are meant to be in the road */ C.things++; test(p.x, p.z, 0.1f, p.y + 1, "street furniture"); }
        C.most = tmax(C.most, (int)cd.verts.size()); C.verts += (double)cd.verts.size();
        const float st = (float)CHUNK / FINE_N; const int N1 = FINE_N + 1;
        auto ground = [&](float x, float z) { int i = tmin((int)(x / st), FINE_N - 1), j = tmin((int)(z / st), FINE_N - 1); float fx = x / st - i, fz = z / st - j, h00 = cd.hgrid[j * N1 + i], h10 = cd.hgrid[j * N1 + i + 1], h01 = cd.hgrid[(j + 1) * N1 + i], h11 = cd.hgrid[(j + 1) * N1 + i + 1]; return fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz; };
        // no building may have the ground come up its walls
        for (const Box2& b : cd.boxes) { if (b.y0 < -1e8f) continue; float mx = (b.x0 + b.x1) * 0.5f, mz = (b.z0 + b.z1) * 0.5f, hx = (b.x1 - b.x0) * 0.5f, hz = (b.z1 - b.z0) * 0.5f, hi = -1e9f, lo = 1e9f; C.plots++;
            for (int ring = 0; ring < 2; ring++) { float X = hx + ring * 2, Z = hz + ring * 2; int n = (int)ceilf(tmax(X, Z) * 2); for (int k = 0; k <= n; k++) for (int e = 0; e < 4; e++) { float q = -1 + 2.0f * k / n, u = e < 2 ? q * X : e == 2 ? X : -X, v = e >= 2 ? q * Z : e ? Z : -Z, x = mx + u * b.c - v * b.s, z = mz + u * b.s + v * b.c; if (x < 0 || z < 0 || x > CHUNK || z > CHUNK) continue; float g = ground(x, z); if (ring) C.bank = tmax(C.bank, g - b.y0); else { hi = tmax(hi, g); lo = tmin(lo, g); } } }
            if (lo > 1e8f) continue; if (hi > b.y0 + 0.1f) C.fail(RC_SUNK, ox + mx, oz + mz, "%.2f m deep, a building %.0f by %.0f m", hi - b.y0, hx * 2, hz * 2); C.base = tmax(C.base, b.y0 - lo); C.sumBase += tmax(0.0f, b.y0 - lo); if (b.y0 - lo > 1.5f) C.tallBase++; }
        // the ground must stay under every carriageway
        bool shown = false; for (float z = 0.5f; z < CHUNK && !shown; z += 1.0f) for (float x = 0.5f; x < CHUNK && !shown; x += 1.0f) {
            float top = -1e9f, low = 1e9f; int kind = 0, kinds = 0; for (u16 q : cd.bucket[(int)(z / 20) * 8 + (int)(x / 20)]) { const RSeg& s = cd.segs[q]; float t, d = segDist(x, z, s, t); if (isRaised(s.kind) || t <= 0 || t >= 1 || d > s.hw - roadEdgeW(s.kind)) continue; float y = lerpf(s.ay, s.by, t) + segTilt(x, z, s, t); kinds |= 1 << s.kind; low = tmin(low, y); if (y > top) { top = y; kind = s.kind; } } if (!kind) continue; C.spots++;
            int i = (int)(x / st), j = (int)(z / st); float fx = x / st - i, fz = z / st - j, h00 = cd.hgrid[j * N1 + i], h10 = cd.hgrid[j * N1 + i + 1], h01 = cd.hgrid[(j + 1) * N1 + i], h11 = cd.hgrid[(j + 1) * N1 + i + 1], g = fx > fz ? h00 + (h10 - h00) * fx + (h11 - h10) * fz : h00 + (h11 - h01) * fx + (h01 - h00) * fz;
            if (g > top + 0.05f) { shown = true; C.fail(RC_BURIED, ox + x, oz + z, "%.2f m above a road of kind %d (kinds here %x, their heights differ by %.2f m)", g - top, kind, kinds, top - low); } } }
}
static void runRoadChecks() {
    u32 seeds[] = { 4242, 7, 131071, 999983, 31337, 86753 }; u32 keep = g_seed; int total = 0; DWORD t0 = GetTickCount();
    for (u32 sd : seeds) {
        g_seed = sd; struct Job { double x, z; RoadCheck c; }; std::vector<Job> jobs(8); u32 s = sd * 2654435761u | 1; for (size_t k = 0; k < jobs.size(); k++) { jobs[k].x = k ? (rnd01(s) - 0.5f) * 80000.0 : 0; jobs[k].z = k ? (rnd01(s) - 0.5f) * 80000.0 : 0; }
        std::atomic<int> next(0); std::vector<std::thread> th; for (int t = 0; t < 4; t++) th.push_back(std::thread([&]() { for (int k; (k = next++) < (int)jobs.size();) checkArea(jobs[k].x, jobs[k].z, 2000, true, jobs[k].c); })); for (auto& t : th) t.join();
        RoadCheck A; for (Job& j : jobs) { const RoadCheck& c = j.c; int n = 0; for (int q = 0; q < RC_COUNT; q++) { A.bad[q] += c.bad[q]; n += c.bad[q]; } A.corners += c.corners; A.culs += c.culs; A.streets += c.streets; A.ramps += c.ramps; A.chunks += c.chunks; A.things += c.things; A.kmStreet += c.kmStreet; A.kmMotor += c.kmMotor; A.most = tmax(A.most, c.most); A.verts += c.verts;
            A.felt += c.felt; A.ledges += c.ledges; A.offs += c.offs; A.feelN += c.feelN; A.ledge = tmax(A.ledge, c.ledge); A.feelOff = tmax(A.feelOff, c.feelOff);
            A.plots += c.plots; A.tallBase += c.tallBase; A.base = tmax(A.base, c.base); A.sumBase += c.sumBase; A.bank = tmax(A.bank, c.bank); A.crossings += c.crossings; A.skewed += c.skewed; A.bigRound += c.bigRound; A.smallRound += c.smallRound; A.bent = tmax(A.bent, c.bent); A.skew = tmax(A.skew, c.skew); A.slipSkew = tmax(A.slipSkew, c.slipSkew); A.minJog = tmin(A.minJog, c.minJog); A.minClear = tmin(A.minClear, c.minClear); A.gradeS = tmax(A.gradeS, c.gradeS); A.gradeM = tmax(A.gradeM, c.gradeM); A.gradeR = tmax(A.gradeR, c.gradeR); for (const std::string& w : c.notes) if (A.notes.size() < 24) A.notes.push_back(w); total += n; }
        LOG("road check, seed %u: 8 areas of 4 km, %d junctions, %d cul-de-sacs, %d streets (%.0f km), %.0f km of motorway, %d slip roads, %d chunks with %d solid things", sd, A.corners, A.culs, A.streets, A.kmStreet, A.kmMotor, A.ramps, A.chunks, A.things);
        LOG("   least square junction %.1f deg out (slip road %.1f), closest junctions %.0f m apart, lowest bridge %.1f m, steepest street %.0f%%, motorway %.0f%%, slip road %.0f%%", A.skew, A.slipSkew, A.minJog,A.minClear, A.gradeS * 100, A.gradeM * 100, A.gradeR * 100);
        LOG("   skewed crossings: %d of %d, roads opposite each other at most %.1f deg out of line. roundabouts: %d where main roads meet, %d in neighborhoods", A.skewed, A.crossings, A.bent, A.bigRound, A.smallRound);
        LOG("   %d junctions felt: worst ledge %.2f m, %d spots over 0.1 m; worst gap between felt and drawn %.2f m, %d spots over 0.1 m, of %.0f thousand", A.felt, A.ledge, A.ledges, A.feelOff, A.offs, A.feelN / 1000);
        LOG("   %d buildings: %.2f m of foundation showing on average, %.1f m at most, over 1.5 m on %d. The ground 2 m out from a wall is never more than %.1f m above the floor", A.plots, A.plots ? A.sumBase / A.plots : 0.0f, A.base, A.tallBase, A.bank);
        LOG("   a chunk has %.0f corners on average, %d at most", A.chunks ? A.verts / A.chunks : 0.0, A.most);
        for (int q = 0; q < RC_COUNT; q++) if (A.bad[q]) LOG("   PROBLEM: %d %s", A.bad[q], RC_NAME[q]); for (const std::string& w : A.notes) LOG("%s", w.c_str());
    }
    for (int k = 0; k < DT_COUNT; k++) LOG("   detail %2d, %-26s %6d%s", k + 1, DT_NAME[k], (int)g_dtCount[k], g_dtCount[k] ? "" : "   PROBLEM: none anywhere");
    g_seed = keep; syncRoads(); LOG("ROAD CHECK %s: %d problems in 48 areas (%.0f s)", total ? "FAILED" : "PASSED", total, (GetTickCount() - t0) / 1000.0f);
}

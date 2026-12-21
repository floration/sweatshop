// roadtest.h - proves the road network is sound, over several worlds and places picked at random in each. Part of the
// self test only. Every road in a 4 km square is checked against every other, and the graph against the geometry:
//   dead ends, loose ends, edges with no way back, places you can't get to or away from,
//   roads that cross or touch without a junction, bridges too low, junctions too sharp, climbs too steep,
//   and buildings, trees or bridge piers standing on a carriageway.
#pragma once

enum { RC_DEADEND, RC_LOOSE, RC_NOBACK, RC_CUTOFF, RC_CROSS, RC_TOUCH, RC_LOWBRIDGE, RC_SHARP, RC_STEEP, RC_BLOCKED, RC_COUNT };
static const char* RC_NAME[RC_COUNT] = { "dead ends", "loose ends", "one-way streets", "cut-off nodes", "crossings without a junction", "roads touching", "low bridges", "sharp junctions (<35 deg)", "steep roads", "things standing on a road" };
struct RoadCheck {
    int bad[RC_COUNT] = {}, corners = 0, streets = 0, ramps = 0, chunks = 0, things = 0; double kmStreet = 0, kmMotor = 0;
    float minAngle = 180, minClear = 1e9f, gradeS = 0, gradeM = 0, gradeR = 0; std::vector<std::string> notes;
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
static void checkArea(double cx, double cz, double R, bool solid, RoadCheck& C) {
    GraphCache gc; struct E { GEdge e; NodeId from; std::vector<DP> p; }; std::vector<E> es; std::unordered_set<u64> seen; std::vector<GEdge> ed;
    int i0, j0, i1, j1; gridRange(cx - R, cz - R, cx + R, cz + R, i0, j0, i1, j1); std::vector<NodeId> nodes;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (cornerAt(i, j).deg) { NodeId n = { 1, i, j }; nodes.push_back(n); }
    for (int axis = 0; axis < 2; axis++) { int a0 = axis ? j0 : i0, a1 = axis ? j1 : i1, c0 = axis ? i0 : j0, c1 = axis ? i1 : j1;
        for (int line = fdiv(c0, MW_GAP); mwLine(line) <= c1; line++) { if (mwLine(line) < c0) continue; for (int g = fdiv(a0, MW_GAP) * 8; slotPos(g) <= a1; g++) if (slotPos(g) >= a0) for (int s = -1; s <= 1; s += 2) nodes.push_back(mwNode(axis, line, s, g)); } }
    // the graph against the geometry
    for (const NodeId& n : nodes) {
        DP np = nodePos(n); edgesOf(n, ed); std::vector<float> ang; if (n.t == 1) { C.corners++; if (cornerAt(n.i, n.j).deg < 2) C.fail(RC_DEADEND, np.x, np.z, "corner %d,%d", n.i, n.j); }
        for (const GEdge& e : ed) {
            E q; q.e = e; q.from = n; edgePts(e, q.p, false); fillY(q.p); DP a = q.p.front(), b = q.p.back(), tp = nodePos(e.to);
            auto loose = [&](NodeId m, DP mp, DP at) { double d = dist2d(mp, at); if (m.t == 1 && latRound(m.i, m.j)) return fabs(d - roundR(m.i, m.j)) > 1.0; return d > (e.hwy ? 2.6 : 0.5) || fabsf(at.y - (m.t == 1 ? roadY(mp.x, mp.z) : mp.y)) > (e.hwy ? 0.8f : 0.3f); };
            if (loose(n, np, a)) C.fail(RC_LOOSE, a.x, a.z, "kind %d starts %.1f m from its node, %.1f m up", e.kind, dist2d(np, a), a.y - np.y);
            if (loose(e.to, tp, b)) C.fail(RC_LOOSE, b.x, b.z, "kind %d ends %.1f m from its node, %.1f m up", e.kind, dist2d(tp, b), b.y - tp.y);
            if (!e.hwy) { std::vector<GEdge> back; edgesOf(e.to, back); bool ok = false; for (const GEdge& r : back) if (r.to == n && !r.hwy) ok = true; if (!ok) C.fail(RC_NOBACK, np.x, np.z, "corner %d,%d", n.i, n.j);
                size_t k = 1; while (k + 1 < q.p.size() && dist2d(q.p[k], a) < 9) k++; ang.push_back(atan2f((float)(q.p[k].z - a.z), (float)(q.p[k].x - a.x))); }
            if (!seen.insert(ekey(e)).second) continue;
            for (size_t k = 1; k < q.p.size(); k++) { float l = (float)dist2d(q.p[k], q.p[k - 1]); if (l < 1) continue; float g = fabsf(q.p[k].y - q.p[k - 1].y) / l; float& m = e.kind == RD_MOTORWAY ? C.gradeM : e.kind == RD_SLIP ? C.gradeR : C.gradeS; m = tmax(m, g);
                if (g > (e.kind == RD_MOTORWAY ? 0.09f : e.kind == RD_SLIP ? 0.20f : 0.26f)) C.fail(RC_STEEP, q.p[k].x, q.p[k].z, "kind %d climbs %.0f%%", e.kind, g * 100); }
            if (e.hwy) { (e.kind == RD_MOTORWAY ? C.kmMotor : C.kmStreet) += e.kind == RD_MOTORWAY ? e.len / 1000 : 0; if (e.kind == RD_SLIP) C.ramps++; } else { C.streets++; C.kmStreet += e.len / 1000; }
            es.push_back(q);
        }
        if (n.t == 1 && !latRound(n.i, n.j) && ang.size() > 1) { std::sort(ang.begin(), ang.end()); for (size_t k = 0; k < ang.size(); k++) { float g = k + 1 < ang.size() ? ang[k + 1] - ang[k] : ang[0] + 2 * PI - ang[k]; g /= DEGR; C.minAngle = tmin(C.minAngle, g); if (g < 35) C.fail(RC_SHARP, np.x, np.z, "%.0f degrees, corner %d,%d swing %.2f diagonals %d%d%d%d", g, n.i, n.j, cornerAt(n.i, n.j).swing, ledgeKind(n.i, n.j, 2) != 0, ledgeKind(n.i - 1, n.j - 1, 2) != 0, ledgeKind(n.i, n.j - 1, 3) != 0, ledgeKind(n.i - 1, n.j, 3) != 0); } }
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
    // what's been built: nothing solid may stand on a carriageway
    if (solid) for (int k = 0; k < 30; k++) { ChunkData cd; int m = (int)(R * 0.5 / CHUNK); u32 h = hash2(k, (int)(cx + cz), 77);
        if (k < 14) { const E& q = es[h % es.size()]; if (k < 7 && !q.e.hwy) { size_t w = h % es.size(); for (size_t t = 0; t < es.size(); t++, w = (w + 1) % es.size()) if (es[w].e.kind == RD_SLIP) break; const DP& p = es[w].p[es[w].p.size() * (k + 1) / 8]; cd.cx = (int)floor(p.x / CHUNK); cd.cz = (int)floor(p.z / CHUNK); } else { const DP& p = q.p[q.p.size() / 2]; cd.cx = (int)floor(p.x / CHUNK); cd.cz = (int)floor(p.z / CHUNK); } }
        else { cd.cx = (int)floor(cx / CHUNK) + (int)(h % (2 * m + 1)) - m; cd.cz = (int)floor(cz / CHUNK) + (int)((h >> 12) % (2 * m + 1)) - m; }
        cd.lod = 0; cd.gen = 0; buildChunk(cd); C.chunks++; double ox = cd.cx * (double)CHUNK, oz = cd.cz * (double)CHUNK;
        auto test = [&](float x, float z, float r, float y1, const char* what0) { char what[64]; snprintf(what, sizeof what, "%s (radius %.2f, top %.0f)", what0, r, y1 > 1e6f ? 9999.0f : y1); for (const RSeg& s : cd.segs) { float t, d = segDist(x, z, s, t) - r; if (t <= 0 || t >= 1) continue; bool up = isRaised(s.kind); float y = lerpf(s.ay, s.by, t); if (d > s.hw - roadEdgeW(s.kind) - 0.1f || (up && y1 < y + 0.3f)) continue; C.fail(RC_BLOCKED, ox + x, oz + z, "%s %.1f m into a road of kind %d", what, s.hw - roadEdgeW(s.kind) - d, s.kind); return; } };
        for (const Box2& b : cd.boxes) { C.things++; float mx = (b.x0 + b.x1) * 0.5f, mz = (b.z0 + b.z1) * 0.5f, hx = (b.x1 - b.x0) * 0.5f, hz = (b.z1 - b.z0) * 0.5f; int before = C.bad[RC_BLOCKED];
            for (int q = 0; q < 25 && C.bad[RC_BLOCKED] == before; q++) { float u = hx * ((q % 5) - 2) * 0.5f, v = hz * ((q / 5) - 2) * 0.5f; test(mx + u * b.c - v * b.s, mz + u * b.s + v * b.c, 0, b.y1, "a building"); } }
        for (const Wall& w : cd.walls) { C.things++; float x = (w.ax + w.bx) * 0.5f, z = (w.az + w.bz) * 0.5f; for (const RSeg& s : cd.segs) { float t, d = segDist(x, z, s, t); if (t <= 0 || t >= 1 || !isRaised(s.kind) || d > s.hw - roadEdgeW(s.kind) - 0.2f || fabsf(lerpf(s.ay, s.by, t) - w.y) > 2.6f) continue; C.fail(RC_BLOCKED, ox + x, oz + z, "a crash barrier %.1f m into a road of kind %d, %.1f m above it", s.hw - roadEdgeW(s.kind) - d, s.kind, w.y - lerpf(s.ay, s.by, t)); break; } }
        for (const Circ& c : cd.circs) { C.things++; test(c.x, c.z, c.r, c.y1, "a post or tree"); } }
}
static void runRoadChecks() {
    u32 seeds[] = { 4242, 7, 131071, 999983, 31337, 86753 }; u32 keep = g_seed; int total = 0; DWORD t0 = GetTickCount();
    for (u32 sd : seeds) {
        g_seed = sd; struct Job { double x, z; RoadCheck c; }; std::vector<Job> jobs(8); u32 s = sd * 2654435761u | 1; for (size_t k = 0; k < jobs.size(); k++) { jobs[k].x = k ? (rnd01(s) - 0.5f) * 80000.0 : 0; jobs[k].z = k ? (rnd01(s) - 0.5f) * 80000.0 : 0; }
        std::atomic<int> next(0); std::vector<std::thread> th; for (int t = 0; t < 4; t++) th.push_back(std::thread([&]() { for (int k; (k = next++) < (int)jobs.size();) checkArea(jobs[k].x, jobs[k].z, 2000, true, jobs[k].c); })); for (auto& t : th) t.join();
        RoadCheck A; for (Job& j : jobs) { const RoadCheck& c = j.c; int n = 0; for (int q = 0; q < RC_COUNT; q++) { A.bad[q] += c.bad[q]; n += c.bad[q]; } A.corners += c.corners; A.streets += c.streets; A.ramps += c.ramps; A.chunks += c.chunks; A.things += c.things; A.kmStreet += c.kmStreet; A.kmMotor += c.kmMotor;
            A.minAngle = tmin(A.minAngle, c.minAngle); A.minClear = tmin(A.minClear, c.minClear); A.gradeS = tmax(A.gradeS, c.gradeS); A.gradeM = tmax(A.gradeM, c.gradeM); A.gradeR = tmax(A.gradeR, c.gradeR); for (const std::string& w : c.notes) if (A.notes.size() < 24) A.notes.push_back(w); total += n; }
        LOG("road check, seed %u: 8 areas of 4 km, %d junctions, %d streets (%.0f km), %.0f km of motorway, %d slip roads, %d chunks with %d solid things", sd, A.corners, A.streets, A.kmStreet, A.kmMotor, A.ramps, A.chunks, A.things);
        LOG("   sharpest junction %.0f deg, lowest bridge %.1f m, steepest street %.0f%%, motorway %.0f%%, slip road %.0f%%", A.minAngle, A.minClear, A.gradeS * 100, A.gradeM * 100, A.gradeR * 100);
        for (int q = 0; q < RC_COUNT; q++) if (A.bad[q]) LOG("   PROBLEM: %d %s", A.bad[q], RC_NAME[q]); for (const std::string& w : A.notes) LOG("%s", w.c_str());
    }
    g_seed = keep; syncRoads(); LOG("ROAD CHECK %s: %d problems in 48 areas (%.0f s)", total ? "FAILED" : "PASSED", total, (GetTickCount() - t0) / 1000.0f);
}

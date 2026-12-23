// town.h - what gets built on the streets. Each superblock is parcelled into lots by walking along both sides of every
// street in it, the way land really is sold: the zone and the kind of road decide what goes up. Shopping strips with their
// parking out front line the main roads, houses turn their backs to them and face the lanes, towers fill the downtown blocks.
#pragma once
#include "roads.h"

enum LotKind { LT_HOUSE, LT_FLATS, LT_SHOP, LT_TOWER, LT_SHED, LT_STORE, LT_SILO, LT_BOXES };   // LT_STORE: a big shop at the back of its own car park
static inline float storeDepth(const Lot& l) { return l.hz * 0.42f; }   // half the depth of the building at the back of an LT_STORE lot

static void makeLots(Face& f) {
    if (f.lotsDone) return; f.lotsDone = true; if (!f.town || f.zone == Z_PARK) return;
    // the roads a lot has to keep clear of, bucketed by 40 m squares
    struct Sg { double ax, az, bx, bz; float hw; }; std::vector<Sg> segs; std::unordered_map<u64, std::vector<int>> cell; const double G = 40;
    auto road = [&](const std::vector<DP>& p, float hw) { for (size_t i = 1; i < p.size(); i++) { Sg s = { p[i - 1].x, p[i - 1].z, p[i].x, p[i].z, hw }; double m = hw + 4; int q = (int)segs.size(); segs.push_back(s);
        for (int z = (int)floor((tmin(s.az, s.bz) - m) / G); z <= (int)floor((tmax(s.az, s.bz) + m) / G); z++) for (int x = (int)floor((tmin(s.ax, s.bx) - m) / G); x <= (int)floor((tmax(s.ax, s.bx) + m) / G); x++) cell[ckey(x, z)].push_back(q); } };
    auto clear = [&](double x, double z, float gap) { auto it = cell.find(ckey((int)floor(x / G), (int)floor(z / G))); if (it == cell.end()) return true;
        for (int q : it->second) { const Sg& s = segs[q]; double dx = s.bx - s.ax, dz = s.bz - s.az, l = dx * dx + dz * dz, t = l > 1e-9 ? ((x - s.ax) * dx + (z - s.az) * dz) / l : 0; t = t < 0 ? 0 : t > 1 ? 1 : t; double ex = s.ax + dx * t - x, ez = s.az + dz * t - z, r = s.hw + gap; if (ex * ex + ez * ez < r * r) return false; } return true; };
    std::vector<std::vector<DP>> rings; std::vector<DP> pts;
    for (const FSide& s : f.side) { const MainRoad& r = mainRoad(s.a, s.b, s.dir); road(r.p, roadHW(r.kind));
        int e[4]; roadEnds(s.a, s.b, s.dir, e[0], e[1], e[2], e[3]); for (int q = 0; q < 4; q += 2) { const SkNode& n = junction(e[q], e[q + 1]); if (!n.round) continue;   // a big roundabout at the corner: the ring, and the whole of the island
            for (int w = 0; w < 2; w++) { double R = w ? n.R * 0.5 : n.R; pts.clear(); for (int k = 0; k <= 20; k++) { double a = k * 6.2831853 / 20; DP p = { n.p.x + cos(a) * R, n.p.z + sin(a) * R }; pts.push_back(p); } road(pts, w ? n.R * 0.5f : roadHW(RD_STREET)); } } }
    for (int k = 0; k < (int)f.e.size(); k++) if (f.e[k].on) { const FEdge& e = fillLine(f, k); float hw = roadHW(e.kind); size_t n = e.p.size(); pts = e.p;   // the tarmac runs on half a width past each end, to fill in the corner
        auto past = [&](DP a, DP b) { double l = tmax(dist2d(a, b), 0.01); DP q = { a.x - (b.x - a.x) / l * hw, a.z - (b.z - a.z) / l * hw }; return q; }; pts.insert(pts.begin(), past(e.p[0], e.p[1])); pts.push_back(past(e.p[n - 1], e.p[n - 2])); road(pts, hw); }
    for (const FNode& q : f.n) if (q.on && q.round) { pts.clear(); for (int k = 0; k <= 20; k++) { double a = k * 6.2831853 / 20; DP p = { q.p.x + cos(a) * q.R, q.p.z + sin(a) * q.R }; pts.push_back(p); } road(pts, roadHW(q.R > 15 ? RD_STREET : RD_LANE)); if (q.R < 11) rings.push_back(pts); }
    std::unordered_map<u64, std::vector<int>> near_; const double LG = 60;
    auto claim = [&](DP c, float yaw, float hx, float hz, float gap, u8 kind, float h, u32 seed) {
        double ax = cos(yaw), az = sin(yaw); auto P = [&](double u, double v) { DP p = { c.x + ax * u - az * v, c.z + az * u + ax * v }; return p; };
        if (!inPoly(f.poly, c.x, c.z)) return false; for (int e = 0; e < 4; e++) { float len = e < 2 ? hx : hz; int n = (int)(len / 4) + 1; for (int k = 0; k <= n; k++) { double a = -len + 2 * len * k / n; DP q = e < 2 ? P(a, e ? hz : -hz) : P(e == 3 ? hx : -hx, a); if (!clear(q.x, q.z, gap)) return false; } }
        if (!clear(c.x, c.z, gap)) return false; if (f.motor) for (int k = 0; k < 5; k++) { DP q = k == 4 ? c : P((k & 1) ? hx : -hx, (k & 2) ? hz : -hz); if (mwKeepOut(q.x, q.z, -20)) return false; }
        double rad = sqrt(hx * hx + hz * hz); int gx = (int)floor(c.x / LG), gz = (int)floor(c.z / LG);
        for (int z = -1; z <= 1; z++) for (int x = -1; x <= 1; x++) { auto it = near_.find(ckey(gx + x, gz + z)); if (it == near_.end()) continue; for (int q : it->second) { const Lot& o = f.lots[q]; double dx = o.c.x - c.x, dz = o.c.z - c.z, r2 = rad + sqrt(o.hx * o.hx + o.hz * o.hz) + 1; if (dx * dx + dz * dz > r2 * r2) continue;
            double ox = cos(o.yaw), oz = sin(o.yaw); bool apart = false; for (int k = 0; k < 4 && !apart; k++) { double ux = k == 0 ? ax : k == 1 ? -az : k == 2 ? ox : -oz, uz = k == 0 ? az : k == 1 ? ax : k == 2 ? oz : ox;
                double r = hx * fabs(ax * ux + az * uz) + hz * fabs(-az * ux + ax * uz) + o.hx * fabs(ox * ux + oz * uz) + o.hz * fabs(-oz * ux + ox * uz); if (fabs(dx * ux + dz * uz) > r + (kind == LT_HOUSE ? 2.6 : 0.6)) apart = true; } if (!apart) return false; } }
        Bio b = bioAt(c.x, c.z); if (b.urban < SUB_T - 0.012f || baseH(c.x, c.z, b) < 1.5f) return false;
        Lot l; l.c = c; l.yaw = yaw; l.hx = hx; l.hz = hz; l.h = h; l.kind = kind; l.zone = (u8)f.zone; l.seed = seed; near_[ckey(gx, gz)].push_back((int)f.lots.size()); f.lots.push_back(l); return true; };
    // walk down one side of a road, offering what this part of town would build
    auto row = [&](const std::vector<DP>& p, float hw, int side, bool main, u32 seed) {
        u32 s = seed | 1; double L = lineLen(p), t = 7 + rnd01(s) * 8; size_t k = 1; double acc = 0;
        while (t < L - 7) {
            while (k + 1 < p.size() && acc + dist2d(p[k - 1], p[k]) < t) { acc += dist2d(p[k - 1], p[k]); k++; } double l = dist2d(p[k - 1], p[k]); DP o = mixDP(p[k - 1], p[k], l > 1e-6 ? (t - acc) / l : 0); double tx = (p[k].x - p[k - 1].x) / tmax(l, 1e-6), tz = (p[k].z - p[k - 1].z) / tmax(l, 1e-6), nx = -tz * side, nz = tx * side;
            float dense = smooth(CITY_T, CITY_T + 0.12f, bioAt(o.x, o.z).urban), yaw = (float)atan2(-nx, nz); bool put = false; float step = 9, a = rnd01(s), b = rnd01(s), c = rnd01(s), d = rnd01(s); u32 sd = rnd32(s);
            auto offer = [&](float hx, float hz, float set, float gap, u8 kind, float h) { DP q = { o.x + nx * (hw + set + hz) + tx * hx, o.z + nz * (hw + set + hz) + tz * hx }; if (put || !claim(q, yaw, hx, hz, gap, kind, h, sd)) return; put = true; step = hx * 2; };
            if (main && (f.zone == Z_SUBURB || f.zone == Z_FLATS || f.zone == Z_SHOPS)) {   // the strip: big stores behind their car parks, small shops up at the road, and gaps
                if (d < 0.55f) { offer(17 + a * 12, 19 + b * 4, 1.5f, 1.0f, LT_STORE, 5.5f + c * 3); offer(11 + a * 5, 15 + b * 2, 1.5f, 1.0f, LT_STORE, 4.5f + c * 2); }
                if (d < 0.8f) offer(6 + a * 5, 7 + b * 2, 1.4f, 0.8f, LT_SHOP, 5 + c * 5); step += 3 + rnd01(s) * (f.zone == Z_SUBURB ? 26 : 9);
            } else switch (f.zone) {
                case Z_DOWNTOWN: { float th = 16 + c * 22 + (0.25f + dense * dense) * (30 + d * 130); offer(12 + a * 6, 13 + b * 3, 0.6f, 0.5f, LT_TOWER, th); offer(9 + a * 3, 10 + b * 2, 0.6f, 0.5f, LT_TOWER, th * 0.7f); offer(6, 7, 0.6f, 0.5f, LT_SHOP, 8 + c * 14); step += 0.8f + (a < 0.08f ? 14 : 0); break; }
                case Z_SHOPS: offer(5 + a * 4, 7 + b * 3, 1.2f, 0.8f, LT_SHOP, 6 + c * 8 + dense * d * 14); step += 0.8f + (d < 0.15f ? 7 : 0); break;
                case Z_FLATS: offer(8 + a * 5, 7 + b * 2, 3.2f, 0.8f, LT_FLATS, 11 + c * 9 + dense * d * 16); step += 3 + d * 5; break;
                case Z_WORKS: offer(18 + a * 14, 12 + b * 9, 7, 1.5f, LT_SHED, 0); offer(10 + a * 5, 8 + b * 3, 5, 1.5f, LT_SHED, 0); step += 8 + d * 12; break;
                default: { float ex = exurb(o.x, o.z); offer(5.4f + a * 1.8f + ex, 4 + b, 6 + c * 2.5f + ex * (2 + d * 3), 0.8f, LT_HOUSE, 0); step += 5 + d * 5 + ex * (8 + c * 22); break; } }   // at the edge of town they sit further back, with ground all round
            t += tmax(step, 6.0f);
        } };
    u32 S = hash2(f.a * 3 + f.half, f.b, g_seed + 80); auto isMain = [](int kind) { return kind == RD_AVENUE; };
    for (int q = 0; q < (int)f.side.size(); q++) { const FSide& sd = f.side[q]; const MainRoad& r = mainRoad(sd.a, sd.b, sd.dir); row(r.p, roadHW(r.kind), sd.rev ? -1 : 1, isMain(r.kind), hash2(q, 1, S)); }   // the inside of the superblock is on the +90 degree side of its outline
    for (int k = 0; k < (int)rings.size(); k++) row(rings[k], roadHW(RD_LANE), -1, false, hash2(k, 2, S));   // houses fan out round the end of a cul-de-sac
    for (int pass = 0; pass < 2; pass++) for (int k = 0; k < (int)f.e.size(); k++) if (f.e[k].on && (f.e[k].kind == RD_AVENUE) == (pass == 0)) for (int side = -1; side <= 1; side += 2) row(f.e[k].p, roadHW(f.e[k].kind), side, false, hash2(k, 4 + side, S));
    if (f.zone == Z_WORKS) { u32 s = S | 1; int n = (int)((f.x1 - f.x0) * (f.z1 - f.z0) / 2600); for (int k = 0; k < n; k++) { DP q = { f.x0 + rnd01(s) * (f.x1 - f.x0), f.z0 + rnd01(s) * (f.z1 - f.z0) }; bool silo = rnd01(s) < 0.3f; float a = rnd01(s), yaw = (float)patternFor(f).turn + (a < 0.5f ? 0 : PI * 0.5f); u32 sd = rnd32(s); if (silo) claim(q, yaw, 3, 3, 1.5f, LT_SILO, 9 + a * 6, sd); else claim(q, yaw, 6.1f, 1.3f, 1.5f, LT_BOXES, 0, sd); } }   // yards: silos and stacks of containers
}

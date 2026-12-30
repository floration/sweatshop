// roads.h - paths and roads over a land. A Road is a style (the knobs in growroad.h) and a row of dots. Laying it means: find out how high
// the ground is along it, smooth that into something you could walk or drive on, dig and fill the ground to match, put bridges where it is
// too far down, clear what stood in the way, and build the road itself in pieces of a few meters. Roads are laid one after the other, and
// each one meets those that were there before at their own height.
// Heights in here are counted away from the ground (times up), so the same sums also work on a ceiling.
#pragma once
#include "assets.h"
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast, and so is what comes after it in edits.h
#pragma optimize("gs", on)
#endif

using grow::Sam;
static u32 coat(u32 under, u32 over) { // one color with a strength over another
    float a = (over >> 24) / 255.0f, b = (under >> 24) / 255.0f, t = a + b * (1 - a);
    if (t <= 0) return 0;
    return packCol((unCol(over) * a + unCol(under) * (b * (1 - a))) * (1 / t), t);
}
struct Road {
    grow::Made q;
    int tx = 0, tz = 0;     // the dots count from this tile
    std::vector<vec3> dots; // y: 1 when it was not set by hand but found on the way there
    std::vector<Sam> g;     // the ground along it, measured once in an endless world, where no tile can see all of it
    bool borderA = false, borderB = false;
    int node = -1; // the Roads node that asked for it
    std::shared_ptr<const Road> was; // the last one that was measured, while this one still waits for it
};
static const float ROAD_REACH = 46; // how far to the side a road can change the ground

static FlowP flowOf(const Road& r, float ox = 0, float oz = 0) { // moved by so much
    auto f = std::make_shared<grow::Flow>();
    grow::follow(r.dots, r.q, *f);
    grow::dress(*f, r.q);
    f->borderA = r.borderA;
    f->borderB = r.borderB;
    f->freeA = !r.borderA;
    f->freeB = !r.borderB;
    for (auto& s : f->s) s.x += ox, s.z += oz;
    for (auto& p : f->posts) p.p.x += ox, p.p.z += oz;
    f->x0 += ox;
    f->x1 += ox;
    f->z0 += oz;
    f->z1 += oz;
    return f;
}
static bool flowNear(const grow::Flow& f, float x, float z, float r, float wrap) {
    float dx = fabsf(x - (f.x0 + f.x1) * .5f), dz = fabsf(z - (f.z0 + f.z1) * .5f);
    if (wrap > 0) dx = fabsf(dx - wrap * floorf(dx / wrap + .5f)), dz = fabsf(dz - wrap * floorf(dz / wrap + .5f));
    return dx <= (f.x1 - f.x0) * .5f + r && dz <= (f.z1 - f.z0) * .5f + r;
}
static bool onRoad(const grow::Flow& f, float x, float z, float spare, float wrap) { // on the part of it that lies on the ground
    if (f.s.size() < 2 || !flowNear(f, x, z, f.half + spare, wrap)) return false;
    float s = 0, o = 0;
    return f.nearest(x, z, wrap, f.half + spare, s, o) < f.half + spare && f.at(s).on < .5f;
}
static bool onDeck(const grow::Flow& f, float x, float z, float y, float spare, float wrap) { // the same, or on a bridge of it at about this height
    if (f.s.size() < 2 || !flowNear(f, x, z, f.half + spare, wrap)) return false;
    float s = 0, o = 0;
    if (f.nearest(x, z, wrap, f.half + spare, s, o) >= f.half + spare) return false;
    auto k = f.at(s);
    return k.on < .5f || fabsf(k.y - y) < 1.5f;
}
// A road that ends on the bridge of another (b, which counts from ox, oz) starts out from its deck.
static void meet(const grow::Flow& f, const grow::Flow& b, float wrap, std::vector<Sam>& g, float ox = 0, float oz = 0) {
    if (f.closed || b.s.size() < 2 || b.spans.empty()) return;
    const int n = (int)g.size();
    for (int e = 0; e < 2; e++)
        for (int k = 0; k < n; k++) {
            int i = e ? n - 1 - k : k;
            float x = f.s[i].x - ox, z = f.s[i].z - oz, s = 0, o = 0;
            if (!flowNear(b, x, z, b.half, wrap) || b.nearest(x, z, wrap, b.half, s, o) >= b.half) break;
            auto q = b.at(s);
            if (q.on < .5f) break;
            g[i].l = g[i].m = g[i].r = q.y + q.tilt * clampf(o, -b.all, b.all);
            g[i].pin = 2;
        }
}
// The ground along a road, from whoever knows it. h gives false where nobody does; what was measured before is kept there.
static bool measure(const grow::Flow& f, const std::function<bool(float, float, float&)>& h, const std::vector<FlowP>& before, float wrap, std::vector<Sam>& g, const grow::Flow* was = 0, const std::vector<Sam>* old = 0) {
    bool all = true;
    float o = tmax(f.all, .8f);
    g.resize(f.s.size());
    for (size_t i = 0; i < f.s.size(); i++) {
        const auto& s = f.s[i];
        Sam& q = g[i];
        q.l = q.m = q.r = q.pin = 0;
        bool ok = h(s.x, s.z, q.m) && h(s.x + s.dz * o, s.z - s.dx * o, q.l) && h(s.x - s.dz * o, s.z + s.dx * o, q.r);
        if (!ok) {
            float al = 0, of = 0;
            if (was && old && was->s.size() > 1 && old->size() == was->s.size() && was->nearest(s.x, s.z, 0, 4, al, of) < 3) q = (*old)[tmin(old->size() - 1, (size_t)(al / was->step + .5f))];
            else {
                all = false;
                q = i ? g[i - 1] : q;
            }
            continue;
        }
        for (const FlowP& b : before)
            if (b.get() != &f && onRoad(*b, s.x, s.z, 0, wrap)) q.pin = 1;
    }
    for (const FlowP& b : before)
        if (b.get() != &f) meet(f, *b, wrap, g);
    return all;
}
// How high the road runs, and where it needs a bridge.
static void settle(grow::Flow& f, const std::vector<Sam>& g, float water) {
    using namespace grow;
    const int n = (int)f.s.size();
    if (n < 2 || (int)g.size() != n) return;
    const float climb = f.q.v[RD_CLIMB] / 100, st = f.step, high = f.q.v[RD_SPAN];
    const bool wet = water > -1e8f, ring = f.closed;
    const int m = ring ? n - 1 : n; // in a ring the last one is the first one again
    auto at = [&](int i) { return ring ? ((i % m) + m) % m : tmax(0, tmin(m - 1, i)); };
    std::vector<float> t(m), a(m), b(m), y(m), tl(m);
    std::vector<char> on(m, 0);
    for (int i = 0; i < m; i++) {
        t[i] = g[i].m;
        if (wet && t[i] < water + .4f && g[i].pin < .5f) t[i] = water + 1.25f + tmin(f.half * .15f, 1.2f);
    }
    // narrow gullies are filled up to the lower rim: that is where a bridge goes. Beyond its ends it goes on level, so that they stay down
    int w = (int)(45 / st), more = ring ? 0 : 2 * w, M = m + 2 * more;
    std::vector<float> T(M), T1(M), T2(M);
    for (int i = 0; i < M; i++) T[i] = t[at(i - more)];
    auto widest = [&](const std::vector<float>& in, std::vector<float>& o, float sg) { // the highest (or lowest) within w, in one pass
        auto ix = [&](int i) { return ring ? ((i % M) + M) % M : tmax(0, tmin(M - 1, i)); };
        std::deque<int> q;
        int next = -w;
        for (int i = 0; i < M; i++) {
            for (; next <= i + w; next++) {
                while (!q.empty() && in[ix(q.back())] * sg <= in[ix(next)] * sg) q.pop_back();
                q.push_back(next);
            }
            while (q.front() < i - w) q.pop_front();
            o[i] = in[ix(q.front())];
        }
    };
    widest(T, T1, 1);
    widest(T1, T2, -1);
    for (int i = 0; i < m; i++) b[i] = T2[i + more];
    for (int i = 0; i < m; i++) on[i] = b[i] - t[i] > high && g[i].pin < .5f;
    for (int dir = -1; dir <= 1; dir += 2)
        for (int k = 0; k < 2 * m; k++) {
            int i = at(dir > 0 ? k % m : m - 1 - k % m), j = at(i - dir);
            if (!on[i] && on[j] && b[i] - t[i] > .7f && g[i].pin < .5f) on[i] = 1;
        }
    for (int i = 0; i < m; i++)
        if (on[i]) t[i] = b[i];
    // no steeper than it may be: as much is dug away as is filled up
    a = b = t;
    for (int k = 1; k < 2 * m; k++) {
        if (!ring && k >= m) break;
        int i = at(k), j = at(k - 1), p = at(m - 1 - k), q = at(m - k);
        a[i] = tmax(a[i], a[j] - climb * st);
        b[i] = tmin(b[i], b[j] + climb * st);
        a[p] = tmax(a[p], a[q] - climb * st);
        b[p] = tmin(b[p], b[q] + climb * st);
    }
    for (int i = 0; i < m; i++) y[i] = (a[i] + b[i]) * .5f;
    auto soften = [&](std::vector<float>& v, int r) {
        std::vector<double> sum(m + 1, 0);
        for (int i = 0; i < m; i++) sum[i + 1] = sum[i] + v[i];
        for (int i = 0; i < m; i++) {
            int k = ring ? tmin(r, (m - 1) / 2) : tmin(r, tmin(i, m - 1 - i)), lo = i - k, hi = i + k;
            double q = sum[tmin(hi, m - 1) + 1] - sum[tmax(lo, 0)];
            if (lo < 0) q += sum[m] - sum[m + lo];
            if (hi >= m) q += sum[hi - m + 1];
            v[i] = (float)(q / (2 * k + 1));
        }
    };
    int r = tmax(1, (int)(clampf(f.half * 1.6f + 2, 3, 12) / st));
    soften(y, r);
    soften(y, r);
    // the ends stay on the ground, and where it crosses another road it is as high as that one
    std::vector<int> pins;
    for (int i = 0; i < m; i++)
        if (g[i].pin > .5f || (!ring && (i == 0 || i == m - 1))) pins.push_back(i);
    if (!pins.empty()) {
        std::vector<float> z = y;
        for (size_t k = 0; k < pins.size(); k++) {
            int p = pins[k], q = k + 1 < pins.size() ? pins[k + 1] : pins[0] + m;
            z[p] = t[p];
            if (k + 1 == pins.size() && !ring) break;
            float tp = t[p], tq = t[at(q % m)], c = tmax(climb, fabsf(tp - tq) / (st * tmax(1, q - p)) * 1.02f) * st;
            for (int i = p + 1; i < q; i++) z[i % m] = clampf(y[i % m], tmax(tp - c * (i - p), tq - c * (q - i)), tmin(tp + c * (i - p), tq + c * (q - i)));
        }
        y = z;
    }
    if (wet)
        for (int i = 0; i < m; i++)
            if (g[i].pin < .5f) y[i] = tmax(y[i], water + .3f);
    // what hangs in the air now
    for (int i = 0; i < m; i++) on[i] = g[i].pin < .5f && (y[i] - g[i].m > high || (wet && g[i].m < water + .4f && y[i] - g[i].m > .5f));
    for (int dir = -1; dir <= 1; dir += 2)
        for (int k = 0; k < 2 * m; k++) {
            int i = dir > 0 ? k % m : m - 1 - k % m, j = at(i - dir);
            if (!on[i] && on[j] && y[i] - g[i].m > .9f && g[i].pin < .5f) on[i] = 1;
        }
    f.spans.clear();
    for (int i = 0; i < m;) {
        if (!on[i]) {
            i++;
            continue;
        }
        int e = i, gap = 0;
        for (int k = i; k < m && gap * st < 5; k++) {
            if (on[k]) e = k, gap = 0;
            else if (g[k].pin > .5f) break;
            else gap++;
        }
        bool keep = (e - i) * st > 2.5f || (i == 0 && f.borderA) || (e == m - 1 && f.borderB);
        for (int k = i; k <= e; k++) on[k] = keep;
        if (keep) f.spans.push_back(std::make_pair(i * st, e * st));
        i = e + 1;
    }
    float flat = f.q.v[RD_LEVEL], wide = 2 * tmax(f.all, .8f);
    for (int i = 0; i < m; i++) tl[i] = on[i] ? 0 : clampf((g[i].r - g[i].l) / wide, -.6f, .6f) * (g[i].pin > .5f ? 1 : 1 - flat);
    soften(tl, tmax(1, (int)(3 / st)));
    for (int i = 0; i < n; i++) {
        int k = ring ? i % m : i;
        f.s[i].y = y[k];
        f.s[i].tilt = tl[k];
        f.s[i].on = on[k] || g[k].pin > 1.5f; // on another one's deck it does not lie on the ground either
        f.s[i].g = g[k].m;
    }
    bool pinned = false;
    for (const Sam& q : g) pinned = pinned || q.pin > .5f;
    f.rank = pinned ? 1 : 0;
}
// The ground next to a road: h is what it was. w: how much of it is the road's doing.
static float carve(const grow::Flow& f, float x, float z, float h, float wrap, float edge, float* side = 0) {
    using namespace grow;
    if (side) *side = 1e9f;
    if (f.s.size() < 2 || !flowNear(f, x, z, ROAD_REACH, wrap)) return h;
    const float core = f.all + 1.3f;
    auto shape = [&](float d, float want, float on) {
        float b = clampf(tmax(f.q.v[RD_BANKS], fabsf(want - h) * 1.5f), 1, tmax(1.0f, ROAD_REACH - core));
        return lerpf(h, want, (1 - smooth(core, core + b, d)) * (1 - on));
    };
    float s = 0, o = 0, d = f.nearest(x, z, wrap, ROAD_REACH, s, o), y = h;
    if (d < ROAD_REACH) {
        auto k = f.at(s);
        if (side) *side = d + k.on * 100;
        y = shape(d, k.y + k.tilt * clampf(o, -f.all, f.all), k.on);
    }
    if (edge < 24 && (f.borderA || f.borderB)) { // by the border it only counts what the neighbor knows too: a straight road that crosses it
        float v = h;
        for (int e = 0; e < 2; e++) {
            if (!(e ? f.borderB : f.borderA)) continue;
            const auto& k = f.s[e ? f.s.size() - 1 : 0];
            float ox = x - k.x, oz = z - k.z, c = -ox * k.dz + oz * k.dx, al = ox * k.dx + oz * k.dz;
            if (fabsf(c) < ROAD_REACH && fabsf(al) < 30) v = shape(fabsf(c), k.y + k.tilt * clampf(c, -f.all, f.all), k.on);
        }
        return lerpf(v, y, smooth(0, 24, tmax(edge, 0.0f)));
    }
    return edge < 24 ? lerpf(h, y, smooth(0, 24, tmax(edge, 0.0f))) : y;
}
static float guard(const std::vector<FlowP>& all, size_t me, float x, float z, float wrap) { // 0 on a road that was there first
    float k = 1;
    for (size_t j = 0; j < me; j++) {
        const grow::Flow& f = *all[j];
        if (f.s.size() < 2 || !flowNear(f, x, z, f.all + 3, wrap)) continue;
        float s = 0, o = 0, d = f.nearest(x, z, wrap, f.all + 3, s, o);
        if (d < f.all + 3 && f.at(s).on < .5f) k = tmin(k, smooth(f.all + .3f, f.all + 3, d));
    }
    return k;
}

// ---- building it
static void clipMold(plants::Mold& m, const std::vector<vec3>& walls) { // keep what is on the inner side: x * a + z * b <= c
    for (vec3 w : walls) {
        std::vector<Vtx> o;
        o.reserve(m.v.size());
        for (size_t i = 0; i + 2 < m.v.size(); i += 3) {
            const Vtx* t = &m.v[i];
            float d[3];
            for (int k = 0; k < 3; k++) d[k] = t[k].p[0] * w.x + t[k].p[2] * w.z - w.y;
            if (d[0] <= 0 && d[1] <= 0 && d[2] <= 0) {
                o.insert(o.end(), t, t + 3);
                continue;
            }
            Vtx p[4];
            int n = 0;
            for (int k = 0; k < 3; k++) {
                int q = (k + 1) % 3;
                if (d[k] <= 0) p[n++] = t[k];
                if ((d[k] <= 0) != (d[q] <= 0)) {
                    Vtx c = t[k];
                    float u = d[k] / (d[k] - d[q]);
                    for (int e = 0; e < 3; e++) c.p[e] = lerpf(t[k].p[e], t[q].p[e], u);
                    p[n++] = c;
                }
            }
            for (int k = 2; k < n; k++) o.push_back(p[0]), o.push_back(p[k - 1]), o.push_back(p[k]);
        }
        m.v.swap(o);
    }
}
struct Digest { // 64 bits that stand for whatever goes into it
    u64 k = 1469598103934665603ull;
    void eat(const void* p, size_t n) {
        const u8* b = (const u8*)p;
        for (size_t i = 0; i < n; i++) k = (k ^ b[i]) * 1099511628211ull;
    }
    void num(float f) {
        f = f == 0 ? 0 : f;
        eat(&f, 4);
    }
};
struct Laying { // how a tile is looked at
    int tx = 0, tz = 0;
    bool endless = false, bent = false, baked = false;
    Cut cut = { false, false, 0, 0, 0 };
    float wrap() const { return endless ? 0 : TILE; }
    void nearCut(float& x, float& z) const { // the copy of a place that is closest to a piece cut out
        x -= TILE * floorf((x - cut.x) / TILE + .5f);
        z -= TILE * floorf((z - cut.z) / TILE + .5f);
    }
    // Does something at x, z that is so big reach into the piece? walls: what has to be cut off it, counted from x, z.
    bool reaches(float& x, float& z, float reach, std::vector<vec3>& walls) const {
        nearCut(x, z);
        float dx = x - cut.x, dz = z - cut.z, R = cut.half;
        if (!(cut.round ? dx * dx + dz * dz < (R + reach) * (R + reach) : fabsf(dx) < R + reach && fabsf(dz) < R + reach)) return false;
        if (cut.has(x, z, reach + 6)) return true;
        int k = cut.round ? 96 : 4;
        for (int e = 0; e < k; e++) {
            float w = 2 * PI * e / k, cx = k == 4 ? (e == 0 ? 1.0f : e == 2 ? -1.0f : 0.0f) : cosf(w), cz = k == 4 ? (e == 1 ? 1.0f : e == 3 ? -1.0f : 0.0f) : sinf(w), rr = cut.round ? R * cosf(PI / k) : R;
            float far_ = dx * cx + dz * cz;
            if (far_ + reach + 6 < rr) continue;
            walls.push_back(V(cx, rr - far_, cz));
        }
        return true;
    }
};
static bool bulky(const Part& p) { // a building: it has to stand clear with its walls, not only with its middle
    if (p.mat == MAT_WALL || p.mat == MAT_SLAB || p.mat == MAT_NEON) return true;
    const std::string& n = lib().m[p.mesh].name;
    return !n.compare(0, 9, "grow:hous") || !n.compare(0, 9, "grow:towe") || !n.compare(0, 9, "grow:wall");
}
static bool overRoad(const Part& p) { // made for a road to go through it
    grow::Made q;
    if (!grow::parse(lib().m[p.mesh].name, q)) return false;
    if (q.kind == grow::K_SPRAY) return (int)q.v[grow::SY_WHAT] == grow::SY_UNDER || (int)q.v[grow::SY_WHAT] == grow::SY_TRAIN;
    if (q.kind == grow::K_PISTE) return (int)q.v[grow::PI_WHAT] == grow::PI_STATION; // the lift starts in it
    if (q.kind != grow::K_WONDER) return false;
    const int w = (int)q.v[grow::WO_WHAT];
    return w == grow::WN_TUNNEL || w == grow::WN_LINING || w == grow::WN_TORII;
}

#include "wires.h"

// Lay these roads over a tile. first: the number of the first one, for whoever clicks on it (below 0: they came from the nodes).
// goneAt says whether something beside the road was taken away by hand.
static void layRoads(TileData& o, const std::vector<RoadP>& roads, bool byHand, const Laying& L, const std::function<bool(float, float)>& goneAt) {
    using namespace grow;
    if (roads.empty() || o.h.empty()) return;
    const float up = o.hang ? -1.0f : 1.0f, wrap = L.wrap(), water = o.water > -1e8f && !o.hang ? o.water : NO_WATER;
    const size_t old = o.flows.size();
    std::vector<int> number;
    const std::vector<float> h0 = o.h;
    if (byHand) o.under = o.h;
    auto H = [&](float x, float z) { // the ground as it is now
        if (wrap > 0) x -= wrap * floorf(x / wrap), z -= wrap * floorf(z / wrap);
        return o.ground(x, z) * up;
    };
    struct Bore { // a tunnel that stands here: a road in it leaves the hill round it alone
        vec3 c, x, z;
        float z0, z1, w;
    };
    std::vector<Bore> bores;
    std::map<int, int> known;
    for (const Part& p : o.parts) {
        auto it = known.find(p.mesh);
        if (it == known.end()) {
            grow::Made q;
            const std::string& nm = lib().m[p.mesh].name;
            const bool is = !nm.compare(0, 9, "grow:wond") && grow::parse(nm, q) && q.kind == grow::K_WONDER;
            it = known.insert({ p.mesh, !is ? 0 : (int)q.v[grow::WO_WHAT] == grow::WN_LINING ? 1 : (int)q.v[grow::WO_WHAT] == grow::WN_TUNNEL ? 2 : 0 }).first;
        }
        if (!it->second) continue;
        const grow::Verts v = grow::vertsOf(p.mesh);
        float hx = 0, hz = 0;
        for (u32 i = 0; i < v.n; i++) hx = tmax(hx, fabsf(v.p[i].p[0])), hz = tmax(hz, fabsf(v.p[i].p[2]));
        const Xf m = partXf(p);
        bores.push_back({ p.p, m.x, m.z, -hz * p.s.z, (it->second == 2 ? .19f : 1.0f) * hz * p.s.z, (it->second == 2 ? hx - 8.5f : hx) * p.s.x });
    }
    auto inHill = [&](float x, float z) { // 0 in the hill beside a tunnel
        float k = 1;
        for (const Bore& b : bores) {
            const vec3 q = V(x - b.c.x, 0, z - b.c.z);
            const float l = dot(q, b.z), w = fabsf(dot(q, b.x));
            if (l > b.z0 - .5f && l < b.z1 && w < ROAD_REACH + 20) k = tmin(k, 1 - smooth(b.w, b.w + .5f, w));
        }
        return k;
    };
    auto inBore = [&](float x, float z) {
        for (const Bore& b : bores) {
            const vec3 q = V(x - b.c.x, 0, z - b.c.z);
            const float l = dot(q, b.z);
            if (l > b.z0 && l < b.z1 + 3 && fabsf(dot(q, b.x)) < b.w + 1) return true;
        }
        return false;
    };
    bool dug = false;
    for (size_t ri = 0; ri < roads.size(); ri++) {
        const Road& rd = *roads[ri];
        if (isLine(rd.q)) continue; // those come last, see wires.h
        FlowP fp = flowOf(rd, L.endless ? (rd.tx - L.tx) * TILE : 0, L.endless ? (rd.tz - L.tz) * TILE : 0);
        Flow& f = *fp;
        if (f.s.size() < 2) continue;
        const float far_ = 90;
        if (wrap <= 0 && (f.x1 < -far_ || f.z1 < -far_ || f.x0 > TILE + far_ || f.z0 > TILE + far_)) continue;
        std::vector<Sam> g;
        const bool have = rd.g.size() == f.s.size();
        if (byHand && L.endless && have) g = rd.g;
        else
            measure(f, [&](float x, float z, float& y) {
                y = H(x, z);
                if (!have || !L.baked) return true;
                L.nearCut(x, z);
                return L.cut.has(x, z, 1); // a saved piece only knows the ground inside it
            }, o.flows, wrap, g, &f, &rd.g);
        settle(f, g, water);
        f.ground.swap(g);
        f.from = &rd;
        if (f.rank) f.rank = byHand ? 4 + (int)tmin(ri, (size_t)4) : (int)tmin(o.flows.size(), (size_t)3); // the same in every tile
        size_t me = o.flows.size();
        o.flows.push_back(fp);
        number.push_back((int)ri);
        // the ground
        std::vector<float> d(GW * GW, 0), sd(GW * GW, 1e9f);
        const float fw = 2 * GCELL;
        auto delta = [&](int x, int z, float h, float* s) {
            float X = x * GCELL, Z = z * GCELL, e = byHand || !L.endless ? 1e9f : tmin(tmin(X, TILE - X), tmin(Z, TILE - Z)), k = carve(f, X, Z, h, wrap, e, s) - h;
            if (k != 0 && !bores.empty()) k *= inHill(X, Z);
            if (k == 0) return 0.0f;
            float by = guard(o.flows, me, X, Z, wrap); // the neighbor may not know about those that were there first
            return k * (e < 24 ? lerpf(1, by, smooth(0, 24, tmax(e, 0.0f))) : by);
        };
        bool any = false;
        for (int z = 0; z < GW; z++) {
            if (wrap <= 0 && (z * GCELL < f.z0 - ROAD_REACH || z * GCELL > f.z1 + ROAD_REACH)) continue;
            for (int x = 0; x < GW; x++) {
                int k = z * GW + x;
                d[k] = delta(x, z, o.h[k] * up, &sd[k]);
                any = any || d[k] != 0;
            }
        }
        dug = dug || any;
        // normals first: they want the old heights beyond the border, which follow from the old slope there
        std::vector<u32> nn;
        if (any) {
            nn.resize(GW * GW);
            for (int z = 0; z < GW; z++)
                for (int x = 0; x < GW; x++) {
                    int k = z * GW + x;
                    const GroundV& v = o.gpu[k];
                    nn[k] = v.normal;
                    bool in = x && z && x < GN && z < GN;
                    if (in && d[k - 1] == 0 && d[k + 1] == 0 && d[k - GW] == 0 && d[k + GW] == 0) continue;
                    float nx = (int16_t)(v.normal & 65535) / 32767.0f, nz = (int16_t)(v.normal >> 16) / 32767.0f, ny = sqrtf(tmax(.0001f, 1 - nx * nx - nz * nz)), s = o.hang ? 1.0f : -1.0f;
                    float sx = nx / ny * s, sz = nz / ny * s; // the slope, as heights in the world
                    auto D = [&](int dx, int dz) {
                        int ax = x + dx, az = z + dz;
                        if (ax >= 0 && az >= 0 && ax < GW && az < GW) return d[az * GW + ax];
                        float back = o.h[(z - dz) * GW + x - dx], out = back + (dx ? sx * dx : sz * dz) * fw;
                        return delta(ax, az, out * up, 0);
                    };
                    float ax = (D(1, 0) - D(-1, 0)) * up / fw, az = (D(0, 1) - D(0, -1)) * up / fw;
                    if (ax == 0 && az == 0) continue;
                    vec3 n = norm(V(nx / ny + s * ax, 1, nz / ny + s * az));
                    nn[k] = packSn(n.x, n.z);
                }
        }
        int of = (int)(f.q.v[RD_OF] + .5f);
        vec3 soil = of == OF_DIRT || of == OF_GRAVEL ? mix(f.q.c[0], f.q.c[1], .5f) : of == OF_RAILS ? f.q.c[0] * .85f : V(.42f, .38f, .28f);
        float strong = of <= OF_GRAVEL || of == OF_RAILS ? .75f : of == OF_STEPS || of == OF_PLANKS ? .15f : .45f;
        for (int k = 0; k < GW * GW; k++) {
            if (any) {
                o.h[k] += d[k] * up;
                o.gpu[k].h = o.h[k];
                o.gpu[k].normal = nn[k];
            }
            if (sd[k] > f.all + 3) continue;
            float w = strong * (1 - smooth(f.half + .2f, f.all + 2.6f, sd[k]));
            if (w > .01f) o.gpu[k].color = coat(o.gpu[k].color, packCol(soil, w));
            o.road[k] = tmin(o.road[k], tmax(0.0f, sd[k] - f.half + 3.4f));
        }
    }
    if (o.flows.size() == old) {
        layWires(o, roads, byHand, L, old);
        return;
    }
    if (dug) {
        o.lo = 1e9f;
        o.hi = -1e9f;
        for (float h : o.h) o.lo = tmin(o.lo, h), o.hi = tmax(o.hi, h);
    }

    // what goes beside it: trees and houses are things of their own
    struct Stand {
        float x, z, r;
        vec3 at;
        float yaw;
        AssetP a;
        float seed;
    };
    std::vector<Stand> stands;
    auto inTile = [&](float& x, float& z) {
        if (wrap > 0) x -= wrap * floorf(x / wrap), z -= wrap * floorf(z / wrap);
        return x >= 0 && z >= 0 && x < TILE && z < TILE;
    };
    for (size_t i = old; i < o.flows.size(); i++) {
        const Flow& f = *o.flows[i];
        int by = (int)(f.q.v[RD_BESIDE] + .5f);
        if (by != BY_TREES && by != BY_HOUSES) continue;
        static const char* const HOUSE_KIND[] = { "cottage", "timbered house", "cottage", "crooked house", "cottage", "timbered house" };
        float s, off;
        for (int n = 0; besideAt(f, n, s, off); n++) {
            float room = by == BY_TREES ? 1.6f : 5.2f;
            u32 r = hash2(n, (int)i * 0 + 77, f.q.seed) | 1;
            if (rnd01(r) < f.q.v[RD_WORN] * .4f) continue;
            s += (rnd01(r) - .5f) * f.q.v[RD_EVERY] * (by == BY_TREES ? .08f : .25f);
            off *= by == BY_TREES ? 1 : 1 + .12f * rnd01(r);
            u32 pick = rnd32(r);
            auto p = f.at(clampf(s, 0, f.len));
            if (p.on > .5f) continue;
            float x = p.x - p.dz * off, z = p.z + p.dx * off, wx = x, wz = z;
            if (!inTile(wx, wz)) continue;
            bool ok = !goneAt(wx, wz) && !inBore(wx, wz);
            for (const FlowP& q : o.flows) ok = ok && !onRoad(*q, x, z, room - .3f, wrap);
            for (const Stand& q : stands) ok = ok && (q.x - wx) * (q.x - wx) + (q.z - wz) * (q.z - wz) > (q.r + room) * (q.r + room);
            float lo = 1e9f, hi = -1e9f;
            for (int c = 0; c < 5; c++) {
                float h = H(x + (c == 1 ? 3 : c == 2 ? -3 : 0), z + (c == 3 ? 3 : c == 4 ? -3 : 0));
                lo = tmin(lo, h);
                hi = tmax(hi, h);
            }
            if (!ok || (water > -1e8f && lo < water + .3f) || (by == BY_HOUSES && hi - lo > 2.4f)) continue;
            vec3 away = V(-p.dz, 0, p.dx) * ((off > 0 ? 1.0f : -1.0f) * up);
            Stand q = { wx, wz, room, V(wx, up * (by == BY_HOUSES ? lerpf(lo, hi, .3f) : lo - .1f), wz), by == BY_HOUSES ? yawOf(away) : rnd01(r) * 6.28f, assetFor(std::string("grown:") + (by == BY_TREES ? "poplar" : HOUSE_KIND[pick % 6]), 0, (int)(pick >> 8) % 4), (float)(pick % 997) };
            if (q.a) stands.push_back(q);
        }
    }

    // clear the way, and take the rest along with the ground
    auto lift = [&](float x, float z) {
        TileData* t = &o;
        float gx = clampf(x / GCELL, 0, GN - .001f), gz = clampf(z / GCELL, 0, GN - .001f);
        int i = (int)gx, j = (int)gz;
        float fx = gx - i, fz = gz - j;
        auto q = [&](int a, int b) { return t->h[b * GW + a] - h0[b * GW + a]; };
        return fx + fz <= 1 ? q(i, j) + (q(i + 1, j) - q(i, j)) * fx + (q(i, j + 1) - q(i, j)) * fz : q(i + 1, j + 1) + (q(i, j + 1) - q(i + 1, j + 1)) * (1 - fx) + (q(i + 1, j) - q(i + 1, j + 1)) * (1 - fz);
    };
    std::vector<vec3> cleared;
    size_t n = 0, np = o.parts.size();
    float lx = -1, lz = -1;
    bool out = false;
    o.owner.resize(np, -1);
    bool layers = false, high = false;
    for (const Part& p : o.parts) layers = layers || p.ar < 0;
    for (size_t i = 0; i < np; i++) {
        Part& p = o.parts[i];
        if (o.owner[i] >= -1 && p.ar >= 0) { // not a piece of a road that is there already, nor of a layer over it
            if (p.ax != lx || p.az != lz) {
                lx = p.ax;
                lz = p.az;
                high = layers && lx >= 0 && lz >= 0 && lx <= TILE && lz <= TILE && fabsf(p.p.y - (o.ground(lx, lz) - lift(lx, lz))) > 4; // it stands on such a layer
                float r = p.ar * (bulky(p) ? .72f : .16f);
                const std::string& nm = lib().m[p.mesh].name;
                if (!nm.compare(0, 9, "grow:mach") || !nm.compare(0, 9, "grow:vehi")) r = tmin(p.ar * .6f, 4.5f); // a crane may reach over a road, but not stand on it
                out = false;
                grow::Made made;
                const bool turf = grow::parse(nm, made) && made.kind == grow::K_MARVEL && (int)made.v[grow::MV_WHAT] == grow::MV_TURF; // a meadow grows up to the edge and a little over it
                for (size_t k = old; k < o.flows.size() && !out; k++) {
                    const Flow& f = *o.flows[k];
                    const float to = turf ? f.q.v[grow::RD_WIDE] * .5f + p.ar * .55f : f.all + r;
                    if (!flowNear(f, lx, lz, to, wrap)) continue;
                    float s = 0, of = 0;
                    out = f.nearest(lx, lz, wrap, to, s, of) < to;
                }
                for (const Stand& q : stands) {
                    float k = q.r + r;
                    out = out || (q.x - lx) * (q.x - lx) + (q.z - lz) * (q.z - lz) < k * k;
                }
                out = out && !high && !overRoad(p);
                if (out) cleared.push_back(V(lx, p.ar, lz));
            }
            if (out) continue;
            if (dug && !high) p.p.y += lift(p.ax, p.az);
        }
        o.owner[n] = o.owner[i];
        o.parts[n++] = p;
    }
    o.parts.resize(n);
    o.owner.resize(n);
    for (int k = 0; k < 2; k++) {
        std::vector<vec3>&v = k ? o.beacons : o.lamps, keep;
        for (vec3 l : v) {
            bool gone = false;
            for (vec3 c : cleared) gone = gone || (l.x - c.x) * (l.x - c.x) + (l.z - c.z) * (l.z - c.z) < c.y * c.y;
            if (gone) continue;
            if (dug) l.y += lift(l.x, l.z);
            keep.push_back(l);
        }
        v.swap(keep);
    }
    for (const Stand& q : stands) {
        stamp(*q.a, standAt(q.at, q.yaw, o.hang), 1, V(1, 1, 1), q.seed, o);
        if (q.r > 3) o.nBuild++;
        else o.nTree++;
    }
    for (size_t i = old; i < o.flows.size(); i++) { // and who is on it
        const Flow& f = *o.flows[i];
        std::vector<grow::Ride> rides = grow::ridesOn(f);
        if (rides.empty()) continue;
        Mold none;
        Bed bed(f, none, false);
        bed.up = up;
        for (const grow::Ride& q : rides) {
            vec3 at, to, over;
            grow::rideAt(bed, q, at, to, over);
            float wx = at.x, wz = at.z;
            if (!inTile(wx, wz) || goneAt(wx, wz) || !L.cut.has(wx, wz, 0)) continue;
            bool ok = true; // not in the middle of a crossing
            for (int k = -1; k <= 1 && ok; k++)
                for (size_t j = 0; j < o.flows.size() && ok; j++) {
                    vec3 e = at + to * (k * q.len * .45f);
                    ok = j == i || !onDeck(*o.flows[j], e.x, e.z, e.y * up, 1.3f, wrap);
                }
            AssetP a = ok ? assetFor(std::string("grown:") + q.what, 0, q.which) : AssetP();
            if (!a) continue;
            Xf m;
            m.t = V(wx, at.y, wz);
            m.y = over;
            m.z = -to;
            m.x = cross(m.y, m.z);
            stamp(*a, m, 1, V(1, 1, 1), 1, o);
            o.nRide++;
        }
    }
    o.owner.resize(o.parts.size(), -1);

    // and the roads themselves
    std::vector<u64> flowKey;
    for (const FlowP& f : o.flows) {
        Digest d;
        d.eat(&f->q, sizeof f->q);
        d.eat(f->s.data(), f->s.size() * sizeof f->s[0]);
        flowKey.push_back(d.k);
    }
    for (size_t i = old; i < o.flows.size(); i++) {
        const Flow& f = *o.flows[i];
        o.nRoad++;
        int nc = tmax(1, (int)ceilf(f.len / (L.bent ? 6.0f : 14.0f)));
        for (int c = 0; c < nc; c++) {
            float a = f.len * c / nc, b = f.len * (c + 1) / nc;
            auto mid = f.at((a + b) * .5f);
            float px = mid.x, pz = mid.z;
            bool own = inTile(px, pz);
            float reach = (b - a) * .5f + f.all + 1.5f;
            std::vector<vec3> walls;
            if (L.cut.on) {
                px = mid.x;
                pz = mid.z;
                own = L.reaches(px, pz, reach, walls);
            }
            if (!own) continue;
            Digest key;
            float shift[2] = { px - mid.x, pz - mid.z };
            key.eat(&f.q, sizeof f.q);
            float bits[] = { a, b, f.len, up, (float)f.rank, (float)f.closed, (float)f.borderA, (float)f.borderB, (float)L.bent };
            for (float v : bits) key.num(v);
            for (const auto& s : f.spans)
                if (s.second > a - 20 && s.first < b + 20) key.num(s.first), key.num(s.second);
            for (int k = tmax(0, (int)((a - 22) / f.step)); k < (int)f.s.size() && k * f.step < b + 22; k++) {
                const auto& s = f.s[k];
                float v[8] = { s.x - mid.x, s.z - mid.z, s.y - mid.y, s.tilt, s.dx, s.dz, s.on, s.g - mid.y };
                key.eat(v, sizeof v);
            }
            for (float z = floorf((pz - reach - 4) / GCELL); z * GCELL < pz + reach + 4; z++)
                for (float x = floorf((px - reach - 4) / GCELL); x * GCELL < px + reach + 4; x++) key.num(H(x * GCELL, z * GCELL) - mid.y);
            std::vector<int> close;
            for (size_t j = 0; j < o.flows.size(); j++)
                if (j != i && o.flows[j]->s.size() > 1 && flowNear(*o.flows[j], mid.x, mid.z, reach + o.flows[j]->all + 3, wrap)) {
                    float s = 0, of = 0;
                    if (o.flows[j]->nearest(mid.x, mid.z, wrap, reach + o.flows[j]->all + 4, s, of) < reach + o.flows[j]->all + 3) close.push_back((int)j), key.eat(&flowKey[j], 8), key.num(mid.x);
                }
            for (vec3 w : walls) key.num(w.x), key.num(w.y), key.num(w.z);
            float half = L.endless ? 0 : 1;
            for (const Bore& w : bores) // the same piece of road looks different in a tunnel
                if (fabsf(w.c.x - px) + fabsf(w.c.z - pz) < 400) key.num(w.c.x - px), key.num(w.c.z - pz), key.num(w.z0), key.num(w.z1), key.num(w.w), key.num(w.z.x), key.num(w.z.z);
            auto dress_ = [&](Bed& bed) {
                bed.up = up;
                if (!bores.empty()) bed.bored = [&](float x, float z) { return inBore(x + shift[0], z + shift[1]); };
                bed.a = a;
                bed.b = b;
                bed.org = V(mid.x, up * mid.y, mid.z);
                bed.ground = [&](float x, float z) -> float {
                    float X = x + shift[0], Z = z + shift[1];
                    if (half < .5f && (X < 0 || Z < 0 || X > TILE || Z > TILE)) { // over there it lies as this side knows it
                        float s = 0, of = 0;
                        if (f.nearest(x, z, 0, f.all + 6, s, of) >= f.all + 6) return -1e6f;
                        auto k = f.at(s);
                        return k.on > .5f ? k.g : k.y + k.tilt * clampf(of, -f.all, f.all);
                    }
                    return H(x, z);
                };
                if (!close.empty())
                    bed.other = [&](float x, float z, float spare, float y) {
                        for (int j : close)
                            if (onDeck(*o.flows[j], x, z, y, spare, wrap)) return j < (int)i ? 1 : 2;
                        return 0;
                    };
            };
            auto h = looseMesh(key.k, [&](Mold& m, bool fine) {
                Bed bed(f, m, fine);
                dress_(bed);
                bed.build();
                clipMold(m, walls);
            });
            if (h) {
                o.hold.push_back(h);
                Part p;
                memset((void*)&p, 0, sizeof p);
                p.mesh = (u16)*h;
                p.mat = MAT_MODEL;
                p.p = V(px, up * mid.y, pz);
                p.s = p.tint = V(1, 1, 1);
                p.bound = lib().m[*h].reach;
                p.seed = 1;
                p.ax = px;
                p.az = pz;
                if (L.cut.on) // a piece that only just reaches in still counts as inside
                    for (int k = 0; k < 40 && !L.cut.has(p.ax, p.az, 0); k++) p.ax = lerpf(p.ax, L.cut.x, .1f), p.az = lerpf(p.az, L.cut.z, .1f);
                o.parts.push_back(p);
                o.owner.push_back(byHand ? -2 - number[i - old] : -2 - 100000);
            }
            if ((int)(f.q.v[RD_BESIDE] + .5f) == BY_LAMPS) {
                Mold none;
                Bed bed(f, none, false);
                dress_(bed);
                float s, off;
                for (int k = 0; besideAt(f, k, s, off); k++) {
                    if (s < a || s >= b || bed.crossed(s, off, .5f) || f.at(s).on > .5f || bed.walled(s, off)) continue;
                    vec3 l = bed.lampSpot(s, off);
                    l.x += shift[0];
                    l.z += shift[1];
                    if (!L.cut.on || L.cut.has(l.x, l.z, 0)) o.lamps.push_back(l);
                }
            }
        }
    }
    layWires(o, roads, byHand, L, old);
}

// ---- finding a way
// From a to b over the ground h knows, round what is steep or wet, along roads that are there already. The dots in between, without the ends.
static bool findWay(vec3 a, vec3 b, float climb, float water, const std::function<bool(float, float, float&)>& h, const std::function<bool(float, float)>& road, std::vector<vec3>& out) {
    out.clear();
    a.y = b.y = 0;
    float dist = len(b - a), pad = 40 + dist * .35f, cell = clampf(dist / 70, 3, 10);
    float x0 = tmin(a.x, b.x) - pad, z0 = tmin(a.z, b.z) - pad;
    int nx = tmin(400, (int)((tmax(a.x, b.x) + pad - x0) / cell) + 1), nz = tmin(400, (int)((tmax(a.z, b.z) + pad - z0) / cell) + 1), N = nx * nz;
    std::vector<float> y(N), cost(N, 1e30f);
    std::vector<char> known(N, 0), easy(N, 0);
    std::vector<int> from(N, -1);
    for (int j = 0; j < nz; j++)
        for (int i = 0; i < nx; i++) {
            float X = x0 + i * cell, Z = z0 + j * cell;
            int k = j * nx + i;
            known[k] = h(X, Z, y[k]);
            easy[k] = known[k] && road && road(X, Z);
        }
    auto node = [&](vec3 p) { return tmax(0, tmin(nz - 1, (int)((p.z - z0) / cell + .5f))) * nx + tmax(0, tmin(nx - 1, (int)((p.x - x0) / cell + .5f))); };
    int A = node(a), B = node(b);
    if (!known[A] || !known[B]) return false;
    static const int DX[16] = { 1, -1, 0, 0, 1, 1, -1, -1, 2, 2, -2, -2, 1, 1, -1, -1 }, DZ[16] = { 0, 0, 1, -1, 1, -1, 1, -1, 1, -1, 1, -1, 2, -2, 2, -2 };
    typedef std::pair<float, int> Q;
    std::priority_queue<Q, std::vector<Q>, std::greater<Q>> open;
    auto rest = [&](int k) {
        float dx = (float)(k % nx - B % nx), dz = (float)(k / nx - B / nx);
        return sqrtf(dx * dx + dz * dz) * cell * (road ? .35f : 1);
    };
    cost[A] = 0;
    open.push(Q(rest(A), A));
    while (!open.empty()) {
        Q q = open.top();
        open.pop();
        int k = q.second, i = k % nx, j = k / nx;
        if (k == B) break;
        if (q.first > cost[k] + rest(k) + .01f) continue;
        for (int e = 0; e < 16; e++) {
            int u = i + DX[e], v = j + DZ[e], p = v * nx + u;
            if (u < 0 || v < 0 || u >= nx || v >= nz || !known[p]) continue;
            float d = sqrtf((float)(DX[e] * DX[e] + DZ[e] * DZ[e])) * cell, sl = fabsf(y[p] - y[k]) / d / climb, c = d * (1 + tmin(3 * sl * sl, 30.0f));
            if (water > -1e8f && y[p] < water + .4f) c += d * 6;
            if (easy[p] && easy[k]) c = d * .35f;
            if (cost[k] + c < cost[p] - 1e-4f) {
                cost[p] = cost[k] + c;
                from[p] = k;
                open.push(Q(cost[p] + rest(p), p));
            }
        }
    }
    if (from[B] < 0) return false;
    std::vector<vec3> p;
    for (int k = B; k >= 0; k = from[k]) p.push_back(V(x0 + k % nx * cell, 1, z0 + k / nx * cell));
    std::reverse(p.begin(), p.end());
    p.front() = V(a.x, 1, a.z);
    p.back() = V(b.x, 1, b.z);
    for (int it = 0; it < 3; it++) { // the steps of the net are not in it any more
        std::vector<vec3> q = p;
        for (size_t i = 1; i + 1 < p.size(); i++) q[i] = p[i] * .5f + (p[i - 1] + p[i + 1]) * .25f;
        p = q;
    }
    std::function<void(size_t, size_t)> pick = [&](size_t i, size_t j) { // only the dots it needs to keep its shape
        float best = 0, L = tmax(len(p[j] - p[i]), .01f);
        size_t at = 0;
        vec3 d = (p[j] - p[i]) * (1 / L);
        for (size_t k = i + 1; k < j; k++) {
            vec3 r = p[k] - p[i];
            float o = fabsf(r.x * d.z - r.z * d.x);
            if (o >= best) best = o, at = k;
        }
        if (j - i < 2 || (best < cell * .55f && L < 90)) return;
        if (best < cell * .55f) at = (i + j) / 2;
        pick(i, at);
        out.push_back(p[at]);
        pick(at, j);
    };
    pick(0, p.size() - 1);
    std::vector<vec3> far_;
    for (vec3 q : out) // none right next to another
        if (len(V(q.x - a.x, 0, q.z - a.z)) > cell && len(V(q.x - b.x, 0, q.z - b.z)) > cell && (far_.empty() || len(q - far_.back()) > cell)) far_.push_back(q);
    out = far_;
    return true;
}

// ---- in a file
static std::string roadText(const Road& r, const char* key) {
    std::string o = std::string(key) + "=" + grow::nameOf(r.q) + "\n";
    char b[200];
    snprintf(b, sizeof b, "roadon=%d %d %d %d\n", r.tx, r.tz, (int)r.borderA, (int)r.borderB);
    o += b;
    for (vec3 d : r.dots) {
        snprintf(b, sizeof b, "dot=%.9g %.9g %d\n", d.x, d.z, (int)(d.y > .5f));
        o += b;
    }
    for (const Sam& s : r.g) {
        snprintf(b, sizeof b, "step=%.9g %.9g %.9g %d\n", s.l, s.m, s.r, (int)(s.pin + .5f));
        o += b;
    }
    return o;
}
static int roadLine(Road& r, const std::string& k, const std::string& v) { // 1 yes, 0 not one of its lines, -1 broken
    if (k == "roadon") {
        int a, b;
        if (sscanf(v.c_str(), "%d %d %d %d", &r.tx, &r.tz, &a, &b) != 4) return -1;
        r.borderA = a != 0;
        r.borderB = b != 0;
        return 1;
    }
    if (k == "dot") {
        vec3 d;
        int found;
        if (sscanf(v.c_str(), "%f %f %d", &d.x, &d.z, &found) != 3 || !(fabsf(d.x) < 1e5f) || !(fabsf(d.z) < 1e5f)) return -1;
        d.y = (float)(found != 0);
        r.dots.push_back(d);
        return 1;
    }
    if (k == "step") {
        Sam s;
        int p;
        if (sscanf(v.c_str(), "%f %f %f %d", &s.l, &s.m, &s.r, &p) != 4 || !(fabsf(s.l) < 1e5f) || !(fabsf(s.m) < 1e5f) || !(fabsf(s.r) < 1e5f)) return -1;
        s.pin = (float)tmax(0, tmin(2, p));
        r.g.push_back(s);
        return 1;
    }
    return 0;
}

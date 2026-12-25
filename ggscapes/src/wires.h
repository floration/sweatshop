// wires.h - power and phone lines over a land. Included at the end of layRoads' part of roads.h.
// A line is a Road whose style is of the "line" kind. It leaves the ground as it is: its poles are stood on it when all roads are done, its
// wires hang from pole to pole, and the trees below them are cut. Roads can have a row of telephone poles beside them as well.
#pragma once

struct Run { // poles in a row
    grow::Made q;
    std::vector<grow::Post> p;
    int owner;
    bool closed;
};
static void layWires(TileData& o, const std::vector<RoadP>& roads, bool byHand, const Laying& L, size_t oldFlows) {
    using namespace grow;
    const float up = o.hang ? -1.0f : 1.0f, wrap = L.wrap(), water = o.water > -1e8f && !o.hang ? o.water : NO_WATER;
    const bool blind = byHand && L.endless; // then no tile sees all of it, and none may do anything the others do not know about
    std::vector<Run> runs;
    auto wrapped = [&](float d) { return wrap > 0 ? d - wrap * floorf(d / wrap + .5f) : d; };
    auto H = [&](float x, float z) {
        if (wrap > 0) x -= wrap * floorf(x / wrap), z -= wrap * floorf(z / wrap);
        return o.ground(x, z) * up;
    };
    auto inTile = [&](float& x, float& z) {
        if (wrap > 0) x -= wrap * floorf(x / wrap), z -= wrap * floorf(z / wrap);
        return x >= 0 && z >= 0 && x < TILE && z < TILE;
    };
    auto square = [&](Post& p) { // on the border of a tile: both sides have to see the very same pole
        bool ew = tmin(fabsf(p.p.x), fabsf(p.p.x - TILE)) < tmin(fabsf(p.p.z), fabsf(p.p.z - TILE));
        p.dx = ew ? 1.0f : 0.0f;
        p.dz = ew ? 0.0f : 1.0f;
        p.id = 0;
        p.keep = true;
    };
    std::vector<vec3> built; // x, z and how far a building reaches
    for (const Part& p : o.parts)
        if (bulky(p) && (built.empty() || built.back().x != p.ax || built.back().z != p.az)) built.push_back(V(p.ax, p.ar * .72f, p.az));
    auto taken = [&](float x, float z, float r) {
        for (const FlowP& f : o.flows)
            if (onRoad(*f, x, z, r + f->all - f->half, wrap)) return true;
        for (vec3 b : built) {
            float dx = wrapped(b.x - x), dz = wrapped(b.z - z);
            if (dx * dx + dz * dz < (b.y + r) * (b.y + r)) return true;
        }
        return false;
    };

    // ---- lines of their own
    for (size_t ri = 0; ri < roads.size(); ri++) {
        const Road& rd = *roads[ri];
        if (!isLine(rd.q)) continue;
        FlowP fp = flowOf(rd, L.endless ? (rd.tx - L.tx) * TILE : 0, L.endless ? (rd.tz - L.tz) * TILE : 0);
        Flow& f = *fp;
        if (f.s.size() < 2 || f.posts.size() < 2) continue;
        const float far_ = 150;
        if (wrap <= 0 && (f.x1 < -far_ || f.z1 < -far_ || f.x0 > TILE + far_ || f.z0 > TILE + far_)) continue;
        const bool have = rd.g.size() == f.s.size();
        std::vector<Sam> g;
        if (blind && have) g = rd.g;
        else
            measure(f, [&](float x, float z, float& y) {
                y = H(x, z);
                if (!have || !L.baked) return true;
                L.nearCut(x, z);
                return L.cut.has(x, z, 1);
            }, std::vector<FlowP>(), wrap, g, &f, &rd.g);
        for (size_t i = 0; i < f.s.size(); i++) f.s[i].y = f.s[i].g = g[i].m;
        const float foot = rd.q.v[LN_W] * .5f + .8f, every = lineEvery(rd.q);
        std::vector<Post> p = f.posts;
        for (size_t i = 0; i < p.size(); i++) {
            p[i].id = hash2((int)i + 1, (int)ri, 991) | 1;
            if (blind || p[i].keep || !taken(p[i].p.x, p[i].p.z, foot)) continue;
            for (int k = 2; k < 14; k++) { // a little to one side or the other along the line
                float d = (k / 2) * 2.0f * (k & 1 ? -1 : 1), s = p[i].s + d;
                if (fabsf(d) > every * .4f || taken(p[i].p.x + p[i].dx * d, p[i].p.z + p[i].dz * d, foot)) continue;
                p[i].p.x += p[i].dx * d;
                p[i].p.z += p[i].dz * d;
                p[i].s = s;
                break;
            }
        }
        for (Post& k : p) k.p.y = f.at(k.s).y;
        if (!blind) // none in the water or on a road, if the wires reach over it without
            for (size_t i = 1; i + 1 < p.size();) {
                if (!p[i].keep && ((water > -1e8f && p[i].p.y < water + .3f) || taken(p[i].p.x, p[i].p.z, foot)) && p[i + 1].s - p[i - 1].s < every * 2.6f) p.erase(p.begin() + i);
                else i++;
            }
        for (Post& k : p) k.p.y *= up;
        if (rd.borderA) square(p.front());
        if (rd.borderB) square(p.back());
        for (Post& k : p) // where two lines meet they share the pole
            for (const Run& r : runs) {
                if (memcmp(r.q.v, rd.q.v, sizeof r.q.v)) continue;
                for (const Post& a : r.p) {
                    float dx = wrapped(a.p.x - k.p.x), dz = wrapped(a.p.z - k.p.z);
                    if (!k.own || dx * dx + dz * dz > .64f) continue;
                    k.dx = a.dx;
                    k.dz = a.dz;
                    k.id = a.id;
                    k.p = V(k.p.x + dx, a.p.y, k.p.z + dz);
                    k.own = false;
                }
            }
        f.ground.swap(g);
        f.from = &rd;
        f.posts = p;
        o.wires.push_back(fp);
        Run r = { rd.q, p, byHand ? -2 - (int)ri : -2 - 100000, false };
        runs.push_back(r);
    }
    // ---- beside the roads
    for (size_t i = oldFlows; i < o.flows.size(); i++) {
        const Flow& f = *o.flows[i];
        if ((int)(f.q.v[RD_BESIDE] + .5f) != BY_WIRES || f.len < 8) continue;
        Run r = { roadPoles(), std::vector<Post>(), -2 - 100000, f.closed };
        for (size_t k = 0; byHand && k < roads.size(); k++)
            if (roads[k].get() == f.from) r.owner = -2 - (int)k;
        const float every = tmax(8.0f, f.q.v[RD_EVERY]), off = f.all + 1.2f;
        r.q.v[LN_EVERY] = every;
        const int n = tmax(1, (int)(f.len / every + .5f));
        auto sideAt = [&](const Flow::S& k) { return (fabsf(k.dx) > fabsf(k.dz) ? k.dx : -k.dz) > 0 ? 1.0f : -1.0f; }; // so that it is the same one in the next tile
        const float sa = f.borderA ? sideAt(f.s.front()) : f.borderB ? sideAt(f.s.back()) : 1, sb = f.borderB ? sideAt(f.s.back()) : sa;
        for (int k = 0; k <= n; k++) {
            float s = f.len * k / n, side = k * 2 <= n ? sa : sb;
            const bool edge = (k == 0 && f.borderA) || (k == n && f.borderB);
            Flow::S a = f.at(s);
            if (f.closed && k == n) a = f.at(0);
            Post p = { V(a.x - a.dz * off * side, up * (a.y + a.tilt * f.all * side), a.z + a.dx * off * side), a.dx, a.dz, hash2(k % (f.closed ? n : n + 1) + 1, (int)i * 0 + 5, f.q.seed) | 1, !(f.closed && k == n), false, s };
            bool ok = a.on < .5f;
            for (size_t j = blind ? oldFlows : 0; j < o.flows.size() && ok; j++) ok = j == i || !onRoad(*o.flows[j], p.p.x, p.p.z, .6f, wrap);
            if (!edge && !ok) continue;
            if (edge) square(p);
            r.p.push_back(p);
        }
        if (r.p.size() > 1) runs.push_back(r);
    }
    if (runs.empty()) return;

    // ---- what is in the way
    struct Span {
        float x, z, ex, ez, l, r, tall;
    };
    std::vector<Span> spans;
    for (const Run& r : runs)
        for (size_t i = 0; i + 1 < r.p.size(); i++) {
            vec3 a = r.p[i].p, b = r.p[i + 1].p;
            Span s = { (a.x + b.x) * .5f, (a.z + b.z) * .5f, b.x - a.x, b.z - a.z, 0, r.q.v[LN_CLEAR] + (r.q.v[LN_ARMS] > .5f ? r.q.v[LN_ARM] : 0), r.q.v[LN_H] };
            s.l = tmax(.01f, sqrtf(s.ex * s.ex + s.ez * s.ez));
            s.ex /= s.l;
            s.ez /= s.l;
            spans.push_back(s);
        }
    std::vector<vec3> cleared;
    size_t n = 0, np = o.parts.size();
    float lx = -1, lz = -1;
    bool out = false;
    o.owner.resize(np, -1);
    for (size_t i = 0; i < np; i++) {
        const Part p = o.parts[i];
        if (o.owner[i] >= -1 && p.ar >= 0) {
            if (p.ax != lx || p.az != lz) {
                lx = p.ax;
                lz = p.az;
                out = false;
                const bool house = bulky(p);
                bool drives = false; // wires go over the road, and so over whoever is on it
                if (!lib().m[p.mesh].name.compare(0, 9, "grow:vehi"))
                    for (const FlowP& f : o.flows) drives = drives || onRoad(*f, lx, lz, 0, wrap);
                for (size_t k = 0; k < spans.size() && !out && !drives && p.ar > (house ? 0 : 1.2f); k++) {
                    const Span& s = spans[k];
                    float dx = wrapped(lx - s.x), dz = wrapped(lz - s.z), reach = house ? p.ar * (s.tall < 16 ? .5f : 0) : s.r + p.ar * .35f;
                    float al = fabsf(dx * s.ex + dz * s.ez), ac = fabsf(dx * s.ez - dz * s.ex);
                    out = ac < reach && al < s.l * .5f + reach;
                }
                for (size_t k = 0; k < runs.size() && !out && !drives; k++)
                    for (const Post& a : runs[k].p) {
                        float dx = wrapped(lx - a.p.x), dz = wrapped(lz - a.p.z), reach = runs[k].q.v[LN_W] * .6f + p.ar * (house ? .72f : .16f);
                        out = out || dx * dx + dz * dz < reach * reach;
                    }
                out = out && !overRoad(p);
                if (out) cleared.push_back(V(lx, p.ar, lz));
            }
            if (out) continue;
        }
        o.owner[n] = o.owner[i];
        o.parts[n++] = p;
    }
    o.parts.resize(n);
    o.owner.resize(n);
    for (int k = 0; k < 2 && !cleared.empty(); k++) {
        std::vector<vec3>&v = k ? o.beacons : o.lamps, keep;
        for (vec3 l : v) {
            bool gone = false;
            for (vec3 c : cleared) gone = gone || (l.x - c.x) * (l.x - c.x) + (l.z - c.z) * (l.z - c.z) < c.y * c.y;
            if (!gone) keep.push_back(l);
        }
        v.swap(keep);
    }

    // ---- and up it goes
    auto put = [&](vec3 mid, float reach, Digest key, int owner, const std::function<void(Mold&, bool)>& make) {
        float px = mid.x, pz = mid.z;
        bool own = inTile(px, pz);
        std::vector<vec3> walls;
        if (L.cut.on) own = L.reaches(px = mid.x, pz = mid.z, reach, walls);
        if (!own) return;
        for (vec3 w : walls) key.num(w.x), key.num(w.y), key.num(w.z);
        auto h = looseMesh(key.k, [&](Mold& m, bool fine) {
            make(m, fine);
            clipMold(m, walls);
        });
        if (!h) return;
        o.hold.push_back(h);
        Part p;
        memset((void*)&p, 0, sizeof p);
        p.mesh = (u16)*h;
        p.mat = MAT_MODEL;
        p.p = V(px, mid.y, pz);
        p.s = p.tint = V(1, 1, 1);
        p.bound = lib().m[*h].reach;
        p.seed = 1;
        p.ax = px;
        p.az = pz;
        if (L.cut.on)
            for (int k = 0; k < 60 && !L.cut.has(p.ax, p.az, 0); k++) p.ax = lerpf(p.ax, L.cut.x, .1f), p.az = lerpf(p.az, L.cut.z, .1f);
        o.parts.push_back(p);
        o.owner.push_back(owner);
    };
    for (const Run& r : runs) {
        const float* v = r.q.v;
        const bool alike = v[LN_CROOK] < .01f && v[LN_CAN] < .01f, wide = v[LN_ARMS] > .5f;
        Digest base;
        base.eat(&r.q, sizeof r.q);
        base.num(up);
        for (size_t i = 0; i < r.p.size(); i++) {
            Post a = r.p[i];
            if (a.own) {
                if (alike) a.id = 0; // then many can be one model
                Digest key = base;
                key.eat(&a.id, 4);
                key.num(a.dx);
                key.num(a.dz);
                put(a.p, tmax(v[LN_W], wide ? v[LN_ARM] * 1.3f + 1 : 1.5f) + v[LN_CROOK] * .08f * v[LN_H], key, r.owner, [&](Mold& m, bool fine) { pole(r.q, m, fine, a, a.p, up); });
            }
            if (i + 1 >= r.p.size()) continue;
            a = r.p[i];
            const Post b = r.p[i + 1];
            const float l = len(V(b.p.x - a.p.x, 0, b.p.z - a.p.z));
            const int parts = L.bent ? tmax(1, (int)ceilf(l / 12)) : 1; // where the land is bent, short pieces follow it better
            for (int k = 0; k < parts; k++) {
                float t0 = k / (float)parts, t1 = (k + 1) / (float)parts;
                vec3 mid = mix(a.p, b.p, (t0 + t1) * .5f);
                Digest key = base;
                float bits[] = { a.p.x - mid.x, a.p.y - mid.y, a.p.z - mid.z, a.dx, a.dz, b.p.x - mid.x, b.p.y - mid.y, b.p.z - mid.z, b.dx, b.dz, t0, t1 };
                for (float w : bits) key.num(w);
                key.eat(&a.id, 4);
                key.eat(&b.id, 4);
                put(mid, l * .5f / parts + (wide ? v[LN_ARM] * 1.3f : 0) + 2, key, r.owner, [&](Mold& m, bool fine) { strings(r.q, m, fine, a, b, mid, up, t0, t1); });
            }
        }
    }
}

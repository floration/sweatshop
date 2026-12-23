// edits.h - what was done to a land by hand: ground pushed up or down, color brushed on, things taken away, things put down and roads
// drawn. It is kept apart from what the generator makes and laid over it afterwards, so the generator can still be changed underneath.
#pragma once
#include "roads.h"

struct Placed {
    AssetP a;
    float x, up, z, yaw, size; // on its tile; up: meters off the ground
    vec3 tint;
};
struct Gone { // whatever stood here is no longer there
    float x, z;
};
struct TileEdit {
    std::vector<float> dh; // GN x GN corners: the far edges belong to the next tile
    std::vector<u32> paint;
    std::vector<Placed> put;
    std::vector<Gone> gone;
    bool empty() const { return dh.empty() && paint.empty() && put.empty() && gone.empty(); }
};
typedef std::shared_ptr<const TileEdit> TileEditP;
struct Edits {
    std::map<std::pair<int, int>, TileEditP> t;
    std::vector<RoadP> roads; // in the order they were built: a later one meets the earlier ones
    bool empty() const { return t.empty() && roads.empty(); }
    const TileEdit* at(int x, int z) const {
        auto i = t.find(std::make_pair(x, z));
        return i == t.end() ? 0 : i->second.get();
    }
};
typedef std::shared_ptr<const Edits> EditsP;

struct EditView { // corners by number, over the border too
    const Edits& e;
    bool endless;
    int tx, tz;
    template <class T> T get(const std::vector<T> TileEdit::*what, int x, int z) const {
        int ax = tx, az = tz;
        if (endless) {
            ax += x < 0 ? -1 : x >= GN ? 1 : 0;
            az += z < 0 ? -1 : z >= GN ? 1 : 0;
        }
        const TileEdit* k = e.at(ax, az);
        if (!k || (k->*what).empty()) return T(0);
        return (k->*what)[((z + GN) % GN) * GN + (x + GN) % GN];
    }
    float dh(int x, int z) const { return get(&TileEdit::dh, x, z); }
    float dhAt(float x, float z) const {
        float gx = clampf(x / GCELL, 0, GN - .001f), gz = clampf(z / GCELL, 0, GN - .001f);
        int i = (int)gx, j = (int)gz;
        return lerpf(lerpf(dh(i, j), dh(i + 1, j), gx - i), lerpf(dh(i, j + 1), dh(i + 1, j + 1), gx - i), gz - j);
    }
};
static bool sameSpot(float x, float z, const Gone& g) { return fabsf(x - g.x) < .02f && fabsf(z - g.z) < .02f; }
static bool changesGround(const Edits& e, bool endless, int tx, int tz) { // is there anything for reshape to do on this tile?
    for (int z = -1; z <= 1; z++)
        for (int x = -1; x <= 1; x++) {
            const TileEdit* k = endless ? e.at(tx + x, tz + z) : e.at(tx, tz);
            if (k && (!k->dh.empty() || !k->paint.empty() || (!x && !z && !k->gone.empty()))) return true;
        }
    return false;
}
static void reshape(const Edits& e, bool endless, int tx, int tz, TileData& o) { // taken away, dug and painted
    EditView v = { e, endless, tx, tz };
    const TileEdit* own = e.at(tx, tz);
    bool any = false, col = false;
    for (int z = -1; z <= 1; z++)
        for (int x = -1; x <= 1; x++) {
            const TileEdit* k = endless ? e.at(tx + x, tz + z) : own;
            any = any || (k && !k->dh.empty());
            col = col || (k && !k->paint.empty());
        }
    if (own && !own->gone.empty()) {
        size_t n = 0;
        for (const Part& p : o.parts) {
            bool out = false;
            for (const Gone& g : own->gone) out = out || sameSpot(p.ax, p.az, g);
            if (!out) o.parts[n++] = p;
        }
        o.parts.resize(n);
    }
    if (any) {
        for (Part& p : o.parts) p.p.y += v.dhAt(p.ax, p.az);
        for (vec3& l : o.lamps) l.y += v.dhAt(l.x, l.z);
        for (vec3& l : o.beacons) l.y += v.dhAt(l.x, l.z);
        o.lo = 1e9f;
        o.hi = -1e9f;
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                GroundV& g = o.gpu[z * GW + x];
                float sx = (v.dh(x + 1, z) - v.dh(x - 1, z)) / (2 * GCELL), sz = (v.dh(x, z + 1) - v.dh(x, z - 1)) / (2 * GCELL), d = v.dh(x, z);
                if (sx != 0 || sz != 0) { // the slope that was there, and the new one on top
                    float nx = (int16_t)(g.normal & 65535) / 32767.0f, nz = (int16_t)(g.normal >> 16) / 32767.0f, ny = sqrtf(tmax(.0001f, 1 - nx * nx - nz * nz)), s = o.hang ? 1.0f : -1.0f;
                    vec3 n = norm(V(nx / ny + s * sx, 1, nz / ny + s * sz));
                    g.normal = packSn(n.x, n.z);
                }
                o.h[z * GW + x] += d;
                g.h = o.h[z * GW + x];
                o.lo = tmin(o.lo, g.h);
                o.hi = tmax(o.hi, g.h);
            }
    }
    if (col)
        for (int z = 0; z < GW; z++)
            for (int x = 0; x < GW; x++) {
                u32 c = v.get(&TileEdit::paint, x, z);
                if (c >> 24) o.gpu[z * GW + x].color = coat(o.gpu[z * GW + x].color, c);
            }
}
static void layLanes(TileData& o, const Laying& L, const Edits* e) { // the roads the nodes asked for
    const TileEdit* own = e ? e->at(L.tx, L.tz) : 0;
    std::vector<RoadP> lanes = o.lanes;
    layRoads(o, lanes, false, L, [&](float x, float z) {
        bool gone = false;
        if (own)
            for (const Gone& g : own->gone) gone = gone || sameSpot(x, z, g);
        return gone;
    });
}
// Everything, one after the other. laid: the ground and the nodes' roads are as they should be already.
static void applyEdits(const Edits& e, const Laying& L, TileData& o, bool laid = false) {
    if (o.h.empty()) return;
    const TileEdit* own = e.at(L.tx, L.tz);
    if (!laid) {
        reshape(e, L.endless, L.tx, L.tz, o);
        if (!o.lanes.empty()) layLanes(o, L, &e);
    }
    layRoads(o, e.roads, true, L, [&](float x, float z) {
        bool gone = false;
        if (own)
            for (const Gone& g : own->gone) gone = gone || sameSpot(x, z, g);
        return gone;
    });
    if (own && !own->put.empty()) {
        o.owner.resize(o.parts.size(), -1);
        for (size_t i = 0; i < own->put.size(); i++) {
            const Placed& p = own->put[i];
            float up = o.hang ? -1.0f : 1.0f;
            stamp(*p.a, standAt(V(p.x, o.ground(p.x, p.z) + p.up * up, p.z), p.yaw, o.hang), p.size, p.tint, (float)(i * 37 % 997), o);
            o.owner.resize(o.parts.size(), (int)i);
        }
    }
}
static void applyEdits(const Edits& e, bool endless, int tx, int tz, TileData& o) {
    Laying L;
    L.tx = tx;
    L.tz = tz;
    L.endless = endless;
    applyEdits(e, L, o);
}

// ---- in a file: lines of text, with raw numbers after the ones that say so
typedef std::map<const void*, std::vector<Sam>> Measured; // the ground along each road, for a file that does not carry all of the ground
static std::string roadText(const Road& r, const char* key, const Measured* g) {
    if (!g || !g->count(&r)) return roadText(r, key);
    Road q = r;
    q.g = g->at(&r);
    return roadText(q, key);
}
static void saveEdits(const Edits& e, std::vector<u8>& b, const Measured* g = 0) {
    auto text = [&](const std::string& s) { b.insert(b.end(), s.begin(), s.end()); };
    for (const RoadP& r : e.roads) text(roadText(*r, "road", g));
    std::map<const Asset*, int> id;
    for (auto& t : e.t)
        for (const Placed& p : t.second->put)
            if (!id.count(p.a.get())) {
                int n = (int)id.size();
                id[p.a.get()] = n;
                text("model=" + std::to_string(n) + "\n" + assetText(*p.a));
            }
    char s[400];
    for (auto& t : e.t) {
        if (t.second->empty()) continue;
        snprintf(s, sizeof s, "tile=%d %d\n", t.first.first, t.first.second);
        text(s);
        for (const Gone& g1 : t.second->gone) {
            snprintf(s, sizeof s, "gone=%.9g %.9g\n", g1.x, g1.z);
            text(s);
        }
        for (const Placed& p : t.second->put) {
            snprintf(s, sizeof s, "put=%d %.9g %.9g %.9g %.9g %.9g %.9g %.9g %.9g\n", id[p.a.get()], p.x, p.up, p.z, p.yaw, p.size, p.tint.x, p.tint.y, p.tint.z);
            text(s);
        }
        auto raw = [&](const char* k, const void* d, size_t n) {
            if (!n) return;
            snprintf(s, sizeof s, "%s=%zu\n", k, n);
            text(s);
            b.insert(b.end(), (const u8*)d, (const u8*)d + n);
            text("\n");
        };
        raw("dug", t.second->dh.data(), t.second->dh.size() * 4);
        raw("brushed", t.second->paint.data(), t.second->paint.size() * 4);
    }
}
struct EditReader {
    std::vector<std::shared_ptr<Asset>> models;
    std::map<std::pair<int, int>, std::shared_ptr<TileEdit>> t;
    std::shared_ptr<TileEdit> cur;
    std::vector<std::shared_ptr<Road>> roads, lanes;
    std::shared_ptr<Road> road;
    // 1: it was one of these lines, 0: it was not, -1: it is broken. at: where in the file the raw numbers start
    int line(const std::string& k, const std::string& v, const std::vector<u8>& d, size_t& at) {
        if (k == "road" || k == "lane") {
            road = std::make_shared<Road>();
            if (!grow::parse(v, road->q) || road->q.kind != grow::K_ROAD) return -1;
            (k == "road" ? roads : lanes).push_back(road);
            return 1;
        }
        if (road)
            if (int r = roadLine(*road, k, v)) return r;
        if (k == "model") {
            if (atoi(v.c_str()) != (int)models.size()) return -1;
            models.push_back(std::make_shared<Asset>());
            return 1;
        }
        if (k == "tile") {
            int x, z;
            if (sscanf(v.c_str(), "%d %d", &x, &z) != 2) return -1;
            auto& q = t[std::make_pair(x, z)];
            if (!q) q = std::make_shared<TileEdit>();
            cur = q;
            return 1;
        }
        if (!cur) return 0;
        if (k == "gone") {
            Gone g;
            if (sscanf(v.c_str(), "%f %f", &g.x, &g.z) != 2) return -1;
            cur->gone.push_back(g);
            return 1;
        }
        if (k == "put") {
            Placed p;
            int id;
            if (sscanf(v.c_str(), "%d %f %f %f %f %f %f %f %f", &id, &p.x, &p.up, &p.z, &p.yaw, &p.size, &p.tint.x, &p.tint.y, &p.tint.z) != 9 || id < 0 || id >= (int)models.size()) return -1;
            p.a = models[id];
            cur->put.push_back(p);
            return 1;
        }
        if (k == "dug" || k == "brushed") {
            size_t n = GN * GN * 4;
            if (strtoull(v.c_str(), 0, 10) != n || at + n > d.size()) return -1;
            if (k == "dug") {
                cur->dh.resize(GN * GN);
                memcpy(cur->dh.data(), &d[at], n);
                for (float& h : cur->dh)
                    if (!(fabsf(h) < 10000)) h = 0;
            } else {
                cur->paint.resize(GN * GN);
                memcpy(cur->paint.data(), &d[at], n);
            }
            at += n + 1;
            return 1;
        }
        return 0;
    }
    EditsP done() const {
        if (t.empty() && roads.empty()) return EditsP();
        auto e = std::make_shared<Edits>();
        for (auto& q : t) e->t[q.first] = q.second;
        for (auto& r : roads) e->roads.push_back(r);
        return e;
    }
};

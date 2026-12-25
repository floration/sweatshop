// voxel.h - a grown tile, once more in blocks. The ground becomes columns with flat tops, and every thing on it is built again out of
// cubes that sit on the same grid. The tile it is made from stays as it was, so tools, saving and switching back lose nothing.
#pragma once
#include "export.h"
#include "roads.h"
#include <unordered_map>

namespace vox {
struct Cell { // what the surface inside one cube adds up to
    float w = 0, r = 0, g = 0, b = 0, own = 0, glow = 0, up = 0;
};
static const u32 SOLID = 1u << 31, OWN = 1u << 24, GLOW = 1u << 25;
struct Grid {
    int x0 = 0, y0 = 0, z0 = 0, nx = 0, ny = 0, nz = 0;
    float b = 1;
    std::vector<Cell> c;
    std::vector<u32> k; // 0: air
    bool open(vec3 lo, vec3 hi, float size) { // false: far too many
        b = size;
        x0 = (int)floorf(lo.x / b) - 1, y0 = (int)floorf(lo.y / b) - 1, z0 = (int)floorf(lo.z / b) - 1;
        nx = (int)floorf(hi.x / b) + 2 - x0, ny = (int)floorf(hi.y / b) + 2 - y0, nz = (int)floorf(hi.z / b) + 2 - z0;
        if (nx < 1 || ny < 1 || nz < 1 || (double)nx * ny * nz > 4e6) return false;
        c.assign((size_t)nx * ny * nz, Cell());
        return true;
    }
    size_t I(int x, int y, int z) const { return ((size_t)y * nz + z) * nx + x; }
    void add(vec3 p, vec3 n, float area, vec3 col, bool own, bool glow) {
        int x = (int)floorf(p.x / b) - x0, y = (int)floorf(p.y / b) - y0, z = (int)floorf(p.z / b) - z0;
        if (x < 1 || y < 1 || z < 1 || x >= nx - 1 || y >= ny - 1 || z >= nz - 1) return;
        Cell& q = c[I(x, y, z)];
        q.w += area;
        q.r += col.x * area, q.g += col.y * area, q.b += col.z * area;
        if (own) q.own += area;
        if (glow) q.glow += area;
        q.up += n.y * area;
    }
    static u32 paint(vec3 c, bool own, bool glow) {
        auto q = [](float v) { return (u32)(floorf(clampf(v, 0, 1) * 31 + .5f) * (255 / 31.0f) + .5f); };
        return SOLID | (own ? OWN : 0) | (glow ? GLOW : 0) | q(c.x) | q(c.y) << 8 | q(c.z) << 16;
    }
    bool close(bool rock) { // cubes where there is enough surface, and everything they enclose. false: there is nothing
        k.assign(c.size(), 0);
        float most = 0;
        for (const Cell& q : c) most = tmax(most, q.w);
        if (most <= 0) return false;
        const float least = tmin(.16f * b * b, most * .5f);
        for (size_t i = 0; i < c.size(); i++) {
            const Cell& q = c[i];
            if (q.w >= least) k[i] = paint(V(q.r, q.g, q.b) * (1 / q.w), q.own > q.w * .5f, q.glow > q.w * .5f);
        }
        std::vector<u8> out(c.size(), 0);
        std::vector<u32> go(1, 0);
        out[0] = 1;
        const long long step[6] = { 1, -1, nx, -nx, (long long)nx * nz, -(long long)nx * nz };
        while (!go.empty()) {
            u32 at = go.back();
            go.pop_back();
            const int x = at % nx, z = at / nx % nz, y = at / nx / nz;
            const bool in[6] = { x + 1 < nx, x > 0, z + 1 < nz, z > 0, y + 1 < ny, y > 0 };
            for (int d = 0; d < 6; d++) {
                if (!in[d]) continue;
                const size_t t = (size_t)(at + step[d]);
                if (out[t] || k[t]) continue;
                out[t] = 1;
                go.push_back((u32)t);
            }
        }
        for (size_t i = 0; i < c.size(); i++)
            if (!k[i] && !out[i]) k[i] = SOLID | 0x606060;
        if (rock) // turf where it faces up
            for (int y = 1; y + 1 < ny; y++)
                for (int z = 0; z < nz; z++)
                    for (int x = 0; x < nx; x++) {
                        const size_t i = I(x, y, z);
                        if (k[i] && !k[I(x, y + 1, z)] && c[i].up > c[i].w * .3f) k[i] = paint(V(.44f, .51f, .25f), true, false);
                    }
        return true;
    }
};

// Dots spread evenly over triangles: f(place, normal, area, color, keeps its own color, glows)
template <class F> static void dots(const Vtx* v, u32 n, const Xf& m, float every, F f) {
    const float turned = dot(cross(m.x, m.y), m.z) < 0 ? -1.0f : 1.0f;
    for (u32 i = 0; i + 2 < n; i += 3, v += 3) {
        const vec3 a0 = V(v[0].p[0], v[0].p[1], v[0].p[2]), b0 = V(v[1].p[0], v[1].p[1], v[1].p[2]), c0 = V(v[2].p[0], v[2].p[1], v[2].p[2]);
        const vec3 a = mul(m, a0), e = mul(m, b0) - a, g = mul(m, c0) - a, x = cross(e, g);
        const float two = len(x), side = dot(cross(b0 - a0, c0 - a0), V(v->n[0], v->n[1], v->n[2])) < 0 ? -turned : turned;
        if (!(two > 1e-9f)) continue;
        const float l = sqrtf(tmax(dot(e, e), tmax(dot(g, g), dot(g - e, g - e))));
        const int k = tmax(1, tmin((int)ceilf(l / every), 256));
        const vec3 nn = x * (side / two), col = V(v->c[0], v->c[1], v->c[2]) * (1 / 255.0f);
        const float area = two * .5f / (k * k);
        const bool own = v->c[3] >= 128, glow = v->n[3] > 64;
        for (int p = 0; p < k; p++)
            for (int q = 0; q < k - p; q++) {
                f(a + e * ((p + 1 / 3.0f) / k) + g * ((q + 1 / 3.0f) / k), nn, area, col, own, glow);
                if (p + q + 1 < k) f(a + e * ((p + 2 / 3.0f) / k) + g * ((q + 2 / 3.0f) / k), nn, area, col, own, glow);
            }
    }
}
// As few rectangles as it takes for a sheet of colors: key(u, v) gives 0 for none, quad(u0, v0, u1, v1, key)
template <class K, class Q> static void sheet(int nu, int nv, std::vector<u32>& m, K key, Q quad) {
    m.resize((size_t)nu * nv);
    bool any = false;
    for (int v = 0; v < nv; v++)
        for (int u = 0; u < nu; u++) any |= (m[(size_t)v * nu + u] = key(u, v)) != 0;
    if (!any) return;
    for (int v = 0; v < nv; v++)
        for (int u = 0; u < nu;) {
            const u32 c = m[(size_t)v * nu + u];
            int w = 1, h = 1;
            if (!c) {
                u++;
                continue;
            }
            while (u + w < nu && m[(size_t)v * nu + u + w] == c) w++;
            for (bool same = true; v + h < nv; h++) {
                for (int i = 0; i < w && same; i++) same = m[(size_t)(v + h) * nu + u + i] == c;
                if (!same) break;
            }
            for (int j = 0; j < h; j++)
                for (int i = 0; i < w; i++) m[(size_t)(v + j) * nu + u + i] = 0;
            quad(u, v, u + w, v + h, c);
            u += w;
        }
}
static void quad(plants::Mold& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, u32 key) {
    const vec3 col = V((key & 255) + .5f, (key >> 8 & 255) + .5f, (key >> 16 & 255) + .5f) * (1 / 255.0f);
    o.keep = (key & OWN) != 0;
    o.glow = (key & GLOW) != 0;
    o.tri(a, b, c, col, n);
    o.tri(a, c, d, col, n);
}
static vec3 along(int ax, float a, float u, float v) { return ax == 0 ? V(a, v, u) : ax == 1 ? V(u, a, v) : V(u, v, a); }
static void skin(const Grid& g, plants::Mold& o) { // the outside of all cubes
    const int n[3] = { g.nx, g.ny, g.nz }, org[3] = { g.x0, g.y0, g.z0 };
    std::vector<u32> m;
    for (int ax = 0; ax < 3; ax++) {
        const int U = ax == 0 ? 2 : 0, W = ax == 1 ? 2 : 1;
        for (int s = 0; s < 2; s++)
            for (int a = 1; a + 1 < n[ax]; a++) {
                auto at = [&](int i, int u, int v) { return ax == 0 ? g.k[g.I(i, v, u)] : ax == 1 ? g.k[g.I(u, i, v)] : g.k[g.I(u, v, i)]; };
                sheet(n[U], n[W], m, [&](int u, int v) { return at(a + (s ? 1 : -1), u, v) ? 0u : at(a, u, v); },
                      [&](int u0, int v0, int u1, int v1, u32 key) {
                          const float A = (org[ax] + a + s) * g.b, x0 = (org[U] + u0) * g.b, x1 = (org[U] + u1) * g.b, y0 = (org[W] + v0) * g.b, y1 = (org[W] + v1) * g.b;
                          quad(o, along(ax, A, x0, y0), along(ax, A, x1, y0), along(ax, A, x1, y1), along(ax, A, x0, y1), along(ax, s ? 1.0f : -1.0f, 0, 0), key);
                      });
            }
    }
}
static bool fill(Grid& g, const Vtx* v, u32 n, const Xf& m, float b, bool rock) {
    vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
    for (u32 i = 0; i < n; i++) {
        const vec3 q = mul(m, V(v[i].p[0], v[i].p[1], v[i].p[2]));
        lo = V(tmin(lo.x, q.x), tmin(lo.y, q.y), tmin(lo.z, q.z));
        hi = V(tmax(hi.x, q.x), tmax(hi.y, q.y), tmax(hi.z, q.z));
    }
    if (!n || !g.open(lo, hi, b)) return false;
    dots(v, n, m, b * .5f, [&](vec3 p, vec3 nn, float area, vec3 col, bool own, bool glow) { g.add(p - nn * (b * .06f), nn, area, col, own, glow); });
    return g.close(rock);
}
static bool wiry(const grow::Verts& v) { // cables: nothing one could build out of blocks
    u32 thin = 0;
    for (u32 i = 0; i < v.n; i += 3) thin += v.p[i].n[3] < 0;
    return thin * 3 > v.n * .6f;
}
static bool strung(const grow::Verts& v) { // a span of wires with whatever holds them, told from a road with railings by what there is more of
    float thin = 0, all = 0;
    for (u32 i = 0; i + 2 < v.n; i += 3) {
        const float *a = v.p[i].p, *b = v.p[i + 1].p, *c = v.p[i + 2].p;
        const float two = len(cross(V(b[0] - a[0], b[1] - a[1], b[2] - a[2]), V(c[0] - a[0], c[1] - a[1], c[2] - a[2])));
        all += two;
        if (v.p[i].n[3] < 0) thin += two;
    }
    return thin > all * .3f;
}
// A wall, a ledge or a sign of so many blocks. Windows are laid out in blocks too, instead of being cut by them.
static void box(plants::Mold& o, int nx, int ny, int nz, float b, int mat, int style) {
    std::vector<u32> m;
    const u32 plain = Grid::paint(V(1, 1, 1), false, false);
    const int n[3] = { nx, ny, nz };
    const int across = tmax(2, (int)(2.4f / b + .5f)), high = tmax(2, (int)(3.4f / b + .5f));
    for (int ax = 0; ax < 3; ax++)
        for (int s = 0; s < 2; s++) {
            const int nu = n[ax == 0 ? 2 : 0], nv = n[ax == 1 ? 2 : 1], side = ax * 2 + s;
            sheet(nu, nv, m, [&](int u, int v) -> u32 {
                if (ax == 1) return plain;
                const u32 h = hash2(u, v, 77 + side * 13 + style * 101);
                if (mat == MAT_NEON) return u && v && u < nu - 1 && v < nv - 1 && h % 100 > 38 ? Grid::paint(V(1, 1, 1), false, true) : Grid::paint(V(.28f, .28f, .28f), false, false);
                if (mat != MAT_WALL || nu < 3 || nv < 3 || !u || u == nu - 1) return plain;
                const int fromTop = nv - 1 - v, k = (u - 1) % across, j = fromTop % high, wide = tmax(1, across - tmax(1, across / 4)), tall = tmax(1, (int)(high * (style & 1 ? .45f : .62f)));
                if (!fromTop || k >= wide || j < 1 || j > tall || v < 1) return plain;
                const u32 one = hash2((u - 1) / across, fromTop / high, 31 + side * 17 + style * 7) % 100;
                if (one > 85) return Grid::paint(one > 96 ? V(.70f, .92f, .95f) : V(1, .78f, .42f), true, true);
                return Grid::paint(V(.27f, .33f, .37f) * (.8f + .15f * (one % 3)), true, false);
            }, [&](int u0, int v0, int u1, int v1, u32 key) {
                const float A = s ? n[ax] * b : 0;
                quad(o, along(ax, A, u0 * b, v0 * b), along(ax, A, u1 * b, v0 * b), along(ax, A, u1 * b, v1 * b), along(ax, A, u0 * b, v1 * b), along(ax, s ? 1.0f : -1.0f, 0, 0), key);
            });
        }
}
static float finer(float B, float size, float much = 1) { // small things are built of smaller blocks: halves, quarters and so on
    const float want = 22 / sqrtf(B) * much;
    float b = B;
    while (size / b < want && b > B / 64) b *= .5f;
    return b;
}
// Any model, turned and stretched by m, in blocks of b. Null when nothing is left of it.
static std::shared_ptr<int> model(int mesh, const Xf& m, float b, int mat) {
    const float reach = tmax(lib().m[mesh].reach, 1e-3f), step = b * .4f / reach;
    int q[9];
    const float* f[3] = { &m.x.x, &m.y.x, &m.z.x };
    for (int i = 0; i < 9; i++) q[i] = (int)lrintf(f[i / 3][i % 3] / step); // what comes out nearly the same is the same
    Xf r = {};
    r.x = V(q[0] * step, q[1] * step, q[2] * step);
    r.y = V(q[3] * step, q[4] * step, q[5] * step);
    r.z = V(q[6] * step, q[7] * step, q[8] * step);
    const std::string& name = lib().m[mesh].name;
    Digest d;
    d.eat("blocks", 6);
    d.eat(name.data(), name.size());
    d.eat(q, sizeof q);
    d.num(b);
    d.num(mat == MAT_ROCK ? 1.0f : 0.0f);
    return grow::looseMesh(d.k, [&](plants::Mold& o, bool fine) {
        const grow::Verts v = grow::vertsOf(mesh);
        Grid g;
        if (wiry(v) || !fill(g, v.p, v.n, r, fine ? b : b * 2, mat == MAT_ROCK)) return;
        skin(g, o);
    });
}

static std::shared_ptr<TileData> tile(const TileData& d, float B) {
    auto out = std::make_shared<TileData>(d);
    TileData& o = *out;
    o.laid.reset();
    o.block = B;
    o.src.resize(d.parts.size());
    const bool land = !d.h.empty();
    const int n = (int)(TILE / B + .5f);
    std::vector<int> top;
    std::vector<vec3> color;
    std::vector<float> cover;
    auto level = [&](float x, float z) { // the top of the column there
        return top[tmax(0, tmin(n - 1, (int)(z / B))) * n + tmax(0, tmin(n - 1, (int)(x / B)))] * B;
    };
    if (land) {
        const std::vector<u8> px = paintGround(d, 0, 0, TILE, n, false);
        top.resize((size_t)n * n);
        color.resize(top.size());
        cover.assign(top.size(), 0);
        for (int z = 0; z < n; z++)
            for (int x = 0; x < n; x++) {
                const size_t i = (size_t)z * n + x;
                top[i] = tmax(-4000, tmin(4000, (int)floorf(d.ground((x + .5f) * B, (z + .5f) * B) / B + .5f)));
                color[i] = V(px[i * 3], px[i * 3 + 1], px[i * 3 + 2]) * (1 / 255.0f);
            }
        if (d.water > NO_WATER * .5f) o.water = (floorf(d.water / B + .5f) + (d.hang ? .15f : -.15f)) * B;
    }

    // ---- things. What belongs together has the same middle, and is turned and moved as one
    struct Group {
        float size = 0, turn = 0, dy = 0, b = 1;
        int first = 0, n = 0;
    };
    std::map<std::pair<float, float>, Group> groups;
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        o.src[i] = p.mesh;
        Group& g = groups[std::make_pair(p.ax, p.az)];
        if (!g.n++) g.first = (int)i;
        g.size = tmax(g.size, p.ar > 0 ? p.ar * 2 : p.bound * 2);
    }
    const float quarter = PI / 2;
    std::map<int, std::pair<vec3, vec3>> boxes;
    auto boxOf = [&](int mesh) {
        auto it = boxes.find(mesh);
        if (it != boxes.end()) return it->second;
        vec3 lo = V(1e9f, 1e9f, 1e9f), hi = -lo;
        const grow::Verts v = grow::vertsOf(mesh);
        for (u32 k = 0; k < v.n; k++) {
            const float* c = v.p[k].p;
            lo = V(tmin(lo.x, c[0]), tmin(lo.y, c[1]), tmin(lo.z, c[2]));
            hi = V(tmax(hi.x, c[0]), tmax(hi.y, c[1]), tmax(hi.z, c[2]));
        }
        return boxes[mesh] = std::make_pair(lo, hi);
    };
    auto rope = [&](const Part& p, float b) { // much thinner than a block and not standing up: strings and cables
        const auto q = boxOf(p.mesh);
        const Xf m = partXf(p);
        const vec3 a[3] = { m.x * (q.second.x - q.first.x), m.y * (q.second.y - q.first.y), m.z * (q.second.z - q.first.z) };
        int k = 0;
        for (int i = 1; i < 3; i++)
            if (len(a[i]) > len(a[k])) k = i;
        const float l = len(a[k]);
        return l > 4 && tmax(len(a[(k + 1) % 3]), len(a[(k + 2) % 3])) < b * .35f && fabsf(a[k].y) < l * .85f;
    };
    for (auto& it : groups) {
        Group& g = it.second;
        const Part& p = d.parts[g.first];
        const MeshDef& def = lib().m[p.mesh];
        g.b = finer(B, g.size);
        g.turn = p.yaw - floorf(p.yaw / quarter + .5f) * quarter;
        if (g.n < 4) { // something long, between two others: turning it would tear it off
            const auto e = boxOf(p.mesh);
            const vec3 lo = e.first, hi = e.second;
            const float x = (hi.x - lo.x) * fabsf(p.s.x), z = (hi.z - lo.z) * fabsf(p.s.z);
            if (tmax(x, z) > 8 && tmax(x, z) > 2.6f * tmin(x, z)) g.turn = 0;
        }
        if (!land) continue;
        g.dy = level(p.ax, p.az) - d.ground(p.ax, p.az);
        const float over = d.roofAt(p.ax, p.az);
        if (over < NO_ROOF * .5f && fabsf(p.p.y - over) < fabsf(p.p.y - d.ground(p.ax, p.az))) g.dy = floorf(over / B + .5f) * B - over; // it hangs
        if (!def.name.compare(0, 9, "grow:vehi") && fabsf(p.p.y - d.ground(p.p.x, p.p.z)) > tmax(B * .75f, 1.2f)) g.dy = floorf(p.p.y / B + .5f) * B - p.p.y; // on a bridge
    }
    std::vector<vec3> road;
    if (land) road.assign(top.size(), V(0, 0, 0));
    const float up = d.hang ? -1.0f : 1.0f;
    for (size_t i = 0; i < d.parts.size(); i++) {
        const Part& p = d.parts[i];
        Part& q = o.parts[i];
        const Group& g = groups[std::make_pair(p.ax, p.az)];
        const MeshDef& def = lib().m[p.mesh];
        if (land && !def.name.compare(0, 5, "laid:")) { // a stretch of road is painted onto the blocks; a bridge is built of them
            const grow::Verts v = grow::vertsOf(p.mesh);
            if (strung(v)) continue;
            const float b = tmin(B, 1.0f), near_ = tmax(1.0f, B * .6f), r = p.bound + b * 2;
            Grid gr;
            const bool room = gr.open(p.p - V(r, r, r), p.p + V(r, r, r), b);
            bool deck = false;
            dots(v.p, v.n, partXf(p), tmin(B, 2.0f) * .4f, [&](vec3 at, vec3 nn, float area, vec3 col, bool own, bool glow) {
                float x = at.x, z = at.z;
                const bool in = x >= 0 && z >= 0 && x < TILE && z < TILE;
                x = clampf(x, 0, TILE - .01f), z = clampf(z, 0, TILE - .01f);
                const float over = (at.y - d.ground(x, z)) * up;
                if (!own) col = V(col.x * p.tint.x, col.y * p.tint.y, col.z * p.tint.z);
                if (over < near_) {
                    if (!in || over < -near_ || nn.y * up < .5f) return;
                    const size_t k = (size_t)(z / B) * n + (size_t)(x / B);
                    road[k] += col * area;
                    cover[k] += area;
                } else if (room) {
                    if (fabsf(nn.y) > .5f) at.y -= .5f * b * (nn.y > 0 ? 1.0f : -1.0f); // flush with the ground at either end
                    gr.add(at - nn * (b * .06f), nn, area, col, true, glow);
                    deck = true;
                }
            });
            q.bound = 0; // nothing to draw, unless there is a bridge
            if (!deck || !gr.close(false)) continue;
            Digest key;
            key.eat("deck", 4);
            key.eat(gr.k.data(), gr.k.size() * 4);
            const int dims[7] = { gr.nx, gr.ny, gr.nz, 0, 0, 0, (int)(b * 64) };
            key.eat(dims, sizeof dims);
            const vec3 org = V(gr.x0 * b, gr.y0 * b, gr.z0 * b);
            gr.x0 = gr.y0 = gr.z0 = 0;
            auto h = grow::looseMesh(key.k, [&](plants::Mold& m, bool) { skin(gr, m); });
            if (!h) continue;
            o.hold.push_back(h);
            q.mesh = (u16)*h;
            q.mat = MAT_VOX;
            q.flip = 0;
            q.p = org;
            q.yaw = q.pitch = q.roll = 0;
            q.s = q.tint = V(1, 1, 1);
            q.tex = 1 / b;
            q.bound = lib().m[*h].reach;
            continue;
        }
        const Xf turn = xfLook(V(0, 0, 0), -g.turn, 0);
        vec3 at = rot(turn, V(p.p.x - p.ax, 0, p.p.z - p.az));
        at = V(p.ax + at.x, p.p.y + g.dy, p.az + at.z);
        const bool boxy = def.name == "block";
        // a balcony is finer than its wall
        const float b = boxy ? g.b : tmin(g.b, finer(B, p.bound * 2, .6f)), yaw = p.yaw - g.turn, qu = floorf(yaw / quarter + .5f) * quarter;
        std::shared_ptr<int> h;
        Part made = p;
        made.flip = 0;
        made.pitch = made.roll = 0;
        made.s = V(1, 1, 1);
        made.mat = MAT_VOX;
        made.tex = 1 / b;
        if (p.mat != MAT_WATER && rope(p, g.b)) continue;
        if (p.mat != MAT_WATER && boxy && fabsf(yaw - qu) < .02f && fabsf(p.pitch) < .02f && fabsf(p.roll) < .02f) {
            const bool swap = ((int)lrintf(qu / quarter) & 1) != 0;
            const vec3 half = V(fabsf(swap ? p.s.z : p.s.x), fabsf(p.s.y), fabsf(swap ? p.s.x : p.s.z)) * .5f;
            int lo[3], c[3];
            for (int k = 0; k < 3; k++) {
                const float m = (&at.x)[k], e = (&half.x)[k];
                lo[k] = (int)floorf((m - e) / b + .5f);
                c[k] = tmax(1, (int)floorf((m + e) / b + .5f) - lo[k]);
            }
            const int mat = p.mat == MAT_NEON || p.mat == MAT_WALL ? p.mat : p.mat == MAT_FLAT ? MAT_FLAT : MAT_MODEL, style = mat == MAT_WALL || mat == MAT_NEON ? (int)p.seed & 3 : 0;
            Digest key;
            key.eat("box", 3);
            const int bits[5] = { c[0], c[1], c[2], mat, style };
            key.eat(bits, sizeof bits);
            key.num(b);
            h = grow::looseMesh(key.k, [&](plants::Mold& m, bool fine) { box(m, c[0], c[1], c[2], b, fine ? mat : MAT_MODEL, style); });
            made.yaw = 0;
            made.p = V(lo[0] * b, lo[1] * b, lo[2] * b);
        } else if (p.mat != MAT_WATER) {
            Part own = p;
            own.p = V(0, 0, 0);
            own.yaw = yaw - qu;
            h = model(p.mesh, partXf(own), b, p.mat);
            made.yaw = qu;
            made.p = V(floorf(at.x / b + .5f) * b, floorf(at.y / b + .5f) * b, floorf(at.z / b + .5f) * b);
        }
        if (!h) { // falling water and cables stay what they are
            if (p.mat == MAT_WATER) q.p.y += g.dy;
            continue;
        }
        o.hold.push_back(h);
        made.mesh = (u16)*h;
        made.bound = lib().m[*h].reach;
        if (p.mat == MAT_NEON) made.tint = p.tint;
        q = made;
    }
    if (!land) return out;
    for (std::vector<vec3>* v : { &o.lamps, &o.beacons })
        for (vec3& q : *v) q.y += level(q.x, q.z) - d.ground(q.x, q.z);

    // ---- and the ground as the graphics card wants it
    o.col.resize(top.size());
    o.lo = 1e9f;
    o.hi = -1e9f;
    for (int i = 0; i < 64; i++) o.part[i][0] = 1e9f, o.part[i][1] = -1e9f;
    const int m = n / 8;
    for (size_t i = 0; i < top.size(); i++) {
        vec3 c = color[i];
        if (cover[i] > B * B * .22f) c = mix(c, road[i] * (1 / cover[i]), clampf(cover[i] / (B * B * .5f), 0, 1)) * (.95f + .10f * hash3((int)(i % n), (int)(i / n), 9));
        auto q = [](float v, int most) { return (u32)(clampf(v, 0, 1) * most + .5f); };
        o.col[i] = (u32)(top[i] + 4096) << 19 | q(c.x, 63) << 13 | q(c.y, 127) << 6 | q(c.z, 63);
        const float y = top[i] * B;
        float* r = o.part[(i / n / m) * 8 + i % n / m];
        r[0] = tmin(r[0], y), r[1] = tmax(r[1], y);
        o.lo = tmin(o.lo, y), o.hi = tmax(o.hi, y);
    }
    if (!d.roof.empty()) { // and the roof, column for column
        o.roofCol.resize(top.size());
        auto q = [](float v, int most) { return (u32)(clampf(v, 0, 1) * most + .5f); };
        for (int z = 0; z < n; z++)
            for (int x = 0; x < n; x++) {
                const float X = (x + .5f) * B, Z = (z + .5f) * B, y = d.roofAt(X, Z);
                const vec3 c = unCol(d.roofGpu[(size_t)(Z / GCELL) * GW + (size_t)(X / GCELL)].color) * (.95f + .10f * hash3(x, z, 10));
                const u32 at = y >= NO_ROOF * .5f ? 8191u : (u32)(tmax(-4000, tmin(4000, (int)floorf(y / B + .5f))) + 4096);
                o.roofCol[(size_t)z * n + x] = at << 19 | q(c.x, 63) << 13 | q(c.y, 127) << 6 | q(c.z, 63);
            }
    }
    return out;
}
// A model that flies about by itself. Kept for good: there are only a few of them.
static int flying(int mesh, float bound, float B, float& b) {
    static std::map<std::pair<int, int>, std::shared_ptr<int>> all;
    b = finer(B, bound * 2);
    auto key = std::make_pair(mesh, (int)(b * 4096));
    auto it = all.find(key);
    if (it == all.end()) {
        Xf one = xfLook(V(0, 0, 0), 0, 0);
        it = all.insert(std::make_pair(key, model(mesh, one, b, MAT_MODEL))).first;
    }
    return it->second ? *it->second : -1;
}

// ---- MagicaVoxel: models of at most 256 blocks a side, put together in a scene, and one palette for all of them
#ifdef _MSC_VER
#pragma optimize("st", off) // small rather than fast
#pragma optimize("gs", on)
#endif
struct Cells {
    float u = 1;
    std::unordered_map<u64, u32> c;
    static u64 key(int x, int y, int z) { return (u64)(u32)(x + 65536) << 42 | (u64)(u32)(y + 65536) << 21 | (u32)(z + 65536); }
    static int at(u64 k, int shift) { return (int)(k >> shift & 0x1fffff) - 65536; }
    void set(int x, int y, int z, vec3 q) { c[key(x, y, z)] = packCol(q); }
};
static void collect(const TileData& t, const Cut& cut, float thick, Cells& o) {
    const float u = o.u, up = t.hang ? -1.0f : 1.0f;
    if (!t.col.empty()) {
        const float B = t.block;
        const int n = (int)(TILE / B + .5f), r = tmax(1, (int)(B / u + .5f));
        auto in = [&](int x, int z) { return x >= 0 && z >= 0 && x < n && z < n && cut.has((x + .5f) * B, (z + .5f) * B, 0); };
        float far_ = t.hang ? -1e9f : 1e9f;
        for (int z = 0; z < n; z++)
            for (int x = 0; x < n; x++)
                if (in(x, z)) far_ = t.hang ? tmax(far_, colTop(t.col[z * n + x]) * B) : tmin(far_, colTop(t.col[z * n + x]) * B);
        const int bottom = (int)lrintf((far_ - up * (cut.on ? thick : B)) / B) * r, wet = t.water > t.lo ? (int)ceilf(t.water / B) * r - 1 : -1000000;
        for (int z = 0; z < n; z++)
            for (int x = 0; x < n; x++) {
                if (!in(x, z)) continue;
                const u32 q = t.col[z * n + x];
                const int h = colTop(q) * r;
                const vec3 c = colColor(q);
                for (int j = 0; j < r; j++)
                    for (int i = 0; i < r; i++) {
                        const int X = x * r + i, Z = z * r + j;
                        int to = h - (int)up; // how far down this one can be seen
                        for (int e = 0; e < 4; e++) {
                            const int dx = e == 0 ? 1 : e == 1 ? -1 : 0, dz = e == 2 ? 1 : e == 3 ? -1 : 0;
                            if (i + dx >= 0 && j + dz >= 0 && i + dx < r && j + dz < r) continue;
                            const int other = in(x + dx, z + dz) ? colTop(t.col[(z + dz) * n + x + dx]) * r : bottom;
                            to = t.hang ? tmax(to, other) : tmin(to, other);
                        }
                        for (int y = h; y != to; y -= (int)up) {
                            const int down = abs(h - y);
                            o.set(X, t.hang ? y : y - 1, Z, down ? blockSide(c, down / r) : c);
                        }
                        if (!t.hang && h <= wet) o.set(X, wet, Z, t.waterCol);
                    }
            }
        for (int z = 0; z < n && !t.roofCol.empty(); z++) // the roof: two blocks thick, more where it goes up beside
            for (int x = 0; x < n; x++) {
                const u32 q = t.roofCol[z * n + x];
                if (!in(x, z) || q >> 19 == 8191 || colTop(q) < colTop(t.col[z * n + x])) continue;
                int to = colTop(q) + 1;
                for (int e = 0; e < 4; e++) {
                    const int a = x + (e == 0) - (e == 1), b = z + (e == 2) - (e == 3);
                    if (in(a, b) && t.roofCol[b * n + a] >> 19 != 8191) to = tmax(to, colTop(t.roofCol[b * n + a]) - 1);
                }
                for (int y = colTop(q) * r; y < (to + 1) * r; y++)
                    for (int j = 0; j < r; j++)
                        for (int i = 0; i < r; i++) o.set(x * r + i, y, z * r + j, colColor(q));
            }
    }
    for (const Part& p : t.parts) {
        if (p.bound <= 0 || !cut.has(p.ax, p.az, p.ar * .8f)) continue;
        const grow::Verts v = grow::vertsOf(p.mesh);
        if (p.mat != MAT_VOX && wiry(v)) continue;
        const size_t no = &p - t.parts.data();
        const bool dye = !t.dye.empty() && lib().m[no < t.src.size() ? t.src[no] : p.mesh].name.compare(0, 11, "grow:token/");
        dots(v.p, v.n, partXf(p), u * .7f, [&](vec3 at, vec3 nn, float, vec3 col, bool own, bool) {
            if (!own) col = V(col.x * p.tint.x, col.y * p.tint.y, col.z * p.tint.z);
            if (dye) col = dyed(t.dye.data(), t.dyeMuch, col);
            at = at - nn * tmin(u * .3f, p.mat == MAT_VOX ? .5f / p.tex : u);
            o.set((int)floorf(at.x / u), (int)floorf(at.y / u), (int)floorf(at.z / u), col);
        });
    }
}
static std::vector<u32> palette(const std::unordered_map<u64, u32>& c, std::vector<u8>& of) { // the 255 colors that serve it best. of: 15 bits of color -> which one
    std::vector<u32> count(32768, 0);
    for (auto& q : c) count[(q.second >> 3 & 31) | (q.second >> 11 & 31) << 5 | (q.second >> 19 & 31) << 10]++;
    std::vector<int> all;
    for (int i = 0; i < 32768; i++)
        if (count[i]) all.push_back(i);
    struct Span {
        size_t a, b;
        int shift;
        double worth;
    };
    auto look = [&](size_t a, size_t b) {
        Span s = { a, b, 0, 0 };
        double sum = 0;
        int wide = 0;
        for (int k = 0; k < 15; k += 5) {
            int lo = 31, hi = 0;
            for (size_t i = a; i < b; i++) lo = tmin(lo, all[i] >> k & 31), hi = tmax(hi, all[i] >> k & 31);
            if (hi - lo > wide) wide = hi - lo, s.shift = k;
        }
        for (size_t i = a; i < b; i++) sum += count[all[i]];
        s.worth = wide * sqrt(sum);
        return s;
    };
    std::vector<Span> s;
    if (!all.empty()) s.push_back(look(0, all.size()));
    while (!s.empty() && s.size() < 255) {
        size_t best = 0;
        for (size_t i = 1; i < s.size(); i++)
            if (s[i].worth > s[best].worth) best = i;
        const Span q = s[best];
        if (q.worth <= 0) break;
        std::sort(all.begin() + q.a, all.begin() + q.b, [&](int x, int y) { return (x >> q.shift & 31) < (y >> q.shift & 31); });
        double sum = 0, half = 0;
        for (size_t i = q.a; i < q.b; i++) sum += count[all[i]];
        size_t mid = q.a + 1;
        for (size_t i = q.a; i + 1 < q.b; i++) {
            half += count[all[i]];
            mid = i + 1;
            if (half >= sum * .5) break;
        }
        s[best] = look(q.a, mid);
        s.push_back(look(mid, q.b));
    }
    std::vector<u32> out;
    of.assign(32768, 0);
    for (const Span& q : s) {
        double r[3] = {}, sum = 0;
        for (size_t i = q.a; i < q.b; i++) {
            for (int k = 0; k < 3; k++) r[k] += (all[i] >> k * 5 & 31) * (double)count[all[i]];
            sum += count[all[i]];
            of[all[i]] = (u8)(out.size() + 1); // 0 is air
        }
        out.push_back(packCol(V((float)(r[0] / sum / 31), (float)(r[1] / sum / 31), (float)(r[2] / sum / 31))));
    }
    return out;
}
static std::vector<u8> voxFile(const Cells& cells, int* models = 0) {
    std::vector<u8> o, body, tail, of;
    auto le = [](std::vector<u8>& v, u32 a) {
        for (int i = 0; i < 4; i++) v.push_back((u8)(a >> i * 8));
    };
    auto text = [&](std::vector<u8>& v, const std::string& s) {
        le(v, (u32)s.size());
        v.insert(v.end(), s.begin(), s.end());
    };
    auto chunk = [&](std::vector<u8>& to, const char* id, const std::vector<u8>& d) {
        to.insert(to.end(), id, id + 4);
        le(to, (u32)d.size());
        le(to, 0);
        to.insert(to.end(), d.begin(), d.end());
    };
    const std::vector<u32> pal = palette(cells.c, of);
    int lo[3] = { 1 << 30, 1 << 30, 1 << 30 }, hi[3] = { -(1 << 30), -(1 << 30), -(1 << 30) };
    auto place = [](u64 k, int* p) { // z is up there, and y goes away from you
        p[0] = Cells::at(k, 42);
        p[1] = -1 - Cells::at(k, 0);
        p[2] = Cells::at(k, 21);
    };
    for (auto& q : cells.c) {
        int p[3];
        place(q.first, p);
        for (int k = 0; k < 3; k++) lo[k] = tmin(lo[k], p[k]), hi[k] = tmax(hi[k], p[k]);
    }
    struct Model {
        std::vector<u8> v;
        int org[3];
    };
    std::map<u32, Model> all;
    for (auto& q : cells.c) {
        int p[3], c[3];
        place(q.first, p);
        for (int k = 0; k < 3; k++) c[k] = (p[k] - lo[k]) / 256;
        Model& m = all[(u32)(c[0] | c[1] << 8 | c[2] << 16)];
        for (int k = 0; k < 3; k++) m.org[k] = c[k] * 256, m.v.push_back((u8)(p[k] - lo[k] - m.org[k]));
        m.v.push_back(of[(q.second >> 3 & 31) | (q.second >> 11 & 31) << 5 | (q.second >> 19 & 31) << 10]);
    }
    auto move = [&](int node, int child, const std::string& t) {
        std::vector<u8> d;
        le(d, node);
        le(d, 0);
        le(d, child);
        le(d, ~0u);
        le(d, t.empty() ? ~0u : 0);
        le(d, 1);
        le(d, t.empty() ? 0 : 1);
        if (!t.empty()) text(d, "_t"), text(d, t);
        chunk(tail, "nTRN", d);
    };
    move(0, 1, "");
    std::vector<u8> g;
    le(g, 1);
    le(g, 0);
    le(g, (u32)all.size());
    for (size_t i = 0; i < all.size(); i++) le(g, (u32)(2 + i * 2));
    chunk(tail, "nGRP", g);
    int i = 0;
    for (auto& it : all) {
        const Model& m = it.second;
        std::vector<u8> d;
        int size[3];
        for (int k = 0; k < 3; k++) size[k] = tmin(256, hi[k] - lo[k] + 1 - m.org[k]), le(d, size[k]);
        chunk(body, "SIZE", d);
        d.clear();
        le(d, (u32)(m.v.size() / 4));
        d.insert(d.end(), m.v.begin(), m.v.end());
        chunk(body, "XYZI", d);
        move(2 + i * 2, 3 + i * 2, std::to_string(m.org[0] + size[0] / 2 - (hi[0] - lo[0] + 1) / 2) + " " + std::to_string(m.org[1] + size[1] / 2 - (hi[1] - lo[1] + 1) / 2) + " " + std::to_string(m.org[2] + size[2] / 2));
        d.clear();
        le(d, 3 + i * 2);
        le(d, 0);
        le(d, 1);
        le(d, i);
        le(d, 0);
        chunk(tail, "nSHP", d);
        i++;
    }
    std::vector<u8> d;
    for (int k = 0; k < 256; k++) le(d, k < (int)pal.size() ? pal[k] | 0xff000000u : 0xff000000u);
    chunk(tail, "RGBA", d);
    body.insert(body.end(), tail.begin(), tail.end());
    static const char HEAD[4] = { 'V', 'O', 'X', ' ' }, MAIN[4] = { 'M', 'A', 'I', 'N' };
    o.insert(o.end(), HEAD, HEAD + 4);
    le(o, 150);
    o.insert(o.end(), MAIN, MAIN + 4);
    le(o, 0);
    le(o, (u32)body.size());
    o.insert(o.end(), body.begin(), body.end());
    if (models) *models = (int)all.size();
    return o;
}
static std::vector<u8> build(const TileData& t, const Cut& cut, float thick, float* unit = 0, size_t* count = 0, int* models = 0) {
    Cells c;
    if (t.col.empty()) { // an object: as fine as it is on show
        c.u = 1e9f;
        for (const Part& p : t.parts)
            if (p.mat == MAT_VOX) c.u = tmin(c.u, 1 / p.tex);
        if (c.u > 1e8f) c.u = .25f;
    } else
        for (c.u = t.block; c.u > t.block * .3f && (cut.on ? cut.half * 2 : TILE) / c.u <= 256; c.u *= .5f) {}
    collect(t, cut, thick, c);
    if (unit) *unit = c.u;
    if (count) *count = c.c.size();
    return voxFile(c, models);
}
#ifdef _MSC_VER
#pragma optimize("", on)
#endif
} // namespace vox

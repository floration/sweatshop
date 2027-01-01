// scapes.h - opens assets\scapes.pak, which is inside the exe: four lands of 5 km, and the trees, rocks, houses and machines that stand on them. All of it
// was grown by ggscapes, the landscape project next door, and packed by tools\scapes.cpp (the file is described in tools\scapebake.h).
#pragma once
#include <windows.h>
#include <compressapi.h>
#include <array>
#include <string>
#include "gang.h"
#include "mold.h"

enum { LAND_DESERT, LAND_FOREST, LAND_SNOW, LAND_ASH, LANDS };
#define SCAPE_LIST(X)                                                                                                                                                                        \
    X(saguaro) X(saguaro2) X(ocotillo) X(agave) X(joshua) X(tumble) X(acacia) X(tower) X(tower2) X(balance) X(redrock)                                                                       \
    X(oak) X(oak2) X(birch) X(treefern) X(pine) X(poplar) X(fern) X(bracken) X(bigleaf) X(grass) X(banana) X(log) X(mossrock)                                                                \
    X(spruce) X(spruce2) X(fir) X(larch) X(slate) X(standing) X(heath) X(burnt) X(dead) X(granite) X(granite2)                                                                               \
    X(townhouse) X(townhouse2) X(flats) X(block) X(ruin) X(ruin2) X(bombed) X(rubblewall) X(watch) X(bridge) X(lamp)                                                                         \
    X(warehouse) X(sawtooth) X(refinery) X(furnace) X(tanks) X(chimney) X(cooling) X(silos) X(boiler) X(conveyor) X(heap) X(digger) X(dumper)                                                \
    X(genset) X(pumpjack) X(rig) X(pipes) X(drums) X(containers) X(boxcrane) X(crane) X(goods) X(tankcar) X(coalcar) X(engine) X(launcher) X(launchpad)                                      \
    X(fuel) X(domes) X(dish) X(satdish) X(relay) X(lattice) X(mast) X(carwreck) X(pickup) X(truckwreck) X(substation)
enum {
#define X(n) S_##n,
    SCAPE_LIST(X)
#undef X
        SCAPES
};
static const char* const SCAPE_NAME[SCAPES] = {
#define X(n) #n,
    SCAPE_LIST(X)
#undef X
};
static inline bool isTree(int s) { return s == S_ocotillo || s == S_acacia || s == S_oak || s == S_oak2 || s == S_birch || s == S_treefern || s == S_pine || s == S_poplar || s == S_banana || (s >= S_spruce && s <= S_larch) || s == S_burnt || s == S_dead; }
static inline bool isCactus(int s) { return s == S_saguaro || s == S_saguaro2 || s == S_joshua; }
static inline bool isPlant(int s) { return s == S_agave || s == S_tumble || (s >= S_fern && s <= S_grass) || s == S_heath; }
static inline bool isRock(int s) { return (s >= S_tower && s <= S_redrock) || s == S_mossrock || s == S_slate || s == S_standing || s == S_granite || s == S_granite2; }

struct Scapes {
    struct Piece {
        char name[17] = {};
        int a, b, c, d, raw, packed;
        const u8* p;
    };
    struct Lump { vec3 c, h; }; // a block in a model's own place, for feet and shots
    std::vector<Piece> piece;
    std::vector<Vtx> model[SCAPES][3];
    std::vector<Lump> lump[SCAPES];
    vec3 lo[SCAPES], hi[SCAPES];

    static std::vector<u8> unpacked(const Piece& q) {
        std::vector<u8> o(q.raw);
        DECOMPRESSOR_HANDLE h = 0;
        SIZE_T n = 0;
        if (!CreateDecompressor(COMPRESS_ALGORITHM_LZMS, 0, &h) || !Decompress(h, q.p, q.packed, o.data(), o.size(), &n) || n != o.size()) fatal("%s could not be unpacked", q.name);
        CloseDecompressor(h);
        return o;
    }
    const Piece* find(const char* n, int d) const {
        for (const Piece& q : piece)
            if (q.d == d && !strcmp(q.name, n)) return &q;
        fatal("%s is missing from scapes.pak", n);
        return 0;
    }
    void open() {
        if (!piece.empty()) return;
        const double t0 = clockMs();
        HRSRC r = FindResourceA(0, MAKEINTRESOURCEA(105), (LPCSTR)RT_RCDATA);
        const u8* p = r ? (const u8*)LockResource(LoadResource(0, r)) : 0;
        if (!p || memcmp(p, "LAS1", 4)) fatal("The lands are missing from the exe");
        p += 4;
        auto num = [&] { int x; memcpy(&x, p, 4), p += 4; return x; };
        piece.resize(num());
        for (Piece& q : piece) {
            memcpy(q.name, p, 16), p += 16;
            q.a = num(), q.b = num(), q.c = num(), q.d = num(), q.raw = num(), q.packed = num(), q.p = p, p += q.packed;
        }
        gang().run(SCAPES * 3, 1, [&](int i) { shape(*find(SCAPE_NAME[i / 3], i % 3), model[i / 3][i % 3]); });
        gang().run(SCAPES, 1, [&](int i) { lumps(i); });
        LOG("scapes.pak: %d lands, %d models in %.0f ms", LANDS, SCAPES, clockMs() - t0);
    }
    static void shape(const Piece& q, std::vector<Vtx>& to) {
        const std::vector<u8> d = unpacked(q);
        const int n = q.a, k = q.b;
        std::vector<Vtx> one(n);
        const u8* p = d.data();
        for (int a = 0; a < 3; a++, p += 2 * n) {
            int was = 0;
            for (int i = 0; i < n; i++) was = (int16_t)(was + (p[i] | p[n + i] << 8)), one[i].p[a] = was / 32767.0f * q.c * .001f;
        }
        for (int a = 0; a < 4; a++, p += n) for (int i = 0; i < n; i++) one[i].n[a] = (int8_t)p[i];
        for (int a = 0; a < 3; a++, p += n) for (int i = 0; i < n; i++) one[i].c[a] = p[i];
        for (Vtx& v : one) v.c[3] = 255, v.u[0] = v.u[1] = 0;
        to.resize(k);
        int was = 0;
        for (int i = 0; i < k; i++) {
            const u32 e = p[i] | p[k + i] << 8 | p[2 * k + i] << 16;
            was += (int)(e >> 1) ^ -(int)(e & 1);
            to[i] = one[was];
        }
    }
    void lumps(int s) { // what one bumps into: the model's own shape in blocks, as few as will do
        const std::vector<Vtx>& v = model[s][isRock(s) ? 0 : 1];
        vec3 a = V(1e9f, 1e9f, 1e9f), b = -a;
        for (const Vtx& q : v) a = V(tmin(a.x, q.p[0]), tmin(a.y, q.p[1]), tmin(a.z, q.p[2])), b = V(tmax(b.x, q.p[0]), tmax(b.y, q.p[1]), tmax(b.z, q.p[2]));
        lo[s] = a, hi[s] = b;
        if (isPlant(s)) return;
        if (isTree(s) || isCactus(s)) {
            const float w = s == S_oak || s == S_oak2 || s == S_acacia ? .45f : isCactus(s) ? .32f : .24f;
            lump[s].push_back({ V(0, b.y * .3f, 0), V(w, b.y * .3f + .5f, w) });
            return;
        }
        if (isRock(s)) { // a pile of slabs, each as wide as the rock is at that height
            const int n = tmax(2, tmin(7, (int)(b.y / 1.1f)));
            for (int i = 0; i < n; i++) {
                const float y0 = lerpf(-.3f, b.y, (float)i / n), y1 = lerpf(-.3f, b.y, (i + 1.0f) / n);
                std::vector<float> x, z;
                for (const Vtx& q : v) if (q.p[1] >= y0 - .2f && q.p[1] <= y1 + .2f) x.push_back(q.p[0]), z.push_back(q.p[2]);
                if (x.size() < 6) continue;
                std::sort(x.begin(), x.end()), std::sort(z.begin(), z.end());
                const size_t e = x.size() / 9, f = x.size() - 1 - e;
                lump[s].push_back({ V((x[e] + x[f]) / 2, (y0 + y1) / 2, (z[e] + z[f]) / 2), V((x[f] - x[e]) / 2 + .1f, (y1 - y0) / 2, (z[f] - z[e]) / 2 + .1f) });
            }
            return;
        }
        const vec3 d = b - a;
        float cell = tmax(.5f, tmax(tmax(d.x, d.z) / 26, d.y / 30));
        for (int pass = 0; pass < 6; pass++, cell *= 1.35f) {
            const int nx = (int)(d.x / cell) + 1, ny = (int)(d.y / cell) + 1, nz = (int)(d.z / cell) + 1;
            std::vector<u8> full((size_t)nx * ny * nz, 0);
            auto at = [&](int x, int y, int z) -> u8& { return full[((size_t)y * nz + z) * nx + x]; };
            for (size_t i = 0; i + 2 < v.size(); i += 3) {
                const vec3 p = V(v[i].p[0], v[i].p[1], v[i].p[2]) - a, q = V(v[i + 1].p[0], v[i + 1].p[1], v[i + 1].p[2]) - a, r = V(v[i + 2].p[0], v[i + 2].p[1], v[i + 2].p[2]) - a;
                const int n = tmin(160, (int)(tmax(len(q - p), tmax(len(r - p), len(r - q))) / (cell * .45f)) + 1);
                for (int j = 0; j <= n; j++)
                    for (int k = 0; k <= n - j; k++) {
                        const vec3 m = p + (q - p) * ((float)j / n) + (r - p) * ((float)k / n);
                        at(tmin(nx - 1, (int)(m.x / cell)), tmin(ny - 1, (int)(m.y / cell)), tmin(nz - 1, (int)(m.z / cell))) = 1;
                    }
            }
            lump[s].clear();
            for (int y = 0; y < ny; y++)
                for (int z = 0; z < nz; z++)
                    for (int x = 0; x < nx; x++) {
                        if (!at(x, y, z)) continue;
                        int x1 = x, z1 = z, y1 = y;
                        while (x1 + 1 < nx && at(x1 + 1, y, z)) x1++;
                        auto row = [&](int yy, int zz) { for (int i = x; i <= x1; i++) if (!at(i, yy, zz)) return false; return true; };
                        while (z1 + 1 < nz && row(y, z1 + 1)) z1++;
                        auto slab = [&](int yy) { for (int j = z; j <= z1; j++) if (!row(yy, j)) return false; return true; };
                        while (y1 + 1 < ny && slab(y1 + 1)) y1++;
                        for (int i = y; i <= y1; i++) for (int j = z; j <= z1; j++) for (int k = x; k <= x1; k++) at(k, i, j) = 0;
                        const vec3 f = a + V((float)x, (float)y, (float)z) * cell, t = a + V(x1 + 1.0f, y1 + 1.0f, z1 + 1.0f) * cell;
                        if ((x1 - x + 1) * (y1 - y + 1) * (z1 - z + 1) == 1 && f.y > 2.4f) continue; // one little block high up: an aerial, a cable
                        lump[s].push_back({ (f + t) * .5f, (t - f) * .5f });
                    }
            if (lump[s].size() <= 90) break;
        }
    }
    // one of the four lands: heights at every corner, colors at every second one
    void land(int which, int& n, std::vector<float>& h, int& m, std::vector<vec3>& c) const {
        static const char* const NAME[LANDS] = { "desert", "forest", "snow", "ash" };
        const Piece& q = *find(NAME[which], 0);
        const std::vector<u8> d = unpacked(q);
        n = q.a, m = q.b;
        const size_t N = (size_t)n * n, M = (size_t)m * m;
        std::vector<int> v(N);
        for (int z = 0; z < n; z++)
            for (int x = 0; x < n; x++) {
                const size_t i = (size_t)z * n + x;
                const u32 e = d[i] | d[N + i] << 8;
                const int a = x ? v[i - 1] : 0, b = z ? v[i - n] : 0, k = x && z ? v[i - n - 1] : 0, guess = x && z ? a + b - k : x ? a : b;
                v[i] = guess + ((int)(e >> 1) ^ -(int)(e & 1));
            }
        h.resize(N), c.resize(M);
        for (size_t i = 0; i < N; i++) h[i] = (v[i] + q.c) / 16.0f;
        for (int k = 0; k < 3; k++) {
            u8 was = 0;
            for (size_t i = 0; i < M; i++) was = (u8)(was + d[2 * N + k * M + i]), (&c[i].x)[k] = powf(was / 255.0f, 2.2f);
        }
    }
};
static Scapes& scapes() {
    static Scapes s;
    return s;
}

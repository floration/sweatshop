// water.h - the lake. Wind waves are a sum of 24 moving sines whose height follows the gusts; everything that hits the water makes real
// waves on a fine grid (5 cm) that only exists where something is going on. The stone and the picture read the same numbers:
// shaders/lake.glsl is the same sum, and the grid is handed to the graphics card as it is.
#pragma once
#include "base.h"

static const int NWAVE = 24;
struct Wave { float dx, dz, k, w, a, ph; };
struct Wet { float h; vec3 v; };   // height of the surface and how the water there moves

static inline float cellHash(int x, int z) { u32 h = (u32)x * 374761393u + (u32)z * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; h ^= h >> 16; return (h & 0xffff) / 65535.f; }
static inline float gustNoise(float x, float z) { float ix = floorf(x), iz = floorf(z), fx = x - ix, fz = z - iz; int a = (int)ix, b = (int)iz; fx = fx * fx * (3 - 2 * fx); fz = fz * fz * (3 - 2 * fz); return lerpf(lerpf(cellHash(a, b), cellHash(a + 1, b), fx), lerpf(cellHash(a, b + 1), cellHash(a + 1, b + 1), fx), fz); }

struct Waves {
    Wave w[NWAVE]; float wind = 0, windDir = 0, base = 1; double time = 0;
    void setWind(float speed, float dir) {   // dir: where it blows to, 0 = away from the beach
        wind = speed; windDir = dir; float peak = clampf(.35f * speed, .5f, 4.2f), mss = .0044f * speed * tmin(1.f, speed); float sum = 0; float sl[NWAVE];
        for (int i = 0; i < NWAVE; i++) {
            float L = .11f * powf(5.5f / .11f, i / (NWAVE - 1.f)), u = hash1(i, 7) - .5f, spread = lerpf(1.9f, .9f, i / (NWAVE - 1.f)), a = dir + u * spread; Wave& q = w[i]; q.dx = sinf(a); q.dz = -cosf(a); q.k = TAU / L; q.w = sqrtf(9.81f * q.k + 7.3e-5f * q.k * q.k * q.k); q.ph = hash1(i, 31) * TAU;
            float g = L > peak ? expf(-(L / peak - 1) * (L / peak - 1) * 5) : 1; g *= powf(L / .4f, -.12f); sl[i] = g; sum += g * g * .5f; }
        for (int i = 0; i < NWAVE; i++) w[i].a = sum > 0 ? sl[i] * sqrtf(mss / sum) / w[i].k : 0;
    }
    // gusts wander over the lake with the wind; near the beach and its trees the air is stiller
    float gust(float x, float z, double t) const {
        float sx = sinf(windDir), sz = -cosf(windDir), m = (float)(t * wind * .55); float a = gustNoise((x - sx * m) / 23.f, (z - sz * m) / 23.f), b = gustNoise((x - sx * m * 1.3f) / 7.f + 40, (z - sz * m * 1.3f) / 7.f + 11); float n = smooth(.18f, .85f, a * .7f + b * .3f);
        return base * (.12f + 1.45f * n) * (.22f + .78f * smooth(2, 48, -z));
    }
    Wet waves(float x, float z, double t) const {
        Wet o = { 0, V(0, 0, 0) }; if (wind < .05f) return o; float A = gust(x, z, t); for (int i = 0; i < NWAVE; i++) { const Wave& q = w[i]; float p = q.k * (q.dx * x + q.dz * z) - (float)fmod(q.w * t, (double)TAU) + q.ph, s = sinf(p), c = cosf(p), a = q.a * A; o.h += a * s; o.v.x += q.dx * a * q.w * s; o.v.z += q.dz * a * q.w * s; o.v.y -= a * q.w * c; } return o;
    }
};

// Waves made by things. Pressure on the surface drives h'' = c2 lap(h + p) + b lap(h''): long waves run ahead of short ones, as in the lake
// itself (matched to deep water at 12 cm and 50 cm).
struct Ripples {
    static const int T = 32, G = T + 2, NT = 320, MAXT = 1296, UP = T + 4; static constexpr float CELL = .05f, DT = 1 / 60.f;
    struct Tile { int tx, tz; bool used; float h[G * G], v[G * G], a[G * G], b[G * G], p[G * G], m[G * G]; float top; int quiet; bool pushed; };
    std::vector<Tile> tile; std::vector<int> idx, live, freeT; std::function<float(float, float)> ground; int peak = 0;
    void init(std::function<float(float, float)> g) { tile.resize(MAXT); idx.assign(NT * NT, -1); freeT.clear(); live.clear(); for (int i = MAXT - 1; i >= 0; i--) { tile[i].used = false; freeT.push_back(i); } ground = g; }
    static float org() { return -NT * T * CELL * .5f; }
    void cellOf(float x, float z, int& cx, int& cz, float& fx, float& fz) const { float a = (x - org()) / CELL - .5f, b = (z - org()) / CELL - .5f; cx = (int)floorf(a); cz = (int)floorf(b); fx = a - cx; fz = b - cz; }
    Tile* at(int tx, int tz) { if (tx < 0 || tz < 0 || tx >= NT || tz >= NT) return 0; int i = idx[tz * NT + tx]; return i < 0 ? 0 : &tile[i]; }
    const Tile* at(int tx, int tz) const { return ((Ripples*)this)->at(tx, tz); }
    Tile* wake(int tx, int tz) {
        if (tx < 1 || tz < 1 || tx >= NT - 1 || tz >= NT - 1) return 0; if (Tile* t = at(tx, tz)) return t; if (freeT.empty()) return 0; int i = freeT.back(); freeT.pop_back(); Tile& t = tile[i]; memset(&t, 0, sizeof t); t.tx = tx; t.tz = tz; t.used = true; idx[tz * NT + tx] = i; live.push_back(i); peak = tmax(peak, (int)live.size());
        for (int z = 0; z < G; z++) for (int x = 0; x < G; x++) t.m[z * G + x] = !ground || ground(org() + (tx * T + x - .5f) * CELL, org() + (tz * T + z - .5f) * CELL) < -.004f ? 1.f : 0.f; return &t;
    }
    // vertical push on the water: newtons, spread over a few cells
    void push(float x, float z, float newton) {
        int cx, cz; float fx, fz; cellOf(x, z, cx, cz, fx, fz); static const float S = 1.05f; float w[5][5], sum = 0; for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) { float a = i - 2 - fx, b = j - 2 - fz; w[j][i] = expf(-(a * a + b * b) / (2 * S * S)); sum += w[j][i]; }
        for (int j = 0; j < 5; j++) for (int i = 0; i < 5; i++) { int gx = cx + i - 2, gz = cz + j - 2; if (gx < 0 || gz < 0) continue; Tile* t = wake(gx / T, gz / T); if (!t) continue; t->p[(gz % T + 1) * G + gx % T + 1] += w[j][i] / sum * newton / (1000 * 9.81f * CELL * CELL); t->pushed = true; }
    }
    void ghosts(float (Tile::* f)[G * G]) {
        g_pool.parallelFor((int)live.size(), [&](int k, int) { Tile& t = tile[live[k]]; float* a = t.*f; static const int D[4][2] = { { -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 } };
            for (int d = 0; d < 4; d++) { Tile* n = at(t.tx + D[d][0], t.tz + D[d][1]); const float* b = n ? n->*f : 0; for (int i = 1; i <= T; i++) { int to = d == 0 ? i * G : d == 1 ? i * G + T + 1 : d == 2 ? i : (T + 1) * G + i, from = d == 0 ? i * G + T : d == 1 ? i * G + 1 : d == 2 ? T * G + i : G + i; a[to] = b ? b[from] : 0; } } });
    }
    void step() {
        if (live.empty()) return; const float c2 = .965f, B = .0015f / (CELL * CELL), K = c2 / (CELL * CELL); int n = (int)live.size();
        g_pool.parallelFor(n, [&](int k, int) { Tile& t = tile[live[k]]; if (t.pushed) for (int i = 0; i < G * G; i++) t.h[i] += t.p[i]; }); ghosts(&Tile::h);
        g_pool.parallelFor(n, [&](int k, int) { Tile& t = tile[live[k]]; float* h = t.h, *m = t.m; for (int z = 1; z <= T; z++) for (int x = 1; x <= T; x++) { int i = z * G + x; t.b[i] = K * (m[i - 1] * (h[i - 1] - h[i]) + m[i + 1] * (h[i + 1] - h[i]) + m[i - G] * (h[i - G] - h[i]) + m[i + G] * (h[i + G] - h[i])); }
            if (t.pushed) for (int i = 0; i < G * G; i++) h[i] -= t.p[i], t.p[i] = 0; });
        for (int it = 0; it < 4; it++) { ghosts(&Tile::a); g_pool.parallelFor(n, [&](int k, int) { Tile& t = tile[live[k]]; float o[G * G]; float* a = t.a, *m = t.m; for (int z = 1; z <= T; z++) for (int x = 1; x <= T; x++) { int i = z * G + x; float s = m[i - 1] + m[i + 1] + m[i - G] + m[i + G]; o[i] = (t.b[i] + B * (m[i - 1] * a[i - 1] + m[i + 1] * a[i + 1] + m[i - G] * a[i - G] + m[i + G] * a[i + G])) / (1 + B * s); } for (int z = 1; z <= T; z++) memcpy(a + z * G + 1, o + z * G + 1, T * sizeof(float)); }); }
        ghosts(&Tile::v); const float damp = expf(-DT / 5.5f), nu = .035f;
        g_pool.parallelFor(n, [&](int k, int) { Tile& t = tile[live[k]]; float o[G * G], top = 0; float* v = t.v, *m = t.m; for (int z = 1; z <= T; z++) for (int x = 1; x <= T; x++) { int i = z * G + x; o[i] = ((v[i] + nu * (m[i - 1] * (v[i - 1] - v[i]) + m[i + 1] * (v[i + 1] - v[i]) + m[i - G] * (v[i - G] - v[i]) + m[i + G] * (v[i + G] - v[i]))) * damp + t.a[i] * DT) * m[i]; }
            for (int z = 1; z <= T; z++) for (int x = 1; x <= T; x++) { int i = z * G + x; v[i] = clampf(o[i], -4, 4); t.h[i] = clampf(t.h[i] * .9995f + v[i] * DT, -.3f, .3f); top = tmax(top, fabsf(t.h[i]) + fabsf(v[i]) * .05f); } t.top = top; t.quiet = t.pushed || top > 1.2e-4f ? 0 : t.quiet + 1; t.pushed = false; });
        for (int k = 0; k < n; k++) { Tile& t = tile[live[k]]; if (t.top < 1.5e-4f) continue; float e[4] = {}; for (int i = 1; i <= T; i++) { e[0] = tmax(e[0], fabsf(t.h[i * G + 3])); e[1] = tmax(e[1], fabsf(t.h[i * G + T - 2])); e[2] = tmax(e[2], fabsf(t.h[3 * G + i])); e[3] = tmax(e[3], fabsf(t.h[(T - 2) * G + i])); } int x = t.tx, z = t.tz; if (e[0] > 1e-4f) wake(x - 1, z); if (e[1] > 1e-4f) wake(x + 1, z); if (e[2] > 1e-4f) wake(x, z - 1); if (e[3] > 1e-4f) wake(x, z + 1); }
        for (size_t k = 0; k < live.size(); ) { Tile& t = tile[live[k]]; if (t.quiet > 20) { idx[t.tz * NT + t.tx] = -1; t.used = false; freeT.push_back(live[k]); live[k] = live.back(); live.pop_back(); } else k++; }
    }
    Wet sample(float x, float z) const {
        Wet o = { 0, V(0, 0, 0) }; if (live.empty()) return o; int cx, cz; float fx, fz; cellOf(x, z, cx, cz, fx, fz); if (cx < 0 || cz < 0 || cx >= NT * T - 1 || cz >= NT * T - 1) return o; float h[2][2], v[2][2]; for (int j = 0; j < 2; j++) for (int i = 0; i < 2; i++) { int gx = cx + i, gz = cz + j; const Tile* t = at(gx / T, gz / T); int q = (gz % T + 1) * G + gx % T + 1; h[j][i] = t ? t->h[q] : 0; v[j][i] = t ? t->v[q] : 0; }
        o.h = lerpf(lerpf(h[0][0], h[0][1], fx), lerpf(h[1][0], h[1][1], fx), fz); o.v.y = lerpf(lerpf(v[0][0], v[0][1], fx), lerpf(v[1][0], v[1][1], fx), fz); return o;
    }
    // one tile with two cells of its neighbors all round, for smooth curves in the shader
    void pack(const Tile& t, float* out) const { for (int z = -2; z < T + 2; z++) for (int x = -2; x < T + 2; x++) { float q; if (x >= 0 && z >= 0 && x < T && z < T) q = t.h[(z + 1) * G + x + 1]; else { int dx = x < 0 ? -1 : x >= T ? 1 : 0, dz = z < 0 ? -1 : z >= T ? 1 : 0; const Tile* n = at(t.tx + dx, t.tz + dz); q = n ? n->h[(z - dz * T + 1) * G + (x - dx * T) + 1] : 0; } *out++ = q; } }
};

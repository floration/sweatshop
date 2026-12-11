// world.h - the seamless map. The world is a torus: 512 m on a side, every lookup wraps,
// so there is no edge and no corner to camp in.
#pragma once
#include "base.h"

static const int   HN = 256;          // height samples per side
static const float CELL = 2.0f;       // metres per sample
static const float WORLD = HN * CELL; // 512 m

static inline float wrapPos(float a) { a = fmodf(a, WORLD); if (a < 0) a += WORLD; return a >= WORLD ? 0 : a; }
static inline float wrapDelta(float d) { return d - WORLD * floorf(d / WORLD + 0.5f); }
static inline vec3 delta(vec3 to, vec3 from) { return V(wrapDelta(to.x - from.x), to.y - from.y, wrapDelta(to.z - from.z)); }
static inline vec3 canon(vec3 p) { return V(wrapPos(p.x), p.y, wrapPos(p.z)); }

enum MeshId {
    M_PELVIS, M_TORSO, M_HEAD, M_UARM, M_LARM, M_THIGH, M_SHIN, M_CLOAK,
    M_RIFLE, M_PISTOL, M_VARM,
    M_TREE0, M_TREE1, M_TREE2, M_ROCK0, M_ROCK1, M_REEDS0, M_REEDS1, M_WALL, M_HEDGE, M_TRUCK, M_POST,
    M_COUNT
};

struct Prop {
    u8 mesh; u8 shape;      // shape: 0 none, 1 upright cylinder, 2 sphere, 3 oriented box, 4 soft (blocks sight, not bullets)
    vec3 pos; float yaw, scale, tilt;
    float r, h;             // cylinder / sphere / soft
    vec3 half;              // box half extents, centre at pos + (0,half.y,0)
    float bound;            // radius for culling
};

struct World {
    u32 seed;
    float h[HN * HN];
    std::vector<Prop> props;
    static const int BN = 32;                 // 16 m buckets
    std::vector<int> bucket[BN * BN];

    float at(int x, int z) const { return h[(z & (HN - 1)) * HN + (x & (HN - 1))]; }

    // Exactly the triangulation the GPU draws, so feet and bullets agree with the picture.
    float height(float x, float z) const {
        float gx = x / CELL, gz = z / CELL; int ix = (int)floorf(gx), iz = (int)floorf(gz);
        float fx = gx - ix, fz = gz - iz;
        float b = at(ix + 1, iz), c = at(ix, iz + 1);
        if (fx + fz <= 1) { float a = at(ix, iz); return a + (b - a) * fx + (c - a) * fz; }
        float d = at(ix + 1, iz + 1); return d + (c - d) * (1 - fx) + (b - d) * (1 - fz);
    }
    vec3 normal(float x, float z) const {
        float e = 1.0f; return norm(V(height(x - e, z) - height(x + e, z), 2 * e, height(x, z - e) - height(x, z + e)));
    }

    static float fade(float t) { return t * t * t * (t * (t * 6 - 15) + 10); }
    static float grad(u32 hsh, float x, float y) { float a = (hsh & 0xffff) * (2 * PI / 65536.0f); return cosf(a) * x + sinf(a) * y; }
    // Gradient noise on a lattice that repeats every `per` cells: this is what makes the hills tile.
    static float pnoise(float x, float y, int per, u32 sd) {
        int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy;
        int x0 = ((ix % per) + per) % per, y0 = ((iy % per) + per) % per, x1 = (x0 + 1) % per, y1 = (y0 + 1) % per;
        float u = fade(fx), v = fade(fy);
        float a = grad(hash2(x0, y0, sd), fx, fy), b = grad(hash2(x1, y0, sd), fx - 1, fy);
        float c = grad(hash2(x0, y1, sd), fx, fy - 1), d = grad(hash2(x1, y1, sd), fx - 1, fy - 1);
        return lerpf(lerpf(a, b, u), lerpf(c, d, u), v) * 1.5f;
    }

    void addProp(Prop p) {
        p.pos = canon(p.pos); int id = (int)props.size(); props.push_back(p);
        if (p.shape) { int bx = (int)(p.pos.x / 16) & (BN - 1), bz = (int)(p.pos.z / 16) & (BN - 1); bucket[bz * BN + bx].push_back(id); }
    }

    void generate(u32 s) {
        seed = s; props.clear(); for (int i = 0; i < BN * BN; i++) bucket[i].clear();
        for (int z = 0; z < HN; z++) for (int x = 0; x < HN; x++) {
            float u = x / (float)HN, v = z / (float)HN;
            // bend the domain a little (periodically) so the hills are not a regular egg box
            float wu = u + 0.035f * pnoise(u * 4, v * 4, 4, s + 11), wv = v + 0.035f * pnoise(u * 4, v * 4, 4, s + 12);
            float big = pnoise(wu * 4, wv * 4, 4, s + 1);
            float mid = pnoise(wu * 8, wv * 8, 8, s + 2);
            float sml = pnoise(u * 20, v * 20, 20, s + 3);
            float trash = pnoise(u * 64, v * 64, 64, s + 4);
            float e = big * 19.0f + mid * 10.0f + sml * 2.2f + trash * 0.35f;
            h[z * HN + x] = e;
        }
        u32 r = s * 747796405u + 2891336453u; if (!r) r = 1;
        auto place = [&](float maxSlope, float clear, vec3& out) {
            for (int k = 0; k < 40; k++) {
                float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD;
                if (normal(x, z).y < maxSlope) continue;
                vec3 p = V(x, height(x, z), z); bool ok = true;
                for (size_t i = 0; i < props.size() && ok; i++) if (props[i].shape) {
                    vec3 d = delta(props[i].pos, p); float m = clear + props[i].bound * 0.6f;
                    if (d.x * d.x + d.z * d.z < m * m) ok = false;
                }
                if (ok) { out = p; return true; }
            }
            return false;
        };
        vec3 p;
        for (int i = 0; i < 14; i++) if (place(0.96f, 5, p)) {
            Prop q = {}; q.mesh = M_TRUCK; q.shape = 3; q.pos = p - V(0, 0.15f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 1; q.half = V(1.1f, 1.05f, 2.7f); q.bound = 3.2f; addProp(q);
        }
        for (int i = 0; i < 34; i++) if (place(0.93f, 4, p)) {          // broken walls, usually two at a corner
            float yaw = rnd01(r) * 2 * PI;
            for (int k = 0; k < (rnd01(r) < 0.6f ? 2 : 1); k++) {
                Prop q = {}; q.mesh = M_WALL; q.shape = 3; float a = yaw + k * PI * 0.5f;
                vec3 o = k ? V(cosf(yaw) * 2.2f + sinf(yaw) * 2.4f, 0, sinf(yaw) * 2.2f - cosf(yaw) * 2.4f) : V(0, 0, 0);
                q.pos = p + o; q.pos.y = height(q.pos.x, q.pos.z) - 0.5f; q.yaw = a; q.scale = 1; q.half = V(2.2f, 1.15f, 0.2f); q.bound = 2.6f; addProp(q);
            }
        }
        for (int i = 0; i < 150; i++) if (place(0.80f, 3, p)) {
            Prop q = {}; q.mesh = (u8)(M_TREE0 + rnd32(r) % 3); q.shape = 1; q.pos = p - V(0, 0.15f, 0); q.yaw = rnd01(r) * 2 * PI; q.scale = 0.75f + rnd01(r) * 0.7f;
            q.r = 0.17f * q.scale; q.h = 5.5f * q.scale; q.tilt = (rnd01(r) - 0.5f) * 0.18f; q.bound = 6 * q.scale; addProp(q); props.back().bound = 6 * q.scale;
        }
        for (int i = 0; i < 170; i++) if (place(0.5f, 2, p)) {
            Prop q = {}; q.mesh = (u8)(M_ROCK0 + rnd32(r) % 2); q.shape = 2; q.scale = 0.45f + rnd01(r) * rnd01(r) * 1.7f; q.yaw = rnd01(r) * 2 * PI;
            q.pos = p + V(0, 0.1f * q.scale, 0); q.r = 0.86f * q.scale; q.bound = 1.2f * q.scale; addProp(q);
        }
        for (int i = 0; i < 40; i++) if (place(0.9f, 2, p)) {
            Prop q = {}; q.mesh = M_HEDGE; q.shape = 2; q.scale = 1; q.yaw = rnd01(r) * 2 * PI; q.pos = p + V(0, 0.45f, 0); q.r = 0.35f; q.bound = 1.3f; addProp(q);
        }
        for (int i = 0; i < 420; i++) {                                  // reed beds grow in drifts
            float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD;
            if (pnoise(x / 32, z / 32, 16, s + 9) < 0.12f || normal(x, z).y < 0.85f) continue;
            for (int k = 0; k < 3; k++) {
                float px = x + (rnd01(r) - 0.5f) * 5, pz = z + (rnd01(r) - 0.5f) * 5;
                Prop q = {}; q.mesh = (u8)(M_REEDS0 + rnd32(r) % 2); q.shape = 4; q.scale = 0.75f + rnd01(r) * 0.5f; q.yaw = rnd01(r) * 2 * PI;
                q.pos = V(px, height(px, pz) - 0.1f, pz); q.r = 1.0f * q.scale; q.h = 1.7f * q.scale; q.bound = 2.2f; addProp(q);
            }
        }
        for (int i = 0; i < 26; i++) {                                   // fence lines: leaning stakes, no collision worth the name
            float x = rnd01(r) * WORLD, z = rnd01(r) * WORLD, a = rnd01(r) * 2 * PI;
            for (int k = 0; k < 9; k++) {
                if (rnd01(r) < 0.2f) continue;
                float px = x + cosf(a) * k * 2.6f, pz = z + sinf(a) * k * 2.6f;
                Prop q = {}; q.mesh = M_POST; q.shape = 0; q.scale = 0.85f + rnd01(r) * 0.3f; q.yaw = rnd01(r) * 2 * PI; q.tilt = (rnd01(r) - 0.5f) * 0.5f;
                q.pos = V(px, height(px, pz) - 0.1f, pz); q.bound = 1.5f; addProp(q);
            }
        }
    }

    template<class F> void nearby(vec3 p, float radius, F f) const {
        int r = (int)ceilf((radius + 4) / 16), bx = (int)floorf(p.x / 16), bz = (int)floorf(p.z / 16);
        if (r > BN / 2 - 1) r = BN / 2 - 1;
        for (int z = -r; z <= r; z++) for (int x = -r; x <= r; x++) {
            const std::vector<int>& b = bucket[((bz + z) & (BN - 1)) * BN + ((bx + x) & (BN - 1))];
            for (size_t i = 0; i < b.size(); i++) f(props[b[i]]);
        }
    }

    // Segment a->a+d against one prop. Returns hit fraction or 2.
    static float hitProp(const Prop& p, vec3 a, vec3 d, bool soft) {
        vec3 o = -delta(p.pos, a);   // ray start relative to prop
        if (p.shape == 2) {
            float A = dot(d, d), B = dot(o, d), C = dot(o, o) - p.r * p.r; if (C < 0) return 0; float D = B * B - A * C;
            if (D < 0 || B > 0 || A < 1e-9f) return 2; float t = (-B - sqrtf(D)) / A; return t <= 1 ? t : 2;
        }
        if (p.shape == 1 || (p.shape == 4 && soft)) {
            float A = d.x * d.x + d.z * d.z, B = o.x * d.x + o.z * d.z, C = o.x * o.x + o.z * o.z - p.r * p.r; float t;
            if (C < 0) { if (p.shape == 4) return 2; t = 0; } else { float D = B * B - A * C; if (D < 0 || B > 0 || A < 1e-9f) return 2; t = (-B - sqrtf(D)) / A; }
            if (t > 1) return 2; float y = o.y + d.y * t; return (y >= -0.5f && y <= p.h) ? t : 2;
        }
        if (p.shape == 3) {
            float c = cosf(p.yaw), s = sinf(p.yaw);
            float O[3] = { o.x * c + o.z * s, o.y - p.half.y, -o.x * s + o.z * c }, D[3] = { d.x * c + d.z * s, d.y, -d.x * s + d.z * c }, H[3] = { p.half.x, p.half.y, p.half.z };
            float t0 = 0, t1 = 1;
            for (int i = 0; i < 3; i++) {
                if (fabsf(D[i]) < 1e-9f) { if (fabsf(O[i]) > H[i]) return 2; continue; }
                float a0 = (-H[i] - O[i]) / D[i], a1 = (H[i] - O[i]) / D[i]; if (a0 > a1) { float q = a0; a0 = a1; a1 = q; }
                t0 = tmax(t0, a0); t1 = tmin(t1, a1); if (t0 > t1) return 2;
            }
            return t0;
        }
        return 2;
    }

    // First solid thing along a->a+d (fraction, or 2). prop=-1 for ground.
    float trace(vec3 a, vec3 d, bool soft, bool* ground) const {
        float L = len(d), best = 2; if (ground) *ground = false;
        int n = tmax(1, (int)ceilf(L / 1.0f)); float prev = 0;
        for (int i = 1; i <= n; i++) {
            float t = i / (float)n; vec3 p = a + d * t;
            if (p.y < height(p.x, p.z)) {
                float lo = prev, hi = t; for (int k = 0; k < 8; k++) { float m = (lo + hi) * 0.5f; vec3 q = a + d * m; if (q.y < height(q.x, q.z)) hi = m; else lo = m; }
                best = hi; if (ground) *ground = true; break;
            }
            prev = t;
        }
        float lim = tmin(best, 1.0f); int steps = tmax(1, (int)ceilf(L * lim / 14));
        for (int i = 0; i < steps; i++) {       // walk the buckets along the segment
            vec3 s0 = a + d * (lim * i / steps), sd = d * (lim / steps); float hit = 2;
            nearby(s0 + sd * 0.5f, 8, [&](const Prop& p) { hit = tmin(hit, hitProp(p, s0, sd, soft)); });
            if (hit <= 1) { float t = lim * (i + hit) / steps; if (t < best) { best = t; if (ground) *ground = false; } break; }
        }
        return best;
    }
    bool sees(vec3 a, vec3 b) const { return trace(a, delta(b, a), true, 0) > 1; }

    // Push an upright body out of props.
    void collide(vec3& p, float rad) const {
        nearby(p, 4, [&](const Prop& q) {
            vec3 d = -delta(q.pos, p);
            if (q.shape == 1 || q.shape == 2) {
                if (q.shape == 2 && (d.y > q.r * 0.9f || d.y < -2)) return;
                float r = q.r + rad, l2 = d.x * d.x + d.z * d.z; if (l2 < r * r && l2 > 1e-6f) { float l = sqrtf(l2), k = (r - l) / l; p.x += d.x * k; p.z += d.z * k; }
            } else if (q.shape == 3) {
                if (d.y > q.half.y * 2 - 0.05f || d.y < -2) return;
                float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c, hx = q.half.x, hz = q.half.z;
                float cx = clampf(lx, -hx, hx), cz = clampf(lz, -hz, hz), ex = lx - cx, ez = lz - cz, l2 = ex * ex + ez * ez, mx = 0, mz = 0;
                if (l2 > rad * rad) return;
                if (l2 > 1e-8f) { float l = sqrtf(l2), k = (rad - l) / l; mx = ex * k; mz = ez * k; }
                else if (hx - fabsf(lx) < hz - fabsf(lz)) mx = (lx > 0 ? 1 : -1) * (hx - fabsf(lx) + rad); else mz = (lz > 0 ? 1 : -1) * (hz - fabsf(lz) + rad);
                p.x += mx * c - mz * s; p.z += mx * s + mz * c;
            }
        });
    }
    // Standing height: ground, or the top of a box / rock we are above.
    float floorAt(vec3 p) const {
        float f = height(p.x, p.z);
        nearby(p, 4, [&](const Prop& q) {
            vec3 d = -delta(q.pos, p);
            if (q.shape == 3) {
                float c = cosf(q.yaw), s = sinf(q.yaw), lx = d.x * c + d.z * s, lz = -d.x * s + d.z * c, top = q.half.y * 2;
                if (fabsf(lx) < q.half.x + 0.15f && fabsf(lz) < q.half.z + 0.15f && d.y > top - 0.25f) f = tmax(f, q.pos.y + top);
            } else if (q.shape == 2 && q.mesh != M_HEDGE) {
                float l2 = d.x * d.x + d.z * d.z; if (l2 < q.r * q.r) { float top = sqrtf(q.r * q.r - l2); if (d.y > q.r * 0.75f) f = tmax(f, q.pos.y + top); }
            }
        });
        return f;
    }
};

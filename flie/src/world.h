// world.h - the island of Flie: a 40 km square of procedural terrain (hills, farmland, a mountain range, a lake,
// a western sea and an offshore isle), six airfields, villages and forests. The ground the wheels roll on is the
// same triangle grid that is drawn, so nothing floats or sinks.
#pragma once
#include "render.h"

enum Surf { SF_GRASS, SF_RUNWAY, SF_WATER, SF_STRIP, SF_GRAVEL, SF_ROUGH };
struct Field { const char* name; float x, z, h, hdg, len; int mat; const char* blurb; };
static Field FIELDS[] = {
    { "HOME FIELD",    0, 0, 45, 0 * DEG, 1600, 3, "Your home base. A long paved runway, the workshop and the hangars." },
    { "RIDGEWAY",      7200, -6400, 262, 120 * DEG, 900, 4, "A grass strip up among the eastern hills." },
    { "SUMMIT STRIP",  9600, 6400, 1350, 40 * DEG, 560, 20, "A short gravel shelf in the mountains. Thin air, no second chances." },
    { "PORT ISLE",     -12500, 3500, 14, 80 * DEG, 1400, 3, "The harbour town on the isle, across the western sea." },
    { "LAKESIDE",      -3600, -10600, 72, 160 * DEG, 760, 4, "A meadow strip by the lake in the north." },
    { "GREYHAWK AFB",  3600, 12200, 56, 90 * DEG, 2500, 3, "The air force base in the south. Long enough for anything." },
};
static const int NFIELDS = 6;
static inline vec3 fieldDir(const Field& f) { return V(sinf(f.hdg), 0, -cosf(f.hdg)); }
static inline vec3 fieldPos(const Field& f) { return V(f.x, f.h, f.z); }

static const float WORLD = 20000, CELL = 125; static const int GN = 320;   // grid covers -WORLD..WORLD
static const float LAKE_Y = 64, LAKE_X = -5300, LAKE_Z = -8900;

struct Town { float x, z, r; int n; };
static const Town TOWNS[] = { { 1900, 1400, 420, 40 }, { 6400, -5400, 300, 22 }, { -11900, 4700, 380, 36 }, { -4300, -9700, 260, 16 }, { -2200, 6200, 380, 30 }, { 2600, -4600, 520, 55 }, { 4800, 9800, 300, 20 } };

struct World {
    std::vector<float> hgt; std::vector<Vtx> mesh;
    // ------------------------------------------------------------------ the height function (only used to fill the grid)
    float fieldBlend(float x, float z, int* which) const {
        float best = 0; for (int i = 0; i < NFIELDS; i++) { const Field& f = FIELDS[i]; vec3 d = fieldDir(f); float a = (x - f.x) * d.x + (z - f.z) * d.z, b = (x - f.x) * -d.z + (z - f.z) * d.x;
            float dd = tmax(tmax(fabsf(a) - (f.len * 0.5f + 260), fabsf(b) - 230), 0.0f); float w = 1 - smooth(0, 650, dd); if (w > best) { best = w; if (which) *which = i; } }
        return best;
    }
    float natural(float x, float z) const {
        float r = sqrtf(x * x + z * z) + (fbm(x / 6000, z / 6000, 5, 3) - 0.5f) * 5000; float land = 1 - smooth(12500, 16500, r);
        float cx = x + (fbm(z / 4000, 3.3f, 7, 4) - 0.5f) * 3600; float sea = smooth(-5200, -7600, cx);
        float hb = 30 + 260 * powf(fbm(x / 5200, z / 5200, 11, 6), 1.6f) * 1.6f;
        float dm = sqrtf((x - 10200) * (x - 10200) / 1.44f + (z - 5200) * (z - 5200)); float mt = 1 - smooth(1800, 8500, dm);
        float rn = 1 - fabsf(2 * fbm(x / 2600, z / 2600, 21, 5) - 1); float hm = mt * (700 + 1700 * rn * rn) * mt;
        float h = hb + hm; float L = land * (1 - sea); h = lerpf(-60, h, smooth(0, 1, L));
        float di = sqrtf((x + 12500) * (x + 12500) + (z - 3800) * (z - 3800)) + (fbm(x / 1500, z / 1500, 31, 3) - 0.5f) * 1200; float isl = 1 - smooth(1500, 3400, di);
        h = tmax(h, lerpf(-60, 20 + 140 * fbm(x / 1400, z / 1400, 33, 4) * smooth(1800, 600, di), isl));
        float dl = sqrtf((x - LAKE_X) * (x - LAKE_X) + (z - LAKE_Z) * (z - LAKE_Z)) + (fbm(x / 900, z / 900, 41, 3) - 0.5f) * 500; float lake = 1 - smooth(500, 1500, dl);
        h = lerpf(h, tmin(h, LAKE_Y - 8), lake);
        return h;
    }
    float raw(float x, float z) const { int fi = 0; float w = fieldBlend(x, z, &fi); float h = natural(x, z); return w > 0 ? lerpf(h, FIELDS[fi].h, w) : h; }

    // ------------------------------------------------------------------ queries
    float gridAt(int i, int j) const { i = tmax(0, tmin(GN, i)); j = tmax(0, tmin(GN, j)); return hgt[j * (GN + 1) + i]; }
    // height and normal of the drawn triangles (each cell split along the i+j diagonal)
    float height(float x, float z, vec3* nrm = 0) const {
        float gx = (x + WORLD) / CELL, gz = (z + WORLD) / CELL; if (gx < 0 || gz < 0 || gx >= GN || gz >= GN) { if (nrm) *nrm = V(0, 1, 0); return -60; }
        int i = (int)gx, j = (int)gz; float fx = gx - i, fz = gz - j; float h00 = gridAt(i, j), h10 = gridAt(i + 1, j), h01 = gridAt(i, j + 1), h11 = gridAt(i + 1, j + 1); float h;
        if (fx + fz < 1) { h = h00 + (h10 - h00) * fx + (h01 - h00) * fz; if (nrm) *nrm = norm(V(-(h10 - h00), CELL, -(h01 - h00))); }
        else { h = h11 + (h01 - h11) * (1 - fx) + (h10 - h11) * (1 - fz); if (nrm) *nrm = norm(V(-(h11 - h01), CELL, -(h11 - h10))); }
        return h;
    }
    bool inLake(float x, float z) const { float dl = sqrtf((x - LAKE_X) * (x - LAKE_X) + (z - LAKE_Z) * (z - LAKE_Z)); return dl < 2200; }
    int runwayAt(float x, float z, int* fieldOut = 0) const {   // the field whose runway (or its grass margins) is under x,z
        for (int i = 0; i < NFIELDS; i++) { const Field& f = FIELDS[i]; vec3 d = fieldDir(f); float a = (x - f.x) * d.x + (z - f.z) * d.z, b = (x - f.x) * -d.z + (z - f.z) * d.x; float hw = f.mat == 20 ? 11.0f : 15.0f;
            if (fabsf(a) < f.len * 0.5f && fabsf(b) < hw) { if (fieldOut) *fieldOut = i; return f.mat == 3 ? SF_RUNWAY : f.mat == 4 ? SF_STRIP : SF_GRAVEL; } }
        return -1;
    }
    int fieldNear(vec3 p, float pad = 120) const {   // which airfield's grounds you're standing on, -1 for none
        for (int i = 0; i < NFIELDS; i++) { const Field& f = FIELDS[i]; vec3 d = fieldDir(f); float a = (p.x - f.x) * d.x + (p.z - f.z) * d.z, b = (p.x - f.x) * -d.z + (p.z - f.z) * d.x; if (fabsf(a) < f.len * 0.5f + pad && fabsf(b) < 140 + pad * 0.5f) return i; }
        return -1;
    }
    struct Ground { float h; vec3 n; int surf; };
    Ground ground(float x, float z) const {
        Ground g; g.h = height(x, z, &g.n); int rw = runwayAt(x, z); g.surf = rw >= 0 ? rw : SF_GRASS;
        if (rw >= 0) { int fi = 0; runwayAt(x, z, &fi); g.h = FIELDS[fi].h + 0.05f; g.n = V(0, 1, 0); }
        else { float slope = 1 - g.n.y; if (slope > 0.12f || g.h > 1100) g.surf = SF_ROUGH; }
        if (g.h < 0) { g.h = 0; g.n = V(0, 1, 0); g.surf = SF_WATER; }
        else if (g.h < LAKE_Y - 0.2f && inLake(x, z)) { g.h = LAKE_Y; g.n = V(0, 1, 0); g.surf = SF_WATER; }
        return g;
    }

    // ------------------------------------------------------------------ mesh
    void push(vec3 p, vec3 n, float r, float g, float b, int m, float ex = 0) { Vtx v; v.x = p.x; v.y = p.y; v.z = p.z; v.nx = (i8)(n.x * 127); v.ny = (i8)(n.y * 127); v.nz = (i8)(n.z * 127); v.pad = (i8)(clampf(ex, -1, 1) * 127); v.r = (u8)(clampf(r, 0, 1) * 255); v.g = (u8)(clampf(g, 0, 1) * 255); v.b = (u8)(clampf(b, 0, 1) * 255); v.m = (u8)m; mesh.push_back(v); }
    void tri(vec3 a, vec3 b, vec3 c, vec3 col, int m) { vec3 n = norm(cross(b - a, c - a)); if (n.y < 0 && m != 12) n = -n; push(a, n, col.x, col.y, col.z, m); push(b, n, col.x, col.y, col.z, m); push(c, n, col.x, col.y, col.z, m); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 col, int m) { tri(a, b, c, col, m); tri(a, c, d, col, m); }
    void box(vec3 c, vec3 hs, float yaw, vec3 col, int m) {   // axis box turned by yaw, sitting with its centre at c
        vec3 ax = V(cosf(yaw), 0, sinf(yaw)), az = V(-sinf(yaw), 0, cosf(yaw)), ay = V(0, 1, 0); vec3 P[8];
        for (int k = 0; k < 8; k++) P[k] = c + ax * ((k & 1) ? hs.x : -hs.x) + ay * ((k & 2) ? hs.y : -hs.y) + az * ((k & 4) ? hs.z : -hs.z);
        int F[6][4] = { {0,2,3,1}, {4,5,7,6}, {0,1,5,4}, {2,6,7,3}, {0,4,6,2}, {1,3,7,5} };
        for (int f = 0; f < 6; f++) { if (f == 2) continue; vec3 a = P[F[f][0]], b = P[F[f][1]], cc = P[F[f][2]], d = P[F[f][3]]; vec3 n = norm(cross(b - a, cc - a)); vec3 ctr = (a + cc) * 0.5f; if (dot(n, ctr - c) < 0) n = -n;
            Vtx t[6]; vec3 q[6] = { a, b, cc, a, cc, d }; for (int k = 0; k < 6; k++) push(q[k], n, col.x, col.y, col.z, m); (void)t; }
    }
    void house(float x, float z, float yaw, float w, float d, float hgt, vec3 wall, vec3 roof, float baseY) {
        box(V(x, baseY + hgt * 0.5f - 0.5f, z), V(w * 0.5f, hgt * 0.5f + 0.5f, d * 0.5f), yaw, wall, 12);
        vec3 ax = V(cosf(yaw), 0, sinf(yaw)), az = V(-sinf(yaw), 0, cosf(yaw)); float top = baseY + hgt, rh = w * 0.38f; vec3 c = V(x, top, z);
        vec3 e0 = c - ax * (w * 0.55f) - az * (d * 0.55f), e1 = c + ax * (w * 0.55f) - az * (d * 0.55f), e2 = c + ax * (w * 0.55f) + az * (d * 0.55f), e3 = c - ax * (w * 0.55f) + az * (d * 0.55f);
        vec3 r0 = c - az * (d * 0.55f) + V(0, rh, 0), r1 = c + az * (d * 0.55f) + V(0, rh, 0);
        quad(e0, r0, r1, e3, roof, 13); quad(e1, e2, r1, r0, roof, 13);
        vec3 g0 = c - az * (d * 0.5f), g1 = c + az * (d * 0.5f);   // gable ends
        tri(g0 - ax * (w * 0.5f), g0 + ax * (w * 0.5f), g0 + V(0, rh, 0), wall, 12); tri(g1 - ax * (w * 0.5f), g1 + ax * (w * 0.5f), g1 + V(0, rh, 0), wall, 12);
    }
    void tree(vec3 p, float h, float r, vec3 col, u32 seed) {
        int n = 5; float a0 = (hash2((int)p.x, (int)p.z, seed) & 255) / 255.0f * 6.28f; vec3 top = p + V(0, h, 0); vec3 base = p + V(0, h * 0.18f, 0);
        for (int i = 0; i < n; i++) { float a = a0 + i * 2 * PI / n, b = a0 + (i + 1) * 2 * PI / n; vec3 A = base + V(cosf(a) * r, 0, sinf(a) * r), B = base + V(cosf(b) * r, 0, sinf(b) * r);
            vec3 nn = norm(V(cosf((a + b) * 0.5f), 0.55f, sinf((a + b) * 0.5f))); push(A, nn, col.x, col.y, col.z, 11); push(B, nn, col.x, col.y, col.z, 11); push(top, V(0, 1, 0), col.x * 1.1f, col.y * 1.1f, col.z * 1.1f, 11); }
        vec3 tc = V(0.3f, 0.22f, 0.14f); vec3 t0 = p + V(-0.5f, 0, 0), t1 = p + V(0.5f, 0, 0); quad(t0, t1, t1 + V(0, h * 0.2f, 0), t0 + V(0, h * 0.2f, 0), tc, 12);
    }

    void build() {
        hgt.resize((GN + 1) * (GN + 1)); for (int j = 0; j <= GN; j++) for (int i = 0; i <= GN; i++) hgt[j * (GN + 1) + i] = raw(-WORLD + i * CELL, -WORLD + j * CELL);
        mesh.clear(); mesh.reserve(900000);
        // terrain
        auto P = [&](int i, int j) { return V(-WORLD + i * CELL, gridAt(i, j), -WORLD + j * CELL); };
        auto colAt = [&](vec3 p, vec3 n, float* farm) {
            float h = p.y; float fn = fbm(p.x / 2600, p.z / 2600, 77, 4); vec3 grass = mix(V(0.34f, 0.52f, 0.2f), V(0.44f, 0.58f, 0.24f), vnoise(p.x / 1500, p.z / 1500, 3));
            vec3 c = grass; if (fn > 0.56f) c = mix(c, V(0.2f, 0.34f, 0.14f), smooth(0.56f, 0.62f, fn));
            float rock = smooth(0.82f, 0.68f, n.y); c = mix(c, V(0.47f, 0.44f, 0.4f), rock);
            c = mix(c, V(0.5f, 0.5f, 0.32f), smooth(700, 1100, h) * (1 - rock));
            c = mix(c, V(0.93f, 0.95f, 0.98f), smooth(1500, 1750, h + (vnoise(p.x / 300, p.z / 300, 9) - 0.5f) * 200) * smooth(0.55f, 0.75f, n.y));
            c = mix(c, V(0.78f, 0.72f, 0.52f), smooth(6, 1, h)); if (h < 0) c = V(0.6f, 0.56f, 0.42f);
            float fw = fieldBlend(p.x, p.z, 0); c = mix(c, V(0.38f, 0.56f, 0.22f), fw);
            float fm = fbm(p.x / 4000 + 9, p.z / 4000, 55, 3); *farm = smooth(0.45f, 0.52f, fm) * smooth(8, 20, h) * smooth(450, 300, h) * smooth(0.97f, 0.995f, n.y) * (1 - fw);
            return c; };
        std::vector<vec3> N((GN + 1) * (GN + 1)); for (int j = 0; j <= GN; j++) for (int i = 0; i <= GN; i++) N[j * (GN + 1) + i] = norm(V(gridAt(i - 1, j) - gridAt(i + 1, j), 2 * CELL, gridAt(i, j - 1) - gridAt(i, j + 1)));
        for (int j = 0; j < GN; j++) for (int i = 0; i < GN; i++) {
            int I[4][2] = { {i, j}, {i + 1, j}, {i, j + 1}, {i + 1, j + 1} }; vec3 p[4], n[4], c[4]; float fm[4];
            for (int k = 0; k < 4; k++) { p[k] = P(I[k][0], I[k][1]); n[k] = N[I[k][1] * (GN + 1) + I[k][0]]; c[k] = colAt(p[k], n[k], &fm[k]); }
            int T[2][3] = { {0, 2, 1}, {1, 2, 3} };
            for (int t = 0; t < 2; t++) { if (p[T[t][0]].y < -2 && p[T[t][1]].y < -2 && p[T[t][2]].y < -2) continue; for (int k = 0; k < 3; k++) { int q = T[t][k]; push(p[q], n[q], c[q].x, c[q].y, c[q].z, 1, fm[q]); } }
        }
        // the sea, with the depth in red so the shallows show; then a wide skirt out to the horizon
        { int S = 160; float cs = 2 * WORLD / S; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { vec3 p[4]; float d[4]; bool any = false;
            for (int k = 0; k < 4; k++) { float x = -WORLD + (i + (k & 1)) * cs, z = -WORLD + (j + (k >> 1)) * cs; float h = height(x, z); d[k] = clampf(-h / 60, 0, 1); if (h < 1) any = true; p[k] = V(x, 0, z); }
            if (!any) continue; int T[6] = { 0, 2, 1, 1, 2, 3 }; for (int k = 0; k < 6; k++) push(p[T[k]], V(0, 1, 0), d[T[k]], 0, 0, 2); }
          float R0 = WORLD, R1 = 90000; vec3 A[4] = { V(-R1, 0, -R1), V(R1, 0, -R1), V(R1, 0, R1), V(-R1, 0, R1) }, B[4] = { V(-R0, 0, -R0), V(R0, 0, -R0), V(R0, 0, R0), V(-R0, 0, R0) };
          for (int k = 0; k < 4; k++) { int l = (k + 1) & 3; vec3 q[6] = { A[k], A[l], B[l], A[k], B[l], B[k] }; for (int m = 0; m < 6; m++) push(q[m], V(0, 1, 0), 1, 0, 0, 2); } }
        // the lake
        { int S = 36; float r = 2300; for (int j = 0; j < S; j++) for (int i = 0; i < S; i++) { vec3 p[4]; float d[4]; bool any = false;
            for (int k = 0; k < 4; k++) { float x = LAKE_X - r + (i + (k & 1)) * (2 * r / S), z = LAKE_Z - r + (j + (k >> 1)) * (2 * r / S); float h = height(x, z); d[k] = clampf((LAKE_Y - h) / 60, 0, 1); if (h < LAKE_Y + 1) any = true; p[k] = V(x, LAKE_Y, z); }
            if (!any) continue; int T[6] = { 0, 2, 1, 1, 2, 3 }; for (int k = 0; k < 6; k++) push(p[T[k]], V(0, 1, 0), d[T[k]], 0, 0, 2); } }
        // airfields: runway, apron, hangars, tower
        u32 rs = 99;
        for (int fi = 0; fi < NFIELDS; fi++) { const Field& f = FIELDS[fi]; vec3 d = fieldDir(f), s = V(-d.z, 0, d.x), c = fieldPos(f) + V(0, 0.06f, 0); float hl = f.len * 0.5f, hw = f.mat == 20 ? 11.0f : 15.0f; float lb = f.len / 2550.0f;
            vec3 q[4] = { c - d * hl - s * hw, c + d * hl - s * hw, c + d * hl + s * hw, c - d * hl + s * hw }; float uv[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} }; int T[6] = { 0, 1, 2, 0, 2, 3 };
            for (int k = 0; k < 6; k++) push(q[T[k]], V(0, 1, 0), uv[T[k]][0], uv[T[k]][1], lb, f.mat);
            float yaw = atan2f(d.z, d.x); bool big = f.mat == 3; int nh = big ? 3 : 1; vec3 apC = c + s * (hw + 70) - d * (hl * 0.35f);
            if (big) { vec3 a0 = apC - d * 110 - s * 50, a1 = apC + d * 110 - s * 50, a2 = apC + d * 110 + s * 30, a3 = apC - d * 110 + s * 30; vec3 aq[6] = { a0, a1, a2, a0, a2, a3 }; for (int k = 0; k < 6; k++) push(aq[k] + V(0, 0.02f, 0), V(0, 1, 0), 0.62f, 0.62f, 0.6f, 17);
                vec3 t0 = apC - s * 50 - d * 70, t1 = apC - s * 50 + d * 70, t2 = apC - s * 22 + d * 70, t3 = apC - s * 22 - d * 70; vec3 tq[6] = { t0, t1, t2, t0, t2, t3 }; (void)tq; }
            for (int k = 0; k < nh; k++) { vec3 hc = apC + s * 55 + d * ((k - (nh - 1) * 0.5f) * 70); house(hc.x, hc.z, yaw, 34, 50, 11, V(0.62f, 0.6f, 0.52f), V(0.36f, 0.4f, 0.36f), f.h); }
            if (big) { vec3 tc = apC + d * 140 + s * 20; box(V(tc.x, f.h + 9, tc.z), V(4, 9, 4), yaw, V(0.85f, 0.83f, 0.78f), 12); box(V(tc.x, f.h + 20, tc.z), V(5.5f, 2.2f, 5.5f), yaw, V(0.25f, 0.35f, 0.4f), 10); box(V(tc.x, f.h + 22.6f, tc.z), V(6, 0.4f, 6), yaw, V(0.4f, 0.4f, 0.4f), 12); }
            else { vec3 hc = c + s * (hw + 60); house(hc.x, hc.z, yaw, 18, 22, 6, V(0.55f, 0.42f, 0.3f), V(0.3f, 0.3f, 0.32f), f.h); }
            // corner markers
            for (int e = -1; e <= 1; e += 2) for (int sd = -1; sd <= 1; sd += 2) { vec3 m = c + d * (hl * e) + s * ((hw + 3) * sd); box(V(m.x, f.h + 0.5f, m.z), V(0.9f, 0.5f, 0.9f), yaw, V(0.95f, 0.45f, 0.1f), 5); }
        }
        // villages
        for (const Town& t : TOWNS) { for (int k = 0; k < t.n; k++) { float a = rnd01(rs) * 6.28f, r = sqrtf(rnd01(rs)) * t.r; float x = t.x + cosf(a) * r, z = t.z + sinf(a) * r; vec3 n; float h = height(x, z, &n);
            if (h < 3 || n.y < 0.95f || fieldBlend(x, z, 0) > 0.05f) continue; float yaw = (rnd01(rs) < 0.5f ? 0 : PI / 2) + (rnd01(rs) - 0.5f) * 0.3f; float w = 7 + rnd01(rs) * 5, d = 9 + rnd01(rs) * 8, hh = 4 + rnd01(rs) * 4;
            vec3 walls[4] = { V(0.92f, 0.88f, 0.78f), V(0.78f, 0.5f, 0.38f), V(0.95f, 0.95f, 0.92f), V(0.7f, 0.68f, 0.6f) }, roofs[4] = { V(0.62f, 0.24f, 0.18f), V(0.3f, 0.3f, 0.34f), V(0.48f, 0.3f, 0.2f), V(0.66f, 0.36f, 0.22f) };
            house(x, z, yaw, w, d, hh, walls[rnd32(rs) & 3], roofs[rnd32(rs) & 3], h - 0.5f); }
            vec3 n; float h = height(t.x, t.z, &n); if (h > 3 && fieldBlend(t.x, t.z, 0) < 0.05f) { box(V(t.x + 30, h + 12, t.z), V(3, 12, 3), 0, V(0.8f, 0.78f, 0.72f), 12); house(t.x + 30, t.z + 14, 0, 9, 20, 9, V(0.8f, 0.78f, 0.72f), V(0.3f, 0.3f, 0.34f), h); } }
        // forests
        int nt = 0; float tg = 85;
        for (float z = -WORLD; z < WORLD && nt < 16000; z += tg) for (float x = -WORLD; x < WORLD && nt < 16000; x += tg) {
            float fn = fbm(x / 2600, z / 2600, 77, 4); if (fn < 0.57f) continue; float jx = x + (hashf((int)x, (int)z, 5) - 0.5f) * tg, jz = z + (hashf((int)x, (int)z, 6) - 0.5f) * tg;
            vec3 n; float h = height(jx, jz, &n); if (h < 6 || h > 1250 || n.y < 0.86f || fieldBlend(jx, jz, 0) > 0.01f || (h < LAKE_Y + 2 && inLake(jx, jz))) continue;
            bool town = false; for (const Town& t : TOWNS) if ((jx - t.x) * (jx - t.x) + (jz - t.z) * (jz - t.z) < (t.r + 60) * (t.r + 60)) town = true; if (town) continue;
            float s = 0.8f + hashf((int)jx, (int)jz, 7) * 0.6f; vec3 col = h > 800 ? V(0.16f, 0.3f, 0.2f) : mix(V(0.16f, 0.36f, 0.14f), V(0.26f, 0.42f, 0.16f), hashf((int)jx, (int)jz, 8));
            tree(V(jx, h - 0.5f, jz), 15 * s, 4.5f * s, col, 3); nt++;
            if (hashf((int)jx, (int)jz, 9) < 0.5f) { float ox = jx + 22, oz = jz + 14; float h2 = height(ox, oz); if (h2 > 6) { tree(V(ox, h2 - 0.5f, oz), 12 * s, 4 * s, col, 4); nt++; } }
        }
        LOG("world: %d verts, %d trees", (int)mesh.size(), nt);
    }
};

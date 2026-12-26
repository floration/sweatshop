// yard.h - the training ground: a pitch with two goals, a row of pads with other surfaces, and ramps, stairs, poles and walls.
// Nothing but boxes, capsules, cones and spheres. The same shapes are what the ball hits, what throws shadows and what is drawn.
#pragma once
#include "ball.h"
#include "render.h"

typedef std::vector<Vtx> Mesh;
static inline u8 b8(float x) { return (u8)(clampf(x, 0, 1) * 255 + 0.5f); }
static inline Vtx vtx(vec3 p, vec3 uv, vec3 c, int m, vec3 n) { Vtx v = { p.x, p.y, p.z, uv.x, uv.y, uv.z, b8(c.x), b8(c.y), b8(c.z), (u8)m, (i8)(n.x * 127), (i8)(n.y * 127), (i8)(n.z * 127), 0 }; return v; }
static void quad(Mesh& o, vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m, float u = 1, float v = 1) { Vtx A = vtx(a, V(0, 0, 0), col, m, n), B = vtx(b, V(u, 0, 0), col, m, n), C = vtx(c, V(u, v, 0), col, m, n), E = vtx(d, V(0, v, 0), col, m, n); o.push_back(A); o.push_back(B); o.push_back(C); o.push_back(A); o.push_back(C); o.push_back(E); }
// h: half sizes along the axes. uv: texture squares per meter
static void box(Mesh& o, vec3 c, const vec3* ax, vec3 h, vec3 col, int m = M_FLAT, float uv = 1) {
    const float hh[3] = { h.x, h.y, h.z };
    for (int k = 0; k < 3; k++) for (int s = -1; s <= 1; s += 2) { int a = k == 0 ? 2 : 0, b = k == 1 ? 2 : 1;      // upright faces keep v pointing up
        vec3 n = ax[k] * (float)s, f = c + n * hh[k], x = ax[a] * hh[a], y = ax[b] * hh[b]; quad(o, f - x - y, f + x - y, f + x + y, f - x + y, n, col, m, 2 * hh[a] * uv, 2 * hh[b] * uv); }
}
static void axesFor(vec3 up, vec3* ax) { ax[1] = up; ax[0] = norm(cross(fabsf(up.y) < 0.9f ? V(0, 1, 0) : V(0, 0, 1), up)); ax[2] = cross(ax[0], up); }
// a cylinder or a cone between two points
static void tube(Mesh& o, vec3 a, vec3 b, float ra, float rb, vec3 col, int seg = 8, int m = M_FLAT, bool caps = true) {
    vec3 ax[3]; axesFor(norm(b - a), ax); float L = len(b - a), slope = (ra - rb) / tmax(L, 1e-4f); vec3 p[2], q[2];
    for (int i = 0; i <= seg; i++) { float t = i * 2 * PI / seg; vec3 d = ax[0] * cosf(t) + ax[2] * sinf(t), n = norm(d + ax[1] * slope); p[1] = a + d * ra; q[1] = b + d * rb;
        if (i) { static vec3 pn; float t0 = (i - 1) * 2 * PI / seg; pn = norm(ax[0] * cosf(t0) + ax[2] * sinf(t0) + ax[1] * slope); Vtx A = vtx(p[0], V(0, 0, 0), col, m, pn), B = vtx(p[1], V(1, 0, 0), col, m, n), C = vtx(q[1], V(1, 1, 0), col, m, n), E = vtx(q[0], V(0, 1, 0), col, m, pn);
            o.push_back(A); o.push_back(B); o.push_back(C); o.push_back(A); o.push_back(C); o.push_back(E);
            if (caps) { if (rb > 0.001f) { o.push_back(vtx(b, V(0, 0, 0), col, m, ax[1])); o.push_back(vtx(q[0], V(0, 0, 0), col, m, ax[1])); o.push_back(vtx(q[1], V(0, 0, 0), col, m, ax[1])); } if (ra > 0.001f) { o.push_back(vtx(a, V(0, 0, 0), col, m, -ax[1])); o.push_back(vtx(p[0], V(0, 0, 0), col, m, -ax[1])); o.push_back(vtx(p[1], V(0, 0, 0), col, m, -ax[1])); } } }
        p[0] = p[1]; q[0] = q[1]; }
}
// a sphere. at: takes a direction on the unit sphere to its place in the world, nrm: to its normal
template<class AT, class NR> static void sphere(Mesh& o, AT at, NR nrm, vec3 col, int m, int seg = 14, int rows = 9) {
    auto P = [&](int i, int j) { float a = i * 2 * PI / seg, e = j * PI / rows; vec3 d = V(sinf(e) * cosf(a), cosf(e), sinf(e) * sinf(a)); return vtx(at(d), d, col, m, nrm(d)); };
    for (int j = 0; j < rows; j++) for (int i = 0; i < seg; i++) { Vtx a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1); if (j) { o.push_back(a); o.push_back(b); o.push_back(c); } if (j < rows - 1) { o.push_back(a); o.push_back(c); o.push_back(d); } }
}

// ------------------------------------------------------------------ the ground
struct Patch { int x0, z0, x1, z1, surf; float r, g, b; };
static const float GOAL_Z = 45, GOAL_W = 3.66f, GOAL_H = 2.44f, YARD_X = 70, YARD_Z = 60;
static const Patch PADS[] = {      // the first one that holds a place wins, whatever is left is asphalt
    { -34, -50, 34, 50, SF_GRASS, 0.31f, 0.52f, 0.22f },
    { 38, -48, 66, -34, SF_CONCRETE, 0.66f, 0.65f, 0.62f }, { 38, -32, 66, -18, SF_ICE, 0.72f, 0.86f, 0.94f }, { 38, -16, 66, -2, SF_SAND, 0.86f, 0.74f, 0.48f },
    { 38, 0, 66, 14, SF_MUD, 0.40f, 0.28f, 0.19f }, { 38, 16, 66, 30, SF_RUBBER, 0.72f, 0.27f, 0.22f }, { 38, 32, 66, 46, SF_WOOD, 0.74f, 0.53f, 0.31f } };
static const int NPADS = sizeof PADS / sizeof PADS[0];
static int padAt(double x, double z) { for (int i = 0; i < NPADS; i++) if (x >= PADS[i].x0 && x < PADS[i].x1 && z >= PADS[i].z0 && z < PADS[i].z1) return i; return -1; }
static int yardSurf(double x, double z) { int i = padAt(x, z); return i < 0 ? SF_CONCRETE : PADS[i].surf; }

struct Station { const char* name; float x, z, yaw; int level; };
static const Station STATIONS[] = { { "PITCH", 0, 24, 0, 0 }, { "SLALOM", -44, -20, 0, 0 }, { "RAMPS", -48, 6, 0, 0 }, { "KICK WALL", -52, 36, PI, 0 }, { "SURFACES", 52, -54, PI, 0 }, { "THREE BALLS", 0, 4, PI / 2, 0 }, { "PARK FIELD", 0, 8.5f, 0, 1 } };
static const int NSTATIONS = sizeof STATIONS / sizeof STATIONS[0];

struct Yard {
    static Shape& addBox(Phys& W, vec3 c, vec3 h, int surf, vec3 col, int mat = M_FLAT, float uv = 1, float pitch = 0, float yaw = 0) {
        Shape s; memset(&s, 0, sizeof s); s.type = SH_BOX; s.c = D(c); s.h = D(h); float cy = cosf(yaw), sy = sinf(yaw), cp = cosf(pitch), sp = sinf(pitch);
        s.ax[0] = D(V(cy, 0, -sy)); s.ax[2] = D(V(sy * cp, -sp, cy * cp)); s.ax[1] = cross(s.ax[2], s.ax[0]); s.bound = len(s.h); s.surf = surf; s.col[0] = col.x; s.col[1] = col.y; s.col[2] = col.z; s.mat = mat; s.uv = uv; s.solid = s.shadow = true; W.shapes.push_back(s); return W.shapes.back();
    }
    static Shape& addPost(Phys& W, vec3 a, vec3 b, float r, int surf, vec3 col) {
        Shape s; memset(&s, 0, sizeof s); s.type = SH_CAPSULE; s.c = D((a + b) * 0.5f); vec3 ax[3]; axesFor(norm(b - a), ax); for (int i = 0; i < 3; i++) s.ax[i] = D(ax[i]); s.h = D(0, len(b - a) / 2, 0); s.r = r; s.bound = s.h.y + r; s.surf = surf; s.col[0] = col.x; s.col[1] = col.y; s.col[2] = col.z; s.solid = s.shadow = true; W.shapes.push_back(s); return W.shapes.back();
    }
    static void build(Phys& W) {
        W.shapes.clear(); W.groundAt = yardSurf; const vec3 white = V(0.93f, 0.93f, 0.90f), brick = V(0.66f, 0.38f, 0.30f), grey = V(0.62f, 0.62f, 0.60f), orange = V(0.95f, 0.50f, 0.14f), blue = V(0.24f, 0.42f, 0.70f), yellow = V(0.93f, 0.76f, 0.22f);
        // the wall around it all
        for (int s = -1; s <= 1; s += 2) { addBox(W, V(s * (YARD_X + 0.5f), 1.7f, 0), V(0.5f, 1.7f, YARD_Z + 1), SF_CONCRETE, V(0.72f, 0.70f, 0.64f), M_BRICK, 0.8f); addBox(W, V(0, 1.7f, s * (YARD_Z + 0.5f)), V(YARD_X, 1.7f, 0.5f), SF_CONCRETE, V(0.72f, 0.70f, 0.64f), M_BRICK, 0.8f); }
        for (int s = -1; s <= 1; s += 2) {      // goals
            float z = s * (GOAL_Z + 0.06f), back = 1.9f; addPost(W, V(-GOAL_W, 0, z), V(-GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white); addPost(W, V(GOAL_W, 0, z), V(GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white); addPost(W, V(-GOAL_W, GOAL_H, z), V(GOAL_W, GOAL_H, z), 0.06f, SF_METAL, white);
            addBox(W, V(0, GOAL_H / 2, z + s * back), V(GOAL_W, GOAL_H / 2, 0.02f), SF_NET, white, M_NET, 6).shadow = false; addBox(W, V(0, GOAL_H, z + s * back / 2), V(GOAL_W, 0.02f, back / 2), SF_NET, white, M_NET, 6).shadow = false;
            for (int k = -1; k <= 1; k += 2) addBox(W, V(k * GOAL_W, GOAL_H / 2, z + s * back / 2), V(0.02f, GOAL_H / 2, back / 2), SF_NET, white, M_NET, 6).shadow = false; }
        for (int i = 0; i < 9; i++) addPost(W, V(-44 + (i & 1 ? 0.35f : -0.35f), 0, -24 - i * 2.4f), V(-44 + (i & 1 ? 0.35f : -0.35f), 1.5f, -24 - i * 2.4f), 0.04f, SF_RUBBER, i & 1 ? orange : yellow);
        for (int i = 0; i < 5; i++) addPost(W, V(-56, 0, -26 - i * 4.0f), V(-56, 1.5f, -26 - i * 4.0f), 0.04f, SF_RUBBER, blue);
        // ramps: a gentle one, one up to a platform with stairs on the far side, a steep one
        const float A = 14 * PI / 180, L = 3; addBox(W, V(-48, L * sinf(A) - 0.1f * cosf(A), -4), V(2, 0.1f, L), SF_WOOD, V(0.74f, 0.53f, 0.31f), M_PLANKS, 2, A);
        const float top = 2 * L * sinf(A); addBox(W, V(-48, top / 2, -4 - L * cosf(A) - 2), V(2, top / 2, 2), SF_CONCRETE, grey, M_SPECK); for (int i = 0; i < 6; i++) { float h = top * (6 - i) / 7; addBox(W, V(-48, h / 2, -4 - L * cosf(A) - 4.2f - i * 0.4f), V(2, h / 2, 0.2f), SF_CONCRETE, grey, M_SPECK); }
        const float B = 30 * PI / 180; addBox(W, V(-56, 1.5f * sinf(B) - 0.1f * cosf(B), -4), V(2, 0.1f, 1.5f), SF_WOOD, V(0.74f, 0.53f, 0.31f), M_PLANKS, 2, B);
        for (int i = 0; i < 3; i++) addBox(W, V(-62, 0.05f + i * 0.05f, -8 + i * 3.0f), V(1.6f, 0.05f + i * 0.05f, 0.25f), SF_CONCRETE, yellow);
        addBox(W, V(-52, 1.5f, 47), V(7, 1.5f, 0.3f), SF_CONCRETE, brick, M_BRICK, 2); addBox(W, V(-62, 1, 42), V(0.2f, 1, 3), SF_WOOD, V(0.70f, 0.50f, 0.30f), M_PLANKS, 2, 0, 0.6f);
        for (int i = 1; i < NPADS; i++) { const Patch& p = PADS[i]; addBox(W, V(66.4f, 0.75f, (p.z0 + p.z1) * 0.5f), V(0.2f, 0.75f, 4), p.surf, V(p.r, p.g, p.b) * 0.9f, i == 1 ? M_SPECK : p.surf == SF_WOOD ? M_PLANKS : M_FLAT, 2); }
    }
    static void shapes(const Phys& W, Mesh& o) { for (const Shape& s : W.shapes) { if (s.mat < 0) continue; vec3 c = V(s.col[0], s.col[1], s.col[2]); vec3 ax[3] = { F(s.ax[0]), F(s.ax[1]), F(s.ax[2]) }; if (s.type == SH_BOX) box(o, F(s.c), ax, F(s.h), c, s.mat, s.uv); else { vec3 h = ax[1] * (float)s.h.y; tube(o, F(s.c) - h, F(s.c) + h, (float)s.r, (float)s.r, c, 8); } } }
    static void mesh(const Phys& W, Mesh& o) {
        for (int z = (int)-YARD_Z; z < (int)YARD_Z; z += 2) for (int x = (int)-YARD_X; x < (int)YARD_X; x += 2) { int i = padAt(x + 1, z + 1); vec3 c = i < 0 ? V(0.42f, 0.42f, 0.44f) : V(PADS[i].r, PADS[i].g, PADS[i].b); int m = i < 0 ? M_SPECK : PADS[i].surf == SF_GRASS ? M_PITCH : PADS[i].surf == SF_WOOD ? M_PLANKS : PADS[i].surf == SF_RUBBER ? M_CHECK : PADS[i].surf == SF_ICE ? M_FLAT : M_SPECK;
            float X = (float)x, Z = (float)z; Vtx q[4]; const int e[4][2] = { { 0, 0 }, { 2, 0 }, { 2, 2 }, { 0, 2 } }; for (int k = 0; k < 4; k++) q[k] = vtx(V(X + e[k][0], 0, Z + e[k][1]), V(X + e[k][0], Z + e[k][1], 0), c, m, V(0, 1, 0)); o.push_back(q[0]); o.push_back(q[1]); o.push_back(q[2]); o.push_back(q[0]); o.push_back(q[2]); o.push_back(q[3]); }
        shapes(W, o);
        // big plain things behind the wall, so there is something to steer by
        const vec3 X[3] = { V(1, 0, 0), V(0, 1, 0), V(0, 0, 1) }; for (int z = -400; z < 400; z += 20) for (int x = -410; x < 410; x += 20) { if (x >= -70 && x < 70 && z >= -60 && z < 60) continue; float a = (float)x, b = (float)z; quad(o, V(a, 0, b), V(a + 20, 0, b), V(a + 20, 0, b + 20), V(a, 0, b + 20), V(0, 1, 0), V(0.50f, 0.55f, 0.36f), M_FLAT); }      // in tiles and never under the yard: snapping bends a huge one right up through the grass
        u32 r = 77; for (int i = 0; i < 46; i++) { float a = i * 2 * PI / 46 + rnd01(r) * 0.1f, d = 105 + rnd01(r) * 60; vec3 p = V(cosf(a) * d * 1.1f, 0, sinf(a) * d); float k = rnd01(r); int t = (int)(rnd01(r) * 4);
            if (t == 0) tube(o, p, p + V(0, 14 + k * 20, 0), 6 + k * 6, 0, V(0.36f, 0.50f + k * 0.1f, 0.30f), 6); else if (t == 1) { float R = 5 + k * 6; vec3 q = p + V(0, R * 0.8f, 0); sphere(o, [&](vec3 n) { return q + n * R; }, [](vec3 n) { return n; }, V(0.44f, 0.56f, 0.32f), M_FLAT, 8, 5); }
            else if (t == 2) { float h = 5 + k * 13; box(o, p + V(0, h, 0), X, V(5 + k * 3, h, 6), V(0.72f, 0.66f, 0.58f), M_CHECK, 0.25f); } else tube(o, p, p + V(0, 8 + k * 16, 0), 4, 4, V(0.62f, 0.58f, 0.60f), 8); }
    }
    static void casters(const Phys& W, std::vector<Caster>& o) {
        for (const Shape& s : W.shapes) { if (!s.shadow) continue; Caster k; memset(&k, 0, sizeof k); auto put = [](float* f, d3 a, double w) { f[0] = (float)a.x; f[1] = (float)a.y; f[2] = (float)a.z; f[3] = (float)w; };
            if (s.type == SH_BOX) { put(k.a, s.c, 0); put(k.b, s.ax[0] * (1 / s.h.x), 1); put(k.c, s.ax[1] * (1 / s.h.y), 0); put(k.d, s.ax[2] * (1 / s.h.z), 0); } else { d3 h = s.ax[1] * s.h.y; put(k.a, s.c - h, s.r); k.b[3] = 2; put(k.c, s.c + h, 0); }
            o.push_back(k); }
    }
    // ---- for the player: how high the floor is here, and being pushed out of things
    static float floorAt(const Phys& W, vec3 p, float reach) {
        float best = 0; for (const Shape& s : W.shapes) { if (s.type != SH_BOX || !s.solid || s.ax[1].y < 0.6) continue; d3 o = D(p) - s.c; if (fabs(o.x) > s.bound || fabs(o.z) > s.bound) continue; double h = s.c.y + (s.h.y - o.x * s.ax[1].x - o.z * s.ax[1].z) / s.ax[1].y; d3 q = D(p.x, h, p.z) - s.c; if (fabs(dot(q, s.ax[0])) > s.h.x + 1e-6 || fabs(dot(q, s.ax[2])) > s.h.z + 1e-6) continue; if (h <= p.y + reach && h > best) best = (float)h; } return best;
    }
    static void pushOut(const Phys& W, vec3& p, vec3& v, float r) {
        for (int it = 0; it < 3; it++) for (const Shape& s : W.shapes) { if (!s.solid || (s.type == SH_BOX && s.ax[1].y > 0.99 && s.c.y + s.h.y <= p.y + 0.42)) continue; for (float h : { 0.55f, 1.1f, 1.6f }) { d3 q = D(p.x, p.y + h, p.z), o = q - s.c; double far = s.bound + r; if (dot(o, o) > far * far) continue; d3 n; double d = Phys::distTo(s, q, n) - r; if (d >= 0) continue; vec3 m = V((float)n.x, 0, (float)n.z); float l = len(m); if (l < 0.3f) continue; m = m * (1 / l); p += m * (float)-d; float vn = dot(v, m); if (vn < 0) v = v - m * vn; } }
    }
};

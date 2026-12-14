// scene.h - turning the battle into triangles: the field below, the war table in front of you, and the smoke between.
#pragma once
#include "models.h"
#include "sim.h"

struct BiomeLook { vec3 grass, grass2, dirt, rock, sand, water, sky0, sky1, fog, tree, tree2; float fogNear, fogFar; };
static BiomeLook biomeOf(int b) {
    BiomeLook B_;
    switch (b) {
    default: B_ = { hex(0x5a8a3a), hex(0x6f9a44), hex(0x7a6040), hex(0x7d7a74), hex(0xc8b47a), hex(0x2f5f7a), hex(0x5b86b8), hex(0xb8cde0), hex(0xa9bccc), hex(0x2f5a28), hex(0x3c6c30), 120, 330 }; break;
    case B_ARID: B_ = { hex(0xa89858), hex(0xb8a466), hex(0x9a7a50), hex(0x9a8670), hex(0xd8c088), hex(0x3a6a80), hex(0x6a9ac8), hex(0xe8d8b0), hex(0xd8c8a0), hex(0x5a6a30), hex(0x6a7a3a), 120, 340 }; break;
    case B_WINTER: B_ = { hex(0xdde4ea), hex(0xc8d2da), hex(0x8a8078), hex(0x7a7e84), hex(0xd8dce0), hex(0x3a5a6e), hex(0x8a9aaa), hex(0xd8dee4), hex(0xc8d0d8), hex(0x2a4a3a), hex(0x34543e), 90, 280 }; break;
    case B_AUTUMN: B_ = { hex(0x7a8a3a), hex(0x8a8a40), hex(0x6a4a30), hex(0x7a746c), hex(0xb8a070), hex(0x3a5a6a), hex(0x7a8aa0), hex(0xd8c0a0), hex(0xb8a898), hex(0xa8502a), hex(0xc8802a), 100, 300 }; break;
    case B_STEPPE: B_ = { hex(0x9a9a50), hex(0xa8a85a), hex(0x8a7048), hex(0x8a8070), hex(0xc8b070), hex(0x3a6a7a), hex(0x6890c0), hex(0xd8e0d8), hex(0xc0c8b8), hex(0x4a6a30), hex(0x5a7a3a), 130, 360 }; break;
    case B_MUD: B_ = { hex(0x5a5038), hex(0x655a40), hex(0x4a3a28), hex(0x5a5650), hex(0x7a6a50), hex(0x3a4a48), hex(0x6a6a6a), hex(0x9a9690), hex(0x8a8680), hex(0x2a2a20), hex(0x3a3628), 70, 240 }; break;
    case B_MARS: B_ = { hex(0xa85a38), hex(0xb86a40), hex(0x7a3a24), hex(0x8a5040), hex(0xc88050), hex(0x6a4a50), hex(0xc89070), hex(0xe8b890), hex(0xd8a080), hex(0x6a3a2a), hex(0x7a4a30), 110, 320 }; break;
    }
    return B_;
}

struct Fx { vec3 p, v; float life, max, size; vec3 col; int kind; };   // 0 smoke, 1 flash, 2 debris, 3 blood, 4 fire, 5 spark
struct Scorch { float x, z, r; };

struct Cam { vec3 eye, f, r, u; float fov, aspect; mat4 vp; int vx, vy, vw, vh; };
static Cam makeCam(vec3 eye, vec3 at, float fov, int vx, int vy, int vw, int vh, float zn, float zf) {
    Cam c; c.eye = eye; c.f = norm(at - eye); c.r = norm(cross(c.f, V(0, 1, 0))); c.u = cross(c.r, c.f); c.fov = fov; c.aspect = vw / (float)tmax(1, vh); c.vx = vx; c.vy = vy; c.vw = vw; c.vh = vh;
    c.vp = mmul(perspective(fov, c.aspect, zn, zf), lookAt(eye, at, V(0, 1, 0))); return c;
}
static vec3 camRay(const Cam& c, float sx, float sy) { float nx = (sx - c.vx) / c.vw * 2 - 1, ny = (sy - c.vy) / c.vh * 2 - 1; float th = tanf(c.fov * 0.5f); return norm(c.f + c.r * (nx * th * c.aspect) - c.u * (ny * th)); }
static bool camProject(const Cam& c, vec3 p, float& sx, float& sy) {
    const float* m = c.vp.m; float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15];
    if (w < 0.01f) return false; sx = c.vx + (x / w * 0.5f + 0.5f) * c.vw; sy = c.vy + (y / w * 0.5f + 0.5f) * c.vh; return true;
}
static bool inView(const Cam& c, vec3 p, float margin) { const float* m = c.vp.m; float x = m[0] * p.x + m[4] * p.y + m[8] * p.z + m[12], y = m[1] * p.x + m[5] * p.y + m[9] * p.z + m[13], w = m[3] * p.x + m[7] * p.y + m[11] * p.z + m[15]; if (w < -margin) return false; float lim = w * 1.1f + margin; return fabsf(x) < lim && fabsf(y) < lim; }

static const float TS = 0.01f;   // the table map is 1:100
static vec3 tableP(float x, float z, float y = 0) { return V((x - 120) * TS, y, (z - 120) * TS); }

struct Scene {
    std::vector<Vtx> terrain, props, water, paper; std::vector<vec3> terrBase; std::vector<float> terrVis; std::vector<float> paperBaseC; int paperStyle;
    std::vector<Fx> fx; std::vector<Scorch> scorch; BiomeLook bio; u32 builtSeed; int me;
    Draw D;

    vec3 terrCol(const Map& m, int i, int j) const {
        // colour of the ground at grid vertex (i,j): average of the four cells around it
        vec3 s = V(0, 0, 0); int c = 0;
        for (int a = -1; a <= 0; a++) for (int b = -1; b <= 0; b++) { int x = i + a, y = j + b; if (x < 0 || y < 0 || x >= GN || y >= GN) continue; vec3 k;
            switch (m.t[x][y]) { case T_FOREST: k = bio.grass * 0.7f; break; case T_WATER: k = bio.dirt * 0.6f; break; case T_FORD: k = mix(bio.sand, bio.water, 0.4f); break; case T_MARSH: k = mix(bio.grass, bio.dirt, 0.6f) * 0.8f; break;
                case T_ROAD: k = mix(bio.dirt, bio.sand, 0.4f); break; case T_ROCK: k = bio.rock; break; case T_SAND: k = bio.sand; break; case T_VILLAGE: k = mix(bio.dirt, bio.grass, 0.3f); break; case T_BRIDGE: k = bio.dirt; break; case T_TRENCH: k = bio.dirt * 0.75f; break; case T_CRATER: k = bio.dirt * 0.7f; break;
                default: k = hashf(x, y, 77) < 0.5f ? bio.grass : bio.grass2; }
            s = s + k; c++; }
        return s * (1.0f / tmax(1, c));
    }
    void build(const Battle& b, int viewer) {
        const Map& m = b.map; bio = biomeOf(m.biome); me = viewer; builtSeed = m.seed; terrain.clear(); props.clear(); water.clear(); paper.clear(); fx.clear(); scorch.clear();
        Mesh M; M.o = &terrain;
        // ground: one quad per cell, flat-shaded, coloured per vertex
        auto P = [&](int i, int j) { return V(i * CELL, m.h[i][j], j * CELL); };
        terrBase.clear(); terrVis.clear();
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) {
            vec3 a = P(i, j), b2 = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
            vec3 ca = terrCol(m, i, j), cb = terrCol(m, i + 1, j), cc = terrCol(m, i + 1, j + 1), cd = terrCol(m, i, j + 1);
            float mat = (m.t[i][j] == T_ROCK) ? 4 : (m.t[i][j] == T_ROAD || m.t[i][j] == T_TRENCH || m.t[i][j] == T_CRATER || m.t[i][j] == T_SAND) ? 3 : 2;
            vec3 n1 = norm(cross(c - a, b2 - a)), n2 = norm(cross(d - a, c - a));
            M.v(a, n1, ca, mat); M.v(b2, n1, cb, mat); M.v(c, n1, cc, mat); M.v(a, n2, ca, mat); M.v(c, n2, cc, mat); M.v(d, n2, cd, mat);
        }
        for (auto& v : terrain) terrBase.push_back(V(v.c[0], v.c[1], v.c[2]));
        // water sheets
        Mesh W; W.o = &water;
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { u8 t = m.t[i][j]; if (t != T_WATER && t != T_FORD) continue; float y = cellH(m, i, j) + (t == T_FORD ? 0.15f : 0.35f); float x0 = i * CELL, z0 = j * CELL; vec3 col = t == T_FORD ? mix(bio.water, bio.sand, 0.3f) : bio.water; W.quad(V(x0, y, z0), V(x0 + CELL, y, z0), V(x0 + CELL, y, z0 + CELL), V(x0, y, z0 + CELL), V(0, 1, 0), col, 0.5f); }
        // trees, houses, rocks, trench works
        Mesh Pm; Pm.o = &props; u32 rs = m.seed ^ 0xabcdef; if (!rs) rs = 3;
        bool conifer = m.biome == B_WINTER || m.biome == B_TEMPERATE; bool palm = m.biome == B_ARID;
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) {
            u8 t = m.t[i][j]; float cx = (i + 0.5f) * CELL, cz = (j + 0.5f) * CELL;
            if (t == T_FOREST) { int n = 2; for (int k = 0; k < n; k++) { float x = cx + (hashf(i, j * 7 + k, 1) - 0.5f) * CELL * 0.9f, z = cz + (hashf(i * 3 + k, j, 2) - 0.5f) * CELL * 0.9f; float y = m.height(x, z); float s = 0.8f + hashf(i, j, k + 3) * 0.6f; vec3 tc = hashf(i, j, k) < 0.5f ? bio.tree : bio.tree2;
                Pm.cyl(V(x, y, z), 0.25f * s, 1.6f * s, 5, bio.dirt * 0.6f, bio.dirt * 0.55f, 0, 5);
                if (palm) { Pm.cyl(V(x, y + 1.6f * s, z), 0.18f * s, 2.0f * s, 5, bio.dirt * 0.6f, bio.dirt * 0.6f, 0, 5); for (int f = 0; f < 5; f++) { float a = f * 1.26f + k; vec3 o = V(x, y + 3.6f * s, z); Pm.tri(o, o + V(cosf(a) * 2.2f * s, -0.9f * s, sinf(a) * 2.2f * s), o + V(cosf(a + 0.35f) * 1.6f * s, -0.2f * s, sinf(a + 0.35f) * 1.6f * s), V(0, 1, 0), tc, 6); } }
                else if (conifer && hashf(i, j, 9 + k) < 0.7f) { Pm.cyl(V(x, y + 1.0f * s, z), 1.6f * s, 2.6f * s, 6, tc, tc, k, 6, 0.0f); Pm.cyl(V(x, y + 2.6f * s, z), 1.2f * s, 2.2f * s, 6, tc * 1.1f, tc * 1.1f, k + 0.5f, 6, 0.0f); }
                else Pm.gem(V(x, y + 2.6f * s, z), 1.7f * s, 1.6f * s, 1.0f * s, 6, tc, k, 6);
            } }
            else if (t == T_VILLAGE && hashf(i, j, 11) < 0.45f) { float y = cellH(m, i, j); float w = 1.6f + hashf(i, j, 12) * 1.2f, d = 1.4f + hashf(i, j, 13) * 1.0f, h = 1.8f + hashf(i, j, 14); float rot = hashf(i, j, 15) < 0.5f ? 0 : 1;
                vec3 wall = m.biome == B_ARID ? hex(0xd8c8a0) : hex(0xc8bca0), roof = m.biome == B_ARID ? hex(0xb89870) : hex(0x8a4a30); if (rot) std::swap(w, d);
                Pm.tex = 4; Pm.box(V(cx - w, y - 0.5f, cz - d), V(cx + w, y + h, cz + d), wall, wall, 1, 0.8f); Pm.tex = 0;
                float rh = 1.2f; if (w > d) { Pm.quad(V(cx - w - .2f, y + h, cz - d - .2f), V(cx + w + .2f, y + h, cz - d - .2f), V(cx + w + .2f, y + h + rh, cz), V(cx - w - .2f, y + h + rh, cz), V(0, 0.7f, -0.7f), roof, 5); Pm.quad(V(cx - w - .2f, y + h, cz + d + .2f), V(cx + w + .2f, y + h, cz + d + .2f), V(cx + w + .2f, y + h + rh, cz), V(cx - w - .2f, y + h + rh, cz), V(0, 0.7f, 0.7f), roof * 0.9f, 5); Pm.tri(V(cx - w, y + h, cz - d), V(cx - w, y + h, cz + d), V(cx - w, y + h + rh, cz), V(-1, 0, 0), wall, 1); Pm.tri(V(cx + w, y + h, cz - d), V(cx + w, y + h, cz + d), V(cx + w, y + h + rh, cz), V(1, 0, 0), wall, 1); }
                else { Pm.quad(V(cx - w - .2f, y + h, cz - d - .2f), V(cx - w - .2f, y + h, cz + d + .2f), V(cx, y + h + rh, cz + d + .2f), V(cx, y + h + rh, cz - d - .2f), V(-0.7f, 0.7f, 0), roof, 5); Pm.quad(V(cx + w + .2f, y + h, cz - d - .2f), V(cx + w + .2f, y + h, cz + d + .2f), V(cx, y + h + rh, cz + d + .2f), V(cx, y + h + rh, cz - d - .2f), V(0.7f, 0.7f, 0), roof * 0.9f, 5); Pm.tri(V(cx - w, y + h, cz - d), V(cx + w, y + h, cz - d), V(cx, y + h + rh, cz - d), V(0, 0, -1), wall, 1); Pm.tri(V(cx - w, y + h, cz + d), V(cx + w, y + h, cz + d), V(cx, y + h + rh, cz + d), V(0, 0, 1), wall, 1); }
            }
            else if (t == T_ROCK && hashf(i, j, 21) < 0.6f) { float y = cellH(m, i, j); float s = 1.2f + hashf(i, j, 22) * 2.2f; Pm.gem(V(cx, y + s * 0.3f, cz), s, s * 1.4f, s * 0.6f, 5, bio.rock * (0.85f + 0.2f * hashf(i, j, 23)), hashf(i, j, 24) * 6, 4); }
            else if (t == T_TRENCH) { float y = cellH(m, i, j); for (int k = 0; k < 3; k++) { float x = cx + (k - 1) * 0.8f, z = cz + (hashf(i, j, k) - 0.5f); Pm.cube(V(x, y + 0.3f, z), 0.4f, 0.2f, 0.25f, hex(0x8a7a5a), 7); } if (hashf(i, j, 31) < 0.3f) { Pm.cyl(V(cx + 1, y, cz + 1.2f), 0.05f, 1.0f, 4, hex(0x4a3a2a), hex(0x4a3a2a)); } }
            else if (t == T_CRATER && hashf(i, j, 41) < 0.25f) { float y = cellH(m, i, j); Pm.cyl(V(cx, y, cz), 0.3f, 1.4f, 4, hex(0x3a2a1a), hex(0x3a2a1a), 0, 5, 0.1f); }
            else if (t == T_BRIDGE) { float y = tmax(cellH(m, i, j), 0.0f) + 0.6f; float x0 = i * CELL, z0 = j * CELL; Pm.tex = 5; Pm.box(V(x0, y - 0.3f, z0), V(x0 + CELL, y, z0 + CELL), hex(0x7a5a38), hex(0x5a4028)); Pm.tex = 0; }
            else if ((t == T_GRASS) && hashf(i, j, 51) < 0.02f) { float y = cellH(m, i, j); Pm.gem(V(cx, y + 0.3f, cz), 0.8f, 0.7f, 0.3f, 5, bio.rock, hashf(i, j, 52) * 6, 4); }
        }
        buildPaper(b);
    }
    // the map on the war table: the same grid flattened, terrain drawn in ink
    void buildPaper(const Battle& b) {
        const Map& m = b.map; paper.clear(); paperBaseC.clear(); int era = b.era[me]; paperStyle = ERAS[era].tableStyle; Mesh M; M.o = &paper;
        vec3 base = paperStyle == 0 ? hex(0xb89a72) : paperStyle == 1 ? hex(0xd8c49a) : paperStyle == 2 ? hex(0xe4dcc4) : hex(0x061418);
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) {
            u8 t = m.t[i][j]; vec3 c = base;
            if (paperStyle < 3) { switch (t) { case T_FOREST: c = mix(base, hex(0x7a9a5a), 0.35f); break; case T_WATER: c = mix(base, hex(0x6a9ac8), 0.55f); break; case T_FORD: c = mix(base, hex(0x8ab0d0), 0.4f); break; case T_MARSH: c = mix(base, hex(0x8a9a6a), 0.3f); break; case T_ROAD: c = mix(base, hex(0xa06a40), 0.45f); break; case T_ROCK: c = mix(base, hex(0x8a8070), 0.4f); break; case T_VILLAGE: c = mix(base, hex(0xa09080), 0.3f); break; case T_BRIDGE: c = mix(base, hex(0x6a4a30), 0.6f); break; case T_TRENCH: c = mix(base, hex(0x6a4a30), 0.3f); break; case T_SAND: c = mix(base, hex(0xe0c890), 0.2f); break; }
                float h = cellH(m, i, j); c = c * (0.92f + 0.012f * h); }
            else { switch (t) { case T_FOREST: c = base + V(0, 0.05f, 0.02f); break; case T_WATER: case T_FORD: c = base + V(0, 0.03f, 0.1f); break; case T_ROAD: c = base + V(0.05f, 0.04f, 0.02f); break; } }
            float x0 = (i * CELL - 120) * TS, z0 = (j * CELL - 120) * TS, x1 = ((i + 1) * CELL - 120) * TS, z1 = ((j + 1) * CELL - 120) * TS; float y = 0.004f;
            auto vv = [&](float x, float z, int a, int bb) { Vtx v = { { x, y, z }, { m.h[a][bb], (float)t, (float)paperStyle }, { c.x, c.y, c.z, 8 } }; paper.push_back(v); paperBaseC.push_back(1); };
            vv(x0, z0, i, j); vv(x1, z0, i + 1, j); vv(x1, z1, i + 1, j + 1); vv(x0, z0, i, j); vv(x1, z1, i + 1, j + 1); vv(x0, z1, i, j + 1);
        }
        for (size_t k = 0; k < paper.size(); k++) paperBaseC[k] = 0;   // (unused: base colours are kept in the vertex)
        paperCol.resize(paper.size() * 3); for (size_t k = 0; k < paper.size(); k++) { paperCol[k * 3] = paper[k].c[0]; paperCol[k * 3 + 1] = paper[k].c[1]; paperCol[k * 3 + 2] = paper[k].c[2]; }
    }
    std::vector<float> paperCol;
    // darken what we cannot see right now, on the field and on the map
    void applyFog(const Battle& b, bool all) {
        const u8* vis = b.vis[me]; size_t k = 0;
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float f = (all || vis[i * GN + j]) ? 1.0f : 0.58f; for (int q = 0; q < 6; q++, k++) { terrain[k].c[0] = terrBase[k].x * f; terrain[k].c[1] = terrBase[k].y * f; terrain[k].c[2] = terrBase[k].z * f; } }
        k = 0; float pf = paperStyle == 3 ? 0.5f : 0.86f;
        for (int i = 0; i < GN; i++) for (int j = 0; j < GN; j++) { float f = (all || vis[i * GN + j]) ? 1.0f : pf; for (int q = 0; q < 6; q++, k++) { paper[k].c[0] = paperCol[k * 3] * f; paper[k].c[1] = paperCol[k * 3 + 1] * f; paper[k].c[2] = paperCol[k * 3 + 2] * f; } }
    }

    // ---- effects
    void add(vec3 p, vec3 v, float life, float size, vec3 col, int kind) { if (fx.size() > 3500) return; Fx f = { p, v, life, life, size, col, kind }; fx.push_back(f); }
    void stepFx(float dt, const Map& m) {
        for (auto& f : fx) {
            f.life -= dt; f.p = f.p + f.v * dt;
            if (f.kind == 0) { f.v = f.v * (1 - dt * 0.8f); f.v.y += dt * 0.3f; f.size += dt * 0.9f; }
            else if (f.kind == 2 || f.kind == 3) { f.v.y -= 18 * dt; float gy = m.height(f.p.x, f.p.z); if (f.p.y < gy) { f.p.y = gy; f.v = V(0, 0, 0); } }
            else if (f.kind == 4) { f.v.y += dt * 2; f.size *= 1 - dt * 0.8f; }
        }
        size_t w = 0; for (size_t i = 0; i < fx.size(); i++) if (fx[i].life > 0) fx[w++] = fx[i]; fx.resize(w);
    }
    void explosion(vec3 p, float r, u32& rs, bool dirt, int proj) {
        int n = (int)tmin(30.0f, 6 + r * 4);
        vec3 fc = proj == P_LASER ? V(0.5f, 0.9f, 1.0f) : proj == P_PLASMA ? V(1.0f, 0.5f, 0.9f) : proj == P_RAIL ? V(0.6f, 0.8f, 1.0f) : V(1.0f, 0.7f, 0.3f);
        add(p + V(0, r * 0.3f, 0), V(0, 0, 0), 0.25f, r * 1.2f, fc, 1);
        for (int i = 0; i < n; i++) { float a = rnd01(rs) * 2 * PI, u = rnd01(rs); vec3 d = V(cosf(a) * u, 0.6f + rnd01(rs), sinf(a) * u); add(p + V(0, 0.4f, 0), d * (r * 2.5f), 1.2f + rnd01(rs), 0.12f + r * 0.04f, dirt ? bio.dirt * 0.8f : V(0.3f, 0.3f, 0.3f), 2); }
        for (int i = 0; i < n / 2; i++) { float a = rnd01(rs) * 2 * PI; add(p + V(cosf(a) * r * 0.3f, r * 0.2f, sinf(a) * r * 0.3f), V(cosf(a) * 0.6f, 1.0f + rnd01(rs), sinf(a) * 0.6f), 3 + rnd01(rs) * 3, r * 0.4f + 0.4f, V(0.25f, 0.24f, 0.22f), 0); }
        for (int i = 0; i < n / 3; i++) add(p + V(rndr(rs, -r, r) * 0.4f, r * 0.2f, rndr(rs, -r, r) * 0.4f), V(rndr(rs, -1, 1), 2 + rnd01(rs) * 2, rndr(rs, -1, 1)), 0.5f + rnd01(rs) * 0.4f, r * 0.35f + 0.2f, fc, 4);
        if (r > 1.5f && scorch.size() < 300) { Scorch s = { p.x, p.z, r * 0.8f }; scorch.push_back(s); }
    }
};

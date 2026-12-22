// world.h - every place in the game lives in one voxel grid, sealed off from the others. Only doors connect them.
#pragma once
#include "base.h"

static const int NX = 512, NY = 64, NZ = 256;
enum Blk : u8 { AIR, PLANK, PAPER, WAINS, PLASTER, VOIDST, BRICK, ASH, BONEB, RUG, TILE, LAMP, REDLAMP, PALELAMP, WINDOW, GRASS, GATE, GRATE, PAPER2, HUSH, EMBER, SLABV, SLABP, CANDLET,
    INVIS = 30, FLAT = 40, EMIS = 41, LODGER = 42, INK = 43, GLOWC = 44 };   // from 40 up: only used by things that are not blocks
static inline bool isLamp(u8 b) { return b == LAMP || b == REDLAMP || b == PALELAMP || b == WINDOW; }
static inline bool opaque(u8 b) { return b && b != HUSH && b != EMBER && b != SLABV && b != SLABP && b != INVIS; }

struct VV { vec3 p; u32 n; u32 col; u32 light; u32 type; };
static inline u32 packN(vec3 n) { auto k = [](float v) { return (u32)(u8)(int8_t)(clampf(v, -1, 1) * 127); }; return k(n.x) | k(n.y) << 8 | k(n.z) << 16; }

enum RoomId { R_BED, R_HH, R_KIT, R_LAND, R_LOOP, R_NARROW, R_G1, R_G2, R_G3, R_DOLL, R_MAZE, R_CELLAR, R_UNDER, R_UNHOUSE, R_L1, R_L2, R_FBED, R_EYE, R_BEHIND, R_FIRST, R_N };
struct Light { vec3 p, c; float r; };
struct Room { const char* name; int x0, y0, z0, sx, sy, sz; vec3 amb, fog; float dens; int sky; int step; float killY; vec3 spawn; float spawnYaw; std::vector<Light> lights; std::vector<VV> mesh[2]; int meshVer; };

enum DoorId { D_BED_H, D_BED_W, D_HH_F, D_HH_R, D_HH_B, D_HH_K, D_HH_C, D_HH_S, D_KIT_D, D_KIT_P, D_LA_BR, D_LA_H, D_LA_S, D_LA_L, D_LA_HI, D_LA_CO, D_LO_X, D_LO_A, D_LO_B, D_LO_N, D_NA_E, D_NA_X,
    D_G1_D, D_G1_X, D_G2_D, D_G2_X, D_G3_D, D_G3_X, D_DO_E, D_DO_M, D_DO_O, D_MA_W, D_MA_O, D_CE_T, D_U0, D_U8 = D_U0 + 8, D_U_BACK, D_U_H, D_UH_D, D_L1_I, D_L1_O, D_L2_I, D_L2_O, D_FB_D, D_EYE, D_BEH, D_FIRST, D_N };
// c is the bottom centre of the opening; dir is the way the front faces (0 -z, 1 +x, 2 +z, 3 -x). own is the door whose leaf hangs here.
struct Door { bool exists; int room; vec3 c; int dir; float w, h; int link, own; float open; bool want, arch, noLeaf, hidden; int style; int cx, cy, cz, cw; };
static inline vec3 dirN(int d) { static const float X[4] = { 0, 1, 0, -1 }, Z[4] = { -1, 0, 1, 0 }; return V(X[d & 3], 0, Z[d & 3]); }

struct World {
    std::vector<u8> blk, lig; std::vector<u32> occ; bool occDirty = true; Room rooms[R_N]; Door doors[D_N];
    std::vector<std::string> marks[R_N]; int markY[R_N];
    static size_t ix(int x, int y, int z) { return ((size_t)y * NZ + z) * NX + x; }
    static bool in(int x, int y, int z) { return x >= 0 && y >= 0 && z >= 0 && x < NX && y < NY && z < NZ; }
    u8 get(int x, int y, int z) const { return in(x, y, z) ? blk[ix(x, y, z)] : (u8)AIR; }
    void set(int x, int y, int z, u8 b) { if (!in(x, y, z)) return; size_t i = ix(x, y, z); blk[i] = b; u32 m = 1u << (i & 31); bool o = (opaque(b) || b == EMBER) && !isLamp(b); if (o) occ[i >> 5] |= m; else occ[i >> 5] &= ~m; occDirty = true; }
    void put(int r, int x, int y, int z, u8 b) { Room& q = rooms[r]; if (x < 0 || y < 0 || z < 0 || x >= q.sx || y >= q.sy || z >= q.sz) return; set(q.x0 + x, q.y0 + y, q.z0 + z, b); }
    void fill(int r, int x0, int y0, int z0, int x1, int y1, int z1, u8 b) { for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) put(r, x, y, z, b); }
    vec3 at(int r, float x, float y, float z) const { const Room& q = rooms[r]; return V(q.x0 + x, q.y0 + y, q.z0 + z); }

    // ---- places are packed into the grid like shelves
    int shX = 2, shZ = 2, shD = 0;
    Room& room(int r, const char* name, int sx, int sy, int sz, vec3 amb, vec3 fog, float dens, int step, int sky = 0) {
        if (shX + sx + 2 > NX) { shX = 2; shZ += shD + 2; shD = 0; } Room& q = rooms[r]; q.name = name; q.x0 = shX; q.y0 = 1; q.z0 = shZ; q.sx = sx; q.sy = sy; q.sz = sz; shX += sx + 2; shD = tmax(shD, sz);
        if (shZ + sz + 2 > NZ || sy + 2 > NY) fatal("world grid is full at %s", name);
        q.amb = amb; q.fog = fog; q.dens = dens; q.sky = sky; q.step = step; q.killY = -100; q.meshVer = 0; q.spawn = V(0, 0, 0); q.spawnYaw = 0; return q;
    }
    // a room from a floor plan: '#' and capitals are wall, everything else is floor
    void plan(int r, const char* name, std::vector<std::string> rows, int H, u8 wall, u8 base, u8 floor, u8 ceil, vec3 amb, vec3 fog, float dens, int step, int depth = 0) {
        int sx = (int)rows[0].size(), sz = (int)rows.size(); room(r, name, sx, depth + H + 2, sz, amb, fog, dens, step); marks[r] = rows; markY[r] = depth + 1;
        for (int z = 0; z < sz; z++) { if ((int)rows[z].size() != sx) fatal("bad plan %s row %d", name, z);
            for (int x = 0; x < sx; x++) { char c = rows[z][x]; bool w = c == '#' || (c >= 'A' && c <= 'Z');
                for (int y = 0; y < depth + H + 2; y++) put(r, x, y, z, w ? (y == depth && c != '#' ? floor : y == depth + 1 ? base : wall) : (y == depth ? floor : (y == depth + H + 1 ? ceil : (y < depth ? wall : (u8)AIR)))); } }
    }
    bool mark(int r, char c, vec3& out) const { int n = 0; vec3 s = V(0, 0, 0); for (size_t z = 0; z < marks[r].size(); z++) for (size_t x = 0; x < marks[r][z].size(); x++) if (marks[r][z][x] == c) { s += V(x + 0.5f, 0, z + 0.5f); n++; } if (!n) return false; s = s * (1.0f / n); out = at(r, s.x, (float)markY[r], s.z); return true; }
    vec3 mk(int r, char c) const { vec3 p = V(0, 0, 0); if (!mark(r, c, p)) fatal("no mark %c in %s", c, rooms[r].name); return p; }

    // opening in the wall: lx,ly,lz is its lowest cell, w cells wide along the wall
    void doorAt(int id, int r, int lx, int ly, int lz, int dir, int w, int h, int style, bool arch = false) {
        Door& d = doors[id]; d = Door(); d.exists = true; d.room = r; d.dir = dir; d.w = (float)w; d.h = (float)h; d.link = -1; d.own = id; d.style = style; d.arch = arch; d.open = arch ? 1.0f : 0.0f; d.cx = lx; d.cy = ly; d.cz = lz; d.cw = w;
        bool ax = dir == 0 || dir == 2; d.c = at(r, lx + (ax ? w * 0.5f : 0.5f), (float)ly, lz + (ax ? 0.5f : w * 0.5f)); carve(id, AIR);
    }
    void carve(int id, u8 b) { Door& d = doors[id]; bool ax = d.dir == 0 || d.dir == 2; for (int i = 0; i < d.cw; i++) for (int y = 0; y < (int)d.h; y++) put(d.room, d.cx + (ax ? i : 0), d.cy + y, d.cz + (ax ? 0 : i), b); }
    void doorMark(int id, int r, char c, int h, int style, bool arch = false) {
        int x0 = -1, z0 = 0, n = 0; auto& m = marks[r]; for (int z = 0; z < (int)m.size(); z++) for (int x = 0; x < (int)m[z].size(); x++) if (m[z][x] == c) { if (!n) { x0 = x; z0 = z; } n++; }
        if (!n) fatal("no door %c in %s", c, rooms[r].name);
        auto fl = [&](int x, int z) { if (z < 0 || x < 0 || z >= (int)m.size() || x >= (int)m[0].size()) return false; char k = m[z][x]; return k != '#' && !(k >= 'A' && k <= 'Z'); };
        int dir = fl(x0, z0 - 1) ? 0 : fl(x0 + 1, z0) ? 1 : fl(x0, z0 + 1) ? 2 : 3; doorAt(id, r, x0, markY[r], z0, dir, n, h, style, arch);
    }
    // a doorway standing on its own: a frame one block thick with a solid back
    void standing(int id, int r, int lx, int ly, int lz, int dir, int w, int h, int style, u8 b) {
        bool ax = dir == 0 || dir == 2; vec3 n = dirN(dir); int bx = -(int)n.x, bz = -(int)n.z;
        for (int i = -1; i <= w; i++) for (int y = 0; y <= h; y++) for (int k = 0; k < 2; k++) put(r, lx + (ax ? i : 0) + bx * k, ly + y, lz + (ax ? 0 : i) + bz * k, b);
        for (int i = -1; i <= w; i++) for (int k = 0; k < 2; k++) put(r, lx + (ax ? i : 0) + bx * k, ly - 1, lz + (ax ? 0 : i) + bz * k, b);
        doorAt(id, r, lx, ly, lz, dir, w, h, style);
    }
    void pair(int a, int b) { if (doors[a].w != doors[b].w || doors[a].h != doors[b].h) fatal("door sizes differ: %d %d", a, b); doors[a].link = b; doors[b].link = a; doors[a].own = doors[b].own = a; }
    // carry a point or a direction through a doorway
    vec3 through(int a, int b, vec3 p, bool isDir = false) const {
        const Door &A = doors[a], &B = doors[b]; vec3 q = isDir ? p : p - A.c, nA = dirN(A.dir), rA = dirN(A.dir + 1), nB = dirN(B.dir), rB = dirN(B.dir + 1);
        vec3 o = rB * -dot(q, rA) + nB * -dot(q, nA) + V(0, q.y, 0); return isDir ? o : o + B.c;
    }
    float turn(int a, int b) const { return (doors[b].dir - doors[a].dir) * PI * 0.5f + PI; }

    // ---- line of sight through blocks
    bool los(vec3 a, vec3 b, bool lampsBlock = false) const {
        vec3 d = b - a; int c[3] = { ifloor(a.x), ifloor(a.y), ifloor(a.z) }, e[3] = { ifloor(b.x), ifloor(b.y), ifloor(b.z) }, st[3]; float t[3], inv[3]; const float* A = &a.x; const float* D = &d.x;
        for (int i = 0; i < 3; i++) { st[i] = D[i] > 0 ? 1 : -1; inv[i] = 1 / tmax(fabsf(D[i]), 1e-6f); t[i] = (D[i] > 0 ? c[i] + 1 - A[i] : A[i] - c[i]) * inv[i]; }
        for (int k = 0; k < 200; k++) { if (c[0] == e[0] && c[1] == e[1] && c[2] == e[2]) return true; int i = t[0] < t[1] ? (t[0] < t[2] ? 0 : 2) : (t[1] < t[2] ? 1 : 2); if (t[i] > 1) return true; c[i] += st[i]; t[i] += inv[i];
            u8 q = get(c[0], c[1], c[2]); if (opaque(q) && (lampsBlock || !isLamp(q))) return false; }
        return true;
    }
    static u32 li(vec3 c, float a) { return rgba(c.x * 0.5f, c.y * 0.5f, c.z * 0.5f, a); }
    vec3 lightCell(int x, int y, int z) const { if (!in(x, y, z)) return V(0, 0, 0); const u8* p = &lig[ix(x, y, z) * 3]; return V(p[0] / 127.0f, p[1] / 127.0f, p[2] / 127.0f); }
    vec3 lightAt(vec3 p) const { int x = ifloor(p.x), y = ifloor(p.y), z = ifloor(p.z); if (!opaque(get(x, y, z))) return lightCell(x, y, z);
        vec3 s = V(0, 0, 0); int n = 0; static const int O[6][3] = { {0,1,0},{1,0,0},{-1,0,0},{0,0,1},{0,0,-1},{0,-1,0} }; for (auto& o : O) if (!opaque(get(x + o[0], y + o[1], z + o[2]))) { s += lightCell(x + o[0], y + o[1], z + o[2]); n++; } return n ? s * (1.0f / n) : s; }

    void bake(int r) {
        Room& q = rooms[r]; std::vector<Light> L = q.lights; size_t n = (size_t)q.sx * q.sy * q.sz; std::vector<vec3> buf(n, V(0, 0, 0)), tmp; auto id = [&](int x, int y, int z) { return ((size_t)y * q.sz + z) * q.sx + x; };
        for (int y = 0; y < q.sy; y++) for (int z = 0; z < q.sz; z++) for (int x = 0; x < q.sx; x++) { u8 b = get(q.x0 + x, q.y0 + y, q.z0 + z); if (!isLamp(b)) continue; Light l; l.p = at(r, x + 0.5f, y + 0.5f, z + 0.5f);
            if (b == LAMP) { l.c = V(0.74f, 0.43f, 0.18f); l.r = 8; } else if (b == REDLAMP) { l.c = V(1.1f, 0.09f, 0.06f); l.r = 9; } else if (b == PALELAMP) { l.c = V(0.30f, 0.50f, 0.62f); l.r = 9; } else { l.c = V(0.10f, 0.15f, 0.25f); l.r = 7; } L.push_back(l); }
        for (auto& l : L) { int x0 = tmax(0, ifloor(l.p.x - l.r) - q.x0), x1 = tmin(q.sx - 1, ifloor(l.p.x + l.r) - q.x0), y0 = tmax(0, ifloor(l.p.y - l.r) - q.y0), y1 = tmin(q.sy - 1, ifloor(l.p.y + l.r) - q.y0), z0 = tmax(0, ifloor(l.p.z - l.r) - q.z0), z1 = tmin(q.sz - 1, ifloor(l.p.z + l.r) - q.z0);
            for (int y = y0; y <= y1; y++) for (int z = z0; z <= z1; z++) for (int x = x0; x <= x1; x++) { if (opaque(get(q.x0 + x, q.y0 + y, q.z0 + z))) continue; vec3 c = at(r, x + 0.5f, y + 0.5f, z + 0.5f); float d = len(c - l.p); if (d >= l.r || !los(c, l.p)) continue; float k = 1 - d / l.r; buf[id(x, y, z)] += l.c * (k * k * 1.6f / (1 + d * d * 0.06f)); } }
        if (n < 60000) for (int it = 0; it < 3; it++) { tmp = buf; for (int y = 1; y < q.sy - 1; y++) for (int z = 1; z < q.sz - 1; z++) for (int x = 1; x < q.sx - 1; x++) { if (opaque(get(q.x0 + x, q.y0 + y, q.z0 + z))) continue; vec3 s = tmp[id(x - 1, y, z)] + tmp[id(x + 1, y, z)] + tmp[id(x, y - 1, z)] + tmp[id(x, y + 1, z)] + tmp[id(x, y, z - 1)] + tmp[id(x, y, z + 1)]; buf[id(x, y, z)] = tmp[id(x, y, z)] * 0.78f + s * 0.055f; } }
        for (int y = 0; y < q.sy; y++) for (int z = 0; z < q.sz; z++) for (int x = 0; x < q.sx; x++) { vec3 c = buf[id(x, y, z)] + q.amb; u8* p = &lig[ix(q.x0 + x, q.y0 + y, q.z0 + z) * 3]; p[0] = (u8)clampf(c.x * 127, 0, 255); p[1] = (u8)clampf(c.y * 127, 0, 255); p[2] = (u8)clampf(c.z * 127, 0, 255); }
    }
    void mesh(int r) {
        Room& q = rooms[r]; q.mesh[0].clear(); q.mesh[1].clear(); q.meshVer++;
        for (int y = 0; y < q.sy; y++) for (int z = 0; z < q.sz; z++) for (int x = 0; x < q.sx; x++) {
            int g[3] = { q.x0 + x, q.y0 + y, q.z0 + z }; u8 b = get(g[0], g[1], g[2]); if (!b || b == INVIS) continue; bool ghost = b == HUSH || b == EMBER, slab = b == SLABV || b == SLABP; int lo[3] = { x, y, z }, sz[3] = { q.sx, q.sy, q.sz };
            for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
                if (lo[a] + s < 0 || lo[a] + s >= sz[a]) continue; int c[3] = { g[0], g[1], g[2] }; c[a] += s; u8 nb = get(c[0], c[1], c[2]); bool top = a == 1 && s > 0; if (opaque(nb) && !(slab && top)) continue; if (ghost && nb == b) continue; if (slab && nb == b && a != 1) continue;
                if (slab && top) c[1] = g[1];
                int u = (a + 1) % 3, v = (a + 2) % 3; VV k[4]; float aos[4];
                for (int i = 0; i < 4; i++) { int cu = i & 1, cv = i >> 1; int o1[3] = { c[0], c[1], c[2] }, o2[3], o3[3]; memcpy(o2, o1, sizeof o1); memcpy(o3, o1, sizeof o1); o1[u] += cu ? 1 : -1; o2[v] += cv ? 1 : -1; o3[u] = o1[u]; o3[v] = o2[v];
                    bool s1 = opaque(get(o1[0], o1[1], o1[2])), s2 = opaque(get(o2[0], o2[1], o2[2])), s3 = opaque(get(o3[0], o3[1], o3[2])); aos[i] = (s1 && s2) ? 0.0f : 1 - (s1 + s2 + s3) / 3.0f;
                    vec3 L = lightCell(c[0], c[1], c[2]); int n = 1; if (!s1) { L += lightCell(o1[0], o1[1], o1[2]); n++; } if (!s2) { L += lightCell(o2[0], o2[1], o2[2]); n++; } if (!s3 && !(s1 && s2)) { L += lightCell(o3[0], o3[1], o3[2]); n++; }
                    float p[3] = { (float)g[0], (float)g[1], (float)g[2] }; p[a] += s > 0 ? 1 : 0; p[u] += cu; p[v] += cv; if (slab && p[1] > g[1]) p[1] = g[1] + 0.5f;
                    vec3 nn = V(0, 0, 0); (&nn.x)[a] = (float)s; k[i].p = V(p[0], p[1], p[2]); k[i].n = packN(nn); k[i].col = 0xffffffff; k[i].light = li(L * (1.0f / n), aos[i]); k[i].type = b; }
                static const int T1[6] = { 0, 1, 3, 0, 3, 2 }, T2[6] = { 1, 3, 2, 1, 2, 0 }; const int* T = aos[0] + aos[3] >= aos[1] + aos[2] ? T1 : T2; for (int i = 0; i < 6; i++) q.mesh[ghost].push_back(k[T[i]]);
            } }
    }
    void redo(int r) { bake(r); mesh(r); }

    // ---- the state maze behind the Gallery: candles light you, grates put you out, and the walls care which
    std::vector<std::string> g2; int g2steps = 0; int g2letter[2], g2exitL = 0;
    static bool g2pass(char c, int L) { return c != '#' && !(c >= 'A' && c <= 'Z') && !(c == 'h' && !L) && !(c == 'e' && L); }
    static int g2light(char c, int L) { return c == 'c' ? 1 : c == 'g' ? 0 : L; }
    void makeG2() {
        const int S = 13; int best = -1; u32 s = 77123;
        for (int tr = 0; tr < 2500; tr++) {
            std::vector<std::string> m(S, std::string(S, '#')); std::vector<int> st; int sx = 1, sz = 1 + 2 * (rnd32(s) % 6); st.push_back(sz * S + sx); m[sz][sx] = '.';
            while (!st.empty()) { int c = st.back(), x = c % S, z = c / S, o[4], n = 0; static const int DX[4] = { 2, -2, 0, 0 }, DZ[4] = { 0, 0, 2, -2 }; for (int i = 0; i < 4; i++) { int a = x + DX[i], b = z + DZ[i]; if (a > 0 && b > 0 && a < S - 1 && b < S - 1 && m[b][a] == '#') o[n++] = i; } if (!n) { st.pop_back(); continue; } int i = o[rnd32(s) % n]; m[z + DZ[i] / 2][x + DX[i] / 2] = '.'; m[z + DZ[i]][x + DX[i]] = '.'; st.push_back((z + DZ[i]) * S + x + DX[i]); }
            for (int k = 0; k < 11; k++) { int x = 1 + rnd32(s) % (S - 2), z = 1 + rnd32(s) % (S - 2); if ((x & 1) != (z & 1) && m[z][x] == '#') m[z][x] = '.'; }   // loops
            for (int k = 0; k < 9; k++) { int x = 1 + rnd32(s) % (S - 2), z = 1 + rnd32(s) % (S - 2); if ((x & 1) != (z & 1) && m[z][x] == '.') m[z][x] = k & 1 ? 'h' : 'e'; }
            for (int k = 0; k < 6; k++) { int x = 1 + 2 * (rnd32(s) % 6), z = 1 + 2 * (rnd32(s) % 6); if ((x != sx || z != sz) && m[z][x] == '.') m[z][x] = k & 1 ? 'c' : 'g'; }
            int ez = 1 + 2 * (rnd32(s) % 6); if (m[ez][S - 2] != '.') continue; m[sz][0] = 'D'; m[ez][S - 1] = 'X';
            std::vector<int> dist(S * S * 2, -1), qu; int s0 = (sz * S + sx) * 2 + 1; dist[s0] = 0; qu.push_back(s0); std::vector<std::vector<int>> rev(S * S * 2);
            for (size_t i = 0; i < qu.size(); i++) { int c = qu[i], L = c & 1, x = (c >> 1) % S, z = (c >> 1) / S; static const int DX[4] = { 1, -1, 0, 0 }, DZ[4] = { 0, 0, 1, -1 }; for (int k = 0; k < 4; k++) { int a = x + DX[k], b = z + DZ[k]; if (a < 0 || b < 0 || a >= S || b >= S || !g2pass(m[b][a], L)) continue; int d = (b * S + a) * 2 + g2light(m[b][a], L); rev[d].push_back(c); if (dist[d] < 0) { dist[d] = dist[c] + 1; qu.push_back(d); } } }
            int e = (ez * S + S - 2) * 2, d = 9999; for (int L = 0; L < 2; L++) if (dist[e + L] >= 0) d = tmin(d, dist[e + L]); if (d == 9999 || d <= best) continue;
            // nobody gets stuck: every state you can reach must be able to reach the way out
            std::vector<u8> ok(S * S * 2, 0); std::vector<int> bq; for (int L = 0; L < 2; L++) if (dist[e + L] >= 0) { ok[e + L] = 1; bq.push_back(e + L); } for (size_t i = 0; i < bq.size(); i++) for (int p : rev[bq[i]]) if (!ok[p]) { ok[p] = 1; bq.push_back(p); }
            bool good = true; for (int c : qu) if (!ok[c]) good = false; if (!good) continue;
            int fd = -1, fc = 0; for (int c : qu) { int x = (c >> 1) % S, z = (c >> 1) / S, w = 0; if (m[z][x] != '.') continue; w = (m[z][x - 1] == '#') + (m[z][x + 1] == '#') + (m[z - 1][x] == '#') + (m[z + 1][x] == '#'); if (w == 3 && x < S - 2 && (x != sx || z != sz) && dist[c] > fd) { fd = dist[c]; fc = c >> 1; } } if (fd < 0) continue;
            best = d; g2exitL = dist[e] >= 0 ? 0 : 1; g2 = m; g2letter[0] = fc % S; g2letter[1] = fc / S;
        }
        g2steps = best; if (best < 0) fatal("no gallery maze");
    }
    // ---- the Dollhouse: nine little rooms, gates between them, five strings to pull
    struct Edge { int a, b; int kind; int mask, phase; } edge[12]; int dollStr[2], dollGoal = 0, dollStart = 3, dollSteps = 0;
    bool gateOpen(int e, int bits) const { const Edge& E = edge[e]; if (E.kind == 0) return false; if (E.kind == 1) return true; int v = E.mask & bits, p = 0; while (v) { p ^= v & 1; v >>= 1; } return p == E.phase; }
    int dollBfs(std::vector<int>* path) const { // states: node*32+strings. moves: walk through an open gate, or pull a string that hangs where you stand
        std::vector<int> d(288, -1), pr(288, -1), q; int s = dollStart * 32; d[s] = 0; q.push_back(s);
        for (size_t i = 0; i < q.size(); i++) { int c = q[i], n = c >> 5, b = c & 31; if (n == dollGoal) { if (path) { path->clear(); for (int k = c; k >= 0; k = pr[k]) path->insert(path->begin(), k); } return d[c]; }
            auto go = [&](int t) { if (d[t] < 0) { d[t] = d[c] + 1; pr[t] = c; q.push_back(t); } };
            for (int e = 0; e < 12; e++) if (gateOpen(e, b)) { if (edge[e].a == n) go(edge[e].b * 32 + b); if (edge[e].b == n) go(edge[e].a * 32 + b); }
            if (n == dollStart) for (int k = 0; k < 3; k++) go(n * 32 + (b ^ (1 << k))); for (int k = 0; k < 2; k++) if (n == dollStr[k]) go(n * 32 + (b ^ (8 << k))); }
        return -1;
    }
    void makeDoll() {
        u32 s = 90211; int best = -1; Edge be[12]; int bs[2] = { 0, 0 }, bg = 2; int n = 0; for (int z = 0; z < 3; z++) for (int x = 0; x < 3; x++) { if (x < 2) { edge[n].a = z * 3 + x; edge[n++].b = z * 3 + x + 1; } if (z < 2) { edge[n].a = z * 3 + x; edge[n++].b = z * 3 + x + 3; } }
        for (int tr = 0; tr < 8000; tr++) {
            for (auto& e : edge) { int k = rnd32(s) % 10; e.kind = k < 2 ? 0 : k < 3 ? 1 : 2; e.mask = 1 + rnd32(s) % 31; e.phase = rnd32(s) & 1; if (__popcnt_(e.mask) > 3) e.mask &= 7; if (!e.mask) e.mask = 1; }
            dollGoal = 2 + 3 * (rnd32(s) % 3); dollStr[0] = rnd32(s) % 9; dollStr[1] = rnd32(s) % 9; if (dollStr[0] == dollStr[1] || dollStr[0] == dollStart || dollStr[1] == dollStart || dollStr[0] == dollGoal || dollStr[1] == dollGoal) continue;
            int d = dollBfs(0); if (d > best && d <= 17) { best = d; memcpy(be, edge, sizeof be); bs[0] = dollStr[0]; bs[1] = dollStr[1]; bg = dollGoal; }
        }
        memcpy(edge, be, sizeof be); dollStr[0] = bs[0]; dollStr[1] = bs[1]; dollGoal = bg; dollSteps = best; if (best < 0) fatal("no dollhouse");
    }
    static int __popcnt_(int v) { int n = 0; while (v) { n += v & 1; v >>= 1; } return n; }
    void gateCells(int e, int c[2]) const { int a = edge[e].a, b = edge[e].b, ax = a % 3 * 4 + 2, az = a / 3 * 4 + 2, bx = b % 3 * 4 + 2, bz = b / 3 * 4 + 2; c[0] = (ax + bx) / 2; c[1] = (az + bz) / 2; }
    void setGates(int bits) { for (int e = 0; e < 12; e++) { int c[2]; gateCells(e, c); u8 b = edge[e].kind == 0 ? (u8)PAPER2 : gateOpen(e, bits) ? (u8)AIR : (u8)GATE; for (int y = 1; y <= 3; y++) put(R_MAZE, c[0], y, c[1], b); } }

    int underDoor[9][3];   // x, z, dir of the doors standing in the Under
    int underH(int x, int z) const { float dx = x - 48.0f, dz = z - 48.0f, d = sqrtf(dx * dx + dz * dz); float h = 5 + noise2(x * 0.09f, z * 0.09f, 5) * 5 + noise2(x * 0.23f, z * 0.23f, 6) * 2; h = lerpf(6, h, smooth(3, 9, d)); for (auto& u : underDoor) { float a = sqrtf((x - u[0]) * (float)(x - u[0]) + (z - u[1]) * (float)(z - u[1])); h = lerpf(6, h, smooth(3, 7, a)); } float a = sqrtf(dx * dx + (z - 14.0f) * (z - 14.0f)); h = lerpf(6, h, smooth(6, 11, a)); return (int)h; }
    void island(int r, float cx, int y, float cz, float rad, u8 b) { for (int z = (int)(cz - rad - 1); z <= cz + rad + 1; z++) for (int x = (int)(cx - rad - 1); x <= cx + rad + 1; x++) { float d = sqrtf((x + 0.5f - cx) * (x + 0.5f - cx) + (z + 0.5f - cz) * (z + 0.5f - cz)); if (d > rad + hashf(x, y, z, 3) * 0.6f - 0.3f) continue; int dep = 1 + (int)((rad - d) * 0.55f + hashf(x, 1, z, 9) * 1.6f); for (int k = 0; k <= dep; k++) put(r, x, y - k, z, b); } }

    void build() {
        blk.assign((size_t)NX * NY * NZ, 0); lig.assign((size_t)NX * NY * NZ * 3, 0); occ.assign((size_t)NX * NY * NZ / 32, 0); makeG2(); makeDoll();
        const vec3 dim = V(0.020f, 0.020f, 0.024f), dark = V(0.006f, 0.006f, 0.008f), blackf = V(0.004f, 0.004f, 0.005f);
        // ---- your house
        plan(R_BED, "YOUR BEDROOM", { "###GG#####", "#........#", "#........#", "#........D", "#........#", "#........#", "#####W####" }, 3, PAPER, WAINS, PLANK, PLASTER, dim, blackf, 0.03f, 0);
        put(R_BED, 3, 2, 0, WINDOW); put(R_BED, 4, 2, 0, WINDOW); put(R_BED, 6, 4, 3, LAMP); fill(R_BED, 1, 1, 1, 2, 1, 3, INVIS); put(R_BED, 3, 1, 1, INVIS);
        doorMark(D_BED_H, R_BED, 'D', 2, 0); doorMark(D_BED_W, R_BED, 'W', 2, 5);
        plan(R_HH, "THE HALL", { "##F##", "#...#", "B...#", "#...#", "#...K", "#...#", "#...#", "S...C", "#...#", "#...#", "##R##" }, 3, PAPER, WAINS, PLANK, PLASTER, dim, blackf, 0.035f, 0);
        put(R_HH, 2, 4, 2, LAMP); put(R_HH, 2, 4, 8, LAMP); for (int z = 1; z < 10; z++) put(R_HH, 2, 0, z, RUG);
        doorMark(D_HH_F, R_HH, 'F', 2, 6); doorMark(D_HH_R, R_HH, 'R', 2, 6); doorMark(D_HH_B, R_HH, 'B', 2, 0); doorMark(D_HH_K, R_HH, 'K', 2, 0); doorMark(D_HH_C, R_HH, 'C', 2, 5); doorMark(D_HH_S, R_HH, 'S', 2, 1);
        plan(R_KIT, "THE KITCHEN", { "###GG#####", "#........#", "#........#", "D........P", "#........#", "#........#", "##########" }, 3, PAPER, TILE, TILE, PLASTER, dim, blackf, 0.03f, 0);
        put(R_KIT, 3, 2, 0, WINDOW); put(R_KIT, 4, 2, 0, WINDOW); put(R_KIT, 5, 4, 3, LAMP); fill(R_KIT, 5, 1, 1, 8, 1, 1, INVIS); fill(R_KIT, 4, 1, 4, 5, 1, 4, INVIS); doorMark(D_KIT_D, R_KIT, 'D', 2, 0); doorMark(D_KIT_P, R_KIT, 'P', 2, 1);
        // ---- the Landing
        room(R_LAND, "THE LANDING", 56, 60, 56, V(0.028f, 0.032f, 0.042f), V(0.006f, 0.008f, 0.012f), 0.016f, 1, 1).killY = 4;
        island(R_LAND, 28, 30, 28, 9.2f, VOIDST); fill(R_LAND, 25, 31, 17, 30, 31, 20, VOIDST); fill(R_LAND, 25, 31, 21, 30, 31, 21, SLABV); fill(R_LAND, 25, 30, 17, 30, 30, 21, VOIDST);
        standing(D_LA_L, R_LAND, 27, 32, 18, 2, 2, 3, 4, VOIDST); standing(D_LA_BR, R_LAND, 27, 31, 36, 0, 1, 2, 1, VOIDST); standing(D_LA_H, R_LAND, 20, 31, 27, 1, 1, 2, 0, VOIDST); standing(D_LA_S, R_LAND, 36, 31, 27, 3, 1, 2, 1, VOIDST);
        island(R_LAND, 13, 38, 13, 4.4f, VOIDST); standing(D_LA_HI, R_LAND, 11, 39, 13, 1, 1, 2, 2, VOIDST); island(R_LAND, 38, 22, 38, 4.0f, VOIDST); standing(D_LA_CO, R_LAND, 40, 23, 37, 3, 1, 2, 7, BONEB);
        put(R_LAND, 28, 30, 28, PALELAMP); put(R_LAND, 20, 34, 27, LAMP); put(R_LAND, 36, 34, 27, LAMP); put(R_LAND, 27, 34, 36, LAMP); put(R_LAND, 26, 36, 18, REDLAMP); put(R_LAND, 29, 36, 18, REDLAMP); put(R_LAND, 11, 42, 13, LAMP); put(R_LAND, 38, 22, 38, PALELAMP);
        // ---- the hall that repeats
        plan(R_LOOP, "THE LONG HALL", { "#AAA#########################", "#...#########################", "#...#########################", "#...#########################", "#...........................#", "X...........................N", "#...........................#", "#########################...#", "#########################...#", "#########################...#", "#########################BBB#" }, 4, PAPER, WAINS, PLANK, PLASTER, dark, blackf, 0.035f, 0);
        doorMark(D_LO_A, R_LOOP, 'A', 3, 0, true); doorMark(D_LO_B, R_LOOP, 'B', 3, 0, true); doorMark(D_LO_X, R_LOOP, 'X', 2, 0); doorMark(D_LO_N, R_LOOP, 'N', 2, 5);
        plan(R_NARROW, "THE NARROW", { "############################", "#..........................#", "E..........................X", "#..........................#", "############################" }, 3, PAPER2, WAINS, PLANK, PLASTER, dark, blackf, 0.05f, 0);
        put(R_NARROW, 3, 4, 2, LAMP); put(R_NARROW, 14, 4, 2, REDLAMP); put(R_NARROW, 24, 4, 2, LAMP); doorMark(D_NA_E, R_NARROW, 'E', 2, 5); doorMark(D_NA_X, R_NARROW, 'X', 2, 5);
        // ---- the Gallery. s stone, h only there in the dark, e only there in the light
        auto gal = [&](int r, const char* nm, std::vector<std::string> p) {
            std::vector<std::string> q = p; plan(r, nm, q, 5, BRICK, BRICK, VOIDST, BRICK, dark, blackf, 0.028f, 1, 14); rooms[r].killY = (float)rooms[r].y0 + 5;
            for (int z = 0; z < (int)p.size(); z++) for (int x = 0; x < (int)p[0].size(); x++) { char c = p[z][x]; if (c == '#' || (c >= 'A' && c <= 'Z') || c == 's') continue; for (int y = 0; y <= 14; y++) put(r, x, y, z, AIR); if (c == 'h') put(r, x, 14, z, HUSH); if (c == 'e') put(r, x, 14, z, EMBER); } };
        gal(R_G1, "THE GALLERY", { "################################", "#sss.......sss.......sss....sss#", "#sss.......sss.......sss....sss#", "#sss...hhh.sss.......sss....sss#", "Dssshhhh.h.sss.eeeee.ssshseesssX", "#sss.....hhsssee...eesss....sss#", "#sss.......sss.......sss....sss#", "#sss.......sss.......sss....sss#", "################################" });
        doorMark(D_G1_D, R_G1, 'D', 2, 2); doorMark(D_G1_X, R_G1, 'X', 2, 2); put(R_G1, 2, 18, 0, PALELAMP); put(R_G1, 12, 18, 0, PALELAMP); put(R_G1, 22, 18, 0, PALELAMP); put(R_G1, 29, 18, 0, PALELAMP);
        std::vector<std::string> g = g2; plan(R_G2, "WHERE IT BREATHES", g, 3, BONEB, BONEB, VOIDST, BONEB, dark, blackf, 0.06f, 1);
        for (int z = 0; z < 13; z++) for (int x = 0; x < 13; x++) { char c = g2[z][x]; if (c == 'h' || c == 'e') for (int y = 1; y <= 3; y++) put(R_G2, x, y, z, c == 'h' ? HUSH : EMBER); if (c == 'c') put(R_G2, x, 0, z, CANDLET); if (c == 'g') put(R_G2, x, 0, z, GRATE); }
        // in here h is written the other way round: the maze's h walls stand in the dark, its e walls in the light
        doorMark(D_G2_D, R_G2, 'D', 2, 2); doorMark(D_G2_X, R_G2, 'X', 2, 2);
        for (int z = 0; z < 13; z++) for (int x = 0; x < 13; x++) if (g2[z][x] == 'c') { Light l = { at(R_G2, x + 0.5f, 2.6f, z + 0.5f), V(0.55f, 0.34f, 0.14f), 4 }; rooms[R_G2].lights.push_back(l); }
        gal(R_G3, "THE DROP", { "###############################", "#sss.........................s#", "#sss....................ssssss#", "Dsss.hh.ee.ss.ee.hh.ee.sssssssX", "#sss.hh.ee.ss.ee.hh.ee.sssssss#", "#sss....................ssssss#", "#sss.........................s#", "###############################" });
        doorMark(D_G3_D, R_G3, 'D', 2, 2); doorMark(D_G3_X, R_G3, 'X', 2, 2); put(R_G3, 2, 18, 0, PALELAMP); put(R_G3, 12, 18, 0, PALELAMP); put(R_G3, 26, 18, 0, PALELAMP);
        // ---- the Dollhouse
        plan(R_DOLL, "THE DOLLHOUSE", { "#############", "#...........#", "#...........#", "#...........#", "#...........M", "#...........#", "E...........#", "#...........#", "#...........O", "#...........#", "#...........#", "#...........#", "#############" }, 4, PAPER, WAINS, PLANK, PLASTER, dim, V(0.006f, 0.005f, 0.008f), 0.03f, 0);
        fill(R_DOLL, 4, 1, 4, 7, 1, 7, SLABP); put(R_DOLL, 6, 5, 6, LAMP); put(R_DOLL, 2, 5, 2, PALELAMP); put(R_DOLL, 10, 5, 10, PALELAMP); doorMark(D_DO_E, R_DOLL, 'E', 2, 3); doorMark(D_DO_M, R_DOLL, 'M', 2, 3); doorMark(D_DO_O, R_DOLL, 'O', 2, 3);
        { std::vector<std::string> m(13, std::string(13, '#')); for (int z = 0; z < 3; z++) for (int x = 0; x < 3; x++) for (int b = 0; b < 3; b++) for (int a = 0; a < 3; a++) m[z * 4 + 1 + b][x * 4 + 1 + a] = '.'; m[6][0] = 'W'; m[dollGoal / 3 * 4 + 2][12] = 'O';
          plan(R_MAZE, "INSIDE IT", m, 3, PAPER2, WAINS, PLANK, PLASTER, dark, V(0.006f, 0.005f, 0.008f), 0.05f, 0); setGates(0); for (int i = 0; i < 9; i++) if (i % 2 == 0 || i == dollGoal) put(R_MAZE, i % 3 * 4 + 2, 4, i / 3 * 4 + 2, i == dollGoal ? PALELAMP : i == 4 ? REDLAMP : LAMP); doorMark(D_MA_W, R_MAZE, 'W', 2, 3); doorMark(D_MA_O, R_MAZE, 'O', 2, 3); }
        // ---- the cellar
        { room(R_CELLAR, "THE CELLAR", 26, 14, 13, dark, blackf, 0.05f, 1); fill(R_CELLAR, 0, 0, 0, 25, 13, 12, BRICK); for (int x = 1; x <= 14; x++) { int h2 = 15 - x, t = h2 / 2; fill(R_CELLAR, x, t + 1, 5, x, t + 4, 7, AIR); if (h2 & 1) fill(R_CELLAR, x, t + 1, 5, x, t + 1, 7, SLABV); }
          fill(R_CELLAR, 15, 1, 2, 24, 4, 10, AIR); fill(R_CELLAR, 13, 0, 0, 25, 0, 12, VOIDST); doorAt(D_CE_T, R_CELLAR, 0, 8, 6, 1, 1, 2, 5); put(R_CELLAR, 17, 5, 6, LAMP); put(R_CELLAR, 23, 5, 6, REDLAMP); }
        // ---- the Under
        { static const float R[9] = { 15, 22, 18, 26, 17, 24, 19, 27, 21 }; for (int i = 0; i < 9; i++) { float a = 0.55f + i * 0.655f; underDoor[i][0] = 48 + (int)(sinf(a) * R[i]); underDoor[i][1] = 48 - (int)(cosf(a) * R[i]); underDoor[i][2] = (int)(hashf(i, 3, 1, 8) * 4) & 3; }
          room(R_UNDER, "THE UNDER", 96, 26, 96, V(0.115f, 0.118f, 0.125f), V(0.052f, 0.053f, 0.056f), 0.045f, 2, 2); for (int z = 0; z < 96; z++) for (int x = 0; x < 96; x++) { int h = underH(x, z); for (int y = tmax(0, h - 5); y <= h; y++) put(R_UNDER, x, y, z, ASH); }
          for (int i = 0; i < 9; i++) standing(D_U0 + i, R_UNDER, underDoor[i][0], 7, underDoor[i][1], underDoor[i][2], 1, 2, i % 3 == 0 ? 0 : i % 3 == 1 ? 5 : 3, BONEB);
          fill(R_UNDER, 43, 7, 10, 53, 11, 13, PAPER2); fill(R_UNDER, 43, 7, 10, 53, 7, 13, WAINS); fill(R_UNDER, 42, 12, 9, 54, 12, 14, PLANK); fill(R_UNDER, 44, 13, 10, 52, 13, 13, PLANK); fill(R_UNDER, 43, 6, 10, 53, 6, 13, PLANK); put(R_UNDER, 45, 9, 13, WINDOW); put(R_UNDER, 51, 9, 13, WINDOW); put(R_UNDER, 48, 11, 13, REDLAMP); doorAt(D_U_H, R_UNDER, 48, 7, 13, 2, 1, 2, 5); }
        plan(R_UNHOUSE, "THE OTHER HALL", { "##D##", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", "#...#", "#####" }, 3, PAPER2, PLASTER, PLASTER, PLANK, dark, blackf, 0.05f, 0);
        for (int z = 1; z < 10; z++) { put(R_UNHOUSE, 2, 4, z, RUG); for (int x = 0; x < 5; x += 4) put(R_UNHOUSE, x, 3, z, WAINS); } put(R_UNHOUSE, 2, 0, 2, REDLAMP); put(R_UNHOUSE, 2, 0, 8, LAMP); doorMark(D_UH_D, R_UNHOUSE, 'D', 2, 5);
        // ---- past the last door
        gal(R_L1, "THE LAST HALL", { std::string(40, '#'),"#ssss......sss...........sss...ss.sssss#", "Issss.hh.eesss.hhe.ehh.e.sss.hh.e.sssss#", "Issss.hh.eesss.hhe.ehh.e.sss.hh.e.sssssO", "#ssss......sss...........sss......sssss#", std::string(40, '#') });
        doorMark(D_L1_I, R_L1, 'I', 3, 4); doorMark(D_L1_O, R_L1, 'O', 2, 0); put(R_L1, 3, 18, 0, REDLAMP); put(R_L1, 12, 18, 0, REDLAMP); put(R_L1, 26, 18, 0, REDLAMP); put(R_L1, 36, 18, 0, LAMP);
        plan(R_L2, "YOUR HALL", { "########################################", "#......................................#", "I......................................O", "#......................................#", "########################################" }, 3, PAPER, WAINS, PLANK, PLASTER, dark, blackf, 0.05f, 0); for (int x = 1; x < 39; x++) put(R_L2, x, 0, 2, RUG);
        put(R_L2, 3, 4, 2, LAMP); put(R_L2, 13, 4, 2, REDLAMP); put(R_L2, 26, 4, 2, REDLAMP); put(R_L2, 36, 4, 2, LAMP); doorMark(D_L2_I, R_L2, 'I', 2, 0); doorMark(D_L2_O, R_L2, 'O', 2, 0);
        plan(R_FBED, "YOUR BEDROOM", { "###GG#####", "#........#", "#........#", "#........D", "#........#", "#........#", "##########" }, 3, PAPER, WAINS, PLANK, PLASTER, dim, blackf, 0.03f, 0);
        put(R_FBED, 3, 2, 0, PALELAMP); put(R_FBED, 4, 2, 0, PALELAMP); fill(R_FBED, 1, 1, 1, 2, 1, 3, INVIS); doorMark(D_FB_D, R_FBED, 'D', 2, 0);
        // ---- places you are not told about
        plan(R_EYE, "SMALL", { "########", "#......#", "#......#", "D......#", "#......#", "#......#", "########" }, 4, PAPER, WAINS, PLANK, PLASTER, dim, V(0.006f, 0.005f, 0.008f), 0.02f, 0); fill(R_EYE, 7, 2, 1, 7, 4, 5, INVIS); doorMark(D_EYE, R_EYE, 'D', 2, 1); { Light l = { at(R_EYE, 6.5f, 3, 3), V(0.5f, 0.45f, 0.40f), 9 }; rooms[R_EYE].lights.push_back(l); }
        plan(R_BEHIND, "THE BACK OF IT", { "#########", "#.......#", "#.......#", "D.......#", "#.......#", "#.......#", "#########" }, 3, VOIDST, VOIDST, VOIDST, VOIDST, dark, blackf, 0.05f, 1); put(R_BEHIND, 6, 4, 3, PALELAMP); doorMark(D_BEH, R_BEHIND, 'D', 2, 5);
        room(R_FIRST, "OUTSIDE", 60, 24, 44, V(0.85f, 0.70f, 0.58f), V(0.95f, 0.62f, 0.42f), 0.008f, 3, 3); for (int z = 0; z < 44; z++) for (int x = 0; x < 60; x++) { int h = 5 + (int)(noise2(x * 0.08f, z * 0.08f, 44) * 4 * smooth(4, 14, fabsf(x - 6.0f) + fabsf(z - 22.0f))); for (int y = 0; y <= h; y++) put(R_FIRST, x, y, z, GRASS); }
        standing(D_FIRST, R_FIRST, 5, 6, 22, 1, 1, 2, 7, BONEB);

        pair(D_BED_H, D_HH_B); pair(D_HH_F, D_HH_R); pair(D_HH_K, D_KIT_D); pair(D_HH_C, D_CE_T); pair(D_LA_H, D_LO_X); pair(D_LA_L, D_L1_I); pair(D_LA_HI, D_G3_X); doors[D_LA_HI].own = doors[D_G3_X].own = D_G3_X; pair(D_LA_CO, D_FIRST); doors[D_LO_B].link = D_LO_A; doors[D_LO_A].link = D_LO_A;
        pair(D_LO_N, D_NA_E); pair(D_NA_X, D_BED_W); pair(D_G1_X, D_G2_D); pair(D_G2_X, D_G3_D); pair(D_DO_M, D_MA_W); pair(D_MA_O, D_DO_O); pair(D_U_H, D_UH_D); pair(D_L1_O, D_L2_I); pair(D_L2_O, D_FB_D);
        for (int r = 0; r < R_N; r++) redo(r);
    }
};

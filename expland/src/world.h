// world.h - the town: buildings made of breakable blocks, street props, and the four zones.
// A building is a 3D grid of cells (block size bs metres). Each cell has a kind (an index into the building's palette:
// wall, window, slab, trim, door, roof, accent) and hit points. Blocks cut off from the ground fall; chew through
// enough of the ground floor and the whole thing comes down.
#pragma once
#include "render.h"

enum { M_GRASS = 1, M_ASPHALT, M_PAVING, M_WOOD, M_BRICK, M_CONCRETE, M_GLASS, M_ROOF, M_PAINT, M_UNLIT, M_DIRT, M_RUBBER, M_MATTE, M_METAL, M_LEAF, M_ROADPAINT, M_STUCCO, M_WIN = 32 };

static inline u8 cbyte(float x) { return (u8)clampf(x * 255.f + .5f, 0, 255); }
static inline i8 nbyte(float x) { return (i8)clampf(x * 127.f, -127, 127); }
static inline vec3 HEX(int hex) { return V(((hex >> 16) & 255) / 255.f, ((hex >> 8) & 255) / 255.f, (hex & 255) / 255.f); }

struct Basis { vec3 o, x, y, z; vec3 at(vec3 l) const { return o + x * l.x + y * l.y + z * l.z; } vec3 dir(vec3 l) const { return x * l.x + y * l.y + z * l.z; } };
// local +z is forward, +x is right, +y up; yaw 0 faces -z (north)
static Basis basisYaw(vec3 o, float yaw, float pitch = 0, float roll = 0) {
    Basis b; b.o = o; vec3 f = V(sinf(yaw), 0, -cosf(yaw)), r = V(cosf(yaw), 0, sinf(yaw)), u = V(0, 1, 0);
    if (pitch != 0) { vec3 f2 = f * cosf(pitch) + u * sinf(pitch); u = u * cosf(pitch) - f * sinf(pitch); f = f2; }
    if (roll != 0) { vec3 r2 = r * cosf(roll) - u * sinf(roll); u = u * cosf(roll) + r * sinf(roll); r = r2; }
    b.x = r; b.y = u; b.z = f; return b;
}

struct MB {
    std::vector<Vtx>* v;
    void vert(vec3 p, vec3 n, vec3 c, int m, float bs) { Vtx x; x.x = p.x; x.y = p.y; x.z = p.z; x.nx = nbyte(n.x); x.ny = nbyte(n.y); x.nz = nbyte(n.z); x.pad = (i8)clampf(bs * 10 + .5f, 1, 127); x.r = cbyte(c.x); x.g = cbyte(c.y); x.b = cbyte(c.z); x.m = (u8)m; v->push_back(x); }
    void quad(vec3 a, vec3 b, vec3 c, vec3 d, vec3 n, vec3 col, int m, float bs = 1) { vert(a, n, col, m, bs); vert(b, n, col, m, bs); vert(c, n, col, m, bs); vert(a, n, col, m, bs); vert(c, n, col, m, bs); vert(d, n, col, m, bs); }
    // axis-aligned box. faces: 1 -x, 2 +x, 4 -y, 8 +y, 16 -z, 32 +z
    void box(vec3 lo, vec3 hi, vec3 col, int m, float bs = 1, int faces = 63) {
        vec3 a = lo, b = hi;
        if (faces & 1) quad(V(a.x, a.y, a.z), V(a.x, b.y, a.z), V(a.x, b.y, b.z), V(a.x, a.y, b.z), V(-1, 0, 0), col, m, bs);
        if (faces & 2) quad(V(b.x, a.y, a.z), V(b.x, a.y, b.z), V(b.x, b.y, b.z), V(b.x, b.y, a.z), V(1, 0, 0), col, m, bs);
        if (faces & 4) quad(V(a.x, a.y, a.z), V(a.x, a.y, b.z), V(b.x, a.y, b.z), V(b.x, a.y, a.z), V(0, -1, 0), col, m, bs);
        if (faces & 8) quad(V(a.x, b.y, a.z), V(b.x, b.y, a.z), V(b.x, b.y, b.z), V(a.x, b.y, b.z), V(0, 1, 0), col, m, bs);
        if (faces & 16) quad(V(a.x, a.y, a.z), V(b.x, a.y, a.z), V(b.x, b.y, a.z), V(a.x, b.y, a.z), V(0, 0, -1), col, m, bs);
        if (faces & 32) quad(V(a.x, a.y, b.z), V(a.x, b.y, b.z), V(b.x, b.y, b.z), V(b.x, a.y, b.z), V(0, 0, 1), col, m, bs);
    }
    // a box in a basis, given by its local corners
    void obox(const Basis& B, vec3 lo, vec3 hi, vec3 col, int m, float bs = 1) {
        vec3 c[8]; for (int i = 0; i < 8; i++) c[i] = B.at(V(i & 1 ? hi.x : lo.x, i & 2 ? hi.y : lo.y, i & 4 ? hi.z : lo.z));
        quad(c[0], c[2], c[6], c[4], -B.x, col, m, bs); quad(c[1], c[5], c[7], c[3], B.x, col, m, bs);
        quad(c[0], c[4], c[5], c[1], -B.y, col, m, bs); quad(c[2], c[3], c[7], c[6], B.y, col, m, bs);
        quad(c[0], c[1], c[3], c[2], -B.z, col, m, bs); quad(c[4], c[6], c[7], c[5], B.z, col, m, bs);
    }
    // a wheel: an n-sided prism around the local x axis, with a hub on each side
    void wheel(const Basis& B, vec3 c, float r, float w, vec3 col, vec3 hub, float spin, int n = 8) {
        for (int i = 0; i < n; i++) {
            float a0 = spin + i * 2 * PI / n, a1 = spin + (i + 1) * 2 * PI / n;
            vec3 p0 = V(0, cosf(a0) * r, sinf(a0) * r), p1 = V(0, cosf(a1) * r, sinf(a1) * r), nn = B.dir(V(0, cosf((a0 + a1) * .5f), sinf((a0 + a1) * .5f)));
            vec3 L = V(-w * .5f, 0, 0), Rr = V(w * .5f, 0, 0);
            vec3 tc = (i & 1) ? col * .8f : col;
            quad(B.at(c + L + p0), B.at(c + Rr + p0), B.at(c + Rr + p1), B.at(c + L + p1), nn, tc, M_RUBBER);
            vec3 q0 = p0 * .55f, q1 = p1 * .55f;
            quad(B.at(c + Rr), B.at(c + Rr + q0), B.at(c + Rr + q1), B.at(c + Rr), B.x, hub, M_METAL);
            quad(B.at(c + Rr + q0), B.at(c + Rr + p0), B.at(c + Rr + p1), B.at(c + Rr + q1), B.x, col * .7f, M_RUBBER);
            quad(B.at(c + L), B.at(c + L + q1), B.at(c + L + q0), B.at(c + L), -B.x, hub, M_METAL);
            quad(B.at(c + L + q0), B.at(c + L + q1), B.at(c + L + p1), B.at(c + L + p0), -B.x, col * .7f, M_RUBBER);
        }
    }
};

// ------------------------------------------------------------------ buildings
struct Part { vec3 col; int mat; float tough, value; };
enum { K_NONE, K_WALL, K_WIN, K_SLAB, K_TRIM, K_DOOR, K_ROOF, K_ACCENT };
struct Bld {
    vec3 org; float bs; int nx, ny, nz; std::vector<u8> k; std::vector<float> hp; Part pal[8];
    int alive = 0, total = 0, ground0 = 0; float value = 0, paid = 0;
    int state = 0;   // 0 standing, 1 coming down, 2 rubble
    float t = 0, fallYaw = 0, ang = 0, angMax = 0, sink = 0, sinkMax = 0, shake = 0, landT = 0, tintT = 0; bool topple = false, landed = false, tint = false; vec3 pivot = { 0, 0, 0 };
    int mesh = -1, cut = 1 << 20; bool dirty = true, support = false; bool gov = false; char name[40]; u32 seed = 1;   // cut: rows from here up are hidden (the mower is inside)
    int id(int i, int j, int kk) const { return (j * nz + kk) * nx + i; }
    bool in(int i, int j, int kk) const { return i >= 0 && j >= 0 && kk >= 0 && i < nx && j < ny && kk < nz; }
    bool solid(int i, int j, int kk) const { return in(i, j, kk) && k[id(i, j, kk)] != 0; }
    void set(int i, int j, int kk, int kind) { if (in(i, j, kk)) k[id(i, j, kk)] = (u8)kind; }
    vec3 cellLo(int i, int j, int kk) const { return org + V(i * bs, j * bs, kk * bs); }
    vec3 center() const { return org + V(nx * bs * .5f, 0, nz * bs * .5f); }
    float height() const { return ny * bs; }
    vec3 lo() const { return org; }
    vec3 hi() const { return org + V(nx * bs, ny * bs, nz * bs); }
    void alloc(int x, int y, int z, float b) { nx = x; ny = y; nz = z; bs = b; k.assign((size_t)x * y * z, 0); }
    void finish() {   // count, price and arm every block
        hp.assign(k.size(), 0); alive = total = ground0 = 0; value = 0;
        for (int j = 0; j < ny; j++) for (int kk = 0; kk < nz; kk++) for (int i = 0; i < nx; i++) { int c = id(i, j, kk); if (!k[c]) continue; hp[c] = pal[k[c]].tough; alive++; total++; value += pal[k[c]].value; if (j == 0) ground0++; }
    }
};

static Part part(vec3 col, int mat, float tough, float value) { Part p; p.col = col; p.mat = mat; p.tough = tough; p.value = value; return p; }

// the walls of a box of cells, with window rows, floor slabs and a flat roof. Returns nothing; fills b.k.
struct ShellOpt { int storey = 3, winRow = 1, winEvery = 2, slabEvery = 3; bool parapet = true, roof = true, allWin = false; };
static void shell(Bld& b, int x0, int z0, int x1, int z1, int y0, int y1, const ShellOpt& o) {
    for (int j = y0; j < y1; j++) for (int kk = z0; kk <= z1; kk++) for (int i = x0; i <= x1; i++) {
        bool ex = i == x0 || i == x1, ez = kk == z0 || kk == z1; int ly = j - y0;
        if (ex || ez) {
            bool corner = ex && ez; int along = ex ? kk - z0 : i - x0;
            bool wr = o.allWin ? true : (ly % o.storey) == o.winRow;
            int kind = (!corner && wr && (o.winEvery <= 1 || along % o.winEvery == 1)) ? K_WIN : K_WALL;
            if (j == y1 - 1 && o.parapet) kind = K_TRIM;
            b.set(i, j, kk, kind);
        } else if ((ly > 0 && o.slabEvery > 0 && ly % o.slabEvery == 0) || (o.roof && j == y1 - 1)) b.set(i, j, kk, K_SLAB);
    }
}
// stepped gable roof along x (ridge runs along x) starting on top of row y
static int gable(Bld& b, int x0, int z0, int x1, int z1, int y) {
    int L = 0; for (; z0 + L <= z1 - L; L++) { for (int kk = z0 + L; kk <= z1 - L; kk++) for (int i = x0; i <= x1; i++) if (L == 0 || kk == z0 + L || kk == z1 - L || i == x0 || i == x1) b.set(i, y + L, kk, K_ROOF); }
    return y + L;
}
static int hip(Bld& b, int x0, int z0, int x1, int z1, int y) {   // stepped pyramid roof
    int L = 0; for (; x0 + L <= x1 - L && z0 + L <= z1 - L; L++) for (int kk = z0 + L; kk <= z1 - L; kk++) for (int i = x0 + L; i <= x1 - L; i++) b.set(i, y + L, kk, K_ROOF);
    return y + L;
}

struct Prop;
// ------------------------------------------------------------------ props
enum { P_MAILBOX, P_FENCE, P_TREE, P_LAMP, P_HYDRANT, P_CAR, P_BIN, P_GNOME, P_BENCH, P_HEDGE, P_FLAG, P_COUNT };
struct PropInfo { const char* name; float r, hp, value, h; };
static const PropInfo PINFO[P_COUNT] = {
    { "MAILBOX", .3f, 4, 15, 1.2f }, { "FENCE", .9f, 3, 4, 1.1f }, { "TREE", .6f, 14, 20, 6 }, { "LAMP", .25f, 10, 25, 5 }, { "HYDRANT", .3f, 12, 30, .8f },
    { "CAR", 1.6f, 40, 120, 1.5f }, { "TRASH CAN", .35f, 2, 5, 1 }, { "GNOME", .25f, 1, 50, .6f }, { "BENCH", .8f, 6, 12, .9f }, { "HEDGE", 1.0f, 5, 6, 1.2f }, { "FLAG", .3f, 10, 80, 8 },
};
struct Prop { int kind; float x, z, yaw; vec3 col; bool dead = false; float y = 0; };

static void propMesh(MB& mb, const Prop& p) {
    Basis B = basisYaw(V(p.x, p.y, p.z), p.yaw); vec3 c = p.col;
    switch (p.kind) {
    case P_MAILBOX: mb.obox(B, V(-.06f, 0, -.06f), V(.06f, .95f, .06f), HEX(0x6b4a2e), M_WOOD); mb.obox(B, V(-.15f, .95f, -.28f), V(.15f, 1.22f, .28f), c, M_PAINT); mb.obox(B, V(.15f, 1.05f, .1f), V(.18f, 1.35f, .14f), HEX(0xd8302a), M_PAINT); break;
    case P_FENCE: for (int i = 0; i < 5; i++) { float x = -.9f + i * .45f; mb.obox(B, V(x - .06f, 0, -.04f), V(x + .06f, 1.05f, .04f), c, M_WOOD); } mb.obox(B, V(-1, .3f, .04f), V(1, .42f, .08f), c * .9f, M_WOOD); mb.obox(B, V(-1, .75f, .04f), V(1, .87f, .08f), c * .9f, M_WOOD); break;
    case P_TREE: { mb.obox(B, V(-.18f, 0, -.18f), V(.18f, 2.6f, .18f), HEX(0x6a4a30), M_WOOD); vec3 lc = c; mb.obox(B, V(-1.4f, 2.2f, -1.4f), V(1.4f, 4.4f, 1.4f), lc, M_LEAF); mb.obox(B, V(-1.0f, 4.4f, -1.0f), V(1.0f, 5.6f, 1.0f), lc * 1.08f, M_LEAF); mb.obox(B, V(-.5f, 5.6f, -.5f), V(.5f, 6.1f, .5f), lc * 1.15f, M_LEAF); break; }
    case P_LAMP: mb.obox(B, V(-.1f, 0, -.1f), V(.1f, 4.8f, .1f), HEX(0x30343a), M_METAL); mb.obox(B, V(-.1f, 4.6f, -.1f), V(.1f, 4.75f, .9f), HEX(0x30343a), M_METAL); mb.obox(B, V(-.18f, 4.45f, .6f), V(.18f, 4.6f, 1.0f), HEX(0xfff0c0), M_UNLIT); break;
    case P_HYDRANT: mb.obox(B, V(-.17f, 0, -.17f), V(.17f, .6f, .17f), HEX(0xe0392b), M_PAINT); mb.obox(B, V(-.12f, .6f, -.12f), V(.12f, .78f, .12f), HEX(0xe0392b), M_PAINT); mb.obox(B, V(-.26f, .3f, -.07f), V(.26f, .42f, .07f), HEX(0xc8c8c8), M_METAL); break;
    case P_CAR: {
        mb.obox(B, V(-.9f, .3f, -2.1f), V(.9f, .95f, 2.1f), c, M_PAINT); mb.obox(B, V(-.8f, .95f, -1.0f), V(.8f, 1.5f, 1.0f), c * .95f, M_PAINT);
        mb.obox(B, V(-.82f, 1.0f, -1.02f), V(.82f, 1.42f, -.6f), HEX(0x2a3a4a), M_GLASS); mb.obox(B, V(-.82f, 1.0f, .6f), V(.82f, 1.42f, 1.02f), HEX(0x2a3a4a), M_GLASS);
        for (int i = 0; i < 4; i++) mb.wheel(B, V(i & 1 ? .82f : -.82f, .34f, i & 2 ? 1.35f : -1.35f), .34f, .25f, HEX(0x1c1c1e), HEX(0xaaaaaa), 0, 6);
        mb.obox(B, V(-.75f, .55f, -2.12f), V(-.45f, .75f, -2.08f), HEX(0xfff6d0), M_UNLIT); mb.obox(B, V(.45f, .55f, -2.12f), V(.75f, .75f, -2.08f), HEX(0xfff6d0), M_UNLIT); break; }
    case P_BIN: mb.obox(B, V(-.3f, 0, -.3f), V(.3f, .95f, .3f), c, M_PAINT); mb.obox(B, V(-.33f, .95f, -.33f), V(.33f, 1.05f, .33f), c * .8f, M_PAINT); break;
    case P_GNOME: mb.obox(B, V(-.15f, 0, -.12f), V(.15f, .3f, .12f), HEX(0x3a6ad0), M_PAINT); mb.obox(B, V(-.1f, .3f, -.1f), V(.1f, .45f, .1f), HEX(0xf0c8a0), M_MATTE); mb.obox(B, V(-.11f, .2f, -.13f), V(.11f, .38f, -.08f), HEX(0xf4f4f4), M_MATTE); mb.obox(B, V(-.12f, .45f, -.12f), V(.12f, .55f, .12f), HEX(0xd03028), M_PAINT); mb.obox(B, V(-.06f, .55f, -.06f), V(.06f, .7f, .06f), HEX(0xd03028), M_PAINT); break;
    case P_BENCH: mb.obox(B, V(-.9f, .4f, -.25f), V(.9f, .48f, .25f), HEX(0x8a5a32), M_WOOD); mb.obox(B, V(-.9f, .48f, .2f), V(.9f, .9f, .27f), HEX(0x8a5a32), M_WOOD); mb.obox(B, V(-.85f, 0, -.2f), V(-.75f, .4f, .2f), HEX(0x2a2a2a), M_METAL); mb.obox(B, V(.75f, 0, -.2f), V(.85f, .4f, .2f), HEX(0x2a2a2a), M_METAL); break;
    case P_HEDGE: mb.obox(B, V(-1, 0, -.45f), V(1, 1.15f, .45f), c, M_LEAF); break;
    case P_FLAG: mb.obox(B, V(-.06f, 0, -.06f), V(.06f, 8, .06f), HEX(0xd0d0d0), M_METAL); mb.obox(B, V(.06f, 6.6f, -.02f), V(1.9f, 7.8f, .02f), c, M_MATTE); mb.obox(B, V(.06f, 7.2f, -.025f), V(1.9f, 7.4f, .025f), HEX(0xf4f0e0), M_MATTE); break;
    }
}

// ------------------------------------------------------------------ zones
struct ZoneDef { const char* name; const char* gov; const char* blurb; int bx, bz; float blk, road; float goal; int maxCops; };
static const ZoneDef ZONES[4] = {
    { "MAPLE COURT", "COUNTY PERMIT OFFICE", "A quiet cul-de-sac. Sheds, picket fences, and the little office that stamped DENIED on your shed.", 3, 3, 44, 12, .60f, 3 },
    { "OLD TOWN", "TOWN HALL", "Brick shops, a clock tower, and the town council that upheld the denial.", 3, 3, 40, 12, .60f, 5 },
    { "CIVIC CENTER", "ZONING BOARD", "Concrete offices, parking garages and the Zoning Board. They wrote the rules.", 4, 4, 48, 14, .60f, 7 },
    { "METROPOLIS", "CITY HALL", "Glass towers all the way up. City Hall is in the middle. Flatten all of it.", 5, 5, 56, 16, .70f, 9 },
};

struct Zone {
    int idx = 0; float SX = 0, SZ = 0; const ZoneDef* def = 0;
    std::vector<Bld> blds; std::vector<Prop> props; float value = 0; int govBld = -1;
    vec3 start; float startYaw = 0; std::vector<vec3> lamps; std::vector<vec3> roadPts;   // road centre points (cop spawns)
    float roadX(int i) const { return i * (def->blk + def->road); }   // west edge of the i-th north-south road
    float roadZ(int i) const { return i * (def->blk + def->road); }
};

static u32 g_zr;
static float zr() { return rnd01(g_zr); }
static int zri(int a, int b) { return a + (int)(zr() * (b - a + 1)) % (b - a + 1); }
static vec3 pick(const vec3* c, int n) { return c[zri(0, n - 1)]; }

static Bld& newBld(Zone& Z, float x, float z, float bs, int nx, int ny, int nz, const char* name) {
    Z.blds.push_back(Bld()); Bld& b = Z.blds.back(); b.alloc(nx, ny, nz, bs);
    b.org = V(floorf(x / bs + .5f) * bs, 0, floorf(z / bs + .5f) * bs); snprintf(b.name, sizeof b.name, "%s", name); b.seed = rnd32(g_zr); return b;
}
static void addProp(Zone& Z, int kind, float x, float z, float yaw, vec3 col) { Prop p; p.kind = kind; p.x = x; p.z = z; p.yaw = yaw; p.col = col; Z.props.push_back(p); }

static const vec3 PASTEL[] = { HEX(0xe9e2c8), HEX(0xb9d3e0), HEX(0xe8c9b0), HEX(0xc9dcb6), HEX(0xf0e0a0), HEX(0xd8c0d8), HEX(0xf2f0ea) };
static const vec3 ROOFS[] = { HEX(0x6a3a32), HEX(0x3c3f48), HEX(0x5a4636), HEX(0x2f4a5c), HEX(0x704a2c) };
static const vec3 BRICKS[] = { HEX(0xa4553e), HEX(0x8e4a3a), HEX(0xb86e4e), HEX(0x9a6050), HEX(0x7a4436) };
static const vec3 CARS[] = { HEX(0xc8382e), HEX(0x2e5ec8), HEX(0xe8e8e8), HEX(0x2a2a2e), HEX(0xd8b030), HEX(0x3a8a4a), HEX(0x8a8f98) };
static const vec3 LEAVES[] = { HEX(0x4f8a3a), HEX(0x5e9a40), HEX(0x3f7a38), HEX(0x6aa048) };

// --- the building kinds
static void mkHouse(Zone& Z, float x, float z, int face) {   // face: 0 front at low z, 1 front at high z
    int w = zri(7, 10), d = zri(6, 8), st = zr() < .55f ? 2 : 1; int h = st * 3;
    Bld& b = newBld(Z, x, z, 1, w, h + d / 2 + 2, d, "HOUSE");
    int m = zri(0, 2); vec3 wc = m == 2 ? pick(BRICKS, 5) : pick(PASTEL, 7);
    Part wall = m == 0 ? part(wc, M_WOOD, 8, 3) : m == 1 ? part(wc, M_STUCCO, 14, 4) : part(wc, M_BRICK, 28, 6);
    b.pal[K_WALL] = wall; b.pal[K_WIN] = wall; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x9a8a70), M_WOOD, 8, 2); b.pal[K_TRIM] = part(HEX(0xf4f2ea), M_WOOD, 8, 2);
    b.pal[K_DOOR] = part(pick(CARS, 7) * .8f, M_PAINT, 6, 3); b.pal[K_ROOF] = part(pick(ROOFS, 5), M_ROOF, 8, 3);
    ShellOpt o; o.parapet = false; o.roof = true; shell(b, 0, 0, w - 1, d - 1, 0, h, o);
    int top = gable(b, 0, 0, w - 1, d - 1, h); (void)top;
    int dz = face == 0 ? 0 : d - 1, dx = w / 2; b.set(dx, 0, dz, K_DOOR); b.set(dx, 1, dz, K_DOOR);
    if (zr() < .5f) { int cx = zri(1, w - 3); for (int j = h; j < h + d / 2 + 1; j++) b.set(cx, j, d / 2, K_TRIM); }   // chimney
    b.finish();
}
static void mkShed(Zone& Z, float x, float z) {
    int w = zri(2, 3), d = zri(2, 3); Bld& b = newBld(Z, x, z, 1, w, 3, d, "SHED");
    b.pal[K_WALL] = part(zr() < .5f ? HEX(0x8a6a48) : HEX(0x6a7a58), M_WOOD, 6, 4); b.pal[K_ROOF] = part(HEX(0x50504a), M_METAL, 6, 3); b.pal[K_DOOR] = part(HEX(0xd8d0c0), M_WOOD, 5, 2);
    for (int j = 0; j < 2; j++) for (int kk = 0; kk < d; kk++) for (int i = 0; i < w; i++) b.set(i, j, kk, K_WALL);
    for (int kk = 0; kk < d; kk++) for (int i = 0; i < w; i++) b.set(i, 2, kk, K_ROOF);
    b.set(0, 0, 0, K_DOOR); b.finish();
}
static void mkPermitOffice(Zone& Z, float x, float z) {
    int w = 16, d = 10; Bld& b = newBld(Z, x, z, 1, w, 6, d, "COUNTY PERMIT OFFICE");
    b.pal[K_WALL] = part(HEX(0xb8a890), M_BRICK, 30, 8); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x888078), M_CONCRETE, 30, 5);
    b.pal[K_TRIM] = part(HEX(0xe8e2d4), M_CONCRETE, 30, 6); b.pal[K_DOOR] = part(HEX(0x3a2a20), M_WOOD, 10, 5); b.pal[K_ACCENT] = part(HEX(0x2a4a7a), M_PAINT, 20, 10);
    ShellOpt o; o.storey = 4; o.winRow = 1; o.slabEvery = 0; shell(b, 0, 0, w - 1, d - 1, 0, 5, o);
    for (int i = 5; i <= 10; i++) b.set(i, 5, 0, K_ACCENT);   // the sign
    b.set(7, 0, 0, K_DOOR); b.set(8, 0, 0, K_DOOR); b.set(7, 1, 0, K_DOOR); b.set(8, 1, 0, K_DOOR);
    b.gov = true; b.finish();
}
static void mkShop(Zone& Z, float x, float z, int w, int d, int face) {   // face: 0 -z, 1 +z, 2 -x, 3 +x
    int st = zri(2, 4); int h = st * 3 + 1; Bld& b = newBld(Z, x, z, 1, w, h, d, "SHOP");
    vec3 wc = zr() < .7f ? pick(BRICKS, 5) : pick(PASTEL, 7); int wm = zr() < .7f ? M_BRICK : M_STUCCO;
    b.pal[K_WALL] = part(wc, wm, wm == M_BRICK ? 30 : 16, wm == M_BRICK ? 6 : 4); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x7a6a5a), M_WOOD, 12, 3);
    b.pal[K_TRIM] = part(zr() < .5f ? HEX(0xe8e0cc) : HEX(0x4a5a4a), M_CONCRETE, 30, 6); b.pal[K_DOOR] = part(HEX(0x2a3a3a), M_GLASS, 10, 8); b.pal[K_ACCENT] = part(pick(CARS, 7), M_PAINT, 12, 6);
    ShellOpt o; o.storey = 3; o.winRow = 1; o.winEvery = 2; o.slabEvery = 3; shell(b, 0, 0, w - 1, d - 1, 0, h, o);
    // shop front: big windows and an awning colour band on the street side
    for (int a = 1; a < (face < 2 ? w : d) - 1; a++) { int i = face < 2 ? a : (face == 2 ? 0 : w - 1), kk = face < 2 ? (face == 0 ? 0 : d - 1) : a; b.set(i, 0, kk, a % 3 == 1 ? K_DOOR : K_WIN); b.set(i, 1, kk, K_WIN); b.set(i, 2, kk, K_ACCENT); }
    b.finish();
}
static void mkTownHall(Zone& Z, float x, float z) {
    int w = 22, d = 14; Bld& b = newBld(Z, x, z, 1, w, 26, d, "TOWN HALL");
    b.pal[K_WALL] = part(HEX(0xd8cfb8), M_CONCRETE, 45, 10); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x8a8070), M_CONCRETE, 40, 6);
    b.pal[K_TRIM] = part(HEX(0xf0ece0), M_CONCRETE, 45, 10); b.pal[K_DOOR] = part(HEX(0x4a3020), M_WOOD, 20, 8); b.pal[K_ROOF] = part(HEX(0x3a5a52), M_METAL, 40, 10); b.pal[K_ACCENT] = part(HEX(0xf4f0e0), M_UNLIT, 40, 30);
    ShellOpt o; o.storey = 3; o.winRow = 1; o.winEvery = 2; o.slabEvery = 3; shell(b, 0, 2, w - 1, d - 1, 0, 9, o);
    for (int i = 1; i < w - 1; i += 3) for (int j = 0; j < 8; j++) b.set(i, j, 0, K_TRIM);   // columns out front
    for (int i = 0; i < w; i++) { b.set(i, 8, 0, K_TRIM); b.set(i, 8, 1, K_TRIM); }
    shell(b, 8, 5, 13, 10, 9, 20, o); hip(b, 8, 5, 13, 10, 20);
    for (int j = 15; j <= 17; j++) for (int i = 10; i <= 11; i++) b.set(i, j, 5, K_ACCENT);   // the clock face
    b.set(10, 0, 2, K_DOOR); b.set(11, 0, 2, K_DOOR); b.set(10, 1, 2, K_DOOR); b.set(11, 1, 2, K_DOOR);
    b.gov = true; b.finish();
}
static void mkOffice(Zone& Z, float x, float z, int w, int d) {
    int h = zri(5, 13); Bld& b = newBld(Z, x, z, 2, w, h + 1, d, "OFFICE BLOCK");
    static const vec3 CON[] = { HEX(0xb8b4aa), HEX(0xa8a49a), HEX(0xc8bca8), HEX(0x9aa0a4), HEX(0xd0c8b8) };
    b.pal[K_WALL] = part(pick(CON, 5), M_CONCRETE, 110, 14); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x807a70), M_CONCRETE, 90, 8);
    b.pal[K_TRIM] = part(b.pal[K_WALL].col * .8f, M_CONCRETE, 110, 12); b.pal[K_DOOR] = part(HEX(0x2a3a44), M_GLASS, 60, 10);
    ShellOpt o; o.storey = 1; o.winRow = 0; o.winEvery = 1; o.slabEvery = 2; o.allWin = zr() < .5f; if (!o.allWin) { o.storey = 2; o.winRow = 1; } shell(b, 0, 0, w - 1, d - 1, 0, h, o);
    if (zr() < .6f) { ShellOpt o2 = o; o2.parapet = true; shell(b, 2, 2, w - 3, d - 3, h, h + 1, o2); }
    b.set(w / 2, 0, 0, K_DOOR); b.finish();
}
static void mkGarage(Zone& Z, float x, float z, int w, int d) {
    int lv = zri(3, 5); Bld& b = newBld(Z, x, z, 2, w, lv * 2 + 1, d, "PARKING GARAGE");
    b.pal[K_WALL] = part(HEX(0xa09a90), M_CONCRETE, 100, 10); b.pal[K_SLAB] = part(HEX(0x8a867e), M_CONCRETE, 90, 9); b.pal[K_TRIM] = part(HEX(0xd8c040), M_PAINT, 90, 10);
    for (int L = 0; L <= lv; L++) {   // a deck every other row, held up by pillars, with a striped kerb round each upper deck
        int j = L * 2; for (int kk = 0; kk < d; kk++) for (int i = 0; i < w; i++) {
            bool edge = i == 0 || kk == 0 || i == w - 1 || kk == d - 1; bool pil = (i % 3 == 0 || i == w - 1) && (kk % 3 == 0 || kk == d - 1);
            if (L > 0) b.set(i, j, kk, K_SLAB); else if (pil) b.set(i, j, kk, K_WALL);
            if (L < lv) { if (pil) b.set(i, j + 1, kk, K_WALL); else if (edge && L > 0) b.set(i, j + 1, kk, (i + kk) % 2 ? K_TRIM : K_WALL); }
        }
    }
    b.finish();
}
static void mkCourthouse(Zone& Z, float x, float z) {
    int w = 14, d = 11; Bld& b = newBld(Z, x, z, 2, w, 10, d, "ZONING BOARD");
    b.pal[K_WALL] = part(HEX(0xe0d8c4), M_CONCRETE, 160, 22); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x8a8070), M_CONCRETE, 120, 10);
    b.pal[K_TRIM] = part(HEX(0xf4f0e4), M_CONCRETE, 160, 22); b.pal[K_DOOR] = part(HEX(0x4a3020), M_WOOD, 60, 20); b.pal[K_ROOF] = part(HEX(0x50786c), M_METAL, 120, 20);
    ShellOpt o; o.storey = 2; o.winRow = 1; o.winEvery = 2; o.slabEvery = 2; shell(b, 0, 2, w - 1, d - 1, 0, 6, o);
    for (int i = 1; i < w - 1; i += 2) for (int j = 0; j < 5; j++) b.set(i, j, 0, K_TRIM);
    for (int i = 0; i < w; i++) { b.set(i, 5, 0, K_TRIM); b.set(i, 5, 1, K_TRIM); }
    hip(b, 4, 4, 9, 8, 6); b.set(6, 0, 2, K_DOOR); b.set(7, 0, 2, K_DOOR);
    b.gov = true; b.finish();
}
static void mkTower(Zone& Z, float x, float z, int w, int d) {
    int h = zri(9, 34); Bld& b = newBld(Z, x, z, 3, w, h + 3, d, "TOWER");
    static const vec3 GL[] = { HEX(0x5a7a9a), HEX(0x4a6a7a), HEX(0x6a8aa8), HEX(0x3a5a6a), HEX(0x7a8a90) };
    bool glass = zr() < .6f;
    if (glass) { b.pal[K_WALL] = part(pick(GL, 5), M_GLASS, 550, 45); b.pal[K_WIN] = b.pal[K_WALL]; }
    else { b.pal[K_WALL] = part(HEX(0xb0aca4) * (.85f + zr() * .25f), M_CONCRETE, 550, 45); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; }
    b.pal[K_SLAB] = part(HEX(0x707070), M_CONCRETE, 400, 20); b.pal[K_TRIM] = part(HEX(0x9a9ea4), M_METAL, 550, 40); b.pal[K_DOOR] = part(HEX(0x203040), M_GLASS, 300, 30);
    b.pal[K_ACCENT] = part(zr() < .5f ? HEX(0xff3030) : HEX(0xfff0c0), M_UNLIT, 300, 40);
    ShellOpt o; o.storey = 1; o.winRow = 0; o.winEvery = 1; o.slabEvery = 3; o.allWin = true; o.parapet = false;
    int set1 = h * 6 / 10; shell(b, 0, 0, w - 1, d - 1, 0, set1, o);
    if (w > 4 && d > 4) { shell(b, 1, 1, w - 2, d - 2, set1, h, o); } else shell(b, 0, 0, w - 1, d - 1, set1, h, o);
    int cx0 = w > 4 ? 2 : 1, cz0 = d > 4 ? 2 : 1, cx1 = w - 1 - cx0, cz1 = d - 1 - cz0;
    for (int kk = cz0; kk <= cz1; kk++) for (int i = cx0; i <= cx1; i++) b.set(i, h, kk, K_TRIM);
    int mx = w / 2, mz = d / 2; b.set(mx, h + 1, mz, K_TRIM); b.set(mx, h + 2, mz, K_ACCENT);
    b.set(w / 2, 0, 0, K_DOOR); b.finish();
}
static void mkCityHall(Zone& Z, float x, float z) {
    int w = 14, d = 12; Bld& b = newBld(Z, x, z, 3, w, 40, d, "CITY HALL");
    b.pal[K_WALL] = part(HEX(0xe8e0cc), M_CONCRETE, 900, 80); b.pal[K_WIN] = b.pal[K_WALL]; b.pal[K_WIN].mat |= M_WIN; b.pal[K_SLAB] = part(HEX(0x807870), M_CONCRETE, 600, 30);
    b.pal[K_TRIM] = part(HEX(0xf8f4ea), M_CONCRETE, 900, 80); b.pal[K_ROOF] = part(HEX(0xc8a040), M_METAL, 800, 120); b.pal[K_DOOR] = part(HEX(0x3a2818), M_WOOD, 400, 40); b.pal[K_ACCENT] = part(HEX(0xfff4c0), M_UNLIT, 600, 60);
    ShellOpt o; o.storey = 1; o.winRow = 0; o.winEvery = 2; o.slabEvery = 2; o.allWin = true; shell(b, 0, 0, w - 1, d - 1, 0, 5, o);
    ShellOpt t = o; t.winEvery = 1; shell(b, 4, 3, 9, 8, 5, 30, t); int top = hip(b, 4, 3, 9, 8, 30); b.set(6, top, 5, K_ACCENT); b.set(7, top, 6, K_ACCENT);
    for (int i = 1; i < w - 1; i += 2) b.set(i, 0, 0, K_TRIM);
    b.set(6, 0, 0, K_DOOR); b.set(7, 0, 0, K_DOOR); b.gov = true; b.finish();
}

static void buildZone(Zone& Z, int idx) {
    Z.idx = idx; Z.def = &ZONES[idx]; Z.blds.clear(); Z.props.clear(); Z.lamps.clear(); Z.roadPts.clear(); Z.govBld = -1;
    g_zr = 0x51ED270Bu ^ (u32)(idx * 7919 + 13); for (int i = 0; i < 4; i++) rnd32(g_zr);
    const ZoneDef& D = *Z.def; float B = D.blk, R = D.road, P = B + R;
    Z.SX = D.bx * P + R; Z.SZ = D.bz * P + R;
    int gx = D.bx / 2, gz = D.bz / 2;
    for (int bz = 0; bz < D.bz; bz++) for (int bx = 0; bx < D.bx; bx++) {
        float x0 = R + bx * P, z0 = R + bz * P, ix = x0 + 3, iz = z0 + 3, iw = B - 6;   // inside the sidewalk
        bool gov = bx == gx && bz == gz;
        if (idx == 0) {
            if (gov) { mkPermitOffice(Z, ix + 11, iz + 13); Z.govBld = (int)Z.blds.size() - 1; addProp(Z, P_FLAG, ix + 9, iz + 11, 0, HEX(0x2a4aa0));
                for (int i = 0; i < 6; i++) addProp(Z, P_TREE, ix + 2 + i * 6.5f, iz + 2, zr() * 6, pick(LEAVES, 4)); for (int i = 0; i < 4; i++) addProp(Z, P_HEDGE, ix + 10 + i * 2.2f, iz + 27, 0, HEX(0x3f6a30)); addProp(Z, P_BENCH, ix + 30, iz + 10, PI / 2, V(0, 0, 0)); continue; }
            for (int q = 0; q < 4; q++) {
                int qx = q & 1, qz = q >> 1; float lx = ix + qx * iw / 2, lz = iz + qz * iw / 2, lw = iw / 2;
                int face = qz == 0 ? 0 : 1; float hz = face == 0 ? lz + 3 : lz + lw - 3 - 8;
                mkHouse(Z, lx + 4 + zr() * 2, hz, face);
                float sx = lx + (zr() < .5f ? 1.5f : lw - 4.5f), sz = face == 0 ? lz + lw - 4 : lz + 1.5f; if (zr() < .75f) mkShed(Z, sx, sz);
                float mz = face == 0 ? z0 + 1.5f : z0 + B - 1.5f; addProp(Z, P_MAILBOX, lx + 2, mz, face ? PI : 0, pick(CARS, 7));
                float fz = face == 0 ? lz + lw - .6f : lz + .6f; for (float fx = lx + 1; fx < lx + lw - 1; fx += 2) addProp(Z, P_FENCE, fx + 1, fz, 0, zr() < .7f ? HEX(0xf0ece0) : HEX(0x9a7a58));
                for (int t = 0; t < 2; t++) addProp(Z, P_TREE, lx + 2 + zr() * (lw - 4), face == 0 ? lz + 12.5f + zr() * 4 : lz + 2.5f + zr() * 3, zr() * 6, pick(LEAVES, 4));
                if (zr() < .6f) addProp(Z, P_GNOME, lx + 2 + zr() * (lw - 4), face == 0 ? lz + 1.6f : lz + lw - 1.6f, zr() * 6, V(0, 0, 0));
                addProp(Z, P_BIN, lx + lw - 2, face == 0 ? z0 + 1.6f : z0 + B - 1.6f, 0, HEX(0x2a5a3a));
            }
        } else if (idx == 1) {
            if (gov) { mkTownHall(Z, ix + (iw - 22) / 2, iz + (iw - 14) / 2 + 2); Z.govBld = (int)Z.blds.size() - 1; addProp(Z, P_FLAG, ix + 4, iz + 3, 0, HEX(0xc03030)); addProp(Z, P_FLAG, ix + iw - 4, iz + 3, 0, HEX(0x2a4aa0));
                for (int i = 0; i < 4; i++) addProp(Z, P_BENCH, ix + 6 + i * 7, iz + 3, 0, V(0, 0, 0)); continue; }
            float dep = 9; float x = ix; while (x < ix + iw - 5) { int w = zri(6, 9); if (x + w > ix + iw) w = (int)(ix + iw - x); if (w < 5) break; mkShop(Z, x, iz, w, (int)dep, 0); x += w; }
            x = ix; while (x < ix + iw - 5) { int w = zri(6, 9); if (x + w > ix + iw) w = (int)(ix + iw - x); if (w < 5) break; mkShop(Z, x, iz + iw - dep, w, (int)dep, 1); x += w; }
            float zz = iz + dep + 1; while (zz < iz + iw - dep - 5) { int w = zri(6, 8); if (zz + w > iz + iw - dep - 1) w = (int)(iz + iw - dep - 1 - zz); if (w < 5) break; mkShop(Z, ix, zz, 8, w, 2); mkShop(Z, ix + iw - 8, zz, 8, w, 3); zz += w; }
            for (int s = 0; s < 4; s++) for (float a = 4; a < B - 2; a += 10) { float px = s < 2 ? x0 + a : (s == 2 ? x0 + 1 : x0 + B - 1), pz = s < 2 ? (s == 0 ? z0 + 1 : z0 + B - 1) : z0 + a; addProp(Z, P_LAMP, px, pz, s == 0 ? PI : s == 1 ? 0 : s == 2 ? PI / 2 : -PI / 2, V(0, 0, 0)); Z.lamps.push_back(V(px, 4.5f, pz)); }
            for (int k = 0; k < 3; k++) addProp(Z, zr() < .5f ? P_BENCH : P_HYDRANT, x0 + 6 + zr() * (B - 12), zr() < .5f ? z0 + 1.6f : z0 + B - 1.6f, 0, V(0, 0, 0));
        } else if (idx == 2) {
            if (gov) { mkCourthouse(Z, ix + 4, iz + 9); Z.govBld = (int)Z.blds.size() - 1; addProp(Z, P_FLAG, ix + 3, iz + 4, 0, HEX(0x2a4aa0)); for (int i = 0; i < 5; i++) addProp(Z, P_TREE, ix + 2 + i * 8, iz + 2, 0, pick(LEAVES, 4)); continue; }
            for (int q = 0; q < 4; q++) {
                float lx = ix + (q & 1) * iw / 2 + 1, lz = iz + (q >> 1) * iw / 2 + 1; float r = zr();
                int w = zri(7, 9), d = zri(7, 9);
                if (r < .72f) mkOffice(Z, lx, lz, w, d); else if (r < .9f) mkGarage(Z, lx, lz, 9, 9); else { for (int t = 0; t < 3; t++) addProp(Z, P_TREE, lx + 3 + zr() * 12, lz + 3 + zr() * 12, zr() * 6, pick(LEAVES, 4)); addProp(Z, P_BENCH, lx + 8, lz + 8, zr() * 6, V(0, 0, 0)); }
            }
            for (int s = 0; s < 2; s++) for (float a = 5; a < B - 2; a += 14) { float px = x0 + a, pz = s ? z0 + B - 1 : z0 + 1; addProp(Z, P_LAMP, px, pz, s ? 0 : PI, V(0, 0, 0)); Z.lamps.push_back(V(px, 4.5f, pz)); }
        } else {
            if (gov) { mkCityHall(Z, ix + 4, iz + 6); Z.govBld = (int)Z.blds.size() - 1; for (int i = 0; i < 5; i++) addProp(Z, P_TREE, ix + 3 + i * 10, iz + 2, 0, pick(LEAVES, 4)); addProp(Z, P_FLAG, ix + 2, iz + 44, 0, HEX(0x2a4aa0)); continue; }
            for (int q = 0; q < 4; q++) {
                float lx = ix + (q & 1) * iw / 2 + 1, lz = iz + (q >> 1) * iw / 2 + 1; if (zr() < .1f) { addProp(Z, P_TREE, lx + 10, lz + 10, 0, pick(LEAVES, 4)); continue; }
                mkTower(Z, lx, lz, zri(5, 7), zri(5, 7));
            }
            for (int s = 0; s < 4; s++) for (float a = 6; a < B - 2; a += 16) { float px = s < 2 ? x0 + a : (s == 2 ? x0 + 1 : x0 + B - 1), pz = s < 2 ? (s == 0 ? z0 + 1 : z0 + B - 1) : z0 + a; addProp(Z, P_LAMP, px, pz, s == 0 ? PI : s == 1 ? 0 : s == 2 ? PI / 2 : -PI / 2, V(0, 0, 0)); Z.lamps.push_back(V(px, 4.5f, pz)); }
        }
        if (idx >= 1) for (int k = 0; k < (idx == 1 ? 3 : 4); k++) { bool ns = zr() < .5f; float a = 6 + zr() * (B - 12); float side = zr() < .5f ? -2.4f : B + 2.4f; if (ns) addProp(Z, P_CAR, x0 + a, z0 + side, PI / 2, pick(CARS, 7)); else addProp(Z, P_CAR, x0 + side, z0 + a, 0, pick(CARS, 7)); }
        if (idx >= 2) addProp(Z, P_HYDRANT, x0 + 1.2f, z0 + 1.2f, 0, V(0, 0, 0));
    }
    // road centre points, for police to come from
    for (int i = 0; i <= D.bx; i++) for (float z = R / 2; z < Z.SZ; z += 20) Z.roadPts.push_back(V(i * P + R / 2, 0, z));
    for (int j = 0; j <= D.bz; j++) for (float x = R / 2; x < Z.SX; x += 20) Z.roadPts.push_back(V(x, 0, j * P + R / 2));
    Z.start = V(gx * P + R / 2 + (D.bx % 2 ? 0 : 0), 0, Z.SZ - R / 2); if (D.bx % 2 == 0) Z.start.x = gx * P + R / 2; Z.startYaw = 0;
    Z.value = 0; for (auto& b : Z.blds) Z.value += b.value; for (auto& p : Z.props) Z.value += PINFO[p.kind].value;
}

// ------------------------------------------------------------------ meshes
static void groundMesh(const Zone& Z, std::vector<Vtx>& out) {
    MB mb = { &out }; const ZoneDef& D = *Z.def; float P = D.blk + D.road, R = D.road;
    vec3 grass = Z.idx == 3 ? HEX(0x3a5a34) : Z.idx == 2 ? HEX(0x6a8a48) : HEX(0x5f9a44);
    vec3 lotCol = Z.idx >= 2 ? HEX(0xa8a49c) : grass; int lotMat = Z.idx >= 2 ? M_PAVING : M_GRASS;
    float E = 500;
    mb.quad(V(-E, 0, -E), V(Z.SX + E, 0, -E), V(Z.SX + E, 0, Z.SZ + E), V(-E, 0, Z.SZ + E), V(0, 1, 0), grass * .9f, M_GRASS);
    vec3 asph = HEX(0x3a3a3e), walk = HEX(0xb4b0a8);
    for (int i = 0; i <= D.bx; i++) { float x = i * P; mb.box(V(x, -1, -40), V(x + R, .02f, Z.SZ + 40), asph, M_ASPHALT, 1, 8); }
    for (int j = 0; j <= D.bz; j++) { float z = j * P; mb.box(V(-40, -1, z), V(Z.SX + 40, .021f, z + R), asph, M_ASPHALT, 1, 8); }
    for (int bz = 0; bz < D.bz; bz++) for (int bx = 0; bx < D.bx; bx++) {
        float x0 = R + bx * P, z0 = R + bz * P, B = D.blk;
        mb.box(V(x0, -1, z0), V(x0 + B, .12f, z0 + B), walk, M_PAVING, 1, 8 | 1 | 2 | 16 | 32);
        mb.box(V(x0 + 3, .12f, z0 + 3), V(x0 + B - 3, .13f, z0 + B - 3), lotCol, lotMat, 1, 8);
    }
    // dashed centre lines
    vec3 paint = Z.idx == 3 ? HEX(0xe8d060) : HEX(0xf0e8c0);
    for (int i = 0; i <= D.bx; i++) { float x = i * P + R / 2; for (float z = 0; z < Z.SZ; z += 4) { bool cross = fmodf(z, P) < R + 1; if (!cross) mb.box(V(x - .1f, .02f, z), V(x + .1f, .035f, z + 2), paint, M_ROADPAINT, 1, 8); } }
    for (int j = 0; j <= D.bz; j++) { float z = j * P + R / 2; for (float x = 0; x < Z.SX; x += 4) { bool cross = fmodf(x, P) < R + 1; if (!cross) mb.box(V(x, .022f, z - .1f), V(x + 2, .036f, z + .1f), paint, M_ROADPAINT, 1, 8); } }
    // a low boundary of jersey barriers around the zone
    vec3 bar = HEX(0xc8c4bc);
    for (float x = -30; x < Z.SX + 30; x += 3.2f) { mb.box(V(x, 0, -32), V(x + 3, .9f, -31.4f), bar, M_CONCRETE); mb.box(V(x, 0, Z.SZ + 31.4f), V(x + 3, .9f, Z.SZ + 32), bar, M_CONCRETE); }
    for (float z = -30; z < Z.SZ + 30; z += 3.2f) { mb.box(V(-32, 0, z), V(-31.4f, .9f, z + 3), bar, M_CONCRETE); mb.box(V(Z.SX + 31.4f, 0, z), V(Z.SX + 32, .9f, z + 3), bar, M_CONCRETE); }
    // distant skyline cards on the horizon so the world doesn't end at the barrier
    u32 s = 777 + Z.idx; for (int i = 0; i < 70; i++) { float a = i / 70.f * 2 * PI + rnd01(s) * .05f; float r = 260 + rnd01(s) * 80; vec3 c = V(Z.SX / 2 + cosf(a) * r, 0, Z.SZ / 2 + sinf(a) * r); float w = 10 + rnd01(s) * 18, h = (Z.idx == 0 ? 6 : 12) + rnd01(s) * (Z.idx * 18 + 10); vec3 col = Z.idx == 3 ? HEX(0x202838) : HEX(0x8a98a8); if (Z.idx == 0) { mb.box(c - V(w, 0, w), c + V(w, h * .6f + 4, w), HEX(0x3f6a34), M_LEAF); continue; } mb.box(c - V(w * .5f, 0, w * .5f), c + V(w * .5f, h, w * .5f), col, M_CONCRETE); }
}

static void bldMesh(const Bld& b, std::vector<Vtx>& out) {
    out.clear(); MB mb = { &out }; float s = b.bs;
    if (b.state == 2) {   // a heap of rubble where it stood (and where it fell)
        u32 r = b.seed; vec3 c0 = b.pal[K_WALL].col; float H = tmin(b.height() * .12f, 4.f) + .4f;
        float L = b.topple ? b.height() * .7f : 0; vec3 fd = V(cosf(b.fallYaw + PI / 2), 0, sinf(b.fallYaw + PI / 2));
        int n = (int)tmin(400.f, b.nx * b.nz * 1.5f + L * 4);
        for (int i = 0; i < n; i++) {
            float u = rnd01(r), w = rnd01(r); vec3 p = b.org + V(u * b.nx * s, 0, w * b.nz * s);
            if (b.topple && i % 2) { float t = rnd01(r); p = p + fd * (t * L); }
            float sz = s * (.3f + rnd01(r) * .5f); float hh = H * (.3f + rnd01(r) * .8f) * (1 - .5f * fabsf(u - .5f) - .5f * fabsf(w - .5f));
            vec3 col = c0 * (.55f + rnd01(r) * .4f); if (rnd01(r) < .25f) col = HEX(0x8a8278) * (.7f + rnd01(r) * .3f);
            mb.box(p - V(sz, 0, sz), p + V(sz, hh + sz * .3f, sz), col, rnd01(r) < .3f ? M_DIRT : b.pal[K_WALL].mat & 31, s);
        }
        return;
    }
    for (int j = 0; j < tmin(b.ny, b.cut); j++) for (int kk = 0; kk < b.nz; kk++) for (int i = 0; i < b.nx; i++) {
        int c = b.id(i, j, kk); int kind = b.k[c]; if (!kind) continue;
        const Part& p = b.pal[kind]; float hf = b.hp[c] / p.tough; u32 hsh = hash2(i * 31 + kk, j, b.seed);
        vec3 col = p.col * ((.94f + (hsh >> 8 & 255) / 255.f * .1f) * (.45f + .55f * hf)); int m = p.mat;
        vec3 lo = b.cellLo(i, j, kk), hi = lo + V(s, s, s); int f = 0;
        if (!b.solid(i - 1, j, kk)) f |= 1; if (!b.solid(i + 1, j, kk)) f |= 2; if (j > 0 && !b.solid(i, j - 1, kk)) f |= 4; if (j + 1 >= b.cut || !b.solid(i, j + 1, kk)) f |= 8; if (!b.solid(i, j, kk - 1)) f |= 16; if (!b.solid(i, j, kk + 1)) f |= 32;
        if (f) mb.box(lo, hi, col, m, s, f);
    }
}

static void propsMesh(const Zone& Z, std::vector<Vtx>& out) { out.clear(); MB mb = { &out }; for (auto& p : Z.props) if (!p.dead) propMesh(mb, p); }

// ------------------------------------------------------------------ collision helpers
// overlap of an oriented rectangle (centre c, unit axes f and r, half sizes hf along f and hr along r) with an
// axis-aligned rectangle, in the ground plane
static bool obbVsAabb(float cx, float cz, float fx, float fz, float hf, float hr, float x0, float z0, float x1, float z1) {
    float rx = -fz, rz = fx; float bx = (x0 + x1) * .5f, bz = (z0 + z1) * .5f, ex = (x1 - x0) * .5f, ez = (z1 - z0) * .5f; float dx = bx - cx, dz = bz - cz;
    if (fabsf(dx) > ex + fabsf(fx) * hf + fabsf(rx) * hr) return false;
    if (fabsf(dz) > ez + fabsf(fz) * hf + fabsf(rz) * hr) return false;
    if (fabsf(dx * fx + dz * fz) > hf + ex * fabsf(fx) + ez * fabsf(fz)) return false;
    if (fabsf(dx * rx + dz * rz) > hr + ex * fabsf(rx) + ez * fabsf(rz)) return false;
    return true;
}
struct CellRef { int b, c; };
static void cellsInBox(const Zone& Z, float cx, float cz, float fx, float fz, float hf, float hr, float yTop, std::vector<CellRef>& out) {
    float ext = hf + hr;
    for (int bi = 0; bi < (int)Z.blds.size(); bi++) {
        const Bld& b = Z.blds[bi]; if (b.state != 0) continue; vec3 lo = b.lo(), hi = b.hi();
        if (cx + ext < lo.x || cx - ext > hi.x || cz + ext < lo.z || cz - ext > hi.z) continue;
        int i0 = tmax(0, (int)floorf((cx - ext - lo.x) / b.bs)), i1 = tmin(b.nx - 1, (int)floorf((cx + ext - lo.x) / b.bs));
        int k0 = tmax(0, (int)floorf((cz - ext - lo.z) / b.bs)), k1 = tmin(b.nz - 1, (int)floorf((cz + ext - lo.z) / b.bs));
        int j1 = tmin(b.ny - 1, (int)floorf(yTop / b.bs));
        for (int j = 0; j <= j1; j++) for (int kk = k0; kk <= k1; kk++) for (int i = i0; i <= i1; i++) {
            int c = b.id(i, j, kk); if (!b.k[c]) continue; vec3 l = b.cellLo(i, j, kk);
            if (obbVsAabb(cx, cz, fx, fz, hf, hr, l.x, l.z, l.x + b.bs, l.z + b.bs)) { CellRef r = { bi, c }; out.push_back(r); }
        }
    }
}

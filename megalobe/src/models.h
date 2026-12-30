// models.h - what is not a building: cars, people, trees, helicopters, street furniture, all built out of voxels here and turned into
// meshes; and the paint on the ground. Colors are written as on screen; the last byte says what it is made of (see mesh.frag).
#pragma once
#include "city.h"
#include "art.h"

struct Vtx { float x, y, z; u8 r, g, b, m; i8 nx, ny, nz, pad; };
struct Range { u32 first, count; };
enum { X_PLAIN, X_GLASS, X_HEAD, X_TAIL, X_TINT, X_BLINK, X_WARM, X_LEAF, X_GLOW, X_RED, X_BLUE };
enum MeshId { M_SEDAN = P_KINDS, M_PICKUP, M_VAN, M_BUS, M_TRUCK, M_SPORT, M_HELI, M_ROTOR, M_TROTOR, M_MAN, M_MAN_A, M_MAN_B, M_LADY, M_LADY_A, M_LADY_B, M_CAB, M_PARCEL, M_CARRY, M_CHUTE, M_BLIMP, M_PLANE, M_BEACON, M_PINPOST, M_TAXI, M_POLICE, M_AMBULANCE, M_TRAIN, M_LINER, M_AIRTAXI, M_DRONE, M_PUFF, M_CRANE, M_GONDOLA, M_BIRD, M_BIRD_B, M_WEB, M_SPLAT, M_FIST, M_FIST_L, M_PALM, M_PALM_L, M_SUPER, M_BIKE, M_RIDER, M_FLYCAR, M_JET, M_GEAR, M_FLAME, M_PIT, M_DASH, M_POD, M_CABIN,
    M_BEATER, M_LIMO, M_CREW, M_KID = M_CREW + 32, M_KID_A, M_KID_B, M_DOG, M_DOG_B, M_BALL, M_DECK, M_BOOMBOX, M_FIRE, M_FIRE_B, M_PIGEON, M_PIGEON_B, M_SWIMMER, M_SWIMMER_B, M_SUNNED, M_CYCLIST, M_CYCLIST_B, M_RING, M_VALVE, M_SJET, M_SGEAR, MESHES }; // M_CREW: four people x eight poses
static const int LODS = 3;

struct Grid { // of voxels, 0 is air
    int nx, ny, nz; float s; std::vector<u32> c;
    Grid(int x, int y, int z, float s_) : nx(x), ny(y), nz(z), s(s_), c((size_t)x * y * z, 0) {}
    u32 at(int x, int y, int z) const { return x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz ? 0 : c[((size_t)y * nz + z) * nx + x]; }
    void set(int x, int y, int z, u32 q) { if (x >= 0 && y >= 0 && z >= 0 && x < nx && y < ny && z < nz) c[((size_t)y * nz + z) * nx + x] = q; }
    void box(int x0, int x1, int y0, int y1, int z0, int z1, u32 q) { for (int y = y0; y < y1; y++) for (int z = z0; z < z1; z++) for (int x = x0; x < x1; x++) set(x, y, z, q); }
    void two(int x0, int x1, int y0, int y1, int z0, int z1, u32 q) { box(x0, x1, y0, y1, z0, z1, q); box(nx - x1, nx - x0, y0, y1, z0, z1, q); } // on both sides
    void ball(float cx, float cy, float cz, float rx, float ry, float rz, u32 q, float rough = 0) {
        for (int y = 0; y < ny; y++) for (int z = 0; z < nz; z++) for (int x = 0; x < nx; x++) { float a = (x + .5f - cx) / rx, b = (y + .5f - cy) / ry, d = (z + .5f - cz) / rz; if (a * a + b * b + d * d < 1 + rough * (hf(x / 2 + y / 2 * 64, z / 2, 5) - .5f)) set(x, y, z, q); }
    }
    Grid half() const { // for further away
        Grid g((nx + 1) / 2, (ny + 1) / 2, (nz + 1) / 2, s * 2);
        for (int y = 0; y < g.ny; y++) for (int z = 0; z < g.nz; z++) for (int x = 0; x < g.nx; x++) { u32 best = 0; int n = 0; for (int k = 0; k < 8; k++) { u32 q = at(x * 2 + (k & 1), y * 2 + (k >> 1 & 1), z * 2 + (k >> 2)); if (q) { n++; if (!best || (q >> 24) == X_HEAD || (q >> 24) == X_TAIL) best = q; } } if (n >= 2) g.set(x, y, z, best); }
        return g;
    }
    void mesh(std::vector<Vtx>& o, float ox, float oy, float oz) const { // as few rectangles as it takes
        const int n[3] = { nx, ny, nz };
        std::vector<u32> m;
        for (int ax = 0; ax < 3; ax++) {
            const int U = (ax + 1) % 3, W = (ax + 2) % 3;
            for (int sd = 0; sd < 2; sd++)
                for (int a = 0; a < n[ax]; a++) {
                    m.assign((size_t)n[U] * n[W], 0);
                    bool any = false;
                    int p[3];
                    for (int v = 0; v < n[W]; v++) for (int u = 0; u < n[U]; u++) { p[ax] = a; p[U] = u; p[W] = v; u32 q = at(p[0], p[1], p[2]); if (!q) continue; p[ax] += sd ? 1 : -1; if (!at(p[0], p[1], p[2])) m[(size_t)v * n[U] + u] = q, any = true; }
                    if (!any) continue;
                    for (int v = 0; v < n[W]; v++)
                        for (int u = 0; u < n[U];) {
                            const u32 q = m[(size_t)v * n[U] + u];
                            if (!q) { u++; continue; }
                            int w = 1, h = 1;
                            while (u + w < n[U] && m[(size_t)v * n[U] + u + w] == q) w++;
                            for (bool same = true; v + h < n[W]; h++) { for (int i = 0; i < w && same; i++) same = m[(size_t)(v + h) * n[U] + u + i] == q; if (!same) break; }
                            for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) m[(size_t)(v + j) * n[U] + u + i] = 0;
                            Vtx k[4];
                            for (int i = 0; i < 4; i++) {
                                float f[3]; f[ax] = (float)(a + sd); f[U] = (float)(u + (i == 1 || i == 2 ? w : 0)); f[W] = (float)(v + (i >= 2 ? h : 0));
                                k[i] = { f[0] * s - ox, f[1] * s - oy, f[2] * s - oz, (u8)q, (u8)(q >> 8), (u8)(q >> 16), (u8)(q >> 24), 0, 0, 0, 0 };
                                (&k[i].nx)[ax] = sd ? 127 : -127;
                            }
                            static const int A[6] = { 0, 1, 2, 0, 2, 3 }, B[6] = { 0, 2, 1, 0, 3, 2 };
                            for (int i = 0; i < 6; i++) o.push_back(k[sd ? A[i] : B[i]]);
                            u += w;
                        }
                }
        }
    }
};
static inline u32 hx(u32 rgb, int m = 0) { return tmax(1u, (rgb >> 16 & 255)) | (rgb >> 8 & 255) << 8 | (rgb & 255) << 16 | (u32)m << 24; }
static inline u32 shade(u32 q, float k) { return (u32)clampf((q & 255) * k, 1, 255) | (u32)clampf((q >> 8 & 255) * k, 0, 255) << 8 | (u32)clampf((q >> 16 & 255) * k, 0, 255) << 16 | (q & 0xff000000u); }

struct Models {
    std::vector<Vtx> v;
    Range at[MESHES][LODS];
    float reach[MESHES];

    void put(int id, const Grid& g, float ox, float oy, float oz, int lods = 2) { // ox..: which point of the grid stands at its place, in meters
        Grid h = g;
        for (int l = 0; l < LODS; l++) {
            at[id][l].first = (u32)v.size();
            if (l < lods) { if (l) h = h.half(); h.mesh(v, ox, oy, oz); at[id][l].count = (u32)v.size() - at[id][l].first; }
            else at[id][l] = at[id][l - 1];
        }
        const float X = tmax(fabsf(ox), fabsf(g.nx * g.s - ox)), Y = tmax(fabsf(oy), fabsf(g.ny * g.s - oy)), Z = tmax(fabsf(oz), fabsf(g.nz * g.s - oz)); reach[id] = tmax(sqrtf(X * X + Y * Y + Z * Z), sqrtf(g.nx * g.nx + g.ny * g.ny + g.nz * g.nz * 1.0f) * g.s * .6f); // its place can be far outside of it, like that of a cockpit
    }
    void mid(int id, const Grid& g, int lods = 2) { put(id, g, g.nx * g.s / 2, 0, g.nz * g.s / 2, lods); }

    static Grid car(int L, int W, int H, int c0, int c1, int hood, int trunk, int slope0, int slope1, bool open_ = false) { // seen from the side: hood up to c0, cabin up to c1, trunk
        Grid g(W + 2, H, L, .125f);
        const u32 paint = hx(0xffffff, X_TINT), dark = hx(0x202226), glass = hx(0x26343c, X_GLASS), trim = hx(0x9a9ea2), line = hx(0xb8b8b8, X_TINT);
        const int belt = tmax(hood, trunk) + (hood == trunk ? 0 : 0);
        for (int z = 0; z < L; z++) {
            int h = z < c0 ? hood : z >= c1 ? trunk : H;
            if (z >= c0 && z < c1) h = tmin(H, tmin(hood + 1 + (z - c0) * H / slope0, trunk + 1 + (c1 - 1 - z) * H / slope1));
            for (int y = 2; y < h; y++)
                for (int x = 1; x <= W; x++) {
                    const bool side = x == 1 || x == W, up = y >= belt;
                    if (up && side) continue; // the cabin is a little narrower
                    const bool skin = up && (x == 2 || x == W - 1), top = y == h - 1;
                    u32 q = y == 2 ? dark : paint;
                    if (up && y < H - 1 && z >= c0 && z < c1) { bool post = skin && (z == (c0 + c1) / 2 || z == c1 - 2); q = (skin && !post) || top || (h < H) ? glass : post ? paint : glass; }
                    if (side && y > 2 && y < belt && (z == (c0 + c1) / 2 || z == c0 + 2)) q = line;
                    if (open_ && z >= c1 && y > 4 && x > 2 && x < W - 1 && z < L - 1) q = 0;
                    if ((z == 0 || z == L - 1) && (y == 2 || y == 3)) q = trim;
                    if (z == 0 && y > 3 && y < hood - 1) q = x < 5 || x > W - 4 ? hx(0xfff4dc, X_HEAD) : dark;
                    if (z == L - 1 && y > 4 && y < trunk - 1) q = x < 4 || x > W - 3 ? hx(0xd02018, X_TAIL) : q;
                    if (z == L - 1 && y == 4 && abs(x - (W + 1) / 2) < 2) q = hx(0xe8e4d0);
                    if (q) g.set(x, y, z, q);
                }
        }
        g.two(0, 1, belt, belt + 2, c0 + 2, c0 + 3, paint); // mirrors
        for (int k = 0; k < 2; k++) { // wheels
            const float cz = k ? L * .80f : L * .20f;
            for (int z = 0; z < L; z++) for (int y = 0; y < 7; y++) { float r = sqrtf((z + .5f - cz) * (z + .5f - cz) + (y + .5f - 2.6f) * (y + .5f - 2.6f)); if (r < 3.6f) g.two(1, 3, y, y + 1, z, z + 1, r < 2.7f ? (r < 1.3f ? trim : hx(0x17181a)) : 0); if (r < 3.6f && r >= 2.7f && y > 1) g.two(3, 4, y, y + 1, z, z + 1, dark); }
        }
        return g;
    }
    static Grid person(int pose, bool lady) {
        Grid g(6, 14, 7, .125f);
        const u32 skin = hx(lady ? 0xc58f6c : 0xa87452), hair = hx(lady ? 0x5a2f1c : 0x231a16), shirt = hx(0xffffff, X_TINT), pants = hx(lady ? 0x38404e : 0x2b2d33), shoe = hx(0x1b1a1a);
        const int f = pose == 0 ? 0 : pose == 1 ? 1 : -1;
        for (int s = 0; s < 2; s++) { const int x = s ? 3 : 1, d = s ? -f : f; for (int y = 0; y < 6; y++) { int o = d * (y < 2 ? 2 : y < 4 ? 1 : 0); g.box(x, x + 2, y, y + 1, 3 + o, 5 + o - 1 + (y == 0), y == 0 ? shoe : pants); } int a = -d; g.box(s ? 5 : 0, s ? 6 : 1, 8, 11, 3, 4, shirt); g.box(s ? 5 : 0, s ? 6 : 1, 6, 8, 3 + a, 4 + a, skin); }
        g.box(1, 5, 6, 11, 2, 4, shirt); g.box(1, 5, 6, 7, 2, 4, pants); g.box(2, 4, 11, 13, 2, 4, skin); g.box(2, 4, 13, 14, 2, 4, hair); g.box(2, 4, 12, 14, 4, 5, hair); if (lady) g.box(2, 4, 9, 13, 4, 5, hair), g.box(5, 6, 5, 8, 2, 5, hx(0x8a4a2a));
        return g;
    }
    enum Pose { Q_STAND, Q_STEP, Q_STEP_B, Q_SIT, Q_CHEER, Q_POINT, Q_SPRAY, Q_GUITAR };
    static Grid crew(int who, int pose) { // who: 0 and 1 as above, 2 in a hood, 3 in a coat and a hat. Looks toward z = 0; its feet stand around 6, 7.5
        Grid g(12, 18, 14, .125f); static const u32 SK[4] = { 0xa87452, 0xc58f6c, 0xd6a582, 0x7a4e36 }, PA[4] = { 0x2b2d33, 0x38404e, 0x4a4e48, 0x1c1e24 }; const u32 skin = hx(SK[who]), hair = hx(who == 1 ? 0x5a2f1c : 0x231a16), top = hx(0xffffff, X_TINT), low = hx(PA[who]), shoe = hx(who == 2 ? 0xe0ddd4 : 0x1b1a1a);
        const bool sit = pose == Q_SIT; const int u = sit ? -2 : 0, f = pose == Q_STEP ? 1 : pose == Q_STEP_B ? -1 : 0, X = 3;
        for (int s = 0; s < 2; s++) { const int x = X + (s ? 3 : 1), d = s ? -f : f; if (sit) { g.box(x, x + 2, 4, 6, 3, 8, low); g.box(x, x + 2, 1, 4, 3, 5, low); g.box(x, x + 2, 0, 1, 2, 5, shoe); } else for (int y = 0; y < 6; y++) { const int o = d * (y < 2 ? 2 : y < 4 ? 1 : 0); g.box(x, x + 2, y, y + 1, 6 + o - (y == 0), 8 + o, y == 0 ? shoe : low); } }
        g.box(X + 1, X + 5, 6 + u, 11 + u, 6, 8, top); if (who != 3) g.box(X + 1, X + 5, 6 + u, 7 + u, 6, 8, low); if (who == 3 && !sit) g.box(X + 1, X + 5, 4, 7, 6, 8, top); g.box(X + 2, X + 4, 11 + u, 13 + u, 6, 8, skin);
        if (who == 2) { g.box(X + 2, X + 4, 13 + u, 14 + u, 6, 9, top); g.box(X + 2, X + 4, 11 + u, 13 + u, 8, 9, top); } else if (who == 3) { g.box(X + 1, X + 5, 13 + u, 14 + u, 5, 9, hair); g.box(X + 2, X + 4, 14 + u, 15 + u, 6, 8, hair); } else { g.box(X + 2, X + 4, 13 + u, 14 + u, 6, 8, hair); g.box(X + 2, X + 4, 12 + u, 14 + u, 8, 9, hair); if (who == 1) g.box(X + 2, X + 4, 9 + u, 13 + u, 8, 9, hair); }
        for (int s = 0; s < 2; s++) { const int x = X + (s ? 5 : 0), d = s ? f : -f; if (pose == Q_CHEER) { g.box(x, x + 1, 9, 13, 6, 8, top); g.box(x, x + 1, 13, 15, 6, 7, skin); } // both arms up
            else if ((pose == Q_POINT || pose == Q_SPRAY) && s) { g.box(x, x + 1, 9, 11, 5, 8, top); g.box(x, x + 1, 10, 11, 3, 5, top); g.box(x, x + 1, 10, 11, 2, 3, skin); if (pose == Q_SPRAY) g.box(x, x + 1, 11, 13, 2, 3, hx(0xe03878)), g.box(x, x + 1, 9, 10, 2, 3, hx(0xe03878)); }
            else if (pose == Q_GUITAR) { g.box(x, x + 1, 8, 11, 6, 8, top); g.box(x, x + 1, 8, 9, 4, 6, top); if (s) g.box(x - 1, x + 1, 7, 8, 4, 5, skin); else g.box(x, x + 1, 9, 10, 4, 5, skin); }
            else if (sit) { g.box(x, x + 1, 6, 9, 6, 7, top); g.box(x, x + 1, 6, 7, 4, 6, skin); } else { g.box(x, x + 1, 8, 11, 6, 8, top); g.box(x, x + 1, 6, 8, 6 + d, 7 + d, skin); } }
        if (pose == Q_GUITAR) { const u32 wood = hx(0xc07a3a), neck = hx(0x4a2c1c); g.box(X + 2, X + 6, 6, 9, 5, 6, wood); g.box(X + 5, X + 7, 6, 10, 5, 6, wood); g.set(X + 4, 7, 5, hx(0x1c1210)); for (int k = 0; k < 5; k++) g.set(X + 2 - k, 8 + (k + 1) / 2, 5, neck); g.box(X - 3, X - 2, 10, 12, 5, 6, neck); } // held against the belly, the left hand around the neck
        return g;
    }
    static Grid kid(int pose) { Grid g(6, 11, 7, .125f); const int f = pose == 1 ? 1 : pose == 2 ? -1 : 0; for (int s = 0; s < 2; s++) { const int x = s ? 3 : 2, d = s ? -f : f; for (int y = 0; y < 4; y++) { const int o = y < 2 ? d : 0; g.box(x, x + 1, y, y + 1, 3 + o, 4 + o + (y > 1), hx(y ? 0x33507a : 0xe8e4da)); } g.box(s ? 4 : 1, s ? 5 : 2, pose ? 6 : 4, 8, 3 - (pose ? d : 0), 4 - (pose ? d : 0), hx(0xffffff, X_TINT)); } g.box(2, 4, 4, 8, 3, 5, hx(0xffffff, X_TINT)); g.box(2, 4, 8, 10, 2, 4, hx(0xb98260)); g.box(2, 4, 9, 11, 3, 5, hx(0x3a2418)); return g; }
    static Grid dog(int step) { Grid g(4, 7, 10, .125f); const u32 fur = hx(0xffffff, X_TINT), d = hx(0x1a1614); g.box(1, 3, 2, 4, 3, 8, fur); g.box(1, 3, 3, 6, 1, 3, fur); g.box(1, 3, 3, 4, 0, 1, fur); g.set(1, 4, 0, 0); g.box(1, 3, 4, 5, 0, 1, d); g.box(1, 2, 6, 7, 2, 3, fur); g.box(2, 3, 6, 7, 2, 3, fur); g.box(1, 2, 4, 6, 8, 9, fur); for (int k = 0; k < 4; k++) { const int z = (k & 2 ? 7 : 3) + (step && (k == 0 || k == 3) ? 1 : step ? -1 : 0); g.box(k & 1 ? 2 : 1, k & 1 ? 3 : 2, 0, 2, z, z + 1, fur); } return g; }
    static void rust(Grid& g, bool dead) { // left out in the rain for twenty years
        for (int y = 0; y < g.ny; y++) for (int z = 0; z < g.nz; z++) for (int x = 0; x < g.nx; x++) { const u32 q = g.at(x, y, z); if (!q) continue; const float a = hf(x / 3 + y / 2 * 32, z / 3, 7), b = hf(x + y * 32, z, 8); const int m = q >> 24; if (m == X_TINT) { if (z >= g.nz * 2 / 5 && z < g.nz * 3 / 5 && x < 3) g.set(x, y, z, hx(0x6e7276)); else if (a < (dead ? .55f : .20f)) g.set(x, y, z, hx(b < .5f ? 0x7a4426 : 0x643820)); } else if (dead && (m == X_GLASS || m == X_HEAD || m == X_TAIL)) g.set(x, y, z, m == X_GLASS && a < .6f ? 0 : hx(0x1a1c1e)); }
    }
    void street() { // people, and what stands about where they live
        const u32 iron = hx(0x3a3e42), grey = hx(0x8a8e90), white = hx(0xe4e2da), dark = hx(0x1c1f23), wood = hx(0x8a5c34), tint = hx(0xffffff, X_TINT);
        for (int w = 0; w < 4; w++) for (int p = 0; p < 8; p++) put(M_CREW + w * 8 + p, crew(w, p), .75f, 0, .9375f, 1);
        for (int k = 0; k < 3; k++) mid(M_KID + k, kid(k), 1); for (int k = 0; k < 2; k++) mid(M_DOG + k, dog(k), 1);
        { Grid g = car(38, 14, 12, 12, 30, 8, 8, 5, 5); rust(g, false); g.box(9, 13, 2, 4, 0, 1, 0); g.box(11, 13, 5, 7, 0, 1, dark); mid(M_BEATER, g, 3); }
        { Grid g = car(62, 14, 12, 12, 56, 7, 8, 5, 6); for (int z = 20; z < 50; z += 10) g.two(2, 3, 8, 11, z, z + 1, hx(0xffffff, X_TINT)); g.box(6, 10, 4, 7, 0, 1, hx(0xd8dcdf)); g.box(7, 9, 7, 9, 1, 2, hx(0xd8dcdf)); mid(M_LIMO, g, 3); }
        { Grid c = car(37, 14, 12, 11, 30, 7, 8, 5, 6); rust(c, true); Grid g(16, 13, 37, .125f); for (int y = 0; y < 12; y++) for (int z = 0; z < 37; z++) for (int x = 0; x < 16; x++) { u32 q = c.at(x, y, z); if (z < 9 && y == 6) q = z > 1 && x > 2 && x < 13 ? (hf(x / 2, z / 2, 3) < .5f ? dark : hx(0x54402e)) : q; g.set(x, y, z, q); } for (int z : { 5, 28 }) { g.two(1, 4, 0, 6, z, z + 5, dark); g.two(1, 4, 0, 2, z + 1, z + 4, hx(0x8c8880)); } mid(P_WRECK, g, 3); } // on bricks: the wheels went long ago, the lid too
        { Grid g(16, 12, 9, .125f); const u32 c = hx(0x2f5a44), c2 = hx(0x264a38); g.box(0, 16, 1, 9, 0, 9, c); g.box(1, 15, 3, 9, 1, 8, dark); for (int x = 2; x < 15; x += 3) g.box(x, x + 1, 2, 8, 0, 1, c2); g.box(0, 9, 9, 10, 0, 9, iron); g.box(9, 16, 9, 12, 8, 9, iron); g.ball(12, 9, 5, 3, 2, 3, hx(0x24262a)); g.box(10, 12, 9, 11, 3, 5, hx(0xb98a56)); g.two(1, 3, 0, 1, 1, 3, dark); g.two(1, 3, 0, 1, 6, 8, dark); g.box(4, 12, 4, 6, 0, 1, hx(0xc8c4b4)); mid(P_DUMPSTER, g); }
        { Grid g(14, 8, 10, .125f); g.ball(4, 2, 4, 3.5f, 3.4f, 3.5f, hx(0x1e2024)); g.ball(9.5f, 1.8f, 6, 3.3f, 3, 3.2f, hx(0x2a2d32)); g.ball(6.5f, 4.4f, 5, 2.8f, 2.6f, 2.6f, hx(0x24272b)); g.box(10, 14, 0, 3, 0, 4, hx(0xb98a56)); g.box(11, 12, 3, 4, 1, 3, hx(0xe8e0d0)); g.box(0, 1, 0, 2, 8, 9, hx(0x3a8a5a)); g.box(2, 3, 0, 2, 9, 10, hx(0x8a5a2a)); mid(P_TRASH, g); }
        { Grid g(6, 8, 6, .125f); for (int y = 0; y < 8; y++) for (int z = 0; z < 6; z++) for (int x = 0; x < 6; x++) { const float r = (x - 2.5f) * (x - 2.5f) + (z - 2.5f) * (z - 2.5f); if (r < 8.6f && (r > 4 || y < 6)) g.set(x, y, z, r < 4 && y == 5 ? hx(0xff8a30, X_WARM) : (y == 2 || y == 5) ? hx(0x4a3226) : hf(x, y * 8 + z, 3) < .12f ? hx(0xff7a20, X_WARM) : hx(0x6a4430)); } mid(P_BARREL, g); }
        for (int k = 0; k < 2; k++) { Grid g(6, 9, 6, .125f); for (int y = 0; y < 9; y++) for (int z = 0; z < 6; z++) for (int x = 0; x < 6; x++) { const float a = x + .5f - 3 - (y > 3 ? (k ? .7f : -.6f) : 0), b = z + .5f - 3 + (y > 4 ? (k ? -.5f : .6f) : 0); if (a * a + b * b < powf(2.5f * (1 - y / 9.f), 2) && hf(x + k * 9, y * 8 + z, 5) < .86f) g.set(x, y, z, hx(0xffffff, X_GLOW)); } mid(M_FIRE + k, g, 1); }
        { Grid g(16, 32, 12, .125f); g.box(7, 9, 0, 28, 10, 12, iron); g.box(7, 9, 26, 28, 4, 11, iron); g.box(1, 15, 22, 31, 3, 4, white); g.box(5, 6, 24, 28, 2, 3, hx(0xd03a20)); g.box(10, 11, 24, 28, 2, 3, hx(0xd03a20)); g.box(5, 11, 28, 29, 2, 3, hx(0xd03a20)); g.box(6, 10, 24, 25, 2, 4, hx(0xe05a20)); Grid h(16, 32, 16, .125f); for (int y = 0; y < 32; y++) for (int z = 0; z < 16; z++) for (int x = 0; x < 16; x++) h.set(x, y, z, z >= 4 ? g.at(x, y, z - 4) : 0); for (int k = 0; k < 24; k++) { const float a = k * PI / 12; h.set((int)(8 + cosf(a) * 2.6f), 24, (int)(4 + sinf(a) * 2.6f), hx(0xf05a20)); if (k & 1) for (int y = 21; y < 24; y++) h.set((int)(8 + cosf(a) * (2.6f - (24 - y) * .3f)), y, (int)(4 + sinf(a) * (2.6f - (24 - y) * .3f)), white); } put(P_HOOP, h, 1, 0, 1.8f, 2); } // the ring is 1.3 m in front of the post, 3 m up
        { Grid g(66, 19, 3, .125f); g.two(0, 2, 0, 18, 0, 2, wood); g.two(0, 2, 17, 18, 0, 3, wood); g.box(1, 65, 17, 18, 1, 2, hx(0xc8c4b8)); static const u32 C[8] = { 0xe8e4da, 0xc8483a, 0x3a6aa0, 0xe8c050, 0xe8e4da, 0x4a8a5a, 0xd08aa0, 0x34383e }; for (int k = 0; k < 8; k++) { const int x = 5 + k * 7, h = 5 + (k * 5 % 4) * 2; const u32 c = hx(C[k]); if (k % 3 == 1) { g.box(x, x + 5, 17 - h, 17, 1, 2, c); g.box(x + 2, x + 3, 17 - h, 14, 1, 2, 0); } else if (k % 3 == 2) { g.box(x + 1, x + 4, 17 - h, 17, 1, 2, c); g.box(x, x + 5, 14, 17, 1, 2, c); } else g.box(x, x + 6, 17 - h, 17, 1, 2, c); } mid(P_LAUNDRY, g); }
        { Grid g(17, 8, 7, .125f); const u32 c = hx(0x7a5a3a), d = hx(0x65482c); g.box(0, 17, 1, 3, 0, 7, c); g.box(2, 15, 3, 4, 0, 5, hx(0x8c6a44)); g.box(2, 15, 3, 8, 5, 7, c); g.two(0, 2, 3, 6, 0, 7, d); g.box(8, 9, 3, 8, 4, 6, d); g.box(4, 6, 3, 4, 1, 3, hx(0xc8b890)); g.two(0, 1, 0, 1, 0, 1, dark); g.two(0, 1, 0, 1, 6, 7, dark); mid(P_SOFA, g); }
        { Grid g(26, 14, 26, .25f); const u32 st = hx(0xdcd4c2), st2 = hx(0xc8bfac), wa = hx(0x5ab4c4, X_GLASS), fo = hx(0xdff2f4); for (int z = 0; z < 26; z++) for (int x = 0; x < 26; x++) { const float a = x + .5f - 13, b = z + .5f - 13, r = sqrtf(a * a + b * b); if (r < 12.8f) g.box(x, x + 1, 0, r > 11.2f ? 3 : 1, z, z + 1, r > 11.2f ? st : st2); if (r <= 11.2f) g.set(x, 1, z, wa); if (r < 5.4f && r > 4) g.set(x, 7, z, st); if (r <= 4) g.set(x, 6, z, st2), g.set(x, 7, z, wa); if (r < 2.2f) g.box(x, x + 1, 1, 6, z, z + 1, st); if (r < 1.2f) g.box(x, x + 1, 7, 11, z, z + 1, st); if (r < 2.6f && r > 1) g.set(x, 11, z, st); }
          for (int k = 0; k < 8; k++) { const float a = k * PI / 4; for (int s = 0; s < 12; s++) { const float u = s / 11.f, r = 1 + 3.8f * u; g.set((int)(13 + cosf(a) * r), (int)(12 - 4.6f * u * u), (int)(13 + sinf(a) * r), fo); const float r2 = 5.2f + 3 * u; if (s < 11) g.set((int)(13 + cosf(a + .39f) * r2), (int)(7.5f - 5.6f * u * u), (int)(13 + sinf(a + .39f) * r2), fo); } } g.box(12, 14, 11, 14, 12, 14, fo); mid(P_FOUNTAIN, g); }
        { Grid c = crew(3, Q_POINT), g(14, 34, 16, .125f); const u32 st = hx(0xd8d0c0), br = hx(0x4c6e5e), br2 = hx(0x3c5a4c); g.box(1, 13, 0, 3, 2, 14, st); g.box(2, 12, 3, 14, 3, 13, st); g.box(1, 13, 14, 16, 2, 14, st); g.box(4, 10, 7, 11, 2, 3, hx(0x8a6a34)); for (int y = 0; y < c.ny; y++) for (int z = 0; z < c.nz; z++) for (int x = 0; x < c.nx; x++) if (c.at(x, y, z)) g.set(x + 1, y + 16, z + 1, hf(x + y * 16, z, 3) < .3f ? br2 : br); mid(P_STATUE, g); } // whoever paid for the park
        { Grid g(10, 18, 10, .125f); const u32 st = hx(0xe0d8c8); g.box(2, 8, 0, 1, 2, 8, st); g.box(3, 7, 1, 3, 3, 7, st); g.box(1, 9, 3, 7, 1, 9, st); g.box(0, 10, 7, 8, 0, 10, st); g.ball(5, 12.5f, 5, 4.6f, 4.8f, 4.6f, hx(0x4c7a34, X_LEAF), .15f); mid(P_URN, g); }
        { Grid g(26, 22, 26, .125f); for (int z = 0; z < 26; z++) for (int x = 0; x < 26; x++) { const float a = x + .5f - 13, b = z + .5f - 13, r = tmax(fabsf(a), fabsf(b)); if (r < 11) g.set(x, 20 - (int)(r / 3.4f), z, (int)(x / 3 + z / 3) & 1 ? tint : hx(0xe8e4d8)); if (a * a + b * b < 16) g.set(x, 6, z, white); } g.box(12, 14, 0, 21, 12, 14, wood); g.box(11, 15, 0, 1, 11, 15, iron); g.box(10, 11, 7, 8, 12, 13, white); g.box(15, 16, 7, 9, 13, 14, hx(0x7a2a30));
          for (int k = 0; k < 4; k++) { const int cx = 13 + (k == 1 ? 8 : k == 3 ? -8 : 0), cz = 13 + (k == 0 ? -8 : k == 2 ? 8 : 0); g.box(cx - 2, cx + 2, 3, 4, cz - 2, cz + 2, wood); for (int s = 0; s < 4; s++) { const int x = cx + (s & 1 ? 1 : -2), z = cz + (s & 2 ? 1 : -2); g.box(x, x + 1, 0, 3, z, z + 1, iron); } const int bx0 = k == 1 ? cx + 2 : k == 3 ? cx - 3 : cx - 2, bz0 = k == 2 ? cz + 2 : k == 0 ? cz - 3 : cz - 2; g.box(bx0, bx0 + (k & 1 ? 1 : 4), 3, 8, bz0, bz0 + (k & 1 ? 4 : 1), wood); } mid(P_PARASOL, g); }
        { Grid g(6, 8, 16, .125f); const u32 c = hx(0xece6d8); g.box(0, 6, 2, 3, 0, 11, c); for (int k = 0; k < 5; k++) g.box(0, 6, 2 + k, 4 + k, 11 + k, 12 + k, c); g.two(0, 1, 0, 2, 1, 2, wood); g.two(0, 1, 0, 2, 10, 11, wood); mid(P_LOUNGER, g); }
        { Grid g(26, 21, 13, .125f); g.two(0, 1, 0, 18, 1, 2, wood); g.two(0, 1, 0, 20, 11, 12, wood); for (int x = 0; x < 26; x++) for (int z = 0; z < 13; z++) g.set(x, 17 + z / 5, z, x / 3 & 1 ? tint : hx(0xe8e4d8)); g.box(0, 26, 15, 17, 0, 1, tint); for (int x = 1; x < 26; x += 4) g.box(x, x + 2, 15, 16, 0, 1, 0); g.box(0, 26, 5, 6, 1, 8, wood); g.two(1, 2, 0, 5, 2, 3, wood); g.two(1, 2, 0, 5, 6, 7, wood); static const u32 F[5] = { 0xd83a28, 0xe89a28, 0x5a9a38, 0xe8d050, 0x7a3a78 }; for (int k = 0; k < 5; k++) { g.box(1 + k * 5, 5 + k * 5, 6, 7, 2, 8, hx(0xa87848)); for (int x = 0; x < 4; x++) for (int z = 0; z < 5; z++) if (hf(x + k * 4, z, 6) < .85f) g.set(1 + k * 5 + x, 7, 2 + z, shade(hx(F[k]), .85f + .3f * hf(x, z, k))); } mid(P_STALL, g); }
        { Grid g(33, 17, 1, .125f); for (int y = 1; y < 15; y++) for (int x = 1; x < 32; x++) if ((x + y) % 4 == 0 || (x - y + 64) % 4 == 0) g.set(x, y, 0, hx(0x8c9094)); g.box(0, 33, 15, 16, 0, 1, grey); g.two(0, 1, 0, 17, 0, 1, grey); mid(P_FENCE, g, 1); }
        { Grid g(28, 20, 10, .125f); const u32 r = hx(0xc8402c), y_ = hx(0xe0b030); g.box(0, 28, 18, 19, 4, 5, r); for (int k = 0; k < 18; k++) { const int o = (18 - k) * 4 / 18; g.two(0, 1, k, k + 1, 4 - o, 5 - o, r); g.two(0, 1, k, k + 1, 4 + o, 5 + o, r); } for (int s = 0; s < 2; s++) { const int x = 6 + s * 11; g.box(x, x + 5, 3, 4, 3, 6, y_); g.box(x, x + 1, 4, 18, 4, 5, iron); g.box(x + 4, x + 5, 4, 18, 4, 5, iron); } mid(P_SWING, g); }
        { Grid g(7, 9, 5, .125f); for (int y = 0; y < 9; y++) for (int x = 0; x < 7; x++) { const float a = x + .5f - 3.5f, b = y + .5f - 5.5f, r = a * a + b * b; if (r < 12) g.set(x, y, r < 4 ? 3 : 2, hx(0xc4c8ca)); } g.box(3, 4, 0, 4, 3, 5, iron); g.box(3, 4, 3, 4, 0, 2, iron); g.box(3, 4, 4, 6, 0, 1, dark); mid(P_DISH, g); }
        { Grid g(3, 3, 3, .1f); g.box(0, 3, 0, 3, 0, 3, hx(0xd8702a)); g.box(1, 2, 0, 3, 0, 3, hx(0xc05a1e)); mid(M_BALL, g, 1); }
        { Grid g(4, 2, 10, .09f); g.box(0, 4, 1, 2, 0, 10, hx(0x2a2420)); g.two(0, 1, 0, 1, 2, 3, white); g.two(0, 1, 0, 1, 7, 8, white); mid(M_DECK, g, 1); }
        { Grid g(9, 6, 3, .1f); g.box(0, 9, 0, 5, 0, 3, hx(0x2a2d32)); g.two(1, 3, 1, 3, 0, 1, grey); g.box(3, 6, 3, 4, 0, 1, hx(0xffb040, X_WARM)); g.two(1, 2, 5, 6, 1, 2, grey); g.box(1, 8, 5, 6, 1, 2, grey); mid(M_BOOMBOX, g, 1); }
        for (int k = 0; k < 2; k++) { Grid g(4, 5, 7, .06f); const u32 b = hx(0x8088a0), n = hx(0x3a7a6a); g.box(1, 3, 1, 3, 1, 5, b); g.box(0, 4, 2, 3, 2, 5, hx(0x6c7488)); g.box(1, 3, 1, 2, 5, 7, hx(0x4c5264)); if (k) g.box(1, 3, 1, 3, 0, 1, n), g.set(1, 0, 0, hx(0xd0a040)); else g.box(1, 3, 3, 5, 0, 2, n), g.set(1, 3, 0, hx(0xd0a040)); g.set(1, 0, 3, hx(0xd05040)); g.set(2, 0, 3, hx(0xd05040)); mid(M_PIGEON + k, g, 1); }
        for (int k = 0; k < 2; k++) { Grid g(10, 5, 9, .125f); const u32 s = hx(k ? 0xa87452 : 0xc58f6c), c = hx(0xffffff, X_TINT); g.box(4, 6, 1, 3, 3, 5, s); g.box(4, 6, 3, 4, 3, 5, c); g.box(3, 7, 0, 1, 4, 8, s); if (k) g.box(7, 8, 0, 1, 0, 5, s), g.box(2, 3, 0, 1, 5, 8, s); else g.box(2, 3, 0, 1, 0, 5, s), g.box(7, 8, 0, 1, 5, 8, s); mid(M_SWIMMER + k, g, 1); }
        { Grid g(6, 8, 16, .125f); const u32 s = hx(0xc58f6c), c = hx(0xffffff, X_TINT); g.two(1, 3, 3, 4, 0, 6, s); g.two(1, 3, 3, 5, 0, 1, s); g.box(1, 5, 3, 4, 6, 8, c); g.box(1, 5, 3, 4, 8, 11, s); g.two(0, 1, 3, 4, 6, 11, s); for (int k = 0; k < 2; k++) g.box(2, 4, 5 + k, 7 + k, 11 + k, 13 + k, s); g.box(2, 4, 6, 8, 13, 14, hx(0x5a2f1c)); g.box(2, 4, 7, 8, 11, 12, dark); g.box(1, 5, 4, 5, 10, 12, s); put(M_SUNNED, g, .375f, 0, 1, 1); } // lies on a P_LOUNGER
        for (int f = 0; f < 2; f++) { // someone on a bicycle who brings food
            Grid g(12, 36, 32, .0625f); const u32 fr = hx(0xd0d4d6), leg = hx(0x2b2d33), sk = hx(0xa87452); for (float cz : { 7.f, 25.f }) for (int z = 0; z < 32; z++) for (int y = 0; y < 12; y++) { const float a = z + .5f - cz, b = y + .5f - 5.5f, r = sqrtf(a * a + b * b); if (r < 5.6f && r > 4.2f) g.box(5, 7, y, y + 1, z, z + 1, dark); else if (r < 1.2f) g.box(5, 7, y, y + 1, z, z + 1, grey); }
            for (int k = 0; k < 10; k++) g.box(5, 7, 5 + k, 6 + k, 16 + k / 4, 17 + k / 4, fr), g.box(5, 7, 5 + k, 6 + k, 15 - k * 7 / 10, 16 - k * 7 / 10, fr); g.box(5, 7, 14, 15, 9, 18, fr); for (int k = 0; k < 11; k++) g.box(5, 7, 5 + k, 6 + k, 7 + k / 5, 8 + k / 5, fr); g.box(5, 7, 5, 6, 16, 25, fr); g.box(2, 10, 17, 18, 9, 10, dark); g.box(5, 7, 15, 18, 9, 10, fr); g.box(4, 8, 16, 17, 17, 21, dark);
            g.box(4, 8, 17, 20, 16, 20, leg); for (int y = 20; y < 29; y++) { const int z = 17 - (y - 20) / 3; g.box(3, 9, y, y + 1, z - 2, z + 2, tint); } g.box(5, 7, 29, 30, 12, 14, sk); g.box(4, 8, 30, 34, 10, 14, sk); g.box(4, 8, 33, 35, 10, 15, hx(0xe8e4da)); for (int k = 0; k < 8; k++) g.two(2, 3, 26 - k, 28 - k, 12 - k * 3 / 7, 14 - k * 3 / 7, k < 6 ? tint : sk); g.two(2, 3, 17, 19, 9, 11, sk);
            for (int s = 0; s < 2; s++) { const bool up = s == f; const int x = s ? 7 : 3, fy = up ? 7 : 2, fz = up ? 17 : 14, ky = up ? 17 : 13, kz = up ? 9 : 11; for (int k = 0; k <= 8; k++) { const int y = 17 + (ky - 17) * k / 8, z = 16 + (kz - 16) * k / 8; g.box(x, x + 2, y, y + 2, z, z + 3, leg); const int y2 = ky + (fy - ky) * k / 8, z2 = kz + (fz - kz) * k / 8; g.box(x, x + 2, y2, y2 + 2, z2, z2 + 2, leg); } g.box(x, x + 2, fy - 1, fy + 1, fz - 2, fz + 2, white); } g.box(2, 10, 21, 30, 18, 27, tint); g.box(2, 10, 24, 25, 18, 27, white); put(M_CYCLIST + f, g, .375f, 0, 1, 2); }
    }
    static Grid tree(int kind) {
        const int n = kind == 1 ? 18 : 26, h = kind == 1 ? 40 : 34;
        Grid g(n, h, n, .25f);
        const float c = n / 2.0f;
        const u32 bark = hx(0x5e4a3a), leaf[3] = { hx(kind == 2 ? 0x8aa04a : 0x5f8238, X_LEAF), hx(kind == 2 ? 0x9cae52 : 0x6e9240, X_LEAF), hx(kind == 2 ? 0x748c3e : 0x4e6e30, X_LEAF) };
        if (kind == 1) g.ball(c, 24, c, 6.5f, 15, 6.5f, leaf[0], .5f);
        else { g.ball(c, 22, c, 10, 8.5f, 10, leaf[0], .5f); g.ball(c - 4, 18, c + 3, 7.5f, 6, 7.5f, leaf[0], .6f); g.ball(c + 5, 19, c - 3, 7, 6, 7, leaf[0], .6f); g.ball(c + 1, 28, c + 2, 6, 5, 6, leaf[0], .6f); }
        for (int y = 0; y < h; y++) for (int z = 0; z < n; z++) for (int x = 0; x < n; x++) if (g.at(x, y, z)) { u32 r = hs3(x + z * 64, y, kind); if (r % 100 < 16) g.set(x, y, z, 0); else g.set(x, y, z, shade(leaf[r / 100 % 3], .78f + .30f * y / h)); }
        g.box((int)c - 1, (int)c + 1, 0, kind == 1 ? 14 : 18, (int)c - 1, (int)c + 1, bark);
        if (kind != 1) for (int k = 0; k < 6; k++) g.box((int)c - 1 - k, (int)c - k, 11 + k, 13 + k, (int)c, (int)c + 1, bark), g.box((int)c + k, (int)c + 1 + k, 12 + k, 14 + k, (int)c - 1, (int)c, bark);
        return g;
    }
    static void words(Grid& g, const char* s, int x, int y, int z, u32 q) { for (; *s; s++) { const Glyph* l = glyphOf(*s); if (l) for (int r = 0; r < 9; r++) for (int u = 0; u < l->w; u++) if (l->r[r] >> (7 - u) & 1) g.set(x + u, y + 8 - r, z, q); x += (l ? l->w : 3) + 2; } }

    static void onto(Grid& g, const Grid& a, int dx, int dy = 0) { for (int y = 0; y < a.ny; y++) for (int z = 0; z < a.nz; z++) for (int x = 0; x < a.nx; x++) if (const u32 q = a.at(x, y, z)) g.set(x + dx, y + dy, z, q); }
    void fast() { // what one saves up for
        const u32 p = hx(0xffffff, X_TINT), p2 = hx(0xd2d2d2, X_TINT), dark = hx(0x1a1c1f), iron = hx(0x3a3e42), grey = hx(0x8a8e90), gl = hx(0x22323a, X_GLASS), red = hx(0xd02018, X_TAIL), lamp = hx(0xfff4dc, X_HEAD);
        { // the super car: a wedge with a wing
            Grid g(18, 12, 38, .125f); onto(g, car(38, 16, 9, 11, 31, 5, 6, 9, 13), 0);
            for (int z = 0; z < 38; z++) for (int x = 8; x < 10; x++) for (int y = 11; y >= 0; y--) if (const u32 q = g.at(x, y, z)) { if ((q >> 24) == X_TINT && y > 3) g.set(x, y, z, dark); break; } // a stripe down the middle
            g.two(4, 7, 4, 5, 5, 8, dark); g.two(1, 2, 3, 6, 21, 26, dark); g.box(1, 17, 2, 3, 0, 1, dark); g.two(1, 5, 4, 5, 0, 1, lamp); g.box(5, 13, 3, 4, 0, 1, dark); g.box(2, 16, 4, 5, 37, 38, red); g.box(3, 15, 5, 6, 37, 38, dark); g.two(6, 8, 2, 3, 37, 38, grey);
            for (int z = 27; z < 31; z += 2) g.box(5, 13, 6, 9, z, z + 1, dark); g.two(3, 4, 6, 9, 34, 35, dark); g.box(1, 17, 9, 10, 33, 37, dark); g.two(1, 2, 8, 11, 33, 38, p); mid(M_SUPER, g, 3);
        }
        { // the flying car: a fan over every wheel, two fins
            Grid g(28, 13, 40, .125f); onto(g, car(40, 14, 11, 12, 31, 6, 7, 7, 8), 6);
            for (float cz : { 8.f, 32.f }) for (int z = 0; z < 40; z++) for (int x = 0; x < 11; x++) { const float a = x + .5f - 5.5f, b = z + .5f - cz, r = sqrtf(a * a + b * b); if (r < 5.4f && r >= 4.2f) g.two(x, x + 1, 6, 9, z, z + 1, p); else if (r < 4.2f) { const bool blade = r < 1.3f || fabsf(a) < .6f || fabsf(b) < .6f; g.two(x, x + 1, 7, 8, z, z + 1, blade ? grey : dark); } }
            g.two(0, 1, 7, 8, 7, 9, hx(0xff2010, X_BLINK)); g.two(6, 7, 6, 8, 14, 27, p2); g.two(8, 9, 7, 12, 34, 40, p); g.two(8, 9, 10, 12, 33, 35, 0); g.two(8, 9, 11, 12, 38, 40, red); g.box(8, 20, 5, 6, 39, 40, red); g.two(8, 11, 4, 5, 0, 1, lamp); mid(M_FLYCAR, g, 3);
        }
        { // the hoverbike, and whoever sits on it. It stays 45 cm above the ground
            Grid g(16, 26, 44, .0625f); const u32 glow = hx(0xffffff, X_GLOW);
            for (float cz : { 8.f, 36.f }) for (int z = 0; z < 44; z++) for (int x = 0; x < 16; x++) { const float a = x + .5f - 8, b = z + .5f - cz, r = sqrtf(a * a + b * b); if (r < 7.4f && r >= 5.9f) g.box(x, x + 1, 8, 11, z, z + 1, p), g.set(x, 7, z, glow); else if (r < 5.9f) { if (r < 1.6f || fabsf(a) < .7f || fabsf(b) < .7f) g.set(x, 9, z, grey); } }
            g.box(6, 10, 10, 14, 6, 38, p2); g.box(5, 11, 9, 13, 16, 28, iron); g.box(5, 11, 13, 17, 14, 22, p); g.box(6, 10, 14, 16, 22, 34, dark); g.box(6, 10, 14, 17, 34, 39, p); g.box(6, 10, 15, 16, 39, 40, red); g.box(5, 11, 14, 18, 6, 10, p); g.box(6, 10, 15, 17, 5, 6, lamp); g.box(7, 9, 14, 20, 11, 13, iron); g.box(5, 11, 18, 21, 9, 10, gl);
            g.box(2, 14, 20, 21, 12, 13, iron); g.two(2, 5, 20, 21, 12, 13, dark); g.two(3, 6, 9, 10, 24, 26, iron); put(M_BIKE, g, .5f, 0, 1.375f, 3);
            Grid m(16, 40, 44, .0625f); const u32 suit = hx(0x24272c), suit2 = hx(0x33383f), glove = hx(0x15171a), boot = hx(0x101214); m.box(5, 11, 16, 20, 24, 30, suit); // sits down, leans forward
            for (int y = 19; y < 31; y++) { const int z = 24 - (y - 19) / 2; m.box(5, 11, y, y + 1, z, z + 5, y > 23 && y < 26 ? p : suit2); } m.box(4, 12, 27, 30, 18, 23, suit2); m.box(6, 10, 30, 32, 17, 21, suit); m.box(5, 11, 31, 36, 15, 21, p); m.box(6, 10, 36, 37, 16, 20, p); m.box(6, 10, 32, 35, 14, 16, gl); // back, neck, helmet
            for (int k = 0; k < 9; k++) { const int z = 19 - (k * 3 + 1) / 4; m.two(3, 5, 28 - k, 30 - k, z, z + 3, suit2); } m.two(3, 5, 19, 22, 11, 14, glove); m.two(3, 5, 21, 22, 11, 12, suit2); // arms down to the grips, fists closed around them
            m.two(3, 5, 15, 19, 16, 29, suit); for (int k = 0; k < 5; k++) { const int z = 17 + k * 3 / 2; m.two(3, 5, 14 - k, 16 - k, z, z + 4, suit); } m.two(3, 5, 10, 12, 21, 28, boot); put(M_RIDER, m, .5f, 0, 1.375f, 2);
        }
        { // the jet. Nose at z = 0, 15 m long, on three wheels that go away in the air
            Grid g(88, 34, 124, .125f); const u32 line = hx(0xb4b4b4, X_TINT), edge = hx(0x5a6066);
            for (int z = 0; z < 112; z++) { const float w = z < 44 ? 1 + z * .125f : z > 96 ? 6.5f - (z - 96) * .09f : 6.5f, h = tmin(4.6f, .8f + z * .10f); for (int y = 11; y < 24; y++) for (int x = 34; x < 54; x++) { const float a = (x + .5f - 44) / w, b = (y + .5f - 17) / h; if (a * a + b * b < 1) g.set(x, y, z, z < 5 ? edge : z % 15 == 0 ? line : b < -.45f ? p2 : p); } }
            g.two(32, 38, 13, 20, 40, 106, p2); g.two(32, 37, 13, 20, 39, 41, dark); g.two(31, 32, 14, 19, 42, 100, p); g.two(32, 38, 20, 21, 46, 100, p); // intakes
            for (int z = 46; z < 110; z++) for (int d = 10; d < 43; d++) { const float lead = 47 + (d - 10) * 1.42f, back = 107 - (d - 10) * .16f; if (z < lead || z >= back) continue; const u32 q = z < lead + 2 ? edge : z > back - 4 && d > 14 ? line : d % 11 == 0 ? line : p; g.two(44 - d - 1, 44 - d, 16, d < 20 ? 18 : 17, z, z + 1, q); }
            g.two(1, 2, 16, 18, 94, 102, edge); g.two(1, 2, 16, 17, 92, 94, hx(0xff2010, X_BLINK));
            for (int k = 0; k < 13; k++) { const int d = 10 + k / 3, a = 90 + k, b = 112 - k / 4; g.two(44 - d - 1, 44 - d, 20 + k, 21 + k, a, b, k > 10 ? edge : p); } // two tails, leaning outward
            for (int s = 0; s < 2; s++) { const float cx = s ? 49.f : 39.f; for (int z = 100; z < 118; z++) for (int y = 12; y < 23; y++) for (int x = 33; x < 55; x++) { const float a = x + .5f - cx, b = y + .5f - 17.5f, r = sqrtf(a * a + b * b); if (r < 4.6f && r >= 3.2f) g.set(x, y, z, z > 110 ? iron : grey); else if (r < 3.2f) g.set(x, y, z, z < 113 ? hx(0x2a1c14) : 0); } }
            for (int z = 20; z < 46; z++) for (int y = 19; y < 27; y++) for (int x = 38; x < 50; x++) { const float a = (x + .5f - 44) / 3.4f, b = (y + .5f - 20) / 4.4f, c = (z + .5f - 32) / 13; if (a * a + b * b + c * c < 1) g.set(x, y, z, z == 27 || z == 39 ? edge : gl); } // the canopy
            put(M_JET, g, 5.5f, 0, 7.75f, 3);
            Grid w(88, 34, 124, .125f); auto wheel = [&](int x0, int x1, float cz, float R) { for (int z = 0; z < 124; z++) for (int y = 0; y < 8; y++) { const float a = z + .5f - cz, b = y + .5f - R, r = sqrtf(a * a + b * b); if (r < R) w.box(x0, x1, y, y + 1, z, z + 1, r < R * .45f ? grey : dark); } };
            wheel(42, 43, 26, 2.5f); wheel(45, 46, 26, 2.5f); w.box(43, 45, 2, 14, 25, 27, grey); wheel(34, 36, 68, 3.5f); wheel(52, 54, 68, 3.5f); w.two(36, 37, 3, 14, 67, 69, grey); w.two(34, 37, 3, 4, 67, 69, grey); put(M_GEAR, w, 5.5f, 0, 7.75f, 2);
            Grid f(8, 8, 40, .125f); for (int z = 0; z < 40; z++) { const float R = 3.4f * powf(1 - z / 40.f, .6f) * (z % 9 < 6 ? 1.f : .72f); for (int y = 0; y < 8; y++) for (int x = 0; x < 8; x++) if ((x - 3.5f) * (x - 3.5f) + (y - 3.5f) * (y - 3.5f) < R * R) f.set(x, y, z, hx(0xffffff, X_GLOW)); } put(M_FLAME, f, .5f, .5f, 0, 1);
        }
        { // the super jet. Nose at z = 0, 22 m long: a needle that spreads into a wing, with an engine as thick as a car in the middle of either side
            Grid g(100, 40, 180, .125f); const u32 line = hx(0xa8a8a8, X_TINT), edge = hx(0xb8a890), hot = hx(0xd07a20);
            for (int z = 0; z < 172; z++) { const float w = z < 60 ? 1 + z * .1f : z > 124 ? 7 - (z - 124) * .1f : 7, h = z > 140 ? 5 - (z - 140) * .08f : tmin(5.f, .8f + z * .075f), flat_ = tmin(11.f, .6f + z * .2f);
                for (int y = 10; y < 24; y++) for (int x = 36; x < 64; x++) { const float a = (x + .5f - 50) / w, b = (y + .5f - 17) / h, c = fabsf(x + .5f - 50); if (a * a + b * b < 1) g.set(x, y, z, z < 7 ? edge : z % 21 == 0 ? line : b < -.45f ? p2 : p); else if ((y == 16 || y == 17) && c < flat_ && z > 4) g.set(x, y, z, c > flat_ - 1 ? edge : p); } } // the needle, and the sharp rim along it
            for (int z = 60; z < 170; z++) for (int d = 9; d < 47; d++) { const float lead = 62 + (d - 9) * 1.5f + (d > 28 ? (d - 28) * .5f : 0), back = 166 - (d < 24 ? 0 : (d - 24) * .55f); if (z < lead || z >= back) continue; const u32 q = z < lead + 2 ? edge : z > back - 5 && d > 32 ? line : (d % 12 == 0 || z % 21 == 0) ? line : p; g.two(50 - d - 1, 50 - d, 16, d < 18 ? 19 : 18, z, z + 1, q); }
            for (int s = 0; s < 2; s++) { const float cx = s ? 74.f : 26.f; for (int z = 78; z < 176; z++) for (int y = 9; y < 26; y++) for (int x = (int)cx - 8; x < (int)cx + 8; x++) { const float a = x + .5f - cx, b = y + .5f - 17, r = sqrtf(a * a + b * b), R = z < 96 ? 5.4f + (z - 90) * .05f : z > 160 ? 5.9f - (z - 160) * .06f : 5.9f;
                if (z < 90) { if (r < (z - 78) * .27f) g.set(x, y, z, edge); } else if (z < 98) { if (r < R && r >= R - 1.4f) g.set(x, y, z, z < 92 ? edge : p); else if (r < 3.3f) g.set(x, y, z, edge); else if (r < R && z > 95) g.set(x, y, z, dark); }
                else if (z < 164) { if (r < R) g.set(x, y, z, z % 21 == 0 ? line : z > 150 && z < 153 ? hot : b < -3 ? p2 : p); } else if (r < R && r >= R - 1.5f) g.set(x, y, z, z > 170 ? iron : grey); else if (r < R && z < 167) g.set(x, y, z, hx(0x2a1c14)); } } // a spike in front of each engine, its casing, its nozzle
            for (int k = 0; k < 16; k++) { const int d = 25 - k / 4, a = 132 + k + k / 3, b = 168 - k / 4; g.two(50 - d - 1, 50 - d, 21 + k, 22 + k, a, b, k > 13 ? hot : k % 7 == 6 ? line : p); g.two(50 - d - 1, 50 - d, 21 + k, 22 + k, a, a + 2, edge); } // two tails on top of them, leaning in
            for (int z = 24; z < 58; z++) for (int y = 18; y < 27; y++) for (int x = 45; x < 55; x++) { const float a = (x + .5f - 50) / 3.3f, b = (y + .5f - 19.5f) / 4.4f, c = (z + .5f - 41) / 16.5f; if (a * a + b * b + c * c < 1) g.set(x, y, z, z == 35 || z == 48 ? edge : gl); }
            g.two(3, 5, 16, 18, 142, 151, edge); g.two(3, 4, 16, 18, 140, 142, hx(0xff2010, X_BLINK)); put(M_SJET, g, 6.25f, 0, 11.25f, 3);
            Grid w(100, 40, 180, .125f); auto wheel = [&](int x0, int x1, float cz, float R) { for (int z = 0; z < 180; z++) for (int y = 0; y < 9; y++) { const float a = z + .5f - cz, b = y + .5f - R, r = sqrtf(a * a + b * b); if (r < R) w.box(x0, x1, y, y + 1, z, z + 1, r < R * .45f ? grey : dark); } };
            wheel(47, 49, 48, 3); wheel(51, 53, 48, 3); w.box(49, 51, 2, 14, 47, 49, grey); for (float z : { 108.f, 117.f }) wheel(33, 36, z, 4), wheel(64, 67, z, 4); w.two(36, 38, 3, 16, 111, 114, grey); w.two(36, 37, 3, 5, 107, 118, grey); put(M_SGEAR, w, 6.25f, 0, 11.25f, 2);
        }
    }
    void seats() { // what one sees around oneself from the inside
        const u32 dark = hx(0x1c1f23), dark2 = hx(0x2a2e33), iron = hx(0x4a4f55), warm = hx(0xffb040, X_WARM);
        { // the cockpit of the jet. The eye is at 13, 16, 30
            Grid g(26, 26, 40, .0625f); g.box(2, 24, 2, 10, 6, 12, dark); g.box(4, 22, 10, 11, 5, 11, dark2); g.box(9, 17, 11, 12, 6, 10, dark2); for (int x : { 4, 11, 18 }) g.box(x, x + 4, 4, 8, 12, 13, dark2), g.box(x + 1, x + 3, 5, 7, 12, 13, warm); g.two(1, 4, 0, 7, 12, 40, dark); g.two(1, 3, 7, 8, 14, 22, iron); g.box(12, 14, 0, 6, 19, 21, dark2); g.box(12, 14, 5, 8, 18, 20, dark);
            for (int z = 4; z < 40; z++) g.two(0, 1, 8, 9, z, z + 1, iron); for (int k = 0; k <= 60; k++) { const float a = k * PI / 60; const int x = (int)(13 + cosf(a) * 12.4f), y = (int)(9 + sinf(a) * 15.4f); g.box(x, x + 1, y, y + 1, 3, 5, iron); g.box(x, x + 1, y, y + 1, 34, 36, iron); }
            put(M_PIT, g, .8125f, 1.f - 2.75f, 1.875f + 3.4f, 1); }
        { // behind a wheel. The eye is at 8, 12, 17
            Grid g(28, 22, 24, .0625f); g.box(0, 28, 3, 8, 2, 8, dark); g.box(1, 27, 8, 9, 2, 6, dark2); g.box(5, 12, 9, 10, 4, 7, dark); g.box(6, 11, 6, 8, 8, 9, warm); g.box(15, 21, 4, 7, 8, 9, dark2); g.box(16, 20, 5, 6, 8, 9, warm); g.two(0, 2, 0, 8, 6, 24, dark2);
            for (int k = 0; k < 14; k++) g.two(0, 1, 8 + k, 9 + k, 1 + k * 2 / 3, 3 + k * 2 / 3, iron); g.box(0, 28, 20, 21, 10, 24, dark2); g.box(12, 18, 17, 19, 9, 10, dark); for (int y = 0; y < 16; y++) for (int x = 2; x < 15; x++) { const float a = x + .5f - 8.5f, b = y + .5f - 6.5f, r = sqrtf(a * a + b * b); if ((r < 4.7f && r > 3.6f) || r < 1.3f || (r < 4 && fabsf(b) < .6f)) g.set(x, y, 11, dark2); }
            put(M_DASH, g, .875f, -.4f, 1.265f, 1); }
        { // the bubble of an air taxi: ribs, and nothing else between one and the street. The eye is at 20, 20, 36
            Grid g(40, 40, 64, .0625f); for (int z : { 6, 22, 44, 60 }) for (int k = 0; k < 160; k++) { const float a = k * PI / 80, q = z == 6 ? .72f : 1; const int x = (int)(20 + cosf(a) * 18.6f * q), y = (int)(19 + sinf(a) * 18.4f * q); g.box(x, x + 1, y, y + 1, z, z + 2, iron); }
            for (int z = 0; z < 64; z++) { const float q = z < 7 ? .62f + z * .016f : z < 22 ? .72f + (z - 7) * .0187f : 1; for (int s = 0; s < 2; s++) { const int x = (int)(20 + (s ? 1 : -1) * 18.6f * q * .80f), y = (int)(19 - 18.4f * q * .60f); g.box(x, x + 1, y, y + 1, z, z + 1, iron); } g.box(19, 21, 37 - (int)((1 - q) * 18), 38 - (int)((1 - q) * 18), z, z + 1, iron); } for (int z = 12; z < 60; z += 4) g.box(8, 32, 3, 4, z, z + 1, iron); for (int x = 8; x < 33; x += 6) g.box(x, x + 1, 3, 4, 12, 60, iron); // the floor is a grating
            g.box(15, 25, 4, 11, 10, 13, dark); g.box(16, 24, 7, 10, 13, 14, warm); g.two(8, 17, 8, 11, 34, 44, hx(0x7a4a2a)); g.two(8, 17, 11, 22, 43, 45, hx(0x7a4a2a)); g.two(12, 13, 4, 8, 38, 40, dark); put(M_POD, g, 1.25f, -.25f, 2.85f, 1); }
        { // inside a plane, a liner, the train: two and two, by the window. The eye is at 7, 11, 46
            Grid g(36, 24, 96, .125f); const u32 wall = hx(0xd8d4ca), low = hx(0xa8a49a), cloth[2] = { hx(0x2c4a6a), hx(0x35557a) }, rug = hx(0x3a3f4a);
            for (int z = 0; z < 96; z++) for (int y = 0; y < 23; y++) for (int x = 0; x < 36; x++) { const float a = x + .5f - 18, b = y + .5f - 6, r = sqrtf(a * a + b * b); if (r >= 16.8f) continue; const bool win = z % 10 >= 2 && z % 10 < 8 && y >= 8 && y < 13; if (y == 0) g.set(x, y, z, rug); else if (r > 15.6f) { if (!win) g.set(x, y, z, y < 7 ? low : wall); } else if (z == 0 || z == 95) g.set(x, y, z, abs(x - 18) < 4 && y < 16 ? hx(0x8a8478) : wall); else if (y == 20) g.set(x, y, z, wall); }
            g.box(17, 19, 19, 20, 2, 94, hx(0xfff0d0, X_WARM)); g.two(5, 11, 15, 19, 2, 94, wall); g.two(10, 11, 16, 17, 2, 94, low);
            for (int r = 0; r < 9; r++) for (int k = 0; k < 2; k++) { const int x = 4 + k * 5, z = r * 10 + 4; g.two(x, x + 4, 3, 5, z, z + 5, cloth[k]); g.two(x, x + 4, 5, 12, z + 5, z + 6, cloth[k]); g.two(x + 1, x + 3, 11, 13, z + 5, z + 6, hx(0xe4e0d6)); g.two(x + 1, x + 2, 1, 3, z + 2, z + 4, dark2); if (k) g.two(x - 1, x, 5, 7, z + 1, z + 5, dark2); }
            put(M_CABIN, g, 2.25f, .75f - 4.5f, 46 * .125f + 4, 1); }
    }

    void build() {
        const u32 iron = hx(0x3a3e42), grey = hx(0x8a8e90), white = hx(0xe4e2da);
        { Grid g(4, 62, 26, .125f); g.box(1, 3, 0, 60, 22, 24, iron); g.box(0, 4, 0, 5, 21, 25, iron); g.box(1, 3, 59, 61, 2, 24, iron); g.box(0, 4, 57, 60, 0, 7, iron); g.box(0, 4, 56, 57, 1, 6, hx(0xffd9a0, X_WARM)); put(P_LAMP, g, .25f, 0, 23 * .125f); }
        { Grid g(42, 50, 6, .125f); g.box(38, 40, 0, 48, 2, 4, hx(0x4a4d50)); g.box(2, 40, 44, 46, 2, 4, hx(0x4a4d50)); for (int k = 0; k < 2; k++) { int x = 3 + k * 16; g.box(x, x + 4, 34, 45, 1, 4, hx(0x2a2c20)); g.box(x + 1, x + 3, 36 , 43, 0, 1, hx(0x151515)); g.box(x + 1, x + 3, 38, 41, 0, 1, hx(0xffffff, X_GLOW)); g.box(x + 1, x + 3, 38, 41, 4, 5, hx(0xffffff, X_GLOW)); } put(P_SIGNAL, g, 39 * .125f, 0, 3 * .125f); }
        { Grid g(5, 8, 5, .125f); u32 r = hx(0xc23a22); g.box(1, 4, 0, 6, 1, 4, r); g.box(0, 5, 0, 1, 0, 5, r); g.box(0, 5, 3, 5, 2, 3, hx(0xd8d4c8)); g.box(2, 3, 3, 5, 0, 5, hx(0xd8d4c8)); g.box(2, 3, 6, 8, 2, 3, r); mid(P_HYDRANT, g); }
        { Grid g(14, 8, 5, .125f); u32 w = hx(0x8a5c34); g.box(0, 14, 3, 4, 0, 4, w); g.box(0, 14, 5, 6, 4, 5, w); g.box(0, 14, 7, 8, 4, 5, w); g.two(1, 2, 0, 7, 0, 5, iron); g.box(0, 14, 5, 7, 0, 4, 0); mid(P_BENCH, g); }
        { Grid g(5, 8, 5, .125f); g.box(0, 5, 0, 7, 0, 5, hx(0x2e4a3a)); g.box(1, 4, 7, 8, 1, 4, iron); g.box(1, 4, 5, 6, 0, 1, hx(0x101010)); mid(P_BIN, g); }
        { Grid g(32, 21, 12, .125f); g.box(0, 32, 19, 21, 0, 12, iron); g.two(0, 1, 0, 19, 10, 11, iron); g.two(0, 1, 0, 19, 1, 2, iron); g.box(1, 31, 3, 18, 10, 11, hx(0x5e7a82, X_GLASS)); g.box(6, 26, 3, 5, 6, 10, hx(0x8a5c34)); g.box(0, 1, 3, 18, 2, 10, hx(0xf2e2b0, X_WARM)); g.box(4, 28, 18, 19, 3, 5, hx(0xfff0d0, X_WARM)); mid(P_SHELTER, g); }
        for (int k = 0; k < 3; k++) { Grid g = tree(k); mid(P_TREE + k, g, 3); }
        { Grid g(18, 30, 18, .25f); for (int y = 0; y < 30; y++) for (int z = 0; z < 18; z++) for (int x = 0; x < 18; x++) { float r = sqrtf((x - 8.5f) * (x - 8.5f) + (z - 8.5f) * (z - 8.5f)); if (y >= 10 && y < 24 && r < 7.6f) g.set(x, y, z, y == 13 || y == 20 ? iron : hx(((int)(atan2f(z - 8.5f, x - 8.5f) * 6) & 1) ? 0x7c5a3e : 0x6c4c34)); if (y >= 24 && r < 8.2f - (y - 24) * 1.4f) g.set(x, y, z, hx(0x54504a)); } for (int k = 0; k < 4; k++) g.box(k & 1 ? 13 : 3, k & 1 ? 15 : 5, 0, 10, k & 2 ? 13 : 3, k & 2 ? 15 : 5, iron); g.box(3, 15, 8, 10, 3, 15, iron); mid(P_TANK, g); }
        { Grid g(5, 11, 5, .125f); u32 b = hx(0x2c4a86); g.box(0, 5, 2, 10, 0, 5, b); g.box(0, 5, 10, 11, 1, 4, b); g.two(0, 1, 0, 2, 0, 1, iron); g.two(0, 1, 0, 2, 4, 5, iron); g.box(1, 4, 8, 9, 0, 1, hx(0x101010)); mid(P_MAILBOX, g); }
        { Grid g(12, 12, 8, .125f); g.box(0, 12, 0, 4, 0, 8, hx(0xa8a498)); for (int x = 1; x < 11; x++) for (int z = 1; z < 7; z++) g.box(x, x + 1, 4, 5 + (int)(hf(x, z, 4) * 7), z, z + 1, hx(hf(x, z, 9) < .2f ? 0xd86a7a : 0x5f8a3c, hf(x, z, 9) < .2f ? 0 : X_LEAF)); mid(P_PLANTER, g); }
        { Grid g(10, 40, 50, .25f); g.box(4, 6, 0, 38, 24, 26, grey); g.box(4, 6, 37, 39, 2, 48, grey); g.box(3, 7, 37, 39, 0, 7, grey); g.box(3, 7, 37, 39, 43, 50, grey); g.box(3, 7, 36, 37, 1, 6, hx(0xffd9a0, X_WARM)); g.box(3, 7, 36, 37, 44, 49, hx(0xffd9a0, X_WARM)); mid(P_LAMP2, g); }
        static const char* const SIGN[6][2] = { { "MEGALOBE", "NEXT 3 EXITS" }, { "STRADDLE", "CENTER" }, { "TERAFAB", "TRUCKS RIGHT" }, { "NINEFOLD", "FLOORS 1-1212" }, { "SKYPORT", "FLOOR 300" }, { "AIRPORT", "CROSSTOWN" } };
        for (int k = 0; k < 6; k++) { Grid g(112, 32, 2, .125f); g.box(0, 112, 0, 32, 1, 2, hx(0x1c6a42)); g.box(1, 111, 1, 2, 0, 1, white); g.box(1, 111, 30, 31, 0, 1, white); g.two(1, 2, 1, 31, 0, 1, white); words(g, SIGN[k][0], 56 - textW(SIGN[k][0]) / 2, 18, 0, white); words(g, SIGN[k][1], 56 - textW(SIGN[k][1]) / 2, 5, 0, white); Grid m(112, 32, 2, .125f); for (int y = 0; y < 32; y++) for (int z = 0; z < 2; z++) for (int x = 0; x < 112; x++) m.set(111 - x, y, z, g.at(x, y, z)); mid(P_SIGN0 + k, m, 1); }
        { Grid g(14, 20, 10, .125f); g.box(0, 14, 2, 8, 1, 9, hx(0xd8d2c2)); g.box(0, 14, 5, 6, 0, 1, hx(0xc23a22)); g.two(1, 3, 0, 3, 0, 2, iron); g.box(6, 7, 8, 16, 4, 5, iron); for (int x = 0; x < 14; x++) g.box(x, x + 1, 16, 18, 0, 10, hx(x / 2 & 1 ? 0xd2402a : 0xe8e4d8)); g.box(3, 11, 18, 19, 2, 8, hx(0xd2402a)); mid(P_CART, g); }

        mid(M_SEDAN, car(37, 14, 12, 11, 30, 7, 8, 5, 6), 3);
        mid(M_PICKUP, car(43, 15, 14, 12, 25, 9, 8, 6, 3, true), 3);
        mid(M_VAN, car(40, 15, 17, 6, 40, 9, 9, 6, 1), 3);
        mid(M_SPORT, car(35, 15, 9, 13, 30, 6, 6, 8, 9), 3);
        { // a bus
            Grid g(20, 25, 92, .125f); g.box(0, 20, 3, 24, 0, 92, white); g.box(1, 19, 24, 25, 3, 89, grey); g.box(0, 20, 7, 10, 0, 92, hx(0xffffff, X_TINT)); g.box(0, 20, 12, 20, 2, 90, hx(0x26343c, X_GLASS)); for (int z = 10; z < 90; z += 11) g.two(0, 1, 12, 20, z, z + 1, white); g.box(1, 19, 11, 21, 0, 1, hx(0x26343c, X_GLASS)); g.box(3, 17, 21, 23, 0, 1, hx(0xffb040, X_WARM)); g.two(1, 4, 5, 7, 0, 1, hx(0xfff4dc, X_HEAD)); g.two(1, 3, 6, 9, 91, 92, hx(0xd02018, X_TAIL)); g.box(19, 20, 4, 20, 6, 12, hx(0x32444c, X_GLASS));
            for (float cz : { 16.f, 72.f }) for (int z = 0; z < 92; z++) for (int y = 0; y < 9; y++) { float r = sqrtf((z + .5f - cz) * (z + .5f - cz) + (y + .5f - 4) * (y + .5f - 4)); if (r < 5) g.two(0, 3, y, y + 1, z, z + 1, r < 4 ? hx(r < 2 ? 0x9a9ea2 : 0x17181a) : 0); }
            mid(M_BUS, g, 3);
        }
        { // a truck
            Grid g(20, 32, 128, .125f); const u32 p = hx(0xffffff, X_TINT); g.box(0, 20, 8, 32, 34, 128, white); g.box(0, 20, 14, 18, 34, 128, p); g.box(3, 17, 5, 8, 20, 126, iron); g.box(1, 19, 4, 14, 0, 26, p); g.box(1, 19, 14, 26, 8, 26, p); g.box(2, 18, 15, 22, 7, 8, hx(0x26343c, X_GLASS)); g.two(1, 2, 15, 21, 10, 16, hx(0x26343c, X_GLASS)); g.box(5, 15, 5, 12, 0, 1, hx(0xb8bcc0)); g.two(1, 4, 6, 9, 0, 1, hx(0xfff4dc, X_HEAD)); g.two(0, 1, 8, 28, 27, 29, hx(0xb8bcc0)); g.two(0, 3, 9, 12, 127, 128, hx(0xd02018, X_TAIL)); g.box(3, 17, 26, 27, 9, 11, hx(0xffb040, X_WARM));
            for (float cz : { 9.f, 25.f, 35.f, 104.f, 114.f }) for (int z = 0; z < 128; z++) for (int y = 0; y < 9; y++) { float r = sqrtf((z + .5f - cz) * (z + .5f - cz) + (y + .5f - 4) * (y + .5f - 4)); if (r < 4.4f) g.two(0, 4, y, y + 1, z, z + 1, hx(r < 2 ? 0x9a9ea2 : 0x17181a)); }
            mid(M_TRUCK, g, 3);
        }
        { // the helicopter. Its nose is at z = 0
            Grid g(24, 28, 88, .125f); const u32 p = hx(0xffffff, X_TINT), gl = hx(0x22323a, X_GLASS), d = hx(0x24282c);
            g.ball(12, 13, 20, 8, 8.5f, 19, p); g.ball(12, 13.5f, 33, 6.5f, 7, 15, p);
            for (int y = 9; y < 21; y++) for (int z = 0; z < 26; z++) for (int x = 0; x < 24; x++) if (g.at(x, y, z)) { bool post = abs(x - 12) < 1 || (z > 13 && z < 16) || y == 20; if (!post && z < 25) g.set(x, y, z, gl); }
            for (int z = 40; z < 86; z++) { int r = z < 60 ? 2 : 1; g.box(12 - r, 12 + r, 15 - r, 15 + r, z, z + 1, p); } g.box(11, 13, 13, 26, 79, 87, p); g.box(11, 13, 24, 26, 83, 88, hx(0xc23a22)); g.box(6, 18, 15, 16, 70, 75, p); g.box(11, 13, 21, 27, 21, 24, d); g.box(8, 16, 20, 23, 17, 34, p); g.box(9, 15, 21, 22, 34, 37, d);
            for (int s = 0; s < 2; s++) { int x = s ? 20 : 3; g.box(x, x + 1, 0, 1, 6, 40, d); g.box(x, x + 1, 1, 2, 4, 7, d); for (int z : { 13, 32 }) for (int k = 0; k < 6; k++) g.box(s ? 19 - k / 2 : 4 + k / 2, s ? 20 - k / 2 : 5 + k / 2, 1 + k, 2 + k, z, z + 1, d); }
            g.box(10, 14, 6, 8, 1, 4, hx(0xfff4dc, X_HEAD)); g.box(11, 13, 26, 27, 84, 86, hx(0xff2010, X_BLINK)); g.box(11, 13, 4, 5, 24, 26, hx(0xff2010, X_BLINK)); g.two(3, 5, 12, 13, 24, 26, hx(0xffffff, X_WARM));
            put(M_HELI, g, 1.5f, 0, 22 * .125f, 2);
        }
        { Grid g(84, 2, 84, .125f); g.box(0, 84, 0, 1, 40, 44, hx(0x2a2c30)); g.box(40, 44, 0, 1, 0, 84, hx(0x2a2c30)); g.box(0, 4, 0, 1, 40, 44, hx(0xd8b020)); g.box(80, 84, 0, 1, 40, 44, hx(0xd8b020)); g.box(40, 44, 0, 1, 0, 4, hx(0xd8b020)); g.box(40, 44, 0, 1, 80, 84, hx(0xd8b020)); g.box(39, 45, 0, 2, 39, 45, iron); mid(M_ROTOR, g, 1); }
        { Grid g(1, 14, 14, .125f); g.box(0, 1, 0, 14, 6, 8, hx(0x2a2c30)); g.box(0, 1, 6, 8, 0, 14, hx(0x2a2c30)); put(M_TROTOR, g, 0, .875f, .875f, 1); }
        for (int k = 0; k < 6; k++) mid(M_MAN + k, person(k % 3, k > 2), 1);
        { // the cabin of a lift: one looks out of it on all sides
            Grid g(36, 36, 32, .125f); const u32 b = hx(0xa08458); g.box(0, 36, 1, 2, 0, 32, iron);
            for (int z = 3; z < 29; z++) for (int x = 3; x < 33; x++) if ((x - 3) % 3 && (z - 3) % 3) g.set(x, 1, z, 0); // the floor is a grating. Do look down
            g.box(0, 36, 33, 36, 0, 32, b); g.box(9, 27, 32, 33, 9, 23, hx(0xfff0d0, X_WARM)); g.two(0, 1, 2, 33, 0, 1, b); g.two(0, 1, 2, 33, 31, 32, b); g.box(0, 36, 9, 10, 0, 1, b); g.two(0, 1, 9, 10, 0, 32, b); g.box(0, 36, 5, 6, 0, 1, iron); g.two(0, 1, 5, 6, 0, 32, iron); for (int x = 12; x < 30; x += 12) g.box(x, x + 1, 2, 9, 0, 1, b);
            put(M_CAB, g, 2.25f, .25f, 2, 1);
        }
        { Grid g(5, 4, 5, .125f); g.box(0, 5, 0, 4, 0, 5, hx(0xb98a56)); g.box(2, 3, 0, 4, 0, 5, hx(0xe6d9b8)); mid(M_PARCEL, g, 1); }
        { // the parcel in both hands: palms on its sides, fingers forward, thumbs over the top edge
            Grid g(26, 10, 42, .0625f); g.box(8, 18, 0, 8, 0, 10, hx(0xb98a56)); g.box(12, 14, 0, 8, 0, 10, hx(0xe6d9b8)); const u32 s = hx(0x3c4148), s2 = hx(0x2a2e34), c = hx(0x2c4a5a);
            g.two(6, 8, 2, 7, 7, 12, s); for (int k = 0; k < 4; k++) { static const int L[4] = { 4, 6, 7, 6 }; g.two(6, 8, 2 + k, 3 + k, 7 - L[k] + 1, 7, k & 1 ? s2 : s); }
            g.two(6, 8, 7, 9, 6, 9, s); g.two(7, 10, 8, 9, 5, 7, s); g.two(5, 8, 2, 7, 12, 42, c); g.two(4, 8, 1, 8, 12, 14, hx(0x223a48)); mid(M_CARRY, g, 1); }
        { Grid g(44, 14, 24, .25f); for (int x = 0; x < 44; x++) for (int z = 0; z < 24; z++) { float u = (x - 21.5f) / 22; int y = (int)(12 * sqrtf(tmax(0.f, 1 - u * u))); g.box(x, x + 1, y, y + 2, z, z + 1, hx(x / 6 & 1 ? 0xe8e4da : 0xd8482a)); if (x % 11 == 5 && z % 11 == 6) g.box(x, x + 1, 0, y, z, z + 1, iron); } mid(M_CHUTE, g, 1); }
        { Grid g(20, 26, 70, 1); g.ball(10, 14, 34, 9.5f, 9.5f, 33, hx(0xd8d6cc)); for (int z = 0; z < 70; z++) for (int y = 13; y < 16; y++) for (int x = 0; x < 20; x++) if (g.at(x, y, z)) g.set(x, y, z, hx(0xc8482a)); g.box(8, 12, 1, 5, 26, 40, hx(0x3a4048)); g.box(8, 12, 3, 4, 27, 39, hx(0xffe0a0, X_WARM)); g.box(9, 11, 0, 26, 60, 69, hx(0xc8482a)); g.box(0, 20, 13, 15, 60, 69, hx(0xc8482a)); g.box(9, 11, 0, 1, 30, 32, hx(0xff2010, X_BLINK)); mid(M_BLIMP, g, 2); }
        { Grid g(60, 18, 64, 1); g.box(28, 33, 4, 9, 2, 58, white); g.box(29, 32, 4, 9, 0, 2, white); g.box(29, 32, 5, 8, 58, 63, white); for (int k = 0; k < 28; k++) { int z = 22 + k / 2; g.two(29 - k, 30 - k, 5, 6, z, z + 9 - k / 5, grey); } g.box(30, 31, 9, 18, 54, 62, hx(0x2c5a9a)); g.box(20, 41, 8, 9, 57, 62, grey); g.two(17, 20, 2, 5, 24, 32, grey); g.two(1, 2, 5, 6, 36, 37, hx(0xff2010, X_BLINK)); g.box(28, 33, 7, 8, 8, 52, hx(0xffe0a0, X_WARM)); mid(M_PLANE, g, 2); }
        { Grid g = car(37, 14, 12, 11, 30, 7, 8, 5, 6), t(16, 15, 37, .125f); t = Grid(16, 15, 37, .125f); for (int y = 0; y < 12; y++) for (int z = 0; z < 37; z++) for (int x = 0; x < 16; x++) t.set(x, y, z, g.at(x, y, z)); Grid p = t; t.box(5, 11, 12, 14, 18, 20, hx(0xffd060, X_WARM)); for (int z = 4; z < 34; z++) if (z / 2 & 1) t.two(1, 2, 5, 6, z, z + 1, hx(0x181818)); mid(M_TAXI, t, 3);
          p.box(3, 8, 12, 14, 18, 20, hx(0xff2018, X_RED)); p.box(8, 13, 12, 14, 18, 20, hx(0x2050ff, X_BLUE)); p.two(1, 2, 3, 7, 12, 30, hx(0x20242a)); p.box(4, 12, 6, 7, 1, 9, hx(0x20242a)); mid(M_POLICE, p, 3); }
        { Grid g = car(44, 16, 19, 8, 44, 9, 9, 6, 1), t(18, 21, 44, .125f); for (int y = 0; y < 19; y++) for (int z = 0; z < 44; z++) for (int x = 0; x < 18; x++) t.set(x, y, z, g.at(x, y, z)); t.two(1, 2, 8, 10, 14, 43, hx(0xd02a20)); t.two(2, 3, 12, 18, 16, 42, white); t.two(2, 3, 13, 14, 26, 32, hx(0xd02a20)); t.two(2, 3, 11, 16, 28, 30, hx(0xd02a20)); t.box(4, 14, 11, 18, 43, 44, white); t.box(3, 8, 19, 21, 11, 14, hx(0xff2018, X_RED)); t.box(10, 15, 19, 21, 11, 14, hx(0x2050ff, X_BLUE)); mid(M_AMBULANCE, t, 3); }
        { // one car of a train
            Grid g(12, 15, 70, .25f); g.box(0, 12, 2, 14, 0, 70, hx(0xd8dadc)); g.box(1, 11, 14, 15, 2, 68, grey); g.box(0, 12, 4, 5, 0, 70, hx(0x1f6a78)); g.box(0, 12, 7, 11, 2, 68, hx(0x26343c, X_GLASS)); for (int z = 6; z < 68; z += 9) g.two(0, 1, 7, 11, z, z + 1, hx(0xd8dadc)); for (int z : { 14, 40, 58 }) g.two(0, 1, 3, 12, z, z + 5, hx(0xffe4b0, X_WARM)); g.box(2, 10, 7, 12, 0, 1, hx(0x26343c, X_GLASS)); g.box(2, 10, 7, 12, 69, 70, hx(0x26343c, X_GLASS)); g.two(1, 3, 3, 5, 0, 1, hx(0xfff4dc, X_HEAD)); g.two(1, 3, 3, 5, 69, 70, hx(0xd02018, X_TAIL)); g.box(2, 10, 0, 2, 6, 18, iron); g.box(2, 10, 0, 2, 52, 64, iron); mid(M_TRAIN, g, 3);
        }
        { // a jet, as they stand at the gates
            Grid g(74, 26, 82, .5f); const u32 p = hx(0xffffff, X_TINT), gl = hx(0x22323a, X_GLASS);
            for (int z = 0; z < 80; z++) { const float r = z < 8 ? 4.2f * sqrtf((z + 1) / 9.0f) : z > 56 ? 4.2f - (z - 56) * .13f : 4.2f, cy = z > 56 ? 9 + (z - 56) * .11f : 9; for (int y = 0; y < 20; y++) for (int x = 28; x < 46; x++) { const float a = x + .5f - 37, b = y + .5f - cy; if (a * a + b * b < r * r) g.set(x, y, z, z > 62 ? p : white); } }
            for (int z = 12; z < 60; z += 2) { g.two(32, 33, 10, 11, z, z + 1, gl); g.two(33, 34, 10, 11, z, z + 1, gl); } g.box(34, 40, 11, 13, 2, 5, gl);
            for (int k = 0; k < 34; k++) { const int z = 28 + k * 5 / 8, w = 15 - k / 3; g.two(33 - k, 34 - k, 6 + k / 12, 7 + k / 12, z, z + tmax(4, w), k > 31 ? hx(0xff2010, X_BLINK) : grey); } for (int k = 0; k < 13; k++) { const int z = 68 + k / 2; g.two(35 - k, 36 - k, 13, 14, z, z + 7 - k / 4, grey); }
            for (int k = 0; k < 13; k++) g.box(36, 38, 12 + k, 13 + k, 64 + k * 3 / 4, 78 + k / 4, p);
            g.two(22, 26, 2, 6, 26, 37, grey); g.two(23, 25, 3, 5, 25, 26, hx(0x101214)); g.two(23, 25, 5, 7, 30, 38, grey); for (int s = 0; s < 1; s++) { g.box(36, 38, 0, 5, 9, 11, iron); g.two(31, 33, 0, 6, 40, 43, iron); }
            put(P_JET, g, 18.5f, 0, 20.5f, 3);
        }
        { // it needs no runway: four fans that tilt
            Grid g(56, 18, 64, .5f); const u32 p = hx(0xffffff, X_TINT), gl = hx(0x22323a, X_GLASS); g.ball(28, 8, 30, 6, 4.6f, 29, white); for (int z = 0; z < 64; z++) for (int x = 20; x < 36; x++) { if (g.at(x, 8, z)) g.set(x, 8, z, z % 3 ? gl : white); if (g.at(x, 5, z)) g.set(x, 5, z, p); } g.box(24, 32, 9, 11, 2, 7, gl); g.box(27, 29, 11, 18, 52, 62, p); g.box(18, 38, 16, 17, 56, 62, p);
            for (int z : { 12, 46 }) { g.two(12, 24, 9, 10, z - 2, z + 3, grey); for (int s = 0; s < 2; s++) { const float cx = s ? 47.5f : 8.5f; for (int a = 0; a < 56; a++) for (int c = z - 9; c < z + 10; c++) { const float r = sqrtf((a + .5f - cx) * (a + .5f - cx) + (c + .5f - z) * (c + .5f - z)); if (r < 8 && r > 6.4f) g.box(a, a + 1, 7, 11, c, c + 1, p); else if (r <= 6.4f && (r < 1.6f || abs(a - (int)cx) < 1 || abs(c - z) < 1)) g.box(a, a + 1, 8, 9, c, c + 1, iron); } } }
            g.two(21, 23, 0, 4, 18, 20, iron); g.two(21, 23, 0, 4, 40, 42, iron); g.two(1, 2, 11, 12, 11, 13, hx(0xff2010, X_BLINK)); g.box(27, 29, 3, 4, 28, 30, hx(0xff2010, X_BLINK)); g.box(26, 30, 4, 6, 1, 3, hx(0xfff4dc, X_HEAD)); mid(M_LINER, g, 3);
        }
        { Grid g(28, 10, 30, .25f); const u32 p = hx(0xffffff, X_TINT); g.ball(14, 4, 13, 4, 3.4f, 10, p); for (int z = 2; z < 16; z++) for (int y = 4; y < 8; y++) for (int x = 9; x < 19; x++) if (g.at(x, y, z)) g.set(x, y, z, hx(0x22323a, X_GLASS)); g.box(13, 15, 4, 6, 22, 29, p); g.box(13, 15, 5, 10, 26, 30, p); for (int z : { 5, 21 }) { g.box(3, 25, 7, 8, z, z + 2, hx(0x3a3e42)); g.two(0, 8, 8, 9, z, z + 1, hx(0x16181a)); g.two(3, 5, 8, 9, z - 4, z + 5, hx(0x16181a)); } g.two(3, 4, 6, 7, 5, 6, hx(0xff2010, X_BLINK)); g.box(12, 16, 2, 4, 2, 4, hx(0xfff4dc, X_HEAD)); mid(M_AIRTAXI, g, 3); }
        { Grid g(11, 7, 11, .125f); const u32 d = hx(0x24282c); g.box(3, 8, 3, 5, 3, 8, d); for (int k = 0; k < 11; k++) g.set(k, 5, k, d), g.set(10 - k, 5, k, d); for (int k = 0; k < 4; k++) { const int x = k & 1 ? 8 : 0, z = k & 2 ? 8 : 0; g.box(x, x + 3, 6, 7, z + 1, z + 2, hx(0x8a8e90)); g.box(x + 1, x + 2, 6, 7, z, z + 3, hx(0x8a8e90)); } g.box(3, 8, 0, 3, 3, 8, hx(0xb98a56)); g.set(5, 4, 2, hx(0xff2010, X_BLINK)); g.set(5, 4, 8, hx(0x60ff80, X_WARM)); mid(M_DRONE, g, 2); }
        { Grid g(16, 14, 16, .5f); g.ball(8, 7, 8, 6.5f, 5, 6.5f, hx(0xffffff, X_TINT), .7f); g.ball(11, 9, 6, 4, 4, 4, hx(0xffffff, X_TINT), .7f); g.ball(4, 6, 10, 3.6f, 3.4f, 4, hx(0xffffff, X_TINT), .7f); put(M_PUFF, g, 4, 3.5f, 4, 3); }
        { // the arm of a crane. It turns about its mast
            Grid g(116, 14, 5, .5f); const u32 y_ = hx(0xd8a020), d = hx(0x54585c); for (int x = 0; x < 116; x++) { g.set(x, 2, 0, y_); g.set(x, 2, 4, y_); if (x > 24) { g.set(x, 2 + abs((x % 8) - 4), 2, y_); g.set(x, 6, 2, y_); } if (x % 8 == 0) g.box(x, x + 1, 2, 3, 0, 5, y_); } g.box(0, 8, 0, 4, 0, 5, hx(0x9a968c)); g.box(26, 31, 0, 6, 0, 5, y_); g.box(27, 30, 6, 13, 1, 4, y_); g.box(31, 35, 0, 3, 3, 5, hx(0x26343c, X_GLASS)); for (int x = 4; x < 28; x++) g.set(x, 12 - (28 - x) * 9 / 24, 2, d); for (int x = 30; x < 92; x++) g.set(x, 12 - (x - 30) * 6 / 62, 2, d); g.box(28, 29, 13, 14, 2, 3, hx(0xff2010, X_BLINK)); g.box(114, 116, 3, 4, 2, 3, hx(0xff2010, X_BLINK)); g.box(80, 83, 0, 2, 1, 4, d); put(M_CRANE, g, 14.25f, 0, 1.25f, 2);
        }
        { Grid g(48, 120, 9, .125f); const u32 d = hx(0x3a3e42), o = hx(0xd8642a); g.box(0, 48, 0, 1, 0, 9, d); g.box(0, 48, 8, 9, 0, 1, o); g.box(0, 48, 8, 9, 8, 9, o); g.two(0, 1, 0, 9, 0, 9, o); g.box(0, 48, 1, 4, 0, 1, o); g.two(4, 5, 0, 120, 4, 5, d); for (int k = 0; k < 2; k++) { const int x = k ? 28 : 13; g.box(x, x + 4, 1, 7, 3, 6, hx(0x2b2d33)); g.box(x, x + 4, 7, 12, 3, 6, hx(0xffffff, X_TINT)); g.box(x + 1, x + 3, 12, 14, 3, 5, hx(0xb07a58)); g.box(x, x + 4, 14, 15, 2, 6, hx(0xe8c020)); g.box(x + 3, x + 4, 10, 12, 0, 3, hx(0xffffff, X_TINT)); g.box(x + 3, x + 6, 12, 13, 0, 1, hx(0xe8e4d8)); } g.box(20, 24, 1, 4, 3, 6, hx(0x2c5a9a)); put(M_GONDOLA, g, 3, 0, 0, 2); }
        for (int k = 0; k < 2; k++) { Grid g(10, 5, 6, .125f); const u32 p = hx(0xffffff, X_TINT); g.box(4, 6, 2, 3, 0, 6, p); g.box(4, 6, 2, 4, 1, 3, p); g.box(4, 6, 2, 3, 0, 1, hx(0xc89030)); if (k) g.two(1, 4, 3, 4, 2, 4, p), g.two(0, 1, 4, 5, 2, 4, p); else g.two(1, 4, 2, 3, 2, 4, p), g.two(0, 1, 1, 2, 2, 4, p); mid(M_BIRD + k, g, 1); }
        { Grid g(2, 2, 64, .015f); for (int z = 0; z < 64; z++) { g.box(0, 2, 0, 2, z, z + 1, hx(z % 8 < 4 ? 0xf2f0ea : 0xd6d8dc)); if (z % 8 == 0) g.set(0, 1, z, 0); } put(M_WEB, g, .015f, .015f, .96f, 1); } // 0.96 m of thread, away from whoever holds it
        { Grid g(17, 17, 2, .04f); for (int k = 0; k < 8; k++) { const float a = k * PI / 4 + .2f; const int L = 5 + (k * 5 % 4); for (float r = 0; r < L; r += .5f) g.set((int)(8.5f + cosf(a) * r), (int)(8.5f + sinf(a) * r), 0, white); } g.box(7, 10, 7, 10, 0, 2, white); for (int k = 0; k < 40; k++) { const float a = k * PI / 20; g.set((int)(8.5f + cosf(a) * 3.4f), (int)(8.5f + sinf(a) * 3.4f), 0, white); } put(M_SPLAT, g, .34f, .34f, .08f, 1); }
        { // a hand around the thread, which runs up (y). Right hand: the palm on its right, four fingers around the far side, the thumb closes over them from the near left
            Grid g(12, 58, 14, .0125f); const u32 s = hx(0xb0845a), s2 = hx(0x8f6844), s3 = hx(0xc59a6e), c = hx(0x2c4a5a), th = hx(0xece9e0); const int B_ = 44; // the lowest finger
            g.box(6, 9, B_, B_ + 9, 2, 9, s); g.box(5, 6, B_, B_ + 9, 5, 9, s); g.box(4, 9, B_ - 3, B_ + 1, 4, 9, s2); // palm, heel
            for (int k = 0; k < 4; k++) { const int y = B_ + k * 2 + (k > 1), tip = k == 0 ? 4 : 5; const u32 q = k & 1 ? s : s3; g.box(2, 8, y, y + 2, 0, 2, q); g.box(8, 9, y, y + 2, 1, 2, q); g.box(1, 3, y, y + 2, 1, tip, q); g.box(2, 5, y, y + 2, tip, tip + 1, q); }
            g.box(5, 8, B_ + 7, B_ + 11, 6, 9, s2); g.box(3, 6, B_ + 8, B_ + 11, 6, 8, s2); g.box(1, 4, B_ + 9, B_ + 11, 4, 7, s3); // the thumb
            g.box(4, 9, B_ - 6, B_ - 3, 4, 9, s2); g.box(3, 10, 0, B_ - 6, 3, 10, c); g.box(3, 10, B_ - 8, B_ - 5, 3, 10, hx(0x223a48)); for (int y = 2; y < B_ - 9; y += 9) g.box(9, 10, y, y + 1, 3, 10, hx(0x264150)); g.box(3, 5, B_ - 5, 58, 2, 4, th); // wrist, sleeve, thread
            Grid m(12, 58, 14, .0125f); for (int y = 0; y < 58; y++) for (int z = 0; z < 14; z++) for (int x = 0; x < 12; x++) m.set(11 - x, y, z, g.at(x, y, z)); put(M_FIST, g, .05f, .62f, .0375f, 1); put(M_FIST_L, m, .10f, .62f, .0375f, 1); }
        { // a flat hand on a wall (at z = 0), seen from behind. The right one: thumb on the left, then four fingers
            Grid g(20, 48, 9, .0125f); const u32 s = hx(0xb0845a), s2 = hx(0x8f6844), s3 = hx(0xc59a6e), c = hx(0x2c4a5a); g.box(7, 15, 26, 34, 0, 3, s); g.box(8, 14, 27, 33, 3, 4, s2); g.box(8, 14, 23, 26, 0, 4, s2);
            static const int L[4] = { 7, 9, 8, 6 }; for (int k = 0; k < 4; k++) { const int x = 7 + k * 2 + (k > 2 ? 0 : 0); g.box(x, x + 2, 34, 34 + L[k], 0, 2, k & 1 ? s : s3); g.box(x, x + 2, 34, 35, 2, 3, s2); if (k < 3) g.box(x + 1, x + 2, 35 + L[k] - 2, 34 + L[k], 0, 2, 0); }
            g.box(5, 7, 27, 31, 0, 3, s2); g.box(3, 6, 30, 33, 0, 2, s3); g.box(2, 4, 32, 36, 0, 2, s3); for (int y = 0; y < 23; y++) { const int z = (23 - y) / 6; g.box(7, 15, y, y + 1, z, z + 5, y > 20 ? hx(0x223a48) : c); }
            Grid m(20, 48, 9, .0125f); for (int y = 0; y < 48; y++) for (int z = 0; z < 9; z++) for (int x = 0; x < 20; x++) m.set(19 - x, y, z, g.at(x, y, z)); put(M_PALM, g, .1375f, .375f, 0, 1); put(M_PALM_L, m, .1125f, .375f, 0, 1); }
        fast(); seats(); street();
        { Grid g(4, 4, 4, .5f); g.box(0, 4, 0, 4, 0, 4, hx(0xff2010, X_BLINK)); mid(M_BEACON, g, 1); }
        { Grid g(40, 40, 2, .05f); for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) { const float r = hypotf(x - 19.5f, y - 19.5f); if (r < 20 && r >= 18.9f) g.box(x, x + 1, y, y + 1, 0, 2, hx(0xffffff, X_GLOW)); } put(M_RING, g, 1, 1, .05f, 1); } // to fly through, a meter wide until it is scaled
        { Grid g(20, 22, 20, .0625f); const u32 iron = hx(0x3c4146), red = hx(0xb8281c), brass = hx(0xb08a3c); g.box(3, 17, 0, 2, 3, 17, iron); g.box(6, 14, 2, 8, 6, 14, iron); g.box(5, 15, 7, 9, 5, 15, hx(0x565c62)); g.box(9, 11, 9, 20, 9, 11, brass); for (int k = 0; k < 4; k++) g.box(k & 1 ? 14 : 4, k & 1 ? 16 : 6, 2, 3, k & 2 ? 14 : 4, k & 2 ? 16 : 6, brass);
          for (int z = 0; z < 20; z++) for (int x = 0; x < 20; x++) { const float r = hypotf(x - 9.5f, z - 9.5f); if ((r < 10 && r > 7.9f) || (r <= 8 && (abs(2 * x - 19) < 3 || abs(2 * z - 19) < 3))) g.box(x, x + 1, 17, 19, z, z + 1, red); } mid(M_VALVE, g, 1); } // a hand wheel, at the height of a hand
        { Grid g(16, 24, 16, .25f); for (int y = 0; y < 24; y++) for (int z = 0; z < 16; z++) for (int x = 0; x < 16; x++) { float r = sqrtf((x - 7.5f) * (x - 7.5f) + (z - 7.5f) * (z - 7.5f)); if (r < 7.9f && r >= 6.8f && (y < 1 || (y % 6 == 0 && (x + z) % 3))) g.set(x, y, z, hx(0xffffff, X_GLOW)); } mid(M_PINPOST, g, 1); }
    }
};

// ---- the ground, a picture of 96 x 96 m for every kind of block, one dot for every voxel
struct Paint {
    static const int N = CELL * 4;
    std::vector<u8> px; // N x N x layers x 4
    void set(int l, int x, int y, vec3 c) { u8* p = &px[(((size_t)l * N + y) * N + x) * 4]; for (int k = 0; k < 3; k++) p[k] = (u8)(clampf((&c.x)[k], 0, 1) * 255); p[3] = 255; }
    void build() {
        px.assign((size_t)N * N * G_LAYERS * 4, 255);
        spread(G_LAYERS * 16, [&](int job) {
            const int l = job / 16;
            for (int y = job % 16 * N / 16; y < (job % 16 + 1) * N / 16; y++) for (int x = 0; x < N; x++) set(l, x, y, dot_(l, (x + .5f) / 4, (y + .5f) / 4, x, y));
        });
    }
    static vec3 dot_(int l, float x, float z, int ix, int iz) {
        const float g = hf(ix, iz, l), big = hf(ix / 9, iz / 9, l + 20), n = .92f + .10f * g + .06f * big;
        const vec3 tar = V(.235f, .238f, .245f) * n, slab = V(.60f, .585f, .555f) * n, white = V(.80f, .80f, .77f) * (.9f + .1f * g), yellow = V(.82f, .62f, .16f) * (.9f + .1f * g), grass = V(.36f, .46f, .22f) * (.80f + .35f * g);
        auto paved = [&](float s) { bool joint = fmodf(x, s) < .25f || fmodf(z, s) < .25f; return slab * (joint ? .80f : (.95f + .08f * hf(ifloor(x / s), ifloor(z / s), 3))); };
        if (l == G_STREET) {
            const float a = tmin(x, 96 - x), b = tmin(z, 96 - z); // from the middle of either street
            const bool ra = a < 6, rb = b < 6;
            if (!ra && !rb) return (a < 6.25f && b >= 6) || (b < 6.25f && a >= 6) ? slab * 1.12f : (a < 10 || b < 10) ? paved(2) : paved(4);
            if (ra && rb) return tar;
            const float u = ra ? a : b, v = ra ? b : a, w = ra ? z : x; // u: across, v: how far from the crossing
            if (v < 10) { if (v > 7 && v < 9.5f && fmodf(u + .5f, 1.5f) < .75f) return white; return tar; }
            if (v < 10.75f && v >= 10.25f && u < 3.9f) return white; // where one stops
            if (u < .5f && u >= .25f) return yellow;
            if (u >= 3.75f && u < 4 && fmodf(w, 6) < 5.5f && v > 14) return white * .9f; // where one parks
            if (u >= 4 && fmodf(w, 6.5f) < .25f && v > 14) return white * .9f;
            if (hf(ifloor(w / 7), ifloor(u / 3), 6) < .06f) return tar * .80f; // it was dug up here
            float mx = fmodf(w, 32) - 16, mz = u - 2; if (mx * mx + mz * mz < .35f) return V(.16f, .16f, .17f);
            return tar * (u > 1 && u < 1.6f ? .93f : 1);
        }
        if (l == G_STREET_P) { // as laid, and then left alone
            const float a = tmin(x, 96 - x), b = tmin(z, 96 - z); const float hole = hf(ifloor(x / 1.5f), ifloor(z / 1.25f), 41), c1 = fabsf(fmodf(x * .7f + z + 3 * sinf(z * .9f) + 2 * sinf(x * 1.7f) + 200, 17) - 8.5f), c2 = fabsf(fmodf(x - z * .6f + 3 * sinf(x * .8f) + 2 * sinf(z * 1.3f) + 200, 23) - 11); vec3 c = dot_(G_STREET, x, z, ix, iz);
            if (a >= 6.25f && b >= 6.25f) { const float s = hf(ifloor(x / 2), ifloor(z / 2), 43); if (s < .07f) return V(.36f, .31f, .25f) * n; c = c * (.74f + .14f * s); if (c1 < .2f || c2 < .16f) c = g < .4f ? V(.34f, .42f, .20f) : c * .6f; return c; }
            c = mix(c, tar * 1.15f, .35f + .4f * (hf(ifloor(x), ifloor(z), 44) < .4f)); if (hole < .022f) return V(.13f, .125f, .12f) * n; if (hole > .95f) c = tar * .72f; if (c1 < .16f || c2 < .16f) c = c * .62f; if (big < .05f) c = c * .8f; return c;
        }
        if (l == G_STREET_R) { const float a = tmin(x, 96 - x), b = tmin(z, 96 - z); if (a >= 6.25f && b >= 6.25f) { const bool edge = tmin(a, b) < 6.75f || (tmin(a, b) > 9.25f && tmin(a, b) < 9.75f); const int k = ifloor(x) + ifloor(z); return edge ? V(.50f, .46f, .42f) * n : (k & 1 ? V(.68f, .65f, .58f) : V(.60f, .565f, .50f)) * (.95f + .07f * g); } const vec3 c = dot_(G_STREET, x, z, ix, iz); return len(c - tar) < .03f || c.x < .2f ? tar * .84f : c; }
        if (l == G_POOR) { const float c1 = fabsf(fmodf(x + z * .5f + 4 * sinf(z * .5f) + 200, 13) - 6.5f), p = hf(ifloor(x / 7), ifloor(z / 5), 45), q = hf(ifloor(x / 3), ifloor(z / 3), 46), wet = sinf(x * .31f + 2) * sinf(z * .37f + 1) + .4f * sinf(x * .9f + z * .7f); if (wet > 1.12f && hf(ifloor(x / 16), ifloor(z / 16), 47) < .22f) return wet > 1.22f ? V(.27f, .29f, .31f) * n : V(.37f, .32f, .26f) * n; if (p < .30f) return c1 < .2f ? V(.36f, .40f, .22f) * n : V(.45f, .44f, .41f) * n * (q < .2f ? .85f : 1); if (q < .22f && g < .7f) return V(.40f, .45f, .24f) * n; return V(.46f, .40f, .32f) * n * (.9f + .2f * q); }
        if (l == G_RICH) { if (x < 10 || z < 10 || x > 86 || z > 86) return dot_(G_STREET_R, x + 200, z + 200, ix, iz); const float u = fmodf(x - 10, 39), v = tmin(z - 10, 86 - z); if (u > 13.5f && u < 20.5f && v < 33) return (ifloor(x * 2) + ifloor(z * 2)) & 1 ? V(.74f, .70f, .62f) * n : V(.68f, .64f, .56f) * n; if (u > 12 && u < 25 && v >= 23 && v < 33) return V(.72f, .68f, .60f) * n; return V(.31f, .46f, .19f) * ((.86f + .18f * g) * (ifloor((x + z) / 3) & 1 ? 1.10f : .95f)); }
        if (l == G_STONE) { const int a = ifloor(x / 4), b = ifloor(z / 4); const float s = fabsf(fmodf(x, 4) - 2) + fabsf(fmodf(z, 4) - 2); const bool joint = fmodf(x, 4) < .25f || fmodf(z, 4) < .25f; return s < .9f ? V(.42f, .34f, .28f) * n : joint ? V(.52f, .48f, .42f) * n : ((a + b) & 1 ? V(.69f, .655f, .585f) : V(.62f, .58f, .51f)) * (.96f + .06f * g); }
        if (l == G_PLAZA) { bool in = hf(ifloor(x / 2), ifloor(z / 2), 12) < .12f; return paved(4) * (in ? .86f : 1); }
        if (l == G_PARK) { const float a = fabsf(x - 48), b = fabsf(z - 48), r = sqrtf(a * a + b * b); if (x < 10 || z < 10 || x > 86 || z > 86) return paved(2); if (a < 2 || b < 2 || fabsf(a - b) < 1.6f || r < 9) return r < 4 && r > 3 ? V(.4f, .42f, .44f) : r < 3 ? V(.24f, .42f, .50f) * n : V(.66f, .58f, .44f) * n; return grass; }
        if (l == G_LOT) { if (x < 10 || z < 10 || x > 86 || z > 86) return paved(2); const float w = fmodf(z - 10, 19); if ((w < 5.5f || w > 13.5f) && fmodf(x - 10, 2.75f) < .25f && x > 13 && x < 83) return white * .85f; return tar * 1.12f; }
        if (l == G_UNDER) { const float u = fabsf(x - 48); if (u < 21) { const float w = fmodf(z, 24); if (u > 3 && u < 8.5f && fmodf(z, 2.75f) < .25f) return white * .8f; (void)w; return tar * 1.05f; } return u > 36 ? paved(2) : V(.44f, .43f, .38f) * n; }
        if (l == G_DECK) { // four lanes either way. x = 48 is the middle
            const float u = fabsf(x - 48);
            if (u < .5f) return slab;
            if (u >= 2 && u < 2.25f) return yellow;
            if (u >= 16.75f && u < 17) return white;
            for (int k = 1; k < 4; k++) { float e = 2.25f + 3.6f * k; if (u >= e && u < e + .25f && fmodf(z, 12) < 3) return white; }
            if (fmodf(z, 24) < .5f) return V(.30f, .30f, .30f);
            return V(.40f, .395f, .38f) * n * (fmodf(u - 2.25f, 3.6f) > .7f && fmodf(u - 2.25f, 3.6f) < 1.2f ? .92f : 1);
        }
        if (l == G_LAWN) { if (x < 10 || z < 10 || x > 86 || z > 86) return paved(2); const float w = fmodf(x - 10, 19); if ((z < 28 || z > 68) && w > 14.5f && w < 17.5f) return V(.55f, .53f, .50f) * n; if (z > 47.5f && z < 48.5f) return V(.42f, .33f, .22f) * n; return grass * (hf(ifloor((x - 10) / 19), z > 48, 31) < .4f ? .9f : 1.08f); }
        if (l == G_WORKS) { if (x < 10 || z < 10 || x > 86 || z > 86) return paved(4) * .85f; const float r = fabsf(fmodf(x + 200, 96) - 48.6f); if (r > .6f && r < .9f) return V(.34f, .31f, .29f); return V(.42f, .41f, .39f) * (n * (hf(ifloor(x / 6), ifloor(z / 6), 33) < .2f ? .82f : hf(ifloor(x / 11), ifloor(z / 5), 35) < .15f ? .90f : 1)); }
        return paved(6);
    }
};

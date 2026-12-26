// vox.h - the food. Every computer is a solid block of small voxels with its insides modeled: board, chips, drives, fans, tubes.
#pragma once
#include "render.h"

enum Stuff { AIR, BEIGE, TAN_, DARK, KEYS, SCREEN, GLASS, PCB, CHIP, BRAIN, COPPER, STEEL, PLATE, BATTERY, REDW, YELW, LED, GREY, WHITE, BLUE, FANB, MEAT, WOOD, TAPE, STUFFS };
// color, how it is drawn, how hard it is to bite (1 = anything can), what it is worth, which crunch it makes (0 plastic 1 metal 2 glass 3 board)
struct StuffDef { u32 col; int mat; float hard, worth; int crunch; };
static const StuffDef STUFF[STUFFS] = {
    { 0, 0, 0, 0, 0 }, { 0xcdbf9b, M_MATTE, 1, 1, 0 }, { 0x9f9273, M_MATTE, 1, 1, 0 }, { 0x2b2d33, M_MATTE, 1, 1, 0 }, { 0xe6dfcc, M_MATTE, 1, 1, 0 }, { 0x59f0a0, M_SCREEN, 1, 2, 2 }, { 0x3b5a58, M_GLASS, 1, 1, 2 },
    { 0x1f7a45, M_MATTE, 1.1f, 4, 3 }, { 0x17181c, M_GLASS, 1.2f, 8, 3 }, { 0xf2b632, M_METAL, 1, 40, 3 }, { 0xc8713a, M_METAL, 1.2f, 5, 1 }, { 0x7f868f, M_METAL, 1.9f, 2, 1 }, { 0xc3cad2, M_METAL, 1.6f, 6, 1 },
    { 0xe8662a, M_MATTE, 1, 10, 0 }, { 0xc92f2f, M_MATTE, 1, 2, 0 }, { 0xe0c22e, M_MATTE, 1, 2, 0 }, { 0xffffff, M_RGB, 1, 3, 2 }, { 0x5e636c, M_MATTE, 1, 1, 0 }, { 0xe9ebe8, M_MATTE, 1, 0, 0 }, { 0x2f5d8c, M_MATTE, 1.3f, 1, 1 },
    { 0x14151a, M_MATTE, 1, 1, 0 }, { 0xb5522f, M_MATTE, 1, 0, 0 }, { 0x7a4e2c, M_MATTE, 1, 0, 0 }, { 0x4a3324, M_GLASS, 1, 4, 0 }
};

struct Vox {
    int nx = 0, ny = 0, nz = 0; float vs = 0.0125f; std::vector<u8> m; int sx0 = 0, sx1 = 1, sy0 = 0, sy1 = 1; u32 phos = 0x59f0a0;      // s: the rectangle the screen fills, for its picture
    void size(int x, int y, int z, float s) { nx = x; ny = y; nz = z; vs = s; m.assign((size_t)x * y * z, 0); }
    int at(int x, int y, int z) const { return x + nx * (y + ny * z); }
    bool in(int x, int y, int z) const { return x >= 0 && y >= 0 && z >= 0 && x < nx && y < ny && z < nz; }
    u8 get(int x, int y, int z) const { return in(x, y, z) ? m[at(x, y, z)] : 0; }
    void set(int x, int y, int z, u8 s) { if (in(x, y, z)) m[at(x, y, z)] = s; }
    void box(int x0, int y0, int z0, int x1, int y1, int z1, u8 s) { for (int z = z0; z <= z1; z++) for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) set(x, y, z, s); }      // both ends included
    void shell(int x0, int y0, int z0, int x1, int y1, int z1, u8 s, int t = 1) { box(x0, y0, z0, x1, y1, z1, s); box(x0 + t, y0 + t, z0 + t, x1 - t, y1 - t, z1 - t, AIR); }
    void screen(int x0, int y0, int x1, int y1, int z) { box(x0, y0, z, x1, y1, z, SCREEN); sx0 = x0; sx1 = x1 + 1; sy0 = y0; sy1 = y1 + 1; }
    void discZ(int cx, int cy, int z0, int z1, float r0, float r1, u8 s) { int R = (int)r1 + 1; for (int z = z0; z <= z1; z++) for (int y = -R; y <= R; y++) for (int x = -R; x <= R; x++) { float d = sqrtf((float)(x * x + y * y)); if (d >= r0 && d <= r1) set(cx + x, cy + y, z, s); } }
    void fanZ(int cx, int cy, int z, float r) { discZ(cx, cy, z, z, 0, r, FANB); discZ(cx, cy, z, z, r - 1, r, LED); for (int y = -(int)r; y <= r; y++) for (int x = -(int)r; x <= r; x++) { float d = sqrtf((float)(x * x + y * y)), a = atan2f((float)y, (float)x) + d * 0.18f; if (d > 1.5f && d < r - 1.2f && sinf(a * 5) > 0.35f) set(cx + x, cy + y, z, GREY); } }
    // a flat board lying at height y, with chips, traces and one brain
    void board(int x0, int z0, int x1, int z1, int y, u32 seed, bool brain) {
        box(x0, y, z0, x1, y, z1, PCB); for (int z = z0; z <= z1; z += 3) for (int x = x0; x <= x1; x++) if (rnd01(seed) < 0.5f) set(x, y, z, COPPER);
        int n = (x1 - x0) * (z1 - z0) / 42; for (int i = 0; i < n; i++) { int w = 1 + (int)(rnd01(seed) * 4), d = 1 + (int)(rnd01(seed) * 3), x = x0 + 1 + (int)(rnd01(seed) * tmax(1, x1 - x0 - w - 1)), z = z0 + 1 + (int)(rnd01(seed) * tmax(1, z1 - z0 - d - 1)); float k = rnd01(seed); box(x, y + 1, z, tmin(x + w, x1), y + 1 + (k > 0.85f), tmin(z + d, z1), k < 0.7f ? CHIP : k < 0.85f ? PLATE : REDW); }
        if (brain) { int cx = (x0 + x1) / 2, cz = (z0 + z1) / 2; box(cx - 3, y + 1, cz - 3, cx + 3, y + 3, cz + 3, BRAIN); box(cx - 2, y + 4, cz - 2, cx + 2, y + 4, cz + 2, STEEL); }
    }
    int count() const { int n = 0; for (u8 x : m) n += x != 0; return n; }

    void build(Mesh& M) const {      // faces between something and nothing, with corner shade; equal neighbors in a row share one face
        static u32 g_ver = 1; M.ver = ++g_ver; M.v.clear(); static const int AX[3][2] = { { 1, 2 }, { 2, 0 }, { 0, 1 } }; int dim[3] = { nx, ny, nz }; const float ox = nx * 0.5f, oz = nz * 0.5f; auto solid = [&](const int* p) { return get(p[0], p[1], p[2]) != 0; };
        for (int a = 0; a < 3; a++) for (int s = -1; s <= 1; s += 2) {
            int U = AX[a][0], W = AX[a][1]; int p[3]; for (p[a] = 0; p[a] < dim[a]; p[a]++) for (p[W] = 0; p[W] < dim[W]; p[W]++) {
                int run = -1; u32 rk = 0; auto key = [&](int u) -> u32 {
                    p[U] = u; u8 k = m[at(p[0], p[1], p[2])]; if (!k) return 0; int q[3] = { p[0], p[1], p[2] }; q[a] += s; if (solid(q)) return 0; bool e[8]; static const int D[8][2] = { { -1, -1 }, { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 } };
                    for (int i = 0; i < 8; i++) { int c[3] = { q[0], q[1], q[2] }; c[U] += D[i][0]; c[W] += D[i][1]; e[i] = solid(c); } u32 r = k; for (int i = 0; i < 4; i++) { bool s1 = e[(i * 2 + 7) % 8], s2 = e[(i * 2 + 1) % 8]; int o = s1 && s2 ? 3 : (int)s1 + (int)s2 + (int)e[i * 2]; r |= (u32)o << (8 + i * 2); } return r;
                };
                auto flush = [&](int end) {
                    if (run < 0) return; const StuffDef& d = STUFF[rk & 255]; bool scr = (rk & 255) == SCREEN && a == 2 && s < 0; u32 col = (rk & 255) == SCREEN ? phos : d.col; int mat = (rk & 255) == SCREEN && !scr ? (int)M_GLASS : d.mat; if ((rk & 255) == SCREEN && !scr) col = STUFF[GLASS].col; Vtx v[4];
                    for (int i = 0; i < 4; i++) {
                        float c[3]; c[a] = p[a] + (s > 0 ? 1.0f : 0.0f); c[U] = (i == 1 || i == 2) ? (float)end : (float)run; c[W] = p[W] + (i >= 2 ? 1.0f : 0.0f); Vtx& t = v[i]; t.x = (c[0] - ox) * vs; t.y = c[1] * vs; t.z = (c[2] - oz) * vs;
                        if (scr) { t.u = 1 - (c[0] - sx0) / (sx1 - sx0); t.v = 1 - (c[1] - sy0) / (sy1 - sy0); } else { t.u = c[U] + 0.0f; t.v = c[W]; } t.r = col >> 16; t.g = col >> 8; t.b = col; t.m = mat; i8 nn[3] = { 0, 0, 0 }; nn[a] = (i8)(s * 127); t.nx = nn[0]; t.ny = nn[1]; t.nz = nn[2]; t.ao = (i8)(127 - 33 * (rk >> (8 + i * 2) & 3));
                    }
                    static const int F[2][6] = { { 0, 1, 2, 0, 2, 3 }, { 1, 2, 3, 1, 3, 0 } }; int ao[4]; for (int i = 0; i < 4; i++) ao[i] = rk >> (8 + i * 2) & 3; const int* f = F[ao[0] + ao[2] > ao[1] + ao[3]]; for (int i = 0; i < 6; i++) M.v.push_back(v[f[i]]); run = -1;
                };
                for (int u = 0; u < dim[U]; u++) { u32 k = key(u); if (run >= 0 && k != rk) flush(u); if (k && run < 0) { run = u; rk = k; } } flush(dim[U]);
            }
        }
    }
};

// ------------------------------------------------------------------ the menu
enum Kind { K_MICRO, K_DESK, K_LAPTOP, K_GAMER, K_RACK, K_TAPE, K_BOSS, K_OVEN, KINDS };
static const char* KIND_NAME[KINDS] = { "HOME COMPUTER", "OFFICE COMPUTER", "LAPTOP", "GAMING COMPUTER", "SERVER", "TAPE MACHINE", "THE MAINFRAME", "MICROWAVE" };

static void keysRow(Vox& v, int x0, int x1, int z0, int z1, int y, u8 k) { for (int z = z0; z <= z1; z += 2) for (int x = x0 + (z / 2 & 1); x < x1; x += 2) v.set(x, y, z, k); }
static void makeVox(int kind, Vox& v, u32 seed) {
    u32 r = seed * 7919u + 13; for (int i = 0; i < 5; i++) rnd01(r);
    if (kind == K_MICRO) {                // keyboard and computer in one, with a small set on top
        v.size(34, 32, 30, 0.0125f); v.shell(0, 0, 0, 33, 6, 29, BEIGE); v.board(2, 2, 31, 27, 1, r, false); v.box(1, 6, 1, 32, 6, 11, DARK); keysRow(v, 3, 30, 2, 10, 7, KEYS); v.box(10, 7, 2, 23, 7, 2, KEYS);
        v.shell(5, 7, 13, 28, 30, 29, BEIGE); v.box(6, 9, 13, 27, 29, 13, TAN_); v.screen(8, 12, 25, 27, 13); v.box(7, 11, 14, 26, 28, 15, GLASS); v.box(11, 14, 16, 22, 25, 20, GLASS); v.box(15, 18, 21, 18, 21, 26, COPPER); v.box(7, 8, 15, 26, 8, 27, PCB); v.box(13, 9, 17, 18, 11, 22, BRAIN); v.box(24, 10, 13, 25, 10, 13, REDW); v.phos = seed & 1 ? 0x59f0a0 : 0xffb347;
    } else if (kind == K_DESK) {          // flat case with a tube monitor on it, keyboard in front
        v.size(40, 44, 44, 0.0125f); v.shell(2, 0, 12, 37, 10, 43, BEIGE); v.box(3, 1, 13, 36, 1, 42, STEEL); v.board(4, 14, 35, 41, 2, r, true); v.shell(24, 3, 14, 34, 7, 24, PLATE); v.box(26, 4, 16, 32, 5, 22, CHIP); v.shell(4, 3, 30, 14, 8, 41, STEEL); v.box(6, 4, 32, 12, 7, 39, COPPER); v.box(24, 5, 12, 34, 5, 12, DARK); v.box(24, 7, 12, 34, 7, 12, DARK); v.set(6, 4, 12, LED); v.set(8, 4, 12, YELW);
        for (int x = 15; x < 24; x += 2) v.box(x, 4, 26, x, 7, 40, x % 4 ? REDW : YELW); v.box(12, 11, 20, 27, 12, 36, TAN_); v.shell(4, 13, 14, 35, 43, 38, BEIGE); v.box(8, 16, 38, 31, 38, 41, BEIGE); v.box(5, 15, 14, 34, 42, 14, TAN_); v.screen(8, 19, 31, 39, 14); v.box(7, 18, 15, 32, 40, 17, GLASS); v.box(11, 22, 18, 28, 36, 23, GLASS); v.box(16, 26, 24, 23, 32, 34, COPPER); v.box(7, 14, 18, 32, 14, 36, PCB); v.box(9, 15, 20, 13, 19, 26, CHIP);
        v.box(3, 0, 0, 36, 2, 9, BEIGE); keysRow(v, 5, 35, 1, 8, 3, KEYS); static const u32 P[3] = { 0x59f0a0, 0xffb347, 0x7fc4ff }; v.phos = P[seed % 3];
    } else if (kind == K_LAPTOP) {
        v.size(32, 26, 26, 0.0125f); v.shell(0, 0, 0, 31, 3, 23, DARK); v.board(1, 8, 30, 22, 1, r, false); v.box(1, 1, 1, 30, 2, 6, BATTERY); v.box(13, 1, 12, 18, 2, 17, BRAIN); v.box(0, 3, 0, 31, 3, 23, DARK); keysRow(v, 2, 30, 9, 20, 4, GREY); v.box(12, 3, 2, 19, 3, 6, GREY);
        v.box(0, 3, 23, 31, 25, 25, DARK); v.screen(2, 6, 29, 24, 23); v.box(2, 6, 24, 29, 24, 24, GLASS); v.phos = 0x9fd8ff;
    } else if (kind == K_GAMER) {
        v.size(24, 48, 46, 0.0125f); v.shell(0, 1, 0, 23, 47, 45, FANB); v.box(1, 0, 2, 4, 0, 43, DARK); v.box(19, 0, 2, 22, 0, 43, DARK); v.fanZ(11, 10, 0, 7); v.fanZ(11, 25, 0, 7); v.box(3, 35, 0, 20, 45, 0, DARK); v.screen(4, 36, 19, 45, 0); v.box(23, 6, 5, 23, 43, 41, GLASS); v.box(23, 5, 4, 23, 5, 42, LED); v.box(23, 44, 4, 23, 44, 42, LED);
        v.box(1, 12, 6, 2, 44, 42, PCB); for (int y = 14; y < 43; y += 2) for (int z = 8; z < 40; z++) if (rnd01(r) < 0.45f) v.set(3, y, z, rnd01(r) < 0.6f ? CHIP : COPPER); v.box(3, 30, 22, 7, 38, 30, BRAIN); v.box(8, 29, 21, 14, 39, 31, PLATE); for (int y = 30; y < 39; y += 2) v.box(9, y, 21, 14, y, 31, COPPER); v.box(3, 18, 8, 17, 22, 38, CHIP); v.box(4, 17, 10, 16, 17, 36, LED); v.box(3, 19, 9, 16, 21, 12, PLATE); for (int i = 0; i < 4; i++) v.box(3, 30, 8 + i * 3, 8, 41, 8 + i * 3, i & 1 ? (u8)LED : (u8)PCB); v.shell(3, 2, 22, 20, 10, 43, STEEL); v.box(5, 3, 24, 18, 8, 41, COPPER); v.phos = 0xff4fd8;
    } else if (kind == K_RACK) {
        v.size(36, 92, 44, 0.0125f); v.shell(0, 0, 1, 35, 91, 43, DARK); v.box(2, 2, 1, 33, 89, 1, AIR); for (int k = 0; k < 4; k++) v.box(k & 1 ? 32 : 1, 1, k & 2 ? 40 : 2, k & 1 ? 34 : 3, 90, k & 2 ? 42 : 4, STEEL);
        for (int i = 0; i < 9; i++) { int y = 3 + i * 9 + (i > 4 ? 6 : 0); bool face = i == 5; if (face) y -= 0; v.shell(2, y, 1, 33, y + 6, 40, STEEL); v.board(3, 6, 32, 39, y + 1, r + i * 77, i == 4 || i == 8); v.box(3, y + 1, 1, 32, y + 5, 1, FANB); for (int x = 5; x < 24; x += 3) v.box(x, y + 2, 0, x + 1, y + 4, 0, GREY); v.set(28, y + 3, 0, LED); v.set(30, y + 3, 0, LED); if (i % 3 == 1) { v.box(5, y + 2, 8, 14, y + 4, 18, PLATE); v.box(18, y + 2, 8, 27, y + 4, 18, PLATE); } }
        v.box(2, 46, 1, 33, 53, 3, FANB); v.screen(9, 45, 26, 54, 0); v.box(9, 45, 1, 26, 54, 2, GLASS); v.phos = 0x66e0ff;
    } else if (kind == K_TAPE) {
        v.size(44, 96, 36, 0.0125f); v.shell(0, 0, 1, 43, 95, 35, BLUE, 2); v.box(2, 50, 1, 41, 93, 1, GREY); v.box(3, 51, 2, 40, 92, 3, TAN_); for (int k = 0; k < 2; k++) { int cx = k ? 32 : 11; v.discZ(cx, 78, 0, 1, 0, 9.5f, PLATE); v.discZ(cx, 78, 0, 0, 3, 8.2f, TAPE); v.discZ(cx, 78, 0, 0, 0, 2, REDW); } v.box(18, 60, 0, 25, 66, 1, STEEL); v.box(11, 67, 0, 32, 67, 0, TAPE); v.screen(10, 52, 33, 63, 0); v.box(10, 52, 1, 33, 63, 3, GLASS);
        v.box(2, 3, 1, 41, 48, 1, KEYS); for (int y = 8; y < 46; y += 5) v.box(5, y, 1, 38, y, 1, TAN_); for (int i = 0; i < 6; i++) { v.board(2, 6, 41, 32, 6 + i * 7, r + i * 31, i == 3); } v.box(6, 52, 4, 37, 58, 30, COPPER); v.shell(8, 68, 4, 35, 88, 28, STEEL); v.box(12, 72, 5, 31, 84, 24, CHIP); v.phos = 0xffb347;
    } else if (kind == K_BOSS) {
        v.size(112, 84, 44, 0.03f); v.shell(0, 0, 2, 111, 78, 43, BLUE, 2); v.box(0, 79, 8, 111, 83, 38, KEYS); v.box(2, 2, 2, 109, 76, 2, GREY); v.box(4, 4, 2, 107, 22, 2, KEYS); for (int x = 8; x < 104; x += 3) v.box(x, 7, 2, x, 19, 2, DARK);
        for (int k = 0; k < 2; k++) { int cx = k ? 96 : 15; v.discZ(cx, 60, 0, 2, 0, 11, PLATE); v.discZ(cx, 60, 0, 0, 3, 9.6f, TAPE); v.discZ(cx, 60, 0, 0, 0, 2, REDW); for (int y = 28; y < 46; y += 3) for (int x = cx - 10; x <= cx + 10; x += 3) v.set(x, y, 1, rnd01(r) < 0.5f ? LED : rnd01(r) < 0.5f ? REDW : YELW); }
        v.box(29, 25, 0, 82, 75, 2, DARK); v.screen(32, 28, 79, 72, 0); v.box(32, 28, 1, 79, 72, 4, GLASS); for (int i = 0; i < 8; i++) v.board(4, 8, 107, 40, 4 + i * 9, r + i * 131, false); v.shell(46, 38, 12, 65, 56, 30, PLATE); v.box(47, 39, 13, 64, 55, 29, BRAIN); for (int k = 0; k < 6; k++) v.box(6 + k * 18, 2, 34, 9 + k * 18, 76, 37, k & 1 ? REDW : YELW); v.phos = 0xff5a3c;
    } else {                              // microwave: looks like a set from across the room
        v.size(42, 26, 30, 0.0125f); v.shell(0, 0, 1, 41, 25, 29, WHITE); v.box(2, 3, 1, 29, 22, 1, DARK); v.box(4, 5, 0, 27, 20, 0, GLASS); v.box(29, 5, 0, 30, 20, 0, STEEL); v.box(33, 18, 0, 39, 21, 0, LED); for (int y = 5; y < 16; y += 3) for (int x = 33; x < 40; x += 3) v.box(x, y, 0, x + 1, y + 1, 0, GREY); v.box(6, 1, 6, 26, 2, 25, GLASS); v.box(11, 3, 11, 20, 7, 20, MEAT); v.box(31, 1, 4, 39, 20, 26, STEEL); v.sx1 = 1;
    }
}

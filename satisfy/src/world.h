// world.h - the plot: 256 x 256 x 8192 voxels, generated in 32^3 chunks on worker threads as you go down, kept packed once edited.
#pragma once
#include "data.h"
#include <windows.h>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <deque>
#include <atomic>

static const int CN = 32, CV = 32768;
struct Chunk { u8 b[CV]; int cx, ly, cz; bool modified, modelsOk; double used; std::vector<u16> models; };
static inline int ci(int x, int y, int z) { return x + y * 32 + z * 1024; }

static u32 g_seed = 12345;

// ---------------------------------------------------------------- shape of the land
static int landH(int x, int z) {
    float dx = (x - 128) / 128.0f, dz = (z - 128) / 128.0f; float r = tmax(fabsf(dx), fabsf(dz)); float r2 = sqrtf(dx * dx + dz * dz);
    float h = noise2(x / 46.0f, z / 46.0f, g_seed) * 3.2f + noise2(x / 17.0f, z / 17.0f, g_seed + 5) * 1.1f; h *= smooth(0.06f, 0.35f, r2);
    float rim = smooth(0.66f, 0.98f, r); h += rim * (13 + 9 * noise2(x / 24.0f, z / 24.0f, g_seed + 9)); return SURF + (int)floorf(h);
}
static const int POND = SURF - 2;
static bool treeAt(int x, int z, int& hgt, int& kind) {
    if (x < 3 || z < 3 || x > 252 || z > 252) return false; float d2 = (float)((x - 128) * (x - 128) + (z - 128) * (z - 128)); if (d2 < 15 * 15) return false;
    float grove = noise2(x / 30.0f, z / 30.0f, g_seed + 77); float p = grove > 0.1f ? 0.022f : 0.005f; if (hashf(x, 1, z, g_seed + 31) > p) return false;
    for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) if ((i || j) && hashf(x + i, 1, z + j, g_seed + 31) < hashf(x, 1, z, g_seed + 31)) return false;
    if (landH(x, z) <= POND) return false; u32 h = hash3(x, 2, z, g_seed + 31); hgt = 5 + h % 4; kind = (h >> 8) % 3; return true;
}
// Every stratum ends in a boss chamber sitting on a seal. Index 7's seal is the bottom of the world.
static inline int sealTopY(int s) { return SURF - strataTop(s + 1) + 4; }     // first open y above the seal
static inline vec3 arenaCenter(int s) { return V(128.5f, (float)sealTopY(s) + 1, 128.5f); }
static inline float arenaR(int s) { return s == 7 ? 44.0f : 30.0f; }
static inline int arenaHgt(int s) { return s == 7 ? 30 : 19; }

static void genChunk(int cx, int ly, int cz, u8* o) {
    int X = cx * 32, Y = ly * 32, Z = cz * 32; u32 rs = hash3(cx, ly, cz, g_seed + 900) | 1;
    if (Y > SURF + 48) { memset(o, 0, CV); return; }
    // coarse noise lattice, 4 blocks apart, blended per voxel
    static thread_local float L[4][9][9][9]; bool caves = Y < SURF;
    if (caves) for (int k = 0; k < 9; k++) for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) { float x = (float)(X + i * 4), y = (float)(Y + j * 4), z = (float)(Z + k * 4);
        L[0][k][j][i] = noise3(x / 34, y / 24, z / 34, g_seed + 1) * 0.72f + noise3(x / 13, y / 11, z / 13, g_seed + 2) * 0.28f;
        L[1][k][j][i] = noise3(x / 30, y / 26, z / 30, g_seed + 3); L[2][k][j][i] = noise3(x / 30, y / 26, z / 30, g_seed + 4); L[3][k][j][i] = noise3(x / 11, y / 9, z / 11, g_seed + 5); }
    int hm[32][32]; if (Y + 32 > SURF - 40) for (int z = 0; z < 32; z++) for (int x = 0; x < 32; x++) hm[z][x] = landH(X + x, Z + z);
    // flooded layers: a flat lake through every cave at the bottom of this 32-block slice, with a solid floor
    int sMid = strataAt(tmax(0, SURF - Y - 16)); float fh = hashf(0, ly, 0, g_seed + 444); int lake = 0, liquid = WATER; float fp[8] = { 0.22f, 0.4f, 0.35f, 0.12f, 0, 0.6f, 0.15f, 0.3f };
    if (sMid == 5 || sMid == 7) liquid = LAVA; if (SURF - Y > 70 && fh < fp[sMid]) lake = 2 + (int)(hash3(0, ly, 1, g_seed) % 5);
    static const float cheese[8] = { 0.40f, 0.31f, 0.34f, 0.36f, 0.29f, 0.33f, 0.40f, 0.30f }, tun[8] = { 0.055f, 0.075f, 0.065f, 0.075f, 0.06f, 0.07f, 0.05f, 0.085f };
    for (int z = 0; z < 32; z++) for (int y = 0; y < 32; y++) {
        int wy = Y + y, dep = SURF - wy; int s = strataAt(tmax(dep, 0)); u8 st = ST[s].stone, alt = ST[s].alt; float cf = smooth(14, 60, (float)dep); float thr = lerpf(1.2f, cheese[s], cf), tw = tun[s] * smooth(8, 40, (float)dep);
        // seals, halls and the crossing corridors just above each one
        int nb = -1; for (int i = 0; i < 8; i++) { int sy = sealTopY(i); if (wy >= sy - 4 && wy < sy + 40) { nb = i; break; } }
        int k = z >> 2, j = y >> 2; float fz = (z & 3) * 0.25f, fy = (y & 3) * 0.25f; float a[4][9];
        if (caves) for (int q = 0; q < 4; q++) for (int i = 0; i < 9; i++) a[q][i] = lerpf(lerpf(L[q][k][j][i], L[q][k][j + 1][i], fy), lerpf(L[q][k + 1][j][i], L[q][k + 1][j + 1][i], fy), fz);
        for (int x = 0; x < 32; x++) {
            u8 b; int wx = X + x, wz = Z + z;
            if (dep < 0 || (Y + 32 > SURF - 40 && wy >= SURF - 40)) {
                int h = hm[z][x];
                if (wy > h) { o[ci(x, y, z)] = (wy <= POND && h < POND) ? WATER : AIR; continue; }
                int d = h - wy; bool rock = h > SURF + 11 && noise2(wx / 9.0f, wz / 9.0f, g_seed + 61) > -0.1f; bool beach = h <= POND;
                b = beach && d < 3 ? SAND : d == 0 ? (rock ? STONE : GRASS) : d < 4 + (int)(hash3(wx, 3, wz, g_seed) % 3) ? (rock ? STONE : DIRT) : STONE;
                if (dep < 12 || d < 9) { o[ci(x, y, z)] = b; continue; }
            } else b = st;
            int i = x >> 2; float fx = (x & 3) * 0.25f; float n0 = lerpf(a[0][i], a[0][i + 1], fx), n1 = lerpf(a[1][i], a[1][i + 1], fx), n2 = lerpf(a[2][i], a[2][i + 1], fx), n3 = lerpf(a[3][i], a[3][i + 1], fx);
            if (nb >= 0) {
                int sy = sealTopY(nb); if (wy < sy) { o[ci(x, y, z)] = nb == 7 ? BOTTOM : SEAL; continue; }
                float dx = wx + 0.5f - 128.5f, dz = wz + 0.5f - 128.5f, r = sqrtf(dx * dx + dz * dz), R = arenaR(nb); int H = arenaHgt(nb), up = wy - sy;
                u8 wall = nb == 6 || nb == 5 ? RUIN : nb == 7 ? FLESH : BRICK; bool inA = r < R + 1.5f && up <= H + 1; bool hall = up <= 6 && (abs(wx - 128) <= 3 || abs(wz - 128) <= 3);
                if (inA) {
                    float dome = (float)H * sqrtf(tmax(0.0f, 1 - (r / R) * (r / R) * 0.75f)); bool open = up >= 1 && r < R && up < dome; if (hall && up >= 1 && up < 6) open = true;
                    float an = atan2f(dz, dx); int seg = (int)floorf((an + PI) / (2 * PI) * 12); float pc = (seg + 0.5f) / 12 * 2 * PI - PI; float pd = fabsf(r - R * 0.8f) + fabsf(sinf(an - pc)) * r;
                    if (open && nb != 7 && pd < 1.7f) { o[ci(x, y, z)] = up == 4 ? LAMP : wall; continue; }
                    if (open && nb == 7 && up == 1 && r > R * 0.72f && hashf(wx, 0, wz, g_seed) < 0.05f) { o[ci(x, y, z)] = MAGMA; continue; }
                    if (abs(wx - 128) <= 1 && abs(wz - 128) <= 1 && up == 1) { o[ci(x, y, z)] = (wx == 128 && wz == 128) ? ALTAR : wall; continue; }
                    o[ci(x, y, z)] = open ? AIR : wall; continue;
                }
                if (hall) { bool in = up >= 1 && up < 6 && abs(wx - 128) != 3 * (abs(wz - 128) > 3 ? 1 : 9) && abs(wz - 128) != 3 * (abs(wx - 128) > 3 ? 1 : 9); bool lampAt = up == 5 && ((wx + wz) % 24 == 16) && (wx == 128 || wz == 128); o[ci(x, y, z)] = lampAt ? LAMP : in ? AIR : wall; continue; }
            }
            bool open = n0 > thr || (fabsf(n1) < tw && fabsf(n2) < tw * 1.4f);
            if (open) { b = AIR; if (lake && y <= lake) b = y == 0 ? st : (u8)liquid; if (b == liquid && s == 2 && liquid == WATER && y == lake) b = ICE; }
            else {
                if (n3 > 0.42f) b = s == 0 && dep < 130 && n1 > 0 ? DIRT : alt;
                if (s < 7 && n3 < -0.62f && strataTop(s + 1) - dep < 40) b = ST[s + 1].stone;
                if (s == 1 && n0 > thr - 0.06f && n3 > 0) b = MYCEL; if (s == 7 && n0 > thr - 0.10f && n3 > -0.1f) b = FLESH; if (s == 5 && n0 > thr - 0.04f && n3 > 0.1f) b = MAGMA;
            }
            o[ci(x, y, z)] = b;
        }
    }
    int depC = SURF - Y - 16, sc = strataAt(tmax(depC, 0));
    auto rn = [&](int n) { return (int)(rnd32(rs) % (u32)n); };
    if (depC > 0) {
        // ore veins
        auto vein = [&](u8 ore, float cnt, int size) { int n = (int)cnt + (rnd01(rs) < cnt - (int)cnt ? 1 : 0); for (int v = 0; v < n; v++) { int x = 2 + rn(28), y = 2 + rn(28), z = 2 + rn(28); for (int q = 0; q < size; q++) { u8& c = o[ci(x, y, z)]; if (c >= STONE && c <= FLESH && c != RUINLAMP) c = ore; int a = rn(3), d = rn(2) * 2 - 1; if (a == 0) x = clampi(x + d, 0, 31); else if (a == 1) y = clampi(y + d, 0, 31); else z = clampi(z + d, 0, 31); } } };
        if (depC < SURF - 10) {
            vein(O_COAL, sc == 0 ? 7.0f : sc < 4 ? 5.0f : 4.0f, 14);
            for (int k = 0; k < 8; k++) { if (k == sc) vein((u8)(O_COPPER + k), 14.0f, 11); else if (k == sc - 1) vein((u8)(O_COPPER + k), 5.0f, 9); else if (k == sc - 2) vein((u8)(O_COPPER + k), 2.5f, 8); else if (k == sc + 1 && strataTop(sc + 1) - depC < 150) vein((u8)(O_COPPER + k), 0.8f, 6); }
        }
        // giant mushrooms, spikes, ribs
        if (sc == 1 && rnd01(rs) < 0.8f) for (int t = 0; t < 3; t++) { int x = 4 + rn(24), z = 4 + rn(24), y = 1 + rn(18); while (y < 20 && !(o[ci(x, y, z)] == AIR && o[ci(x, y - 1, z)] >= STONE && o[ci(x, y - 1, z)] <= MYCEL)) y++; if (y >= 20) continue; int h = 4 + rn(5), r = 2 + rn(2); if (o[ci(x, y + h, z)] != AIR) continue;
            for (int i = 0; i < h; i++) o[ci(x, y + i, z)] = MUSHSTEM; for (int k = -r; k <= r; k++) for (int i = -r; i <= r; i++) { int m = i * i + k * k; if (m <= r * r + 1) { int yy = y + h - (m > (r - 1) * (r - 1) + 1 ? 1 : 0); u8& c = o[ci(x + i, yy, z + k)]; if (c == AIR) c = MUSHCAP; } } }
        if ((sc == 2 || sc == 4 || sc == 3) && rnd01(rs) < 0.8f) for (int t = 0; t < 7; t++) { int x = 2 + rn(28), z = 2 + rn(28), y = 1 + rn(24); while (y < 26 && !(o[ci(x, y, z)] == AIR && o[ci(x, y - 1, z)] >= STONE)) y++; if (y >= 26) continue; int h = 2 + rn(5); u8 m = sc == 2 ? ICE : sc == 4 ? CRYSTAL : FOSSIL; int lx = rn(3) - 1, lz = rn(3) - 1; for (int i = 0; i < h && y + i < 32; i++) { int xx = clampi(x + lx * i / 2, 0, 31), zz = clampi(z + lz * i / 2, 0, 31); if (o[ci(xx, y + i, zz)] == AIR) o[ci(xx, y + i, zz)] = m; } }
        // small plants and glints on cave floors
        for (int z = 0; z < 32; z++) for (int y = 1; y < 32; y++) for (int x = 0; x < 32; x++) { int i = ci(x, y, z); if (o[i] != AIR) continue; u8 g = o[i - 32]; if (g < STONE || g > O_HEART) continue; if (Y + y < sealTopY(sc) + 2 && depC > 300) continue; float r = rnd01(rs);
            if (r > 0.045f) continue; if (sc <= 1) { if (r < (sc ? 0.035f : 0.008f)) o[i] = GLOWCAP; } else if (sc == 3) { if (r < 0.025f) o[i] = BONEPILE; } else if (sc == 4 || sc == 2) { if (r < (sc == 4 ? 0.03f : 0.006f)) o[i] = SHARD; } else if (sc >= 5 && r < 0.004f) o[i] = GLOWCAP;
            if (r > 0.0449f) o[i] = LIFE; }
        // hanging lights in the Works
        if (sc == 6) for (int t = 0; t < 3; t++) { int x = rn(32), z = rn(32), y = 4 + rn(27); if (o[ci(x, y, z)] == RUIN) o[ci(x, y, z)] = RUINLAMP; }
        // buried rooms with a chest
        if (depC > 60 && rnd01(rs) < (sc == 6 ? 0.16f : 0.075f) && strataTop(sc + 1) - depC > 70 && (sc == 0 || depC - strataTop(sc) > 40)) {
            int w = 4 + rn(3), d = 4 + rn(3), h = 5, x0 = 2 + rn(14), y0 = 3 + rn(18), z0 = 2 + rn(14); u8 wall = sc >= 5 ? RUIN : sc == 1 ? PLANK : BRICK;
            for (int z = 0; z <= d + 1; z++) for (int y = 0; y <= h; y++) for (int x = 0; x <= w + 1; x++) { bool e = x == 0 || z == 0 || y == 0 || y == h || x == w + 1 || z == d + 1; if (e && rn(9) == 0 && y > 0) continue; o[ci(x0 + x, y0 + y, z0 + z)] = e ? wall : AIR; }
            o[ci(x0 + 1 + rn(w), y0 + 1, z0 + 1 + rn(d))] = CHEST; o[ci(x0 + 1 + rn(w), y0 + h, z0 + 1 + rn(d))] = sc >= 5 ? RUINLAMP : LAMP;
            for (int y = 1; y <= 2; y++) { o[ci(x0 + w / 2, y0 + y, z0)] = AIR; o[ci(x0 + w / 2, y0 + y, z0 + d + 1)] = AIR; }
        }
        // springs: one block of water or lava in a cave wall, which runs once you get near. Its own dice, so older worlds keep everything else where it was.
        u32 r2 = hash3(cx, ly, cz, g_seed + 901) | 1; if (sc != 2 && depC > 60 && rnd01(r2) < 0.05f) for (int t = 0; t < 60; t++) { int x = 2 + rnd32(r2) % 28, y = 6 + rnd32(r2) % 24, z = 2 + rnd32(r2) % 28, i = ci(x, y, z); if (Y + y < sealTopY(sc) + 46) break; auto rock = [&](int k) { return o[k] >= STONE && o[k] <= O_HEART; }; if (!rock(i) || !rock(i + 32) || !rock(i - 32)) continue;
            static const int sd[4] = { 1, -1, 1024, -1024 }; int gaps = 0, g = 0; for (int k : sd) if (!rock(i + k)) { gaps++; g = i + k; } if (gaps != 1 || o[g] != AIR || o[g - 32] != AIR || o[g - 64] != AIR) continue; o[i] = sc == 5 || sc == 7 ? LAVA : WATER; break; }
    }
    if (Y + 32 > SURF - 40) {
        for (int z = -3; z < 35; z++) for (int x = -3; x < 35; x++) { int hgt, kind; int wx = X + x, wz = Z + z; if (!treeAt(wx, wz, hgt, kind)) continue; int g = landH(wx, wz); int r = kind == 2 ? 2 : 3;
            auto put = [&](int a, int b, int c, u8 v, bool over) { if (a < 0 || a > 31 || b < 0 || b > 31 || c < 0 || c > 31) return; u8& q = o[ci(a, b, c)]; if (q == AIR || over) q = v; };
            for (int j = -3; j <= 2; j++) for (int k = -r; k <= r; k++) for (int i = -r; i <= r; i++) { float e = kind == 1 ? (float)(r - (j + 3) * 0.55f) : sqrtf(tmax(0.0f, r * r - (j + 0.5f) * (j + 0.5f) * 1.1f)); if (i * i + k * k <= e * e + 0.6f && hashf(wx + i, g + j, wz + k, g_seed) > 0.10f) put(x + i, g + hgt + j - Y, z + k, LEAVES, false); }
            for (int j = 1; j <= hgt; j++) put(x, g + j - Y, z, LOG_, true); }
        for (int z = 0; z < 32; z++) for (int x = 0; x < 32; x++) { int wx = X + x, wz = Z + z, y = hm[z][x] + 1 - Y; if (y < 1 || y > 31) continue; if (o[ci(x, y, z)] == AIR && o[ci(x, y - 1, z)] == GRASS) { float r = hashf(wx, 9, wz, g_seed); if (r < 0.16f) o[ci(x, y, z)] = TALLGRASS; else if (r < 0.18f) o[ci(x, y, z)] = FLOWER; } }
        // someone already started the hole
        for (int wz = 125; wz <= 131; wz++) for (int wx = 125; wx <= 131; wx++) { int x = wx - X, z = wz - Z; if (x < 0 || z < 0 || x > 31 || z > 31) continue; bool in = wx > 125 && wx < 131 && wz > 125 && wz < 131; int base = landH(wx, wz);
            for (int wy = SURF - 4; wy <= base + 2; wy++) { int y = wy - Y; if (y < 0 || y > 31) continue; if (in) o[ci(x, y, z)] = (wx == 128 && wz == 126) ? LADDER : AIR; else if (wy == base) o[ci(x, y, z)] = GRAVEL; else if (wy > base) o[ci(x, y, z)] = AIR; } }
    }
}

static void packRle(const u8* b, std::vector<u8>& o) { o.clear(); for (int i = 0; i < CV;) { int n = 1; while (i + n < CV && n < 255 && b[i + n] == b[i]) n++; o.push_back((u8)n); o.push_back(b[i]); i += n; } }
static void unpackRle(const std::vector<u8>& p, u8* b) { int o = 0; for (size_t i = 0; i + 1 < p.size(); i += 2) for (int n = p[i]; n && o < CV; n--) b[o++] = isBlk(p[i + 1]) ? p[i + 1] : (u8)AIR; while (o < CV) b[o++] = 0; }

struct World {
    Chunk* grid[LAYERS * 64]; std::vector<u8> packed[LAYERS * 64]; u8 pending[LAYERS * 64]; i16 top[256 * 256]; double now = 0;
    std::vector<std::thread> th; std::mutex mx; std::condition_variable cv; std::deque<int> jobs; std::vector<std::pair<int, u8*>> done; std::atomic<bool> quit{ false };
    std::vector<int> dirty; std::vector<u8> isDirty; std::deque<iv3> liq; int loaded = 0;
    World() : isDirty(LAYERS * 64, 0) { memset(grid, 0, sizeof grid); memset(pending, 0, sizeof pending); memset(top, 0, sizeof top); }

    static int gi(int cx, int ly, int cz) { return ly * 64 + cz * 8 + cx; }
    void start() { int n = clampi((int)std::thread::hardware_concurrency() - 2, 1, 6); for (int i = 0; i < n; i++) th.emplace_back([this] { run(); }); }
    void stop() { quit = true; cv.notify_all(); for (auto& t : th) t.join(); th.clear(); }
    void run() { for (;;) { int j; { std::unique_lock<std::mutex> l(mx); cv.wait(l, [&] { return quit || !jobs.empty(); }); if (quit) return; j = jobs.front(); jobs.pop_front(); working++; } u8* b = new u8[CV]; genChunk(j & 7, j >> 6, j >> 3 & 7, b); { std::lock_guard<std::mutex> l(mx); done.push_back({ j, b }); } working--; } }
    // throw everything away and start over (new game / load)
    std::atomic<int> working{ 0 };
    void reset() { { std::lock_guard<std::mutex> l(mx); jobs.clear(); } while (working) Sleep(1); collect(false);
        for (int i = 0; i < LAYERS * 64; i++) { delete grid[i]; grid[i] = 0; packed[i].clear(); packed[i].shrink_to_fit(); pending[i] = 0; isDirty[i] = 0; } dirty.clear(); liq.clear(); later.clear(); washed.clear(); plr = -1; loaded = 0; epoch++; }
    int epoch = 0;
    void mark(int i) { if (!isDirty[i]) { isDirty[i] = 1; dirty.push_back(i); } }
    Chunk* put(int i, const u8* b) { Chunk* c = new Chunk; memcpy(c->b, b, CV); c->cx = i & 7; c->cz = i >> 3 & 7; c->ly = i >> 6; c->modified = c->modelsOk = false; c->used = now; grid[i] = c; loaded++; mark(i); fresh = true; wakeChunk(c); return c; }
    void collect(bool keep) { std::vector<std::pair<int, u8*>> d; { std::lock_guard<std::mutex> l(mx); d.swap(done); } for (auto& p : d) { if (keep && !grid[p.first] && packed[p.first].empty()) put(p.first, p.second); pending[p.first] = 0; delete[] p.second; } }
    Chunk* ensure(int i) { Chunk* c = grid[i]; if (!c) { u8 b[CV]; if (!packed[i].empty()) { unpackRle(packed[i], b); c = put(i, b); c->modified = true; } else { genChunk(i & 7, i >> 6, i >> 3 & 7, b); c = put(i, b); } } c->used = now; return c; }
    u8 get(int x, int y, int z) { if ((unsigned)x > 255 || (unsigned)z > 255 || y < 0) return BOTTOM; if (y >= WTOP) return AIR; return ensure(gi(x >> 5, y >> 5, z >> 5))->b[ci(x & 31, y & 31, z & 31)]; }
    u8 get(iv3 p) { return get(p.x, p.y, p.z); }
    int fl(int x, int y, int z) { return BD[get(x, y, z)].fl; }
    bool solid(int x, int y, int z) { return (fl(x, y, z) & F_SOLID) != 0; }
    // The same for a point, which may be in the open half of a slab's block.
    bool solidAt(vec3 p) { int y = ifloor(p.y); u8 b = get(ifloor(p.x), y, ifloor(p.z)); return (BD[b].fl & F_SOLID) && (!isHalf(b) || (p.y - y >= loOf(b) && p.y - y <= hiOf(b))); }
    void wake(int x, int y, int z) { static const int d[7][3] = { {0,0,0},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0},{0,0,1},{0,0,-1} }; for (auto& k : d) { int X = x + k[0], Y = y + k[1], Z = z + k[2]; if ((unsigned)X > 255 || (unsigned)Z > 255 || Y < 0 || Y >= WTOP) continue; Chunk* c = grid[gi(X >> 5, Y >> 5, Z >> 5)]; if (c && (BD[c->b[ci(X & 31, Y & 31, Z & 31)]].fl & F_LIQ) && liq.size() < 20000) { iv3 p = { X, Y, Z }; liq.push_back(p); } } }
    void set(int x, int y, int z, u8 b) {
        if ((unsigned)x > 255 || (unsigned)z > 255 || y < 0 || y >= WTOP) return; int i = gi(x >> 5, y >> 5, z >> 5); Chunk* c = ensure(i); u8& r = c->b[ci(x & 31, y & 31, z & 31)]; if (r == b) return; r = b; c->modified = true; c->modelsOk = false; mark(i);
        i16& t = top[z * 256 + x]; bool op = (BD[b].fl & F_OPAQUE) != 0; int ot = t;
        if (op && y > t) t = (i16)y; else if (!op && y == t) { int q = y - 1; while (q > 0 && !(fl(x, q, z) & F_OPAQUE)) q--; t = (i16)q; }
        if (t != ot) { int a = tmin((int)t, ot) >> 5, e = tmax((int)t, ot) >> 5; for (int l = a; l <= e; l++) { int k = gi(x >> 5, l, z >> 5); if (grid[k]) mark(k); } }
        wake(x, y, z);
    }
    void set(iv3 p, u8 b) { set(p.x, p.y, p.z, b); }
    void computeTop() { for (int z = 0; z < 256; z++) for (int x = 0; x < 256; x++) { int y = SURF + 47; while (y > 0 && !(fl(x, y, z) & F_OPAQUE)) y--; top[z * 256 + x] = (i16)y; } }

    // Water and lava. A source stays where it is and feeds what runs from it: straight down any drop, else sideways, a step shallower each
    // block (7 blocks for water, 3 for lava), toward the nearest drop if one is close. Cut off from its source, it dries up. Two water
    // sources side by side fill the gap between them, so lakes don't drain. Where water meets lava, the lava sets to basalt.
    std::vector<iv3> later; std::vector<std::pair<iv3, u8>> washed; int plr = -1; u32 flowTick = 0; bool fresh = false;   // later: too far from the player to run now. washed: plants swept away, for the game to drop
    static bool runsInto(u8 g) { return g == AIR || ((BD[g].fl & F_CROSS) && !(BD[g].fl & F_SOLID) && g != SAPLING && g != CAMPFIRE); }
    bool has(int x, int y, int z) const { return (unsigned)x > 255 || (unsigned)z > 255 || y < 0 || y >= WTOP || grid[gi(x >> 5, y >> 5, z >> 5)]; }
    // Does this liquid run sideways here? Not while it still has somewhere to fall.
    bool spreads(int x, int y, int z, u8 b, u8 kind) { u8 u = get(x, y - 1, z); return liqOf(u) == kind ? b == kind && u == kind : !runsInto(u); }
    // Steps to the nearest drop, going out through (x, y, z). 99 when there is none within reach.
    int dropDist(int x, int y, int z, int fx, int fz, u8 kind, int reach) {
        static const int d[4][2] = { {1,0},{-1,0},{0,1},{0,-1} }; bool seen[11][11] = {}; int qx[121], qz[121], qd[121], a = 0, n = 0; auto push = [&](int X, int Z, int D) { int i = X - fx + 5, k = Z - fz + 5; if (i < 0 || k < 0 || i > 10 || k > 10 || seen[k][i] || !has(X, y, Z) || !has(X, y - 1, Z)) return; seen[k][i] = true; u8 g = get(X, y, Z); if (!runsInto(g) && (liqOf(g) != kind || g == kind)) return; qx[n] = X; qz[n] = Z; qd[n++] = D; }; seen[5][5] = true; push(x, z, 1);
        while (a < n) { int X = qx[a], Z = qz[a], D = qd[a++]; u8 u = get(X, y - 1, Z); if (runsInto(u) || liqOf(u) == kind) return D; if (D < reach) for (auto& e : d) push(X + e[0], Z + e[1], D + 1); } return 99;
    }
    void pour(int x, int y, int z, int b) { u8 g = get(x, y, z); if (g != AIR && washed.size() < 200) washed.push_back({ { x, y, z }, g }); set(x, y, z, (u8)b); }
    void flow(int budget) {
        static const int d[6][3] = { {1,0,0},{-1,0,0},{0,0,1},{0,0,-1},{0,-1,0},{0,1,0} }; flowTick++; int n = tmin(budget, (int)liq.size());
        for (int q = 0; q < n; q++) { iv3 p = liq.front(); liq.pop_front(); bool here = plr < 0 || abs((p.y >> 5) - plr) <= 3; if (here && plr >= 0) for (auto& k : d) here = here && has(p.x + k[0], p.y + k[1], p.z + k[2]); if (!here) { if (later.size() < 20000) later.push_back(p); continue; }
            u8 b = get(p), kind = liqOf(b); if (!kind) continue; if (kind == LAVA && (flowTick & 3)) { liq.push_back(p); continue; }
            bool fused = false; for (auto& k : d) { u8 o = liqOf(get(p.x + k[0], p.y + k[1], p.z + k[2])); if (!o || o == kind) continue; if (kind == LAVA) set(p, BASALT); else set(p.x + k[0], p.y + k[1], p.z + k[2], BASALT); fused = true; break; } if (fused) continue;
            const int base = (kind == WATER ? WF1 : LF1) - 1, fall = kind == WATER ? WFALL : LFALL; u8 under = get(p.x, p.y - 1, p.z);
            if (b != kind) { int want = AIR; if (liqOf(get(p.x, p.y + 1, p.z)) == kind) want = fall; else { int m = 0, src = 0; for (int k = 0; k < 4; k++) { int X = p.x + d[k][0], Z = p.z + d[k][2]; u8 o = get(X, p.y, Z); if (liqOf(o) != kind) continue; if (o == kind) src++; if (spreads(X, p.y, Z, o, kind)) m = tmax(m, liqLvl(o)); } if (kind == WATER && src >= 2 && (under == WATER || (!runsInto(under) && !liqOf(under)))) want = WATER; else if (m > 1) want = base + m - 1; }
                if (want != b) { set(p, (u8)want); continue; } }
            if (runsInto(under)) { pour(p.x, p.y - 1, p.z, fall); continue; } int lv = liqLvl(b) - 1; if (lv < 1 || !spreads(p.x, p.y, p.z, b, kind)) continue;
            int far_[4], best = 100; bool open[4]; for (int k = 0; k < 4; k++) { int X = p.x + d[k][0], Z = p.z + d[k][2]; u8 o = get(X, p.y, Z); open[k] = runsInto(o); far_[k] = open[k] || (liqOf(o) == kind && liqLvl(o) < liqLvl(b)) ? dropDist(X, p.y, Z, p.x, p.z, kind, kind == WATER ? 4 : 2) : 100; best = tmin(best, far_[k]); }
            if (best < 100) for (int k = 0; k < 4; k++) if (open[k] && far_[k] == best) pour(p.x + d[k][0], p.y, p.z + d[k][2], base + lv); }
    }
    // The liquid at a point (WATER, LAVA or 0), knowing that running liquid does not reach the top of its block.
    u8 wet(vec3 p) { int y = ifloor(p.y); u8 b = get(ifloor(p.x), y, ifloor(p.z)); u8 k = liqOf(b); return k && p.y - y < liqH(b) ? k : (u8)0; }
    // Which way a liquid carries things: along the slope, or straight down in a fall.
    vec3 current(iv3 p) { static const int d[4][2] = { {1,0},{-1,0},{0,1},{0,-1} }; u8 b = get(p), kind = liqOf(b); vec3 s = V(0, 0, 0); if (!kind) return s; if (b == WFALL || b == LFALL) { if (!spreads(p.x, p.y, p.z, b, kind)) return V(0, -1, 0); } for (auto& e : d) { u8 o = get(p.x + e[0], p.y, p.z + e[1]); int k = liqOf(o) == kind ? liqLvl(b) - liqLvl(o) : runsInto(o) && b != kind ? 1 : 0; s += V((float)e[0], 0, (float)e[1]) * (float)k; } return len(s) > 0.01f ? norm(s) : s; }
    // A chunk that has just arrived: set anything in it running that has somewhere to go (springs, or a flow that was cut short).
    void wakeChunk(const Chunk* c) {
        for (int i = 0; i < CV; i++) { u8 b = c->b[i]; if (!(BD[b].fl & F_LIQ) || liq.size() >= 20000) continue; int x = i & 31, y = i >> 5 & 31, z = i >> 10; bool go = b != WATER && b != LAVA; if (!go) go = (y > 0 && runsInto(c->b[i - 32])) || (x > 0 && runsInto(c->b[i - 1])) || (x < 31 && runsInto(c->b[i + 1])) || (z > 0 && runsInto(c->b[i - 1024])) || (z < 31 && runsInto(c->b[i + 1024])); if (go) { iv3 p = { c->cx * 32 + x, c->ly * 32 + y, c->cz * 32 + z }; liq.push_back(p); } }
    }
    void stream(int pl) {
        collect(true); if (pl != plr || fresh) { plr = pl; fresh = false; for (auto& p : later) if (liq.size() < 20000) liq.push_back(p); later.clear(); } std::vector<int> want; for (int dl = 0; dl <= 4; dl++) for (int sg = 0; sg < 2; sg++) { int l = sg ? pl + dl : pl - dl; if ((sg && !dl) || l < 0 || l >= LAYERS || dl > 4 || (sg && dl > 3)) continue; for (int i = 0; i < 64; i++) { int k = l * 64 + i; if (!grid[k] && !pending[k]) want.push_back(k); } }
        int unp = 0; { std::lock_guard<std::mutex> l(mx);
            for (size_t i = 0; i < jobs.size();) { if (abs((jobs[i] >> 6) - pl) > 5) { pending[jobs[i]] = 0; jobs.erase(jobs.begin() + i); } else i++; }
            for (int k : want) { if (!packed[k].empty()) continue; if (jobs.size() > 160) break; jobs.push_back(k); pending[k] = 1; } }
        cv.notify_all(); for (int k : want) if (!packed[k].empty() && unp++ < 12) ensure(k);
        static int sweep = 0; for (int n = 0; n < 600; n++) { sweep = (sweep + 1) % (LAYERS * 64); Chunk* c = grid[sweep]; if (c && abs(c->ly - pl) > 6 && now - c->used > 12) { if (c->modified) packRle(c->b, packed[sweep]); delete c; grid[sweep] = 0; loaded--; } }
    }
    const std::vector<u16>& models(Chunk* c) { if (!c->modelsOk) { c->models.clear(); for (int i = 0; i < CV; i++) if (BD[c->b[i]].fl & F_MODEL) c->models.push_back((u16)i); c->modelsOk = true; } return c->models; }

    // Straight-line block picking.
    bool ray(vec3 o, vec3 d, float maxT, iv3& hit, iv3& prev, float& t, bool soft) {
        iv3 c = ::fl(o); prev = c; t = 0; float inv[3] = { 1 / (fabsf(d.x) < 1e-6f ? 1e-6f : d.x), 1 / (fabsf(d.y) < 1e-6f ? 1e-6f : d.y), 1 / (fabsf(d.z) < 1e-6f ? 1e-6f : d.z) };
        for (int i = 0; i < 400 && t <= maxT; i++) { u8 b = get(c); int f = BD[b].fl; bool half = isHalf(b); if ((!half && (f & F_SOLID)) || (soft && i && (f & (F_MODEL | F_CROSS)))) { hit = c; return true; }   // i: a ladder or plant your head is inside doesn't block your reach

            float tx = (c.x + (inv[0] > 0) - o.x) * inv[0], ty = (c.y + (inv[1] > 0) - o.y) * inv[1], tz = (c.z + (inv[2] > 0) - o.z) * inv[2];
            if (half) { // a slab: met from the side, or on its flat face in the middle of the block, which counts as coming from the block above or below
                float lo = c.y + loOf(b), hi = c.y + hiOf(b), y = o.y + d.y * t; if (y > lo - 0.002f && y < hi + 0.002f) { hit = c; return true; }
                float tf = y > hi ? (d.y < 0 ? (hi - o.y) * inv[1] : 1e9f) : d.y > 0 ? (lo - o.y) * inv[1] : 1e9f; if (tf <= tx && tf <= tz && tf <= maxT) { hit = c; prev = c; prev.y += y > hi ? 1 : -1; t = tf; return true; } }
            prev = c;
            if (tx < ty && tx < tz) { t = tx; c.x += inv[0] > 0 ? 1 : -1; } else if (ty < tz) { t = ty; c.y += inv[1] > 0 ? 1 : -1; } else { t = tz; c.z += inv[2] > 0 ? 1 : -1; } }
        return false;
    }
};

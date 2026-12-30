// piece.h - the thing being made: its grid, the work done to it, what happens to it in the air and in the kiln, and its files.
#pragma once
#include "gpu.h"
#include <functional>

struct v3 { float x, y, z; };
static v3 operator+(v3 a, v3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
static v3 operator-(v3 a, v3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
static v3 operator*(v3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
static v3 operator-(v3 a) { return { -a.x, -a.y, -a.z }; }
static float dot(v3 a, v3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static v3 cross(v3 a, v3 b) { return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x }; }
static float len(v3 a) { return sqrtf(dot(a, a)); }
static v3 norm(v3 a, v3 other = { 0, 1, 0 }) { float l = len(a); return l > 1e-6f ? a * (1 / l) : other; }
static v3 turn(v3 v, v3 k, float a) { return v * cosf(a) + cross(k, v) * sinf(a) + k * (dot(k, v) * (1 - cosf(a))); }
static const float RAD = 3.14159265f / 180;

enum { K_ADD = 1, K_CUT, K_WARP, K_SMOOTH, K_FLAT, K_ABRADE, K_COAT, K_MELT, K_REINIT, K_DRY, K_FIRE, K_SLUMP, K_GFLOW, K_ERODE, K_DETACH, K_CRACK, K_RINSE, K_HEIGHT };
enum { F_SPIN = 1, F_GROW = 2, F_CUT = 4, F_ALL = 32 };
enum { S_BALL, S_BOX, S_CYL, S_CONE, S_WEDGE, S_WHEEL, S_FRUSTUM, S_PLANE, S_SLAB, S_LIMB, S_BOULDER, S_WALL, S_RING };
enum { M_TERRA, M_STONEW, M_PORC, M_BLACK, M_PLASTI, M_WAX, M_CARRARA, M_NERO, M_ALAB, M_SOAP, M_LIME, M_SANDST, M_GRANITE, M_MASON, M_MORTAR, M_PLASTER, M_ICE, M_SNOW, M_SAND, M_BRICK, NMAT };
// density in grams for a cubic centimeter; group for the New page
struct MatDef { const char* name; float dens; int group; float wet; const char* about; };
static const MatDef MAT[NMAT] = {
    { "Terracotta", 1.95f, 0, .55f, "Red earthenware. Soft and forgiving, fires orange at 1000 degrees, brown and dense above 1150." }, { "Stoneware", 2.0f, 0, .5f, "Clay with grog in it: gritty, strong, dries without cracking. Fires buff, or gray and speckled in reduction." },
    { "Porcelain", 1.9f, 0, .55f, "White and smooth as butter. Cracks easily while drying. Lets light through when fired above 1200." }, { "Black clay", 2.0f, 0, .5f, "Dark brown when raw, black when fired." }, { "Plasticine", 1.6f, 0, 0, "Oil clay. Never dries and cannot be fired." }, { "Beeswax", .96f, 0, 0, "Carves with a warm knife, melts under the heat gun." },
    { "Carrara marble", 2.7f, 1, 0, "White with gray veins. Light goes a few millimeters in before it comes back." }, { "Nero Marquina", 2.7f, 1, 0, "Black marble with white veins. Gray when rough, black once it is polished." }, { "Alabaster", 2.3f, 1, 0, "Soft, and so translucent that thin parts glow." }, { "Soapstone", 2.75f, 1, 0, "The softest stone here. A knife is enough. Dark green once polished." },
    { "Limestone", 2.4f, 1, 0, "Cream, with fossils. Even and kind to chisels." }, { "Sandstone", 2.2f, 1, 0, "Layers of old sand. Soft layers wear away first." }, { "Granite", 2.7f, 1, 0, "The hardest. Only points, bush hammers and power tools get anywhere." }, { "Brickwork", 1.9f, 2, 0, "A wall of fired bricks. The mortar is softer than the brick." }, { "Mortar", 1.8f, 2, 0, "Set mortar." }, { "Plaster", 1.2f, 2, 0, "Set plaster of Paris. Scrapes and sands very cleanly." },
    { "Clear ice", .917f, 3, 0, "Bends light like water. The smoother the surface, the clearer you see in." }, { "Packed snow", .5f, 3, 0, "Crumbly and bright." }, { "Sand", 1.7f, 3, .45f, "Damp sand stands upright. Let it dry and it slides down to 33 degrees." }, { "Solid brick", 1.9f, 2, 0, "One large fired brick." } };
static bool isClay(int m) { return m <= M_BLACK; }
static float hardness(int m, float wet, float heat) { // as in common.glsl
    if (isClay(m)) return heat > 1080 ? .86f : heat > 550 ? .62f : wet > .6f ? lerpf(.12f, .04f, (wet - .6f) / .4f) : wet > .3f ? lerpf(.3f, .12f, (wet - .3f) / .3f) : lerpf(.42f, .3f, wet / .3f); static const float H[20] = { .1f, .1f, .1f, .1f, .1f, .22f, .7f, .72f, .5f, .38f, .58f, .55f, .95f, .66f, .5f, .4f, .46f, .16f, .05f, .66f }; if (m == M_SAND) return wet > .1f ? .08f : .02f; return H[m];
}
struct Hit { v3 p; float t; v3 n; u32 b; bool on() const { return t > 0; } int mat() const { return b & 31; } float wet() const { return (b >> 8 & 255) / 255.0f; } float heat() const { return (b >> 16 & 255) / 255.0f * 1400; } float finish() const { return (b >> 24) / 255.0f; } };

// Windows' own packer, opened at runtime. Without it (Windows 7) files are written as they are.
struct Packer {
    typedef BOOL(WINAPI* Mk)(DWORD, void*, void**); typedef BOOL(WINAPI* Go)(void*, const void*, SIZE_T, void*, SIZE_T, SIZE_T*); typedef BOOL(WINAPI* Cl)(void*); Mk mkC = 0, mkD = 0; Go goC = 0, goD = 0; void *c = 0, *d = 0;
    Packer() { HMODULE m = LoadLibraryA("cabinet.dll"); if (!m) return; mkC = (Mk)(void*)GetProcAddress(m, "CreateCompressor"); mkD = (Mk)(void*)GetProcAddress(m, "CreateDecompressor"); goC = (Go)(void*)GetProcAddress(m, "Compress"); goD = (Go)(void*)GetProcAddress(m, "Decompress"); if (mkC && goC) mkC(4, 0, &c); if (mkD && goD) mkD(4, 0, &d); }
    bool put(FILE* f, const std::vector<u8>& v) { std::vector<u8> o(v.size() + 65536); SIZE_T n = 0; const bool ok = c && goC(c, v.data(), v.size(), o.data(), o.size(), &n) && n < v.size(); u64 h[2] = { v.size(), ok ? n : 0 }; fwrite(h, 8, 2, f); const size_t k = ok ? n : v.size(); return fwrite(ok ? o.data() : v.data(), 1, k, f) == k; }
    bool get(FILE* f, std::vector<u8>& v, u64 most) { u64 h[2]; if (fread(h, 8, 2, f) != 2 || h[0] > most || h[1] > h[0]) return false; v.resize((size_t)h[0]); if (!h[1]) return fread(v.data(), 1, v.size(), f) == v.size(); std::vector<u8> z((size_t)h[1]); if (fread(z.data(), 1, z.size(), f) != z.size() || !d) return false; SIZE_T n = 0; return goD(d, z.data(), z.size(), v.data(), v.size(), &n) && n == v.size(); }
};

struct Piece {
    Gpu& g; Glob G = {}; int BX = 0, BY = 0, BZ = 0; float vs = .25f, vs0 = .25f; int mainMat = M_TERRA; u32 seed = 1; int edits = 0; bool modified = false, pickOld = true; double cells = 0, wetness = 0, maxHeat = 0; u32 freeSlots = 0; int overflow = 0; bool weighing = false, glazed = false; double hours = 0;
    Piece(Gpu& g_) : g(g_) {}
    // ---- the grid ---------------------------------------------------------------------------------------------------
    void setOrigin() { G.org[0] = -BX * 4 * vs; G.org[1] = 0; G.org[2] = -BZ * 4 * vs; G.org[3] = vs; G.dim[0] = BX; G.dim[1] = BY; G.dim[2] = BZ; G.dim[3] = (int)g.slots; }
    void upload() { g.wait(); memcpy(g.ubo.p, &G, sizeof G); }
    // An empty grid around a piece of that size, with cells that small
    static int bricks(float mm, float cell) { return (int)ceilf(mm / cell / 32) * 4; }
    void clear(v3 size, float cell) { BX = bricks(size.x, cell); BY = bricks(size.y, cell); BZ = bricks(size.z, cell); vs = vs0 = cell; setOrigin(); g.setGrid(BX, BY, BZ); upload(); G.kiln[0] = G.kiln[1] = 0; hours = 0; maxHeat = 0; glazed = false; freeSlots = g.slots; wipe(); changed(); modified = false; }
    void wipe() { g.begin(); Push p = {}; p.mode = 3; const double n = tmax((double)BX * BY * BZ, (double)g.slots); g.run(g.pMip, p, 64, 64, (int)ceil(n / (256.0 * 256 * 4))); g.wait(); }
    void changed() { edits++; pickOld = true; modified = true; }

    // ---- work -------------------------------------------------------------------------------------------------------
    static void put(float* a, v3 v, float w) { a[0] = v.x; a[1] = v.y; a[2] = v.z; a[3] = w; }
    Op make(int kind, int shape, v3 pos, v3 nrm = { 0, 1, 0 }, v3 axis = { 0, 1, 0 }, v3 side = { 1, 0, 0 }) { Op o = {}; o.id[0] = kind; o.id[1] = shape; o.id[3] = (int)(seed = seed * 1664525u + 1013904223u) >> 8 & 0xffff; put(o.pos, pos, 0); put(o.nrm, nrm, 0); put(o.axis, norm(axis), 1); side = norm(side - axis * dot(side, axis), fabsf(axis.x) < .9f ? norm(cross(axis, { 1, 0, 0 })) : norm(cross(axis, { 0, 0, 1 }))); put(o.side, side, .2f); put(o.dir, { 0, 0, 0 }, 1); o.fl[1] = -1; o.p0[1] = 1; o.p1[0] = 1; o.p1[2] = 0; o.p1[3] = 0; return o; }
    // measure: what it pushes aside is weighed first, so that just as much can come up around it
    void apply(Op& o, bool measure = false) {
        measure = measure || o.id[0] == K_SLUMP || (o.p0[0] > 0 && (o.id[0] == K_CUT || o.id[0] == K_SMOOTH || o.id[0] == K_FLAT)); const float reach = o.axis[3] + o.pos[3] + vs * 10 + (o.fl[0] & F_GROW ? o.dim[0] * 1.5f : 0); v3 c = { o.pos[0], o.pos[1], o.pos[2] }; v3 lo = c - v3{ reach, reach, reach }, hi = c + v3{ reach, reach, reach };
        if ((o.id[0] == K_CUT || o.id[0] == K_ADD) && o.id[1] == S_LIMB && !(o.fl[0] & (F_SPIN | F_GROW)) && o.pos[3] == 0 && o.nrm[3] == 0) { /* long and thin: only look along it */ const float r = tmax(o.dim[0], o.dim[1]) + o.p1[3] + o.p0[3] * 2 + o.p0[2] + vs * 12; const v3 e = c + v3{ o.axis[0], o.axis[1], o.axis[2] } * (o.dim[2] * 2); lo = v3{ tmin(c.x, e.x) - r, tmin(c.y, e.y) - r, tmin(c.z, e.z) - r }; hi = v3{ tmax(c.x, e.x) + r, tmax(c.y, e.y) + r, tmax(c.z, e.z) + r }; }
        if (o.fl[0] & F_SPIN) { const float r = sqrtf(c.x * c.x + c.z * c.z) + reach; lo.x = lo.z = -r; hi.x = hi.z = r; } const int D[3] = { BX, BY, BZ }; const float a[3] = { lo.x, lo.y, lo.z }, b[3] = { hi.x, hi.y, hi.z }; int B0[3], B1[3];
        for (int i = 0; i < 3; i++) { B0[i] = o.fl[0] & F_ALL ? 0 : clampv((int)floorf((a[i] - G.org[i]) / vs / 8), 0, D[i]); B1[i] = o.fl[0] & F_ALL ? D[i] - 1 : clampv((int)floorf((b[i] - G.org[i]) / vs / 8), -1, D[i] - 1); o.b0[i] = B0[i]; o.b1[i] = B1[i]; if (B1[i] < B0[i]) return; }
        if (g.open && g.nops >= Gpu::MAXOPS) g.submit(); g.begin(); const int at = g.nops++; memcpy(g.opB.p + sizeof(Op) * at, &o, sizeof(Op)); Push p = {}; p.op = at; const bool whole = o.id[0] == K_WARP; const int T = whole ? 256 : (double)(B1[0] - B0[0] + 1) * (B1[1] - B0[1] + 1) * (B1[2] - B0[2] + 1) > 1e6 ? 32 : tile(); if (o.id[0] == K_COAT && o.fl[2] == 1) glazed = true; bool first = true; const int n = ((B1[0] - B0[0]) / T + 1) * ((B1[1] - B0[1]) / T + 1) * ((B1[2] - B0[2]) / T + 1);
        for (int round = measure && n > 1 ? 0 : 1; round < 2; round++) for (int z = B0[2]; z <= B1[2]; z += T) for (int y = B0[1]; y <= B1[1]; y += T) for (int x = B0[0]; x <= B1[0]; x += T) {
            const int x1 = tmin(x + T - 1, B1[0]), y1 = tmin(y + T - 1, B1[1]), z1 = tmin(z + T - 1, B1[2]); find(p, x, y, z, x1, y1, z1, 0, first); first = false; if (measure && (round == 0 || n == 1)) { p.mode = 1; g.runList(g.pEdit, p, false); } if (round == 0) continue; p.mode = 0; g.runList(g.pEdit, p, false); g.runList(g.pCommit, p, false); mips(x, y, z, x1, y1, z1); }
        changed();
    }
    // Large pieces are worked in smaller parts, so that the list of bricks can never run over
    int tile() const { return g.slots - tmin(g.slots, freeSlots) > 20000 ? 32 : 64; }
    void find(Push& p, int x, int y, int z, int x1, int y1, int z1, int mode, bool reset) { p.mode = 8; p.x0 = reset; g.run(g.pPrep, p, 1); p.mode = mode; p.x0 = x; p.y0 = y; p.z0 = z; p.x1 = x1; p.y1 = y1; p.z1 = z1; g.run(g.pPrep, p, (x1 - x) / 4 + 1, (y1 - y) / 4 + 1, (z1 - z) / 4 + 1); p.mode = 9; g.run(g.pPrep, p, 1); if (mode == 0) g.runList(g.pFill, p, true); }
    void mips(int x, int y, int z, int x1, int y1, int z1) { Push m = {}; for (int l = 0; l < 2; l++) { const int s = l ? 16 : 4; m.mode = l; m.x0 = x / s; m.y0 = y / s; m.z0 = z / s; g.run(g.pMip, m, (x1 / s - m.x0) / 4 + 1, (y1 / s - m.y0) / 4 + 1, (z1 / s - m.z0) / 4 + 1); } }
    // After work that stretches the distances, they are put right again around that place
    void tidy(v3 c, float reach, bool spin = false, int times = 1) { for (int i = 0; i < times; i++) { Op o = make(K_REINIT, S_BALL, c); o.axis[3] = reach; o.fl[0] = spin ? F_SPIN : 0; apply(o); } }

    // Weighs the piece. The answer comes with a later frame, unless now is set.
    void weigh(bool now = false) { g.begin(); bool first = true; Push p = {}; const int T = tile(); for (int z = 0; z < BZ; z += T) for (int y = 0; y < BY; y += T) for (int x = 0; x < BX; x += T) { find(p, x, y, z, tmin(x + T, BX) - 1, tmin(y + T, BY) - 1, tmin(z + T, BZ) - 1, 2, first); first = false; p.mode = 3; g.runList(g.pEdit, p, false); } VkBufferCopy c = { 0, 0, sizeof(Stats) }; vkCmdCopyBuffer(g.cb, g.listB.b, g.back.b, 1, &c); c = { 0, sizeof(Stats), 16 }; vkCmdCopyBuffer(g.cb, g.freeB.b, g.back.b, 1, &c); weighing = true; if (now) { g.wait(); weighed(); } }
    void weighed() { if (!weighing) return; weighing = false; const Stats& s = *(const Stats*)g.back.p; const int* f = (const int*)(g.back.p + sizeof(Stats)); cells = (double)s.vol + 512.0 * s.solid; wetness = cells > 0 ? ((double)s.wet + 512.0 * s.solidWet) / cells / 255 : 0; freeSlots = (u32)tmax(0, f[0]); overflow |= f[1]; if (f[1]) { const int z = 0; g.copyIn(g.freeB, 4, &z, 4); } }
    double cm3() const { return cells * vs * vs * vs / 1000; }
    double grams() const { return cm3() * MAT[mainMat].dens; }

    // Looks for parts that no longer hang together with what stands on the table, and drops them. Gives back how much fell, in cm3.
    double fallOff() {
        g.begin(); Push p = {}; p.mode = 2; g.run(g.pMip, p, BX / 4, BY / 4, BZ / 4); const size_t n = (size_t)BX * BY * BZ; std::vector<u8> occ(n), seen(n, 0); g.copyOut(g.maskB, 0, occ.data(), n); std::vector<u32> todo; todo.reserve(1 << 18);
        auto grow = [](u32 v, u32 o) { for (;;) { u32 w = (v | (v & 0x55) << 1 | (v & 0xaa) >> 1 | (v & 0x33) << 2 | (v & 0xcc) >> 2 | (v & 0x0f) << 4 | (v & 0xf0) >> 4) & o; if (w == v) return v; v = w; } };
        auto reach = [&](size_t i, u32 bits) { bits &= occ[i]; if (!(bits & ~seen[i])) return; seen[i] = (u8)grow(seen[i] | bits, occ[i]); todo.push_back((u32)i); }; for (int z = 0; z < BZ; z++) for (int x = 0; x < BX; x++) reach(x + (size_t)BX * BY * z, 0x33);
        while (!todo.empty()) { const u32 i = todo.back(); todo.pop_back(); const u32 v = seen[i]; const int x = i % BX, y = i / BX % BY, z = i / (BX * BY); if (x + 1 < BX) reach(i + 1, (v & 0xaa) >> 1); if (x) reach(i - 1, (v & 0x55) << 1); if (y + 1 < BY) reach(i + BX, (v & 0xcc) >> 2); if (y) reach(i - BX, (v & 0x33) << 2); if (z + 1 < BZ) reach(i + (size_t)BX * BY, (v & 0xf0) >> 4); if (z) reach(i - (size_t)BX * BY, (v & 0x0f) << 4); }
        size_t lost = 0; for (size_t i = 0; i < n; i++) { occ[i] &= ~seen[i]; for (u32 b = occ[i]; b; b &= b - 1) lost++; } if (!lost) return 0; g.copyIn(g.maskB, 0, occ.data(), n); Op o = make(K_DETACH, S_BALL, { 0, 0, 0 }); o.fl[0] = F_ALL; apply(o); return lost * 64.0 * vs * vs * vs / 1000;
    }
    // Where rays meet the piece. Waits for the answer.
    std::vector<Hit> cast(const std::vector<std::pair<v3, v3>>& rays) { g.wait(); float* f = (float*)g.spot.p; const size_t n = tmin(rays.size(), (size_t)400000); for (size_t i = 0; i < n; i++) { put(f + i * 8, rays[i].first, 0); put(f + i * 8 + 4, rays[i].second, 0); } g.begin(); Push p = {}; p.mode = 1; p.x0 = (int)n; p.y0 = 1; g.run(g.pPick, p, (int)(n + 7) / 8); g.wait(); pickOld = true; std::vector<Hit> h(n); memcpy(h.data(), f, n * 32); return h; }
    Hit cast(v3 o, v3 d) { return cast({ { o, d } })[0]; }

    // ---- air, fire and weather ----------------------------------------------------------------------------------------
    Op all(int kind) { Op o = make(kind, S_BALL, { 0, 0, 0 }); o.fl[0] = F_ALL; o.axis[3] = 1e4f; return o; }
    void shrink() { if (!isClay(mainMat)) return; const float dryness = clampv(1 - (float)wetness / .5f, 0.0f, 1.0f), s = 1 - .055f * dryness - .06f * clampv(((float)maxHeat - 900) / 380, 0.0f, 1.0f); vs = vs0 * tmin(s, vs / vs0); setOrigin(); upload(); changed(); }
    // Thick walls dry from the outside in. Left bare, the skin shrinks before the core does, and tears.
    void dry(float h, bool covered) {
        const int n = clampv((int)(h * .6f), 4, 14); const float k = h * (covered ? .035f : .16f) / n; const double before = wetness; for (int i = 0; i < n; i++) { Op o = all(K_DRY); o.p1[0] = k; apply(o); if (i % 8 == 7) g.submit(); } hours += h; weigh(true); shrink();
        if (isClay(mainMat) && !covered && maxHeat < 500) { static const float RISK[4] = { .3f, .1f, .62f, .25f }; const float s = clampv(((float)(before - wetness) - .12f) * 1.6f, 0.0f, 1.0f) * RISK[mainMat]; if (s > .06f) crack(s, 34, .45f, 3); }
        if (mainMat == M_SAND) settle(); weigh(true);
    }
    void crack(float much, float size, float wide, int deep) { for (int i = 0; i < deep; i++) { Op o = all(K_CRACK); o.fl[0] |= F_CUT; o.p1[0] = much; o.p1[1] = size; o.nrm[3] = tmax(wide, vs * .8f); apply(o); } g.submit(); }
    struct Kiln { float top = 1000, ramp = 100, hold = 20, reduce = 0, cool = 60; }; // degrees, degrees an hour, minutes, 0..1, degrees an hour
    std::string fire(const Kiln& k) {
        weigh(true); std::string say; const bool wet = wetness > .1; G.kiln[0] = k.top > 900 ? k.reduce : G.kiln[0]; G.kiln[3] = (float)(seed % 97); Op o = all(K_FIRE); o.fl[0] |= F_CUT; o.p1[0] = k.top; o.p1[1] = wet ? 1.0f : 0.0f; apply(o); maxHeat = tmax(maxHeat, (double)k.top);
        if (k.top > 950 && glazed) { const float fl = clampv((k.top - 1000) / 250, .1f, 1.35f) * clampv(.6f + k.hold / 60, .6f, 1.6f) * .42f; for (int i = 0; i < 28; i++) { Op f = all(K_GFLOW); f.p1[0] = fl; apply(f); if (i % 8 == 7) g.submit(); } G.kiln[1] = clampv((k.cool - 80) / 220, 0.0f, 1.0f); }
        if (wet) { fallOff(); say = "It went in damp. Steam blew pieces off."; } else if (k.cool > 300 || k.ramp > 320) { crack(.22f, 90, .35f, 6); fallOff(); say = "Too fast: the piece cracked from the shock."; } else if (k.top < 600) say = "Too cool to turn clay into ceramic. It still softens in water."; else say = k.top < 1100 ? "Bisque fired. It takes glaze now." : "Fired. Dense and hard as stone."; hours += k.top / k.ramp + k.hold / 60 + k.top / k.cool; weigh(true); shrink(); upload(); return say;
    }
    // Dry sand slides until it is nowhere steeper than 33 degrees. Every column knows how high it stands and how deep the loose sand
    // in it goes; sand moves between neighbors, none is lost, and what is damp or solid stays and holds it back. Gives back the cm3 that moved.
    double settle() {
        std::vector<u32> pg((size_t)BX * BY * BZ); g.copyOut(g.page, 0, pg.data(), pg.size() * 4); u32 top = 0; for (u32 e : pg) if (e & 0x40000000u) top = tmax(top, (e & 0xffffffu) + 1); std::vector<short> ph((size_t)top * 512); std::vector<u32> at((size_t)top * 512); if (top) { g.copyOut(g.phi, 0, ph.data(), ph.size() * 2); g.copyOut(g.attB, 0, at.data(), at.size() * 4); }
        int S = 4; while ((double)(BX * 8 / S) * (BZ * 8 / S) > 4e5) S *= 2; const int nx = BX * 8 / S, nz = BZ * 8 / S; const float d = S * vs; std::vector<float> H((size_t)nx * nz, 0.0f), B((size_t)nx * nz, 0.0f), T((size_t)nx * nz), was = H; u32 r = 99; int x0 = nx, x1 = -1, z0 = nz, z1 = -1;
        for (int k = 0; k < nz; k++) for (int i = 0; i < nx; i++) {
            const int X = i * S + S / 2, Z = k * S + S / 2; const size_t c = i + (size_t)nx * k; r = r * 1664525u + 1013904223u; T[c] = .649f * (.95f + .1f * (r >> 8) / 16777216.0f); float above = 4, gap = 0; bool in = false, held = false;
            for (int y = BY * 8 - 1; y >= 0; y--) { const u32 e = pg[X / 8 + (size_t)BX * (y / 8 + (size_t)BY * (Z / 8))]; if (!e && !in) { y &= ~7; above = 4; continue; } float f = e ? -4.0f : 4.0f; u32 b = e; if (e & 0x40000000u) { const size_t q = (size_t)(e & 0xffffffu) * 512 + (X & 7) + (y & 7) * 8 + (Z & 7) * 64; f = ph[q] / 8191.75f; b = at[q]; }
                if (!in) { if (f >= 0) { above = f; continue; } in = true; was[c] = H[c] = B[c] = (y + .5f - f / (above - f)) * vs; if ((b & 31) != M_SAND || (b >> 8 & 255) > 50) { held = true; break; } }
                // small hollows under an overhang close up when the sand above them comes down
                if (f >= 0) { gap += vs; continue; } if ((b & 31) != M_SAND || (b >> 8 & 255) > 50) { B[c] = (y + 1) * vs; held = true; break; } }
            if (in && !held) B[c] = 0; H[c] = tmax(B[c], H[c] - gap); if (H[c] > B[c]) { x0 = tmin(x0, i); x1 = tmax(x1, i); z0 = tmin(z0, k); z1 = tmax(z1, k); } }
        if (x1 < 0) return 0; static const int DX[4] = { 1, 0, 1, -1 }, DZ[4] = { 0, 1, 1, 1 };
        for (int n = 0; n < 20000; n++) { // only the part where something still moves is gone over
            int a0 = nx, a1 = -1, b0 = nz, b1 = -1; double moved_ = 0; for (int kk = z0; kk <= z1; kk++) for (int ii = x0; ii <= x1; ii++) { const int k = n & 1 ? z0 + z1 - kk : kk, i = n & 2 ? x0 + x1 - ii : ii; const size_t c = i + (size_t)nx * k; for (int j = 0; j < 4; j++) { const int X = i + DX[j], Z = k + DZ[j]; if (X < 0 || X >= nx || Z >= nz) continue; const size_t q = X + (size_t)nx * Z; const float df = H[c] - H[q], lim = d * (j > 1 ? 1.41421f : 1.0f); const size_t hi = df > 0 ? c : q, lo = df > 0 ? q : c; const float over = fabsf(df) - T[hi] * lim; if (over <= .004f) continue; const float m = tmin(over * .4f, H[hi] - B[hi]); if (m <= 0) continue; H[hi] -= m; H[lo] += m; B[lo] = tmin(B[lo], H[lo]); moved_ += m; a0 = tmin(a0, tmin(i, X)); a1 = tmax(a1, tmax(i, X)); b0 = tmin(b0, k); b1 = tmax(b1, Z); } }
            if (a1 < 0 || moved_ < 1e-3) break; x0 = tmax(0, a0 - 1); x1 = tmin(nx - 1, a1 + 1); z0 = tmax(0, b0 - 1); z1 = tmin(nz - 1, b1 + 1); }
        double sum = 0; g.wait(); float* to = (float*)g.spot.p; for (size_t i = 0; i < H.size(); i++) { to[i * 2] = was[i]; to[i * 2 + 1] = H[i]; sum += tmax(0.0f, H[i] - was[i]); } sum *= d * d / 1000; if (sum < .001) { pickOld = true; return 0; }
        Op o = all(K_HEIGHT); o.dim[0] = d; o.dim[1] = (float)nx; o.dim[2] = (float)nz; apply(o); for (int i = 0; i < 2; i++) { Op q = all(K_REINIT); apply(q); } g.wait(); weigh(true); return sum;
    }
    void weather(float years) { const int n = clampv((int)(years / 12), 3, 40); const float per = years * .005f / n; for (int i = 0; i < n; i++) { Op o = all(K_ERODE); o.fl[0] |= F_CUT; o.p1[0] = tmin(per, vs * .9f); apply(o); if (i % 3 == 2) { Op r = all(K_REINIT); apply(r); } if (i % 6 == 5) g.submit(); } hours += years * 8766; }
    void melt(float minutes) { /* 20 degrees takes about 1.4 mm off in half an hour; never more than a part of a cell at once */ const int n = tmax(3, (int)ceilf(minutes * .055f / (vs * .6f))); const float per = minutes * .055f / n; for (int i = 0; i < n; i++) { Op o = all(K_ERODE); o.fl[0] |= F_CUT; o.fl[1] = 1; o.p1[0] = tmin(per, vs * .9f); apply(o); { Op r = all(K_REINIT); apply(r); } if (i % 6 == 5) g.submit(); } hours += minutes / 60; }

    // ---- files --------------------------------------------------------------------------------------------------------
    struct Head { char magic[8]; int ver, BX, BY, BZ, n, mat, extra; float vs, vs0, kiln[4]; double hours, heat; };
    bool save(const char* path, const std::vector<u8>& extra) {
        std::vector<u32> pg((size_t)BX * BY * BZ); g.copyOut(g.page, 0, pg.data(), pg.size() * 4); std::vector<u32> slot; for (u32& e : pg) if (e & 0x40000000u) { slot.push_back(e & 0xffffffu); e = 0x40000000u | (u32)(slot.size() - 1); }
        Head h = { "ggsculp", 1, BX, BY, BZ, (int)slot.size(), mainMat, (int)extra.size(), vs, vs0 }; memcpy(h.kiln, G.kiln, 16); h.hours = hours; h.heat = maxHeat; const std::string tmp = std::string(path) + ".tmp"; FILE* f = fopen(tmp.c_str(), "wb"); if (!f) return false; bool ok = fwrite(&h, sizeof h, 1, f) == 1 && (extra.empty() || fwrite(extra.data(), 1, extra.size(), f) == extra.size()); Packer z;
        std::vector<u8> v((u8*)pg.data(), (u8*)pg.data() + pg.size() * 4); ok = ok && z.put(f, v); static const int BAT = 4096; const Gpu::Buf* bs[4] = { &g.phi, &g.attA, &g.attB, &g.attC };
        for (size_t s = 0; ok && s < slot.size(); s += BAT) { const int n = (int)tmin((size_t)BAT, slot.size() - s); for (int k = 0; ok && k < 4; k++) { const u32 bytes = k ? 2048 : 1024; std::vector<u8> raw((size_t)n * bytes); g.wait(); g.begin(); std::vector<VkBufferCopy> c(n); for (int i = 0; i < n; i++) c[i] = { (VkDeviceSize)slot[s + i] * bytes, (VkDeviceSize)i * bytes, bytes }; vkCmdCopyBuffer(g.cb, bs[k]->b, g.stage.b, n, c.data()); g.wait(); memcpy(raw.data(), g.stage.p, raw.size());
            // like bytes are put together, and distances stored as steps, which packs far better
            const int w = k ? 4 : 2; std::vector<u8> t(raw.size()); const size_t m = raw.size() / w; if (!k) { short* q = (short*)raw.data(); short last = 0; for (size_t i = 0; i < m; i++) { short a = q[i]; q[i] = (short)(a - last); last = a; } } for (size_t i = 0; i < m; i++) for (int j = 0; j < w; j++) t[j * m + i] = raw[i * w + j]; ok = z.put(f, t); } }
        ok = fclose(f) == 0 && ok; if (ok) ok = MoveFileExA(tmp.c_str(), path, MOVEFILE_REPLACE_EXISTING) != 0; else DeleteFileA(tmp.c_str()); if (ok) modified = false; return ok;
    }
    bool load(const char* path, std::vector<u8>& extra) {
        FILE* f = fopen(path, "rb"); if (!f) return false; Head h; Packer z; bool ok = fread(&h, sizeof h, 1, f) == 1 && !memcmp(h.magic, "ggsculp", 8) && h.ver == 1 && h.BX > 0 && h.BY > 0 && h.BZ > 0 && h.BX <= 512 && h.BY <= 512 && h.BZ <= 512 && h.BX % 4 == 0 && h.BY % 4 == 0 && h.BZ % 4 == 0 && h.n >= 0 && (u32)h.n < g.slots && h.mat >= 0 && h.mat < NMAT && h.extra >= 0 && h.extra < 65536 && h.vs > .001f && h.vs < 10; if (!ok) { fclose(f); return false; } extra.resize(h.extra); ok = !h.extra || fread(extra.data(), 1, extra.size(), f) == extra.size();
        std::vector<u8> pg; const size_t n = (size_t)h.BX * h.BY * h.BZ; ok = ok && z.get(f, pg, n * 4) && pg.size() == n * 4; if (ok) for (size_t i = 0; i < n; i++) { u32 e; memcpy(&e, &pg[i * 4], 4); if ((e & 0x40000000u) && (e & 0xffffffu) >= (u32)h.n) ok = false; } if (!ok) { fclose(f); return false; }
        clear({ h.BX * 8 * h.vs0, h.BY * 8 * h.vs0, h.BZ * 8 * h.vs0 }, h.vs0); BX = h.BX; BY = h.BY; BZ = h.BZ; vs = h.vs; mainMat = h.mat; setOrigin(); g.setGrid(BX, BY, BZ); memcpy(G.kiln, h.kiln, 16); hours = h.hours; maxHeat = h.heat; glazed = true; upload(); wipe(); static const int BAT = 4096; const Gpu::Buf* bs[4] = { &g.phi, &g.attA, &g.attB, &g.attC };
        for (int s = 0; ok && s < h.n; s += BAT) { const int c = tmin(BAT, h.n - s); for (int k = 0; ok && k < 4; k++) { const u32 bytes = k ? 2048 : 1024; const int w = k ? 4 : 2; std::vector<u8> t; ok = z.get(f, t, (u64)c * bytes) && t.size() == (size_t)c * bytes; if (!ok) break; std::vector<u8> raw(t.size()); const size_t m = raw.size() / w; for (size_t i = 0; i < m; i++) for (int j = 0; j < w; j++) raw[i * w + j] = t[j * m + i]; if (!k) { short* q = (short*)raw.data(); short last = 0; for (size_t i = 0; i < m; i++) last = q[i] = (short)(q[i] + last); } g.copyIn(*bs[k], (VkDeviceSize)s * bytes, raw.data(), raw.size()); } }
        fclose(f); if (!ok) { wipe(); changed(); return false; } g.copyIn(g.page, 0, pg.data(), pg.size()); std::vector<u32> fr(4 + g.slots, 0); fr[0] = g.slots - h.n; for (u32 i = 0; i < fr[0]; i++) fr[4 + i] = g.slots - 1 - i; g.copyIn(g.freeB, 0, fr.data(), fr.size() * 4); g.begin(); mips(0, 0, 0, BX - 1, BY - 1, BZ - 1); weigh(true); changed(); modified = false; return true;
    }
    // A closed mesh for 3D printing: one corner in every cell the surface passes, joined into squares
    bool exportStl(const char* path, size_t& tris) {
        std::vector<u32> pg((size_t)BX * BY * BZ); g.copyOut(g.page, 0, pg.data(), pg.size() * 4); u32 top = 0; for (u32 e : pg) if (e & 0x40000000u) top = tmax(top, (e & 0xffffffu) + 1); std::vector<short> ph((size_t)top * 512); if (top) g.copyOut(g.phi, 0, ph.data(), ph.size() * 2);
        auto at = [&](int x, int y, int z) -> float { if (x < 0 || y < 0 || z < 0 || x >= BX * 8 || y >= BY * 8 || z >= BZ * 8) return 1; const u32 e = pg[(x >> 3) + (size_t)BX * ((y >> 3) + (size_t)BY * (z >> 3))]; if (e & 0x40000000u) return ph[(size_t)(e & 0xffffffu) * 512 + (x & 7) + (y & 7) * 8 + (z & 7) * 64] / 8191.75f; return e ? -4.0f : 4.0f; };
        auto corner = [&](int x, int y, int z) { v3 s = {}; int n = 0; float v[8]; for (int i = 0; i < 8; i++) v[i] = at(x + (i & 1), y + (i >> 1 & 1), z + (i >> 2)); for (int a = 0; a < 8; a++) for (int k = 0; k < 3; k++) { const int b = a | 1 << k; if (b == a || (v[a] < 0) == (v[b] < 0)) continue; const float t = v[a] / (v[a] - v[b]); v3 q = { (float)(a & 1), (float)(a >> 1 & 1), (float)(a >> 2) }; (k == 0 ? q.x : k == 1 ? q.y : q.z) += t; s = s + q; n++; } s = s * (1.0f / tmax(n, 1)); return v3{ (x + .5f + s.x) * vs + G.org[0], tmax(0.0f, (y + .5f + s.y) * vs), (z + .5f + s.z) * vs + G.org[2] }; };
        FILE* f = fopen(path, "wb"); if (!f) return false; char hd[80] = "ggsculpt, units are mm"; fwrite(hd, 1, 80, f); u32 n = 0; fwrite(&n, 4, 1, f); std::vector<u8> buf; auto tri = [&](v3 a, v3 b, v3 c) { v3 m = norm(cross(b - a, c - a)); auto pz = [](v3 q) { return v3{ q.x, -q.z, q.y }; }; v3 t[4] = { pz(m), pz(a), pz(b), pz(c) }; const u8* q = (const u8*)t; buf.insert(buf.end(), q, q + 48); buf.push_back(0); buf.push_back(0); n++; if (buf.size() > 4 << 20) { fwrite(buf.data(), 1, buf.size(), f); buf.clear(); } };
        for (int bz = 0; bz < BZ; bz++) for (int by = 0; by < BY; by++) for (int bx = 0; bx < BX; bx++) { const u32 e = pg[bx + (size_t)BX * (by + (size_t)BY * bz)]; const bool edge = by == 0 || bx == 0 || bz == 0 || bx == BX - 1 || by == BY - 1 || bz == BZ - 1; if (!(e & 0x40000000u) && !(e && edge)) continue;
            for (int z = bz * 8 - 1; z < bz * 8 + 8; z++) for (int y = by * 8 - 1; y < by * 8 + 8; y++) for (int x = bx * 8 - 1; x < bx * 8 + 8; x++) { if ((x < bx * 8 && bx) || (y < by * 8 && by) || (z < bz * 8 && bz)) continue; const bool in = at(x, y, z) < 0;
                for (int k = 0; k < 3; k++) { const int d[3] = { k == 0, k == 1, k == 2 }; if ((at(x + d[0], y + d[1], z + d[2]) < 0) == in) continue; const int u[3] = { k == 1, k == 2, k == 0 }, w[3] = { k == 2, k == 0, k == 1 }; v3 a = corner(x, y, z), b = corner(x - u[0], y - u[1], z - u[2]), c = corner(x - u[0] - w[0], y - u[1] - w[1], z - u[2] - w[2]), q = corner(x - w[0], y - w[1], z - w[2]); if (in) { tri(a, b, c); tri(a, c, q); } else { tri(a, c, b); tri(a, q, c); } } } }
        fwrite(buf.data(), 1, buf.size(), f); fseek(f, 80, SEEK_SET); fwrite(&n, 4, 1, f); tris = n; return fclose(f) == 0;
    }
};

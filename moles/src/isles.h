#pragma once
// The archipelago: the maps of the multiplayer mode. Ragged islands of soil hang in the open sky above a lake, all made of the same
// one of the ten soils (g_isleSoil). An island is a few thick lines (ribs) whose outline is bent and torn by noise. The first
// ones placed are the long stripes, level, upright and slanted, for picking up speed.
// The map has no sides: it starts over after ISLE_W pixels. Islands may lie across that line, and all noise repeats there.
// Painted levels (level.h, editor.h) have any size and bring their own ground; the rest is the same for them.
struct Rib { float ax, ay, bx, by, ra, rb; };   // a line that is ra thick at one end and rb at the other
enum { I_ISLE, I_STRIPE, I_ISLET, I_NECK };
struct Isle { int kind = I_ISLE; std::vector<Rib> p; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; float rough() const { return kind == I_STRIPE ? .30f : kind == I_NECK ? .8f : 1; } };
static std::vector<Isle> g_isle; static Mask g_orig; static std::vector<Pt> g_spots;   // the ground before anybody dug in it; places to start from

static void addRib(Isle& e, float ax, float ay, float bx, float by, float ra, float rb) {
    e.p.push_back({ ax, ay, bx, by, ra, rb }); float r = tmax(ra, rb); e.x0 = tmin(e.x0, tmin(ax, bx) - r); e.x1 = tmax(e.x1, tmax(ax, bx) + r); e.y0 = tmin(e.y0, tmin(ay, by) - r); e.y1 = tmax(e.y1, tmax(ay, by) + r);
}
static float ribDist(const Rib& r, float x, float y) {
    float dx = r.bx - r.ax, dy = r.by - r.ay, u = sat(((x - r.ax) * dx + (y - r.ay) * dy) / tmax(1e-3f, dx * dx + dy * dy)), ex = r.ax + dx * u - x, ey = r.ay + dy * u - y; return sqrtf(ex * ex + ey * ey) - lerpf(r.ra, r.rb, u);
}
static float isleDist(const Isle& e, float x, float y) { float d = 1e9f; for (auto& r : e.p) d = tmin(d, ribDist(r, x, y)); return d; }
// how much air is between two of them, and between which points
static float isleGap(const Isle& a, const Isle& b, float enough, Pt* pa = 0, Pt* pb = 0) {
    float best = enough; if (a.y0 - b.y1 > enough || b.y0 - a.y1 > enough) return enough;
    for (int o = -ISLE_W; o <= ISLE_W; o += ISLE_W) if (a.x0 - b.x1 - o <= enough && b.x0 + o - a.x1 <= enough) for (auto& r : a.p) { int n = 1 + (int)(sqrtf((r.bx - r.ax) * (r.bx - r.ax) + (r.by - r.ay) * (r.by - r.ay)) / 18); for (int i = 0; i <= n; i++) { float u = i / (float)n, x = lerpf(r.ax, r.bx, u), y = lerpf(r.ay, r.by, u), w = lerpf(r.ra, r.rb, u); for (auto q : b.p) { q.ax += o; q.bx += o; float d = ribDist(q, x, y) - w; if (d >= best) continue; best = d; if (pa) { *pa = { x, y, w }; float dx = q.bx - q.ax, dy = q.by - q.ay, v = sat(((x - q.ax) * dx + (y - q.ay) * dy) / tmax(1e-3f, dx * dx + dy * dy)); *pb = { q.ax + dx * v, q.ay + dy * v, lerpf(q.ra, q.rb, v) }; } } } }
    return best;
}
static bool isleFits(const Isle& e, float gap) { if (e.y0 < 130 || e.y1 > LAKE - 45) return false; for (auto& o : g_isle) if (isleGap(e, o, gap) < gap) return false; return true; }

static Isle makeStripe(uint32_t& s, float cx, float cy, float a, float len) {
    Isle e; e.kind = I_STRIPE; const int N = 10; float r = frange(s, 33, 40), ph = frange(s, 0, TAU), px = 0, py = 0;
    for (int i = 0; i <= N; i++) { float t = i / (float)N - .5f, b = sinf(ph + t * 5) * 10, x = cx + cosf(a) * t * len - sinf(a) * b, y = cy + sinf(a) * t * len + cosf(a) * b; if (i) { float r0 = i == 1 ? r * .45f : r, r1 = i == N ? r * .45f : r; addRib(e, px, py, x, y, r0, r1); } px = x; py = y; }
    return e;
}
static Isle makeIsle(uint32_t& s, int form, float x, float y, float z) {   // z: size
    Isle e; float a = frange(s, 0, TAU);
    auto arm = [&](float x, float y, float a, float len, float r0, float r1, float curl) { const int N = 5; for (int i = 0; i < N; i++) { float nx = x + cosf(a) * len / N, ny = y + sinf(a) * len / N; addRib(e, x, y, nx, ny, lerpf(r0, r1, i / (float)N), lerpf(r0, r1, (i + 1.f) / N)); x = nx; y = ny; a += curl / N; } };
    switch (form) {
    case 0: { int n = 3 + xrand(s) % 2; for (int i = 0; i < n; i++) { float r = frange(s, 62, 104) * z, nx = x + cosf(a) * r * 1.1f, ny = y + sinf(a) * r * .8f; addRib(e, x, y, nx, ny, r, r * .8f); x = nx; y = ny; a += frange(s, -1.1f, 1.1f); } break; }   // a lump
    case 1: { float b = a + frange(s, 1.2f, 2.1f) * (xrand(s) & 1 ? 1 : -1), r = frange(s, 62, 80) * z; arm(x, y, a, frange(s, 170, 260) * z, r, r * .42f, .5f); arm(x, y, b, frange(s, 150, 250) * z, r, r * .38f, -.4f); break; }   // a boomerang
    case 2: { a = frange(s, .35f, 1.1f) * (xrand(s) & 1 ? 1 : -1); float r = frange(s, 50, 72) * z; arm(x, y, a, frange(s, 190, 290) * z, r, r * .45f, frange(s, -.5f, .5f)); arm(x, y, a + PI, frange(s, 150, 260) * z, r, r * .55f, frange(s, -.5f, .5f)); break; }   // long and slanted
    case 3: { float R = frange(s, 105, 135) * z, open = xrand(s) & 1 ? 1.f : 0; const int N = 12; float r = frange(s, 38, 52) * z; for (int i = 0; i < N - (open ? 2 : 0); i++) { float a0 = a + i * TAU / N, a1 = a0 + TAU / N, q = 1 + .18f * sinf(a0 * 2 + a); addRib(e, x + cosf(a0) * R * 1.2f * q, y + sinf(a0) * R * .9f, x + cosf(a1) * R * 1.2f * (1 + .18f * sinf(a1 * 2 + a)), y + sinf(a1) * R * .9f, r, r); } break; }   // a hole in the middle, or a horseshoe
    case 4: { float r = frange(s, 84, 118) * z; arm(x, y, a, frange(s, 260, 380) * z, r, 13, frange(s, -.9f, .9f)); addRib(e, x, y, x - cosf(a) * r * .5f, y - sinf(a) * r * .5f, r, r * .7f); break; }   // a wedge with a tail
    case 5: { float r = frange(s, 66, 86) * z; int n = 3 + xrand(s) % 2; for (int i = 0; i < n; i++) arm(x, y, a + i * TAU / n + frange(s, -.35f, .35f), frange(s, 150, 240) * z, r, 13, frange(s, -1.1f, 1.1f)); break; }   // arms on all sides
    default: { float r = frange(s, 19, 40); e.kind = I_ISLET; addRib(e, x, y, x + cosf(a) * r * 1.3f, y + sinf(a) * r * .8f, r, r * .6f); break; }
    }
    return e;
}
// The maps. Each has its own way of laying out the islands, always from the same seed, so everybody who plays it gets the same one.
struct IsleMap { const char* name; uint32_t seed; int soil, sky, deco; };
static const int ISLEMAPS = 2; static const IsleMap ISLEMAP[ISLEMAPS] = { { "Drowned Vault", 4, 4, 0, 0 }, { "The Furnace", 3, 9, 1, 0 } };
static int g_isleMap = 0; static const float BIG_GAP = 175, BIG_LEAP = 300;   // the second map: the least air between two islands, and how far apart two may be to still count as neighbors
// The second map: nine huge islands with a lot of sky in between, and small ones in that. From each of the big ones others can be reached
static void placeBig(uint32_t seed) {
    uint32_t s = seed * 2246822519u | 1; for (int i = 0; i < 8; i++) xrand(s);
    for (int go = 0; go < 200; go++) {
        g_isle.clear(); int form = xrand(s) % 6; static const float SIZE[9] = { 2.3f, 2.1f, 2.0f, 1.9f, 1.8f, 1.7f, 1.6f, 1.5f, 1.4f };
        for (float z : SIZE) for (int t = 0; t < 500; t++) { Isle e = makeIsle(s, form, frange(s, 0, (float)ISLE_W), frange(s, 300, LAKE - 200.f), z); if (!isleFits(e, BIG_GAP)) continue; g_isle.push_back(e); form = (form + 1 + xrand(s) % 2) % 6; break; }
        if (g_isle.size() < 8) continue;
        std::vector<int> q{ 0 }; std::vector<u8> seen(g_isle.size(), 0); seen[0] = 1; for (size_t i = 0; i < q.size(); i++) for (size_t j = 0; j < g_isle.size(); j++) if (!seen[j] && isleGap(g_isle[q[i]], g_isle[j], BIG_LEAP) < BIG_LEAP) { seen[j] = 1; q.push_back((int)j); }
        if (q.size() == g_isle.size()) break;
    }
    // smaller ones in the gaps between them, then islets
    int form = xrand(s) % 6; for (int k = 0; k < 16; k++) for (int t = 0; t < 1500; t++) { Isle e = makeIsle(s, form, frange(s, 0, (float)ISLE_W), frange(s, 200, LAKE - 110.f), frange(s, .42f, .72f)); if (!isleFits(e, 75)) continue; g_isle.push_back(e); form = (form + 1 + xrand(s) % 2) % 6; break; }
    for (int k = 0; k < 14; k++) for (int t = 0; t < 600; t++) { Isle e = makeIsle(s, 9, frange(s, 0, (float)ISLE_W), frange(s, 200, LAKE - 90.f), 1); if (!isleFits(e, 60)) continue; g_isle.push_back(e); break; }
}
static void placeIsles(uint32_t seed) {
    if (g_isleMap == 1) { placeBig(seed); return; }
    g_isle.clear(); uint32_t s = seed * 2246822519u | 1; for (int i = 0; i < 8; i++) xrand(s);
    { Isle h; addRib(h, ISLE_W / 2 - 110, 420, ISLE_W / 2 + 110, 415, 78, 84); addRib(h, ISLE_W / 2 + 20, 430, ISLE_W / 2 - 40, 510, 80, 40); g_isle.push_back(h); }   // where you start
    // the stripes: two level ones, two upright ones, three slanted ones
    struct Want { float lo, hi, len; }; static const Want WANT[7] = { { -.03f, .03f, 2100 }, { PI / 2 - .03f, PI / 2 + .03f, 1650 }, { .42f, .80f, 1700 }, { -.03f, .03f, 1500 }, { -.80f, -.42f, 1500 }, { PI / 2 - .03f, PI / 2 + .03f, 1250 }, { .45f, 1.0f, 1150 } };
    int n = 0; for (auto& w : WANT) { float side = xrand(s) & 1 ? 1.f : -1.f; bool ok = false; for (int t = 0; t < 14000 && !ok; t++) { float len = w.len * (1 - t / 20000.f); Isle e = makeStripe(s, frange(s, 0, (float)ISLE_W), frange(s, 160, LAKE - 80.f), frange(s, w.lo, w.hi) * (w.hi < 1.5f ? side : 1), len); if (isleFits(e, 150)) { g_isle.push_back(e); ok = true; } } n++; }
    // islands of six forms, big ones first, then islets in what is left
    static const float TIERS[3][3] = { { 14, 1.2f, 120 }, { 16, .85f, 85 }, { 14, .62f, 65 } }; int form = xrand(s) % 6;
    for (auto& q : TIERS) for (int k = 0; k < (int)q[0]; k++) for (int t = 0; t < 1500; t++) { Isle e = makeIsle(s, form, frange(s, 0, (float)ISLE_W), frange(s, 180, LAKE - 100.f), q[1] * frange(s, .85f, 1.15f)); if (!isleFits(e, q[2])) continue; g_isle.push_back(e); form = (form + 1 + xrand(s) % 2) % 6; break; }
    for (int k = 0; k < 46; k++) for (int t = 0; t < 300; t++) { Isle e = makeIsle(s, 9, frange(s, 0, (float)ISLE_W), frange(s, 180, LAKE - 80.f), 1); if (!isleFits(e, 48)) continue; g_isle.push_back(e); break; }
    // thin crooked bridges between some of the neighbors
    size_t all = g_isle.size(); int necks = 0; for (size_t i = 1; i < all && necks < 12; i++) for (size_t j = i + 1; j < all && necks < 12; j++) {
        if (g_isle[i].kind != I_ISLE || g_isle[j].kind != I_ISLE || xrand(s) % 3 == 0) continue; Pt a, b; if (isleGap(g_isle[i], g_isle[j], 150, &a, &b) >= 150) continue;
        Isle e; e.kind = I_NECK; float dx = b.x - a.x, dy = b.y - a.y, l = tmax(1.f, sqrtf(dx * dx + dy * dy)), k = frange(s, 16, 30) * (xrand(s) & 1 ? 1 : -1), px = a.x, py = a.y; for (int q = 1; q <= 4; q++) { float u = q / 4.f, o = sinf(u * PI) * k; float x = a.x + dx * u - dy / l * o, y = a.y + dy * u + dx / l * o; addRib(e, px, py, x, y, 15, 15); px = x; py = y; } g_isle.push_back(e); necks++;
    }
}
// vnoise and fbm with n cells from one side of the map to the other, and then the first again. y in pixels
static float loopNoise(float x, float y, int n, float high, uint32_t seed) {
    x *= n / (float)ISLE_W; y /= high; int ix = (int)floorf(x), iy = (int)floorf(y); float fx = x - ix, fy = y - iy; fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); int s = (int)(seed * 7919u & 0xFFFFF);
    auto h = [&](int a, int b) { return (hash2((a % n + n) % n + s, b - s) & 0xFFFF) / 65535.0f; }; return lerpf(lerpf(h(ix, iy), h(ix + 1, iy), fx), lerpf(h(ix, iy + 1), h(ix + 1, iy + 1), fx), fy);
}
static float loopFbm(float x, float y, int n, float high, uint32_t s) { return loopNoise(x, y, n, high, s) * .57f + loopNoise(x, y, n * 2, high / 2, s + 1) * .29f + loopNoise(x, y, n * 4, high / 4, s + 2) * .14f; }
static inline void isleWarp(float x, float y, uint32_t seed, float& wx, float& wy) { wx = (loopFbm(x, y, 45, 90, seed + 1) - .5f) * 92; wy = (loopFbm(x, y, 45, 90, seed + 5) - .5f) * 92; }

// What stands on them. The surface is followed from a spot to both sides, up to where it breaks off, and written to g_surf
// for the moment, which is where everything in bones.h looks for the ground
static const int NOGROUND = 1 << 20;
static void traceTop(int x, int y) {
    g_surf[x] = y; for (int side = -1; side <= 1; side += 2) { int cy = y; for (int i = 1; i <= 108; i++) {
        int X = wrapX(x + side * i); if (cy < NOGROUND) { int k = 0; if (g_back.get(X, cy)) { while (k < 14 && g_back.get(X, cy - 1)) { cy--; k++; } if (k == 14) cy = NOGROUND; } else { while (k < 14 && !g_back.get(X, cy)) { cy++; k++; } if (k == 14) cy = NOGROUND; } }
        g_surf[X] = cy; } }
}
static bool level(int x, int r, int slope) { int lo = 1 << 30, hi = 0; for (int i = -r; i <= r; i++) { int y = g_surf[wrapX(x + i)]; lo = tmin(lo, y); hi = tmax(hi, y); } return hi - lo <= slope; }
static bool airAbove(int x, int y, int r, int h) { for (int i = x - r; i < x + r; i += 32) if (g_solid.countBox(i, y - h, tmin(32, x + r - i), h - 16)) return false; return true; }
static void decorate(uint32_t& s) {
    g_stand.clear(); std::vector<Pt> spots; for (int x = 0; x < WW; x += 7) for (int y = 60; y < LAKE; y++) if (g_back.get(x, y) && !g_back.get(x, y - 1) && !g_solid.countBox(x - 3, y - 45, 7, 38)) spots.push_back({ (float)x, (float)y, 0 });
    for (size_t i = spots.size(); i > 1; i--) std::swap(spots[i - 1], spots[xrand(s) % i]);
    int made = 0;
    for (auto& p : spots) {
        int x = (int)p.x, y = (int)p.y, q = xrand(s) % 100; bool crowded = false; for (auto& o : g_stand) if (abs(o.y - y) < 130 && gapX(o.x, x) < o.r + 34) crowded = true; if (crowded) continue; traceTop(x, y);
        static const int STONE[5] = { T_ROUND, T_GOTHIC, T_CELTIC, T_LATIN, T_REAPER };
        if (q < 10) { if (level(x, 12, 12) && airAbove(x, y, 24, 70)) made += grave(x, T_HAND, s); }
        else if (q < 52) { if (level(x, 11, 9) && airAbove(x, y, 20, 78) && grave(x, STONE[xrand(s) % 5], s)) { made++; heap(x, s); } }
        else if (q < 68) { if (level(x, 7, 12) && airAbove(x, y, 50, 124) && claim(x, 32, ST_ALONE)) { deadTree(x, s); made++; } }
        else if (q < 80) { int i = xrand(s) % BIGS, r = (int)(g_big[i].size * .95f) + 2; if (level(x, r, 16) && airAbove(x, y, r, 80) && claim(x, r, ST_ALONE)) { bigSkull(x, i); made++; } }
        else if (q < 86) { if (level(x, 60, 26) && airAbove(x, y, 70, 100) && claim(x, 66, ST_ALONE)) { ribs(x, 5 + xrand(s) % 2, frange(s, 50, 66), xrand(s) & 1 ? 1 : -1, s); made++; } }
        else if (level(x, 14, 14)) for (int k = 1 + xrand(s) % 3; k > 0; k--) smallSkull(x + k * 13 - 20, s);
    }
    for (int x = 0; x < WW; x++) g_surf[x] = -NOGROUND;
}
// Another soil for the map that is there: everything that isn't drawn into it gets the new dirt, tunnels stay as they are
static void setSoil(int z) {
    g_isleSoil = z; par(WW / 64, [&](int part) { for (int x = part * 64; x < part * 64 + 64; x++) { auto& c = g_soil.c[x]; for (auto& r : c.runs) for (int y = r.y0; y <= r.y1; y++) {
        u8& s = c.p[r.at + y - r.y0]; int u = texX(x, y); s = (u8)((s & ~G_WALL) | (dirtShade(z, u, y, true) ? G_WALL : 0)); if (!(s & (G_GRASS | G_ART))) s = (u8)((s & ~G_SHADE) | dirtShade(z, u, y)); } } });
}
// One pixel of soil; d: how many are above it. The topmost are dead, matted grass
static inline u8 soilPixel(int x, int y, int d) {
    int z = g_isleSoil, u = texX(x, y), green = 4 + (hash2(x / 2, 77) & 3), wall = dirtShade(z, u, y, true) ? G_WALL : 0; if (d >= green) return (u8)(wall | dirtShade(z, u, y));
    u32 h = hash2(x, y + 60); return (u8)(wall | G_GRASS | (d < 1 ? 3 + ((h & 3) == 0) : d < 2 ? 2 + (h & 1) : 1 + ((h & 3) == 0)));
}
// Makes the soil of the columns x0..x1 from g_back. Outside of the rows y0..y1 everything is known to be right already
static void makeSoil(int x0, int x1, int y0, int y1) {
    struct Job { int w; u64 cols; }; std::vector<Job> jobs; spanWords(x0, x1, [&](int w, u64 m) { jobs.push_back({ w, m }); });
    par((int)jobs.size(), [&](int i) {
        const Job& j = jobs[i]; std::vector<Columns<u8>::Run> runs[64]; columnRuns(&g_back.r[0][j.w], RW, WH, j.cols,[&](int b, int a, int e) { runs[b].push_back({ (short)a, (short)e, 0 }); });
        for (u64 m = j.cols; m; m &= m - 1) {
            const int b = ctz(m), x = (j.w - 1) * 64 + b; auto& was = g_soil.c[x]; Columns<u8>::Column now; int n = 0; for (auto& r : runs[b]) { r.at = n; n += r.y1 - r.y0 + 1; } now.runs = runs[b]; now.p.resize(n);
            for (auto& r : now.runs) for (int y = r.y0; y <= r.y1; y++) { const u8* old = y < y0 || y > y1 ? was.find(y) : 0; now.p[r.at + y - r.y0] = old ? *old : soilPixel(x, y, y - r.y0); }
            was.runs.swap(now.runs); was.p.swap(now.p);
        }
    });
}
static void setIsleSize(int w, int h) { WW = w; WH = h; RW = WW / 64 + 2; LAKE = WH - 130; }
static void clearIsles() {
    g_solid.clear(); g_back.clear(); for (int x = 0; x < WW; x++) g_surf[x] = -NOGROUND; g_soil.reset(g_headless ? 0 : WW); g_things.reset(g_headless ? 0 : WW); if (!g_headless) g_burn.clear();
}
// For a painted level: where the bots can go, which is every place with soil around it
static void findIsles() { g_isle.clear(); for (int y = 32; y < LAKE - 40; y += 64) for (int x = 32; x < WW; x += 64) if (g_solid.countBox(x - 12, y - 12, 25, 25) > 500) { Isle e; addRib(e, (float)x, (float)y, (float)x, (float)y, 12, 12); g_isle.push_back(e); } }
static void findSpots(int y0, int y1) { g_spots.clear(); for (int x = 0; x < WW; x += 6) for (int y = y0; y < y1; y++) if (g_back.get(x, y + 7) && !g_back.get(x, y + 6) && !bodyHit(x, y) && bodyHit(x, y + 1) && !g_solid.countBox(x - 14, y - 50, 29, 42)) g_spots.push_back({ (float)x, (float)y, 0 }); }
// The heart (isleplay.h: 100 health) has its place as near to the middle of the map as it goes: in a little cave of its own, with so
// much soil on all sides that the cave never shows on the outline of the island, or hovering over the ground in the open
static Pt g_heart; static bool g_heartCave = false;
static const int HEART_W = 59, HEART_H = 51;   // all of this has to be soil; the cave takes 30x20 in the middle of it
static void placeHeart() {
    int cx = WW / 2, cy = LAKE / 2; float best = 1e9f; g_heart = { (float)cx, (float)cy, 0 }; g_heartCave = false;
    for (int y = 60; y < LAKE - 60; y += 3) for (int x = 0; x < WW; x += 3) {
        float d = sqrtf((float)(x - cx) * (x - cx) + (float)(y - cy) * (y - cy)); if (d >= best) continue;
        if (g_solid.get(x, y)) { if (g_solid.countBox(x - HEART_W / 2, y - HEART_H / 2, HEART_W, HEART_H) == HEART_W * HEART_H && g_back.countBox(x - HEART_W / 2, y - HEART_H / 2, HEART_W, HEART_H) == HEART_W * HEART_H) { best = d; g_heart = { (float)x, (float)y, 0 }; g_heartCave = true; } }
        else if (g_back.countBox(x - 6, y + 14, 13, 8) > 90 && !g_solid.countBox(x - 14, y - 26, 29, 38)) { best = d; g_heart = { (float)x, (float)y, 0 }; g_heartCave = false; }
    }
    if (g_heartCave) { float x = g_heart.x, y = g_heart.y; carveCapsule(x - 5, y, x + 5, y, 9.5f); for (int i = 0; i < 9; i++) { uint32_t h = hash2((int)x + i, (int)y); float a = i * TAU / 9; carveDisc(x + cosf(a) * 11, y + sinf(a) * 7, 2.f + (h & 3) * .6f); } }
}
// The other two things to pick up hover over the ground, as far from each other and from the heart as they get. Whole numbers only, so
// that every PC finds the same places
enum { IT_HEAL, IT_SPEED }; struct Item { float x, y; int kind, t; bool on; }; static std::vector<Item> g_items; static const int ITEMS = 9, ITEM_GAP = 250;   // t: the host counts until it is back
static void placeItems() {
    g_items.clear(); if (g_spots.empty()) return; std::vector<int> far_(g_spots.size(), 1 << 30); int hx = (int)g_heart.x, hy = (int)g_heart.y;
    for (int n = 0; n < ITEMS; n++) { size_t best = 0; for (size_t i = 0; i < g_spots.size(); i++) { int dx = gapX((int)g_spots[i].x, hx), dy = (int)g_spots[i].y - hy; far_[i] = tmin(far_[i], dx * dx + dy * dy); if (far_[i] > far_[best]) best = i; } if (far_[best] < ITEM_GAP * ITEM_GAP) break; hx = (int)g_spots[best].x; hy = (int)g_spots[best].y; g_items.push_back({ (float)hx, hy - 8.f, n & 1 ? IT_SPEED : IT_HEAL, 0, true }); }
}
// Everything that is only there to look at, and the graves. g_back has to be the bare ground. The bones throw their dice even where there is
// flesh instead of them, and the fossils stay: a few stick out of the ground, so the shape of a map depends on them
static uint32_t g_dressDice;
static void dressIsles() {
    const bool own = g_isleMap == OWNMAP; const int zone = g_isleSoil; uint32_t s = g_dressDice; for (auto& v : g_inside) v.clear(); for (int y = 0; y < LAKE; y += INSTEP) for (int x = 0; x < WW; x += INSTEP) if (g_back.get(x, y)) g_inside[zone].push_back({ (float)x, (float)y, 0 });
    uint32_t tops = xrand(s) | 1;   // the graves roll their own dice, so that the soil has no say in where they are
    const bool blind = g_headless; if (g_isleDeco) g_headless = true; buryHorrors(s); g_headless = blind; if (g_isleDeco) buryFlesh(g_dressDice * 40503u | 1, g_inside[zone]);
    for (int i = 0, n = own ? tmin(420, (int)g_inside[zone].size() / 130) : 420; i < n; i++) { auto& in = g_inside[zone]; if (in.empty()) break; const Pt& p = in[xrand(s) % in.size()]; if (roomy((int)p.x, (int)p.y, 27)) fossil(i % 3 == 0 ? 1 : i % 3 == 1 ? 3 : 0, (int)p.x, (int)p.y, s); }
    if (!own || g_level.graves) decorate(tops); else g_stand.clear();
}
// The other decoration for the map that is there. What has been dug out stays
static void setDeco(int d) {
    useDeco(d); Mask* keep = new Mask(g_solid); g_solid = g_back; g_soil.reset(WW); g_things.reset(WW); makeSoil(0, WW - 1, 0, WH - 1); dressIsles(); g_solid = *keep; delete keep;
}
static Bytes* g_rawGround = 0; // the editor wants the bare ground of a map, without what stands on it
static void genIsles(uint32_t seed) {
    const bool own = g_isleMap == OWNMAP; setIsleSize(own ? g_level.w : ISLE_W, own ? g_level.h : ISLE_H); makeDirt(); makeRelics(); uint32_t s = seed * 2654435761u | 1; for (int i = 0; i < 8; i++) xrand(s);
    clearIsles();
    if (own) { unpackGround(g_level, g_solid); g_back = g_solid; findSpots(60, LAKE - 60); if (g_spots.empty()) capsuleRows(WW / 2 - 70.f, LAKE / 2.f, WW / 2 + 70.f, LAKE / 2.f, 34, [](int y, int a, int b) { spanWords(a, b, [&](int w, u64 m) { g_solid.r[y][w] |= m; }); }); findIsles(); }   // with nowhere to stand there is one small island
    else placeIsles(seed);
    // the outlines. Every thread gets columns 64 pixels wide, so no two of them write to the same word of a mask
    if (!own) par(WW / 64, [&](int part) { for (int o = -WW; o <= WW; o += WW) for (auto& e : g_isle) {   // X: where x is for an island that reaches past a side
        const int X0 = part * 64 + o; if (e.x1 + 60 < X0 || e.x0 - 60 > X0 + 63) continue; float k = e.rough();
        for (int y = tmax(0, (int)e.y0 - 60); y < tmin(LAKE - 12, (int)e.y1 + 60); y++) for (int X = X0; X < X0 + 64; X++) {
            int x = X - o; if (X < e.x0 - 60 || X > e.x1 + 60 || g_solid.get(x, y)) continue; float u, v; isleWarp((float)x, (float)y, seed, u, v); float d = isleDist(e, X + u * k, y + v * k); if (d > 22) continue; if (d < -24) { g_solid.set(x, y); continue; }
            d += ((loopFbm((float)x, (float)y, 171, 24, seed + 9) - .5f) * 38 + (loopNoise((float)x, (float)y, 819, 7, seed + 13) - .5f) * 7) * (k * .7f + .3f); if (d < 0) g_solid.set(x, y);
        }
    } });
    // crumbs go. g_back is free until then and remembers what has been looked at
    if (!own) { Mask& seen = g_back; std::vector<int> q; for (int y = 1; y < LAKE; y++) for (int x = 0; x < WW; x++) if (g_solid.get(x, y) && !seen.get(x, y)) {
        q.clear(); q.push_back(y * WW + x); seen.set(x, y); for (size_t i = 0; i < q.size(); i++) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int a = q[i] % WW, b = q[i] / WW; for (int k = 0; k < 4; k++) { int u = wrapX(a + DX[k]), v = b + DY[k]; if (!g_solid.get(u, v) || seen.get(u, v)) continue; seen.set(u, v); q.push_back(v * WW + u); } }
        if (q.size() < 700) for (int c : q) g_solid.r[c / WW][(c % WW >> 6) + 1] &= ~(1ull << (c % WW & 63)); } }
    g_back = g_solid; if (g_rawGround) *g_rawGround = packGround(g_solid);
    // no rock anywhere: it would only stop you
    if (!g_headless) makeSoil(0, WW - 1, 0, WH - 1);
    g_dressDice = s; dressIsles(); placeHeart();
    // what grows back: the map as it is now, with everything that stands on it. And where somebody can come in: on top of something, with air above
    g_orig = g_solid; if (own) findSpots(60, LAKE - 60); else findSpots(150, LAKE - 260);
    // nobody starts in the little cave of the heart
    if (g_heartCave && g_spots.size() > 1) { std::vector<Pt> far_; for (auto& p : g_spots) if (gapX((int)p.x, (int)g_heart.x) > 40 || fabsf(p.y - g_heart.y) > 40) far_.push_back(p); if (!far_.empty()) g_spots.swap(far_); }
    placeItems(); if (g_headless) { for (auto& v : g_inside) std::vector<Pt>().swap(v); g_spots.shrink_to_fit(); }
}

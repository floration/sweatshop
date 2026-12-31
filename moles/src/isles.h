#pragma once
// The archipelago: the map of the movement test. Ragged islands of soil hang in the open sky above a lake, every one made of
// one of the ten soils. An island is a few thick lines (ribs) whose outline is bent and torn by noise. The first ones placed
// are the long stripes, level, upright and slanted, for picking up speed.
static const int ISLE_W = 3840, ISLE_H = 2560, LAKE = ISLE_H - 130;   // LAKE: where the water starts
struct Rib { float ax, ay, bx, by, ra, rb; };   // a line that is ra thick at one end and rb at the other
enum { I_ISLE, I_STRIPE, I_ISLET, I_NECK };
struct Isle { int kind = I_ISLE, zone = 0; std::vector<Rib> p; float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f; float rough() const { return kind == I_STRIPE ? .30f : kind == I_NECK ? .8f : 1; } };
static std::vector<Isle> g_isle;

static void addRib(Isle& e, float ax, float ay, float bx, float by, float ra, float rb) {
    e.p.push_back({ ax, ay, bx, by, ra, rb }); float r = tmax(ra, rb); e.x0 = tmin(e.x0, tmin(ax, bx) - r); e.x1 = tmax(e.x1, tmax(ax, bx) + r); e.y0 = tmin(e.y0, tmin(ay, by) - r); e.y1 = tmax(e.y1, tmax(ay, by) + r);
}
static float ribDist(const Rib& r, float x, float y) {
    float dx = r.bx - r.ax, dy = r.by - r.ay, u = sat(((x - r.ax) * dx + (y - r.ay) * dy) / tmax(1e-3f, dx * dx + dy * dy)), ex = r.ax + dx * u - x, ey = r.ay + dy * u - y; return sqrtf(ex * ex + ey * ey) - lerpf(r.ra, r.rb, u);
}
static float isleDist(const Isle& e, float x, float y) { float d = 1e9f; for (auto& r : e.p) d = tmin(d, ribDist(r, x, y)); return d; }
// how much air is between two of them, and between which points
static float isleGap(const Isle& a, const Isle& b, float enough, Pt* pa = 0, Pt* pb = 0) {
    if (a.x0 - b.x1 > enough || b.x0 - a.x1 > enough || a.y0 - b.y1 > enough || b.y0 - a.y1 > enough) return enough; float best = enough;
    for (auto& r : a.p) { int n = 1 + (int)(sqrtf((r.bx - r.ax) * (r.bx - r.ax) + (r.by - r.ay) * (r.by - r.ay)) / 18); for (int i = 0; i <= n; i++) { float u = i / (float)n, x = lerpf(r.ax, r.bx, u), y = lerpf(r.ay, r.by, u), w = lerpf(r.ra, r.rb, u); for (auto& q : b.p) { float d = ribDist(q, x, y) - w; if (d >= best) continue; best = d; if (pa) { *pa = { x, y, w }; float dx = q.bx - q.ax, dy = q.by - q.ay, v = sat(((x - q.ax) * dx + (y - q.ay) * dy) / tmax(1e-3f, dx * dx + dy * dy)); *pb = { q.ax + dx * v, q.ay + dy * v, lerpf(q.ra, q.rb, v) }; } } } }
    return best;
}
static bool isleFits(const Isle& e, float gap) { if (e.x0 < 70 || e.x1 > ISLE_W - 70 || e.y0 < 130 || e.y1 > LAKE - 45) return false; for (auto& o : g_isle) if (isleGap(e, o, gap) < gap) return false; return true; }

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
static void placeIsles(uint32_t seed) {
    g_isle.clear(); uint32_t s = seed * 2246822519u | 1; for (int i = 0; i < 8; i++) xrand(s);
    { Isle h; addRib(h, ISLE_W / 2 - 110, 420, ISLE_W / 2 + 110, 415, 78, 84); addRib(h, ISLE_W / 2 + 20, 430, ISLE_W / 2 - 40, 510, 80, 40); g_isle.push_back(h); }   // where you start
    // the stripes: two level ones, two upright ones, three slanted ones
    struct Want { float lo, hi, len; }; static const Want WANT[7] = { { -.03f, .03f, 2100 }, { PI / 2 - .03f, PI / 2 + .03f, 1650 }, { .42f, .80f, 1700 }, { -.03f, .03f, 1500 }, { -.80f, -.42f, 1500 }, { PI / 2 - .03f, PI / 2 + .03f, 1250 }, { .45f, 1.0f, 1150 } };
    int n = 0; for (auto& w : WANT) { float side = xrand(s) & 1 ? 1.f : -1.f; bool ok = false; for (int t = 0; t < 14000 && !ok; t++) { float len = w.len * (1 - t / 20000.f); Isle e = makeStripe(s, frange(s, 100, ISLE_W - 100.f), frange(s, 160, LAKE - 80.f), frange(s, w.lo, w.hi) * (w.hi < 1.5f ? side : 1), len); if (isleFits(e, 150)) { e.zone = (n * 3 + (int)(seed % 10)) % ZONES; g_isle.push_back(e); ok = true; } } n++; }
    // islands of six forms, big ones first, then islets in what is left
    static const float TIERS[3][3] = { { 14, 1.2f, 120 }, { 16, .85f, 85 }, { 14, .62f, 65 } }; int form = xrand(s) % 6;
    for (auto& q : TIERS) for (int k = 0; k < (int)q[0]; k++) for (int t = 0; t < 1500; t++) { Isle e = makeIsle(s, form, frange(s, 120, ISLE_W - 120.f), frange(s, 180, LAKE - 100.f), q[1] * frange(s, .85f, 1.15f)); if (!isleFits(e, q[2])) continue; e.zone = (int)(xrand(s) % ZONES); g_isle.push_back(e); form = (form + 1 + xrand(s) % 2) % 6; break; }
    for (int k = 0; k < 46; k++) for (int t = 0; t < 300; t++) { Isle e = makeIsle(s, 9, frange(s, 90, ISLE_W - 90.f), frange(s, 180, LAKE - 80.f), 1); if (!isleFits(e, 48)) continue; e.zone = (int)(xrand(s) % ZONES); g_isle.push_back(e); break; }
    // thin crooked bridges between some of the neighbors
    size_t all = g_isle.size(); int necks = 0; for (size_t i = 1; i < all && necks < 12; i++) for (size_t j = i + 1; j < all && necks < 12; j++) {
        if (g_isle[i].kind != I_ISLE || g_isle[j].kind != I_ISLE || xrand(s) % 3 == 0) continue; Pt a, b; if (isleGap(g_isle[i], g_isle[j], 150, &a, &b) >= 150) continue;
        Isle e; e.kind = I_NECK; e.zone = g_isle[i].zone; float dx = b.x - a.x, dy = b.y - a.y, l = tmax(1.f, sqrtf(dx * dx + dy * dy)), k = frange(s, 16, 30) * (xrand(s) & 1 ? 1 : -1), px = a.x, py = a.y; for (int q = 1; q <= 4; q++) { float u = q / 4.f, o = sinf(u * PI) * k; float x = a.x + dx * u - dy / l * o, y = a.y + dy * u + dx / l * o; addRib(e, px, py, x, y, 15, 15); px = x; py = y; } g_isle.push_back(e); necks++;
    }
}
static inline void isleWarp(float x, float y, uint32_t seed, float& wx, float& wy) { wx = (fbm(x / 90, y / 90, seed + 1) - .5f) * 92; wy = (fbm(x / 90, y / 90, seed + 5) - .5f) * 92; }

// What stands on them. The surface is followed from a spot to both sides, up to where it breaks off, and written to g_surf
// for the moment, which is where everything in bones.h looks for the ground
static const int NOGROUND = 1 << 20;
static void traceTop(int x, int y) {
    g_surf[x] = y; for (int side = -1; side <= 1; side += 2) { int cy = y; for (int i = 1; i <= 108; i++) {
        int X = x + side * i; if (X < 0 || X >= WW) break; if (cy < NOGROUND) { int k = 0; if (g_back.get(X, cy)) { while (k < 14 && g_back.get(X, cy - 1)) { cy--; k++; } if (k == 14) cy = NOGROUND; } else { while (k < 14 && !g_back.get(X, cy)) { cy++; k++; } if (k == 14) cy = NOGROUND; } }
        g_surf[X] = cy; } }
}
static bool level(int x, int r, int slope) { int lo = 1 << 30, hi = 0; for (int i = -r; i <= r; i++) { if (x + i < 0 || x + i >= WW) return false; lo = tmin(lo, g_surf[x + i]); hi = tmax(hi, g_surf[x + i]); } return hi - lo <= slope; }
static bool airAbove(int x, int y, int r, int h) { for (int i = x - r; i < x + r; i += 32) if (g_solid.countBox(i, y - h, tmin(32, x + r - i), h - 16)) return false; return true; }
static void decorate(uint32_t& s) {
    g_stand.clear(); std::vector<Pt> spots; for (int x = 70; x < WW - 70; x += 7) for (int y = 60; y < LAKE; y++) if (g_back.get(x, y) && !g_back.get(x, y - 1) && !g_solid.countBox(x - 3, y - 45, 7, 38)) spots.push_back({ (float)x, (float)y, 0 });
    for (size_t i = spots.size(); i > 1; i--) std::swap(spots[i - 1], spots[xrand(s) % i]);
    g_stand.push_back({ ISLE_W / 2, 46, ST_ALONE, 340 }); int made = 0;
    for (auto& p : spots) {
        int x = (int)p.x, y = (int)p.y, q = xrand(s) % 100; bool crowded = false; for (auto& o : g_stand) if (abs(o.y - y) < 130 && abs(o.x - x) < o.r + 34) crowded = true; if (crowded) continue; traceTop(x, y);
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
static void genIsles(uint32_t seed) {
    WW = ISLE_W; WH = ISLE_H; RW = WW / 64 + 2; g_lith = WH; g_mapSeed = seed; makeDirt(); makeRelics(); placeIsles(seed); uint32_t s = seed * 2654435761u | 1; for (int i = 0; i < 8; i++) xrand(s);
    g_solid.clear(); g_hard.clear(); g_back.clear(); g_burn.clear(); g_occ.clear(); g_fog.clear(); g_dark.clear(); g_hide.clear(); g_caves.clear(); g_plants.clear(); memset(g_nrm.p, 0, sizeof g_nrm.p); memset(g_lay.p, 0, (size_t)WW * WH);
    for (int x = 0; x < WW; x++) g_surf[x] = -NOGROUND;
    // which soil every block has: that of the nearest island
    par(ZMH, [&](int j) { for (int i = 0; i < ZMW; i++) { float x = i * 4 + 2.f, y = j * 4 + 2.f, u, v, best = 1e9f; isleWarp(x, y, seed, u, v); for (auto& e : g_isle) { float k = e.rough(), bx = tmax(e.x0 - x, x - e.x1), by = tmax(e.y0 - y, y - e.y1); if (tmax(bx, by) - 50 > best) continue; float d = isleDist(e, x + u * k, y + v * k); if (d < best) { best = d; g_zmap[j][i] = (u8)e.zone; } } } });
    // the outlines. Every thread gets columns 64 pixels wide, so no two of them write to the same word of a mask
    par(WW / 64, [&](int part) { int X0 = part * 64; for (auto& e : g_isle) {
        if (e.x1 + 60 < X0 || e.x0 - 60 > X0 + 63) continue; float k = e.rough();
        for (int y = tmax(0, (int)e.y0 - 60); y < tmin(LAKE - 12, (int)e.y1 + 60); y++) for (int x = X0; x < X0 + 64; x++) {
            if (x < e.x0 - 60 || x > e.x1 + 60 || g_solid.get(x, y)) continue; float u, v; isleWarp((float)x, (float)y, seed, u, v); float d = isleDist(e, x + u * k, y + v * k); if (d > 22) continue; if (d < -24) { g_solid.set(x, y); continue; }
            d += ((fbm(x / 24.f, y / 24.f, seed + 9) - .5f) * 38 + (vnoise(x / 5.f, y / 7.f, seed + 13) - .5f) * 7) * (k * .7f + .3f); if (d < 0) g_solid.set(x, y);
        }
    } });
    // crumbs go
    { std::vector<u8> seen((size_t)WW * WH, 0); std::vector<int> q; for (int y = 1; y < LAKE; y++) for (int x = 1; x < WW - 1; x++) if (!seen[(size_t)y * WW + x] && g_solid.get(x, y)) {
        q.clear(); q.push_back(y * WW + x); seen[(size_t)y * WW + x] = 1; for (size_t i = 0; i < q.size(); i++) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int a = q[i] % WW, b = q[i] / WW; for (int k = 0; k < 4; k++) { int u = a + DX[k], v = b + DY[k]; if (!g_solid.get(u, v) || seen[(size_t)v * WW + u]) continue; seen[(size_t)v * WW + u] = 1; q.push_back(v * WW + u); } }
        if (q.size() < 700) for (int c : q) g_solid.r[c / WW][(c % WW >> 6) + 1] &= ~(1ull << (c % WW & 63)); } }
    g_back = g_solid;
    par(WW / 64, [&](int part) { for (int x = part * 64; x < part * 64 + 64; x++) { int d = 0, green = 4 + (hash2(x / 2, 77) & 3); for (int y = 0; y < LAKE; y++) {
        if (!g_solid.get(x, y)) { d = 0; continue; } int z = zoneAt(x, y); g_lay[y][x] = (u8)(L_DEEP + z); u32 c = TK(dirtShade(z, x, y)); g_colBack[y][x] = TK(dirtShade(z, x, y, true));
        if (d < green) { g_lay[y][x] = L_GRASS; u32 h = hash2(x, y + 60); c = TK(d < 1 ? 3 + ((h & 3) == 0) : d < 2 ? 2 + (h & 1) : 1 + ((h & 3) == 0)); }   // dead, matted grass   // and no rock anywhere: it would only stop you
        g_col[y][x] = c; d++;
    } } });
    for (auto& v : g_inside) v.clear(); for (int y = 0; y < LAKE; y += INSTEP) for (int x = 0; x < WW; x += INSTEP) if (g_solid.get(x, y)) g_inside[isleZone(x, y)].push_back({ (float)x, (float)y, 0 });
    buryHorrors(s);
    for (int i = 0; i < 420; i++) { auto& in = g_inside[xrand(s) % ZONES]; if (in.empty()) continue; const Pt& p = in[xrand(s) % in.size()]; if (roomy((int)p.x, (int)p.y, 27) && !g_hard.countBox((int)p.x - 24, (int)p.y - 24, 49, 49)) fossil(i % 3 == 0 ? 1 : i % 3 == 1 ? 3 : 0, (int)p.x, (int)p.y, s); }
    decorate(s);
}

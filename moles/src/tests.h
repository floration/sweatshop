#pragma once
// Developer self-test (moles.exe --test): no window, no sound. Returns the number of failures.
static int g_fails;
static void expect(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static int g_off, g_pics; static u32 g_used;   // pixels that are none of the 22 colors, pictures looked at, colors seen
static void offPalette() { g_pics++; for (u32 c : FB) { int k = 0; while (k < 22 && PALETTE[k] != c) k++; if (k == 22) g_off++; else g_used |= 1u << k; } }
static void snapCam(float x, float y) { g_camX = tclamp(x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(y - H / 2, -200.f, (float)WH - H); }
static void shot(const char* name) { g_shake = 0; drawWorld(g_tick / 60.f); drawHud(); drawCursor(fl(g_mx) - g_scrX, fl(g_my) - g_scrY); offPalette(); writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, W, H, 2); }
static double nowUs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1e6 / f.QuadPart; }
static Input aimAt(float x, float y) { Input in; in.tx = x; in.ty = y; return in; }
static int count(const Mask& m) { int n = 0; for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) n += popc(m.r[y][w]); return n; }

// puts the mole in the earth beside a cave, outside its wall; returns the direction to dig (0: no room)
static int beside(const Cave& c) {
    for (int side = -1; side <= 1; side += 2) {
        float x = c.d[0].x, y = c.d[0].y; while (x > 60 && x < WW - 60 && g_fog.countBox(fl(x) - 8, fl(y) - 12, 17, 25)) x += side; x += side * 14;
        if (x < 60 || x > WW - 60 || g_hard.countBox(fl(x) - 24, fl(y) - 12, 49, 25)) continue;
        respawn(); carveDisc(x, y, 9); g_me.x = x; g_me.y = y; return -side;
    }
    return 0;
}

// can a 13x13 box slide from the middle of a cave to right beside the mole?
static bool wayOut(const Cave& c) {
    static u8 seen[WHMAX][WW0]; memset(seen, 0, sizeof seen); std::vector<int> q; int x = fl(c.d[0].x), y = fl(c.d[0].y); if (boxHit(x, y, 6, 6)) return false; q.push_back(y * WW + x); seen[y][x] = 1;
    for (size_t i = 0; i < q.size(); i++) {
        x = q[i] % WW; y = q[i] / WW; if (dist((float)x, (float)y, g_me.x, g_me.y) < 4) return true;
        for (int s = 0; s < 4; s++) { int u = x + (s == 0) - (s == 1), v = y + (s == 2) - (s == 3); if (u < 8 || v < 8 || u >= WW - 8 || v >= WH - 8 || seen[v][u] || boxHit(u, v, 6, 6)) continue; seen[v][u] = 1; q.push_back(v * WW + u); }
    }
    return false;
}

// ---- theme 1 ----
static int g_offB; static bool g_strict = true;
// strict: every pixel must come from the palette of the layer it lies in, or from the HUD's, or be one of the spider's own
static void shotB(const char* name, bool hud = true, int scale = 2) {
    g_shake = 0; drawWorld(g_tick / 60.f); auto in = [](u32 c, int z) { for (int i = 0; i < 8; i++) if (((i < 4 ? ACCENT[z][i] : 0) & 0xFFFFFF) == c || (PAL8[z][i] & 0xFFFFFF) == c) return c != 0; for (u32 s : SPIDER_PAL) if (s == c) return true; for (u32 s : ACID_PAL) if (s == c) return true; if (g_isles) for (int i = 0; i < 10; i++) if (SKYCOL[g_isleTint][i] == c) return true; if (g_isles) for (auto& p : HUE_PAL) for (u32 s : p) if (s == c) return true; return false; };
    int was = g_offB; u32 odd = 0; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { u32 c = FB[y * W + x]; if (c >> 24 || !in(c, zoneAt(x + g_scrX, y + g_scrY))) { g_offB++; odd = c; } } if (g_offB > was) LOG("%s: %d pixels in colors that aren't in the palettes, such as %08x", name, g_offB - was, odd);
    if (hud) { drawHud(); drawCursor(fl(g_mx) - g_scrX, fl(g_my) - g_scrY); paintRest(hudZone()); for (u32 c : FB) if (c >> 24) g_offB++; } writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, W, H, scale);
}
// the ice cavern: pictures from many places, every frozen thing up close, and whether a strip ends inside the picture ("ice" in obj\autotest)
static void iceTests() {
    double a = nowUs(); makeIce(); LOG("ice cavern made in %.0f ms", (nowUs() - a) / 1000); int gap = 0; for (int l = 0; l < ICEL; l++) { for (int x = 0; x < SKP; x++) gap += g_ice[l].get(x, 0) == 255 || g_ice[l].get(x, ICE_SIZE[l] - 1) == 255; for (int cy : { -200, 56 }) { float y = ICE_Y[l] - cy * ICE_V[l]; if (y > 0 || y + ICE_SIZE[l] < H) { gap++; LOG("strip %d goes from %.0f to %.0f", l, y, y + ICE_SIZE[l]); } } } expect(!gap, "the cave is closed above and below");
    for (int k = 0; k < 8; k++) { drawSkyC(k * 690, k == 7 ? -200 : (int)lerpf(-200, 56, k % 3 * .5f), 20 + k * 8.f, 2, true); int bad = 0; for (u32 c : FB) { bool in = false; for (u32 s : ICE_PAL) in |= s == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/86_ice%d.png", k).c_str(), 0, 0, W, H, 2); }
    for (int k = 0; k < 2; k++) { drawSkyC(2800 + k * 90, -40, 41 + k * 2.5f, 2, true); writePNG(fmt("test_results/86_shadow%d.png", k).c_str(), 0, 0, W, H, 2); }
    for (int part = 0; part < 3; part++) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int v = g_ice[2].get(x + part * 427, y + 20); FB[y * W + x] = ICE_PAL[v == 255 ? 3 : v]; } writePNG(fmt("test_results/87_frozen%d.png", part).c_str(), 0, 80, W, 270, 3); }
    for (int k = 1; k < TINTS; k++) { drawSkyC(300 + k * 200, -40, 30, k % SKIES, true, (k + 2) % TINTS); writePNG(fmt("test_results/86_tint%d.png", k).c_str(), 0, 0, W, H, 1); }
    a = nowUs(); for (int i = 0; i < 50; i++) drawSkyC(i * 20, 0, i * .1f, 2, true); LOG("drawing the ice cavern: %.2f ms", (nowUs() - a) / 50000);
}
// the sky: its strips one by one, then both skies from several places ("sky" in obj\autotest)
static void skyTests() {
    if (g_madeMap < 0 && !g_surf[9]) newGame(4); double a = nowUs(); drawSky(300, -140, 0); LOG("sky made in %.0f ms", (nowUs() - a) / 1000); const Strip* S[4] = { &g_streaks, &g_bankA, &g_bankB, &g_shelf };
    for (int n = 0; n < 4; n++) for (int part = 0; part < 2; part++) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int v = S[n]->get(x + part * W, y); FB[y * W + x] = v == 255 ? SKY_PAL[y < 130 ? 2 : 5] : SKY_PAL[v]; } writePNG(fmt("test_results/84_strip%d_%d.png", n, part).c_str(), 0, 0, W, S[n]->h, 2); }
    for (int k = 0; k < 3; k++) { drawSky(120 + k * 420, k == 1 ? 40 : -140, k * 40.f); int bad = 0; for (u32 c : FB) { bool in = false; for (u32 s : SKY_PAL) in |= s == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/83_sky%d.png", k).c_str(), 0, 0, W, H, 2); }
    for (int k = 0; k < 6; k++) { drawSkyC(k * 430, (int)lerpf(-200, 56, (k / 2) * .4f), 8 + k * 5.5f, k & 1, true); writePNG(fmt("test_results/85_sky%d.png", k).c_str(), 0, 0, W, H, 2); }
    iceTests();
    a = nowUs(); for (int i = 0; i < 50; i++) drawSky(i * 20, 40, i * .1f); LOG("drawing the sky: %.2f ms", (nowUs() - a) / 50000);
}
// the light of the sky on the graves: pictures along the whole hill, and whether it comes from where the moon is
static void lightTests() {
    newGame(4); g_me.dead = true; for (int k = 0; k < 3; k++) { snapCam(420.f + k * 560, 300); shotB(fmt("75_surface%d", k).c_str(), false); static u32 keep[H * W]; memcpy(keep, FB, sizeof keep);
        for (int n = 0; n < 2; n++) { for (int y = 0; y < 180; y++) for (int x = 0; x < 320; x++) FB[y * W + x] = keep[(y + 25) * W + x + n * 320]; writePNG(fmt("test_results/96_light%d.png", k * 2 + n).c_str(), 0, 0, 320, 180, 4); } }
    for (int k = 0; k < 2; k++) { drawSky(k ? 0 : 1200, 60, 0); writePNG(fmt("test_results/97_church%d.png", k).c_str(), k ? 10 : 310, 70, 320, 200, 4); drawSky(400 + k * 900, 60, 20); writePNG(fmt("test_results/97_cliffs%d.png", k).c_str(), 0, 0, W, H, 2); }
    // other graveyards: nothing may grow out of anything else
    { int bad = 0, all = 0, n = 0; static u32 sheet[H * W]; for (int m = 0; m < 4; m++) { newGame(5 + m * 3); g_me.dead = true; all += (int)g_stand.size(); for (size_t a = 0; a < g_stand.size(); a++) for (size_t b = a + 1; b < g_stand.size(); b++) bad += !standsClear(g_stand[a], g_stand[b]);
        for (int k = 0; k < 3; k++, n++) { int x = k * 640, top = 999; for (int i = 0; i < W; i++) top = tmin(top, g_surf[x + i]); g_camX = (float)x; g_camY = top - 75.f; g_shake = 0; drawWorld(0); memcpy(sheet + (n & 1) * 180 * W, FB, 180 * W * 4); if (n & 1) { memcpy(FB, sheet, sizeof sheet); writePNG(fmt("test_results/98_graves%d.png", n / 2).c_str(), 0, 0, W, H, 2); } } }
      LOG("%d things on four hills, %d of them in each other", all, bad); expect(!bad && all > 60, "nothing grows out of anything else"); newGame(4); g_me.dead = true; }
    // one tall stone, seen with the moon to its right and then to its left: the pale side has to change
    int px = 0; for (int x : g_plants) if (x > 700 && x < 1200 && !px) px = x; int side[2][2] = {}; for (int s = 0; s < 2; s++) { g_camX = px - (s ? 600.f : 60.f); g_camY = g_surf[px] - 220.f; drawWorld(0); int cx = px - g_scrX; for (int y = 0; y < H; y++) for (int x = cx - 40; x <= cx + 39; x++) { int wx = x + g_scrX, wy = y + g_scrY; if (wx < 1 || x < 0 || x >= W || wy >= g_surf[wx] || !g_solid.get(wx, wy)) continue; u32 c = FB[y * W + x]; if (c != SPIDER_PAL[0] && c != SPIDER_PAL[1] && c != SPIDER_PAL[2]) continue; if (!g_solid.get(wx - 1, wy)) side[s][0]++; if (!g_solid.get(wx + 1, wy)) side[s][1]++; } }
    LOG("pale edge pixels, left and right: %d %d with the moon on the right, %d %d with it on the left", side[0][0], side[0][1], side[1][0], side[1][1]); expect(side[0][1] > side[0][0] && side[1][0] > side[1][1], "the rim light is on the side of the moon");
    snapCam(980, 300); double a = nowUs(); for (int i = 0; i < 50; i++) { drawSky(g_scrX, g_scrY, 0); readSky(); } double b = nowUs(); for (int i = 0; i < 50; i++) { drawSky(g_scrX, g_scrY, 0); } double c = nowUs(); for (int i = 0; i < 50; i++) moonlight(g_scrX, g_scrY); LOG("lighting the graves: %.2f ms", ((b - a) - (c - b) + (nowUs() - c)) / 50000); g_me.dead = false;
}
#include "acidtest.h"
#include "isletest.h"
#include "edittest.h"
static void spiderTests() {
    LOG("---- theme: skull spider ----"); g_theme = 1; g_seeAll = false; double t = nowUs(); newGame(4); double gen = (nowUs() - t) / 1000;
    LOG("map of %d x %d made in %.0f ms: %d caves, %d enemies, %d coffins, %d souls", WW, WH, gen, (int)g_caves.size(), (int)g_en.size(), (int)g_crates.size(), (int)g_grubs.size());
    { int per[ZONES] = {}, soil[ZONES] = {}; for (auto& c : g_caves) per[zoneHere(c.d[0].x, c.d[0].y)]++; for (int y = 400; y < WH; y += 7) for (int x = 0; x < WW; x += 7) if (g_lay[y][x] >= L_DEEP && g_lay[y][x] < L_DEEP + ZONES) { if (g_lay[y][x] - L_DEEP != zoneAt(x, y)) soil[0] = -999999; soil[g_lay[y][x] - L_DEEP]++; }
      std::string s; bool ok = true; for (int z = 0; z < ZONES; z++) { s += fmt(" %d", per[z]); ok &= per[z] >= 3 && soil[z] > 0; } LOG("caves per layer:%s", s.c_str()); expect(ok, "ten layers in order, each with caves"); }
    expect(!openCaves() && WH == 8192, "all of them sealed");
    skyTests();
    snapCam(g_me.x, g_me.y); shotB("70_start"); t = nowUs(); for (int i = 0; i < 50; i++) { drawWorld(i * 0.1f); drawHud(); paintRest(hudZone()); } LOG("drawing a frame: %.2f ms", (nowUs() - t) / 50000);
    // walk, then dig all the way from the surface to the bottom, taking a picture in every layer
    for (int i = 0; i < 50; i++) { Input k = aimAt(g_me.x + 60, g_me.y); k.mx = 1; tickGame(k); } snapCam(g_me.x, g_me.y); shotB("71_walk");
    // the way: distances to the last layer over a grid of 4 pixels, only where the body fits between the rocks
    const int GW = WW / 4, GH = WH / 4; std::vector<int> way(GW * GH, -1), q; for (int x = 8; x < GW - 8; x++) { int c = 7700 / 4 * GW + x; if (!bodyHit(x * 4, 7700, g_hard)) { way[c] = 0; q.push_back(c); } }
    for (size_t h = 0; h < q.size(); h++) { static const int DX[4] = { 1, -1, 0, 0 }, DY[4] = { 0, 0, 1, -1 }; int x = q[h] % GW, y = q[h] / GW; for (int d = 0; d < 4; d++) { int a = x + DX[d], b = y + DY[d]; if (a < 8 || a >= GW - 8 || b < 8 || b >= GH - 8 || way[b * GW + a] >= 0 || bodyHit(a * 4, b * 4, g_hard)) continue; way[b * GW + a] = way[q[h]] + 1; q.push_back(b * GW + a); } }
    { int top = 0, open = 0; for (int x = 100; x < WW - 100; x += 20) { int y = (g_surf[x] - 12) / 4; top++; open += way[y * GW + x / 4] >= 0; } LOG("rock leaves a way to the last layer from %d of %d places on the surface", open, top); expect(open > top * 9 / 10, "no layer is shut off by rock"); }
    { int hops = 0, best = 1 << 30, since = 0, i = 0; double worst = 0, sum = 0; for (; i < 14000 && g_deepest < ZONES - 1; i++) {
          int cx = tclamp(fl(g_me.x + 2) / 4, 9, GW - 10), cy = tclamp(fl(g_me.y + 2) / 4, 9, GH - 10), bx = cx, by = cy; for (int j = -2; j <= 2; j++) for (int l = -2; l <= 2; l++) { int v = way[(cy + j) * GW + cx + l], w = way[by * GW + bx]; if (v >= 0 && (w < 0 || (abs(j) + abs(l) < abs(by - cy) + abs(bx - cx)))) { bx = cx + l; by = cy + j; } }
          for (int n = 0; n < 5; n++) { int v = way[by * GW + bx]; if (v <= 0) break; if (way[(by + 1) * GW + bx] == v - 1) by++; else if (way[by * GW + bx + 1] == v - 1) bx++; else if (way[by * GW + bx - 1] == v - 1) bx--; else by--; }
          g_me.hp = 100; Input k = aimAt(bx * 4.f, by * 4.f + 1); k.dig = true; int v0 = way[cy * GW + cx]; if (v0 >= 0 && v0 < best) { best = v0; since = i; }
          if (i - since > 60 && (i - since) % 120 < 70) { k.dig = false; k.mx = bx * 4 < g_me.x ? -1 : 1; k.jump = g_me.ground; hops += k.jump; } double a = nowUs(); tickGame(k); a = nowUs() - a; worst = tmax(worst, a); sum += a; }
      if (g_deepest < ZONES - 1) { snapCam(g_me.x, g_me.y); shotB("78_stuck"); g_seeAll = true; shotB("78_stuck_all"); g_seeAll = false; int fx = fl(g_me.x), fy = fl(g_me.y); LOG("stuck at %d %d, aim %.2f, way %d, ground %d, knock %d, dead %d, rope %d, earth near %d, rock near %d", fx, fy, g_aim, way[fy / 4 * GW + fx / 4], (int)g_me.ground, (int)g_me.knock, (int)g_me.dead, (int)g_rope.on, g_solid.countBox(fx - 10, fy - 10, 21, 21), g_hard.countBox(fx - 10, fy - 10, 21, 21)); }
      LOG("dug to %s, %d of %d pixels down, in %.0f s; a tick takes %.2f ms, at worst %.1f", ZONE_NAME[g_deepest], fl(g_me.y), WH, i / 60.f, sum / i / 1000, worst / 1000); expect(g_deepest == ZONES - 1, "can be dug to the last layer"); LOG("%d hops on the way", hops); }
    for (int z = 0; z < ZONES; z++) {   // a cave broken into in every layer
        newGame(4); int c = -1, dir = 0; for (size_t i = 0; i < g_caves.size() && !dir; i++) { float y = g_caves[i].d[0].y; if (fabsf(y - (ZONE_TOP + z * ZONE_H + ZONE_H * .5f)) > ZONE_H * .35f) continue; c = (int)i; dir = beside(g_caves[i]); }
        if (!dir) { LOG("  no cave to dig into in layer %d", z); continue; } g_deepest = zoneHere(g_me.x, g_me.y); g_me.x -= dir * 0; int open = -1; for (int i = 0; i < 400 && (open < 0 || i < open + 40); i++) { Input k = aimAt(g_me.x + dir * 60, g_me.y); k.dig = open < 0; tickGame(k); if (open < 0 && g_caves[c].found) open = i; }
        expect(open >= 0 && wayOut(g_caves[c]), "a cave opens in this layer"); g_msgT = 0; snapCam(g_me.x + dir * 60, g_me.y); shotB(fmt("72_layer%d", z).c_str());
    }
    // the size of the caves, and whether everybody stands on something
    { newGame(4); double open = 0, wide = 0, tall = 0; for (auto& c : g_caves) { wide += c.x1 - c.x0; tall += c.y1 - c.y0; } open = count(g_fog); size_t nc = g_caves.size(); LOG("%d caves, on average %.0f x %.0f pixels, %.0f of them open; %.1f humans each", (int)nc, wide / nc, tall / nc, open / nc, (double)g_en.size() / nc);
      int bad = 0; int who[3] = {}, jets[2] = {}, home = 0; for (auto& e : g_en) { who[e.kind - ENEMIES]++; home += e.hut > 0; if (e.jet) jets[e.kind == E_GUNNER]++; } LOG("%d rocketeers, %d grenadiers, %d machine gunners; jetpacks on %d with rockets and %d with machine guns; %d at home in %d huts", who[0], who[1], who[2], jets[0], jets[1], home, (int)g_huts.size()); expect(who[2] && jets[0] && jets[1] && home && g_huts.size() >= nc, "gunners, both kinds of jetpack and huts");
      for (auto& e : g_en) if (!e.hut) bad += boxHit(fl(e.x), fl(e.y), 1, 2) || !boxHit(fl(e.x), fl(e.y) + 1, 1, 2) || !g_fog.get(fl(e.x), fl(e.y)); expect(!bad && wide / nc > 300, "big caves, every human on its feet in one"); }
    // caves of every depth against a spider that just stands there, and one that shoots what flies at it first and then whoever is nearest
    for (int fight = 0; fight < 2; fight++) for (int z = 0; z < ZONES; z += 3) {
        int runs = 0, won = 0, died = 0, left = 0, had = 0, swat = 0, most = 0; float hp = 0, secs = 0, slow = 0; int nshots = 0; bool pic = false; double worst = 0; newGame(4); std::vector<int> in; for (size_t i = 0; i < g_caves.size(); i++) if (zoneHere(g_caves[i].d[0].x, g_caves[i].d[0].y) == z) in.push_back((int)i);
        for (int c : in) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; int open = -1, i = 0; had += g_caves[c].left;
            for (; i < 3600 && !g_me.dead && g_caves[c].left; i++) {
                Input k = aimAt(g_me.x + dir * 60, g_me.y); if (open < 0) { k.dig = true; if (g_caves[c].found) open = i; }
                else if (fight) {
                    float bd = 60; bool any = false; for (auto& s : g_shots) if (s.kind != SH_BULLET) { float d = dist(s.x, s.y, g_me.x, g_me.y); if (d < bd) { bd = d; k = aimAt(s.x + s.vx * 2, s.y + s.vy * 2); any = true; } }
                    if (!any) { bd = 220; for (auto& e : g_en) if (e.cave == c) { float d = dist(e.x, e.y, g_me.x, g_me.y); if (d < bd && pathClear(g_me.x, g_me.y, e.x, e.y - 1)) { bd = d; k = aimAt(e.x, e.y); any = true; } } }
                    k.fire = any; if (!any) { float bx = 1e9f; for (auto& e : g_en) if (e.cave == c && fabsf(e.x - g_me.x) < bx) { bx = fabsf(e.x - g_me.x); k = aimAt(e.x, e.y); k.mx = e.x > g_me.x ? 1 : -1; k.jump = i % 50 == 0; k.dig = i % 200 > 120; } }
                }
                double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); most = tmax(most, (int)g_shots.size()); for (auto& s : g_shots) if (!s.kind) { slow += dist(0, 0, s.vx, s.vy); nshots++; }
                int close = 0; for (auto& s : g_shots) close += s.age > 30 && fabsf(s.x - g_me.x - dir * 60) < 90 && fabsf(s.y - g_me.y) < 50; if (!pic && !fight && close > 3) { pic = true; snapCam(g_me.x + dir * 60, g_me.y); g_msgT = 0; shotB(fmt("80_fight%d", z).c_str()); { static u32 crop[H * W]; memcpy(crop, FB, sizeof crop); for (int y = 0; y < 110; y++) for (int x = 0; x < 190; x++) FB[y * W + x] = crop[(y + 125) * W + x + 225]; writePNG(fmt("test_results/80_fight%d_close.png", z).c_str(), 0, 0, 190, 110, 6); } }
            }
            runs++; died += g_me.dead; won += !g_caves[c].left; left += g_caves[c].left; hp += g_me.hp; secs += i / 60.f; swat += g_swats;
        }
        if (runs) LOG("layer %d, spider %s: %d caves, cleared %d, died in %d, %d of %d humans left, %.0f hp and %.0f s on average, %d shot down, at most %d in the air, rockets %.2f a tick, slowest tick %.1f ms", z, fight ? "fighting" : "standing", runs, won, died, left, had, hp / runs, secs / runs, swat, most, slow / tmax(1, nshots), worst / 1000);
        if (fight) expect(swat > 0 && died * 2 <= runs, "their shots can be shot down and a spider that fights mostly lives"); else expect(hp / tmax(1, runs) < HP_MAX * .8f, "they really attack");
    }
    { newGame(4); size_t before = g_grubs.size(); for (auto& e : g_en) hurtEnemy(e, 99, 0, 0); expect(!before && g_grubs.empty(), "no health in the ground, and humans drop nothing"); }
    // huts: shot to pieces, blown up, stepped on; whoever was inside is out or dead afterwards
    { int ok = 0, tried = 0, shots = 0; for (int k = 0; k < 3; k++) for (int i = 0; i < 12; i++) {
          newGame(4); int id = i * 19 + k; Hut& h = g_huts[id]; Cave& c = g_caves[g_caveId[fl(h.y)][fl(h.x)]]; c.lift = 1; for (int t = 0; t < 25; t++) dissolveFog(); tried++; auto inside = [&] { int n = 0; for (auto& e : g_en) n += e.hut == id + 1 && e.hp > 0; return n; }; int before = inside();
          if (k == 0) for (int t = 0; t < 40 && h.hp > 0; t++) { hitHut(h.x, h.y, 1); shots++; } else if (k == 1) blast(h.x + 20, h.y, 28, 46, 1); else { g_me.x = h.x; g_me.y = h.y; tickGame(aimAt(h.x + 50, h.y)); } ok += before == 4 && h.hp <= 0 && !inside(); }
      LOG("huts: %d of %d broken with everybody out, %d nails for one", ok, tried, shots / 12); expect(ok == tried, "huts can be shot, blown up and trampled");
      newGame(4); int id = 5; Hut& h = g_huts[id]; Cave& c = g_caves[g_caveId[fl(h.y)][fl(h.x)]]; c.lift = 1; for (int t = 0; t < 25; t++) dissolveFog(); g_me.x = h.x + 60; g_me.y = h.y - 30; int first = -1, last = -1, n = 4; for (int t = 0; t < 500; t++) { g_me.hp = 100; g_me.x = h.x + 60; g_me.y = h.y - 30; tickGame(aimAt(g_me.x + 50, g_me.y)); int now = 0; for (auto& e : g_en) now += e.hut == id + 1; if (now < n) { if (first < 0) first = t; last = t; n = now; } }
      LOG("people leave a hut between %.1f and %.1f s, %d stay", first / 60.f, last / 60.f, n); expect(!n && last > first + 60, "they come running out one after the other"); }
    // one rocket and one grenade: how they fly
    { newGame(4); g_en.clear(); g_me.x = 960; g_me.y = (float)g_surf[960] - 40; for (int i = 0; i < 200; i++) tickGame(aimAt(g_me.x + 50, g_me.y)); Enemy e = {}; e.x = g_me.x - 110; e.y = g_me.y - 60; e.face = 1; float hp = (float)g_me.hp; static u32 path[H * W]; snapCam(g_me.x, g_me.y); drawWorld(0); memcpy(path, FB, sizeof path); int sx = g_scrX, sy = g_scrY; for (int k = 0; k < 4; k++) fireRocket(e); throwGrenade(e); int i = 0; for (; i < 700 && g_shots.size(); i++) { tickGame(aimAt(g_me.x + 50, g_me.y)); for (auto& s : g_shots) { int x = fl(s.x) - sx, y = fl(s.y) - sy; if (x >= 0 && y >= 0 && x < W && y < H) path[y * W + x] = s.kind ? 0xFFFFFF & PAL8[9][6] : 0xFFFFFF; } } memcpy(FB, path, sizeof FB); writePNG("test_results/81_paths.png", 0, 0, W, H, 2); LOG("four rockets and a grenade from 125 pixels away: over after %.1f s, %d hp lost", i / 60.f, (int)hp - g_me.hp); }
    // the seam between two layers
    newGame(4); g_me.x = 960; g_me.y = (float)(ZONE_TOP + 4 * ZONE_H - 60); carveDisc(g_me.x, g_me.y, 9); for (int i = 0; i < 80; i++) { Input k = aimAt(g_me.x + 30, g_me.y + 50); k.dig = true; tickGame(k); } snapCam(g_me.x, g_me.y); shotB("73_seam");
    // the whole map at a fifth of its size, in three strips
    g_seeAll = true; { static u32 big[H * W]; memset(big, 0, sizeof big); const int S = 8; for (int cy = 0; cy + H <= WH; cy += H) for (int cx = 0; cx + W <= WW; cx += W) { if (cy < 400) drawSky(cx, cy, 0); drawGround(cx, cy, 0); paintWorld(cx, cy); for (int y = 0; y < H; y += S) for (int x = 0; x < W; x += S) { int gy = (cy + y) / S, col = gy / 344, X = col * 214 + (cx + x) / S * 200 / 240, Y = gy % 344 + 8; if (X < W && Y < H) big[Y * W + X] = FB[y * W + x]; } } memcpy(FB, big, sizeof FB); writePNG("test_results/74_map.png", 0, 0, W, H, 2); }
    // every tomb and skull up close
    { rectFill(0, 0, W, H, TK(1)); auto show = [](const Relief& r, int x, int y, int top) { for (int j = 0; j < r.h; j++) for (int i = 0; i < r.w; i++) if (r.at(i, j) >= 0) pset(x + i, y + j, TK(relicShade(r.at(i, j), x + i, y + j, top, .05f))); }; for (int i = 0; i < TOMBS * 2; i++) show(g_tomb[i], i % 6 * 72, i / 6 * 98, i / 2 == T_HAND ? 6 : 5); int x = 0; for (auto& r : g_big) { show(r, x, 190, 6); x += r.w - 24; } x = 0; for (int i = 0; i < SKULLS; i++) { show(g_skull[i], x, 305, 6); x += g_skull[i].w - 4; } paintRest(0); writePNG("test_results/89_relics.png", 0, 0, 460, H, 4); }
    for (int z = 0; z < ZONES; z++) { snapCam(900, ZONE_TOP + (z + .5f) * ZONE_H); g_me.dead = true; shotB(fmt("86_soil%d", z).c_str(), false); if (z == 1) writePNG("test_results/90_skulls2.png", 210, 105, 130, 75, 6); if (z == 4) writePNG("test_results/90_skulls3.png", 375, 85, 160, 75, 6); g_me.dead = false; }   // the soil of every layer without its fog
    // the edge of a rock in every layer, and nothing but rock may wear the accent colors
    { static u32 sheet[H * W]; for (int z = 0; z < ZONES; z++) { uint32_t r = 99 + z; int best = -1, bx = 960, by = 0; for (int t = 0; t < 3000; t++) { int x = (int)frange(r, 330, WW - 330.f), y = (int)(ZONE_TOP + (z + frange(r, .25f, .75f)) * ZONE_H), n = g_hard.countBox(x - 32, y - 45, 64, 90) + g_solid.countBox(x - 60, y - 88, 120, 176) / 8; if (n > best) { best = n; bx = x; by = y; } } snapCam((float)bx, (float)by);
        g_me.dead = true; shotB("91_tmp", false); g_me.dead = false; for (int y = 0; y < 180; y++) for (int x = 0; x < 128; x++) sheet[(z / 5 * 180 + y) * W + z % 5 * 128 + x] = FB[(y + 90) * W + x + 256]; } memcpy(FB, sheet, sizeof sheet); writePNG("test_results/92_rock.png", 0, 0, W, H, 2);
      int wrong = 0, bare = 0; for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) if (g_solid.get(x, y)) { u32 c = g_col[y][x]; bool acc = c >> 24 == 0xFE && (c & 15) > 7, hard = g_hard.get(x, y); wrong += acc && !hard; bare += hard && g_lay[y][x] != L_ROCK_B; } LOG("accent colors on %d pixels that aren't rock, %d of rock without them", wrong, bare); expect(!wrong && !bare, "rock has the accent colors to itself"); }
    for (int k = 0; k < 3; k++) { snapCam(420.f + k * 560, 300); g_me.dead = true; shotB(fmt("75_surface%d", k).c_str(), false); if (k == 1) { writePNG("test_results/90_skulls0.png", 0, 45, 160, 90, 6); writePNG("test_results/90_skulls1.png", 470, 130, 170, 90, 6); } g_me.dead = false; }
    lightTests(); newGame(4);
    // one of each of the big horrors, three sheets
    for (int n = 0; n < 3; n++) { static u32 sheet[H * W]; memset(sheet, 0, sizeof sheet); for (int k = 0; k < DREADS; k++) { int skip = n * 5; const Spot* at = nullptr; for (auto& d : g_dread) if (d.kind == k && d.x > 330 && d.x < WW - 330 && g_solid.countBox((int)d.x - 32, (int)d.y - 24, 64, 48) > 2900 && skip-- >= 0) { at = &d; if (skip < 0) break; }
        if (!at) continue; snapCam(at->x, at->y); g_me.dead = true; shotB("91_tmp", false); g_me.dead = false; for (int y = 0; y < 180; y++) for (int x = 0; x < 160; x++) sheet[(k / 4 * 180 + y) * W + k % 4 * 160 + x] = FB[(y + 90) * W + x + 240]; } memcpy(FB, sheet, sizeof sheet); writePNG(fmt("test_results/91_dread%d.png", n).c_str(), 0, 0, W, H, 2); }
    // creatures, items and the spider up close
    for (int i = 0; i < W * H; i++) FB[i] = TK(1 + (i / W / 60) % 2);
    for (int k = 0; k < 5; k++) for (int f = 0; f < 6; f++) { g_tick = 8 + f * 4; Enemy e = {}; e.kind = k == 3 ? E_ROCKETEER : k == 4 ? E_GUNNER : ENEMIES + k; e.jet = k > 2; e.face = f > 3 ? -1 : 1; e.step = f * 1.f; e.state = f == 0 ? IDLE : f == 1 ? ALERT : HUNT; e.cool = f == 3 ? 0 : 99; e.burst = f == 3 || f == 5; e.t = 1; drawHuman(e, 14 + f * 14, 14 + k * 18); } drawCamp(130, 100, 1);
    for (int k = 0; k < 4; k++) { Hut h = {}; h.look = k; drawHut(h, 110 + k * 26, 36, 1, k != 2, false); } for (int k = 0; k < 7; k++) { Shot s = {}; s.kind = k < 4 ? SH_ROCKET : SH_BULLET; s.x = 108.f + k * 17; s.y = 70; s.vx = 1; s.age = k * 4 / 3 * 12 % 72 + k; for (int i = 0; i < Shot::TRAIL; i++) { s.tx[i] = s.x - i; s.ty[i] = s.y; } drawShot(s, 0, 0); }
    for (int f = 0; f < 5; f++) { float ft[16]; spiderPose(ft, f * 1.1f); drawSpider(22.f + f * 46, 146, f > 2 ? -1 : 1, f == 4 ? 0.6f : 0, ft, f == 3 ? 0.2f : -1, 2.4f, f == 1, false); }
    for (int w = 0; w < WEAPONS; w++) drawItem(w, 228.f, 14.f + w * 16, 0, 0); drawCrate(255, 20, false, 0); drawCrate(255, 46, true, 0); paintRest(9); writePNG("test_results/76_sheet.png", 0, 0, 280, 170, 5);
    // the spider in front of four layers: same colors everywhere. Standing, walking, digging, tilted, eyes out, hurt
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { static const int Z[4] = { 0, 2, 5, 9 }; FB[y * W + x] = PAL8[Z[tmin(y / 40, 3)]][x / 110 & 1 ? 3 : 1] & 0xFFFFFF; }
    for (int z = 0; z < 4; z++) for (int f = 0; f < 6; f++) { float ft[16]; spiderPose(ft, f == 1 ? 1.1f : 0); drawSpider(20.f + f * 37, 23.f + z * 40, f == 3 ? -1 : 1, f == 3 ? .6f : 0, ft, f == 2 ? .2f : -1, .8f, f == 4, f == 5); } writePNG("test_results/82_spider.png", 0, 0, 226, 160, 8);
    for (int k = 0; k < 4; k++) { g_mode = k == 3 ? M_HELP : M_TITLE; g_curX = 320; g_curY = 190; if (k == 3) drawWorld(0); drawMenu(k == 3 ? 0 : k * 23.f); paintRest(hudZone()); for (u32 c : FB) if (c >> 24) g_offB++; writePNG(fmt("test_results/77_title%d.png", k).c_str(), 0, 0, W, H, 2); }
    // the eyes: twelve directions, then flares; every weapon fires from a socket in the open, and never from inside the earth
    { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) FB[y * W + x] = PAL8[0][x / 60 & 1 ? 2 : 1] & 0xFFFFFF; for (int k = 0; k < 12; k++) { float ft[16], a = k * TAU / 12; spiderPose(ft, 0); drawSpider(30.f + k % 6 * 60, 28.f + k / 6 * 50, cosf(a) >= -.01f ? 1 : -1, 0, ft, -1, a, false, false); }
      for (int k = 0; k < 6; k++) { float ft[16]; spiderPose(ft, 0); g_kick[0] = k & 1 ? 0 : powf(.82f, (float)k); g_kick[1] = k > 2 ? 0 : powf(.82f, k * 2.f); drawSpider(30.f + k * 60, 128, k == 5 ? -1 : 1, k == 4 ? .6f : 0, ft, k == 4 ? .2f : -1, k == 5 ? 3.5f : -.35f, false, k == 3); } g_kick[0] = g_kick[1] = 0; writePNG("test_results/87_eyes.png", 0, 0, 360, 150, 5);
      bool tip = true, freeAir = true; int made = 0; for (int w = 0; w <= W_TNT; w++) for (int k = 0; k < 24; k++) { newGame(4); g_me.x = 960; g_me.y = (float)g_surf[960] - 70; float a = k * TAU / 24; g_wep = w; Input in = aimAt(g_me.x + cosf(a) * 90, g_me.y + sinf(a) * 90); g_mx = in.tx; g_my = in.ty; g_aim = a; if (w == W_ACID) continue; if (w == W_PEPPER) { pepper(); tip &= g_kick[0] == 1 && g_kick[1] == 1; continue; }
          float ex, ey; eyeAim(g_eye, ex, ey); g_kick[0] = g_kick[1] = 0; launch(w, .5f); const Proj& p = g_proj.back(); made++; tip &= dist(p.x, p.y, ex, ey) < 1; }
      for (int k = 0; k < 400; k++) { newGame(4 + (k == 200)); int c = k % 60; int dir = beside(g_caves[c]); if (!dir) continue; float a = k * .7f; g_aim = a; g_mx = g_me.x + cosf(a) * 80; g_my = g_me.y + sinf(a) * 80; launch(W_TURNIP, .5f); const Proj& p = g_proj.back(); freeAir &= !g_solid.get(fl(p.x), fl(p.y)); if (k > 60) k += 6; }
      LOG("%d shots fired from the eyes", made); expect(tip, "shots leave from an eye socket"); expect(freeAir, "an eye pressed into the earth doesn't shoot through it");
      newGame(4); for (int k = 0; k < 4; k++) { static const int WP[4] = { W_PEPPER, W_TURNIP, W_ROPE, W_ACORN }; newGame(4); g_wep = WP[k]; for (int i = 0; i < 40; i++) tickGame(aimAt(g_me.x + 70, g_me.y - 30)); if (k == 2) { carveDisc(g_me.x, g_me.y + 60, 50); } for (int i = 0; i < (k == 0 ? 2 : k == 1 ? 24 : 12); i++) { Input in = aimAt(g_me.x + 80, g_me.y + (k == 2 ? 60 : -20)); in.press = i == 0; in.fire = k == 0 || (k == 1 ? i < 18 : k == 3 || i == 0); tickGame(in); } snapCam(g_me.x, g_me.y); shotB(fmt("88_fire%d", k).c_str()); } }
    // the centipede: a sheet of it, then the real thing walking, digging, falling, hanging and shooting
    { g_hero = 1; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) FB[y * W + x] = PAL8[y / 60 == 1 ? 4 : 0][x / 107 & 1 ? 2 : 1] & 0xFFFFFF;
      for (int k = 0; k < 6; k++) { Crawler c; float x = k % 3 * 107 + (k == 3 ? 20.f : 86.f), y = k / 3 * 60 + 34.f; int f = k == 3 ? -1 : 1; c.walk = k * 4.f; c.gait = k > 0; for (int i = 0; i < SEGS; i++) c.s[i] = { x - f * i * SEG * .98f, y + (k == 2 ? sinf(i * .5f) * 7 : 0), 0, 0, 0, -1, f }; static const float A[6] = { 0, -.5f, .6f, PI, -1.2f, 0 }; drawCentipede(c, 0, 0, false, A[k], k == 1 ? 1.f : k == 4 ? .5f : 0, k == 1 ? .9f : 0, k == 4, k == 5, k * .7f); }
      writePNG("test_results/93_centipede.png", 0, 0, 321, 120, 5);
      auto close = [&](int n) { snapCam(g_me.x, g_me.y); g_msgT = 0; shotB(fmt("94_crawl%d", n).c_str()); static u32 crop[H * W]; memcpy(crop, FB, sizeof crop); for (int y = 0; y < 110; y++) for (int x = 0; x < 190; x++) FB[y * W + x] = crop[(y + 125) * W + x + 225]; writePNG(fmt("test_results/94_crawl%d_close.png", n).c_str(), 0, 0, 190, 110, 6); };
      int far_ = 0, in = 0, all = 0; double worst = 0; auto run = [&](int n, auto f) { for (int i = 0; i < n; i++) { double a = nowUs(); g_me.hp = 100; tickGame(f(i)); worst = tmax(worst, nowUs() - a); for (int q = 1; q < SEGS; q++) { Seg &s = g_body.s[q], &p = g_body.s[q - 1]; far_ += dist(s.x, s.y, p.x, p.y) > SEG * 1.75f; in += g_solid.get(fl(s.x), fl(s.y)); all++; } } };
      newGame(4); close(0); run(110, [](int) { Input k = aimAt(g_me.x + 60, g_me.y - 10); k.mx = 1; return k; }); close(1); run(150, [](int i) { Input k = aimAt(g_me.x + 40, g_me.y + (i < 70 ? 60.f : i < 110 ? 0.f : -40.f)); k.dig = true; return k; }); close(2);
      run(200, [](int i) { Input k = aimAt(g_me.x - 40, g_me.y - 20); k.mx = i / 50 & 1 ? 1 : -1; k.jump = i % 40 == 0; return k; }); newGame(4); g_me.y += 260; for (int k = 0; k < 9; k++) carveDisc(g_me.x + (k % 3 - 1) * 50, g_me.y + (k / 3 - 1) * 50, 50); g_me.y -= 40; g_wep = W_ROPE; run(3, [](int) { return aimAt(g_me.x + 5, g_me.y - 60); }); run(110, [](int i) { Input k = aimAt(g_me.x + (i ? 70 : 5), g_me.y + (i ? 10.f : -60.f)); k.press = k.fire = i == 0; return k; }); expect(g_rope.on, "the centipede hangs from its web"); close(3);
      int c = -1, dir = 0; newGame(4); for (size_t i = 0; i < g_caves.size() && !dir; i++) if (zoneHere(g_caves[i].d[0].x, g_caves[i].d[0].y) == 2) { c = (int)i; dir = beside(g_caves[i]); } int open = -1; run(500, [&](int i) { Input k = aimAt(g_me.x + dir * 60, g_me.y); if (open < 0 && g_caves[c].found) open = i; k.dig = open < 0; if (open >= 0) { k.mx = dir; k.fire = i > open + 50; } return k; }); close(4);
      LOG("centipede: %d of %d segments too far from the next, %d inside the ground, slowest tick %.1f ms", far_, all, in, worst / 1000); expect(!far_ && in * 50 < all, "the centipede stays in one piece and out of the ground"); expect(open >= 0, "the centipede breaks into a cave");
      bool tip = true, freeAir = true; newGame(4); for (int w = W_TURNIP; w <= W_TNT; w++) for (int k = 0; k < 24; k++) { g_proj.clear(); g_me.x = 960; g_me.y = (float)g_surf[960] - 70; float a = k * TAU / 24, ex, ey; g_wep = w; g_mx = g_me.x + cosf(a) * 90; g_my = g_me.y + sinf(a) * 90; g_aim = a; mouthAt(g_me.x, g_me.y, a, ex, ey); launch(w, .5f); const Proj& p = g_proj.back(); tip &= dist(p.x, p.y, ex, ey) < 1 && p.vx * cosf(a) + p.vy * sinf(a) > 0; } expect(tip, "the centipede shoots from its mouth");
      for (int k = 0; k < 60; k++) { g_proj.clear(); if (!beside(g_caves[k])) continue; float a = k * .7f; g_aim = a; g_mx = g_me.x + cosf(a) * 80; g_my = g_me.y + sinf(a) * 80; launch(W_TURNIP, .5f); const Proj& p = g_proj.back(); freeAir &= !g_solid.get(fl(p.x), fl(p.y)); k += 6; } expect(freeAir, "and never through the earth");
      newGame(4); { Camp q = g_camps[0]; Cave& cv = g_caves[g_caveId[fl(q.y)][fl(q.x)]]; cv.lift = 1; for (int t = 0; t < 25; t++) dissolveFog(); Enemy* e = 0; for (auto& o : g_en) if (!o.hut && !o.jet && &g_caves[o.cave] == &cv) { e = &o; break; } bool crushed = false; if (e) { g_body.s[9].x = e->x; g_body.s[9].y = e->y; g_me.x = e->x + 45; g_me.y = e->y; tickHuman(*e); crushed = e->hp <= 0; } expect(crushed, "its body crushes people"); }
      // the character select: pictures of both, then clicks on the cards
      newGame(4); g_mode = M_TITLE; g_seeAll = true; for (int k = 0; k < 2; k++) { g_hero = k; g_curX = 320; g_curY = 330; drawMenu(1.3f + k); drawCursor(g_curX, g_curY); paintRest(hudZone()); for (u32 v : FB) if (v >> 24) g_offB++; writePNG(fmt("test_results/95_select%d.png", k).c_str(), 0, 0, W, H, 2); }
      bool pick = true; for (int k = 0; k < 4; k++) { g_curX = CARD_X[k & 1] + 50; g_curY = CARD_Y + 60; g_lmbHit = true; drawMenu(1); g_lmbHit = false; pick &= g_hero == (k & 1) && g_mode == M_TITLE; } expect(pick, "a click on a card picks the character"); g_hero = 0; g_seeAll = false; }
    // shots: corners on everything that explodes, all the way; none on bullets; every kind blinks
    { bool ok = true; for (int k = 0; k < SHOTS; k++) for (int age = 0; age < 600; age += 7) { rectFill(0, 0, 40, 40, TK(1)); Shot s = {}; s.kind = k; s.x = s.y = 20; s.age = age; s.life = 200; drawMark(s, 0, 0); int n = 0; for (int y = 0; y < 40; y++) for (int x = 0; x < 40; x++) n += FB[y * W + x] == TK(7); ok &= k == SH_BULLET ? n == 0 : n >= 8 && n <= 16; } expect(ok, "corners stay on rockets and grenades, none on bullets");
      for (int k = 0; k < SHOTS; k++) { int flips = 0; u32 was = 0; for (int a = 0; a < 600; a++) { Shot s = {}; s.kind = k; s.age = a; s.life = 200; u32 c = blinkColor(s); flips += a && c != was; was = c; } expect(abs(flips - (int)(g_blink[k].rate * 20)) <= 2, "a shot blinks at its rate"); }
      // the panel: picture, then a click on a swatch, a slider dragged, saved and read back, reset
      g_mode = M_DEV; g_curX = 320; g_curY = 340; g_lmb = g_lmbHit = false; snapCam(960, 300); for (int k = 0; k < 2; k++) { drawWorld(0); drawMenu(k ? 3.6f : .45f); drawCursor(g_curX, g_curY); paintRest(hudZone()); writePNG(fmt("test_results/85_dev%d.png", k).c_str(), 0, 0, W, H, 2); }
      auto click = [&](int x, int y) { g_curX = x; g_curY = y; g_lmb = g_lmbHit = true; drawMenu(1); g_lmbHit = false; }; auto let = [&] { g_lmb = false; drawMenu(1); };
      g_devPath = "test_results/dev.txt"; click(48 + 188 + 4 + 84 + 10, 46 + 120); let(); click(48 + 4 * 22 + 5, 282 + 16 + 5); let(); bool set = g_devShot == 1 && g_devSide == 1 && g_blink[1].b == RAW(0x0ce6f2); click(48 + 6 + 52, 46 + 141); g_curX = 48 + 6 + 300; drawMenu(1); let(); set &= g_blink[0].rate == RATE_MAX; Blink mine[SHOTS]; memcpy(mine, g_blink, sizeof mine);
      click(348 + 20, 320); let(); set &= !memcmp(g_blink, BLINK0, sizeof g_blink); memcpy(g_blink, mine, sizeof mine); devSave(); memcpy(g_blink, BLINK0, sizeof g_blink); devLoad(); expect(set && !memcmp(g_blink, mine, sizeof mine), "dev panel sets colors and rates, saves and loads them"); memcpy(g_blink, BLINK0, sizeof g_blink); g_devPath.clear(); g_mode = M_TITLE; }
    acidTests(); islesTests(); editTests(); LOG("%d pixels outside their layer's 8 colors", g_offB); expect(!g_offB, "every layer keeps to its palette");
    // and back
    g_theme = 0; g_seeAll = false; newGame(4); expect(WH == 1536 && g_caves.size() == 34 && !openCaves(), "switching back gives the mole its hill again");
}

static int runTests() {
    strcpy(g_logPath, "test_results/log.txt"); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    expect(g_theme == 1 && g_hero == 0, "the game starts as the skull spider"); g_theme = 0;   // the mole hill is tested first
    // "light" written in obj\autotest: only the light on the graves, which takes seconds instead of minutes
    if (FILE* f = fopen("obj/autotest", "rb")) { char s[8] = {}, rest[80] = {}; fread(s, 1, 5, f); fread(rest, 1, 79, f); fclose(f); if (!strncmp(s, "join ", 5)) { rest[strcspn(rest, "\r\n ")] = 0; g_theme = 1; newGame(4); joinTest(rest); LOG("%d failures (only joined a server)", g_fails); return g_fails; } if (!strncmp(s, "serve", 5)) { g_theme = 1; newGame(4); serverTest(); LOG("%d failures (only the server was tested)", g_fails); return g_fails; } if (!strncmp(s, "edit", 4)) { editTests(); expect(!g_offB && !g_off, "no color that isn't in the palettes"); LOG("%d failures (only the editor was tested)", g_fails); return g_fails; } if (!strncmp(s, "ice", 3)) { g_theme = 1; iceTests(); expect(!g_offB, "no color that isn't in the palette"); LOG("%d failures (only the ice cavern was drawn)", g_fails); return g_fails; } if (!strncmp(s, "sky", 3)) { g_theme = 1; skyTests(); LOG("%d failures (only the sky was drawn)", g_fails); return g_fails; } if (!strncmp(s, "isles", 5)) { islesTests(); expect(!g_offB && !g_off, "no color that isn't in the palettes"); LOG("%d failures (only the archipelago was tested)", g_fails); return g_fails; } if (!strncmp(s, "acid", 4)) { g_theme = 1; acidTests(); expect(!g_offB && !g_off, "no color that isn't in the palettes"); LOG("%d failures (only the acid was tested)", g_fails); return g_fails; } if (!strcmp(s, "light")) { g_theme = 1; lightTests(); expect(!g_offB, "no color that isn't in the palettes"); LOG("%d failures (only the light was tested)", g_fails); return g_fails; } }
    // the font: which characters it has, and every one of them big enough to read
    { std::string miss; int lo = 0; for (int c = 1; c < 95; c++) { if (!g_pf.has[c]) miss += (char)(c + 32); for (int y = 0; y < 32; y++) if (g_pf.rows[c][y]) lo = tmax(lo, y); }
      LOG("font: cell %d, capitals on rows %d-%d, lowest row %d, space %d wide, missing: %s", g_pf.h, g_pf.top, g_pf.base, lo, g_pf.adv[0], miss.empty() ? "none" : miss.c_str());
      expect(miss.empty() && g_pf.base - g_pf.top == 7, "font loaded, complete, capitals 8 pixels tall");
      for (int i = 0; i < W * H; i++) FB[i] = INK; const char* L[] = { "ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz", "0123456789 .,:;!?'\"()+-/%&", "Something lives in here...", "Dark patches in the ground are caves." }; for (int i = 0; i < 5; i++) text(8, 12 + i * 24, L[i], WHITE); writePNG("test_results/51_font.png", 0, 0, 320, 132, 4); }
    // the spider's font
    { g_theme = 1; bool all = true; int wide = 0; for (int c = 1; c < 95; c++) { bool any = false; for (u32 r : g_pf.rows[c]) any |= r != 0; all &= g_pf.has[c] && any; }
      for (int w = 0; w < WEAPONS; w++) wide = tmax(wide, textW(WNAME_B[w])); LOG("spider font: capitals %d tall, widest weapon name %d, title %d", g_pf.base - g_pf.top + 1, wide, textW("SPIDER", 6)); expect(all && textW("SPIDER", 6) < W, "spider font loaded and complete");
      for (int i = 0; i < W * H; i++) FB[i] = INK; text(4, 6, "ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789 .,:;!?'\"()+-/%&", WHITE); text(4, 26, "abcdefghijklmnopqrstuvwxyz", WHITE); textC(W / 2, 50, "How to play", YELLOW, 2); titleBars(W / 2, 90, "Paused", 3, 0); textC(W / 2, 150, "Dust to dust", PINK, 3); titleBars(W / 2, 210, "SPIDER", 6, 0);
      writePNG("test_results/52_font_spider.png", 0, 0, W, H, 2); g_theme = 0; }
    double t = nowUs(); newGame(4); LOG("map made in %.0f ms: %d caves, %d enemies, %d crates, %d worms", (nowUs() - t) / 1000, (int)g_caves.size(), (int)g_en.size(), (int)g_crates.size(), (int)g_grubs.size());
    // the bitmap operations against one-pixel-at-a-time versions
    static Mask ref; uint32_t s = 99; bool okDisc = true, okCap = true, okRead = true, okBody = true;
    for (int k = 0; k < 200; k++) {
        ref = g_solid; float x = frange(s, -20, WW + 20.f), y = frange(s, -20, WH + 20.f), r = frange(s, 1, 60), bx = x + frange(s, -90, 90), by = y + frange(s, -90, 90); int n = 0; bool cap = k & 1; if (cap) r *= 0.3f; else { bx = x; by = y; }
        for (int j = tmax(0, (int)(tmin(y, by) - r - 2)); j < tmin(WH, (int)(tmax(y, by) + r + 3)); j++) for (int i = tmax(0, (int)(tmin(x, bx) - r - 2)); i < tmin(WW, (int)(tmax(x, bx) + r + 3)); i++) {
            float dx = i - x, dy = j - y; if (cap) { float ex = bx - x, ey = by - y, u = sat((dx * ex + dy * ey) / tmax(1e-6f, ex * ex + ey * ey)); dx -= ex * u; dy -= ey * u; }
            float d = sqrtf(dx * dx + dy * dy); if (d <= r && ref.get(i, j) && !g_hard.get(i, j)) { ref.r[j][(i >> 6) + 1] &= ~(1ull << (i & 63)); n++; }
        }
        int got = cap ? carveCapsule(x, y, bx, by, r) : carveDisc(x, y, r), diff = 0; for (int j = 0; j < WH; j++) for (int w = 0; w < RW; w++) diff += popc(ref.r[j][w] ^ g_solid.r[j][w]);
        if (diff > 2 || abs(got - n) > 2) (cap ? okCap : okDisc) = false;   // a pixel exactly on the rim may round either way
    }
    for (int k = 0; k < 20000; k++) {
        int x = (int)frange(s, -80, WW + 20.f), y = (int)frange(s, -5, WH + 5.f); u64 v = g_solid.get64(x, y); int b = xrand(s) & 63; if ((v >> b & 1) != (u64)g_solid.get(x + b, y)) okRead = false;
        bool h = false; for (int j = 0; j < 13; j++) for (int i = -BODY_HALF[j]; i <= BODY_HALF[j]; i++) h |= g_solid.get(x + i, y - 6 + j); if (h != bodyHit(x, y)) okBody = false;
    }
    expect(okDisc, "disc carve matches per-pixel"); expect(okCap, "capsule carve matches per-pixel"); expect(okRead, "unaligned 64-pixel reads"); expect(okBody, "13x13 body collision");

    // sealed: on ten maps no cave opens by itself
    { int bad = 0, few = 99, en = 0; for (int g = 0; g < 10; g++) { newGame(50 + g * 13); bad += openCaves(); few = tmin(few, (int)g_caves.size()); en += (int)g_en.size(); } LOG("ten maps: at least %d caves, %d enemies on average", few, en / 10); expect(!bad, "caves stay fogged until opened"); expect(few >= 18, "enough caves"); }
    newGame(4); t = nowUs(); for (int i = 0; i < 1000; i++) openCaves(); LOG("looking for opened caves: %.0f us", (nowUs() - t) / 1000); t = nowUs(); for (int i = 0; i < 200; i++) buildFlow(); LOG("path field: %.0f us", (nowUs() - t) / 200);
    // the soil fog: hidden from the start except around the mole, and digging uncovers a small radius and nothing else
    // (without caves: opening one shows its walls too)
    { newGame(4); g_en.clear(); for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) { g_solid.r[y][w] |= g_fog.r[y][w]; g_fog.r[y][w] = g_hide.r[y][w] = 0; } int a = count(g_dark), near_ = 0, far_ = 0; Mask* was = new Mask(g_dark); float px = g_me.x, py = g_me.y; for (int i = 0; i < 160; i++) { Input k = aimAt(g_me.x + 4, g_me.y + 40); k.dig = true; tickGame(k); }
      for (int y = 0; y < WH; y++) for (int x = 0; x < WW; x++) { if (dist((float)x, (float)y, g_me.x, g_me.y) < SIGHT - SOFT - 1) near_ += g_dark.get(x, y); if (was->get(x, y) && !g_dark.get(x, y)) { float u = tclamp((y - py) / tmax(1.f, g_me.y - py), 0.f, 1.f); if (dist((float)x, (float)y, lerpf(px, g_me.x, u), lerpf(py, g_me.y, u)) > SIGHT + 24) far_++; } }
      delete was; LOG("soil fog: %d pixels hidden at the start, %d after digging, %d hidden beside the mole, %d uncovered far off", a, count(g_dark), near_, far_); expect(a > WW * WH / 2 && !near_ && !far_, "soil is hidden except around the mole"); newGame(4); }
    g_seeAll = true;
    { static u32 big[H * W]; memset(big, 0, sizeof big); for (int ty = 0; ty < 5; ty++) for (int tx = 0; tx < 3; tx++) { drawSky(tx * 640, ty * 360, 0); drawGround(tx * 640, ty * 360, 0); for (int y = 0; y < H; y += 5) for (int x = 0; x < W; x += 5) { int X = (tx * 640 + x) / 5, Y = (ty * 360 + y) / 5; if (Y < H) big[Y * W + X] = FB[y * W + x]; } } memcpy(FB, big, sizeof FB); writePNG("test_results/map.png", 0, 0, 384, 307, 3); }
    g_seeAll = false; snapCam(g_me.x, g_me.y); shot("01_start"); t = nowUs(); for (int i = 0; i < 50; i++) { drawWorld(i * 0.1f); drawHud(); } LOG("drawing a frame: %.2f ms", (nowUs() - t) / 50000);

    // idle: nobody moves on the mole while the caves are shut
    { for (int i = 0; i < 600; i++) tickGame(aimAt(g_me.x + 40, g_me.y)); int up = 0; for (auto& e : g_en) up += e.state != IDLE; expect(!up && g_me.hp == HP_MAX && !g_found, "everything sleeps while the caves are closed"); }
    // digging down from the surface with no time limit
    { float y0 = g_me.y; bool in = false; for (int i = 0; i < 160; i++) { Input k = aimAt(g_me.x + 10, g_me.y + 40); k.dig = true; tickGame(k); in |= bodyHit(fl(g_me.x), fl(g_me.y)); } LOG("dug %.0f down", g_me.y - y0); expect(g_me.y > y0 + 60 && !in, "claws dig"); snapCam(g_me.x, g_me.y); shot("02_dig"); }

    // tunnel toward every cave from out of range: it stays hidden until the mole's radius touches it, then all of it shows, still fogged
    {
        int tried = 0, felt = 0, whole = 0, kept = 0, pics = 0; float lo = 999, hi = 0; newGame(4); int nc = (int)g_caves.size(), start = 0; for (auto& c : g_caves) start += c.felt != 0; int same = count(g_fog) == count(g_hide);
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; Cave& cv = g_caves[c]; float x = g_me.x - dir * 56, y = g_me.y; if (x < 60 || x > WW - 60 || g_fog.countBox(fl(x) - 20, fl(y) - 20, 41, 41) || g_hard.countBox(fl(x) - 30, fl(y) - 12, 61, 25)) continue; carveDisc(x, y, 9); g_me.x = x; g_me.y = y;
            auto pixels = [&](const Mask& m) { int n = 0; for (int j = cv.y0; j <= cv.y1; j++) for (int i = cv.x0; i <= cv.x1; i++) n += m.get(i, j) && g_caveId[j][i] == c; return n; };
            auto away = [&] { float d = 999; for (int j = cv.y0; j <= cv.y1; j++) for (int i = cv.x0; i <= cv.x1; i++) if (g_fog.get(i, j) && g_caveId[j][i] == c) d = tmin(d, dist((float)i, (float)j, g_me.x, g_me.y)); return d; };
            if (away() < SIGHT + 2) continue; tried++; int fog = pixels(g_fog); bool pic = pics < 2; if (pic) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_a", pics).c_str()); }
            for (int i = 0; i < 200 && !cv.felt; i++) { Input k = aimAt(g_me.x + dir * 60, g_me.y); k.dig = true; tickGame(k); } if (!cv.felt) { LOG("  cave %d: never noticed", c); continue; } felt++; float d = away(); lo = tmin(lo, d); hi = tmax(hi, d);
            for (int i = 0; i < LIFT_TICKS; i++) { if (pic && i == 8) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_b", pics).c_str()); } tickGame(aimAt(g_me.x + dir * 60, g_me.y)); }
            whole += !pixels(g_hide); kept += pixels(g_fog) == fog && !cv.found; if (pic) { snapCam(x + dir * 90, y); shot(fmt("60_near%d_c", pics).c_str()); pics++; }
        }
        LOG("hidden caves: %d noticed at the start; dug up to %d, noticed %d at %.0f to %.0f pixels, all of it showing in %d, still fogged inside in %d", start, tried, felt, lo, hi, whole, kept);
        expect(same && !start, "every cave is hidden at the start"); expect(tried > 5 && felt == tried && lo > SIGHT - 6 && hi <= SIGHT, "a cave shows when the mole's radius touches it"); expect(whole == tried && kept == tried, "then all of it shows, with the fog still inside");
    }
    // break into every cave: fog lifts, whoever is in there wakes and comes
    {
        int late = 0, tried = 0, lifted = 0, woke = 0, hurtBy = 0, had = 0, buried = 0, pics = 0; int bites[ENEMIES] = {}, met[ENEMIES] = {}; double worst = 0; newGame(4); int nc = (int)g_caves.size();
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; tried++; had += g_caves[c].left > 0; bool wide = false, up = false, hurt = false; int foe[ENEMIES] = {}; for (auto& e : g_en) if (e.cave == c) foe[e.kind]++;
            shot("tmp"); if (pics < 5) shot(fmt("3%d_before", c).c_str()); int openAt = -1;
            for (int i = 0; i < 900 && !g_me.dead; i++) {
                Input k = aimAt(g_me.x + dir * 60, g_me.y); k.dig = openAt < 0; double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); if (g_caves[c].found && openAt < 0) openAt = i; hurt |= g_me.flash > 0;
                for (auto& e : g_en) { if (e.cave == c && e.state != IDLE) up = true; if (e.state == HUNT && boxHit(fl(e.x), fl(e.y), EK[e.kind].hw, EK[e.kind].hh)) buried++; }
                if (openAt >= 0 && i == openAt + LIFT_TICKS) { int left = 0; for (int y = g_caves[c].y0; y <= g_caves[c].y1; y++) for (int x = g_caves[c].x0; x <= g_caves[c].x1; x++) left += g_fog.get(x, y) && g_caveId[y][x] == c; if (left) late++; }
                if (openAt >= 0 && (i == openAt + 4 || i == openAt + 9 || i == openAt + 14 || i == openAt + 70) && pics < 12) { pics++; snapCam(g_me.x + dir * 60, g_me.y); shot(fmt("3%d_open%d", c, i - openAt).c_str()); }
            }
            int fog = 0; for (auto& d : g_caves[c].d) fog += g_fog.get(fl(d.x), fl(d.y)); wide = openAt >= 0 && !fog; lifted += wide; woke += up; hurtBy += hurt;
            for (int e = 0; e < ENEMIES; e++) if (foe[e]) { met[e]++; if (hurt) bites[e]++; }
            if (!wide || (g_caves[c].left && !up)) LOG("  cave %d: opened at %d, fogged %d, woke %d, hp %d", c, openAt, fog, up, g_me.hp);
        }
        LOG("%d caves dug into: fog lifted in %d, woke %d of %d lived-in, hurt a mole that just stands there in %d; buried ticks %d; slowest tick %.1f ms", tried, lifted, woke, had, hurtBy, buried, worst / 1000);
        for (int e = 0; e < ENEMIES; e++) LOG("  caves with a %s: %d, hurt in %d", EK[e].name, met[e], bites[e]); expect(tried > 10 && lifted == tried, "the fog lifts off the whole cave"); expect(!late, "all of it is gone in 18 ticks"); expect(woke == had, "breaking in wakes them"); expect(hurtBy * 10 >= had * 8, "they really attack");
    }
    // a hole one pixel wide into every cave, in plain earth and with rock all around it, and then the same with shots
    for (int kind = 0; kind < 4; kind++) {
        int tried = 0, was = 0, now = 0; double worst = 0; newGame(4); int nc = (int)g_caves.size();
        for (int c = 0; c < nc; c++) {
            newGame(4); int dir = beside(g_caves[c]); if (!dir) continue; int x = fl(g_me.x), y = fl(g_me.y); if (kind > 1) { g_wep = kind == 2 ? W_PEPPER : W_DRILL; }
            if (kind == 1) for (int j = -30; j <= 30; j++) for (int i = 0; i < 60; i++) if (g_solid.get(x + dir * i, y + j)) g_hard.set(x + dir * i, y + j);
            if (kind < 2) for (int i = 0; i < 70 && !g_fog.get(x, y); i++, x += dir) { g_solid.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); g_hard.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); }
            g_en.clear(); if (kind < 2) { was += wayOut(g_caves[c]); if (c == 0) shot(fmt("56_hole%d_before", kind).c_str()); }
            for (int i = 0; i < 400 && !g_caves[c].found; i++) { Input k = aimAt(g_me.x + dir * 60, g_me.y); k.fire = kind > 1 && i % 60 < 30; double a = nowUs(); tickGame(k); worst = tmax(worst, nowUs() - a); }
            if (!g_caves[c].found) continue; tried++; bool ok = wayOut(g_caves[c]); now += ok; if (!ok) LOG("  cave %d: still no way through", c);
            if (c == 0) { for (int i = 0; i < 24; i++) tickGame(aimAt(g_me.x + dir * 60, g_me.y)); shot(fmt("56_hole%d_after", kind).c_str()); }
        }
        static const char* const N[4] = { "one pixel hole", "one pixel hole in rock", "pepper gun", "drill rocket" }; LOG("%s: %d caves opened, passable before %d, after %d; slowest tick %.1f ms", N[kind], tried, was, now, worst / 1000);
        expect(tried > 10 && !was && now == tried, "every opening is wide enough");
    }
    // each kind alone against a standing mole, in a hollow of its own, then against one that shoots back
    for (int kind = 0; kind < ENEMIES; kind++) for (int fight = 0; fight < 2; fight++) {
        newGame(4); g_en.clear(); float cx = 960, cy = 900; auto hollow = [&](float x, float y, float r) { discRows(x, y, r, [&](int j, int a, int b) { spanWords(a, b, [&](int w, u64 m) { g_hard.r[j][w] &= ~m; g_solid.r[j][w] &= ~m; g_fog.r[j][w] &= ~m; }); }); };
        for (int y = 780; y < 1020; y++) for (int x = 760; x < 1160; x++) { g_solid.set(x, y); g_fog.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); g_hide.r[y][(x >> 6) + 1] &= ~(1ull << (x & 63)); }   // no real cave may run into it
        for (int i = -4; i <= 4; i++) hollow(cx + i * 24, cy, 30); respawn(); if (!fight) g_me.hp = 100; g_me.x = cx - 80; g_me.y = cy; Enemy e = {}; e.kind = kind; e.hp = EK[kind].hp; e.x = cx + 80; e.y = cy; e.state = HUNT; e.face = -1; g_caves[0].left = 1; g_en.push_back(e); int i = 0, first = -1; bool pic = false;
        for (; i < 3000 && !g_me.dead && !g_en.empty(); i++) { Input k = aimAt(g_en[0].x, g_en[0].y); k.fire = fight != 0; tickGame(k); if (g_me.flash && first < 0) first = i; if (!fight && !pic && i == 60) { pic = true; snapCam(cx, cy); shot(fmt("4%d_%s", kind, EK[kind].name).c_str()); } }
        LOG("%s, mole %s: first hurt at %.1f s, ends at %.1f s with %d hp, enemy %s", EK[kind].name, fight ? "shooting" : "standing", first / 60.f, i / 60.f, g_me.hp, g_en.empty() ? "dead" : "alive");
        if (fight) expect(g_en.empty() && !g_me.dead, "a mole that shoots back wins"); else expect(g_me.dead, "a mole that stands there dies");
    }
    // every animal up close: asleep, then awake in four frames
    for (int i = 0; i < W * H; i++) FB[i] = INK;
    for (int k = 0; k < ENEMIES; k++) for (int f = 0; f < 5; f++) drawCritter(k, 20.f + f * 34, 16.f + k * 26, f > 2 ? -1 : 1, f == 4 && k != E_BAT ? .8f : 0, f * 1.3f, f == 0, false);
    drawCrate(190, 20, false, 0); drawCrate(190, 46, true, 0); drawMole(190, 80, 1, 0, 0, -1, 0, false, false); writePNG("test_results/50_animals.png", 0, 0, 210, 110, 5);
    // weapons still open the ground
    for (int w = 0; w <= W_TNT; w++) { newGame(4); g_wep = w; int s0 = count(g_solid); for (int i = 0; i < 500; i++) { Input k = aimAt(g_me.x + 60, g_me.y + 30); k.fire = i < 25; k.press = i == 0; tickGame(k); } int gone = s0 - count(g_solid); LOG("%s removed %d pixels", WNAME[w], gone); expect(gone > 30, "weapon opens the ground"); }
    // explosions all over the map leave scorch marks on earth and none on rock
    { newGame(4); uint32_t r = 77; for (int i = 0; i < 300; i++) blast(frange(r, 20, WW - 20.f), frange(r, 300, WH - 20.f), 28, 0, 0); int rock = 0; for (int y = 0; y < WH; y++) for (int w = 0; w < RW; w++) rock += popc(g_burn.r[y][w] & g_hard.r[y][w]); expect(count(g_burn) > 1000 && !rock, "rock is never scorched"); }
    // dying and coming back
    { g_me.hp = 1; g_me.inv = 0; bite(5, 0); expect(g_me.dead, "dies"); for (int i = 0; i < 80; i++) tickGame(Input()); respawn(); for (int i = 0; i < 60; i++) tickGame(aimAt(g_me.x + 9, g_me.y)); expect(!g_me.dead && g_me.hp == HP_MAX && !bodyHit(fl(g_me.x), fl(g_me.y)), "back on the surface"); }
    newGame(4); g_seeAll = true; g_mode = M_TITLE; g_curX = 320; g_curY = 160; drawMenu(3); offPalette(); writePNG("test_results/00_title.png", 0, 0, W, H, 2); drawWorld(0); g_mode = M_HELP; drawMenu(0); offPalette(); writePNG("test_results/00_help.png", 0, 0, W, H, 2);
    // every layer up close: its main pattern and both kinds of pocket, then what the mole packs and rock
    rectFill(0, 0, W, H, INK); for (int l = 0; l < 10; l++) for (int p = 0; p < 3; p++) for (int y = 0; y < 66; y++) for (int x = 0; x < 58; x++) pset(4 + (l % 5) * 63 + x, 4 + (l / 5) * 70 * 1 + y, LAYER[l].col[pattern(LAYER[l].pat[y / 22], x + 600, y + 700, x / 57.f)]);
    writePNG("test_results/52_patterns.png", 0, 0, 317, 144, 4);
    // every plant up close, the worms, and the sky by itself
    { static u32 sheet[H * W]; for (u32& v : sheet) v = INK; for (size_t i = 0; i < g_plants.size() && i < 10; i++) { int px = tclamp(g_plants[i] - 64, 0, WW - W), py = g_surf[g_plants[i]] - 75; drawSky(px, py, 0); drawGround(px, py, 0); int ox = (int)(i % 5) * 128, oy = (int)(i / 5) * 180, from = tclamp(g_plants[i] - 63 - px, 0, W - 126); for (int y = 0; y < 178; y++) for (int x = 0; x < 126; x++) sheet[(oy + y) * W + ox + x] = FB[y * W + x + from]; }
      memcpy(FB, sheet, sizeof FB); offPalette(); writePNG("test_results/57_plants.png", 0, 0, W, H, 3); }
    for (int k = 0; k < 160 * W; k++) FB[k] = LAYER[1 + (k / W) / 40].col[pattern(LAYER[1 + (k / W) / 40].pat[0], k % W, k / W, 0)]; for (int k = 0; k < 4; k++) for (int f = 0; f < 5; f++) drawWorm(24.f + f * 38, 20.f + k * 40, f & 1 ? 1 : -1, f * 0.45f, k == 3 ? 1.35f : k == 2 ? 0.8f : 1); writePNG("test_results/58_worms.png", 0, 0, 200, 160, 6);
    drawSky(300, 60, 0); offPalette(); writePNG("test_results/59_sky.png", 0, 0, W, 240, 3);
    // one tall slice of the hill, dug through and blasted, at full size
    { static u32 keep[H * W]; for (int k = 0; k < 4; k++) { for (int i = 0; i < 9; i++) { float x = 830.f + i * 34, y = 330.f + k * 300 + sinf(i * 1.3f + k) * 34; carveCapsule(x, y, x + 34, 330.f + k * 300 + sinf((i + 1) * 1.3f + k) * 34, 11); } burnDisc(1000, 330.f + k * 300, 44); carveDisc(1000, 330.f + k * 300, 38); }
      for (int k = 0; k < 4; k++) { drawSky(800, 150 + k * 300, 0); drawGround(800, 150 + k * 300, 0); offPalette(); memcpy(keep, FB, sizeof keep); writePNG(fmt("test_results/53_hill%d.png", k).c_str(), 0, 0, 400, 300, 3); } }
    // tunnels in the two deepest layers, whose colors are the closest to the soil fog
    g_seeAll = false; for (int k = 0; k < 2; k++) { newGame(4); g_me.x = 760; g_me.y = 1080.f + k * 270; carveDisc(g_me.x, g_me.y, 9); for (int i = 0; i < 200; i++) { Input q = aimAt(g_me.x + 40, g_me.y + 8 * sinf(i * .05f)); q.dig = true; tickGame(q); } snapCam(g_me.x - 60, g_me.y); shot(fmt("55_deep%d", k).c_str()); }
    // explosion frames
    g_seeAll = false; { newGame(4); snapCam(g_me.x, g_me.y); blast(g_me.x + 80, g_me.y + 20, 40, 1, 1); for (int i = 0; i < 24; i++) { tickGame(aimAt(g_me.x + 80, g_me.y)); if (i == 1 || i == 7 || i == 14 || i == 20) shot(fmt("54_boom%02d", i).c_str()); } }
    LOG("palette: %d pictures, %d pixels off it, %d of 22 colors used", g_pics, g_off, popc(g_used)); expect(!g_off, "every pixel is one of the 22 colors");
    spiderTests(); LOG("%d failures", g_fails); return g_fails;
}

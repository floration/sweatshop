#pragma once
// Developer self-test (moles.exe --test): no window, no sound. Returns the number of failures.
#define g_me (g_pl[g_self].m)   // whoever plays at this PC
#define g_body (g_pl[g_self].body)
static void tickGame(const Input& in) { tickIsles(in); }
static void newGame(uint32_t seed) { newIsles(seed); }
static int g_fails, g_offB;   // g_offB: pixels in colors that are in none of the palettes
static void expect(bool ok, const char* what) { LOG("%s  %s", ok ? "ok  " : "FAIL", what); if (!ok) g_fails++; }
static void snapCam(float x, float y) { g_camX = tclamp(x - W / 2, 0.f, (float)WW - W); g_camY = tclamp(y - H / 2, -200.f, (float)WH - H); }
static double nowUs() { LARGE_INTEGER f, t; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&t); return t.QuadPart * 1e6 / f.QuadPart; }
static Input aimAt(float x, float y) { Input in; in.tx = x; in.ty = y; return in; }
static int count(const Mask& m) { int n = 0; for (int y = 0; y < WH; y++) for (int w = 1; w <= WW / 64; w++) n += popc(m.r[y][w]); return n; }
// A picture. Every pixel of the world must come from the palette of the soil or the sky, or be bone, blood or a player's color
static void shotB(const char* name, bool hud = true, int scale = 2) {
    g_shake = 0; drawWorld(g_tick / 60.f); auto in = [](u32 c) { for (u32 p : PAL8[g_isleSoil]) if ((p & 0xFFFFFF) == c) return c != 0; for (u32 s : SPIDER_PAL) if (s == c) return true; for (int i = 0; i < 10; i++) if (SKYCOL[g_isleTint][i] == c) return true; for (auto& p : HUE_PAL) for (u32 s : p) if (s == c) return true; return false; };
    int was = g_offB; u32 odd = 0; for (u32 c : FB) if (c >> 24 || !in(c)) { g_offB++; odd = c; } if (g_offB > was) LOG("%s: %d pixels in colors that aren't in the palettes, such as %08x", name, g_offB - was, odd);
    if (hud) { isleHud(); drawCursor(fl(g_mx) - g_scrX, fl(g_my) - g_scrY); paintRest(); for (u32 c : FB) if (c >> 24) g_offB++; } writePNG(fmt("test_results/%s.png", name).c_str(), 0, 0, W, H, scale);
}
// the ice cavern: pictures from many places, and whether a strip ends inside the picture ("ice" in obj\autotest)
static void iceTests() {
    double a = nowUs(); makeIce(); LOG("ice cavern made in %.0f ms", (nowUs() - a) / 1000); int gap = 0; for (int l = 0; l < ICEL; l++) { for (int x = 0; x < SKP; x++) gap += g_ice[l].get(x, 0) == 255 || g_ice[l].get(x, ICE_SIZE[l] - 1) == 255; for (int cy : { -200, 56 }) { float y = ICE_Y[l] - cy * ICE_V[l]; if (y > 0 || y + ICE_SIZE[l] < H) { gap++; LOG("strip %d goes from %.0f to %.0f", l, y, y + ICE_SIZE[l]); } } } expect(!gap, "the cave is closed above and below");
    for (int k = 0; k < 8; k++) { drawSkyC(k * 690, k == 7 ? -200 : (int)lerpf(-200, 56, k % 3 * .5f), 20 + k * 8.f, 2, true); int bad = 0; for (u32 c : FB) { bool in = false; for (u32 s : ICE_PAL) in |= s == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/86_ice%d.png", k).c_str(), 0, 0, W, H, 2); }
    for (int k = 1; k < TINTS; k++) { drawSkyC(300 + k * 200, -40, 30, k % SKIES, true, (k + 2) % TINTS); writePNG(fmt("test_results/86_tint%d.png", k).c_str(), 0, 0, W, H, 1); }
    a = nowUs(); for (int i = 0; i < 50; i++) drawSkyC(i * 20, 0, i * .1f, 2, true); LOG("drawing the ice cavern: %.2f ms", (nowUs() - a) / 50000);
}
// the other two skies: the strips of clouds one by one, then pictures from several places ("sky" in obj\autotest)
static void skyTests() {
    double a = nowUs(); drawSkyC(300, -140, 0, 0, true); LOG("sky made in %.0f ms", (nowUs() - a) / 1000); const Strip* S[4] = { &g_streaks, &g_bankA, &g_bankB, &g_shelf };
    for (int n = 0; n < 4; n++) for (int part = 0; part < 2; part++) { for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int v = S[n]->get(x + part * W, y); FB[y * W + x] = v == 255 ? SKY_PAL[y < 130 ? 2 : 5] : SKY_PAL[v]; } writePNG(fmt("test_results/84_strip%d_%d.png", n, part).c_str(), 0, 0, W, S[n]->h, 2); }
    for (int k = 0; k < 6; k++) { drawSkyC(k * 430, (int)lerpf(-200, 56, (k / 2) * .4f), 8 + k * 5.5f, k & 1, true); int bad = 0; for (u32 c : FB) { bool in = false; for (int i = 0; i < 10; i++) in |= SKYCOL[k & 1][i] == c; bad += !in; } g_offB += bad; writePNG(fmt("test_results/85_sky%d.png", k).c_str(), 0, 0, W, H, 2); }
    iceTests();
}
// the font, and the operations on the bitmaps against versions that do one pixel at a time
static void basicTests() {
    bool all = true; for (int c = 1; c < 95; c++) { bool any = false; for (u32 r : g_pf.rows[c]) any |= r != 0; all &= g_pf.has[c] && any; } expect(all, "font loaded and complete");
    g_isleMap = 0; newGame(ISLEMAP[0].seed); static Mask ref; uint32_t s = 99; bool okDisc = true, okCap = true, okRead = true, okBody = true;
    for (int k = 0; k < 200; k++) {
        ref = g_solid; float x = frange(s, 200, WW - 200.f), y = frange(s, -20, WH + 20.f), r = frange(s, 1, 60), bx = x + frange(s, -90, 90), by = y + frange(s, -90, 90); int n = 0; bool cap = k & 1; if (cap) r *= 0.3f; else { bx = x; by = y; }
        for (int j = tmax(0, (int)(tmin(y, by) - r - 2)); j < tmin(WH, (int)(tmax(y, by) + r + 3)); j++) for (int i = (int)(tmin(x, bx) - r - 2); i < (int)(tmax(x, bx) + r + 3); i++) {
            float dx = i - x, dy = j - y; if (cap) { float ex = bx - x, ey = by - y, u = sat((dx * ex + dy * ey) / tmax(1e-6f, ex * ex + ey * ey)); dx -= ex * u; dy -= ey * u; }
            if (sqrtf(dx * dx + dy * dy) <= r && ref.get(i, j)) { ref.r[j][(i >> 6) + 1] &= ~(1ull << (i & 63)); n++; } }
        int got = cap ? carveCapsule(x, y, bx, by, r) : carveDisc(x, y, r), diff = 0; for (int j = 0; j < WH; j++) for (int w = 1; w <= WW / 64; w++) diff += popc(ref.r[j][w] ^ g_solid.r[j][w]);
        if (diff > 2 || abs(got - n) > 2) (cap ? okCap : okDisc) = false;   // a pixel exactly on the rim may round either way
    }
    for (int k = 0; k < 20000; k++) {   // also around the back of the map
        int x = (int)frange(s, -WW * 2.f, WW * 2.f), y = (int)frange(s, -5, WH + 5.f); u64 v = g_solid.get64(x, y); int b = xrand(s) & 63; if ((v >> b & 1) != (u64)g_solid.get(x + b, y)) okRead = false;
        bool h = false; for (int j = 0; j < 13; j++) for (int i = -BODY_HALF[j]; i <= BODY_HALF[j]; i++) h |= g_solid.get(x + i, y - 6 + j); if (h != bodyHit(x, y)) okBody = false;
    }
    expect(okDisc, "disc carve matches per-pixel"); expect(okCap, "capsule carve matches per-pixel"); expect(okRead, "unaligned 64-pixel reads"); expect(okBody, "13x13 body collision");
}
#include "isletest.h"
#include "edittest.h"

static int runTests() {
    strcpy(g_logPath, "test_results/log.txt"); SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    // a word in obj\autotest runs only a part of it, which takes seconds instead of minutes
    char s[80] = {}; if (FILE* f = fopen("obj/autotest", "rb")) { fread(s, 1, sizeof s - 1, f); fclose(f); s[strcspn(s, "\r\n")] = 0; }
    auto is = [&](const char* w) { return !strncmp(s, w, strlen(w)); }; bool one = true;
    if (is("join ")) joinTest(s + 5); else if (is("serve")) serverTest(); else if (is("edit")) editTests(); else if (is("ice")) iceTests(); else if (is("sky")) skyTests(); else if (is("look")) { lookTests(); if (strstr(s, "fight")) fightTests(); if (strstr(s, "menu")) menuTests(); } else if (is("fight")) fightTests(); else if (is("menu")) menuTests(); else if (is("isles")) islesTests(); else one = false;
    if (!one) { basicTests(); skyTests(); lookTests(); fightTests(); menuTests(); islesTests(); editTests(); }
    expect(!g_offB, "no color that isn't in the palettes"); LOG("%d failures%s", g_fails, one ? fmt(" (only a part was tested: %s)", s).c_str() : ""); return g_fails;
}
